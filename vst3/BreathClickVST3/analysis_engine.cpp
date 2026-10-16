#include "analysis_engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>


namespace BreathClick {

namespace {

constexpr size_t kRingCapacity = 1u << 15;   // 32768 campioni ~ 0.68 s a 48 kHz

// Verifica che la capacita' sia una potenza di due: serve per usare la maschera
// invece del modulo, che nel thread audio e' piu' prevedibile.
bool isPowerOfTwo(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

} // namespace

// ===========================================================================
//  MonoRingBuffer
// ===========================================================================
void MonoRingBuffer::resize(size_t capacityPow2) {
    const size_t capacity = isPowerOfTwo(capacityPow2) ? capacityPow2 : kRingCapacity;
    buffer_.assign(capacity, 0.0f);
    mask_ = capacity - 1;
    clear();
}

void MonoRingBuffer::clear() {
    writeIndex_.store(0, std::memory_order_relaxed);
    readIndex_.store(0, std::memory_order_relaxed);
}

size_t MonoRingBuffer::available() const {
    const size_t write = writeIndex_.load(std::memory_order_acquire);
    const size_t read = readIndex_.load(std::memory_order_acquire);
    return write - read;
}

void MonoRingBuffer::write(const float* data, size_t count) {
    if (!data || count == 0 || buffer_.empty()) {
        return;
    }

    // Se il blocco non entra, si scartano i campioni in arrivo invece di
    // sovrascrivere storia gia' letta: l'analisi perde un istante, non si
    // corrompe. L'evento viene contato per la diagnostica.
    if (available() + count > buffer_.size()) {
        droppedSamples_.fetch_add(count, std::memory_order_relaxed);
        return;
    }

    size_t write = writeIndex_.load(std::memory_order_relaxed);
    for (size_t i = 0; i < count; ++i) {
        buffer_[(write + i) & mask_] = data[i];
    }
    writeIndex_.store(write + count, std::memory_order_release);
}

size_t MonoRingBuffer::read(float* destination, size_t maxCount) {
    if (!destination || maxCount == 0 || buffer_.empty()) {
        return 0;
    }

    const size_t write = writeIndex_.load(std::memory_order_acquire);
    size_t read = readIndex_.load(std::memory_order_relaxed);
    const size_t availableCount = write - read;
    const size_t toRead = std::min(availableCount, maxCount);
    if (toRead == 0) {
        return 0;
    }

    for (size_t i = 0; i < toRead; ++i) {
        destination[i] = buffer_[(read + i) & mask_];
    }
    readIndex_.store(read + toRead, std::memory_order_release);
    return toRead;
}

// ===========================================================================
//  AnalysisEngine
// ===========================================================================
AnalysisEngine::AnalysisEngine() = default;

AnalysisEngine::~AnalysisEngine() {
    release();
}

void AnalysisEngine::prepare(double sampleRate, const std::wstring& vadModelPath) {
    release();

    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

    // Finestra da ~21 ms e hop da ~5.3 ms a 48 kHz, scalati sul sample rate
    // reale cosi' il comportamento resta lo stesso a 44.1 e 96 kHz.
    fftSize_ = static_cast<int>(std::lround(sampleRate_ * 0.0213));   // 1024 @ 48k
    fftSize_ = std::max(256, fftSize_);
    if ((fftSize_ % 2) != 0) ++fftSize_;
    hopSize_ = std::max(32, fftSize_ / 4);
    clickSubWindow_ = std::max(16, static_cast<int>(std::lround(sampleRate_ * 0.00133)));  // 64 @ 48k
    vadWindowSamples_ = sampleRate_ >= 32000.0 ? static_cast<int>(std::lround(sampleRate_ * 0.032))
                                              : static_cast<int>(std::lround(sampleRate_ * 0.032));

    ring_.resize(kRingCapacity);
    scratch_.assign(static_cast<size_t>(hopSize_) * 4u, 0.0f);
    window_.assign(static_cast<size_t>(fftSize_), 0.0f);
    windowLinear_.assign(static_cast<size_t>(fftSize_), 0.0f);
    clickWindow_.assign(static_cast<size_t>(clickSubWindow_), 0.0f);
    windowWrite_ = 0;
    clickAccumulated_ = 0;
    samplesSinceHop_ = 0;
    voiceProbability_ = -1.0f;
    breathHoldRemaining_ = 0;
    clickHoldRemaining_ = 0;

    bc::FrameAnalyzer::Config frameConfig;
    frameConfig.fftSize = fftSize_;
    frameConfig.sampleRate = static_cast<float>(sampleRate_);
    frameAnalyzer_ = std::make_unique<bc::FrameAnalyzer>(frameConfig);

    bc::BreathDetectorConfig breathConfig;
    breathConfig.sampleRate = static_cast<float>(sampleRate_);
    breathConfig.sensitivity = breathSensitivity_.load(std::memory_order_relaxed);
    breathDetector_ = std::make_unique<bc::BreathDetector>(breathConfig);

    bc::ClickDetectorConfig clickConfig;
    clickConfig.sampleRate = static_cast<float>(sampleRate_);
    clickConfig.sensitivity = clickSensitivity_.load(std::memory_order_relaxed);
    // La storia va scalata sul sample rate per mantenere la stessa finestra
    // temporale (~0.27 s) che si usa offline.
    clickConfig.historyFrames = std::max(
        32, static_cast<int>(std::lround(sampleRate_ * 0.27 / std::max(1, clickSubWindow_))));
    clickDetector_ = std::make_unique<bc::ClickDetector>(clickConfig);


    // --- gate vocale ------------------------------------------------------
    // realtimeHint = true: con Device = Auto si preferisce la CPU, perche' su
    // blocchi da 32 ms il trasferimento host-device costa piu' di quanto renda.
    // Se l'utente forza GPU, si usa la GPU.
    {
        std::lock_guard<std::mutex> lock(statusMutex_);
        engineStatus_.clear();
    }

    // Il gate vocale non usa piu' un modello: e' la salienza armonica, che il
    // BreathDetector calcola da se' per ogni frame. Niente da aprire, niente
    // dispositivo da scegliere, niente che possa fallire al caricamento.
    (void)vadModelPath;
    {
        std::lock_guard<std::mutex> lock(statusMutex_);
        vadStatus_ = "salienza armonica (nessun modello)";
    }

    // --- avvio del thread di analisi --------------------------------------
    running_.store(true, std::memory_order_release);
    worker_ = std::thread(&AnalysisEngine::workerLoop, this);
}

void AnalysisEngine::release() {
    if (running_.exchange(false, std::memory_order_acq_rel)) {
        if (worker_.joinable()) {
            worker_.join();
        }
    }
    if (worker_.joinable()) {
        worker_.join();
    }

    frameAnalyzer_.reset();
    breathDetector_.reset();
    clickDetector_.reset();
    ring_.clear();
}

void AnalysisEngine::setParameters(const EngineParameters& parameters) {
    mode_.store(std::clamp(parameters.mode, 0, 2), std::memory_order_relaxed);
    device_.store(std::clamp(parameters.device, 0, 2), std::memory_order_relaxed);
    breathThreshold_.store(parameters.breathThreshold, std::memory_order_relaxed);
    clickThreshold_.store(parameters.clickThreshold, std::memory_order_relaxed);
    breathSensitivity_.store(parameters.breathSensitivity, std::memory_order_relaxed);
    clickSensitivity_.store(parameters.clickSensitivity, std::memory_order_relaxed);
    minBreathMs_.store(std::max(10, parameters.minBreathMs), std::memory_order_relaxed);
    minClickMs_.store(std::max(1, parameters.minClickMs), std::memory_order_relaxed);
}

EngineParameters AnalysisEngine::parameters() const {
    EngineParameters parameters;
    parameters.mode = mode_.load(std::memory_order_relaxed);
    parameters.device = device_.load(std::memory_order_relaxed);
    parameters.breathThreshold = breathThreshold_.load(std::memory_order_relaxed);
    parameters.clickThreshold = clickThreshold_.load(std::memory_order_relaxed);
    parameters.breathSensitivity = breathSensitivity_.load(std::memory_order_relaxed);
    parameters.clickSensitivity = clickSensitivity_.load(std::memory_order_relaxed);
    parameters.minBreathMs = minBreathMs_.load(std::memory_order_relaxed);
    parameters.minClickMs = minClickMs_.load(std::memory_order_relaxed);
    return parameters;
}

void AnalysisEngine::pushAudio(const float* const* channelBuffers,
                               int numChannels,
                               int numSamples) {
    // Vincoli: nessuna allocazione, nessun lock, nessuna eccezione.
    if (!channelBuffers || numChannels <= 0 || numSamples <= 0) {
        return;
    }

    if (ring_.capacity() == 0 || scratch_.empty()) {
        return;
    }

    // Il buffer di appoggio e' preallocato con margine (hopSize * 4): se il
    // blocco dell'host e' piu' grande si rinuncia all'analisi di quel blocco
    // invece di allocare nel thread audio.
    const size_t capacity = scratch_.size();
    const size_t count = std::min<size_t>(static_cast<size_t>(numSamples), capacity);

    float* mono = scratch_.data();
    if (numChannels == 1) {
        const float* source = channelBuffers[0];
        if (!source) return;
        for (size_t i = 0; i < count; ++i) {
            mono[i] = source[i];
        }
    } else {
        const float scale = 1.0f / static_cast<float>(numChannels);
        for (size_t i = 0; i < count; ++i) {
            float sum = 0.0f;
            for (int channel = 0; channel < numChannels; ++channel) {
                const float* source = channelBuffers[channel];
                if (source) sum += source[i];
            }
            mono[i] = sum * scale;
        }
    }

    // Livello per il VU meter (calcolato qui: e' l'unico punto in cui il thread
    // audio vede i campioni).
    float peak = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        peak = std::max(peak, std::abs(mono[i]));
    }
    const float levelDb = peak > 1.0e-6f ? 20.0f * std::log10(peak) : -160.0f;
    levelDb_.store(levelDb, std::memory_order_relaxed);

    ring_.write(mono, count);
}

void AnalysisEngine::workerLoop() {
    using namespace std::chrono_literals;

    std::vector<float> buffer(scratch_.size(), 0.0f);

    while (running_.load(std::memory_order_acquire)) {
        const size_t got = ring_.read(buffer.data(), buffer.size());
        if (got == 0) {
            std::this_thread::sleep_for(1ms);
            continue;
        }

        for (size_t i = 0; i < got; ++i) {
            const float sample = buffer[i];

            // Finestra circolare per le feature dei respiri.
            window_[windowWrite_] = sample;
            windowWrite_ = (windowWrite_ + 1) % window_.size();

            // Accumulo delle sotto-finestre per i click (~1.3 ms ciascuna).
            // Il rilevatore basa la propria statistica sul picco per
            // sotto-finestra: passargli un campione alla volta falserebbe il
            // rapporto picco/mediana.
            if (clickAccumulated_ < clickWindow_.size()) {
                clickWindow_[clickAccumulated_] = sample;
                ++clickAccumulated_;
                if (clickAccumulated_ == clickWindow_.size()) {
                    processSubWindow(clickWindow_.data(), clickWindow_.size());
                    clickAccumulated_ = 0;
                }
            }


            ++samplesSinceHop_;
            if (samplesSinceHop_ >= static_cast<size_t>(hopSize_)) {
                samplesSinceHop_ = 0;
                processHop();
            }

        }
    }
}

void AnalysisEngine::processSubWindow(const float* samples, size_t count) {
    if (!clickDetector_) return;

    const int mode = mode_.load(std::memory_order_relaxed);
    const bool wantClicks = (mode == 1 || mode == 2);
    if (!wantClicks) return;

    clickDetector_->setSensitivity(clickSensitivity_.load(std::memory_order_relaxed));
    const bc::ClickScore score = clickDetector_->processBlock(samples, count);
    clickScore_.store(score.score, std::memory_order_relaxed);
}

void AnalysisEngine::processHop() {
    const int mode = mode_.load(std::memory_order_relaxed);
    const bool wantBreath = (mode == 0 || mode == 2);
    const bool wantClicks = (mode == 1 || mode == 2);

    if (frameAnalyzer_ && breathDetector_ && wantBreath && window_.size() > 0) {
        // Linearizzazione della finestra circolare.
        const size_t size = window_.size();
        for (size_t i = 0; i < size; ++i) {
            windowLinear_[i] = window_[(windowWrite_ + i) % size];
        }

        breathDetector_->setSensitivity(breathSensitivity_.load(std::memory_order_relaxed));
        const bc::FrameFeatures& features =
            frameAnalyzer_->analyze(windowLinear_.data(), windowLinear_.size());
        const bc::BreathScore score = breathDetector_->process(features, voiceProbability_);
        breathScore_.store(score.score, std::memory_order_relaxed);
        noiseFloorDb_.store(breathDetector_->noiseFloorDb(), std::memory_order_relaxed);
    }

    // --- logica di hold -----------------------------------------------------
    const double hopMs = 1000.0 * static_cast<double>(hopSize_) / sampleRate_;
    const int breathHoldFrames = std::max(
        1, static_cast<int>(std::lround(minBreathMs_.load(std::memory_order_relaxed) / hopMs)));
    const int clickHoldFrames = std::max(
        1, static_cast<int>(std::lround(minClickMs_.load(std::memory_order_relaxed) / hopMs)) * 8);

    if (wantBreath) {
        const float threshold = breathThreshold_.load(std::memory_order_relaxed);
        const float score = breathScore_.load(std::memory_order_relaxed);
        const bool wasActive = breathActive_.load(std::memory_order_relaxed);

        if (score >= threshold) {
            breathHoldRemaining_ = breathHoldFrames;
        } else if (breathHoldRemaining_ > 0) {
            --breathHoldRemaining_;
        }

        const bool active = breathHoldRemaining_ > 0;
        breathActive_.store(active, std::memory_order_relaxed);
        if (active && !wasActive) {
            breathCount_.fetch_add(1, std::memory_order_relaxed);
        }
    } else {
        breathActive_.store(false, std::memory_order_relaxed);
        breathScore_.store(0.0f, std::memory_order_relaxed);
    }

    if (wantClicks) {
        const float threshold = clickThreshold_.load(std::memory_order_relaxed);
        const float score = clickScore_.load(std::memory_order_relaxed);
        const bool wasActive = clickActive_.load(std::memory_order_relaxed);

        if (score >= threshold) {
            clickHoldRemaining_ = clickHoldFrames;
        } else if (clickHoldRemaining_ > 0) {
            --clickHoldRemaining_;
        }

        const bool active = clickHoldRemaining_ > 0;
        clickActive_.store(active, std::memory_order_relaxed);
        if (active && !wasActive) {
            clickCount_.fetch_add(1, std::memory_order_relaxed);
        }
    } else {
        clickActive_.store(false, std::memory_order_relaxed);
        clickScore_.store(0.0f, std::memory_order_relaxed);
    }
}

void AnalysisEngine::updateVoiceProbability() {
    // Non c'e' piu' un modello da interrogare.
    //
    // -1 significa "non lo so": il BreathDetector interpreta proprio questo
    // valore come "usa la salienza armonica", che calcola da se' per ogni
    // frame. E' il gate vocale, senza modello e senza ricampionamento a 16 kHz.
    voiceProbability_ = -1.0f;
}

void AnalysisEngine::resetDetectionState() {
    if (frameAnalyzer_) frameAnalyzer_->reset();
    if (breathDetector_) breathDetector_->reset();
    if (clickDetector_) clickDetector_->reset();
    voiceProbability_ = -1.0f;
    breathHoldRemaining_ = 0;
    clickHoldRemaining_ = 0;
    clickAccumulated_ = 0;
    samplesSinceHop_ = 0;
    std::fill(window_.begin(), window_.end(), 0.0f);
    windowWrite_ = 0;
}
std::string AnalysisEngine::vadStatus() const {
    std::lock_guard<std::mutex> lock(statusMutex_);
    return vadStatus_;
}

std::string AnalysisEngine::engineStatus() const {
    std::lock_guard<std::mutex> lock(statusMutex_);
    return engineStatus_;
}

} // namespace BreathClick

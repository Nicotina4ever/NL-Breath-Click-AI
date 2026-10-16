// ============================================================================
//  analysis_engine.h — Motore di analisi fuori dal thread audio
//
//  QUESTO E' IL CUORE DELLA RISCRITTURA.
//  Nella versione precedente l'inferenza ONNX, il calcolo del mel-spettrogramma,
//  l'allocazione di std::vector e la scrittura su file di log avvenivano DENTRO
//  process(), cioe' nel callback audio. E' la causa principale dei glitch e
//  dell'instabilita' del plugin.
//
//  Ora:
//    * il thread audio scrive soltanto campioni in un ring buffer lock-free e
//      legge una manciata di atomiche;
//    * un thread di analisi dedicato consuma il ring, calcola le feature, esegue
//      i rilevatori DSP e il gate vocale ONNX, e pubblica il risultato;
//    * process() applica solo un inviluppo di guadagno campione per campione.
//
//  Vincoli rispettati in pushAudio(): nessuna allocazione, nessun lock, nessuna
//  eccezione, nessun accesso a file.
// ============================================================================
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/detect/detection.h"
#include "core/dsp/breath_detector.h"
#include "core/dsp/click_detector.h"
#include "core/dsp/frame_features.h"
#include "core/dsp/resampler.h"

namespace BreathClick {

// ---------------------------------------------------------------------------
//  Parametri del motore (impostabili in qualsiasi momento, senza lock)
// ---------------------------------------------------------------------------
struct EngineParameters {
    int mode = 2;                        // 0 = respiri, 1 = click, 2 = entrambi
    int device = 0;                      // 0 = auto, 1 = GPU, 2 = CPU
    float breathThreshold = 0.55f;
    float clickThreshold = 0.55f;
    float breathSensitivity = 0.5f;
    float clickSensitivity = 0.5f;
    int minBreathMs = 90;
    int minClickMs = 2;
};

// ---------------------------------------------------------------------------
//  Ring buffer mono SPSC
// ---------------------------------------------------------------------------
class MonoRingBuffer {
public:
    void resize(size_t capacityPow2);
    void clear();

    // Produttore (thread audio). Non alloca, non blocca.
    void write(const float* data, size_t count);

    // Consumatore (thread di analisi).
    size_t read(float* destination, size_t maxCount);

    size_t available() const;
    size_t capacity() const { return buffer_.size(); }
    uint64_t droppedSamples() const { return droppedSamples_.load(std::memory_order_relaxed); }

private:
    std::vector<float> buffer_;
    size_t mask_ = 0;
    std::atomic<size_t> writeIndex_{0};
    std::atomic<size_t> readIndex_{0};
    std::atomic<uint64_t> droppedSamples_{0};
};

// ---------------------------------------------------------------------------
//  Motore
// ---------------------------------------------------------------------------
class AnalysisEngine {
public:
    AnalysisEngine();
    ~AnalysisEngine();

    AnalysisEngine(const AnalysisEngine&) = delete;
    AnalysisEngine& operator=(const AnalysisEngine&) = delete;

    // Da chiamare quando il sample rate cambia (non in tempo reale).
    void prepare(double sampleRate, const std::wstring& vadModelPath);
    void release();

    // Copia atomica dei parametri. Sicura dal thread audio.
    void setParameters(const EngineParameters& parameters);
    EngineParameters parameters() const;

    // Thread audio: mixdown mono nel ring. Nessuna allocazione.
    void pushAudio(const float* const* channelBuffers, int numChannels, int numSamples);

    // Azzera lo stato dei rilevatori (chiamare quando il transport si ferma o
    // l'elaborazione riprende, non durante il processamento).
    void resetDetectionState();

    // ---------------------------------------------------------------------
    //  Stato pubblicato verso il thread audio e verso la GUI
    // ---------------------------------------------------------------------
    bool breathActive() const { return breathActive_.load(std::memory_order_relaxed); }
    bool clickActive() const { return clickActive_.load(std::memory_order_relaxed); }
    float breathScore() const { return breathScore_.load(std::memory_order_relaxed); }
    float clickScore() const { return clickScore_.load(std::memory_order_relaxed); }
    float levelDb() const { return levelDb_.load(std::memory_order_relaxed); }

    uint64_t breathCount() const { return breathCount_.load(std::memory_order_relaxed); }
    uint64_t clickCount() const { return clickCount_.load(std::memory_order_relaxed); }
    float noiseFloorDb() const { return noiseFloorDb_.load(std::memory_order_relaxed); }

    // Solo per la GUI: prende un lock, non chiamare dal thread audio.
    std::string vadStatus() const;
    std::string engineStatus() const;

    bool isRunning() const { return running_.load(std::memory_order_relaxed); }

private:
    void workerLoop();
    void processHop();
    void processSubWindow(const float* samples, size_t count);
    void updateVoiceProbability();
    void resetDspState();

    // --- configurazione -----------------------------------------------------
    double sampleRate_ = 48000.0;
    int fftSize_ = 1024;
    int hopSize_ = 256;
    int clickSubWindow_ = 64;
    int vadWindowSamples_ = 1536;

    // --- parametri atomici --------------------------------------------------
    std::atomic<int> mode_{2};
    std::atomic<int> device_{0};
    std::atomic<float> breathThreshold_{0.55f};
    std::atomic<float> clickThreshold_{0.55f};
    std::atomic<float> breathSensitivity_{0.5f};
    std::atomic<float> clickSensitivity_{0.5f};
    std::atomic<int> minBreathMs_{90};
    std::atomic<int> minClickMs_{2};

    // --- comunicazione fra i thread ----------------------------------------
    MonoRingBuffer ring_;
    std::thread worker_;
    std::atomic<bool> running_{false};

    std::atomic<bool> breathActive_{false};
    std::atomic<bool> clickActive_{false};
    std::atomic<float> breathScore_{0.0f};
    std::atomic<float> clickScore_{0.0f};
    std::atomic<float> levelDb_{-160.0f};
    std::atomic<uint64_t> breathCount_{0};
    std::atomic<uint64_t> clickCount_{0};
    std::atomic<float> noiseFloorDb_{-160.0f};

    // Stato del gate vocale pubblicato (solo thread di analisi + GUI).
    mutable std::mutex statusMutex_;
    std::string vadStatus_ = "non inizializzato";
    std::string engineStatus_;

    // --- buffer del thread di analisi (preallocati) ------------------------
    std::vector<float> scratch_;
    std::vector<float> window_;
    std::vector<float> windowLinear_;
    std::vector<float> clickWindow_;
    size_t windowWrite_ = 0;
    size_t clickAccumulated_ = 0;
    size_t samplesSinceHop_ = 0;
    float voiceProbability_ = -1.0f;

    std::unique_ptr<bc::FrameAnalyzer> frameAnalyzer_;
    std::unique_ptr<bc::BreathDetector> breathDetector_;
    std::unique_ptr<bc::ClickDetector> clickDetector_;

    // Logica di hold (nessuna oscillazione del gate).
    int breathHoldRemaining_ = 0;
    int clickHoldRemaining_ = 0;
};

} // namespace BreathClick

#include "studio_engine.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <set>

#include "core/detect/offline_analyzer.h"
#include "respiro_onnx.h"
#include "core/edit/region_editor.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#endif

namespace bc {
namespace studio {

namespace {

constexpr double kPi = 3.14159265358979323846;

std::string jsonEscape(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (char c : text) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    return out;
}

std::string formatDb(double db) {
    char buffer[64] = {};
    std::snprintf(buffer, sizeof(buffer), "%.2f", db);
    return buffer;
}

std::string baseName(const std::string& path) {
    return std::filesystem::path(path).stem().string();
}

std::string formatName(WavFormat format) {
    switch (format) {
        case WavFormat::Pcm16: return "pcm16";
        case WavFormat::Pcm24: return "pcm24";
        case WavFormat::Float32: return "float32";
    }
    return "?";
}

WavFormat chooseFormat(const WavInfo& info) {
    if (info.isFloat || info.bitsPerSample == 32) return WavFormat::Float32;
    if (info.bitsPerSample <= 16) return WavFormat::Pcm16;
    return WavFormat::Pcm24;
}

bool ensureDirectory(const std::string& path, std::string* error) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(path), ec);
    if (ec) {
        if (error) *error = "impossibile creare la cartella di uscita: " + ec.message();
        return false;
    }
    return true;
}

double gainToDb(float gain) {
    return gain > 0.0f ? 20.0 * std::log10(static_cast<double>(gain)) : -160.0;
}

} // namespace

const char* editModeName(EditMode mode) {
    switch (mode) {
        case EditMode::Attenuate: return "attenuate";
        case EditMode::Cut: return "cut";
        case EditMode::Halve: return "halve";
    }
    return "attenuate";
}

bool editModeFromName(const std::string& name, EditMode* mode) {
    if (!mode) return false;
    if (name == "attenuate" || name == "attenua") { *mode = EditMode::Attenuate; return true; }
    if (name == "cut" || name == "taglia") { *mode = EditMode::Cut; return true; }
    if (name == "halve" || name == "dimezza") { *mode = EditMode::Halve; return true; }
    return false;
}

int64_t TimeMap::mapOriginal(int64_t sample, bool* removed) const {
    if (removed) *removed = false;
    if (originalFrames <= 0) return 0;
    sample = std::max<int64_t>(0, std::min<int64_t>(originalFrames, sample));
    for (const auto& segment : segments) {
        if (sample >= segment.originalStart && sample < segment.originalEnd) {
            return segment.editedStart + (sample - segment.originalStart);
        }
    }
    // In un buco: si aggancia al bordo conservato piu' vicino a sinistra.
    if (removed) *removed = true;
    int64_t best = 0;
    for (const auto& segment : segments) {
        if (segment.originalEnd <= sample) best = std::max(best, segment.editedEnd);
    }
    return best;
}

int64_t TimeMap::mapEdited(int64_t sample, bool* gap) const {
    if (gap) *gap = false;
    if (editedFrames <= 0) return 0;
    sample = std::max<int64_t>(0, std::min<int64_t>(editedFrames, sample));
    for (const auto& segment : segments) {
        if (sample >= segment.editedStart && sample < segment.editedEnd) {
            return segment.originalStart + (sample - segment.editedStart);
        }
    }
    if (gap) *gap = true;
    int64_t best = 0;
    for (const auto& segment : segments) {
        if (segment.editedEnd <= sample) best = std::max(best, segment.originalEnd);
    }
    return best;
}

bool TimeMap::isRemoved(int64_t start, int64_t end) const {
    if (end <= start) return false;
    int64_t covered = 0;
    for (const auto& segment : segments) {
        const int64_t from = std::max(start, segment.originalStart);
        const int64_t to = std::min(end, segment.originalEnd);
        if (to > from) covered += to - from;
    }
    return covered < (end - start);
}


bool sha256File(const std::string& path, std::string& hex, std::string* error) {
#ifdef _WIN32
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file) {
        if (error) *error = "file non apribile per SHA-256";
        return false;
    }

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::vector<unsigned char> object;
    std::vector<unsigned char> digest(32);
    DWORD objectSize = 0;
    DWORD resultSize = 0;
    bool ok = false;

    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
        if (error) *error = "BCrypt non disponibile per SHA-256";
        return false;
    }
    if (BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                          reinterpret_cast<PUCHAR>(&objectSize),
                          sizeof(objectSize), &resultSize, 0) < 0) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
        if (error) *error = "BCrypt: dimensione oggetto non disponibile";
        return false;
    }
    object.resize(objectSize);
    if (BCryptCreateHash(algorithm, &hash, object.data(), objectSize,
                         nullptr, 0, 0) < 0) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
        if (error) *error = "BCrypt: creazione hash fallita";
        return false;
    }

    std::vector<char> buffer(1u << 20);
    while (file) {
        file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize got = file.gcount();
        if (got > 0 &&
            BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer.data()),
                           static_cast<ULONG>(got), 0) < 0) {
            break;
        }
    }
    if (file.bad()) {
        if (error) *error = "errore di lettura durante SHA-256";
    } else if (BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0) {
        std::ostringstream stream;
        stream << std::hex << std::setfill('0');
        for (unsigned char byte : digest) stream << std::setw(2) << static_cast<int>(byte);
        hex = stream.str();
        ok = true;
    } else if (error) {
        *error = "BCrypt: chiusura hash fallita";
    }

    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok;
#else
    (void)path;
    (void)hex;
    if (error) *error = "SHA-256 disponibile solo su Windows";
    return false;
#endif
}

bool analyzeFile(const std::string& path, const Settings& settings,
                 Analysis* analysis, std::string* error) {
    if (!analysis) {
        if (error) *error = "analisi nulla";
        return false;
    }

    AudioBuffer buffer;
    if (!readWav(path, buffer, error)) return false;
    if (buffer.empty()) {
        if (error) *error = "WAV vuoto";
        return false;
    }

    WavInfo info;
    if (!probeWav(path, info, error)) return false;

    analysis->inputPath = path;
    analysis->inputSha256.clear();
    std::string hashError;
    if (!sha256File(path, analysis->inputSha256, &hashError)) {
        analysis->inputSha256 = "non-calcolato: " + hashError;
    }
    analysis->sampleRate = buffer.sampleRate;
    analysis->channels = buffer.channels;
    analysis->bitsPerSample = info.bitsPerSample;
    analysis->isFloat = info.isFloat;
    analysis->frames = buffer.frameCount();
    analysis->durationSeconds = buffer.durationSeconds();
    std::string detectorMode = settings.detector;
    if (settings.useRespiroEn && detectorMode == "dsp") detectorMode = "fusion";
    if (detectorMode != "dsp" && detectorMode != "ai" && detectorMode != "fusion") {
        detectorMode = "dsp";
    }
    analysis->detector = detectorMode;
    analysis->events.clear();

    const std::vector<float> mono = buffer.toMono();
    const double preFrames = settings.prePadMs * buffer.sampleRate / 1000.0;
    const double postFrames = settings.postPadMs * buffer.sampleRate / 1000.0;

    auto clampEvent = [&](int64_t start, int64_t end) {
        start = std::max<int64_t>(0, start);
        end = std::min<int64_t>(buffer.frameCount(), end);
        return std::make_pair(start, end);
    };

    std::vector<Event> dspEvents;
    if (detectorMode == "dsp" || detectorMode == "fusion") {
        DetectorSettings detector;
        detector.detectBreath = true;
        detector.detectClicks = settings.detectClicks;
        detector.breathSensitivity = settings.sensitivity;
        detector.breathThreshold = settings.threshold;
        detector.useBreathModel = false;
        detector.usaReteNeurale = false;
        detector.proposteLarghe = false;

        OfflineAnalyzer analyzer;
        const AnalysisResult result = analyzer.analyze(
            mono.data(), mono.size(), static_cast<double>(buffer.sampleRate), detector);
        if (!result.error.empty()) {
            if (error) *error = result.error;
            return false;
        }
        for (const Detection& detection : result.detections) {
            if (detection.kind != DetectionKind::Breath) continue;
            int64_t start = static_cast<int64_t>(std::llround(
                static_cast<double>(detection.startSample) - preFrames));
            int64_t end = static_cast<int64_t>(std::llround(
                static_cast<double>(detection.endSample) + postFrames));
            auto bounds = clampEvent(start, end);
            if (bounds.second - bounds.first < static_cast<int64_t>(buffer.sampleRate * 0.02)) {
                continue;
            }
            Event event;
            event.startSample = bounds.first;
            event.endSample = bounds.second;
            event.score = detection.peakScore;
            event.enabled = true;
            event.state = "proposed";
            dspEvents.push_back(event);
        }
    }

    std::vector<Event> aiEvents;
    std::vector<float> aiProbabilities;
    if (detectorMode == "ai" || detectorMode == "fusion") {
        std::vector<AiEvent> detected;
        std::string aiError;
        if (!respiroEnDetect(mono, buffer.sampleRate, settings.modelPath,
                             settings.aiThreshold, &detected, &aiProbabilities, &aiError)) {
            if (error) *error = "Respiro-en: " + aiError;
            return false;
        }
        for (const AiEvent& ai : detected) {
            int64_t start = static_cast<int64_t>(std::llround(
                static_cast<double>(ai.startFrame) * 160.0 * buffer.sampleRate / 16000.0 -
                preFrames));
            int64_t end = static_cast<int64_t>(std::llround(
                static_cast<double>(ai.endFrame) * 160.0 * buffer.sampleRate / 16000.0 +
                postFrames));
            auto bounds = clampEvent(start, end);
            if (bounds.second - bounds.first < static_cast<int64_t>(buffer.sampleRate * 0.02)) {
                continue;
            }
            Event event;
            event.startSample = bounds.first;
            event.endSample = bounds.second;
            event.score = ai.score;
            event.enabled = true;
            event.state = "ai";
            aiEvents.push_back(event);
        }
    }

    if (detectorMode == "dsp") {
        analysis->events = std::move(dspEvents);
    } else if (detectorMode == "ai") {
        analysis->events = std::move(aiEvents);
    } else {
        // Fusione: si parte dalle proposte AI e si aggiungono i candidati DSP
        // che non hanno una sovrapposizione forte. L'utente corregge comunque.
        analysis->events = aiEvents;
        for (const Event& candidate : dspEvents) {
            bool overlaps = false;
            for (const Event& accepted : analysis->events) {
                const int64_t from = std::max(candidate.startSample, accepted.startSample);
                const int64_t to = std::min(candidate.endSample, accepted.endSample);
                if (to > from) {
                    const int64_t overlap = to - from;
                    const int64_t smaller = std::min(candidate.endSample - candidate.startSample,
                                                     accepted.endSample - accepted.startSample);
                    if (smaller > 0 && overlap * 2 >= smaller) {
                        overlaps = true;
                        break;
                    }
                }
            }
            if (!overlaps && !aiProbabilities.empty()) {
                const int64_t startFrame = candidate.startSample * 100 / buffer.sampleRate;
                const int64_t endFrame = candidate.endSample * 100 / buffer.sampleRate;
                float maxProbability = 0.0f;
                for (int64_t frame = std::max<int64_t>(0, startFrame);
                     frame < std::min<int64_t>(static_cast<int64_t>(aiProbabilities.size()), endFrame);
                     ++frame) {
                    maxProbability = std::max(maxProbability,
                        aiProbabilities[static_cast<size_t>(frame)]);
                }
                if (maxProbability < settings.fusionAiFloor) overlaps = true;
            }
            if (!overlaps) analysis->events.push_back(candidate);
        }
    }

    std::sort(analysis->events.begin(), analysis->events.end(),
              [](const Event& a, const Event& b) { return a.startSample < b.startSample; });

    for (Event& event : analysis->events) {
        auto bounds = clampEvent(event.startSample, event.endSample);
        event.startSample = bounds.first;
        event.endSample = bounds.second;
        if (event.endSample - event.startSample <
            static_cast<int64_t>(buffer.sampleRate * 0.02)) {
            event.startSample = event.endSample; // verra' filtrato sotto
        }
    }
    analysis->events.erase(
        std::remove_if(analysis->events.begin(), analysis->events.end(),
                       [](const Event& e) { return e.endSample <= e.startSample; }),
        analysis->events.end());

    return true;
}

namespace {

struct SampleRange {
    int64_t start = 0;
    int64_t end = 0;
};

void subtractRange(std::vector<SampleRange>& ranges, int64_t start, int64_t end) {
    std::vector<SampleRange> next;
    for (const SampleRange& range : ranges) {
        if (end <= range.start || start >= range.end) {
            next.push_back(range);
            continue;
        }
        if (start > range.start) next.push_back({range.start, start});
        if (end < range.end) next.push_back({end, range.end});
    }
    ranges.swap(next);
}

void smoothJoin(AudioBuffer& audio, int64_t outputPosition,
                int64_t fadeFrames) {
    if (audio.channels <= 0 || fadeFrames <= 0) return;
    const int64_t frames = audio.frameCount();
    fadeFrames = std::min(fadeFrames, std::min(outputPosition, frames - outputPosition));
    if (fadeFrames <= 1) return;
    for (int64_t i = 0; i < fadeFrames; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(fadeFrames - 1);
        const float leftGain = static_cast<float>(0.5 * (1.0 + std::cos(kPi * t)));
        const float rightGain = static_cast<float>(0.5 * (1.0 - std::cos(kPi * t)));
        const int64_t leftFrame = outputPosition - fadeFrames + i;
        const int64_t rightFrame = outputPosition + i;
        for (int channel = 0; channel < audio.channels; ++channel) {
            audio.samples[static_cast<size_t>(leftFrame) * audio.channels + channel] *= leftGain;
            audio.samples[static_cast<size_t>(rightFrame) * audio.channels + channel] *= rightGain;
        }
    }
}

void applyEventGain(AudioBuffer& audio, const Event& event, float reductionDb) {
    const int64_t frames = audio.frameCount();
    const int64_t start = std::max<int64_t>(0, event.startSample);
    const int64_t end = std::min<int64_t>(frames, event.endSample);
    if (end <= start) return;
    const int64_t fade = std::max<int64_t>(1, static_cast<int64_t>(
        std::llround(event.fadeMs * audio.sampleRate / 1000.0)));
    const int64_t fadeIn = std::min<int64_t>(fade, start);
    const int64_t fadeOut = std::min<int64_t>(fade, frames - end);
    const float factor = std::pow(10.0f, reductionDb / 20.0f);
    for (int64_t frame = start; frame < end; ++frame) {
        float gain = factor;
        if (frame < start + fadeIn) {
            const double t = static_cast<double>(frame - start + 1) / fadeIn;
            gain = factor + (1.0f - factor) * static_cast<float>(0.5 * (1.0 + std::cos(kPi * t)));
        } else if (frame >= end - fadeOut) {
            const double t = static_cast<double>(frame - (end - fadeOut)) / fadeOut;
            gain = factor + (1.0f - factor) * static_cast<float>(0.5 * (1.0 - std::cos(kPi * t)));
        }
        for (int channel = 0; channel < audio.channels; ++channel) {
            audio.samples[static_cast<size_t>(frame) * audio.channels + channel] *= gain;
        }
    }
}

} // namespace

bool applyEditPlan(const AudioBuffer& original, const EditPlan& plan,
                   EditResult* result, std::string* error) {
    if (!result) {
        if (error) *error = "risultato nullo";
        return false;
    }
    if (original.empty()) {
        if (error) *error = "audio sorgente vuoto";
        return false;
    }
    if (plan.sampleRate > 0 && plan.sampleRate != original.sampleRate) {
        if (error) *error = "sample rate del piano diverso dal WAV";
        return false;
    }
    if (plan.channels > 0 && plan.channels != original.channels) {
        if (error) *error = "numero canali del piano diverso dal WAV";
        return false;
    }

    result->audio = original;
    result->map.originalFrames = original.frameCount();
    result->markers = plan.markers;
    result->mappedMarkers.clear();
    result->operations.clear();
    result->removedSamples = 0;
    result->appliedEvents = 0;
    result->rejectedEvents = 0;

    std::vector<Event> approved;
    for (const Event& event : plan.events) {
        if (!event.enabled || !event.approved) continue;
        if (event.startSample < 0 || event.endSample > original.frameCount() ||
            event.endSample <= event.startSample) {
            EditOperationResult rejected;
            rejected.event = event;
            rejected.note = "intervallo fuori dai limiti o vuoto";
            result->operations.push_back(rejected);
            ++result->rejectedEvents;
            continue;
        }
        if (event.mode == EditMode::Halve &&
            (event.keepFraction < 0.0 || event.keepFraction > 1.0)) {
            EditOperationResult rejected;
            rejected.event = event;
            rejected.note = "percentuale di dimezzamento non valida";
            result->operations.push_back(rejected);
            ++result->rejectedEvents;
            continue;
        }
        approved.push_back(event);
    }

    // Tagli e dimezzamenti: si applicano da destra a sinistra.
    std::vector<Event> timeEvents;
    for (const Event& event : approved) {
        if (event.mode != EditMode::Attenuate) timeEvents.push_back(event);
    }
    std::sort(timeEvents.begin(), timeEvents.end(),
              [](const Event& a, const Event& b) { return a.startSample < b.startSample; });
    for (size_t i = 1; i < timeEvents.size(); ++i) {
        if (timeEvents[i].startSample < timeEvents[i - 1].endSample) {
            if (error) *error = "due interventi di timeline si sovrappongono";
            return false;
        }
    }

    std::vector<SampleRange> kept = {{0, original.frameCount()}};
    int64_t removedTotal = 0;
    // Le operazioni di timeline sono pianificate prima e applicate da destra
    // a sinistra: gli intervalli a sinistra mantengono le coordinate originali.
    for (auto it = timeEvents.rbegin(); it != timeEvents.rend(); ++it) {
        const Event& event = *it;
        int64_t removeStart = event.startSample;
        int64_t removeEnd = event.endSample;
        if (event.mode == EditMode::Halve) {
            const int64_t length = event.endSample - event.startSample;
            const int64_t keep = static_cast<int64_t>(std::llround(length * event.keepFraction));
            const int64_t head = keep / 2;
            const int64_t tail = keep - head;
            removeStart = event.startSample + head;
            removeEnd = event.endSample - tail;
        }
        if (removeEnd > removeStart) {
            subtractRange(kept, removeStart, removeEnd);
            removedTotal += removeEnd - removeStart;
        }
    }

    result->audio.samples.clear();
    result->audio.channels = original.channels;
    result->audio.sampleRate = original.sampleRate;
    result->map.segments.clear();
    int64_t outputFrames = 0;
    const int64_t maxFade = static_cast<int64_t>(std::llround(
        plan.settings.fadeMs * original.sampleRate / 1000.0));
    for (size_t i = 0; i < kept.size(); ++i) {
        const SampleRange& range = kept[i];
        const int64_t length = range.end - range.start;
        if (length <= 0) continue;
        const int64_t outStart = outputFrames;
        result->audio.samples.insert(
            result->audio.samples.end(),
            original.samples.begin() + static_cast<std::ptrdiff_t>(range.start * original.channels),
            original.samples.begin() + static_cast<std::ptrdiff_t>(range.end * original.channels));
        outputFrames += length;
        if (i > 0 && maxFade > 0) smoothJoin(result->audio, outStart,
                                             std::min<int64_t>(maxFade, maxFade));
        TimeMapSegment segment;
        segment.originalStart = range.start;
        segment.originalEnd = range.end;
        segment.editedStart = outStart;
        segment.editedEnd = outputFrames;
        result->map.segments.push_back(segment);
    }
    result->map.editedFrames = outputFrames;
    result->removedSamples = original.frameCount() - outputFrames;
    if (outputFrames <= 0) {
        if (error) *error = "il piano rimuove tutto l'audio";
        return false;
    }

    // Attenuazioni: si applicano dopo la timeline, sulle coordinate mappate.
    for (const Event& event : approved) {
        if (event.mode != EditMode::Attenuate) continue;
        bool removedStart = false;
        bool removedEnd = false;
        Event mapped = event;
        mapped.startSample = result->map.mapOriginal(event.startSample, &removedStart);
        mapped.endSample = result->map.mapOriginal(event.endSample, &removedEnd);
        if (mapped.endSample <= mapped.startSample) {
            EditOperationResult operation;
            operation.event = event;
            operation.note = "intervallo rimosso dal taglio";
            result->operations.push_back(operation);
            ++result->rejectedEvents;
            continue;
        }
        applyEventGain(result->audio, mapped, plan.settings.reductionDb);
        EditOperationResult operation;
        operation.event = event;
        operation.applied = true;
        operation.removedSamples = 0;
        operation.editedStart = mapped.startSample;
        result->operations.push_back(operation);
        ++result->appliedEvents;
    }

    for (const Event& event : timeEvents) {
        int64_t removeStart = event.startSample;
        int64_t removeEnd = event.endSample;
        if (event.mode == EditMode::Halve) {
            const int64_t length = event.endSample - event.startSample;
            const int64_t keep = static_cast<int64_t>(std::llround(length * event.keepFraction));
            const int64_t head = keep / 2;
            const int64_t tail = keep - head;
            removeStart = event.startSample + head;
            removeEnd = event.endSample - tail;
        }
        EditOperationResult operation;
        operation.event = event;
        operation.removedSamples = std::max<int64_t>(0, removeEnd - removeStart);
        operation.editedStart = result->map.mapOriginal(event.startSample);
        operation.applied = true;
        result->operations.push_back(operation);
        ++result->appliedEvents;
    }

    for (const TimelineMarker& marker : plan.markers) {
        bool removed = false;
        bool removedEnd = false;
        TimelineMarker mapped = marker;
        mapped.timeSample = result->map.mapOriginal(marker.timeSample, &removed);
        if (marker.isRegion) {
            mapped.endSample = result->map.mapOriginal(marker.endSample, &removedEnd);
            if (mapped.endSample < mapped.timeSample) mapped.endSample = mapped.timeSample;
        } else {
            mapped.endSample = mapped.timeSample;
        }
        if (removed || removedEnd) mapped.name += " [dentro taglio]";
        result->mappedMarkers.push_back(mapped);
    }

    (void)removedTotal;
    return true;
}

void applyAttenuation(AudioBuffer& audio, const std::vector<Event>& events,
                      const Settings& settings) {
    if (audio.empty() || audio.channels <= 0) return;
    const int64_t frames = audio.frameCount();
    const double sr = static_cast<double>(audio.sampleRate);
    const int64_t fadeFrames = std::max<int64_t>(
        1, static_cast<int64_t>(std::llround(settings.fadeMs * sr / 1000.0)));
    const float factor = std::pow(10.0f, settings.reductionDb / 20.0f);

    std::vector<float> gain(static_cast<size_t>(frames), 1.0f);

    for (const Event& event : events) {
        if (!event.enabled || !event.approved || event.mode != EditMode::Attenuate) continue;
        int64_t start = std::max<int64_t>(0, event.startSample);
        int64_t end = std::min<int64_t>(frames, event.endSample);
        if (end <= start) continue;

        const int64_t fadeIn = std::min<int64_t>(fadeFrames, start);
        const int64_t fadeOut = std::min<int64_t>(fadeFrames, frames - end);

        // Rampa di ingresso: da 1.0 a factor.
        for (int64_t i = 0; i < fadeIn; ++i) {
            const int64_t frame = start - fadeIn + i;
            const double t = static_cast<double>(i + 1) / static_cast<double>(fadeIn);
            const double ramp = 0.5 * (1.0 + std::cos(kPi * t)); // 1 -> 0
            const float g = factor + (1.0f - factor) * static_cast<float>(ramp);
            gain[static_cast<size_t>(frame)] = std::min(gain[static_cast<size_t>(frame)], g);
        }
        for (int64_t frame = start; frame < end; ++frame) {
            gain[static_cast<size_t>(frame)] = std::min(gain[static_cast<size_t>(frame)], factor);
        }
        // Rampa di uscita: da factor a 1.0.
        for (int64_t i = 0; i < fadeOut; ++i) {
            const int64_t frame = end + i;
            const double t = static_cast<double>(i) / static_cast<double>(fadeOut);
            const double ramp = 0.5 * (1.0 - std::cos(kPi * t)); // 0 -> 1
            const float g = factor + (1.0f - factor) * static_cast<float>(ramp);
            gain[static_cast<size_t>(frame)] = std::min(gain[static_cast<size_t>(frame)], g);
        }
    }

    for (int64_t frame = 0; frame < frames; ++frame) {
        const float g = gain[static_cast<size_t>(frame)];
        if (g >= 1.0f) continue;
        for (int channel = 0; channel < audio.channels; ++channel) {
            const size_t index = static_cast<size_t>(frame) * audio.channels + channel;
            audio.samples[index] *= g;
        }
    }
}

double rmsDb(const AudioBuffer& audio, int64_t startSample, int64_t endSample,
             int channels) {
    if (audio.empty() || channels <= 0) return -160.0;
    const int64_t frames = audio.frameCount();
    startSample = std::max<int64_t>(0, startSample);
    endSample = std::min<int64_t>(frames, endSample);
    if (endSample <= startSample) return -160.0;

    double sum = 0.0;
    int64_t count = 0;
    for (int64_t frame = startSample; frame < endSample; ++frame) {
        for (int channel = 0; channel < channels; ++channel) {
            const double value = audio.samples[static_cast<size_t>(frame) * channels + channel];
            sum += value * value;
            ++count;
        }
    }
    if (count == 0) return -160.0;
    const double mean = sum / static_cast<double>(count);
    return mean > 1e-20 ? 10.0 * std::log10(mean) : -160.0;
}

bool processFile(const std::string& inputPath,
                 const std::string& outputDirectory,
                 const Settings& settings,
                 Report* report,
                 std::string* error) {
    if (!report) {
        if (error) *error = "report nullo";
        return false;
    }
    const auto startTime = std::chrono::steady_clock::now();

    AudioBuffer original;
    if (!readWav(inputPath, original, error)) return false;
    if (original.empty()) {
        if (error) *error = "WAV vuoto";
        return false;
    }

    WavInfo info;
    if (!probeWav(inputPath, info, error)) return false;

    Analysis analysis;
    if (!analyzeFile(inputPath, settings, &analysis, error)) return false;

    const std::filesystem::path inputFs = std::filesystem::u8path(inputPath);
    const std::filesystem::path outDir = std::filesystem::u8path(outputDirectory);
    if (!ensureDirectory(outputDirectory, error)) return false;
    const std::filesystem::path outputFs =
        outDir / (inputFs.stem().string() + "_breathclick.wav");
    std::error_code pathError;
    const std::filesystem::path inputAbs = std::filesystem::absolute(inputFs, pathError);
    const std::filesystem::path outputAbs = std::filesystem::absolute(outputFs, pathError);
    if (!pathError && inputAbs == outputAbs) {
        if (error) *error = "il file di uscita coinciderebbe con l'originale";
        return false;
    }

    for (Event& event : analysis.events) event.approved = true;
    AudioBuffer processed = original;
    applyAttenuation(processed, analysis.events, settings);

    const WavFormat format = chooseFormat(info);
    if (!writeWav(outputFs.u8string(), processed, format, error)) return false;

    report->analysis = analysis;
    report->outputPath = outputFs.u8string();
    report->settings = settings;
    report->metrics.clear();
    report->processedEvents = 0;
    report->skippedEvents = 0;

    std::string outputHashError;
    if (!sha256File(report->outputPath, report->outputSha256, &outputHashError)) {
        report->outputSha256 = "non-calcolato: " + outputHashError;
    }

    // Concentra la misura nella parte centrale del respiro, lontana dalle
    // rampe: li' l'attenuazione deve essere quella nominale.
    for (const Event& event : analysis.events) {
        if (!event.enabled) {
            ++report->skippedEvents;
            continue;
        }
        const int64_t length = event.endSample - event.startSample;
        if (length <= 0) continue;
        const int64_t margin = std::max<int64_t>(1, length / 4);
        const int64_t start = event.startSample + margin;
        const int64_t end = event.endSample - margin;
        if (end <= start) continue;

        EventMetric metric;
        metric.startSample = event.startSample;
        metric.endSample = event.endSample;
        metric.rmsBeforeDb = rmsDb(original, start, end, original.channels);
        metric.rmsAfterDb = rmsDb(processed, start, end, original.channels);
        metric.deltaDb = metric.rmsAfterDb - metric.rmsBeforeDb;
        report->metrics.push_back(metric);
        ++report->processedEvents;
    }

    // Fuori dagli intervalli trattati il segnale deve restare invariato.
    double sumBefore = 0.0;
    double sumAfter = 0.0;
    int64_t outsideFrames = 0;
    std::vector<char> inside(static_cast<size_t>(original.frameCount()), 0);
    const int64_t fadeFrames = std::max<int64_t>(
        1, static_cast<int64_t>(std::llround(settings.fadeMs * original.sampleRate / 1000.0)));
    for (const Event& event : analysis.events) {
        if (!event.enabled) continue;
        const int64_t from = std::max<int64_t>(0, event.startSample - fadeFrames);
        const int64_t to = std::min<int64_t>(original.frameCount(), event.endSample + fadeFrames);
        for (int64_t frame = from; frame < to; ++frame) inside[static_cast<size_t>(frame)] = 1;
    }
    double maxDelta = 0.0;
    double sumDelta = 0.0;
    int64_t windows = 0;
    for (int64_t frame = 0; frame < original.frameCount(); ++frame) {
        if (inside[static_cast<size_t>(frame)]) continue;
        for (int channel = 0; channel < original.channels; ++channel) {
            const size_t index = static_cast<size_t>(frame) * original.channels + channel;
            const double before = original.samples[index];
            const double after = processed.samples[index];
            sumBefore += before * before;
            sumAfter += after * after;
            ++outsideFrames;
        }
        if (frame % 480 == 0) {
            const int64_t windowEnd = std::min(frame + 480, original.frameCount());
            bool windowInside = false;
            for (int64_t check = frame; check < windowEnd; ++check) {
                if (inside[static_cast<size_t>(check)]) {
                    windowInside = true;
                    break;
                }
            }
            if (!windowInside) {
                const double b = rmsDb(original, frame, windowEnd, original.channels);
                const double a = rmsDb(processed, frame, windowEnd, original.channels);
                if (b > -120.0) {
                    const double delta = std::abs(a - b);
                    maxDelta = std::max(maxDelta, delta);
                    sumDelta += delta;
                    ++windows;
                }
            }
        }
    }
    (void)outsideFrames;
    report->outsideMaxDeltaDb = maxDelta;
    report->outsideMeanDeltaDb = windows > 0 ? sumDelta / static_cast<double>(windows) : 0.0;

    const auto endTime = std::chrono::steady_clock::now();
    report->processingSeconds =
        std::chrono::duration<double>(endTime - startTime).count();
    report->error.clear();
    return true;
}

bool processFolder(const std::string& inputDirectory,
                   const std::string& outputDirectory,
                   const Settings& settings,
                   const std::string& batchReportPath,
                   std::vector<Report>* reports,
                   std::string* error) {
    std::error_code ec;
    const std::filesystem::path root = std::filesystem::u8path(inputDirectory);
    if (!std::filesystem::is_directory(root, ec)) {
        if (error) *error = "cartella di ingresso non trovata";
        return false;
    }
    if (!ensureDirectory(outputDirectory, error)) return false;

    std::vector<std::filesystem::path> files;
    const std::filesystem::path outputAbs =
        std::filesystem::absolute(std::filesystem::u8path(outputDirectory), ec).lexically_normal();
    for (auto it = std::filesystem::recursive_directory_iterator(root, ec);
         it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        const auto candidate = std::filesystem::absolute(it->path(), ec).lexically_normal();
        if (!ec && it->is_directory(ec)) {
            const std::string dirName = it->path().filename().u8string();
            if (candidate == outputAbs ||
                dirName.rfind("breathclick_out", 0) == 0) {
                it.disable_recursion_pending();
                continue;
            }
        }
        if (!it->is_regular_file(ec)) continue;
        std::string extension = it->path().extension().u8string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension == ".wav") files.push_back(it->path());
    }
    std::sort(files.begin(), files.end());

    std::vector<Report> local;
    std::ostringstream errors;
    for (const auto& file : files) {
        Report report;
        std::string fileError;
        if (!processFile(file.u8string(), outputDirectory, settings, &report, &fileError)) {
            errors << file.u8string() << ": " << fileError << "\n";
            continue;
        }
        const std::filesystem::path reportBase =
            std::filesystem::u8path(outputDirectory) / (file.stem().string() + ".report.json");
        std::string reportError;
        writeReportJson(reportBase.u8string(), report, &reportError);
        local.push_back(std::move(report));
    }

    if (reports) *reports = local;

    if (!batchReportPath.empty()) {
        std::ofstream out(std::filesystem::u8path(batchReportPath), std::ios::binary);
        if (out) {
            out << "{\n  \"schema\": 1,\n  \"input_directory\": \""
                << jsonEscape(inputDirectory) << "\",\n"
                << "  \"output_directory\": \"" << jsonEscape(outputDirectory) << "\",\n"
                << "  \"files\": " << local.size() << ",\n"
                << "  \"errors\": \"" << jsonEscape(errors.str()) << "\",\n"
                << "  \"reports\": [\n";
            for (size_t i = 0; i < local.size(); ++i) {
                out << "    \"" << jsonEscape(local[i].outputPath) << "\"";
                if (i + 1 < local.size()) out << ",";
                out << "\n";
            }
            out << "  ]\n}\n";
        }
    }

    if (local.empty()) {
        if (error) *error = errors.str().empty() ? "nessun WAV trovato" : errors.str();
        return false;
    }
    return true;
}

namespace {

const char* findKeyIn(const std::string& object, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    const size_t pos = object.find(needle);
    if (pos == std::string::npos) return nullptr;
    return std::strchr(object.c_str() + pos + needle.size(), ':');
}

const char* skipJsonSpace(const char* p) {
    while (p && *p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    return p;
}

bool readObjectString(const std::string& object, const std::string& key,
                      std::string& out) {
    const char* p = findKeyIn(object, key);
    if (!p) return false;
    p = skipJsonSpace(p + 1);
    if (*p != '"') return false;
    ++p;
    out.clear();
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) {
            ++p;
            switch (*p) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                default: out += *p; break;
            }
        } else {
            out += *p;
        }
        ++p;
    }
    return *p == '"';
}

bool readObjectNumber(const std::string& object, const std::string& key,
                      double& out) {
    const char* p = findKeyIn(object, key);
    if (!p) return false;
    p = skipJsonSpace(p + 1);
    char* end = nullptr;
    out = std::strtod(p, &end);
    return end != p;
}

bool readObjectBool(const std::string& object, const std::string& key, bool& out) {
    const char* p = findKeyIn(object, key);
    if (!p) return false;
    p = skipJsonSpace(p + 1);
    if (std::strncmp(p, "true", 4) == 0) { out = true; return true; }
    if (std::strncmp(p, "false", 5) == 0) { out = false; return true; }
    return false;
}

std::vector<std::string> objectArray(const std::string& json, const std::string& key) {
    std::vector<std::string> result;
    const size_t arrayPos = json.find("\"" + key + "\"");
    if (arrayPos == std::string::npos) return result;
    const size_t bracket = json.find('[', arrayPos);
    if (bracket == std::string::npos) return result;
    std::string current;
    int depth = 0;
    bool inString = false;
    for (size_t i = bracket + 1; i < json.size(); ++i) {
        const char c = json[i];
        if (inString) {
            current += c;
            if (c == '\\' && i + 1 < json.size()) current += json[++i];
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') {
            inString = true;
            current += c;
        } else if (c == '{') {
            if (depth == 0) current.clear();
            ++depth;
            current += c;
        } else if (c == '}') {
            --depth;
            current += c;
            if (depth == 0) result.push_back(current);
        } else if (depth > 0) {
            current += c;
        } else if (c == ']') {
            break;
        }
    }
    return result;
}

} // namespace

namespace {

uint16_t readLe16(const unsigned char* data) {
    return static_cast<uint16_t>(data[0] | (static_cast<uint16_t>(data[1]) << 8));
}

uint32_t readLe32(const unsigned char* data) {
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}

void writeLe16(std::ofstream& out, uint16_t value) {
    const unsigned char bytes[2] = {
        static_cast<unsigned char>(value & 0xFF),
        static_cast<unsigned char>((value >> 8) & 0xFF)};
    out.write(reinterpret_cast<const char*>(bytes), 2);
}

void writeLe32(std::ofstream& out, uint32_t value) {
    const unsigned char bytes[4] = {
        static_cast<unsigned char>(value & 0xFF),
        static_cast<unsigned char>((value >> 8) & 0xFF),
        static_cast<unsigned char>((value >> 16) & 0xFF),
        static_cast<unsigned char>((value >> 24) & 0xFF)};
    out.write(reinterpret_cast<const char*>(bytes), 4);
}

void encodeStudioSample(unsigned char* out, float value, int bits, bool isFloat) {
    value = std::max(-1.0f, std::min(1.0f, value));
    if (isFloat) {
        std::memcpy(out, &value, sizeof(float));
    } else if (bits == 16) {
        const int32_t scaled = static_cast<int32_t>(std::lround(value * 32767.0f));
        const uint16_t raw = static_cast<uint16_t>(std::max(-32768, std::min(32767, scaled)));
        out[0] = static_cast<unsigned char>(raw & 0xFF);
        out[1] = static_cast<unsigned char>((raw >> 8) & 0xFF);
    } else {
        const int32_t scaled = static_cast<int32_t>(std::lround(value * 8388607.0f));
        const int32_t clamped = std::max(-8388608, std::min(8388607, scaled));
        out[0] = static_cast<unsigned char>(clamped & 0xFF);
        out[1] = static_cast<unsigned char>((clamped >> 8) & 0xFF);
        out[2] = static_cast<unsigned char>((clamped >> 16) & 0xFF);
    }
}

} // namespace

bool writeWavWithMetadata(const std::string& sourcePath,
                          const std::string& outputPath,
                          const AudioBuffer& audio,
                          WavFormat format,
                          std::string* error) {
    const int bits = format == WavFormat::Pcm16 ? 16 : (format == WavFormat::Pcm24 ? 24 : 32);
    const bool isFloat = format == WavFormat::Float32;
    const int channels = std::max(1, audio.channels);
    const int sampleRate = std::max(1, audio.sampleRate);
    const int64_t frames = audio.frameCount();
    const int bytesPerSample = bits / 8;
    const uint64_t dataBytes = static_cast<uint64_t>(frames) *
                               static_cast<uint64_t>(channels * bytesPerSample);
    if (dataBytes > 0xFFFFFFFFull) {
        if (error) *error = "WAV troppo grande per RIFF";
        return false;
    }

    std::vector<unsigned char> metadata;
    std::ifstream source(std::filesystem::u8path(sourcePath), std::ios::binary);
    if (source) {
        std::vector<unsigned char> header(12);
        source.read(reinterpret_cast<char*>(header.data()), 12);
        if (source && std::memcmp(header.data(), "RIFF", 4) == 0 &&
            std::memcmp(header.data() + 8, "WAVE", 4) == 0) {
            while (source) {
                unsigned char chunk[8] = {};
                source.read(reinterpret_cast<char*>(chunk), 8);
                if (source.gcount() != 8) break;
                const uint32_t size = readLe32(chunk + 4);
                if (std::memcmp(chunk, "fmt ", 4) == 0 ||
                    std::memcmp(chunk, "data", 4) == 0 ||
                    std::memcmp(chunk, "JUNK", 4) == 0) {
                    source.seekg(static_cast<std::streamoff>(size + (size & 1u)),
                                 std::ios::cur);
                    continue;
                }
                metadata.insert(metadata.end(), chunk, chunk + 8);
                const size_t start = metadata.size();
                metadata.resize(start + size + (size & 1u), 0);
                source.read(reinterpret_cast<char*>(metadata.data() + start), size);
                if (!source) break;
            }
        }
    }

    std::ofstream out(std::filesystem::u8path(outputPath), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il WAV di uscita";
        return false;
    }
    out.write("RIFF", 4);
    writeLe32(out, 0);
    out.write("WAVE", 4);
    if (!metadata.empty()) {
        out.write(reinterpret_cast<const char*>(metadata.data()),
                  static_cast<std::streamsize>(metadata.size()));
    }

    const uint32_t fmtSize = 16;
    out.write("fmt ", 4);
    writeLe32(out, fmtSize);
    writeLe16(out, isFloat ? 3 : 1);
    writeLe16(out, static_cast<uint16_t>(channels));
    writeLe32(out, static_cast<uint32_t>(sampleRate));
    const uint32_t byteRate = static_cast<uint32_t>(sampleRate * channels * bytesPerSample);
    writeLe32(out, byteRate);
    writeLe16(out, static_cast<uint16_t>(channels * bytesPerSample));
    writeLe16(out, static_cast<uint16_t>(bits));

    out.write("data", 4);
    writeLe32(out, static_cast<uint32_t>(dataBytes));
    std::vector<unsigned char> frame(static_cast<size_t>(channels * bytesPerSample));
    for (int64_t i = 0; i < frames; ++i) {
        for (int channel = 0; channel < channels; ++channel) {
            encodeStudioSample(frame.data() + channel * bytesPerSample,
                               audio.samples[static_cast<size_t>(i) * audio.channels + channel],
                               bits, isFloat);
        }
        out.write(reinterpret_cast<const char*>(frame.data()),
                  static_cast<std::streamsize>(frame.size()));
    }
    const std::streampos end = out.tellp();
    const uint32_t riffSize = static_cast<uint32_t>(end - std::streampos(8));
    out.seekp(4, std::ios::beg);
    writeLe32(out, riffSize);
    out.close();
    return true;
}

bool writeEditPlanJson(const std::string& path, const EditPlan& plan,
                       std::string* error) {
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il piano";
        return false;
    }
    out << "{\n  \"schema\": 2,\n"
        << "  \"source\": \"" << jsonEscape(plan.sourcePath) << "\",\n"
        << "  \"sample_rate\": " << plan.sampleRate << ",\n"
        << "  \"channels\": " << plan.channels << ",\n"
        << "  \"reduction_db\": " << plan.settings.reductionDb << ",\n"
        << "  \"fade_ms\": " << plan.settings.fadeMs << ",\n"
        << "  \"detector\": \"" << jsonEscape(plan.settings.detector) << "\",\n"
        << "  \"events\": [\n";
    for (size_t i = 0; i < plan.events.size(); ++i) {
        const Event& event = plan.events[i];
        out << "    {\"start\": " << event.startSample
            << ", \"end\": " << event.endSample
            << ", \"score\": " << event.score
            << ", \"enabled\": " << (event.enabled ? "true" : "false")
            << ", \"approved\": " << (event.approved ? "true" : "false")
            << ", \"state\": \"" << jsonEscape(event.state) << "\""
            << ", \"mode\": \"" << editModeName(event.mode) << "\""
            << ", \"keep_fraction\": " << event.keepFraction
            << ", \"fade_ms\": " << event.fadeMs << "}";
        if (i + 1 < plan.events.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n  \"markers\": [\n";
    for (size_t i = 0; i < plan.markers.size(); ++i) {
        const TimelineMarker& marker = plan.markers[i];
        out << "    {\"time\": " << marker.timeSample
            << ", \"end\": " << marker.endSample
            << ", \"is_region\": " << (marker.isRegion ? "true" : "false")
            << ", \"name\": \"" << jsonEscape(marker.name) << "\"}";
        if (i + 1 < plan.markers.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return true;
}

bool writeEditReportJson(const std::string& path, const EditPlan& plan,
                         const EditResult& result, const std::string& outputPath,
                         std::string* error) {
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il report del piano";
        return false;
    }
    const double sr = std::max(1, plan.sampleRate);
    out << "{\n  \"schema\": 2,\n"
        << "  \"source\": \"" << jsonEscape(plan.sourcePath) << "\",\n"
        << "  \"output\": \"" << jsonEscape(outputPath) << "\",\n"
        << "  \"sample_rate\": " << plan.sampleRate << ",\n"
        << "  \"channels\": " << plan.channels << ",\n"
        << "  \"original_frames\": " << result.map.originalFrames << ",\n"
        << "  \"edited_frames\": " << result.map.editedFrames << ",\n"
        << "  \"removed_samples\": " << result.removedSamples << ",\n"
        << "  \"removed_seconds\": " << std::setprecision(9)
        << (static_cast<double>(result.removedSamples) / sr) << ",\n"
        << "  \"applied_events\": " << result.appliedEvents << ",\n"
        << "  \"rejected_events\": " << result.rejectedEvents << ",\n"
        << "  \"operations\": [\n";
    for (size_t i = 0; i < result.operations.size(); ++i) {
        const EditOperationResult& op = result.operations[i];
        out << "    {\"start\": " << op.event.startSample
            << ", \"end\": " << op.event.endSample
            << ", \"mode\": \"" << editModeName(op.event.mode) << "\""
            << ", \"applied\": " << (op.applied ? "true" : "false")
            << ", \"edited_start\": " << op.editedStart
            << ", \"removed_samples\": " << op.removedSamples
            << ", \"note\": \"" << jsonEscape(op.note) << "\"}";
        if (i + 1 < result.operations.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n  \"time_map\": [\n";
    for (size_t i = 0; i < result.map.segments.size(); ++i) {
        const TimeMapSegment& seg = result.map.segments[i];
        out << "    {\"original_start\": " << seg.originalStart
            << ", \"original_end\": " << seg.originalEnd
            << ", \"edited_start\": " << seg.editedStart
            << ", \"edited_end\": " << seg.editedEnd << "}";
        if (i + 1 < result.map.segments.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n  \"markers\": [\n";
    for (size_t i = 0; i < result.mappedMarkers.size(); ++i) {
        const TimelineMarker& marker = result.mappedMarkers[i];
        out << "    {\"time\": " << marker.timeSample
            << ", \"end\": " << marker.endSample
            << ", \"is_region\": " << (marker.isRegion ? "true" : "false")
            << ", \"name\": \"" << jsonEscape(marker.name) << "\"}";
        if (i + 1 < result.mappedMarkers.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return true;
}

bool loadEditPlanJson(const std::string& path, EditPlan* plan,
                      std::string* error) {
    if (!plan) return false;
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    if (!in) {
        if (error) *error = "piano non apribile";
        return false;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    const std::string json = buffer.str();
    plan->schema = 2;
    if (!readObjectString(json, "source", plan->sourcePath)) {
        if (error) *error = "piano senza campo source";
        return false;
    }
    double number = 0.0;
    if (readObjectNumber(json, "sample_rate", number)) plan->sampleRate = static_cast<int>(number);
    if (readObjectNumber(json, "channels", number)) plan->channels = static_cast<int>(number);
    if (readObjectNumber(json, "reduction_db", number)) plan->settings.reductionDb = static_cast<float>(number);
    if (readObjectNumber(json, "fade_ms", number)) plan->settings.fadeMs = number;
    readObjectString(json, "detector", plan->settings.detector);

    plan->events.clear();
    for (const std::string& object : objectArray(json, "events")) {
        Event event;
        if (readObjectNumber(object, "start", number)) event.startSample = static_cast<int64_t>(number);
        if (readObjectNumber(object, "end", number)) event.endSample = static_cast<int64_t>(number);
        if (readObjectNumber(object, "score", number)) event.score = static_cast<float>(number);
        readObjectBool(object, "enabled", event.enabled);
        readObjectBool(object, "approved", event.approved);
        readObjectString(object, "state", event.state);
        std::string mode;
        if (readObjectString(object, "mode", mode)) editModeFromName(mode, &event.mode);
        if (readObjectNumber(object, "keep_fraction", number)) event.keepFraction = number;
        if (readObjectNumber(object, "fade_ms", number)) event.fadeMs = number;
        plan->events.push_back(event);
    }
    plan->markers.clear();
    for (const std::string& object : objectArray(json, "markers")) {
        TimelineMarker marker;
        if (readObjectNumber(object, "time", number)) marker.timeSample = static_cast<int64_t>(number);
        if (readObjectNumber(object, "end", number)) marker.endSample = static_cast<int64_t>(number);
        readObjectBool(object, "is_region", marker.isRegion);
        readObjectString(object, "name", marker.name);
        plan->markers.push_back(marker);
    }
    return true;
}

bool writeAnalysisJson(const std::string& path, const Analysis& analysis,
                       std::string* error) {
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il report";
        return false;
    }
    out << "{\n  \"schema\": 1,\n"
        << "  \"file\": \"" << jsonEscape(analysis.inputPath) << "\",\n"
        << "  \"sha256\": \"" << analysis.inputSha256 << "\",\n"
        << "  \"sample_rate\": " << analysis.sampleRate << ",\n"
        << "  \"channels\": " << analysis.channels << ",\n"
        << "  \"bits\": " << analysis.bitsPerSample << ",\n"
        << "  \"float\": " << (analysis.isFloat ? "true" : "false") << ",\n"
        << "  \"frames\": " << analysis.frames << ",\n"
        << "  \"duration_s\": " << std::setprecision(6) << analysis.durationSeconds << ",\n"
        << "  \"detector\": \"" << jsonEscape(analysis.detector) << "\",\n"
        << "  \"events\": [\n";
    for (size_t i = 0; i < analysis.events.size(); ++i) {
        const Event& e = analysis.events[i];
        out << "    {\"start_s\": " << std::setprecision(6)
            << static_cast<double>(e.startSample) / analysis.sampleRate
            << ", \"end_s\": " << static_cast<double>(e.endSample) / analysis.sampleRate
            << ", \"score\": " << e.score
            << ", \"enabled\": " << (e.enabled ? "true" : "false")
            << ", \"state\": \"" << jsonEscape(e.state) << "\"}";
        if (i + 1 < analysis.events.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return true;
}

bool writeReportJson(const std::string& path, const Report& report,
                     std::string* error) {
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il report";
        return false;
    }
    out << "{\n  \"schema\": 1,\n"
        << "  \"input\": \"" << jsonEscape(report.analysis.inputPath) << "\",\n"
        << "  \"input_sha256\": \"" << report.analysis.inputSha256 << "\",\n"
        << "  \"output\": \"" << jsonEscape(report.outputPath) << "\",\n"
        << "  \"output_sha256\": \"" << report.outputSha256 << "\",\n"
        << "  \"detector\": \"" << jsonEscape(report.analysis.detector) << "\",\n"
        << "  \"sample_rate\": " << report.analysis.sampleRate << ",\n"
        << "  \"channels\": " << report.analysis.channels << ",\n"
        << "  \"duration_s\": " << std::setprecision(6) << report.analysis.durationSeconds << ",\n"
        << "  \"reduction_db\": " << report.settings.reductionDb << ",\n"
        << "  \"fade_ms\": " << report.settings.fadeMs << ",\n"
        << "  \"processed_events\": " << report.processedEvents << ",\n"
        << "  \"skipped_events\": " << report.skippedEvents << ",\n"
        << "  \"outside_max_delta_db\": " << std::setprecision(6) << report.outsideMaxDeltaDb << ",\n"
        << "  \"outside_mean_delta_db\": " << report.outsideMeanDeltaDb << ",\n"
        << "  \"processing_s\": " << report.processingSeconds << ",\n"
        << "  \"events\": [\n";
    for (size_t i = 0; i < report.metrics.size(); ++i) {
        const EventMetric& m = report.metrics[i];
        out << "    {\"start_s\": " << static_cast<double>(m.startSample) / report.analysis.sampleRate
            << ", \"end_s\": " << static_cast<double>(m.endSample) / report.analysis.sampleRate
            << ", \"rms_before_db\": " << m.rmsBeforeDb
            << ", \"rms_after_db\": " << m.rmsAfterDb
            << ", \"delta_db\": " << m.deltaDb << "}";
        if (i + 1 < report.metrics.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return true;
}

bool writeReportText(const std::string& path, const Report& report,
                     std::string* error) {
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    if (!out) {
        if (error) *error = "impossibile scrivere il report testuale";
        return false;
    }
    out << "BreathClick Studio - report di elaborazione\n";
    out << "input: " << report.analysis.inputPath << "\n";
    out << "output: " << report.outputPath << "\n";
    out << "formato: " << report.analysis.sampleRate << " Hz, "
        << report.analysis.channels << " canali, "
        << report.analysis.bitsPerSample << " bit\n";
    out << "rilevatore: " << report.analysis.detector << "\n";
    out << "eventi applicati: " << report.processedEvents
        << ", saltati: " << report.skippedEvents << "\n";
    out << "attenuazione nominale: " << report.settings.reductionDb << " dB, fade "
        << report.settings.fadeMs << " ms\n";
    out << "scostamento fuori intervalli: medio " << report.outsideMeanDeltaDb
        << " dB, massimo " << report.outsideMaxDeltaDb << " dB\n\n";
    for (size_t i = 0; i < report.metrics.size(); ++i) {
        const EventMetric& m = report.metrics[i];
        out << "evento " << (i + 1) << ": "
            << std::fixed << std::setprecision(3)
            << static_cast<double>(m.startSample) / report.analysis.sampleRate
            << " - " << static_cast<double>(m.endSample) / report.analysis.sampleRate
            << " s, RMS " << m.rmsBeforeDb << " -> " << m.rmsAfterDb
            << " dB (" << m.deltaDb << " dB)\n";
    }
    return true;
}

} // namespace studio
} // namespace bc

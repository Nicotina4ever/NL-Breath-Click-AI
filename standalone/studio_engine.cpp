#include "studio_engine.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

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
    if (detectorMode == "ai" || detectorMode == "fusion") {
        std::vector<AiEvent> detected;
        std::string aiError;
        if (!respiroEnDetect(mono, buffer.sampleRate, settings.modelPath,
                             settings.aiThreshold, &detected, nullptr, &aiError)) {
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
        if (!event.enabled) continue;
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

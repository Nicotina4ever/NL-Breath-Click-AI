#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/edit/wav_io.h"

namespace bc {
namespace studio {

struct Settings {
    float reductionDb = -12.0f;
    double fadeMs = 15.0;
    double prePadMs = 5.0;
    double postPadMs = 10.0;
    float sensitivity = 0.8f;
    float threshold = 0.02f;
    bool detectClicks = false;
    bool useRespiroEn = false;
    float aiThreshold = 0.064f;
    std::string modelPath;
    // "dsp", "ai" oppure "fusion" (unione DSP + Respiro-en).
    std::string detector = "dsp";
};

struct Event {
    int64_t startSample = 0;   // campioni, inizio audio
    int64_t endSample = 0;     // esclusivo
    float score = 0.0f;        // confidenza del rilevatore
    bool enabled = true;       // l'utente puo' disattivare
    std::string state = "proposed"; // proposed | confirmed | rejected | manual
};

struct EventMetric {
    int64_t startSample = 0;
    int64_t endSample = 0;
    double rmsBeforeDb = -160.0;
    double rmsAfterDb = -160.0;
    double deltaDb = 0.0;
};

struct Analysis {
    std::string inputPath;
    std::string inputSha256;
    int sampleRate = 0;
    int channels = 0;
    int bitsPerSample = 0;
    bool isFloat = false;
    int64_t frames = 0;
    double durationSeconds = 0.0;
    std::string detector;
    std::vector<Event> events;
};

struct Report {
    Analysis analysis;
    std::string outputPath;
    std::string outputSha256;
    Settings settings;
    std::vector<EventMetric> metrics;
    double outsideMaxDeltaDb = 0.0;
    double outsideMeanDeltaDb = 0.0;
    int processedEvents = 0;
    int skippedEvents = 0;
    double processingSeconds = 0.0;
    std::string error;
};

bool analyzeFile(const std::string& path,
                 const Settings& settings,
                 Analysis* analysis,
                 std::string* error = nullptr);

bool processFile(const std::string& inputPath,
                 const std::string& outputDirectory,
                 const Settings& settings,
                 Report* report,
                 std::string* error = nullptr);

bool processFolder(const std::string& inputDirectory,
                   const std::string& outputDirectory,
                   const Settings& settings,
                   const std::string& batchReportPath,
                   std::vector<Report>* reports,
                   std::string* error = nullptr);

bool writeAnalysisJson(const std::string& path, const Analysis& analysis,
                       std::string* error = nullptr);
bool writeReportJson(const std::string& path, const Report& report,
                     std::string* error = nullptr);
bool writeReportText(const std::string& path, const Report& report,
                     std::string* error = nullptr);

bool sha256File(const std::string& path, std::string& hex,
                std::string* error = nullptr);

// Riduce di `reductionDb` con rampe a coseno di `fadeMs`. Non modifica
// l'originale: lavora su una copia passata dal chiamante.
void applyAttenuation(AudioBuffer& audio,
                      const std::vector<Event>& events,
                      const Settings& settings);

// Utile al selftest e alla GUI per misurare il risultato.
double rmsDb(const AudioBuffer& audio, int64_t startSample, int64_t endSample,
             int channels);

} // namespace studio
} // namespace bc

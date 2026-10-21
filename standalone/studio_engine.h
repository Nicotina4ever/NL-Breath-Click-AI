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
    // In fusione un candidato solo-DSP viene tenuto solo se Respiro-en ha
    // almeno questa probabilita' sullo stesso intervallo (evita di attenuare
    // parlato che il DSP scambia per respiro).
    float fusionAiFloor = 0.02f;
    std::string modelPath;
    // "dsp", "ai" oppure "fusion" (unione DSP + Respiro-en).
    std::string detector = "dsp";
};

enum class EditMode { Attenuate = 0, Cut = 1, Halve = 2 };

const char* editModeName(EditMode mode);
bool editModeFromName(const std::string& name, EditMode* mode);

// Un evento ha DUE decisioni separate:
//  * `state` e' la classificazione (proposed/ai/confirmed/rejected/manual);
//  * `approved` e' l'approvazione editoriale dell'intervento.
// Un evento puo' essere un respiro vero ma non approvato, o viceversa.
struct Event {
    int64_t startSample = 0;   // campioni, inizio audio
    int64_t endSample = 0;     // esclusivo
    float score = 0.0f;        // confidenza del rilevatore
    bool enabled = true;       // compatibilita': evento mostrato/attivo
    bool approved = false;     // l'utente ha approvato l'intervento
    std::string state = "proposed"; // proposed | ai | confirmed | rejected | manual
    EditMode mode = EditMode::Attenuate;
    double keepFraction = 0.5; // solo Halve
    double fadeMs = 15.0;      // fade/raccordo dell'evento
};

struct TimelineMarker {
    int64_t timeSample = 0;
    int64_t endSample = 0;     // per regioni; 0/uguale per marker
    std::string name;
    bool isRegion = false;
};

struct TimeMapSegment {
    int64_t originalStart = 0;
    int64_t originalEnd = 0;
    int64_t editedStart = 0;
    int64_t editedEnd = 0;
};

class TimeMap {
public:
    std::vector<TimeMapSegment> segments;   // solo intervalli conservati
    int64_t originalFrames = 0;
    int64_t editedFrames = 0;

    int64_t mapOriginal(int64_t sample, bool* removed = nullptr) const;
    int64_t mapEdited(int64_t sample, bool* gap = nullptr) const;
    bool isRemoved(int64_t start, int64_t end) const;
};

struct EditOperationResult {
    Event event;
    int64_t removedSamples = 0;
    int64_t editedStart = 0;
    bool applied = false;
    std::string note;
};

struct EditResult {
    AudioBuffer audio;
    TimeMap map;
    std::vector<TimelineMarker> markers;
    std::vector<TimelineMarker> mappedMarkers;
    std::vector<EditOperationResult> operations;
    int64_t removedSamples = 0;
    int appliedEvents = 0;
    int rejectedEvents = 0;
};

struct EditPlan {
    int schema = 2;
    std::string sourcePath;
    int sampleRate = 0;
    int channels = 0;
    Settings settings;
    std::vector<Event> events;
    std::vector<TimelineMarker> markers;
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

// Applica un piano versionato. Le attenuazioni non cambiano la timeline;
// tagli e dimezzamenti vengono validati, pianificati e applicati da destra
// verso sinistra. Restituisce l'audio nuovo e la TimeMap.
bool applyEditPlan(const AudioBuffer& original, const EditPlan& plan,
                   EditResult* result, std::string* error = nullptr);

bool writeEditPlanJson(const std::string& path, const EditPlan& plan,
                       std::string* error = nullptr);
bool writeEditReportJson(const std::string& path, const EditPlan& plan,
                         const EditResult& result, const std::string& outputPath,
                         std::string* error = nullptr);
bool loadEditPlanJson(const std::string& path, EditPlan* plan,
                      std::string* error = nullptr);

// Scrive il WAV conservando i chunk BWF/iXML/LIST/cue ecc. del sorgente
// (tranne fmt/data, che vengono rigenerati).
bool writeWavWithMetadata(const std::string& sourcePath,
                          const std::string& outputPath,
                          const AudioBuffer& audio,
                          WavFormat format,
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

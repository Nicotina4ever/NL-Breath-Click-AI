// ============================================================================
//  reaper_breathclick — Estensione REAPER
//
//  PERCHE' E' STATA RISCRITTA
//  La versione precedente registrava le azioni in modo errato:
//
//      rec->Register("command_id", (void*)&cmd);      // puntatore a struct locale
//      rec->Register("gaccel",  (void*)"descrizione"); // stringa al posto di
//                                                     // gaccel_register_t*
//
//  "command_id" vuole la STRINGA identificativa dell'azione, e "gaccel" vuole un
//  puntatore a gaccel_register_t. Il risultato era che la lista azioni di REAPER
//  non mostrava nulla (o faceva crashare REAPER all'apertura).
//
//  Qui si usa l'API moderna: custom_action_register_t + hookcommand2, che e' il
//  modo documentato e stabile per registrare azioni.
// ============================================================================
// windows.h viene incluso dall'SDK di REAPER e definisce le macro min e max,
// che rompono std::min e std::max. Va disattivato prima di qualunque include.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#define REAPERAPI_IMPLEMENT
#define REAPERAPI_WANT_ShowConsoleMsg
#define REAPERAPI_WANT_GetSelectedMediaItem
#define REAPERAPI_WANT_GetActiveTake
#define REAPERAPI_WANT_GetMediaItemInfo_Value
#define REAPERAPI_WANT_GetMediaItemTake_Source
#define REAPERAPI_WANT_GetMediaItemTakeInfo_Value
#define REAPERAPI_WANT_GetSetMediaItemTakeInfo_String
#define REAPERAPI_WANT_CreateTakeAudioAccessor
#define REAPERAPI_WANT_GetAudioAccessorSamples
#define REAPERAPI_WANT_DestroyAudioAccessor
#define REAPERAPI_WANT_GetAudioAccessorEndTime
#define REAPERAPI_WANT_GetMediaSourceSampleRate
#define REAPERAPI_WANT_GetMediaSourceNumChannels
#define REAPERAPI_WANT_AddProjectMarker2
#define REAPERAPI_WANT_DeleteProjectMarker
#define REAPERAPI_WANT_CountProjectMarkers
#define REAPERAPI_WANT_EnumProjectMarkers3
#define REAPERAPI_WANT_GetCursorPosition
#define REAPERAPI_WANT_SetEditCurPos
#define REAPERAPI_WANT_PCM_Source_CreateFromFile
#define REAPERAPI_WANT_SetMediaItemTake_Source
#define REAPERAPI_WANT_GetProjectPath
#define REAPERAPI_WANT_Undo_BeginBlock
#define REAPERAPI_WANT_Undo_EndBlock
#define REAPERAPI_WANT_UpdateArrange

// Aggiunte per la divisione degli item (SplitMediaItem) e per la scrittura
// delle attenuazioni come envelope di volume (tutto il blocco *Envelope*).
#define REAPERAPI_WANT_CountEnvelopePoints
#define REAPERAPI_WANT_Envelope_SortPoints
#define REAPERAPI_WANT_GetEnvelopeInfo_Value
#define REAPERAPI_WANT_GetEnvelopeScalingMode
#define REAPERAPI_WANT_GetMediaItem_Track
#define REAPERAPI_WANT_GetTrackAutomationMode
#define REAPERAPI_WANT_GetTrackEnvelopeByChunkName
#define REAPERAPI_WANT_GetTrackEnvelopeByName
#define REAPERAPI_WANT_InsertEnvelopePoint
#define REAPERAPI_WANT_ScaleToEnvelopeMode
#define REAPERAPI_WANT_SetTrackAutomationMode
// Aggiunte per il lavoro a livello di TRACCIA: risoluzione della traccia di
// destinazione ed enumerazione dei suoi item.
#define REAPERAPI_WANT_CountSelectedTracks
#define REAPERAPI_WANT_GetMediaItemTrack
#define REAPERAPI_WANT_GetSelectedTrack
#define REAPERAPI_WANT_GetTrackMediaItem
#define REAPERAPI_WANT_GetTrackName
#define REAPERAPI_WANT_GetTrackNumMediaItems
#define REAPERAPI_WANT_SplitMediaItem

// wdltypes.h deve precedere reaper_plugin_functions.h: quest'ultimo usa i tipi
// WDL (WDL_INT64) senza includerli.
#include "wdltypes.h"
#include "reaper_plugin.h"
#include "reaper_plugin_functions.h"

#include "core/ai/vad_detector.h"
#include "core/detect/offline_analyzer.h"
#include "core/edit/region_editor.h"
#include "core/edit/wav_io.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

using namespace bc;

// ---------------------------------------------------------------------------
//  Parametri dell'attenuazione scritta come envelope di volume
//
//  Sono costanti nominate e non numeri sparsi perche' l'envelope e il motore
//  devono restare allineati: se un valore cambia, si vede subito dove.
// ---------------------------------------------------------------------------

// Attenuazione dei respiri in dB (coincide con EditSettings::breathReductionDb).
constexpr double kBreathAttenuationDb = -18.0;

// Attenuazione dei click in dB. Piu' dolce del default del motore
// (EditSettings::clickReductionDb = -60 dB, cioe' di fatto un muto): su un
// envelope di volume si vuole un taglio udibile, non una cancellazione.
constexpr double kClickAttenuationDb = -30.0;

// Volume fuori dalle regioni: 0 dB, l'envelope non tocca il segnale.
constexpr double kUnityGain = 1.0;

// Forma dei punti di envelope: 0 = lineare, l'unica che disegna una rampa
// prevedibile fra attacco e rilascio (BR_EnvShape: LINEAR = 0).
constexpr int kEnvelopePointShapeLinear = 0;

// Le rampe di attacco/rilascio non si riscrivono qui: si prendono dai default
// del motore, cosi' l'envelope disegna la stessa rampa che "applica la
// correzione" scrive nel WAV, senza una seconda verita' da tenere allineata.
constexpr EditSettings kEnvelopeRamp{};

// Due tagli piu' vicini di cosi' (0,1 ms) darebbero item degeneri; la stessa
// soglia serve a riconoscere due rilevamenti che iniziano quasi insieme.
constexpr double kMinSplitDistanceSeconds = 1.0e-4;

// Tolleranza nel confronto fra le posizioni degli item registrate dall'analisi
// e quelle attuali: se un item e' stato spostato, i rilevamenti non sono piu'
// allineati e applicarli taglierebbe o attenuerebbe il punto sbagliato.
constexpr double kItemPositionToleranceSeconds = 1.0e-6;

// Modi di automazione della traccia ("I_AUTOMODE"). In Trim/Read la REAPER
// ignora l'envelope di volume: i punti si scrivono ma non si sentono.
constexpr int kAutomationModeTrimRead = 0;
constexpr int kAutomationModeRead = 1;

// ---------------------------------------------------------------------------
//  Stato condiviso fra le azioni
//
//  I rilevamenti sono riferiti al TEMPO DI PROGETTO espresso in campioni: le
//  posizioni si possono usare direttamente per marker, envelope e tagli, senza
//  dover sommare la posizione di un item.
// ---------------------------------------------------------------------------
struct ExtensionState {
    std::vector<Detection> detections;   // in campioni di progetto
    double sampleRate = 48000.0;
    std::string trackName;
    int itemCount = 0;
    int skippedItems = 0;
    double trackEndSeconds = 0.0;
    AnalysisResult lastAnalysis;
    std::string lastReportPath;
    std::wstring pluginDirectory;

    // Impronta della traccia al momento dell'analisi: se gli item cambiano
    // numero o posizione, i rilevamenti non valgono piu'.
    std::vector<double> analyzedItemPositions;
    bool hasAnalysis = false;
};

ExtensionState& state() {
    static ExtensionState instance;
    return instance;
}

void console(const std::string& message) {
    if (ShowConsoleMsg) {
        ShowConsoleMsg(message.c_str());
    }
}

void consoleLine(const std::string& message) {
    console(message + "\n");
}

// ---------------------------------------------------------------------------
//  Percorso del modello VAD accanto all'estensione
// ---------------------------------------------------------------------------
std::wstring modelPath() {
    if (state().pluginDirectory.empty()) {
        return {};
    }
    return state().pluginDirectory + L"\\models\\breath-detector.onnx";
}

std::string wideToUtf8(const std::wstring& text) {
#ifdef _WIN32
    if (text.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string result(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, result.data(), needed, nullptr, nullptr);
    return result;
#else
    return std::string(text.begin(), text.end());
#endif
}

std::string trackNameOf(MediaTrack* track) {
    if (!track || !GetTrackName) return {};
    char buffer[512] = {};
    if (!GetTrackName(track, buffer, sizeof(buffer))) {
        return {};
    }
    return buffer;
}

// ---------------------------------------------------------------------------
//  Risoluzione della traccia di destinazione
//
//  L'unità di lavoro e' la TRACCIA, non l'item: una voce e' quasi sempre
//  composta da piu' item (comping, punch-in) e lavorare su un solo item
//  lascerebbe fuori la maggior parte del materiale.
// ---------------------------------------------------------------------------
MediaTrack* resolveTargetTrack(std::string* reasonOut) {
    if (!GetSelectedTrack) {
        if (reasonOut) *reasonOut = "API di REAPER non disponibile.";
        return nullptr;
    }

    MediaTrack* track = GetSelectedTrack(nullptr, 0);
    if (track) {
        return track;
    }

    // Ripiego: la traccia dell'item selezionato.
    MediaItem* item = GetSelectedMediaItem ? GetSelectedMediaItem(nullptr, 0) : nullptr;
    if (item && GetMediaItemTrack) {
        track = GetMediaItemTrack(item);
        if (track) {
            return track;
        }
    }

    if (reasonOut) {
        *reasonOut = "Nessuna traccia di destinazione. Selezionare una traccia "
                     "(oppure un item della traccia su cui lavorare).";
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
//  Lettura dell'audio dell'intera traccia
//
//  Gli item vengono disposti sulla linea del tempo di progetto in un unico
//  buffer, con silenzio nei buchi. Analizzare un buffer continuo invece di
//  item separati ha un vantaggio concreto: gli stati interni dei rilevatori
//  (la mediana dell'errore di predizione per i click, il fondo di rumore per i
//  respiri) non vengono azzerati a ogni confine di item, che e' esattamente il
//  comportamento che serve.
//
//  Item sovrapposti si sommano, come farebbe la riproduzione.
// ---------------------------------------------------------------------------
struct TrackAudio {
    std::vector<float> mono;
    double sampleRate = 48000.0;
    double startSeconds = 0.0;    // posizione in progetto del primo campione
    std::string name;
    int itemCount = 0;
    int skippedItems = 0;
    std::vector<double> itemPositions;
    bool valid = false;
    std::string error;
};

TrackAudio readTargetTrack(MediaTrack* track) {
    TrackAudio result;
    result.name = trackNameOf(track);

    if (!track || !GetTrackNumMediaItems || !GetTrackMediaItem) {
        result.error = "Impossibile enumerare gli item della traccia.";
        return result;
    }

    // --- raccolta degli item con audio -------------------------------------
    struct ItemEntry {
        MediaItem* item = nullptr;
        MediaItem_Take* take = nullptr;
        double position = 0.0;
        double length = 0.0;
        double playrate = 1.0;
        double sourceRate = 48000.0;
    };

    std::vector<ItemEntry> entries;
    const int itemTotal = GetTrackNumMediaItems(track);

    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem(track, index);
        if (!item) continue;

        MediaItem_Take* take = GetActiveTake ? GetActiveTake(item) : nullptr;
        if (!take) {
            ++result.skippedItems;
            continue;
        }

        PCM_source* source = GetMediaItemTake_Source ? GetMediaItemTake_Source(take) : nullptr;
        if (!source) {
            // Item senza sorgente audio (per esempio MIDI): non c'e' nulla da
            // analizzare, e non e' un errore.
            ++result.skippedItems;
            continue;
        }

        ItemEntry entry;
        entry.item = item;
        entry.take = take;
        entry.position = GetMediaItemInfo_Value(item, "D_POSITION");
        entry.length = GetMediaItemInfo_Value(item, "D_LENGTH");

        // La velocita' dell'item va letta: se un item e' stirato e la si ignora,
        // i rilevamenti finiscono in un punto sbagliato della timeline.
        entry.playrate = GetMediaItemInfo_Value(item, "D_PLAYRATE");
        if (entry.playrate <= 0.0) entry.playrate = 1.0;

        double rate = GetMediaSourceSampleRate(source);
        if (rate <= 0.0) rate = 48000.0;
        entry.sourceRate = rate;

        if (entry.length <= 0.0) {
            ++result.skippedItems;
            continue;
        }

        entries.push_back(entry);
    }

    if (entries.empty()) {
        result.error = "La traccia non contiene item audio.";
        return result;
    }

    // --- ordinamento per posizione ----------------------------------------
    std::sort(entries.begin(), entries.end(),
              [](const ItemEntry& a, const ItemEntry& b) { return a.position < b.position; });

    // --- estensione della traccia -----------------------------------------
    double startSeconds = entries.front().position;
    double endSeconds = entries.front().position + entries.front().length;
    for (const ItemEntry& entry : entries) {
        startSeconds = std::min<double>(startSeconds, entry.position);
        endSeconds = std::max<double>(endSeconds, entry.position + entry.length);
    }

    const double projectRate = entries.front().sourceRate;
    const double spanSeconds = std::max<double>(0.0, endSeconds - startSeconds);
    const int64_t frameCount = static_cast<int64_t>(std::llround(spanSeconds * projectRate));

    if (frameCount <= 0) {
        result.error = "La traccia non ha durata utile.";
        return result;
    }

    result.mono.assign(static_cast<size_t>(frameCount), 0.0f);
    result.sampleRate = projectRate;
    result.startSeconds = startSeconds;

    // --- lettura e disposizione sulla linea del tempo ----------------------
    const int blockSize = 65536;
    std::vector<double> buffer(static_cast<size_t>(blockSize), 0.0);

    for (const ItemEntry& entry : entries) {
        AudioAccessor* accessor = CreateTakeAudioAccessor(entry.take);
        if (!accessor) {
            ++result.skippedItems;
            continue;
        }

        const double accessorEnd = GetAudioAccessorEndTime(accessor);
        // Frame di progetto corrispondenti all'inizio dell'item.
        const int64_t itemOffset =
            static_cast<int64_t>(std::llround((entry.position - startSeconds) * projectRate));

        // Passo in frame di progetto per ogni campione letto: con playrate 2 lo
        // stesso audio occupa meta' tempo, quindi il passo raddoppia.
        const double framesPerSample = projectRate / (entry.sourceRate * entry.playrate);

        int64_t producedSamples = 0;

        for (double position = 0.0; position < accessorEnd; position += static_cast<double>(blockSize) / entry.sourceRate) {
            const int read = GetAudioAccessorSamples(accessor,
                                                     static_cast<int>(entry.sourceRate),
                                                     1,   // si analizza il primo canale
                                                     position,
                                                     blockSize,
                                                     buffer.data());
            if (read <= 0) {
                break;
            }

            for (int i = 0; i < read; ++i) {
                const int64_t target = itemOffset +
                    static_cast<int64_t>(std::llround(static_cast<double>(producedSamples) * framesPerSample));
                ++producedSamples;

                if (target < 0 || target >= frameCount) continue;
                // Somma: item sovrapposti si comportano come in riproduzione.
                result.mono[static_cast<size_t>(target)] += static_cast<float>(buffer[static_cast<size_t>(i)]);
            }

            if (read < blockSize) {
                break;
            }
        }

        DestroyAudioAccessor(accessor);
        ++result.itemCount;
        result.itemPositions.push_back(entry.position);
    }

    if (result.itemCount == 0) {
        result.error = "Nessun campione letto dagli item della traccia.";
        return result;
    }

    result.valid = true;
    return result;
}

// ---------------------------------------------------------------------------
//  Analisi dell'intera traccia
// ---------------------------------------------------------------------------
bool analyzeTargetTrack(bool verbose) {
    std::string reason;
    MediaTrack* track = resolveTargetTrack(&reason);
    if (!track) {
        consoleLine(std::string("BreathClick: ") + reason);
        return false;
    }

    // Prima di partire si dice quanto lavoro c'e': su una traccia lunga
    // l'analisi richiede qualche secondo e senza un messaggio sembrerebbe
    // che REAPER si sia bloccato.
    const int itemTotal = GetTrackNumMediaItems ? GetTrackNumMediaItems(track) : 0;
    double estimatedSeconds = 0.0;
    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem ? GetTrackMediaItem(track, index) : nullptr;
        if (item) {
            estimatedSeconds += GetMediaItemInfo_Value(item, "D_LENGTH");
        }
    }

    if (verbose) {
        char message[256] = {};
        std::snprintf(message, sizeof(message),
                      "BreathClick: analisi della traccia \"%s\" in corso "
                      "(%d item, %.1f secondi di audio)...\n",
                      trackNameOf(track).c_str(), itemTotal, estimatedSeconds);
        consoleLine(message);
    }

    const TrackAudio audio = readTargetTrack(track);
    if (!audio.valid) {
        consoleLine(std::string("BreathClick: ") + audio.error);
        return false;
    }

    DetectorSettings settings;
    OfflineAnalyzer analyzer;
    const std::wstring model = modelPath();
    if (!model.empty()) {
        analyzer.setVadModelPath(model);
    }

    AnalysisResult analysis = analyzer.analyze(audio.mono.data(),
                                               audio.mono.size(),
                                               audio.sampleRate,
                                               settings);

    if (!analysis.error.empty()) {
        consoleLine("BreathClick: errore di analisi: " + analysis.error);
        return false;
    }

    // I rilevamenti escono riferiti all'inizio del buffer analizzato: si
    // spostano sul tempo di progetto, cosi' le azioni a valle non devono piu'
    // conoscere la posizione della traccia.
    const int64_t projectOffset =
        static_cast<int64_t>(std::llround(audio.startSeconds * audio.sampleRate));

    for (Detection& detection : analysis.detections) {
        detection.startSample += projectOffset;
        detection.endSample += projectOffset;
    }

    ExtensionState& current = state();
    current.detections = analysis.detections;
    current.sampleRate = audio.sampleRate;
    current.trackName = audio.name;
    current.itemCount = audio.itemCount;
    current.skippedItems = audio.skippedItems;
    current.trackEndSeconds = audio.startSeconds +
        static_cast<double>(audio.mono.size()) / audio.sampleRate;
    current.lastAnalysis = analysis;
    current.analyzedItemPositions = audio.itemPositions;
    current.hasAnalysis = true;

    if (verbose) {
        char message[512] = {};
        std::snprintf(message, sizeof(message),
                      "BreathClick: analisi completata - %zu respiri, %zu click "
                      "(%d item, %.1f s di audio, %.2f s di calcolo, dispositivo: %s)",
                      analysis.countOf(DetectionKind::Breath),
                      analysis.countOf(DetectionKind::Click),
                      audio.itemCount,
                      static_cast<double>(audio.mono.size()) / audio.sampleRate,
                      analysis.analysisSeconds,
                      analysis.vadActive ? analysis.vadDevice.shortLabel().c_str()
                                         : "CPU (solo DSP)");
        consoleLine(message);

        if (audio.skippedItems > 0) {
            char note[160] = {};
            std::snprintf(note, sizeof(note),
                          "BreathClick: %d item saltati (senza sorgente audio o senza take attivo).\n",
                          audio.skippedItems);
            consoleLine(note);
        }
    }

    return true;
}

// ---------------------------------------------------------------------------
//  La traccia e' ancora quella su cui e' stata fatta l'analisi?
//
//  Se nel frattempo l'utente ha spostato o aggiunto item, i rilevamenti
//  cadrebbero altrove: meglio rifiutarsi di procedere che scrivere marker e
//  attenuazioni nel posto sbagliato.
// ---------------------------------------------------------------------------
bool targetTrackMatchesAnalysis(const char* actionName) {
    const ExtensionState& current = state();
    if (!current.hasAnalysis) {
        consoleLine(std::string("BreathClick: nessuna analisi disponibile. "
                                "Eseguire prima l'analisi della traccia."));
        return false;
    }

    std::string reason;
    MediaTrack* track = resolveTargetTrack(&reason);
    if (!track) {
        consoleLine(std::string("BreathClick: ") + reason);
        return false;
    }

    const int itemTotal = GetTrackNumMediaItems ? GetTrackNumMediaItems(track) : 0;
    std::vector<double> positions;
    positions.reserve(static_cast<size_t>(itemTotal));

    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem ? GetTrackMediaItem(track, index) : nullptr;
        if (item) {
            positions.push_back(GetMediaItemInfo_Value(item, "D_POSITION"));
        }
    }
    std::sort(positions.begin(), positions.end());

    bool same = positions.size() == current.analyzedItemPositions.size();
    if (same) {
        for (size_t i = 0; i < positions.size(); ++i) {
            if (std::abs(positions[i] - current.analyzedItemPositions[i]) > kItemPositionToleranceSeconds) {
                same = false;
                break;
            }
        }
    }

    if (!same) {
        char message[320] = {};
        std::snprintf(message, sizeof(message),
                      "BreathClick: la traccia e' cambiata dopo l'analisi (%zu item ora, %zu allora): "
                      "%s non verra' eseguita.\n"
                      "  Ripetere l'analisi per aggiornare i rilevamenti.\n",
                      positions.size(), current.analyzedItemPositions.size(), actionName);
        consoleLine(message);
        return false;
    }

    return true;
}

// ---------------------------------------------------------------------------
//  Marker
// ---------------------------------------------------------------------------
const char* kBreathRegionName = "BC-Resp";
const char* kClickRegionName = "BC-Click";

void createMarkersFromDetections() {
    const ExtensionState& current = state();
    if (current.detections.empty()) {
        consoleLine("BreathClick: nessun rilevamento disponibile. Eseguire prima l'analisi.");
        return;
    }

    Undo_BeginBlock();

    int created = 0;
    for (const Detection& detection : current.detections) {
        const double start = detection.startSeconds(current.sampleRate);
        const double end = detection.endSeconds(current.sampleRate);
        const char* name = detection.kind == DetectionKind::Breath ? kBreathRegionName
                                                                   : kClickRegionName;
        if (AddProjectMarker2(nullptr, true, start, end, name, -1, 0) >= 0) {
            ++created;
        }
    }

    Undo_EndBlock("BreathClick: crea regioni", -1);
    if (UpdateArrange) UpdateArrange();

    char buffer[256] = {};
    std::snprintf(buffer, sizeof(buffer), "BreathClick: create %d regioni.\n", created);
    consoleLine(buffer);
}

void clearMarkers() {
    int markerCount = 0;
    int regionCount = 0;
    CountProjectMarkers(nullptr, &markerCount, &regionCount);

    Undo_BeginBlock();

    // Si itera all'indietro perche' l'indice cambia a ogni cancellazione.
    for (int index = markerCount + regionCount - 1; index >= 0; --index) {
        bool isRegion = false;
        double position = 0.0;
        double regionEnd = 0.0;
        const char* name = nullptr;
        int markerIndex = 0;
        int color = 0;

        if (!EnumProjectMarkers3(nullptr, index, &isRegion, &position, &regionEnd,
                                 &name, &markerIndex, &color)) {
            continue;
        }
        if (!name) continue;

        if (std::strcmp(name, kBreathRegionName) == 0 ||
            std::strcmp(name, kClickRegionName) == 0) {
            DeleteProjectMarker(nullptr, markerIndex, isRegion);
        }
    }

    Undo_EndBlock("BreathClick: cancella regioni", -1);
    if (UpdateArrange) UpdateArrange();

    consoleLine("BreathClick: regioni BreathClick cancellate.");
}

void gotoMarker(bool forward) {
    const double cursor = GetCursorPosition();

    int markerCount = 0;
    int regionCount = 0;
    CountProjectMarkers(nullptr, &markerCount, &regionCount);

    double best = forward ? 1.0e18 : -1.0e18;
    bool found = false;

    for (int index = 0; index < markerCount + regionCount; ++index) {
        bool isRegion = false;
        double position = 0.0;
        double regionEnd = 0.0;
        const char* name = nullptr;
        int markerIndex = 0;
        int color = 0;

        if (!EnumProjectMarkers3(nullptr, index, &isRegion, &position, &regionEnd,
                                 &name, &markerIndex, &color)) {
            continue;
        }
        if (!name) continue;
        if (std::strcmp(name, kBreathRegionName) != 0 &&
            std::strcmp(name, kClickRegionName) != 0) {
            continue;
        }

        if (forward && position > cursor + 1.0e-4 && position < best) {
            best = position;
            found = true;
        } else if (!forward && position < cursor - 1.0e-4 && position > best) {
            best = position;
            found = true;
        }
    }

    if (found) {
        SetEditCurPos(best, true, true);
    } else {
        consoleLine(forward ? "BreathClick: nessuna regione successiva."
                            : "BreathClick: nessuna regione precedente.");
    }
}

// ---------------------------------------------------------------------------
//  Report CSV
// ---------------------------------------------------------------------------
void exportCsv() {
    const ExtensionState& current = state();
    if (current.detections.empty()) {
        consoleLine("BreathClick: nessun rilevamento da esportare.");
        return;
    }

    char projectPath[4096] = {};
    GetProjectPath(projectPath, sizeof(projectPath));
    std::string directory = projectPath;
    if (directory.empty()) {
        directory = ".";
    }

    std::string baseName = current.trackName;
    if (baseName.empty()) baseName = "take";
    for (char& character : baseName) {
        if (character == '\\' || character == '/' || character == ':' || character == '*') {
            character = '_';
        }
    }

    const std::string path = directory + "\\" + baseName + "_breathclick.csv";

    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file) {
        consoleLine("BreathClick: impossibile creare il file CSV: " + path);
        return;
    }

    std::fputs("\xEF\xBB\xBF", file);
    std::fputs("tipo,inizio_progetto_s,fine_progetto_s,durata_ms,confidenza\n", file);

    for (const Detection& detection : current.detections) {
        const double start = detection.startSeconds(current.sampleRate);
        const double end = detection.endSeconds(current.sampleRate);
        std::fprintf(file, "%s,%.6f,%.6f,%.2f,%.4f\n",
                     detection.kind == DetectionKind::Breath ? "Respiro" : "Click",
                     start, end, 1000.0 * (end - start),
                     static_cast<double>(detection.peakScore));
    }

    std::fclose(file);
    state().lastReportPath = path;
    consoleLine("BreathClick: report esportato in " + path);
}

// ---------------------------------------------------------------------------
//  Lettura dell'audio di un singolo item
// ---------------------------------------------------------------------------
struct ItemAudio {
    std::vector<float> mono;
    double sampleRate = 48000.0;
    double position = 0.0;
    std::string name;
    bool valid = false;
};

ItemAudio readItemAudio(MediaItem* item) {
    ItemAudio result;

    MediaItem_Take* take = GetActiveTake ? GetActiveTake(item) : nullptr;
    if (!take) return result;

    PCM_source* source = GetMediaItemTake_Source ? GetMediaItemTake_Source(take) : nullptr;
    if (!source) return result;

    double rate = GetMediaSourceSampleRate(source);
    if (rate <= 0.0) rate = 48000.0;

    result.sampleRate = rate;
    result.position = GetMediaItemInfo_Value(item, "D_POSITION");

    {
        char buffer[512] = {};
        if (GetSetMediaItemTakeInfo_String &&
            GetSetMediaItemTakeInfo_String(take, "P_NAME", buffer, false)) {
            result.name = buffer;
        }
    }

    AudioAccessor* accessor = CreateTakeAudioAccessor(take);
    if (!accessor) return result;

    const double endTime = GetAudioAccessorEndTime(accessor);
    const int blockSize = 65536;
    std::vector<double> buffer(static_cast<size_t>(blockSize), 0.0);

    for (double position = 0.0; position < endTime;
         position += static_cast<double>(blockSize) / rate) {
        const int read = GetAudioAccessorSamples(accessor, static_cast<int>(rate), 1,
                                                 position, blockSize, buffer.data());
        if (read <= 0) break;
        for (int i = 0; i < read; ++i) {
            result.mono.push_back(static_cast<float>(buffer[static_cast<size_t>(i)]));
        }
        if (read < blockSize) break;
    }

    DestroyAudioAccessor(accessor);
    result.valid = !result.mono.empty();
    return result;
}

std::string sanitizeFileName(const std::string& name) {
    std::string cleaned = name.empty() ? "take" : name;
    for (char& character : cleaned) {
        if (character == '\\' || character == '/' || character == ':' || character == '*') {
            character = '_';
        }
    }
    return cleaned;
}

// ---------------------------------------------------------------------------
//  Correzione: rende un nuovo file per OGNI item della traccia
//
//  Si lavora sulla traccia intera perche' e' quella l'unita' di montaggio: una
//  voce composta da piu' item verrebbe corretta solo a meta' se ci si fermasse
//  al primo. Il ciclo e' dentro un unico blocco di undo, cosi' un solo Ctrl+Z
//  riporta indietro tutto.
// ---------------------------------------------------------------------------
void applyCorrection() {
    if (!targetTrackMatchesAnalysis("la correzione della traccia")) {
        return;
    }
    if (!analyzeTargetTrack(false)) {
        return;
    }

    std::string reason;
    MediaTrack* track = resolveTargetTrack(&reason);
    if (!track) {
        consoleLine(std::string("BreathClick: ") + reason);
        return;
    }

    const ExtensionState& current = state();

    char projectPath[4096] = {};
    GetProjectPath(projectPath, sizeof(projectPath));
    std::string directory = projectPath;
    if (directory.empty()) directory = ".";

    const int itemTotal = GetTrackNumMediaItems ? GetTrackNumMediaItems(track) : 0;

    int corrected = 0;
    int skipped = 0;
    size_t totalBreaths = 0;
    size_t totalRepaired = 0;
    size_t totalAttenuated = 0;
    std::string lastPath;

    EditSettings edit;

    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem ? GetTrackMediaItem(track, index) : nullptr;
        if (!item) {
            ++skipped;
            continue;
        }

        const ItemAudio audio = readItemAudio(item);
        if (!audio.valid) {
            ++skipped;
            continue;
        }

        // I rilevamenti sono in tempo di progetto: si riportano in tempo locale
        // dell'item, tenendo solo quelli che lo intersecano.
        const int64_t itemOffset =
            static_cast<int64_t>(std::llround(audio.position * audio.sampleRate));

        std::vector<Detection> local;
        for (const Detection& detection : current.detections) {
            Detection shifted = detection;
            shifted.startSample -= itemOffset;
            shifted.endSample -= itemOffset;

            if (shifted.endSample <= 0 ||
                shifted.startSample >= static_cast<int64_t>(audio.mono.size())) {
                continue;
            }
            shifted.startSample = std::max<int64_t>(0, shifted.startSample);
            shifted.endSample = std::min<int64_t>(static_cast<int64_t>(audio.mono.size()),
                                                  shifted.endSample);
            if (shifted.endSample <= shifted.startSample) continue;
            local.push_back(shifted);
        }

        AudioBuffer buffer;
        buffer.channels = 1;
        buffer.sampleRate = static_cast<int>(audio.sampleRate);
        buffer.samples = audio.mono;

        const EditReport report = RegionEditor::apply(buffer.samples, buffer.channels,
                                                      audio.sampleRate, local, edit);
        totalBreaths += report.breathRegions;
        totalRepaired += report.clickRegionsRepaired;
        totalAttenuated += report.clickRegionsAttenuated;

        const std::string baseName = sanitizeFileName(audio.name);
        const std::string outputPath =
            directory + "\\" + baseName + "_breathclick_corretto.wav";

        std::string error;
        if (!writeWav(outputPath, buffer, WavFormat::Pcm24, &error)) {
            char message[320] = {};
            std::snprintf(message, sizeof(message),
                          "BreathClick: scrittura non riuscita per \"%s\": %s\n",
                          baseName.c_str(), error.c_str());
            consoleLine(message);
            ++skipped;
            continue;
        }

        lastPath = outputPath;
        ++corrected;
    }

    if (corrected == 0) {
        consoleLine("BreathClick: nessun item e' stato corretto.");
        return;
    }

    // La sostituzione delle sorgenti avviene in un unico passo annullabile.
    Undo_BeginBlock();
    int replaced = 0;

    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem ? GetTrackMediaItem(track, index) : nullptr;
        if (!item) continue;

        MediaItem_Take* take = GetActiveTake ? GetActiveTake(item) : nullptr;
        if (!take) continue;

        const ItemAudio audio = readItemAudio(item);
        if (!audio.valid) continue;

        const std::string outputPath =
            directory + "\\" + sanitizeFileName(audio.name) + "_breathclick_corretto.wav";

        PCM_source* newSource = PCM_Source_CreateFromFile(outputPath.c_str());
        if (newSource) {
            SetMediaItemTake_Source(take, newSource);
            ++replaced;
        }
    }

    Undo_EndBlock("BreathClick: correzione della traccia", -1);
    if (UpdateArrange) UpdateArrange();

    char message[640] = {};
    std::snprintf(message, sizeof(message),
                  "BreathClick: correzione applicata a %d item su %d "
                  "(%zu respiri attenuati, %zu click riparati, %zu attenuati).\n"
                  "  Ultimo file scritto: %s\n"
                  "  Sorgenti sostituite: %d. L'operazione e' annullabile con Ctrl+Z.\n"
                  "  I file originali non sono stati toccati.\n",
                  corrected, itemTotal, totalBreaths, totalRepaired, totalAttenuated,
                  lastPath.c_str(), replaced);
    consoleLine(message);

    if (skipped > 0) {
        char note[160] = {};
        std::snprintf(note, sizeof(note), "BreathClick: %d item saltati.\n", skipped);
        consoleLine(note);
    }
}

// ---------------------------------------------------------------------------
//  Stato del dispositivo
// ---------------------------------------------------------------------------
void showDeviceStatus() {
    const std::wstring model = modelPath();

    if (model.empty()) {
        consoleLine("BreathClick: modello VAD non trovato accanto all'estensione.");
        consoleLine("  Il rilevamento respiri funzionera' senza gate vocale.");
        return;
    }

    consoleLine("BreathClick: verifica del dispositivo...");

    VadDetector detector;
    std::string error;
    const bool opened = detector.open(model, DeviceRequest::Auto, /*realtimeHint=*/false, &error);
    const DeviceStatus status = detector.deviceStatus();
    detector.close();

    consoleLine("  Dispositivo richiesto : auto (scelta consigliata: CPU)");
    consoleLine("  Dispositivo in uso    : " + status.shortLabel());
    if (!status.detail.empty()) {
        consoleLine("  Dettaglio             : " + status.detail);
    }
    if (!opened) {
        consoleLine("  Errore                : " + error);
    }
    if (!status.usingGpu()) {
        consoleLine("  Nota: se e' presente una GPU NVIDIA, verificare che cuDNN 9 sia");
        consoleLine("        installato e che le sue DLL siano accanto all'estensione,");
        consoleLine("        oppure usare bc_cli device per la diagnostica completa.");
    }
}

// ---------------------------------------------------------------------------
//  Stato dell'analisi
// ---------------------------------------------------------------------------
void showStats() {
    const ExtensionState& current = state();
    if (current.lastAnalysis.detections.empty() && current.detections.empty()) {
        consoleLine("BreathClick: nessuna analisi in memoria.");
        return;
    }

    const AnalysisResult& analysis = current.lastAnalysis;
    char buffer[512] = {};

    std::snprintf(buffer, sizeof(buffer),
                  "BreathClick - ultima analisi\n"
                  "  Traccia         : %s\n"
                  "  Item analizzati : %d (saltati: %d)\n"
                  "  Sample rate     : %.0f Hz\n"
                  "  Durata traccia  : %.2f s\n"
                  "  Finestre        : %zu\n"
                  "  Gate vocale     : %s\n"
                  "  Fondo rumore    : %.1f dB\n"
                  "  Tempo analisi   : %.3f s\n"
                  "  Respiri         : %zu\n"
                  "  Click           : %zu\n",
                  current.trackName.c_str(),
                  current.itemCount,
                  current.skippedItems,
                  analysis.sampleRate,
                  current.trackEndSeconds,
                  analysis.framesAnalyzed,
                  analysis.vadStatus.c_str(),
                  static_cast<double>(analysis.noiseFloorDb),
                  analysis.analysisSeconds,
                  analysis.countOf(DetectionKind::Breath),
                  analysis.countOf(DetectionKind::Click));
    consoleLine(buffer);
}

// ---------------------------------------------------------------------------
//  Divisione degli item della traccia sui confini delle regioni rilevate
//
//  Si usano i rilevamenti tenuti in memoria dall'ultima analisi, come fanno
//  tutte le altre azioni: le regioni di progetto possono essere state spostate
//  o cancellate a mano, mentre i rilevamenti sono la fonte autorevole.
//
//  Si tagliano TUTTI gli item della traccia, non solo quello selezionato: e'
//  l'unico modo perche' ogni respiro diventi un oggetto a se', spostabile.
// ---------------------------------------------------------------------------
void splitItemsOnDetections() {
    const ExtensionState& current = state();
    if (!targetTrackMatchesAnalysis("la divisione degli item")) {
        return;
    }

    std::string reason;
    MediaTrack* track = resolveTargetTrack(&reason);
    if (!track) {
        consoleLine(std::string("BreathClick: ") + reason);
        return;
    }

    // Si taglia su entrambi i confini di ogni regione: tagliando solo sugli
    // inizi, il respiro resterebbe attaccato alla testa dell'item successivo e
    // non sarebbe spostabile da solo.
    std::vector<double> cutPositions;
    cutPositions.reserve(current.detections.size() * 2);
    for (const Detection& detection : current.detections) {
        cutPositions.push_back(detection.startSeconds(current.sampleRate));
        cutPositions.push_back(detection.endSeconds(current.sampleRate));
    }
    std::sort(cutPositions.begin(), cutPositions.end());

    // Gli item si raccolgono PRIMA di qualunque taglio: dividendo, la traccia
    // acquisisce item nuovi, e scorrendo l'elenco mentre cambia si finirebbe
    // per rielaborare pezzi appena creati.
    const int itemTotal = GetTrackNumMediaItems ? GetTrackNumMediaItems(track) : 0;
    std::vector<MediaItem*> items;
    items.reserve(static_cast<size_t>(itemTotal));
    for (int index = 0; index < itemTotal; ++index) {
        MediaItem* item = GetTrackMediaItem ? GetTrackMediaItem(track, index) : nullptr;
        if (item) items.push_back(item);
    }

    Undo_BeginBlock();

    int cuts = 0;
    int itemsTouched = 0;
    int discarded = 0;

    for (MediaItem* item : items) {
        const double itemStart = GetMediaItemInfo_Value(item, "D_POSITION");
        const double itemEnd = itemStart + GetMediaItemInfo_Value(item, "D_LENGTH");

        std::vector<double> inside;
        for (double position : cutPositions) {
            if (position <= itemStart || position >= itemEnd) {
                continue;   // fuori dall'item
            }
            if (position <= itemStart + kMinSplitDistanceSeconds ||
                position >= itemEnd - kMinSplitDistanceSeconds) {
                ++discarded;   // troppo vicino a un bordo: produrrebbe un frammento
                continue;
            }
            inside.push_back(position);
        }

        if (inside.empty()) {
            continue;
        }

        // SplitMediaItem taglia l'item alla posizione data: l'item originale
        // resta la meta' sinistra e la funzione restituisce la meta' destra.
        // Procedendo in ordine crescente il secondo taglio cadrebbe oltre la
        // fine dell'item originale, che nel frattempo si e' accorciato;
        // ordinando al contrario ogni taglio cade sempre dentro l'item
        // originale, che resta lo stesso puntatore.
        std::sort(inside.begin(), inside.end(),
                  [](double left, double right) { return left > right; });

        int itemCuts = 0;
        double previousCut = 0.0;

        for (double position : inside) {
            if (itemCuts > 0 && position >= previousCut - kMinSplitDistanceSeconds) {
                ++discarded;   // coincidente con il taglio precedente
                continue;
            }
            if (SplitMediaItem(item, position)) {
                previousCut = position;
                ++itemCuts;
            } else {
                ++discarded;
            }
        }

        if (itemCuts > 0) {
            cuts += itemCuts;
            ++itemsTouched;
        }
    }

    Undo_EndBlock("BreathClick: dividi item", -1);
    if (UpdateArrange) UpdateArrange();

    char message[320] = {};
    std::snprintf(message, sizeof(message),
                  "BreathClick: %d tagli su %d item della traccia \"%s\", "
                  "%d posizioni scartate (fuori dagli item, troppo vicine a un bordo "
                  "o coincidenti).\n",
                  cuts, itemsTouched, current.trackName.c_str(), discarded);
    consoleLine(message);

    if (cuts == 0) {
        consoleLine("BreathClick: nessun taglio eseguito. I rilevamenti potrebbero "
                    "non cadere dentro gli item della traccia: rilanciare l'analisi.");
    }
}

// ---------------------------------------------------------------------------
//  Attenuazioni come envelope di volume
// ---------------------------------------------------------------------------
double decibelsToGain(double decibels) {
    return std::pow(10.0, decibels / 20.0);
}

void applyEnvelopesForTargetTrack() {
    if (!targetTrackMatchesAnalysis("la scrittura dell'envelope")) {
        return;
    }

    // L'envelope e' una proprieta' della TRACCIA: si scrive sulla traccia di
    // destinazione, non sulla traccia di un item.
    std::string reason;
    MediaTrack* track = resolveTargetTrack(&reason);
    if (!track) {
        consoleLine(std::string("BreathClick: ") + reason);
        return;
    }

    const ExtensionState& current = state();

    // L'envelope di volume e' un'envelope interna: esiste su ogni traccia anche
    // quando la corsia non e' mostrata, quindi i punti si possono scrivere
    // comunque. Si prova prima il nome, poi il nome di chunk "<VOLENV", che non
    // dipende dalla lingua dell'interfaccia.
    TrackEnvelope* envelope = GetTrackEnvelopeByName(track, "Volume");
    if (!envelope && GetTrackEnvelopeByChunkName) {
        envelope = GetTrackEnvelopeByChunkName(track, "<VOLENV");
    }
    if (!envelope) {
        consoleLine("BreathClick: la traccia non espone un envelope di volume.");
        return;
    }

    // In Trim/Read la REAPER ignora l'envelope: i punti ci sarebbero ma non si
    // sentirebbero. Si passa a Read solo da Trim/Read, per non sovrascrivere un
    // modo scelto dall'utente (Touch/Latch/Write).
    const bool needsReadMode = GetTrackAutomationMode && SetTrackAutomationMode &&
                               GetTrackAutomationMode(track) == kAutomationModeTrimRead;

    // Le API degli envelope lavorano sul valore grezzo del punto: su un envelope
    // di volume con "fader scaling" il grezzo non e' il guadagno, quindi serve
    // la conversione. Con scaling 0 la conversione e' l'identita'.
    const int scalingMode = GetEnvelopeScalingMode ? GetEnvelopeScalingMode(envelope) : 0;
    const double rawUnity = ScaleToEnvelopeMode ? ScaleToEnvelopeMode(scalingMode, kUnityGain)
                                                : kUnityGain;

    const double attackSeconds = kEnvelopeRamp.attackMs / 1000.0;
    const double releaseSeconds = kEnvelopeRamp.releaseMs / 1000.0;

    const int pointsBefore = CountEnvelopePoints ? CountEnvelopePoints(envelope) : 0;

    Undo_BeginBlock();

    // Il cambio di modo di automazione sta dentro il blocco di undo: annullando
    // l'azione si torna anche al modo precedente, senza lasciare la traccia in
    // Read per conto suo.
    if (needsReadMode) {
        SetTrackAutomationMode(track, kAutomationModeRead);
    }

    // noSort resta vero per tutta la serie: i punti si inseriscono in ordine
    // sparso e si ordina una volta sola alla fine, come chiede l'SDK.
    bool noSort = true;
    int regions = 0;
    int pointsAdded = 0;

    for (const Detection& detection : current.detections) {
        const double start = detection.startSeconds(current.sampleRate);
        const double end = detection.endSeconds(current.sampleRate);
        if (end <= start) {
            continue;
        }

        // Su una regione piu' corta di attacco+rilascio le due rampe si
        // accavallerebbero e i quattro punti finirebbero in ordine invertito,
        // scavando un buco fuori dalla regione: si accorciano entrambe in
        // proporzione, lasciando una rampa degenere ma valida.
        const double span = end - start;
        double attack = attackSeconds;
        double release = releaseSeconds;
        if (span < attack + release) {
            const double scale = span / (attack + release);
            attack *= scale;
            release *= scale;
        }

        const double gain = decibelsToGain(detection.kind == DetectionKind::Breath
                                               ? kBreathAttenuationDb
                                               : kClickAttenuationDb);
        const double rawGain = ScaleToEnvelopeMode ? ScaleToEnvelopeMode(scalingMode, gain) : gain;

        // Quattro punti: si entra in attenuazione dopo l'attacco, si resta
        // attenuati fino al rilascio, poi si torna a volume pieno.
        const double times[4] = {start, start + attack, end - release, end};
        const double values[4] = {rawUnity, rawGain, rawGain, rawUnity};

        bool complete = true;
        for (int index = 0; index < 4; ++index) {
            const bool inserted = InsertEnvelopePoint(envelope, times[index], values[index],
                                                      kEnvelopePointShapeLinear,
                                                      /*tension=*/0.0,
                                                      /*selected=*/false,
                                                      &noSort);
            if (inserted) {
                ++pointsAdded;
            } else {
                complete = false;
            }
        }
        if (complete) {
            ++regions;
        }
    }

    if (Envelope_SortPoints) Envelope_SortPoints(envelope);

    Undo_EndBlock("BreathClick: envelope di volume", -1);
    if (UpdateArrange) UpdateArrange();

    char buffer[512] = {};
    std::snprintf(buffer, sizeof(buffer),
                  "BreathClick: envelope di volume — %d regioni, %d punti aggiunti "
                  "(respiro %.0f dB, click %.0f dB).\n",
                  regions, pointsAdded, kBreathAttenuationDb, kClickAttenuationDb);
    consoleLine(buffer);

    if (pointsBefore > 0) {
        std::snprintf(buffer, sizeof(buffer),
                      "  L'envelope aveva gia' %d punti: sono stati conservati.\n",
                      pointsBefore);
        consoleLine(buffer);
    }

    if (needsReadMode) {
        consoleLine("  Automazione della traccia portata da Trim/Read a Read: "
                    "in Trim/Read la REAPER ignora l'envelope di volume.");
    }

    // La visibilita' della corsia e' solo estetica e l'SDK non espone un setter:
    // si segnala dove si trova il comando, senza inventare chiamate.
    if (GetEnvelopeInfo_Value && GetEnvelopeInfo_Value(envelope, "I_TCPH") <= 0.0) {
        consoleLine("  Nota: la corsia dell'envelope non risulta mostrata. "
                    "L'SDK non espone una funzione per mostrarla: usare il menu "
                    "della traccia (Envelopes) o l'azione \"Track: Toggle show "
                    "volume envelope\". I punti sono comunque attivi.");
    }
}

// ---------------------------------------------------------------------------
//  Comandi
// ---------------------------------------------------------------------------
enum CommandIndex {
    kCommandAnalyze = 0,
    kCommandAnalyzeAndMark,
    kCommandCreateRegions,
    kCommandApplyCorrection,
    kCommandExportCsv,
    kCommandClearMarkers,
    kCommandNextMarker,
    kCommandPrevMarker,
    kCommandDeviceStatus,
    kCommandShowStats,
    kCommandSplitItems,
    kCommandApplyEnvelopes,
    kCommandCount
};

struct CommandDefinition {
    const char* id;
    const char* name;
};

const CommandDefinition kCommands[kCommandCount] = {
    {"BREATHCLICK_ANALYZE", "BreathClick: analizza la traccia selezionata"},
    {"BREATHCLICK_ANALYZE_MARK", "BreathClick: analizza la traccia e crea le regioni"},
    {"BREATHCLICK_CREATE_REGIONS", "BreathClick: crea regioni dai rilevamenti"},
    {"BREATHCLICK_APPLY", "BreathClick: applica la correzione alla traccia"},
    {"BREATHCLICK_EXPORT_CSV", "BreathClick: esporta il report CSV"},
    {"BREATHCLICK_CLEAR_MARKERS", "BreathClick: cancella le regioni BreathClick"},
    {"BREATHCLICK_NEXT_MARKER", "BreathClick: vai alla regione successiva"},
    {"BREATHCLICK_PREV_MARKER", "BreathClick: vai alla regione precedente"},
    {"BREATHCLICK_DEVICE", "BreathClick: mostra il dispositivo di calcolo"},
    {"BREATHCLICK_STATS", "BreathClick: mostra le statistiche dell'ultima analisi"},
    {"BREATHCLICK_SPLIT_ITEMS", "BreathClick: dividi gli item sulle regioni"},
    {"BREATHCLICK_APPLY_ENVELOPES", "BreathClick: scrivi le attenuazioni come envelope di volume"}};

int g_commandIds[kCommandCount] = {};

// Firma esatta richiesta da "hookcommand2":
//   bool onAction(KbdSectionInfo* sec, int command, int val, int val2, int relmode, HWND hwnd)
bool hookCommand(KbdSectionInfo* section, int command, int val, int val2, int relmode, HWND hwnd) {
    (void)section;
    (void)val;
    (void)val2;
    (void)relmode;
    (void)hwnd;

    // ---------------------------------------------------------------------
    //  Questo hook viene chiamato per OGNI azione di REAPER, non solo per le
    //  nostre. Deve quindi:
    //
    //   - costare quasi nulla quando il comando non e' nostro (e' un confronto
    //     fra interi in un ciclo di dodici elementi, prima di qualunque altro
    //     lavoro);
    //   - NON lasciar uscire eccezioni. L'analisi carica un modello ONNX, e
    //     ONNX Runtime lancia eccezioni: se una attraversa questo confine
    //     arriva dentro il codice C di REAPER, dove non esiste alcuna gestione
    //     e il risultato e' un crash dell'intero programma.
    //
    //  Qui l'utente ha invocato un'azione, quindi scrivere in console e'
    //  legittimo: e' l'unico punto in cui questa estensione lo fa.
    // ---------------------------------------------------------------------
    try {
        for (int index = 0; index < kCommandCount; ++index) {
            if (command != g_commandIds[index]) {
                continue;
            }

            switch (index) {
                case kCommandAnalyze:
                    analyzeTargetTrack(true);
                    break;
                case kCommandAnalyzeAndMark:
                    if (analyzeTargetTrack(true)) {
                        createMarkersFromDetections();
                    }
                    break;
                case kCommandCreateRegions:
                    createMarkersFromDetections();
                    break;
                case kCommandApplyCorrection:
                    applyCorrection();
                    break;
                case kCommandExportCsv:
                    exportCsv();
                    break;
                case kCommandClearMarkers:
                    clearMarkers();
                    break;
                case kCommandNextMarker:
                    gotoMarker(true);
                    break;
                case kCommandPrevMarker:
                    gotoMarker(false);
                    break;
                case kCommandDeviceStatus:
                    showDeviceStatus();
                    break;
                case kCommandShowStats:
                    showStats();
                    break;
                case kCommandSplitItems:
                    splitItemsOnDetections();
                    break;
                case kCommandApplyEnvelopes:
                    applyEnvelopesForTargetTrack();
                    break;
                default:
                    break;
            }
            return true;
        }
    } catch (const std::exception& error) {
        consoleLine(std::string("BreathClick: azione interrotta da un errore: ") + error.what());
        return true;
    } catch (...) {
        consoleLine("BreathClick: azione interrotta da un errore sconosciuto.");
        return true;
    }

    return false;
}

} // namespace

// ---------------------------------------------------------------------------
//  Punto di ingresso dell'estensione
// ---------------------------------------------------------------------------
#ifdef _WIN32
#include <windows.h>
#endif

// ---------------------------------------------------------------------------
//  Sentinella anti-crash
//
//  Se REAPER termina in modo anormale mentre questa estensione e' caricata, il
//  file sentinella resta sul disco. All'avvio successivo l'estensione lo trova
//  e NON registra NULLA: REAPER parte comunque, anche se il problema fosse suo.
//
//  Il costo all'avvio e' un controllo di esistenza di un file, e nient'altro.
//  In cambio, la garanzia che conta: REAPER non puo' restare bloccato da
//  questa estensione, in nessuno scenario.
// ---------------------------------------------------------------------------
std::wstring g_crashGuardPath;

std::wstring crashGuardPathFor(REAPER_PLUGIN_HINSTANCE instance) {
#ifdef _WIN32
    wchar_t path[MAX_PATH] = {};
    if (GetModuleFileNameW(reinterpret_cast<HMODULE>(instance), path, MAX_PATH) == 0) {
        return {};
    }
    std::wstring full(path);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos) {
        return {};
    }
    return full.substr(0, slash) + L"\\breathclick_loading.flag";
#else
    (void)instance;
    return {};
#endif
}

bool fileExistsW(const std::wstring& path) {
#ifdef _WIN32
    if (path.empty()) return false;
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES;
#else
    (void)path;
    return false;
#endif
}

void removeFileW(const std::wstring& path) {
#ifdef _WIN32
    if (!path.empty()) DeleteFileW(path.c_str());
#else
    (void)path;
#endif
}

void writeMarkerW(const std::wstring& path) {
#ifdef _WIN32
    if (path.empty()) return;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
#else
    (void)path;
#endif
}


extern "C" {

REAPER_PLUGIN_DLL_EXPORT int REAPER_PLUGIN_ENTRYPOINT(REAPER_PLUGIN_HINSTANCE instance,
                                                      reaper_plugin_info_t* pluginInfo) {
    // ---------------------------------------------------------------------
    //  REGOLE DI SICUREZZA DI QUESTO ENTRYPOINT
    //
    //  1. SILENZIO. Non si scrive nulla in console all'avvio. Aprire la
    //     console di REAPER e' invasivo e l'utente non l'ha chiesto.
    //
    //  2. NESSUNA ECCEZIONE esce da qui. Un'eccezione che attraversa il
    //     confine C di REAPER fa fallire l'avvio dell'intero programma:
    //     l'utente non riuscirebbe piu' ad aprire REAPER.
    //
    //  3. NESSUN LAVORO PESANTE. Si registrano le azioni e basta: nessun
    //     modello ONNX, nessuna lettura di file, nessuna analisi. Tutto quel
    //     lavoro avviene solo quando l'utente invoca un'azione.
    //
    //  4. SENTINELLA. Se la sessione precedente e' terminata in modo anormale,
    //     questa volta non si registra nulla. REAPER parte in ogni caso.
    // ---------------------------------------------------------------------

    // --- scaricamento -----------------------------------------------------
    // L'SDK dice: "if rec == NULL, then time to unload". Qui si usa soltanto
    // Win32, perche' i puntatori alle funzioni di REAPER possono essere gia'
    // stati invalidati.
    if (!pluginInfo) {
        removeFileW(g_crashGuardPath);
        return 0;
    }

    try {
        if (pluginInfo->caller_version != REAPER_PLUGIN_VERSION) {
            return 0;
        }

        if (REAPERAPI_LoadAPI(pluginInfo->GetFunc) != 0) {
            return 0;
        }

        g_crashGuardPath = crashGuardPathFor(instance);

        // --- interruttore d'emergenza -------------------------------------
        // Basta creare questo file accanto alla DLL per tenere l'estensione
        // spenta senza rinominare nulla:
        //     breathclick_loading.flag.disabilitata
        if (fileExistsW(g_crashGuardPath + L".disabilitata")) {
            return 1;
        }

        // --- sentinella ---------------------------------------------------
        // Se il file c'e' ancora, la sessione precedente non e' terminata in
        // modo pulito. Si resta inerti per questa volta e si toglie il
        // segnale, cosi' l'avvio successivo torna normale.
        if (fileExistsW(g_crashGuardPath)) {
            removeFileW(g_crashGuardPath);
            return 1;
        }
        writeMarkerW(g_crashGuardPath);

        // --- cartella dell'estensione, per trovare il modello VAD ----------
#ifdef _WIN32
        {
            wchar_t path[MAX_PATH] = {};
            if (GetModuleFileNameW(reinterpret_cast<HMODULE>(instance), path, MAX_PATH) > 0) {
                std::wstring full(path);
                const size_t slash = full.find_last_of(L"\\/");
                if (slash != std::wstring::npos) {
                    state().pluginDirectory = full.substr(0, slash);
                }
            }
        }
#endif

        // --- registrazione delle azioni -----------------------------------
        // custom_action_register_t e' l'API documentata. Registrare e' l'unica
        // cosa che questa estensione fa all'avvio.
        for (int index = 0; index < kCommandCount; ++index) {
            custom_action_register_t action = {};
            action.uniqueSectionId = 0;                 // 0 = sezione Main
            action.idStr = kCommands[index].id;
            action.name = kCommands[index].name;
            action.extra = nullptr;

            const int commandId = pluginInfo->Register("custom_action", &action);
            if (commandId <= 0) {
                // Silenzio: un'azione non registrata semplicemente non compare
                // nella lista, e non vale aprire la console per dirlo.
                continue;
            }
            g_commandIds[index] = commandId;
        }

        // Un solo hook per tutti i comandi: hookcommand2 riceve section e comando.
        pluginInfo->Register("hookcommand2", reinterpret_cast<void*>(&hookCommand));

        return 1;
    } catch (...) {
        // Si fallisce in modo silenzioso e pulito: REAPER deve poter partire
        // anche se questa estensione ha un problema.
        removeFileW(g_crashGuardPath);
        return 0;
    }
}
} // extern "C"

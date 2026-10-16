// ============================================================================
//  editor_window.h — Finestra principale dell'editor
//
//  Struttura volutamente essenziale: menu, una barra con i comandi usati
//  spesso, la forma d'onda e una barra di stato.
//
//  Il rendering dell'audio avviene in modo differito: trascinare il bordo di
//  una regione genera decine di modifiche al secondo, e rigenerare l'intero
//  buffer a ogni movimento renderebbe il trascinamento inutilizzabile. Le
//  modifiche marcano il documento come "da rendere" e un timer si occupa di
//  farlo quando l'utente si ferma.
// ============================================================================
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "audio_player.h"
#include "core/detect/detection.h"
#include "core/edit/audio_document.h"
#include "waveform_view.h"

namespace bc {

class EditorWindow {
public:
    EditorWindow();
    ~EditorWindow();

    bool create(HINSTANCE instance);
    int runMessageLoop();

    // Apre un file all'avvio (dalla riga di comando).
    void openInitialFile(const std::string& path);

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void createMenus();
    void createChildren();
    void layoutChildren();
    void updateTitle();
    void updateStatusBar();
    void updateCommandState();
    void renderIfNeeded(bool force);

    void onCommand(int commandId);
    void onContextMenu(int screenX, int screenY);

    // --- comandi -----------------------------------------------------------
    void commandOpen();
    void commandSaveAs();
    void commandExport();
    void commandAnalyze();
    void commandDetectionSettings();
    void commandApplyRegionsToDocument(bool createRegions);

    void commandUndo();
    void commandRedo();
    void commandDeleteSelection();
    void commandCutSelection();

    // Campioni dell'ultimo taglio, tenuti in memoria.
    std::vector<float> tagliato_;
    int tagliatoCanali_ = 1;
    void commandShowShortcuts();
    void commandSilenceSelection();
    void commandCropToSelection();
    void commandSelectAll();
    void commandInsertSilence();

    void commandRegionDelete();
    void commandRegionToggleEnabled();
    void commandRegionSetKind(DetectionKind kind);
    void commandRegionGain(float deltaDb);
    void commandRegionGainReset();
    void commandRegionToggleRepair();
    void commandShortenRegions(float keepFraction);
    void commandRegionAddAtSelection();

    void commandZoomIn();
    void commandZoomOut();
    void commandZoomFit();
    void commandZoomSelection();

    void commandPlay();
    void commandPlaySelection();
    void commandStop();
    void commandGoToStart();
    void commandGoToEnd();

    void commandFade();
    void commandClearFade();
    void commandAbout();

    // --- comodita' ---------------------------------------------------------
    bool loadFile(const std::string& path);
    void adoptBuffer(AudioBuffer buffer, const std::string& name);
    void markDocumentChanged(bool rebuildPeaks);
    void setStatusMessage(const std::string& message);

    bool ensurePlayerOpen();
    void refreshDeviceStatus();

    std::string askOpenPath();
    std::string askSavePath(const char* defaultExtension);

    // --- stato -------------------------------------------------------------
    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND waveformHost_ = nullptr;

    HMENU mainMenu_ = nullptr;
    HMENU regionMenu_ = nullptr;

    HWND openButton_ = nullptr;
    HWND saveButton_ = nullptr;
    HWND exportButton_ = nullptr;
    HWND analyzeButton_ = nullptr;
    HWND settingsButton_ = nullptr;
    HWND playButton_ = nullptr;
    HWND stopButton_ = nullptr;
    HWND gainLabel_ = nullptr;
    HWND gainSlider_ = nullptr;
    HWND gainValue_ = nullptr;
    HWND statusBar_ = nullptr;

    HFONT uiFont_ = nullptr;
    HBRUSH backgroundBrush_ = nullptr;

    AudioDocument document_;
    WaveformView view_;
    AudioPlayer player_;

    std::shared_ptr<const std::vector<float>> renderedAudio_;
    bool renderPending_ = false;
    bool documentDirty_ = false;

    DetectorSettings detectorSettings_;
    EditSettings editSettings_;

    std::string statusMessage_;
    std::string deviceStatus_;
    std::string analysisSummary_;

    // Riempimento del silenzio: durata predefinita in secondi.
    double insertSilenceSeconds_ = 0.5;

    static constexpr int kTimerPlayhead = 1;
    static constexpr int kTimerRender = 2;
    static constexpr int kToolbarHeight = 40;
    static constexpr int kStatusHeight = 22;
};

} // namespace bc

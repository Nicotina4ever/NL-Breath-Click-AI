// ============================================================================
//  editor_commands.h — Identificatori dei comandi dell'editor
//
//  Condivisi fra la finestra principale (menu e barra) e la vista della forma
//  d'onda, che inoltra i tasti premuti come WM_COMMAND al genitore.
// ============================================================================
#pragma once

namespace bc {
namespace EditorCommand {

enum Id : int {
    // Aiuto
    kHelpShortcuts = 1400,

    kFileOpen = 1001,
    kFileSaveAs,
    kFileExport,
    kFileExit,

    kEditUndo = 1100,
    kEditRedo,
    kEditDeleteSelection,
    kEditCut,
    kEditSilenceSelection,
    kEditCropToSelection,
    kEditSelectAll,
    kEditDeselect,
    kEditInsertSilence,

    kAnalyze = 1200,
    kAnalyzeSettings,
    kClearRegions,

    kRegionDelete = 1300,
    kRegionToggleEnabled,
    kRegionSetBreath,
    kRegionSetClick,
    kRegionGainDown,
    kRegionGainUp,
    kRegionGainReset,
    kRegionRepairToggle,
    kRegionAddAtSelection,

    // Accorciamento dei fiati: taglia una parte della regione e richiude il
    // buco, spostando indietro tutto cio' che segue. E' l'operazione che
    // serve nell'editing degli spot: un fiato da 1 s ne dura 0,5 e il resto
    // va a posto da solo.
    kRegionShortenHalf = 1310,
    kRegionShortenThird,
    kRegionShortenQuarter,

    kViewZoomIn = 1400,
    kViewZoomOut,
    kViewZoomFit,
    kViewZoomSelection,

    kTransportPlay = 1500,
    kTransportPlaySelection,
    kTransportStop,
    kGoToStart,
    kGoToEnd,

    kFadeSet = 1600,
    kFadeClear,

    kHelpAbout = 1700
};

} // namespace EditorCommand
} // namespace bc

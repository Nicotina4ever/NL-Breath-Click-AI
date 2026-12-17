// SPDX-License-Identifier: MPL-2.0
// ============================================================================
//  waveform_view.h — Disegno e interazione della forma d'onda
//
//  Il controllo e' responsabile di: forma d'onda, regioni colorate, curva di
//  guadagno, selezione, testina, righello dei tempi e mouse.
//
//  Il disegno avviene su un buffer fuori schermo: ridisegnare direttamente sul
//  controllo produce sfarfallio a ogni movimento del mouse, e con una forma
//  d'onda piena il lampeggio e' insopportabile.
//
//  Per i file lunghi il disegno usa una cache di picchi: leggere i campioni
//  uno per uno per riempire 1500 pixel su un brano di tre minuti significherebbe
//  scandire 8 milioni di campioni a ogni ridisegno.
// ============================================================================
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "theme.h"
#include "core/edit/audio_document.h"

namespace bc {

// ---------------------------------------------------------------------------
//  Cache dei picchi
// ---------------------------------------------------------------------------
class PeakCache {
public:
    // Ricostruisce la cache dai campioni. `bucketFrames` e' il numero di frame
    // rappresentati da un valore minimo/massimo.
    void build(const AudioBuffer& buffer, int64_t bucketFrames);

    void clear();
    bool empty() const { return buckets_ == 0; }

    int64_t bucketFrames() const { return bucketFrames_; }
    int64_t buckets() const { return buckets_; }
    int channels() const { return channels_; }

    // Estremi del bucket indicato, per canale.
    float minimum(int64_t bucket, int channel) const;
    float maximum(int64_t bucket, int channel) const;

private:
    std::vector<float> minima_;
    std::vector<float> maxima_;
    int64_t bucketFrames_ = 128;
    int64_t buckets_ = 0;
    int channels_ = 1;
};

// ---------------------------------------------------------------------------
//  Vista
// ---------------------------------------------------------------------------
class WaveformView {
public:
    WaveformView();
    ~WaveformView();

    bool create(HWND parent, int controlId, HINSTANCE instance);
    HWND handle() const { return window_; }

    void setDocument(AudioDocument* document);
    AudioDocument* document() const { return document_; }

    // Da richiamare quando il documento cambia: ricostruisce cache e curva.
    void refreshDocument(bool rebuildCache);
    void refreshGainCurve();
    void setGainCurveMode(GainCurveMode mode) { gainCurveMode_ = mode; refreshGainCurve(); invalidate(); }

    // --- Anteprima del risultato ------------------------------------------
    // Disegna sopra la forma d'onda originale il segnale gia' modificato
    // (anteprima applicata), cosi' l'utente vede subito sulla timeline il file
    // come sara' dopo l'applicazione, senza dover esportare. `samples` e'
    // interlacciato; `frameCount` e' il numero di frame del buffer modificato.
    // Passare frameCount == 0 per togliere l'anteprima.
    void setPreviewAudio(const std::vector<float>* samples, int channels, int64_t frameCount);
    bool hasPreviewOverlay() const { return previewSamples_ != nullptr; }

    // --- navigazione -------------------------------------------------------
    void zoomToFit();
    void zoomToSelection();
    void zoomToRange(int64_t start, int64_t end);
    void zoomAround(double factor, int64_t anchorFrame);
    void scrollByPixels(int pixels);
    void ensureFrameVisible(int64_t frame);
    void setVerticalZoom(double zoom);
    double verticalZoom() const { return verticalZoom_; }
    void setPlayhead(int64_t frame);
    int64_t playhead() const { return playheadFrame_; }

    void setSelection(int64_t start, int64_t end);
    void clearSelection();
    bool hasSelection() const { return selectionEnd_ > selectionStart_; }
    int64_t selectionStart() const { return selectionStart_; }
    int64_t selectionEnd() const { return selectionEnd_; }

    void setSelectedRegion(int index);
    int selectedRegion() const { return selectedRegion_; }
    const std::vector<int>& selectedRegions() const { return selectedRegions_; }
    void toggleSelectedRegion(int index);
    void selectAllRegions();
    void clearRegionSelection();
    bool isRegionSelected(int index) const;
    void setTimeSelectionTool(bool active) { timeSelectionTool_ = active; invalidate(); }
    bool timeSelectionTool() const { return timeSelectionTool_; }
    void selectRegionsInRange(int64_t start, int64_t end);
    void setRegionFilter(int filter);
    int regionFilter() const { return regionFilter_; }
    bool regionVisible(int index) const;
    bool isDraggingRegion() const {
        return dragMode_ == DragMode::MoveRegion || dragMode_ == DragMode::MoveEdge;
    }
    bool dragMoved() const { return dragMoved_; }

    // --- conversioni -------------------------------------------------------
    int64_t frameAtX(int x) const;
    int xAtFrame(int64_t frame) const;
    int64_t visibleStartFrame() const { return firstFrame_; }
    int64_t visibleFrameCount() const;
    double framesPerPixel() const { return framesPerPixel_; }

    void invalidate();

    // --- notifiche verso la finestra ---------------------------------------
    std::function<void()> onViewChanged;         // zoom o scorrimento
    std::function<void(int64_t)> onCursorMoved;  // clic singolo
    std::function<void()> onSelectionChanged;
    std::function<void(int)> onRegionChanged;    // regione modificata dal mouse
    std::function<void(int)> onRegionSelected;
    std::function<void(int64_t)> onDoubleClick;  // doppio clic su un punto

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void ensureBackBuffer(int width, int height);
    void paint(HDC target, const RECT& client);
    void drawRuler(HDC dc, const RECT& client);
    void drawWaveform(HDC dc, const RECT& area);
    void drawPreviewWaveform(HDC dc, const RECT& area);
    void drawGainCurve(HDC dc, const RECT& area);
    void drawRegions(HDC dc, const RECT& area, bool backgroundOnly = false);
    void drawSelection(HDC dc, const RECT& area, bool outline = false);
    void drawPlayhead(HDC dc, const RECT& area);

    void clampView();
    void beginDrag(int x, int y, UINT modifiers);
    void updateDrag(int x, int y);
    void endDrag();

    AudioDocument* document_ = nullptr;

    HWND window_ = nullptr;
    int width_ = 0;
    int height_ = 0;

    HDC backBufferDc_ = nullptr;
    HBITMAP backBufferBitmap_ = nullptr;
    int backBufferWidth_ = 0;
    int backBufferHeight_ = 0;

    HFONT smallFont_ = nullptr;
    HFONT tinyFont_ = nullptr;

    PeakCache peaks_;
    std::vector<float> gainCurve_;
    GainCurveMode gainCurveMode_ = GainCurveMode::Legacy;

    // Anteprima del risultato: buffer modificato (interlacciato) da disegnare
    // sopra la forma d'onda originale. Non posseduto: il proprietario e' la
    // finestra, che mantiene vivo il vettore finche' l'anteprima esiste.
    const std::vector<float>* previewSamples_ = nullptr;
    int previewChannels_ = 1;
    int64_t previewFrameCount_ = 0;

    // Vista
    int64_t firstFrame_ = 0;
    double framesPerPixel_ = 32.0;
    double verticalZoom_ = 1.0; // solo visualizzazione, non tocca l'audio

    // Selezione e testina
    int64_t selectionStart_ = 0;
    int64_t selectionEnd_ = 0;
    int64_t playheadFrame_ = 0;

    int selectedRegion_ = -1;
    std::vector<int> selectedRegions_;
    int hoveredRegion_ = -1;

    // Trascinamento in corso
    enum class DragMode { None, Select, SelectionEdge, MoveEdge, MoveRegion, Playhead };
    DragMode dragMode_ = DragMode::None;
    int dragRegion_ = -1;
    int dragEdge_ = 0;
    int64_t dragGrabOffset_ = 0;
    int64_t dragOriginalStart_ = 0;
    int64_t dragOriginalEnd_ = 0;
    bool dragMoved_ = false;
    bool dragHistoryOpen_ = false;
    bool timeSelectionTool_ = false;
    int regionFilter_ = 0;
    int dragMouseX_ = 0, dragMouseY_ = 0;
    int dpiPixels(int logical) const;

    // Punto in cui e' iniziato il trascinamento di selezione.
    //
    // Serve perche' beginDrag() azzera la selezione (start == end), e da quel
    // momento hasSelection() e' falso: senza questo ancoraggio il calcolo
    // ripiegava sulla posizione corrente e la selezione restava di larghezza
    // zero per tutto il trascinamento.
    int64_t dragAnchor_ = 0;

    static constexpr int kRulerHeight = 24;
};

// Colori condivisi con la finestra principale. La palette unica vive in
// theme.h; EditorColors resta l'alias storico usato dal disegno della forma
// d'onda, cosi' i punti d'uso non cambiano nome.
namespace EditorColors {
constexpr COLORREF kBackground        = theme::kBackground;
constexpr COLORREF kLaneBackground    = theme::kLaneBackground;
constexpr COLORREF kGrid              = theme::kGrid;
constexpr COLORREF kWaveform          = theme::kWaveform;
constexpr COLORREF kWaveformSoft      = theme::kWaveformSoft;
constexpr COLORREF kPreview           = theme::kPreview;
constexpr COLORREF kBreath            = theme::kBreath;
constexpr COLORREF kBreathSoft        = theme::kBreathSoft;
constexpr COLORREF kClick             = theme::kClick;
constexpr COLORREF kClickSoft         = theme::kClickSoft;
constexpr COLORREF kSelection         = theme::kSelection;
constexpr COLORREF kSelectionSingle   = theme::kSelectionSingle;
constexpr COLORREF kSelectionSingleSoft = theme::kSelectionSingleSoft;
constexpr COLORREF kSelectionEdge     = theme::kSelectionEdge;
constexpr COLORREF kSelectionMulti    = theme::kSelectionMulti;
constexpr COLORREF kSelectionMultiEdge = theme::kSelectionMultiEdge;
constexpr COLORREF kSelectionHandle   = theme::kSelectionHandle;
constexpr COLORREF kPlayhead          = theme::kPlayhead;
constexpr COLORREF kGainCurve         = theme::kGainCurve;
constexpr COLORREF kText              = theme::kText;
constexpr COLORREF kTextDim           = theme::kTextDim;
} // namespace EditorColors

} // namespace bc

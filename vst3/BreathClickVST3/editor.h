// ============================================================================
//  editor.h — Interfaccia grafica (Win32)
//
//  Difetti della versione precedente corretti:
//    * ID dei controlli duplicati (115/116/117 erano condivisi da piu' finestre:
//      WM_COMMAND finiva sul controllo sbagliato);
//    * le etichette statiche non ricevevano il font;
//    * font e pennelli venivano ricreati a ogni attach senza liberare i
//      precedenti (perdita di oggetti GDI);
//    * l'indicatore del dispositivo rifletteva una macro di compilazione invece
//      del provider realmente in uso: ora legge lo stato del motore.
// ============================================================================
#pragma once

#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>
#endif

namespace BreathClick {

#ifdef _WIN32

class BreathClickEditor : public Steinberg::IPlugView {
public:
    explicit BreathClickEditor(Steinberg::Vst::EditController* controller);
    ~BreathClickEditor();

    // --- IPlugView ---------------------------------------------------------
    Steinberg::tresult PLUGIN_API isPlatformTypeSupported(Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API attached(void* parent, Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API removed() override;
    Steinberg::tresult PLUGIN_API onWheel(float distance) override;
    Steinberg::tresult PLUGIN_API onKeyDown(Steinberg::char16 key,
                                            Steinberg::int16 keyCode,
                                            Steinberg::int16 modifiers) override;
    Steinberg::tresult PLUGIN_API onKeyUp(Steinberg::char16 key,
                                          Steinberg::int16 keyCode,
                                          Steinberg::int16 modifiers) override;
    Steinberg::tresult PLUGIN_API getSize(Steinberg::ViewRect* size) override;
    Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* newSize) override;
    Steinberg::tresult PLUGIN_API onFocus(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setFrame(Steinberg::IPlugFrame* frame) override;
    Steinberg::tresult PLUGIN_API canResize() override;
    Steinberg::tresult PLUGIN_API checkSizeConstraint(Steinberg::ViewRect* rect) override;

    // Plumbing FUnknown scritto a mano: IPlugView deriva da FUnknown, non da
    // FObject, quindi le macro OBJ_METHODS del SDK non sono applicabili.
    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID iid, void** obj) override;
    Steinberg::uint32 PLUGIN_API addRef() override;
    Steinberg::uint32 PLUGIN_API release() override;

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    void createControls();
    void destroyResources();
    void onTimer();
    void onCommand(int controlId, int notificationCode);
    void onHorizontalScroll(HWND control);
    void onVerticalScroll(HWND control);
    void onPaint();
    void onDrawItem(const DRAWITEMSTRUCT* drawItem);

    void pushParameter(int index, double normalized);
    void syncFromPublishedValues(bool force);
    void updateStatusText();

    Steinberg::Vst::EditController* controller_ = nullptr;
    HWND window_ = nullptr;
    UINT_PTR timerId_ = 0;
    Steinberg::int32 refCount_ = 1;
    bool windowDestroyed_ = false;

    HFONT titleFont_ = nullptr;
    HFONT labelFont_ = nullptr;
    HFONT controlFont_ = nullptr;
    HBRUSH backgroundBrush_ = nullptr;
    HBRUSH panelBrush_ = nullptr;

    std::vector<HWND> labels_;

    HWND vuMeter_ = nullptr;
    HWND breathLamp_ = nullptr;
    HWND clickLamp_ = nullptr;
    HWND statusText_ = nullptr;
    HWND deviceText_ = nullptr;
    HWND statsText_ = nullptr;

    HWND bypassCheck_ = nullptr;
    HWND directEditCheck_ = nullptr;
    HWND modeCombo_ = nullptr;
    HWND deviceCombo_ = nullptr;

    HWND breathThresholdSlider_ = nullptr;
    HWND clickThresholdSlider_ = nullptr;
    HWND breathReductionSlider_ = nullptr;
    HWND clickReductionSlider_ = nullptr;
    HWND breathSensitivitySlider_ = nullptr;
    HWND clickSensitivitySlider_ = nullptr;
    HWND attackSlider_ = nullptr;
    HWND releaseSlider_ = nullptr;
    HWND minBreathSlider_ = nullptr;
    HWND minClickSlider_ = nullptr;

    uint32_t lastRevision_ = 0xFFFFFFFFu;
    float displayedPeak_ = -160.0f;
};

#endif // _WIN32

} // namespace BreathClick

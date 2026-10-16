#include "editor.h"

#ifdef _WIN32

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include <commctrl.h>

#include "parameters.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "runtime_state.h"
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#pragma comment(lib, "comctl32.lib")

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace BreathClick {

namespace {

constexpr int kWidth = 720;
constexpr int kHeight = 560;

// ID dei controlli: tutti distinti. Nella versione precedente 115/116/117 erano
// condivisi da piu' controlli e WM_COMMAND finiva su quello sbagliato.
enum ControlId : int {
    kIdFirst = 2000,
    kIdVuMeter = 2001,
    kIdBreathLamp = 2002,
    kIdClickLamp = 2003,
    kIdStatus = 2004,
    kIdDeviceText = 2005,
    kIdStats = 2006,
    kIdBypass = 2010,
    kIdDirectEdit = 2011,
    kIdModeCombo = 2012,
    kIdDeviceCombo = 2013,
    kIdBreathThreshold = 2020,
    kIdClickThreshold = 2021,
    kIdBreathReduction = 2022,
    kIdClickReduction = 2023,
    kIdBreathSensitivity = 2024,
    kIdClickSensitivity = 2025,
    kIdAttack = 2026,
    kIdRelease = 2027,
    kIdMinBreath = 2028,
    kIdMinClick = 2029,
    kIdRateLabel = 2040
};

constexpr int kSliderRange = 1000;
constexpr UINT_PTR kTimerId = 1;
constexpr UINT kTimerPeriodMs = 100;

const wchar_t* kWindowClass = L"BreathClickEditorWindow";

HWND createStatic(HWND parent, const wchar_t* text, int x, int y, int width, int height) {
    return CreateWindowExW(0, L"STATIC", text,
                           WS_CHILD | WS_VISIBLE | SS_LEFT,
                           x, y, width, height,
                           parent, nullptr, GetModuleHandle(nullptr), nullptr);
}

HWND createLabeledSlider(HWND parent, ControlId id, const wchar_t* label,
                         int x, int y, int width) {
    createStatic(parent, label, x, y, width, 18);
    return CreateWindowExW(0, TRACKBAR_CLASSW, L"",
                           WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
                           x, y + 18, width, 24,
                           parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           GetModuleHandle(nullptr), nullptr);
}

void addComboItem(HWND combo, const wchar_t* text) {
    SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
}

} // namespace

BreathClickEditor::BreathClickEditor(EditController* controller)
    : controller_(controller) {}

BreathClickEditor::~BreathClickEditor() {
    destroyResources();
}

// ---------------------------------------------------------------------------
//  IPlugView
// ---------------------------------------------------------------------------
tresult PLUGIN_API BreathClickEditor::isPlatformTypeSupported(FIDString type) {
    return (type && std::strcmp(type, kPlatformTypeHWND) == 0) ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API BreathClickEditor::queryInterface(const TUID iid, void** obj) {
    if (!obj) {
        return kInvalidArgument;
    }

    if (FUnknownPrivate::iidEqual(iid, IPlugView::iid) ||
        FUnknownPrivate::iidEqual(iid, FUnknown::iid)) {
        *obj = static_cast<IPlugView*>(this);
        addRef();
        return kResultOk;
    }

    *obj = nullptr;
    return kNoInterface;
}

uint32 PLUGIN_API BreathClickEditor::addRef() {
    return static_cast<uint32>(++refCount_);
}

uint32 PLUGIN_API BreathClickEditor::release() {
    const uint32 remaining = static_cast<uint32>(--refCount_);
    if (remaining == 0) {
        delete this;
        return 0;
    }
    return remaining;
}

tresult PLUGIN_API BreathClickEditor::attached(void* parent, FIDString type) {
    if (!parent || !type || std::strcmp(type, kPlatformTypeHWND) != 0) {
        return kResultFalse;
    }

    INITCOMMONCONTROLSEX controls = {};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&controls);

    HINSTANCE instance = GetModuleHandle(nullptr);

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_DBLCLKS;
    windowClass.lpfnWndProc = &BreathClickEditor::windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = nullptr;
    windowClass.lpszClassName = kWindowClass;
    // La classe puo' esistere gia' da un attach precedente: si ignora l'esito.
    RegisterClassExW(&windowClass);

    window_ = CreateWindowExW(0, kWindowClass, L"BreathClick",
                              WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                              0, 0, kWidth, kHeight,
                              static_cast<HWND>(parent), nullptr, instance, this);

    if (!window_) {
        return kResultFalse;
    }

    createControls();
    syncFromPublishedValues(true);
    timerId_ = SetTimer(window_, kTimerId, kTimerPeriodMs, nullptr);
    return kResultOk;
}

tresult PLUGIN_API BreathClickEditor::removed() {
    if (timerId_ && window_) {
        KillTimer(window_, kTimerId);
        timerId_ = 0;
    }
    if (window_) {
        DestroyWindow(window_);
        window_ = nullptr;
    }
    windowDestroyed_ = true;
    return kResultOk;
}

tresult PLUGIN_API BreathClickEditor::getSize(ViewRect* size) {
    if (!size) return kResultFalse;
    size->left = 0;
    size->top = 0;
    size->right = kWidth;
    size->bottom = kHeight;
    return kResultOk;
}

tresult PLUGIN_API BreathClickEditor::canResize() { return kResultFalse; }

tresult PLUGIN_API BreathClickEditor::checkSizeConstraint(ViewRect* rect) {
    if (!rect) return kResultFalse;
    rect->right = rect->left + kWidth;
    rect->bottom = rect->top + kHeight;
    return kResultOk;
}

tresult PLUGIN_API BreathClickEditor::onSize(ViewRect* /*newSize*/) { return kResultOk; }
tresult PLUGIN_API BreathClickEditor::onFocus(TBool /*state*/) { return kResultOk; }
tresult PLUGIN_API BreathClickEditor::setFrame(IPlugFrame* /*frame*/) { return kResultOk; }
tresult PLUGIN_API BreathClickEditor::onWheel(float /*distance*/) { return kResultOk; }

tresult PLUGIN_API BreathClickEditor::onKeyDown(char16 key, int16 keyCode, int16 modifiers) {
    (void)key; (void)keyCode; (void)modifiers;
    return kResultFalse;
}

tresult PLUGIN_API BreathClickEditor::onKeyUp(char16 key, int16 keyCode, int16 modifiers) {
    (void)key; (void)keyCode; (void)modifiers;
    return kResultFalse;
}

void BreathClickEditor::destroyResources() {
    if (timerId_ && window_) {
        KillTimer(window_, timerId_);
        timerId_ = 0;
    }
    if (window_ && !windowDestroyed_) {
        DestroyWindow(window_);
    }
    window_ = nullptr;

    if (titleFont_) { DeleteObject(titleFont_); titleFont_ = nullptr; }
    if (labelFont_) { DeleteObject(labelFont_); labelFont_ = nullptr; }
    if (controlFont_) { DeleteObject(controlFont_); controlFont_ = nullptr; }
    if (backgroundBrush_) { DeleteObject(backgroundBrush_); backgroundBrush_ = nullptr; }
    if (panelBrush_) { DeleteObject(panelBrush_); panelBrush_ = nullptr; }

    labels_.clear();
    vuMeter_ = breathLamp_ = clickLamp_ = statusText_ = deviceText_ = statsText_ = nullptr;
    bypassCheck_ = directEditCheck_ = modeCombo_ = deviceCombo_ = nullptr;
    breathThresholdSlider_ = clickThresholdSlider_ = nullptr;
    breathReductionSlider_ = clickReductionSlider_ = nullptr;
    breathSensitivitySlider_ = clickSensitivitySlider_ = nullptr;
    attackSlider_ = releaseSlider_ = nullptr;
    minBreathSlider_ = minClickSlider_ = nullptr;
}

void BreathClickEditor::createControls() {
    const wchar_t* kFontName = L"Segoe UI";

    titleFont_ = CreateFontW(-22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH, kFontName);
    labelFont_ = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH, kFontName);
    controlFont_ = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH, kFontName);

    backgroundBrush_ = CreateSolidBrush(RGB(24, 28, 34));
    panelBrush_ = CreateSolidBrush(RGB(34, 40, 48));

    // --- intestazione ------------------------------------------------------
    HWND title = createStatic(window_, L"BreathClick AI Reducer", 20, 14, 400, 30);
    labels_.push_back(title);

    HWND version = createStatic(window_,
                                L"Respiri e click rimossi automaticamente — GPU con fallback CPU",
                                20, 46, 640, 18);
    labels_.push_back(version);

    // --- riga dispositivo / stato -----------------------------------------
    HWND deviceLabel = createStatic(window_, L"Dispositivo:", 20, 76, 80, 18);
    labels_.push_back(deviceLabel);

    deviceText_ = createStatic(window_, L"-", 100, 76, 600, 18);
    SendMessageW(deviceText_, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), TRUE);

    HWND statusLabel = createStatic(window_, L"Stato:", 20, 98, 80, 18);
    labels_.push_back(statusLabel);

    statusText_ = createStatic(window_, L"-", 100, 98, 600, 18);

    // --- VU meter e spie ---------------------------------------------------
    HWND meterLabel = createStatic(window_, L"Livello:", 20, 128, 60, 18);
    labels_.push_back(meterLabel);

    vuMeter_ = CreateWindowExW(0, PROGRESS_CLASSW, L"",
                               WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
                               86, 130, 320, 14,
                               window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdVuMeter)),
                               GetModuleHandle(nullptr), nullptr);
    SendMessageW(vuMeter_, PBM_SETRANGE32, 0, 100);

    breathLamp_ = CreateWindowExW(0, L"STATIC", L"RESPIRO",
                                  WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                                  430, 126, 110, 22,
                                  window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBreathLamp)),
                                  GetModuleHandle(nullptr), nullptr);
    SendMessageW(breathLamp_, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont_), TRUE);

    clickLamp_ = CreateWindowExW(0, L"STATIC", L"CLICK",
                                 WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                                 550, 126, 110, 22,
                                 window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdClickLamp)),
                                 GetModuleHandle(nullptr), nullptr);
    SendMessageW(clickLamp_, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont_), TRUE);

    statsText_ = createStatic(window_, L"-", 20, 156, 680, 18);
    SendMessageW(statsText_, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), TRUE);

    // --- modalita' e dispositivo -------------------------------------------
    HWND modeLabel = createStatic(window_, L"Modalita':", 20, 190, 80, 18);
    labels_.push_back(modeLabel);

    modeCombo_ = CreateWindowExW(0, L"COMBOBOX", L"",
                                 WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                                 100, 186, 180, 120,
                                 window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdModeCombo)),
                                 GetModuleHandle(nullptr), nullptr);
    addComboItem(modeCombo_, L"Respiri");
    addComboItem(modeCombo_, L"Click");
    addComboItem(modeCombo_, L"Respiri + Click");

    HWND deviceComboLabel = createStatic(window_, L"Elaborazione:", 300, 190, 100, 18);
    labels_.push_back(deviceComboLabel);

    deviceCombo_ = CreateWindowExW(0, L"COMBOBOX", L"",
                                   WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                                   400, 186, 180, 120,
                                   window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdDeviceCombo)),
                                   GetModuleHandle(nullptr), nullptr);
    addComboItem(deviceCombo_, L"Auto (consigliato)");
    addComboItem(deviceCombo_, L"GPU (CUDA)");
    addComboItem(deviceCombo_, L"CPU");

    bypassCheck_ = CreateWindowExW(0, L"BUTTON", L"Bypass",
                                   WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                   20, 220, 130, 22,
                                   window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBypass)),
                                   GetModuleHandle(nullptr), nullptr);
    SendMessageW(bypassCheck_, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont_), TRUE);

    directEditCheck_ = CreateWindowExW(0, L"BUTTON", L"Correzione attiva",
                                       WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                       170, 220, 180, 22,
                                       window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdDirectEdit)),
                                       GetModuleHandle(nullptr), nullptr);
    SendMessageW(directEditCheck_, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont_), TRUE);

    // --- cursori -----------------------------------------------------------
    const int leftX = 20;
    const int rightX = 372;
    const int columnWidth = 330;
    int leftY = 262;
    int rightY = 262;
    const int step = 52;

    breathThresholdSlider_ = createLabeledSlider(window_, kIdBreathThreshold,
                                                L"Soglia respiri", leftX, leftY, columnWidth);
    leftY += step;
    clickThresholdSlider_ = createLabeledSlider(window_, kIdClickThreshold,
                                               L"Soglia click", leftX, leftY, columnWidth);
    leftY += step;
    breathSensitivitySlider_ = createLabeledSlider(window_, kIdBreathSensitivity,
                                                  L"Sensibilita' respiri", leftX, leftY, columnWidth);
    leftY += step;
    clickSensitivitySlider_ = createLabeledSlider(window_, kIdClickSensitivity,
                                                 L"Sensibilita' click", leftX, leftY, columnWidth);

    breathReductionSlider_ = createLabeledSlider(window_, kIdBreathReduction,
                                                L"Riduzione respiri (dB)", rightX, rightY, columnWidth);
    rightY += step;
    clickReductionSlider_ = createLabeledSlider(window_, kIdClickReduction,
                                               L"Riduzione click (dB)", rightX, rightY, columnWidth);
    rightY += step;
    attackSlider_ = createLabeledSlider(window_, kIdAttack, L"Attacco (ms)",
                                        rightX, rightY, columnWidth);
    rightY += step;
    releaseSlider_ = createLabeledSlider(window_, kIdRelease, L"Rilascio (ms)",
                                         rightX, rightY, columnWidth);

    minBreathSlider_ = createLabeledSlider(window_, kIdMinBreath,
                                           L"Durata minima respiro (ms)", leftX, leftY + 34, columnWidth);
    minClickSlider_ = createLabeledSlider(window_, kIdMinClick,
                                          L"Durata minima click (ms)", rightX, rightY + 34, columnWidth);

    HWND hint = createStatic(window_,
                             L"Auto: GPU per l'analisi offline, CPU in tempo reale. "
                             L"Il modello e' piccolo e il trasferimento verso la GPU "
                             L"su blocchi brevi costa piu' di quanto renda.",
                             20, kHeight - 52, 680, 34);
    labels_.push_back(hint);

    // Applica il font alle etichette statiche (nella versione precedente
    // restavano col font di sistema).
    for (HWND label : labels_) {
        if (label) {
            SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), TRUE);
        }
    }
    if (title) {
        SendMessageW(title, WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    }
}

// ---------------------------------------------------------------------------
//  Sincronizzazione dei controlli
// ---------------------------------------------------------------------------
void BreathClickEditor::syncFromPublishedValues(bool force) {
    const uint32_t revision = Runtime::parameterRevision();
    if (!force && revision == lastRevision_) {
        return;
    }
    lastRevision_ = revision;

    auto sliderValue = [](int index) {
        return static_cast<int>(std::lround(
            std::clamp(Runtime::parameterValue(index), 0.0, 1.0) * kSliderRange));
    };

    SendMessageW(breathThresholdSlider_, TBM_SETPOS, TRUE, sliderValue(kBreathThresholdId));
    SendMessageW(clickThresholdSlider_, TBM_SETPOS, TRUE, sliderValue(kClickThresholdId));
    SendMessageW(breathReductionSlider_, TBM_SETPOS, TRUE, sliderValue(kBreathReductionId));
    SendMessageW(clickReductionSlider_, TBM_SETPOS, TRUE, sliderValue(kClickReductionId));
    SendMessageW(breathSensitivitySlider_, TBM_SETPOS, TRUE, sliderValue(kBreathSensitivityId));
    SendMessageW(clickSensitivitySlider_, TBM_SETPOS, TRUE, sliderValue(kClickSensitivityId));
    SendMessageW(attackSlider_, TBM_SETPOS, TRUE, sliderValue(kAttackId));
    SendMessageW(releaseSlider_, TBM_SETPOS, TRUE, sliderValue(kReleaseId));
    SendMessageW(minBreathSlider_, TBM_SETPOS, TRUE, sliderValue(kMinBreathLengthId));
    SendMessageW(minClickSlider_, TBM_SETPOS, TRUE, sliderValue(kMinClickLengthId));

    SendMessageW(bypassCheck_, BM_SETCHECK,
                 bypassFromNormalized(Runtime::parameterValue(kBypassId)) ? BST_CHECKED : BST_UNCHECKED,
                 0);
    SendMessageW(directEditCheck_, BM_SETCHECK,
                 directEditFromNormalized(Runtime::parameterValue(kDirectEditId)) ? BST_CHECKED : BST_UNCHECKED,
                 0);
    SendMessageW(modeCombo_, CB_SETCURSEL,
                 static_cast<WPARAM>(modeFromNormalized(Runtime::parameterValue(kModeId))), 0);
    SendMessageW(deviceCombo_, CB_SETCURSEL,
                 static_cast<WPARAM>(deviceFromNormalized(Runtime::parameterValue(kDeviceId))), 0);
}

void BreathClickEditor::pushParameter(int index, double normalized) {
    if (!controller_) return;
    const ParamID id = static_cast<ParamID>(index);
    const ParamValue value = std::clamp(normalized, 0.0, 1.0);

    controller_->beginEdit(id);
    controller_->setParamNormalized(id, value);
    controller_->performEdit(id, value);
    controller_->endEdit(id);

    Runtime::setParameterValue(index, value);
    Runtime::bumpParameterRevision();
    lastRevision_ = Runtime::parameterRevision();
}

void BreathClickEditor::updateStatusText() {
    Runtime::Counters& counters = Runtime::counters();

    const std::string deviceLabel = Runtime::deviceLabel();
    const std::wstring deviceWide(deviceLabel.begin(), deviceLabel.end());
    SetWindowTextW(deviceText_, deviceWide.c_str());

    const bool gpuFallback = counters.gpuFallback.load(std::memory_order_relaxed);
    const std::string vad = Runtime::vadStatus();
    std::wstring vadWide(vad.begin(), vad.end());

    std::wstring status;
    if (!counters.engineRunning.load(std::memory_order_relaxed)) {
        status = L"motore di analisi non avviato";
    } else {
        status = L"motore attivo - gate vocale: " + vadWide;
        if (gpuFallback) {
            status += L"  [GPU non disponibile: fallback su CPU]";
        }
    }
    SetWindowTextW(statusText_, status.c_str());

    // VU meter.
    const float levelDb = counters.inputLevelDb.load(std::memory_order_relaxed);
    displayedPeak_ = levelDb > displayedPeak_
        ? levelDb
        : displayedPeak_ - 1.2f;
    if (displayedPeak_ < -70.0f) displayedPeak_ = -70.0f;
    const int meterPercent = static_cast<int>(std::clamp((displayedPeak_ + 60.0f) / 60.0f * 100.0f,
                                                        0.0f, 100.0f));
    SendMessageW(vuMeter_, PBM_SETPOS, static_cast<WPARAM>(meterPercent), 0);

    auto setLamp = [](HWND lamp, bool active) {
        if (!lamp) return;
        SetWindowTextW(lamp, active ? L"ATTIVO" : L"-");
        InvalidateRect(lamp, nullptr, TRUE);
    };
    setLamp(breathLamp_, counters.breathActive.load(std::memory_order_relaxed));
    setLamp(clickLamp_, counters.clickActive.load(std::memory_order_relaxed));

    const float reduction = counters.gainReductionDb.load(std::memory_order_relaxed);
    const float breathScore = counters.breathScore.load(std::memory_order_relaxed);
    const float clickScore = counters.clickScore.load(std::memory_order_relaxed);

    wchar_t stats[256] = {};
    swprintf(stats, 256,
             L"Respiri rilevati: %llu   Click rilevati: %llu   Punteggi: respiro %.2f / click %.2f   "
             L"Attenuazione: %.1f dB",
             static_cast<unsigned long long>(counters.breathCount.load(std::memory_order_relaxed)),
             static_cast<unsigned long long>(counters.clickCount.load(std::memory_order_relaxed)),
             static_cast<double>(breathScore),
             static_cast<double>(clickScore),
             static_cast<double>(reduction));
    SetWindowTextW(statsText_, stats);
}

// ---------------------------------------------------------------------------
//  Messaggi
// ---------------------------------------------------------------------------
LRESULT CALLBACK BreathClickEditor::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    BreathClickEditor* editor =
        reinterpret_cast<BreathClickEditor*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        editor = static_cast<BreathClickEditor*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(editor));
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (!editor) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    switch (message) {
        case WM_TIMER:
            if (wParam == kTimerId) {
                editor->onTimer();
            }
            return 0;

        case WM_COMMAND:
            editor->onCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;

        case WM_HSCROLL:
            editor->onHorizontalScroll(reinterpret_cast<HWND>(lParam));
            return 0;

        case WM_VSCROLL:
            editor->onVerticalScroll(reinterpret_cast<HWND>(lParam));
            return 0;

        case WM_DRAWITEM:
            editor->onDrawItem(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;

        case WM_CTLCOLORSTATIC: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            HWND control = reinterpret_cast<HWND>(lParam);
            SetBkMode(dc, TRANSPARENT);
            if (control == editor->breathLamp_) {
                const bool active = Runtime::counters().breathActive.load(std::memory_order_relaxed);
                SetTextColor(dc, active ? RGB(255, 200, 60) : RGB(120, 128, 140));
                return reinterpret_cast<LRESULT>(editor->panelBrush_);
            }
            if (control == editor->clickLamp_) {
                const bool active = Runtime::counters().clickActive.load(std::memory_order_relaxed);
                SetTextColor(dc, active ? RGB(255, 90, 90) : RGB(120, 128, 140));
                return reinterpret_cast<LRESULT>(editor->panelBrush_);
            }
            SetTextColor(dc, RGB(216, 222, 230));
            return reinterpret_cast<LRESULT>(editor->backgroundBrush_);
        }

        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
            SetTextColor(reinterpret_cast<HDC>(wParam), RGB(216, 222, 230));
            return reinterpret_cast<LRESULT>(editor->backgroundBrush_);

        case WM_ERASEBKGND: {
            RECT rect = {};
            GetClientRect(hwnd, &rect);
            FillRect(reinterpret_cast<HDC>(wParam), &rect, editor->backgroundBrush_);
            return 1;
        }

        case WM_PAINT:
            editor->onPaint();
            return 0;

        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return DefWindowProcW(hwnd, message, wParam, lParam);

        default:
            break;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void BreathClickEditor::onTimer() {
    syncFromPublishedValues(false);
    updateStatusText();
}

void BreathClickEditor::onCommand(int controlId, int notificationCode) {
    switch (controlId) {
        case kIdBypass:
            if (notificationCode == BN_CLICKED) {
                const bool checked = SendMessageW(bypassCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
                pushParameter(kBypassId, checked ? 1.0 : 0.0);
            }
            break;

        case kIdDirectEdit:
            if (notificationCode == BN_CLICKED) {
                const bool checked = SendMessageW(directEditCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
                pushParameter(kDirectEditId, checked ? 1.0 : 0.0);
            }
            break;

        case kIdModeCombo:
            if (notificationCode == CBN_SELCHANGE) {
                const int selection = static_cast<int>(SendMessageW(modeCombo_, CB_GETCURSEL, 0, 0));
                if (selection >= 0) {
                    pushParameter(kModeId, modeToNormalized(selection));
                }
            }
            break;

        case kIdDeviceCombo:
            if (notificationCode == CBN_SELCHANGE) {
                const int selection = static_cast<int>(SendMessageW(deviceCombo_, CB_GETCURSEL, 0, 0));
                if (selection >= 0) {
                    pushParameter(kDeviceId, deviceToNormalized(selection));
                }
            }
            break;

        default:
            break;
    }
}

void BreathClickEditor::onHorizontalScroll(HWND control) {
    struct SliderBinding {
        HWND handle;
        int parameterIndex;
    };

    const SliderBinding bindings[] = {
        {breathThresholdSlider_, kBreathThresholdId},
        {clickThresholdSlider_, kClickThresholdId},
        {breathReductionSlider_, kBreathReductionId},
        {clickReductionSlider_, kClickReductionId},
        {breathSensitivitySlider_, kBreathSensitivityId},
        {clickSensitivitySlider_, kClickSensitivityId},
        {attackSlider_, kAttackId},
        {releaseSlider_, kReleaseId},
        {minBreathSlider_, kMinBreathLengthId},
        {minClickSlider_, kMinClickLengthId}};

    for (const SliderBinding& binding : bindings) {
        if (binding.handle != control) {
            continue;
        }
        // Il parametro viene inviato al rilascio del cursore, non a ogni
        // pixel: evita una valanga di notifiche verso l'host.
        const int position = static_cast<int>(SendMessageW(control, TBM_GETPOS, 0, 0));
        const double normalized = static_cast<double>(position) / kSliderRange;
        pushParameter(binding.parameterIndex, normalized);
        return;
    }
}

void BreathClickEditor::onVerticalScroll(HWND /*control*/) {
    // Le tendine sono gestite da WM_COMMAND con CBN_SELCHANGE.
}

void BreathClickEditor::onPaint() {
    PAINTSTRUCT paint = {};
    HDC dc = BeginPaint(window_, &paint);

    RECT client = {};
    GetClientRect(window_, &client);
    FillRect(dc, &client, backgroundBrush_);

    if (dc) {
        // Pannello superiore.
        RECT panel = {12, 68, kWidth - 12, 180};
        FillRect(dc, &panel, panelBrush_);
        FrameRect(dc, &panel, reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
        EndPaint(window_, &paint);
    }
}

void BreathClickEditor::onDrawItem(const DRAWITEMSTRUCT* drawItem) {
    if (!drawItem) return;

    // Solo le spie sono owner-draw; il resto lo disegna Windows.
    if (drawItem->CtlID != kIdBreathLamp && drawItem->CtlID != kIdClickLamp) {
        return;
    }

    const bool isBreath = drawItem->CtlID == kIdBreathLamp;
    const bool active = isBreath
        ? Runtime::counters().breathActive.load(std::memory_order_relaxed)
        : Runtime::counters().clickActive.load(std::memory_order_relaxed);

    COLORREF background = RGB(40, 46, 54);
    if (active) {
        background = isBreath ? RGB(196, 140, 20) : RGB(190, 50, 50);
    }

    HBRUSH brush = CreateSolidBrush(background);
    FillRect(drawItem->hDC, &drawItem->rcItem, brush);
    DeleteObject(brush);

    SetBkMode(drawItem->hDC, TRANSPARENT);
    SetTextColor(drawItem->hDC, active ? RGB(20, 20, 20) : RGB(150, 158, 170));

    wchar_t text[32] = {};
    GetWindowTextW(drawItem->hwndItem, text, 32);
    DrawTextW(drawItem->hDC, text, -1, const_cast<RECT*>(&drawItem->rcItem),
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

} // namespace BreathClick

#endif // _WIN32

#include "editor_window.h"

#ifdef _WIN32

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>

#include "core/detect/offline_analyzer.h"
#include "core/edit/wav_io.h"
#include "editor_commands.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "winmm.lib")

using namespace bc;

namespace {

constexpr wchar_t kWindowClass[] = L"BreathClickEditorWindow";
constexpr int kIdWaveform = 2000;

// --- barra dei comandi -----------------------------------------------------
enum ToolbarId : int {
    kIdOpen = 2100,
    kIdSave,
    kIdExport,
    kIdAnalyze,
    kIdSettings,
    kIdPlay,
    kIdStop,
    kIdGain,
    kIdGainValue,
    kIdStatus
};

// --- finestra delle impostazioni -------------------------------------------
enum SettingsId : int {
    kIdSetFirst = 3000,
    kIdSetBreathThreshold = 3000,
    kIdSetClickThreshold,
    kIdSetBreathSensitivity,
    kIdSetClickSensitivity,
    kIdSetMinBreath,
    kIdSetMinClick,
    kIdSetPauseGate,
    kIdSetDevice,
    kIdSetOk,
    kIdSetCancel
};

constexpr int kSliderResolution = 1000;

std::wstring toWide(const std::string& text) {
    if (text.empty()) return {};
    const int needed = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (needed <= 1) return {};
    std::wstring result(static_cast<size_t>(needed - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), needed);
    return result;
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string result(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, result.data(), needed, nullptr, nullptr);
    return result;
}

std::string formatSeconds(double seconds) {
    char buffer[64] = {};
    std::snprintf(buffer, sizeof(buffer), "%.3f s", seconds);
    return buffer;
}

std::string formatTimecode(double seconds) {
    char buffer[64] = {};
    const int minutes = static_cast<int>(seconds / 60.0);
    const double rest = seconds - minutes * 60.0;
    std::snprintf(buffer, sizeof(buffer), "%d:%06.3f", minutes, rest);
    return buffer;
}

// Percorso del modello VAD accanto all'eseguibile.
std::wstring resolveModelPath() {
    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};

    std::wstring full(path, length);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    return full.substr(0, slash) + L"\\models\\breath-detector.onnx";
}

// ---------------------------------------------------------------------------
//  Finestra delle impostazioni di rilevamento
//
//  E' un dialogo modale semplice: la finestra principale resta bloccata finche'
//  non si chiude, cosi' i parametri non cambiano sotto un'analisi in corso.
// ---------------------------------------------------------------------------
struct SettingsDialogState {
    DetectorSettings* settings = nullptr;
    bool accepted = false;
    HWND breathThreshold = nullptr;
    HWND clickThreshold = nullptr;
    HWND breathSensitivity = nullptr;
    HWND clickSensitivity = nullptr;
    HWND minBreath = nullptr;
    HWND minClick = nullptr;
    HWND pauseGate = nullptr;
    HWND device = nullptr;
    HWND breathValue = nullptr;
    HWND clickValue = nullptr;
    HWND breathSensValue = nullptr;
    HWND clickSensValue = nullptr;
    HWND minBreathValue = nullptr;
    HWND minClickValue = nullptr;
    HFONT font = nullptr;
};
SettingsDialogState* g_settingsDialog = nullptr;

void setControlFont(HWND control, HFONT font) {
    if (control && font) {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
}

void updateSettingsLabels(SettingsDialogState& state) {
    if (!state.settings) return;

    wchar_t buffer[64] = {};

    const int breathPercent = static_cast<int>(SendMessageW(state.breathThreshold, TBM_GETPOS, 0, 0) / 10.0);
    swprintf(buffer, 64, L"%d %%", breathPercent);
    SetWindowTextW(state.breathValue, buffer);

    const int clickPercent = static_cast<int>(SendMessageW(state.clickThreshold, TBM_GETPOS, 0, 0) / 10.0);
    swprintf(buffer, 64, L"%d %%", clickPercent);
    SetWindowTextW(state.clickValue, buffer);

    const int breathSens = static_cast<int>(SendMessageW(state.breathSensitivity, TBM_GETPOS, 0, 0) / 10.0);
    swprintf(buffer, 64, L"%d %%", breathSens);
    SetWindowTextW(state.breathSensValue, buffer);

    const int clickSens = static_cast<int>(SendMessageW(state.clickSensitivity, TBM_GETPOS, 0, 0) / 10.0);
    swprintf(buffer, 64, L"%d %%", clickSens);
    SetWindowTextW(state.clickSensValue, buffer);

    swprintf(buffer, 64, L"%d ms", static_cast<int>(SendMessageW(state.minBreath, TBM_GETPOS, 0, 0)));
    SetWindowTextW(state.minBreathValue, buffer);

    swprintf(buffer, 64, L"%d ms", static_cast<int>(SendMessageW(state.minClick, TBM_GETPOS, 0, 0)));
    SetWindowTextW(state.minClickValue, buffer);
}

LRESULT CALLBACK settingsProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    SettingsDialogState* state = g_settingsDialog;

    switch (message) {
        case WM_HSCROLL:
        case WM_COMMAND:
            if (state && LOWORD(wParam) == kIdSetOk) {
                DetectorSettings& settings = *state->settings;
                settings.breathThreshold =
                    static_cast<float>(SendMessageW(state->breathThreshold, TBM_GETPOS, 0, 0)) / kSliderResolution;
                settings.clickThreshold =
                    static_cast<float>(SendMessageW(state->clickThreshold, TBM_GETPOS, 0, 0)) / kSliderResolution;
                settings.breathSensitivity =
                    static_cast<float>(SendMessageW(state->breathSensitivity, TBM_GETPOS, 0, 0)) / kSliderResolution;
                settings.clickSensitivity =
                    static_cast<float>(SendMessageW(state->clickSensitivity, TBM_GETPOS, 0, 0)) / kSliderResolution;
                settings.minBreathMs = static_cast<int>(SendMessageW(state->minBreath, TBM_GETPOS, 0, 0));
                settings.minClickMs = static_cast<int>(SendMessageW(state->minClick, TBM_GETPOS, 0, 0));
                settings.requirePauseForBreath =
                    SendMessageW(state->pauseGate, BM_GETCHECK, 0, 0) == BST_CHECKED;

                const int deviceIndex = static_cast<int>(SendMessageW(state->device, CB_GETCURSEL, 0, 0));
                settings.device = deviceIndex == 1 ? DeviceRequest::Gpu
                                : deviceIndex == 2 ? DeviceRequest::Cpu
                                                   : DeviceRequest::Auto;

                state->accepted = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (state && LOWORD(wParam) == kIdSetCancel) {
                DestroyWindow(hwnd);
                return 0;
            }
            if (state) updateSettingsLabels(*state);
            return 0;

        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            // Nessun PostQuitMessage: chiudere il dialogo non deve terminare
            // l'applicazione. Il ciclo modale si accorge della distruzione da
            // solo, perche' interroga IsWindow invece di bloccarsi su GetMessage.
            return 0;

        case WM_CTLCOLORSTATIC: {
            SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
            SetTextColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNTEXT));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        }

        case WM_ERASEBKGND: {
            RECT client = {};
            GetClientRect(hwnd, &client);
            FillRect(reinterpret_cast<HDC>(wParam), &client, GetSysColorBrush(COLOR_BTNFACE));
            return 1;
        }

        default:
            break;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool showSettingsDialog(HWND parent, DetectorSettings& settings) {
    static bool classRegistered = false;
    if (!classRegistered) {
        WNDCLASSEXW windowClass = {};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.lpfnWndProc = settingsProc;
        windowClass.hInstance = GetModuleHandle(nullptr);
        windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
        windowClass.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        windowClass.lpszClassName = L"BreathClickSettingsDialog";
        RegisterClassExW(&windowClass);
        classRegistered = true;
    }

    SettingsDialogState state;
    state.settings = &settings;
    state.font = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH, L"Segoe UI");
    g_settingsDialog = &state;

    const int width = 460;
    const int height = 470;

    RECT parentRect = {};
    GetWindowRect(parent, &parentRect);
    const int x = parentRect.left + ((parentRect.right - parentRect.left) - width) / 2;
    const int y = parentRect.top + ((parentRect.bottom - parentRect.top) - height) / 2;

    HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME, L"BreathClickSettingsDialog",
                                  L"Impostazioni di rilevamento",
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU,
                                  x, y, width, height, parent, nullptr,
                                  GetModuleHandle(nullptr), nullptr);
    if (!dialog) {
        DeleteObject(state.font);
        g_settingsDialog = nullptr;
        return false;
    }

    int cursorY = 16;
    auto addSlider = [&](int id, const wchar_t* label, HWND* slider, HWND* value,
                         int low, int high, int position) {
        HWND text = CreateWindowExW(0, L"STATIC", label, WS_CHILD | WS_VISIBLE,
                                    18, cursorY, 300, 18, dialog, nullptr, nullptr, nullptr);
        setControlFont(text, state.font);

        *value = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_RIGHT,
                                 330, cursorY, 100, 18, dialog, nullptr, nullptr, nullptr);
        setControlFont(*value, state.font);

        *slider = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
                                  WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
                                  18, cursorY + 20, 412, 24, dialog,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
        SendMessageW(*slider, TBM_SETRANGE, TRUE, MAKELPARAM(low, high));
        SendMessageW(*slider, TBM_SETPOS, TRUE, position);
        cursorY += 54;
    };

    addSlider(kIdSetBreathThreshold, L"Soglia respiri", &state.breathThreshold, &state.breathValue,
              0, kSliderResolution, static_cast<int>(settings.breathThreshold * kSliderResolution));
    addSlider(kIdSetClickThreshold, L"Soglia click", &state.clickThreshold, &state.clickValue,
              0, kSliderResolution, static_cast<int>(settings.clickThreshold * kSliderResolution));
    addSlider(kIdSetBreathSensitivity, L"Sensibilita' respiri", &state.breathSensitivity,
              &state.breathSensValue, 0, kSliderResolution,
              static_cast<int>(settings.breathSensitivity * kSliderResolution));
    addSlider(kIdSetClickSensitivity, L"Sensibilita' click", &state.clickSensitivity,
              &state.clickSensValue, 0, kSliderResolution,
              static_cast<int>(settings.clickSensitivity * kSliderResolution));

    // Le durate minime usano direttamente i millisecondi come valore del
    // cursore: l'intervallo utile e' gia' ristretto.
    addSlider(kIdSetMinBreath, L"Durata minima respiro", &state.minBreath, &state.minBreathValue,
              30, 300, std::max(30, std::min(300, settings.minBreathMs)));
    addSlider(kIdSetMinClick, L"Durata minima click", &state.minClick, &state.minClickValue,
              1, 20, std::max(1, std::min(20, settings.minClickMs)));

    HWND pauseGate = CreateWindowExW(0, L"BUTTON",
                                     L"I respiri devono stare in una pausa (non dentro una parola)",
                                     WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                     18, cursorY, 412, 22, dialog,
                                     reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdSetPauseGate)),
                                     nullptr, nullptr);
    setControlFont(pauseGate, state.font);
    state.pauseGate = pauseGate;
    SendMessageW(pauseGate, BM_SETCHECK, settings.requirePauseForBreath ? BST_CHECKED : BST_UNCHECKED, 0);
    cursorY += 34;

    HWND deviceLabel = CreateWindowExW(0, L"STATIC", L"Dispositivo per il gate vocale",
                                       WS_CHILD | WS_VISIBLE, 18, cursorY, 300, 18,
                                       dialog, nullptr, nullptr, nullptr);
    setControlFont(deviceLabel, state.font);

    HWND device = CreateWindowExW(0, L"COMBOBOX", L"",
                                  WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                                  18, cursorY + 20, 200, 120, dialog,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdSetDevice)),
                                  nullptr, nullptr);
    SendMessageW(device, WM_SETFONT, reinterpret_cast<WPARAM>(state.font), TRUE);
    const wchar_t* deviceNames[] = {L"Auto (consigliato)", L"GPU (CUDA)", L"CPU"};
    for (const wchar_t* name : deviceNames) {
        SendMessageW(device, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
    }
    const int deviceIndex = settings.device == DeviceRequest::Gpu ? 1
                          : settings.device == DeviceRequest::Cpu ? 2 : 0;
    SendMessageW(device, CB_SETCURSEL, static_cast<WPARAM>(deviceIndex), 0);
    state.device = device;
    cursorY += 60;

    HWND ok = CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                              230, cursorY, 96, 30, dialog,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdSetOk)), nullptr, nullptr);
    setControlFont(ok, state.font);

    HWND cancel = CreateWindowExW(0, L"BUTTON", L"Annulla", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                  334, cursorY, 96, 30, dialog,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdSetCancel)),
                                  nullptr, nullptr);
    setControlFont(cancel, state.font);

    updateSettingsLabels(state);

    EnableWindow(parent, FALSE);
    ShowWindow(dialog, SW_SHOW);
    SetFocus(ok);

    // Ciclo modale: la finestra principale resta disabilitata finche' il
    // dialogo non viene chiuso.
    //
    // Si usa PeekMessage + WaitMessage invece di GetMessage perche' la
    // condizione di uscita e' la distruzione della finestra: con GetMessage si
    // resterebbe bloccati in attesa di un messaggio che non arriva piu'.
    MSG message = {};
    while (IsWindow(dialog)) {
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                PostQuitMessage(static_cast<int>(message.wParam));
                break;
            }
            if (!IsDialogMessageW(dialog, &message)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        } else {
            WaitMessage();
        }
    }

    EnableWindow(parent, TRUE);
    SetForegroundWindow(parent);

    if (state.font) DeleteObject(state.font);
    g_settingsDialog = nullptr;
    return state.accepted;
}

// ---------------------------------------------------------------------------
//  Menu
// ---------------------------------------------------------------------------
struct MenuEntry {
    UINT flags;
    UINT_PTR id;
    const wchar_t* text;
};

HMENU buildMenu(const MenuEntry* entries, size_t count) {
    HMENU menu = CreatePopupMenu();
    for (size_t i = 0; i < count; ++i) {
        AppendMenuW(menu, entries[i].flags, entries[i].id, entries[i].text);
    }
    return menu;
}

} // namespace

namespace bc {

// ===========================================================================
//  EditorWindow
// ===========================================================================
EditorWindow::EditorWindow() = default;

EditorWindow::~EditorWindow() {
    player_.close();
    if (backgroundBrush_) DeleteObject(backgroundBrush_);
    if (uiFont_) DeleteObject(uiFont_);
}

bool EditorWindow::create(HINSTANCE instance) {
    instance_ = instance;

    INITCOMMONCONTROLSEX controls = {};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&controls);

    backgroundBrush_ = CreateSolidBrush(RGB(34, 38, 44));
    uiFont_ = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH, L"Segoe UI");

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &EditorWindow::windowProc;
    windowClass.hInstance = instance;
    // L'icona dell'applicazione, presa dalla risorsa 1 del modulo. Se per
    // qualsiasi motivo non ci fosse, si ripiega su quella di sistema invece di
    // lasciare la finestra senza icona.
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!windowClass.hIcon) {
        windowClass.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(IDI_APPLICATION));
    }
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = backgroundBrush_;
    windowClass.lpszClassName = kWindowClass;
    windowClass.hIconSm = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!windowClass.hIconSm) {
        windowClass.hIconSm = LoadIconW(nullptr, MAKEINTRESOURCEW(IDI_APPLICATION));
    }

    if (!RegisterClassExW(&windowClass)) {
        return false;
    }

    window_ = CreateWindowExW(0, kWindowClass, L"BreathClick Editor",
                              WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                              CW_USEDEFAULT, CW_USEDEFAULT, 1180, 700,
                              nullptr, nullptr, instance, this);
    if (!window_) {
        return false;
    }

    ShowWindow(window_, SW_SHOW);
    UpdateWindow(window_);
    return true;
}

LRESULT CALLBACK EditorWindow::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    EditorWindow* self = reinterpret_cast<EditorWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<EditorWindow*>(create->lpCreateParams);

        // La finestra va registrata SUBITO, qui.
        //
        // WM_CREATE arriva durante CreateWindowExW, cioe' PRIMA che il
        // chiamante possa assegnare il valore di ritorno a window_. Senza questa
        // riga createChildren() lavora con window_ ancora nullo: pulsanti,
        // barra di stato e vista della forma d'onda vengono creati con genitore
        // nullo, quindi diventano finestre di primo livello che vagano sullo
        // schermo invece di stare dentro la finestra.
        //
        // Sintomo: la finestra si apre, il titolo e' corretto, e dentro e' vuota.
        self->window_ = hwnd;

        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (!self) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    return self->handleMessage(message, wParam, lParam);
}

void EditorWindow::createChildren() {
    auto makeButton = [this](int id, const wchar_t* text, int x, int width) {
        HWND button = CreateWindowExW(0, L"BUTTON", text,
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      x, 7, width, 26, window_,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                      instance_, nullptr);
        SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);
        return button;
    };

    // ATTENZIONE: questi pulsanti devono usare gli ID di EditorCommand, non
    // quelli della barra. WM_COMMAND arriva con l'ID del pulsante e onCommand()
    // riconosce solo gli EditorCommand: con un ID diverso ogni clic cade nel
    // `default:` e non succede assolutamente nulla, senza alcun errore.
    openButton_ = makeButton(EditorCommand::kFileOpen, L"Apri...", 8, 84);
    saveButton_ = makeButton(EditorCommand::kFileSaveAs, L"Salva con nome...", 96, 130);
    exportButton_ = makeButton(EditorCommand::kFileExport, L"Esporta...", 230, 96);

    analyzeButton_ = makeButton(EditorCommand::kAnalyze, L"Analizza", 350, 96);
    settingsButton_ = makeButton(EditorCommand::kAnalyzeSettings, L"Impostazioni...", 450, 118);

    playButton_ = makeButton(EditorCommand::kTransportPlay, L"Riproduci", 596, 96);
    stopButton_ = makeButton(EditorCommand::kTransportStop, L"Stop", 696, 60);

    gainLabel_ = CreateWindowExW(0, L"STATIC", L"Guadagno generale", WS_CHILD | WS_VISIBLE,
                                 780, 4, 150, 16, window_, nullptr, instance_, nullptr);
    SendMessageW(gainLabel_, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);

    gainValue_ = CreateWindowExW(0, L"STATIC", L"0.0 dB", WS_CHILD | WS_VISIBLE | SS_RIGHT,
                                 1050, 4, 90, 16, window_, nullptr, instance_, nullptr);
    SendMessageW(gainValue_, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);

    gainSlider_ = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
                                  WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
                                  780, 20, 360, 20, window_,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdGain)),
                                  instance_, nullptr);
    // Da -24 dB a 0 dB, con lo zero in cima.
    SendMessageW(gainSlider_, TBM_SETRANGE, TRUE, MAKELPARAM(0, 240));
    SendMessageW(gainSlider_, TBM_SETPOS, TRUE, 0);

    statusBar_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
                                 8, 0, 400, 18, window_,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdStatus)),
                                 instance_, nullptr);
    SendMessageW(statusBar_, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);

    view_.create(window_, kIdWaveform, instance_);

    // La vista notifica la finestra quando cambia qualcosa che va riflesso
    // nella barra di stato o nel titolo.
    view_.onSelectionChanged = [this]() { updateStatusBar(); updateCommandState(); };
    view_.onRegionSelected = [this](int) { updateStatusBar(); updateCommandState(); };
    view_.onRegionChanged = [this](int) { markDocumentChanged(false); updateStatusBar(); };
    view_.onCursorMoved = [this](int64_t frame) {
        view_.setPlayhead(frame);
        updateStatusBar();
    };
    view_.onViewChanged = [this]() { updateStatusBar(); };
    view_.onDoubleClick = [this](int64_t frame) {
        // Doppio clic: porta la testina li' e suona da quel punto.
        view_.setPlayhead(frame);
        if (!document_.isLoaded()) return;
        if (!ensurePlayerOpen()) return;
        renderIfNeeded(true);
        player_.play(frame);
        updateCommandState();
    };
}

void EditorWindow::createMenus() {
    mainMenu_ = CreateMenu();

    const MenuEntry fileEntries[] = {
        {MF_STRING, EditorCommand::kFileOpen, L"Apri...\tCtrl+O"},
        {MF_STRING, EditorCommand::kFileSaveAs, L"Salva con nome...\tCtrl+S"},
        {MF_STRING, EditorCommand::kFileExport, L"Esporta audio corretto...\tCtrl+E"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kFileExit, L"Esci"}};


    const MenuEntry editEntries[] = {
        {MF_STRING, EditorCommand::kEditUndo, L"Annulla\tCtrl+Z"},
        {MF_STRING, EditorCommand::kEditRedo, L"Ripristina\tCtrl+Y"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kEditSelectAll, L"Seleziona tutto\tCtrl+A"},
        {MF_STRING, EditorCommand::kEditDeselect, L"Deseleziona\tEsc"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kEditCut, L"Taglia (togli e richiudi)\tCtrl+X"},
        {MF_STRING, EditorCommand::kEditDeleteSelection, L"Elimina selezione\tCanc"},
        {MF_STRING, EditorCommand::kEditSilenceSelection, L"Silenzia selezione"},
        {MF_STRING, EditorCommand::kEditCropToSelection, L"Ritaglia sulla selezione"},
        {MF_STRING, EditorCommand::kEditInsertSilence, L"Inserisci silenzio (0,5 s)"}};

    const MenuEntry detectEntries[] = {
        {MF_STRING, EditorCommand::kAnalyze, L"Analizza\tCtrl+R"},
        {MF_STRING, EditorCommand::kAnalyzeSettings, L"Impostazioni di rilevamento..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kClearRegions, L"Cancella tutte le regioni"}};

    const MenuEntry regionEntries[] = {
        {MF_STRING, EditorCommand::kRegionAddAtSelection, L"Aggiungi regione sulla selezione"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionDelete, L"Elimina regione"},
        {MF_STRING, EditorCommand::kRegionToggleEnabled, L"Attiva / disattiva regione"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionSetBreath, L"Tipo: respiro"},
        {MF_STRING, EditorCommand::kRegionSetClick, L"Tipo: click"},
        {MF_STRING, EditorCommand::kRegionRepairToggle, L"Ripara il click per interpolazione"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionGainDown, L"Attenua di piu' (3 dB)"},
        {MF_STRING, EditorCommand::kRegionGainUp, L"Attenua di meno (3 dB)"},
        {MF_STRING, EditorCommand::kRegionGainReset, L"Riporta a -18 dB"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionShortenHalf, L"Dimezza i fiati (taglia e richiudi)"},
        {MF_STRING, EditorCommand::kRegionShortenThird, L"Riduci i fiati a un terzo"},
        {MF_STRING, EditorCommand::kRegionShortenQuarter, L"Riduci i fiati a un quarto"}};

    const MenuEntry viewEntries[] = {
        {MF_STRING, EditorCommand::kViewZoomIn, L"Ingrandisci\t+"},
        {MF_STRING, EditorCommand::kViewZoomOut, L"Riduci\t-"},
        {MF_STRING, EditorCommand::kViewZoomFit, L"Adatta alla finestra"},
        {MF_STRING, EditorCommand::kViewZoomSelection, L"Zoom sulla selezione"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kTransportPlay, L"Riproduci / Pausa\tSpazio"},
        {MF_STRING, EditorCommand::kTransportPlaySelection, L"Riproduci la selezione"},
        {MF_STRING, EditorCommand::kTransportStop, L"Ferma"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kGoToStart, L"Vai all'inizio\tHome"},
        {MF_STRING, EditorCommand::kGoToEnd, L"Vai alla fine\tFine"}};

    const MenuEntry fadeEntries[] = {
        {MF_STRING, EditorCommand::kFadeSet, L"Applica fade di ingresso e uscita (50 ms)"},
        {MF_STRING, EditorCommand::kFadeClear, L"Rimuovi i fade"}};


#include "editor_window.h"

#ifdef _WIN32

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>

#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>

#include "core/detect/offline_analyzer.h"
#include "core/edit/wav_io.h"
#include "editor_commands.h"
#include "studio_batch.h"
#include "studio_dialogs.h"
#include "studio_engine.h"
#include "studio_session.h"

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

// Cartella dei profili, accanto all'eseguibile.
//
// Accanto e non nel progetto: i profili sono dati dell'utente, creati man
// mano o addestrati, e devono seguire il programma installato, non la
// cartella dei sorgenti.
std::string resolveModelsRoot() {
    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};

    std::wstring full(path, length);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};

    const std::wstring cartella = full.substr(0, slash) + L"\\models";
    const int needed = WideCharToMultiByte(CP_UTF8, 0, cartella.c_str(), -1,
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string risultato(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, cartella.c_str(), -1, risultato.data(),
                        needed, nullptr, nullptr);
    return risultato;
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
    controls.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES;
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

    window_ = CreateWindowExW(0, kWindowClass, L"BreathClick Studio 0.2.0-beta",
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
    createFileListPanel();
    createRegionPanel();
    createTooltips();

    // La vista notifica la finestra quando cambia qualcosa che va riflesso
    // nella barra di stato o nel titolo.
    view_.onSelectionChanged = [this]() { updateStatusBar(); updateCommandState(); };
    view_.onRegionSelected = [this](int) {
        refreshRegionPanel(true);
        updateStatusBar();
        updateCommandState();
    };
    view_.onRegionChanged = [this](int) {
        refreshRegionPanel(true);
        markDocumentChanged(false);
        updateStatusBar();
    };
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
        {MF_STRING, EditorCommand::kFileOpenInTrack, L"Apri come nuova traccia..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kFileSaveAs, L"Salva con nome...\tCtrl+S"},
        {MF_STRING, EditorCommand::kFileExport, L"Esporta audio corretto...\tCtrl+E"},
        {MF_STRING, EditorCommand::kFileExportDataset, L"Esporta correzioni per l'addestramento (accanto al file)\tCtrl+Shift+E"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kFileSaveSession, L"Salva sessione..."},
        {MF_STRING, EditorCommand::kFileOpenSession, L"Apri sessione..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kFileExit, L"Esci"}};


    const MenuEntry projectEntries[] = {
        {MF_STRING, EditorCommand::kProjectOpenFolder, L"Apri cartella di WAV..."},
        {MF_STRING, EditorCommand::kProjectOpen, L"Apri progetto..."},
        {MF_STRING, EditorCommand::kProjectSave, L"Salva progetto"},
        {MF_STRING, EditorCommand::kProjectSaveAs, L"Salva progetto con nome..."},
        {MF_STRING, EditorCommand::kProjectRecover, L"Riprendi autosalvataggio"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kProjectAnalyzeAll, L"Analizza tutti i file"},
        {MF_STRING, EditorCommand::kProjectMarkReviewed, L"Reimposta inclusi tutti gli eventi del file"},
        {MF_STRING, EditorCommand::kProjectApproveAllFiles, L"Includi tutti gli eventi di tutti i file"},
        {MF_STRING, EditorCommand::kProjectExportAll, L"Elabora ed esporta tutti i file..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kProjectPreviousFile, L"File precedente\tCtrl+PagSu"},
        {MF_STRING, EditorCommand::kProjectNextFile, L"File successivo\tCtrl+PagGiù"}};

    const MenuEntry editEntries[] = {
        {MF_STRING, EditorCommand::kEditUndo, L"Annulla\tCtrl+Z"},
        {MF_STRING, EditorCommand::kEditRedo, L"Ripristina\tCtrl+Y"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kEditSelectAll, L"Seleziona tutto\tCtrl+A"},
        {MF_STRING, EditorCommand::kEditDeselect, L"Deseleziona\tEsc"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kEditCut, L"Taglia (togli e richiudi)\tCtrl+X"},
        {MF_STRING, EditorCommand::kEditDeleteSelection, L"Escludi evento / elimina selezione audio\tCanc"},
        {MF_STRING, EditorCommand::kEditSilenceSelection, L"Silenzia selezione"},
        {MF_STRING, EditorCommand::kEditCropToSelection, L"Ritaglia sulla selezione"},
        {MF_STRING, EditorCommand::kEditInsertSilence, L"Inserisci silenzio (0,5 s)"}};

    const MenuEntry detectEntries[] = {
        {MF_STRING, EditorCommand::kAnalyze, L"Analizza\tCtrl+R"},
        {MF_STRING, EditorCommand::kAnalyzeSettings, L"Impostazioni di rilevamento..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kClearRegions, L"Cancella tutte le regioni"},
        {MF_STRING, EditorCommand::kAnalyzeImportAi, L"Importa regioni AI..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kStudioDetectorDsp, L"Metodo: DSP"},
        {MF_STRING, EditorCommand::kStudioDetectorAi, L"Metodo: Respiro-en (AI)"},
        {MF_STRING, EditorCommand::kStudioDetectorFusion, L"Metodo: fusione DSP + AI (sperimentale)"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kStudioPreview, L"Anteprima del risultato"},
        {MF_STRING, EditorCommand::kStudioApply, L"Applica ed esporta il risultato..."},
        {MF_STRING, EditorCommand::kStudioExportPlan, L"Esporta piano versionato..."},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kStudioAttenuationSettings, L"Attenuazione e fade..."}};

    const MenuEntry regionEntries[] = {
        {MF_STRING, EditorCommand::kRegionAddAtSelection, L"Aggiungi regione sulla selezione"},
        {MF_STRING, EditorCommand::kRegionConfirm, L"Includi evento"},
        {MF_STRING, EditorCommand::kRegionReject, L"Escludi evento (resta nel progetto)"},
        {MF_STRING, EditorCommand::kRegionAudition, L"Ascolta l'evento selezionato"},
        {MF_STRING, EditorCommand::kRegionNext, L"Evento successivo"},
        {MF_STRING, EditorCommand::kRegionPrevious, L"Evento precedente"},
        {MF_STRING, EditorCommand::kRegionSelectAll, L"Seleziona tutti gli eventi"},
        {MF_STRING, EditorCommand::kRegionClearSelection, L"Deseleziona eventi"},
        {MF_STRING, EditorCommand::kRegionApproveAll, L"Includi tutti gli eventi"},
        {MF_STRING, EditorCommand::kRegionRejectAll, L"Escludi tutti gli eventi"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionModeAttenuate, L"Modalita': Attenua"},
        {MF_STRING, EditorCommand::kRegionModeCut, L"Modalita': Taglia"},
        {MF_STRING, EditorCommand::kRegionModeHalve, L"Modalita': Dimezza"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionGlobalAttenuate, L"Modalita' globale: Attenua tutti gli inclusi"},
        {MF_STRING, EditorCommand::kRegionGlobalCut, L"Modalita' globale: Taglia tutti gli inclusi"},
        {MF_STRING, EditorCommand::kRegionGlobalHalve, L"Modalita' globale: Dimezza tutti gli inclusi"},
        {MF_STRING, EditorCommand::kRegionKeepFraction, L"Percentuale conservata (Dimezza)..."},
        {MF_STRING, EditorCommand::kRegionKeep25, L"Dimezza: conserva 25%"},
        {MF_STRING, EditorCommand::kRegionKeep50, L"Dimezza: conserva 50%"},
        {MF_STRING, EditorCommand::kRegionKeep75, L"Dimezza: conserva 75%"},
        {MF_STRING, EditorCommand::kRegionMargin0, L"Margine sicurezza: 0 ms"},
        {MF_STRING, EditorCommand::kRegionMargin10, L"Margine sicurezza: 10 ms"},
        {MF_STRING, EditorCommand::kRegionMargin20, L"Margine sicurezza: 20 ms"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kRegionDelete, L"Elimina definitivamente la regione"},
        {MF_STRING, EditorCommand::kRegionToggleEnabled, L"Includi / escludi regione"},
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
        {MF_STRING, EditorCommand::kTransportPlayOriginal, L"Ascolta ORIGINALE\tCtrl+1"},
        {MF_STRING, EditorCommand::kTransportPlayProcessed, L"Ascolta ELABORATO\tCtrl+2"},
        {MF_STRING, EditorCommand::kTransportStop, L"Ferma"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kGoToStart, L"Vai all'inizio\tHome"},
        {MF_STRING, EditorCommand::kGoToEnd, L"Vai alla fine\tFine"},
        {MF_STRING, EditorCommand::kGoToSelectedRegion, L"Vai al respiro selezionato\tG"},
        {MF_STRING, EditorCommand::kViewVerticalReset, L"Ripristina ampiezza 1x"}};

    const MenuEntry fadeEntries[] = {
        {MF_STRING, EditorCommand::kFadeSet, L"Applica fade di ingresso e uscita (50 ms)"},
        {MF_STRING, EditorCommand::kFadeClear, L"Rimuovi i fade"}};

    const MenuEntry helpEntries[] = {
        {MF_STRING, EditorCommand::kHelpShortcuts, L"Tasti e scorciatoie\tF1"},
        {MF_SEPARATOR, 0, nullptr},
        {MF_STRING, EditorCommand::kHelpAbout, L"Informazioni su BreathClick"}};

    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(fileEntries,
                                                     std::size(fileEntries))),
                L"File");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(projectEntries,
                                                     std::size(projectEntries))),
                L"Progetto");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(editEntries,
                                                     std::size(editEntries))),
                L"Modifica");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(detectEntries,
                                                     std::size(detectEntries))),
                L"Rilevamento");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(regionEntries,
                                                     std::size(regionEntries))),
                L"Regione");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(viewEntries,
                                                     std::size(viewEntries))),
                L"Vista");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(fadeEntries,
                                                     std::size(fadeEntries))),
                L"Fade");
    AppendMenuW(mainMenu_, MF_POPUP,
                reinterpret_cast<UINT_PTR>(buildMenu(helpEntries,
                                                     std::size(helpEntries))),
                L"Aiuto");

    // Lo stesso elenco delle regioni serve al menu contestuale del tasto
    // destro sulla forma d'onda. Si costruisce una volta sola e si riusa:
    // le voci sono identiche, e duplicarle significherebbe doverle
    // aggiornare in due posti.
    regionMenu_ = buildMenu(regionEntries, std::size(regionEntries));

    // Il menu delle tracce si riempie a runtime: il numero di voci dipende da
    // quanti file sono aperti, quindi non puo' stare in un array statico.
    trackMenu_ = CreatePopupMenu();
    AppendMenuW(mainMenu_, MF_POPUP, reinterpret_cast<UINT_PTR>(trackMenu_),
                L"Traccia");

    // Anche il menu dei profili e' dinamico: dipende da cosa c'e' nella
    // cartella dei modelli.
    modelMenu_ = CreatePopupMenu();
    AppendMenuW(mainMenu_, MF_POPUP, reinterpret_cast<UINT_PTR>(modelMenu_),
                L"Modello");

    SetMenu(window_, mainMenu_);

    rebuildTrackMenu();
    rebuildModelMenu();
}

// ---------------------------------------------------------------------------
//  Disposizione dei controlli
// ---------------------------------------------------------------------------
void EditorWindow::layoutChildren() {
    RECT client = {};
    GetClientRect(window_, &client);

    const int width = client.right;
    const int height = client.bottom;

    // Il cursore non deve finire sotto i pulsanti: Stop arriva a x=756
    // (596 + 96 + 4 + 60), e con 700 il cursore ci passava sopra. Si vedevano
    // due controlli sovrapposti e il clic sulla parte sinistra del cursore
    // poteva finire sul pulsante.
    const int gainLeft = std::max(770, width - 420);
    MoveWindow(gainLabel_, gainLeft, 4, 200, 16, TRUE);
    MoveWindow(gainValue_, gainLeft + 240, 4, 90, 16, TRUE);
    MoveWindow(gainSlider_, gainLeft, 18, 340, 22, TRUE);

    const int waveTop = kToolbarHeight;
    const int waveHeight = std::max(40, height - kToolbarHeight - kStatusHeight - kLegendHeight);
    layoutFileListPanel();
    layoutRegionPanel();
    RECT listRect = {};
    int listWidth = 0;
    if (fileList_ && GetWindowRect(fileList_, &listRect)) listWidth = listRect.right - listRect.left;
    int panelWidth = 0;
    if (regionPanel_) {
        RECT panelRect = {};
        if (GetWindowRect(regionPanel_, &panelRect)) panelWidth = panelRect.right - panelRect.left;
    }
    MoveWindow(view_.handle(), listWidth, waveTop,
               std::max(80, width - listWidth - panelWidth), waveHeight, TRUE);
    MoveWindow(statusBar_, 8, height - kStatusHeight + 2, std::max(100, width - 16), 18, TRUE);
}

// ---------------------------------------------------------------------------
//  Ciclo dei messaggi
// ---------------------------------------------------------------------------
int EditorWindow::runMessageLoop() {
    // ---------------------------------------------------------------------
    //  TABELLA DEGLI ACCELERATORI
    //
    //  I tasti sono gestiti anche dentro la vista onda, che li riceve pero'
    //  soltanto se ha il fuoco. Dopo aver premuto un pulsante il fuoco sta
    //  sul pulsante, quindi Ctrl+A, Canc e spazio non facevano NULLA:
    //  l'utente premeva i tasti e non succedeva niente.
    //
    //  La tabella li rende validi da qualunque punto della finestra. E' il
    //  modo previsto da Windows, e non dipende da dove sta il fuoco.
    // ---------------------------------------------------------------------
    ACCEL acceleratori[] = {
        {FVIRTKEY | FCONTROL, 'A', EditorCommand::kEditSelectAll},
        {FVIRTKEY | FCONTROL, 'X', EditorCommand::kEditCut},
        {FVIRTKEY, VK_DELETE, EditorCommand::kEditDeleteSelection},
        {FVIRTKEY | FCONTROL, 'Z', EditorCommand::kEditUndo},
        {FVIRTKEY | FCONTROL | FSHIFT, 'Z', EditorCommand::kEditRedo},
        {FVIRTKEY | FCONTROL, 'Y', EditorCommand::kEditRedo},
        {FVIRTKEY | FCONTROL, 'S', EditorCommand::kFileSaveAs},
        {FVIRTKEY | FCONTROL, 'O', EditorCommand::kFileOpen},
        {FVIRTKEY | FCONTROL, 'E', EditorCommand::kFileExport},
        {FVIRTKEY | FCONTROL, 'R', EditorCommand::kAnalyze},
        {FVIRTKEY, VK_SPACE, EditorCommand::kTransportPlay},
        {FVIRTKEY, VK_ESCAPE, EditorCommand::kEditDeselect},
        {FVIRTKEY, VK_F1, EditorCommand::kHelpShortcuts},
        {FVIRTKEY, VK_F5, EditorCommand::kAnalyze},
        {FVIRTKEY, VK_F2, EditorCommand::kAnalyzeSettings},
        {FVIRTKEY | FCONTROL | FSHIFT, 'E', EditorCommand::kFileExportDataset},
        {FVIRTKEY | FCONTROL | FSHIFT, 'R', EditorCommand::kModelReload},
        {FVIRTKEY | FCONTROL | FSHIFT, 'B', EditorCommand::kModelResetToBase},
        {FVIRTKEY | FCONTROL | FSHIFT, 'O', EditorCommand::kProjectOpenFolder},
        {FVIRTKEY | FCONTROL | FSHIFT, 'S', EditorCommand::kProjectSave},
        {FVIRTKEY | FCONTROL, VK_PRIOR, EditorCommand::kProjectPreviousFile},
        {FVIRTKEY | FCONTROL, VK_NEXT, EditorCommand::kProjectNextFile},
        {FVIRTKEY, 'A', EditorCommand::kRegionConfirm},
        {FVIRTKEY, 'R', EditorCommand::kRegionReject},
        {FVIRTKEY, 'L', EditorCommand::kRegionAudition},
        {FVIRTKEY, 'N', EditorCommand::kRegionNext},
        {FVIRTKEY, 'P', EditorCommand::kRegionPrevious},
        {FVIRTKEY, 'G', EditorCommand::kGoToSelectedRegion},
    };

    HACCEL tabella = CreateAcceleratorTableW(
        acceleratori, static_cast<int>(std::size(acceleratori)));

    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0)) {
        // TranslateAcceleratorW intercetta la combinazione e la manda come
        // WM_COMMAND alla finestra: la scorciatoia funziona anche se il fuoco
        // e' su un pulsante o su un campo di testo.
        if (tabella && TranslateAcceleratorW(window_, tabella, &message)) {
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    if (tabella) {
        DestroyAcceleratorTable(tabella);
    }
    return static_cast<int>(message.wParam);
}

// ---------------------------------------------------------------------------
//  Messaggi della finestra
// ---------------------------------------------------------------------------
LRESULT EditorWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            createChildren();
            createMenus();
            loadModelProfiles();
            rebuildModelMenu();
            // La testina si aggiorna spesso, il rendering differito meno: sono
            // due cose diverse e due timer diversi.
            SetTimer(window_, kTimerPlayhead, 40, nullptr);
            SetTimer(window_, kTimerRender, 180, nullptr);
            SetTimer(window_, kTimerAutosave, 10000, nullptr);
            refreshDeviceStatus();
            updateTitle();
            updateStatusBar();
            updateCommandState();
            layoutChildren();
            return 0;

        case WM_SIZE:
            layoutChildren();
            return 0;

        case WM_COMMAND:
            onCommand(static_cast<int>(LOWORD(wParam)));
            return 0;

        case WM_KEYDOWN: {
            // Fallback per quando il messaggio arriva direttamente alla
            // finestra (per esempio dopo un clic su un pulsante): i comandi di
            // revisione devono funzionare senza dipendere dal controllo che ha
            // il fuoco.
            const bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (!control) {
                if (wParam == VK_DELETE && view_.selectedRegion() >= 0) {
                    commandDeleteSelection();
                    return 0;
                }
                if (wParam == 'A') { commandRegionDecision(true); return 0; }
                if (wParam == 'R') { commandRegionDecision(false); return 0; }
                if (wParam == 'L') { commandAuditionRegion(); return 0; }
                if (wParam == 'N') { commandRegionStep(1); return 0; }
                if (wParam == 'P') { commandRegionStep(-1); return 0; }
            }
            break;
        }

        case WM_HSCROLL:
            // Il cursore del guadagno manda WM_HSCROLL al genitore, non
            // WM_COMMAND. Si traduce in un comando per avere un solo percorso.
            if (reinterpret_cast<HWND>(lParam) == verticalZoomSlider_) {
                static constexpr double levels[] = {1.0, 2.0, 4.0, 8.0};
                const int position = static_cast<int>(SendMessageW(verticalZoomSlider_, TBM_GETPOS, 0, 0));
                const int index = std::max(0, std::min(3, position));
                view_.setVerticalZoom(levels[index]);
                if (verticalZoomValue_) {
                    wchar_t label[16] = {};
                    swprintf(label, 16, L"%.0fx", levels[index]);
                    SetWindowTextW(verticalZoomValue_, label);
                }
                return 0;
            }
            if (reinterpret_cast<HWND>(lParam) == gainSlider_) {
                const int posizione =
                    static_cast<int>(SendMessageW(gainSlider_, TBM_GETPOS, 0, 0));
                const float db = -static_cast<float>(posizione) / 10.0f;
                document_.setMasterGainDb(db);

                wchar_t etichetta[32] = {};
                swprintf(etichetta, 32, L"%.1f dB", static_cast<double>(db));
                SetWindowTextW(gainValue_, etichetta);

                markDocumentChanged(false);
            }
            return 0;

        case WM_TIMER:
            if (wParam == kTimerPlayhead) {
                if (player_.isPlaying()) {
                    view_.setPlayhead(player_.position());
                }
                return 0;
            }
            if (wParam == kTimerRender) {
                renderIfNeeded(false);
                return 0;
            }
            if (wParam == kTimerAutosave) {
                if (projectDirty_ && !tracks_.empty()) saveRecovery();
                return 0;
            }
            return 0;

        case WM_NOTIFY: {
            const NMHDR* header = reinterpret_cast<const NMHDR*>(lParam);
            if (header && header->hwndFrom == fileList_ && header->code == LVN_ITEMCHANGED) {
                onFileListSelectionChanged();
                return 0;
            }
            break;
        }

        case WM_CONTEXTMENU: {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            onContextMenu(x, y);
            return 0;
        }

        case WM_ERASEBKGND: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            RECT client = {};
            GetClientRect(window_, &client);
            FillRect(dc, &client, backgroundBrush_);
            return 1;
        }

        case WM_CLOSE:
            if (!tracks_.empty()) saveRecovery();
            // Si chiude senza domande.
            //
            // Chiedere conferma sembrerebbe piu' prudente, ma qui non c'e'
            // niente da perdere: l'audio originale non viene mai toccato, e
            // le regioni si rifanno con un'analisi. Una finestra di conferma
            // che compare a ogni chiusura e' solo un fastidio in piu'.
            DestroyWindow(window_);
            return 0;

        case WM_DESTROY:
            KillTimer(window_, kTimerPlayhead);
            KillTimer(window_, kTimerRender);
            KillTimer(window_, kTimerAutosave);
            player_.stop();
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }

    return DefWindowProcW(window_, message, wParam, lParam);
}

// ---------------------------------------------------------------------------
//  Titolo e barra di stato
// ---------------------------------------------------------------------------
void EditorWindow::updateTitle() {
    std::wstring titolo = L"BreathClick Studio 0.2.0-beta";

    if (document_.isLoaded()) {
        titolo += L" - ";
        titolo += toWide(document_.displayName());

        // L'asterisco e' il segnale convenzionale di "modifiche non salvate".
        if (document_.isModified()) {
            titolo += L" *";
        }
    }

    // Con piu' tracce aperte si dice quale si sta guardando: senza, dopo un
    // cambio si perde il conto di dove si e' finiti.
    if (trackNames_.size() > 1) {
        titolo += L"   [traccia ";
        titolo += std::to_wstring(activeTrack_ + 1);
        titolo += L" di ";
        titolo += std::to_wstring(trackNames_.size());
        titolo += L"]";
    }

    SetWindowTextW(window_, titolo.c_str());
}

void EditorWindow::updateStatusBar() {
    // Il formato conta: i test leggono la durata da qui con
    // /(\d+\.\d+) s/ e verificano che il dimezzamento la riduca.
    std::string testo;

    if (!document_.isLoaded()) {
        testo = "Nessun file aperto";
        if (!statusMessage_.empty()) {
            testo += "  |  " + statusMessage_;
        }
        SetWindowTextW(statusBar_, toWide(testo).c_str());
        return;
    }

    testo += document_.displayName();
    // formatSeconds restituisce gia' "6.400 s": aggiungere " s" qui produceva
    // "6.400 s s" nella barra di stato.
    testo += "  |  " + formatSeconds(document_.durationSeconds());
    testo += "  |  " + std::to_string(document_.sampleRate()) + " Hz";
    testo += "  |  " + std::to_string(document_.channels()) + " canali";

    if (view_.hasSelection()) {
        testo += "  |  selezione ";
        testo += formatTimecode(static_cast<double>(view_.selectionStart()) /
                                std::max(1, document_.sampleRate()));
        testo += " - ";
        testo += formatTimecode(static_cast<double>(view_.selectionEnd()) /
                                std::max(1, document_.sampleRate()));
        testo += " (" +
                 formatSeconds(static_cast<double>(view_.selectionEnd() -
                                                  view_.selectionStart()) /
                               std::max(1, document_.sampleRate())) +
                 ")";
    }

    int respiri = 0;
    int click = 0;
    for (const EditRegion& regione : document_.regions()) {
        if (regione.kind == DetectionKind::Breath) {
            ++respiri;
        } else {
            ++click;
        }
    }

    testo += "  |  regioni: " + std::to_string(document_.regions().size());
    testo += "  |  " + std::to_string(respiri) + " respiri, " +
             std::to_string(click) + " click";
    if (studioMode_) {
        int inclusi = 0;
        int esclusi = 0;
        int applicati = 0;
        for (const EditRegion& regione : document_.regions()) {
            if (regione.enabled && regione.approved) ++inclusi;
            else ++esclusi;
            if (regione.applied) ++applicati;
        }
        testo += "  |  inclusi: " + std::to_string(inclusi) + "/" +
                 std::to_string(document_.regions().size()) +
                 "  |  esclusi: " + std::to_string(esclusi);
        if (applicati > 0) {
            testo += "  |  applicati: " + std::to_string(applicati);
        }
        const int index = view_.selectedRegion();
        if (index >= 0 && index < static_cast<int>(document_.regions().size())) {
            const EditRegion& regione = document_.regions()[static_cast<size_t>(index)];
            const char* modi[] = {"attenua", "taglia", "dimezza"};
            testo += "  |  evento: ";
            testo += modi[std::max(0, std::min(2, regione.editMode))];
            if (regione.editMode == 2) {
                char percent[32] = {};
                snprintf(percent, sizeof(percent), " %.0f%%", regione.keepFraction * 100.0);
                testo += percent;
            }
            testo += (regione.enabled && regione.approved) ? " (incluso)" : " (escluso)";
        }
    }

    // Il profilo attivo si vede sempre: cambiandolo si cambia il modo in cui
    // il programma riconosce gli eventi, e senza l'indicazione non si capisce
    // perche' due analisi dello stesso file danno risultati diversi.
    if (!activeProfile_.empty()) {
        testo += "  |  profilo: " + activeProfile_;
    }

    // Il modello va detto: due analisi dello stesso file danno risultati
    // diversi a seconda che il profilo applichi una rete o una retta.
    if (detectorSettings_.usaReteDaFile) {
        testo += "  |  rete del profilo";
    } else if (detectorSettings_.usaReteNeurale) {
        testo += "  |  rete compilata";
    } else if (detectorSettings_.useBreathModel) {
        testo += "  |  modello lineare";
    }

    if (!deviceStatus_.empty()) {
        testo += "  |  " + deviceStatus_;
    }
    if (!statusMessage_.empty()) {
        testo += "  |  " + statusMessage_;
    }

    SetWindowTextW(statusBar_, toWide(testo).c_str());
}

void EditorWindow::setStatusMessage(const std::string& message) {
    statusMessage_ = message;
    updateStatusBar();
}

void EditorWindow::refreshDeviceStatus() {
    // Il rilevamento e' DSP puro: nessun modello, nessuna GPU. La riga lo dice
    // esplicitamente perche' in passato il programma poteva usare ONNX e la
    // differenza contava.
    deviceStatus_ = "CPU (solo DSP)";
}

void EditorWindow::markDocumentChanged(bool rebuildPeaks) {
    hasPreview_ = false;
    documentDirty_ = true;
    projectDirty_ = true;
    if (fileList_) refreshTrackStatus();
    refreshRegionPanel();
    renderPending_ = true;
    view_.refreshDocument(rebuildPeaks);
    updateTitle();
    updateCommandState();
    updateStatusBar();
}

void EditorWindow::renderIfNeeded(bool force) {
    if (!document_.isLoaded()) return;
    if (!renderPending_ && !force) return;

    // Sostituire il buffer mentre si suona provocherebbe un salto: si aspetta
    // che la riproduzione finisca o venga fermata.
    if (player_.isPlaying()) return;

    renderPending_ = false;

    auto rendered = std::make_shared<AudioBuffer>(document_.render(editSettings_));
    const int64_t frames = static_cast<int64_t>(rendered->samples.size()) /
                           std::max(1, rendered->channels);

    if (ensurePlayerOpen()) {
        // Il costruttore di alias tiene vivo il buffer completo finche' il
        // lettore usa i campioni: senza di esso il vettore verrebbe liberato
        // appena `rendered` esce di scena.
        player_.setAudio(std::shared_ptr<const std::vector<float>>(rendered,
                                                                  &rendered->samples),
                         frames);
    }

    renderedAudio_ = std::shared_ptr<const std::vector<float>>(rendered, &rendered->samples);
    view_.refreshGainCurve();
}

bool EditorWindow::ensurePlayerOpen() {
    if (!document_.isLoaded()) return false;

    std::string error;
    if (!player_.open(document_.sampleRate(), std::min(2, document_.channels()), &error)) {
        static bool warned = false;
        if (!warned) {
            setStatusMessage("Riproduzione non disponibile: " + error);
            warned = true;
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  Stato dei comandi
// ---------------------------------------------------------------------------
void EditorWindow::updateCommandState() {
    const bool caricato = document_.isLoaded();
    const bool selezione = caricato && view_.hasSelection();
    const bool modificabile = caricato;

    // I pulsanti della barra non sono voci di menu: vanno abilitati a mano,
    // altrimenti restano attivi anche senza file aperto e cliccarli non fa
    // nulla (o peggio).
    EnableWindow(openButton_, TRUE);
    EnableWindow(saveButton_, modificabile ? TRUE : FALSE);
    EnableWindow(exportButton_, modificabile ? TRUE : FALSE);
    EnableWindow(analyzeButton_, modificabile ? TRUE : FALSE);
    EnableWindow(settingsButton_, TRUE);
    EnableWindow(playButton_, modificabile ? TRUE : FALSE);
    EnableWindow(stopButton_, modificabile ? TRUE : FALSE);

    auto abilita = [this](int id, bool stato) {
        EnableMenuItem(mainMenu_, static_cast<UINT>(id),
                       MF_BYCOMMAND | (stato ? MF_ENABLED : MF_GRAYED));
    };

    abilita(EditorCommand::kFileSaveAs, modificabile);
    abilita(EditorCommand::kFileExport, modificabile);
    abilita(EditorCommand::kAnalyze, modificabile);
    abilita(EditorCommand::kAnalyzeSettings, TRUE);
    abilita(EditorCommand::kClearRegions, caricato);
    abilita(EditorCommand::kEditUndo, caricato && document_.canUndo());
    abilita(EditorCommand::kEditRedo, caricato && document_.canRedo());
    abilita(EditorCommand::kEditSelectAll, caricato);
    abilita(EditorCommand::kEditDeselect, selezione);
    abilita(EditorCommand::kEditDeleteSelection, selezione);
    abilita(EditorCommand::kEditCut, selezione);
    abilita(EditorCommand::kEditSilenceSelection, selezione);
    abilita(EditorCommand::kEditCropToSelection, selezione);

    const int regione = view_.selectedRegion();
    const bool c_e_regione = caricato && regione >= 0 &&
                             regione < static_cast<int>(document_.regions().size());
    abilita(EditorCommand::kRegionDelete, c_e_regione);
    abilita(EditorCommand::kRegionToggleEnabled, c_e_regione);
    abilita(EditorCommand::kRegionSetBreath, c_e_regione);
    abilita(EditorCommand::kRegionSetClick, c_e_regione);
    abilita(EditorCommand::kRegionGainDown, c_e_regione);
    abilita(EditorCommand::kRegionGainUp, c_e_regione);
    abilita(EditorCommand::kRegionGainReset, c_e_regione);
    abilita(EditorCommand::kRegionRepairToggle, c_e_regione);
    abilita(EditorCommand::kRegionAddAtSelection, selezione);

    // Il dimezzamento agisce su TUTTI i fiati, non su una regione: serve
    // almeno un fiato perche' abbia senso.
    int fiati = 0;
    for (const EditRegion& r : document_.regions()) {
        if (r.kind == DetectionKind::Breath) ++fiati;
    }
    abilita(EditorCommand::kRegionShortenHalf, fiati > 0);
    abilita(EditorCommand::kRegionShortenThird, fiati > 0);
    abilita(EditorCommand::kRegionShortenQuarter, fiati > 0);

    abilita(EditorCommand::kTransportPlay, caricato);
    abilita(EditorCommand::kTransportPlaySelection, selezione);
    abilita(EditorCommand::kTransportStop, caricato);
    abilita(EditorCommand::kGoToStart, caricato);
    abilita(EditorCommand::kGoToEnd, caricato);
    abilita(EditorCommand::kFadeSet, caricato);
    abilita(EditorCommand::kFadeClear, caricato);

    DrawMenuBar(window_);
}

// ---------------------------------------------------------------------------
//  Dispatch dei comandi
// ---------------------------------------------------------------------------
void EditorWindow::onCommand(int commandId) {
    // I comandi che la vista manda come WM_COMMAND hanno gia' il loro id.
    switch (commandId) {
        // --- file ---------------------------------------------------------
        case EditorCommand::kFileOpen: commandOpen(); break;
        case EditorCommand::kFileOpenInTrack: addTrackAndLoad(askOpenPath()); break;
        case EditorCommand::kFileSaveAs: commandSaveAs(); break;
        case EditorCommand::kFileExport: commandExport(); break;
        case EditorCommand::kFileExportDataset: commandExportDataset(); break;
        case EditorCommand::kFileSaveSession: commandSaveSession(); break;
        case EditorCommand::kFileOpenSession: commandOpenSession(); break;
        case EditorCommand::kFileBatchFolder: commandBatchFolder(); break;
        case EditorCommand::kFileBatchReviewed: commandBatchReviewed(); break;
        case EditorCommand::kFileExit: PostMessageW(window_, WM_CLOSE, 0, 0); break;

        // --- progetto multi-file -----------------------------------------
        case EditorCommand::kProjectOpenFolder: commandOpenFolder(); break;
        case EditorCommand::kProjectOpen: commandOpenProject(); break;
        case EditorCommand::kProjectSave: commandSaveProject(false); break;
        case EditorCommand::kProjectSaveAs: commandSaveProject(true); break;
        case EditorCommand::kProjectRecover: commandRecoverProject(); break;
        case EditorCommand::kProjectAnalyzeAll: commandProjectAnalyzeAll(); break;
        case EditorCommand::kProjectMarkReviewed: commandProjectMarkReviewed(); break;
        case EditorCommand::kProjectApproveAllFiles: approveAllTracks(); break;
        case EditorCommand::kProjectExportAll: commandProjectExportAll(); break;
        case EditorCommand::kProjectPreviousFile: commandProjectNextFile(-1); break;
        case EditorCommand::kProjectNextFile: commandProjectNextFile(1); break;
        case EditorCommand::kGoToSelectedRegion: commandGoToSelectedRegion(); break;
        case EditorCommand::kViewVerticalReset: commandVerticalZoomReset(); break;

        // --- tracce -------------------------------------------------------
        case EditorCommand::kTrackClose: closeActiveTrack(); break;
        case EditorCommand::kModelResetToBase: applyModelProfile("base"); break;
        case EditorCommand::kModelReload:
            loadModelProfiles();
            rebuildModelMenu();
            setStatusMessage("elenco dei profili ricaricato");
            break;

        // --- modifica -----------------------------------------------------
        case EditorCommand::kEditUndo: commandUndo(); break;
        case EditorCommand::kEditRedo: commandRedo(); break;
        case EditorCommand::kEditDeleteSelection: commandDeleteSelection(); break;
        case EditorCommand::kEditCut: commandCutSelection(); break;
        case EditorCommand::kEditSilenceSelection: commandSilenceSelection(); break;
        case EditorCommand::kEditCropToSelection: commandCropToSelection(); break;
        case EditorCommand::kEditSelectAll: commandSelectAll(); break;
        case EditorCommand::kEditDeselect:
            view_.clearSelection();
            updateStatusBar();
            updateCommandState();
            break;
        case EditorCommand::kEditInsertSilence: commandInsertSilence(); break;

        // --- rilevamento --------------------------------------------------
        case EditorCommand::kAnalyze: commandAnalyze(); break;
        case EditorCommand::kAnalyzeSettings: commandDetectionSettings(); break;
        case EditorCommand::kAnalyzeImportAi: commandImportAiRegions(); break;
        case EditorCommand::kStudioAttenuationSettings: commandAttenuationSettings(); break;
        case EditorCommand::kStudioDetectorDsp: commandDetectorMode("dsp"); break;
        case EditorCommand::kStudioDetectorAi: commandDetectorMode("ai"); break;
        case EditorCommand::kStudioDetectorFusion: commandDetectorMode("fusion"); break;
        case EditorCommand::kStudioPreview: commandPreview(); break;
        case EditorCommand::kStudioApply: commandApplyPreview(); break;
        case EditorCommand::kStudioExportPlan: commandExportPlan(); break;
        case EditorCommand::kClearRegions:
            document_.clearRegions();
            view_.setSelectedRegion(-1);
            view_.refreshDocument(false);
            setStatusMessage("regioni cancellate");
            updateTitle();
            updateCommandState();
            break;

        // --- regioni ------------------------------------------------------
        case EditorCommand::kRegionDelete: commandRegionDelete(); break;
        case EditorCommand::kRegionToggleEnabled: commandRegionToggleEnabled(); break;
        case EditorCommand::kRegionSetBreath:
            commandRegionSetKind(DetectionKind::Breath);
            break;
        case EditorCommand::kRegionSetClick:
            commandRegionSetKind(DetectionKind::Click);
            break;
        case EditorCommand::kRegionGainDown: commandRegionGain(-3.0f); break;
        case EditorCommand::kRegionGainUp: commandRegionGain(3.0f); break;
        case EditorCommand::kRegionGainReset: commandRegionGainReset(); break;
        case EditorCommand::kRegionRepairToggle: commandRegionToggleRepair(); break;
        case EditorCommand::kRegionAddAtSelection: commandRegionAddAtSelection(); break;
        case EditorCommand::kRegionConfirm: commandRegionDecision(true); break;
        case EditorCommand::kRegionReject: commandRegionDecision(false); break;
        case EditorCommand::kRegionModeAttenuate: commandRegionMode(0); break;
        case EditorCommand::kRegionModeCut: commandRegionMode(1); break;
        case EditorCommand::kRegionModeHalve: commandRegionMode(2); break;
        case EditorCommand::kRegionGlobalAttenuate: commandRegionGlobalMode(0); break;
        case EditorCommand::kRegionGlobalCut: commandRegionGlobalMode(1); break;
        case EditorCommand::kRegionGlobalHalve: commandRegionGlobalMode(2); break;
        case EditorCommand::kRegionEditBounds: commandRegionEditBounds(); break;
        case EditorCommand::kRegionKeepFraction: commandRegionKeepFraction(); break;
        case EditorCommand::kRegionKeep25: commandRegionKeepPreset(0.25); break;
        case EditorCommand::kRegionKeep50: commandRegionKeepPreset(0.50); break;
        case EditorCommand::kRegionKeep75: commandRegionKeepPreset(0.75); break;
        case EditorCommand::kRegionMargin0: commandRegionMarginPreset(0.0); break;
        case EditorCommand::kRegionMargin10: commandRegionMarginPreset(10.0); break;
        case EditorCommand::kRegionMargin20: commandRegionMarginPreset(20.0); break;
        case EditorCommand::kRegionAudition: commandAuditionRegion(); break;
        case EditorCommand::kRegionNext: commandRegionStep(1); break;
        case EditorCommand::kRegionPrevious: commandRegionStep(-1); break;
        case EditorCommand::kRegionSelectAll: commandRegionSelectAll(); break;
        case EditorCommand::kRegionClearSelection: commandRegionClearSelection(); break;
        case EditorCommand::kRegionApproveAll: commandRegionDecisionAll(true); break;
        case EditorCommand::kRegionRejectAll: commandRegionDecisionAll(false); break;
        case EditorCommand::kRegionShortenHalf: commandShortenRegions(0.5f); break;
        case EditorCommand::kRegionShortenThird: commandShortenRegions(0.34f); break;
        case EditorCommand::kRegionShortenQuarter: commandShortenRegions(0.25f); break;

        // --- vista --------------------------------------------------------
        case EditorCommand::kViewZoomIn: commandZoomIn(); break;
        case EditorCommand::kViewZoomOut: commandZoomOut(); break;
        case EditorCommand::kViewZoomFit: commandZoomFit(); break;
        case EditorCommand::kViewZoomSelection: commandZoomSelection(); break;

        // --- trasporto ----------------------------------------------------
        case EditorCommand::kTransportPlay: commandPlay(); break;
        case EditorCommand::kTransportPlaySelection: commandPlaySelection(); break;
        case EditorCommand::kTransportPlayOriginal: commandPlayMode(true); break;
        case EditorCommand::kTransportPlayProcessed: commandPlayMode(false); break;
        case EditorCommand::kTransportStop: commandStop(); break;
        case EditorCommand::kGoToStart: commandGoToStart(); break;
        case EditorCommand::kGoToEnd: commandGoToEnd(); break;

        // --- fade e aiuto -------------------------------------------------
        case EditorCommand::kFadeSet: commandFade(); break;
        case EditorCommand::kFadeClear: commandClearFade(); break;
        case EditorCommand::kHelpShortcuts: commandShowShortcuts(); break;
        case EditorCommand::kHelpAbout: commandAbout(); break;

        default:
            // Le tracce non hanno un case ciascuna: il loro identificatore e'
            // kTrackSwitchBase + indice, e la fascia e' riservata.
            if (commandId >= EditorCommand::kTrackSwitchBase &&
                commandId <= EditorCommand::kTrackSwitchMax) {
                switchToTrack(commandId - EditorCommand::kTrackSwitchBase);
            } else if (commandId >= EditorCommand::kModelSwitchBase &&
                       commandId <= EditorCommand::kModelSwitchMax) {
                const int indice = commandId - EditorCommand::kModelSwitchBase;
                const auto& elenco = models_.profiles();
                if (indice >= 0 && indice < static_cast<int>(elenco.size())) {
                    applyModelProfile(elenco[static_cast<size_t>(indice)].name);
                }
            }
            break;
    }
}

void EditorWindow::onContextMenu(int screenX, int screenY) {
    if (!regionMenu_) return;

    // Tasto destro sopra la forma d'onda: si apre l'elenco delle regioni.
    // Il menu e' lo stesso del menu principale, non una copia.
    POINT punto = {screenX, screenY};
    if (screenX == -1 && screenY == -1) {
        // Tastiera (menu contestuale): lo si apre sotto la testina.
        RECT finestra = {};
        GetWindowRect(window_, &finestra);
        punto.x = finestra.left + 40;
        punto.y = finestra.top + kToolbarHeight + 40;
    }
    TrackPopupMenu(regionMenu_, TPM_RIGHTBUTTON, punto.x, punto.y, 0, window_, nullptr);
}

// ---------------------------------------------------------------------------
//  Apertura e salvataggio
// ---------------------------------------------------------------------------
void EditorWindow::openInitialFile(const std::string& path) {
    addTrackAndLoad(path);
}

std::string EditorWindow::askOpenPath() {
    wchar_t percorso[MAX_PATH] = {};

    OPENFILENAMEW dialogo = {};
    dialogo.lStructSize = sizeof(dialogo);
    dialogo.hwndOwner = window_;
    dialogo.lpstrFilter =
        L"Audio Wave (*.wav)\0*.wav\0Tutti i file (*.*)\0*.*\0";
    dialogo.lpstrFile = percorso;
    dialogo.nMaxFile = MAX_PATH;
    dialogo.lpstrTitle = L"Apri un file audio";
    dialogo.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!GetOpenFileNameW(&dialogo)) {
        return {};
    }
    return toUtf8(percorso);
}

std::string EditorWindow::askSavePath(const char* defaultExtension) {
    wchar_t percorso[MAX_PATH] = {};

    OPENFILENAMEW dialogo = {};
    dialogo.lStructSize = sizeof(dialogo);
    dialogo.hwndOwner = window_;
    dialogo.lpstrFilter =
        L"Audio Wave (*.wav)\0*.wav\0Tutti i file (*.*)\0*.*\0";
    dialogo.lpstrFile = percorso;
    dialogo.nMaxFile = MAX_PATH;
    dialogo.lpstrTitle = L"Salva con nome";
    dialogo.lpstrDefExt = defaultExtension ? toWide(defaultExtension).c_str() : L"wav";
    dialogo.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    // Il nome di partenza suggerisce cosa si sta salvando.
    const std::string base = defaultExtension ? defaultExtension : "wav";
    if (document_.isLoaded() && base == "wav") {
        const std::wstring nome =
            toWide(document_.displayName()) + L" - corretto.wav";
        wcsncpy_s(percorso, MAX_PATH, nome.c_str(), _TRUNCATE);
    }

    if (!GetSaveFileNameW(&dialogo)) {
        return {};
    }
    return toUtf8(percorso);
}

bool EditorWindow::loadFile(const std::string& path) {
    std::string error;
    if (!document_.load(path, &error)) {
        MessageBoxW(window_, toWide("Impossibile aprire il file:\n\n" + error).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        setStatusMessage("apertura non riuscita: " + error);
        return false;
    }

    player_.stop();
    statusMessage_.clear();
    analysisSummary_.clear();

    view_.setDocument(&document_);
    view_.refreshDocument(true);
    view_.zoomToFit();
    view_.setPlayhead(0);
    view_.clearSelection();

    SetWindowTextW(gainValue_, L"0.0 dB");
    SendMessageW(gainSlider_, TBM_SETPOS, TRUE, 0);

    updateTitle();
    updateStatusBar();
    updateCommandState();
    originalAudio_.reset();
    renderIfNeeded(true);
    return true;
}

void EditorWindow::adoptBuffer(AudioBuffer buffer, const std::string& name) {
    if (!document_.adopt(std::move(buffer), name)) {
        setStatusMessage("buffer non adottato");
        return;
    }

    player_.stop();
    statusMessage_.clear();
    analysisSummary_.clear();

    view_.setDocument(&document_);
    view_.refreshDocument(true);
    view_.zoomToFit();
    view_.setPlayhead(0);
    view_.clearSelection();

    updateTitle();
    updateStatusBar();
    updateCommandState();
    originalAudio_.reset();
    renderIfNeeded(true);
}

// ===========================================================================
//  Tracce multiple
// ===========================================================================
void EditorWindow::addTrackAndLoad(const std::string& path) {
    if (path.empty()) return;

    // Si carica PRIMA in un documento a parte, poi si riorganizza.
    //
    // L'ordine conta: caricando direttamente in document_ e fallendo
    // l'apertura, resterebbe rovinata la traccia di prima. Cosi' un file
    // illeggibile non tocca nulla.
    AudioDocument nuovo;
    std::string error;
    if (!nuovo.load(path, &error)) {
        MessageBoxW(window_, toWide("Impossibile aprire il file:\n\n" + error).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        setStatusMessage("apertura non riuscita: " + error);
        return;
    }

    // La traccia attuale torna nella sua cella.
    if (activeTrack_ >= 0 && activeTrack_ < static_cast<int>(tracks_.size())) {
        tracks_[activeTrack_] = std::move(document_);
    }

    // Nuova cella per la traccia che si apre, che diventa quella attiva.
    tracks_.push_back(AudioDocument{});
    trackNames_.push_back(nuovo.displayName());
    trackPaths_.push_back(path);
    trackStatus_.push_back("da_analizzare");
    trackSessionRelative_.push_back({});
    trackOutputPaths_.push_back({});
    trackAnalyzed_.push_back(false);
    trackReviewed_.push_back(false);
    trackExported_.push_back(false);
    trackErrors_.push_back({});
    activeTrack_ = static_cast<int>(tracks_.size()) - 1;
    projectDirty_ = true;

    document_ = std::move(nuovo);
    view_.setDocument(&document_);
    refreshActiveTrack();
    rebuildTrackMenu();

    char messaggio[256];
    snprintf(messaggio, sizeof(messaggio), "aperto %s - %d tracce aperte",
             document_.displayName().c_str(),
             static_cast<int>(trackNames_.size()));
    setStatusMessage(messaggio);
}

void EditorWindow::switchToTrack(int index) {
    if (index < 0 || index >= static_cast<int>(tracks_.size())) return;
    if (index == activeTrack_) return;

    player_.stop();

    // Il documento attivo va nella sua cella, quello di destinazione prende
    // il suo posto. Sono spostamenti di vettori e stringhe: nessun campione
    // viene copiato, quindi il cambio e' immediato anche su file lunghi.
    tracks_[activeTrack_] = std::move(document_);
    document_ = std::move(tracks_[index]);
    activeTrack_ = index;

    refreshActiveTrack();
    rebuildTrackMenu();
    rebuildFileList();
}

void EditorWindow::closeActiveTrack() {
    if (activeTrack_ < 0) return;

    player_.stop();

    document_ = AudioDocument{};
    tracks_.erase(tracks_.begin() + activeTrack_);
    trackNames_.erase(trackNames_.begin() + activeTrack_);
    if (activeTrack_ < static_cast<int>(trackPaths_.size())) {
        trackPaths_.erase(trackPaths_.begin() + activeTrack_);
        trackStatus_.erase(trackStatus_.begin() + activeTrack_);
        trackSessionRelative_.erase(trackSessionRelative_.begin() + activeTrack_);
        trackOutputPaths_.erase(trackOutputPaths_.begin() + activeTrack_);
        trackAnalyzed_.erase(trackAnalyzed_.begin() + activeTrack_);
        trackReviewed_.erase(trackReviewed_.begin() + activeTrack_);
        trackExported_.erase(trackExported_.begin() + activeTrack_);
        trackErrors_.erase(trackErrors_.begin() + activeTrack_);
    }

    if (tracks_.empty()) {
        activeTrack_ = -1;
        view_.setDocument(nullptr);
    } else {
        activeTrack_ = std::min(activeTrack_, static_cast<int>(tracks_.size()) - 1);
        document_ = std::move(tracks_[activeTrack_]);
        view_.setDocument(&document_);
    }

    refreshActiveTrack();
    rebuildTrackMenu();
}

void EditorWindow::rebuildTrackMenu() {
    if (!trackMenu_) return;

    while (GetMenuItemCount(trackMenu_) > 0) {
        DeleteMenu(trackMenu_, 0, MF_BYPOSITION);
    }

    const int massimo = EditorCommand::kTrackSwitchMax -
                        EditorCommand::kTrackSwitchBase + 1;

    for (int i = 0; i < static_cast<int>(trackNames_.size()) && i < massimo; ++i) {
        wchar_t testo[260] = {};
        swprintf(testo, 260, L"%d. %s%s", i + 1,
                 toWide(trackNames_[static_cast<size_t>(i)]).c_str(),
                 i == activeTrack_ ? L"   (attiva)" : L"");
        AppendMenuW(trackMenu_,
                    MF_STRING | (i == activeTrack_ ? MF_CHECKED : MF_UNCHECKED),
                    EditorCommand::kTrackSwitchBase + i, testo);
    }

    if (!trackNames_.empty()) {
        AppendMenuW(trackMenu_, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(trackMenu_, MF_STRING, EditorCommand::kTrackClose,
                    L"Chiudi questa traccia");
    }

    DrawMenuBar(window_);
}

void EditorWindow::refreshActiveTrack() {
    if (!document_.isLoaded()) {
        view_.clearSelection();
        updateTitle();
        updateStatusBar();
        updateCommandState();
        return;
    }

    view_.setDocument(&document_);
    view_.refreshDocument(true);
    view_.zoomToFit();
    view_.setPlayhead(0);
    view_.clearSelection();

    // Il guadagno generale appartiene al documento, non alla finestra: si
    // riporta il cursore sul valore della traccia appena aperta.
    const float db = document_.masterGainDb();
    wchar_t etichetta[32] = {};
    swprintf(etichetta, 32, L"%.1f dB", static_cast<double>(db));
    SetWindowTextW(gainValue_, etichetta);
    SendMessageW(gainSlider_, TBM_SETPOS, TRUE,
                 static_cast<LPARAM>(-db * 10.0f));

    updateTitle();
    updateStatusBar();
    updateCommandState();
    rebuildFileList();
    refreshRegionPanel(true);
    renderIfNeeded(true);
}

// ===========================================================================
//  Profili di modello
// ===========================================================================
void EditorWindow::loadModelProfiles() {
    std::string avviso;
    const std::string radice = resolveModelsRoot();

    if (radice.empty()) {
        // Senza cartella si resta sul profilo incorporato: il programma
        // funziona lo stesso, con i valori predefiniti.
        activeProfile_ = "base";
        return;
    }

    models_.scan(radice, &avviso);
    activeProfile_ = "base";

    // Si parte dal profilo base: un profilo addestrato scelto in una sessione
    // precedente non deve imporsi da solo, perche' potrebbe essere stato
    // pensato per un altro materiale.
    applyProfile(models_.base(), detectorSettings_);
}

void EditorWindow::rebuildModelMenu() {
    if (!modelMenu_) return;

    while (GetMenuItemCount(modelMenu_) > 0) {
        DeleteMenu(modelMenu_, 0, MF_BYPOSITION);
    }

    const auto& elenco = models_.profiles();
    const int massimo = EditorCommand::kModelSwitchMax -
                        EditorCommand::kModelSwitchBase + 1;

    for (int i = 0; i < static_cast<int>(elenco.size()) && i < massimo; ++i) {
        const ModelProfile& profilo = elenco[static_cast<size_t>(i)];

        // Il materiale si mostra accanto al nome: aiuta a scegliere quello
        // giusto per un file gia' trattato invece di indovinare.
        wchar_t testo[300] = {};
        swprintf(testo, 300, L"%s   [%s]", toWide(profilo.name).c_str(),
                 toWide(profilo.materialType).c_str());

        AppendMenuW(modelMenu_,
                    MF_STRING | (profilo.name == activeProfile_ ? MF_CHECKED
                                                                : MF_UNCHECKED),
                    EditorCommand::kModelSwitchBase + i, testo);
    }

    AppendMenuW(modelMenu_, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(modelMenu_, MF_STRING, EditorCommand::kModelResetToBase,
                L"Ripristina il profilo base");
    AppendMenuW(modelMenu_, MF_STRING, EditorCommand::kModelReload,
                L"Ricarica l'elenco dei profili");

    DrawMenuBar(window_);
}

void EditorWindow::applyModelProfile(const std::string& name) {
    const ModelProfile* profilo = models_.find(name);
    if (!profilo) {
        // Ripiego sul base invece di rifiutare: se il profilo e' sparito
        // dalla cartella, meglio i valori predefiniti che niente.
        applyProfile(models_.base(), detectorSettings_);
        activeProfile_ = "base";
        rebuildModelMenu();
        updateStatusBar();
        return;
    }

    applyProfile(*profilo, detectorSettings_);
    activeProfile_ = profilo->name;

    rebuildModelMenu();
    updateStatusBar();

    const char* modello = profilo->hasNet()
        ? ", rete dal profilo"
        : (profilo->hasBreathModel() ? ", modello lineare" : "");

    char messaggio[400];
    snprintf(messaggio, sizeof(messaggio),
             "profilo '%s' (%s): fiati %.3f, click %.2f%s",
             profilo->name.c_str(), profilo->materialType.c_str(),
             static_cast<double>(profilo->breathThreshold),
             static_cast<double>(profilo->clickThreshold), modello);
    setStatusMessage(messaggio);
}

void EditorWindow::commandOpen() {
    addTrackAndLoad(askOpenPath());
}

void EditorWindow::commandSaveAs() {
    if (!document_.isLoaded()) return;

    const std::string percorso = askSavePath("wav");
    if (percorso.empty()) return;

    std::string error;
    if (!document_.save(percorso, WavFormat::Pcm24, editSettings_, &error)) {
        MessageBoxW(window_, toWide("Salvataggio non riuscito:\n\n" + error).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        return;
    }

    document_.markSaved();
    updateTitle();
    setStatusMessage("salvato in " + percorso);
}

void EditorWindow::commandExport() {
    if (!document_.isLoaded()) return;
    if (studioMode_) {
        commandApplyPreview();
        return;
    }

    const std::string percorso = askSavePath("wav");
    if (percorso.empty()) return;

    std::string error;
    if (!document_.save(percorso, WavFormat::Pcm24, editSettings_, &error)) {
        MessageBoxW(window_, toWide("Esportazione non riuscita:\n\n" + error).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        return;
    }

    // L'esportazione produce un file NUOVO: il documento resta com'era e
    // l'audio originale non viene toccato, per scelta di progetto.
    studio::Report report;
    report.analysis.inputPath = document_.sourcePath();
    report.analysis.sampleRate = document_.sampleRate();
    report.analysis.channels = document_.channels();
    report.analysis.frames = document_.frameCount();
    report.analysis.durationSeconds = document_.audio().durationSeconds();
    report.analysis.detector = studioDetector_;
    report.outputPath = percorso;
    report.settings.reductionDb = editSettings_.breathReductionDb;
    report.settings.fadeMs = editFadeMs_;
    report.settings.detector = studioDetector_;
    const AudioBuffer rendered = document_.render(editSettings_);
    for (const EditRegion& region : document_.regions()) {
        if (!region.enabled) continue;
        const int64_t length = region.endSample - region.startSample;
        if (length <= 0) continue;
        const int64_t margin = std::max<int64_t>(1, length / 4);
        studio::EventMetric metric;
        metric.startSample = region.startSample;
        metric.endSample = region.endSample;
        metric.rmsBeforeDb = studio::rmsDb(document_.audio(), region.startSample + margin,
                                           region.endSample - margin, document_.channels());
        metric.rmsAfterDb = studio::rmsDb(rendered, region.startSample + margin,
                                          region.endSample - margin, document_.channels());
        metric.deltaDb = metric.rmsAfterDb - metric.rmsBeforeDb;
        report.metrics.push_back(metric);
        ++report.processedEvents;
    }
    std::string reportError;
    studio::writeReportJson(percorso + ".report.json", report, &reportError);
    studio::writeReportText(percorso + ".report.txt", report, &reportError);
    setStatusMessage("audio corretto esportato in " + percorso + " (report accanto)");
}

// ===========================================================================
//  Sessione e batch di BreathClick Studio
// ===========================================================================
void EditorWindow::commandSaveSession() {
    if (!document_.isLoaded()) {
        setStatusMessage("aprire prima un file audio");
        return;
    }
    std::string path;
    if (!chooseFilePath(window_, true,
                        L"Sessione BreathClick (*.bcnstudio.json)\0*.bcnstudio.json\0JSON (*.json)\0*.json\0",
                        L"bcnstudio.json", path)) {
        return;
    }
    std::string error;
    if (!studio::saveSession(path, makeSessionFor(document_), &error)) {
        MessageBoxW(window_, toWide("Salvataggio sessione non riuscito:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    if (activeTrack_ >= 0 && activeTrack_ < static_cast<int>(trackSessionRelative_.size())) {
        trackSessionRelative_[static_cast<size_t>(activeTrack_)] = path;
    }
    setStatusMessage("sessione salvata in " + path);
}

void EditorWindow::commandOpenSession() {
    std::string path;
    if (!chooseFilePath(window_, false,
                        L"Sessione BreathClick (*.bcnstudio.json)\0*.bcnstudio.json\0JSON (*.json)\0*.json\0",
                        L"bcnstudio.json", path)) {
        return;
    }
    openSessionFile(path);
}

bool EditorWindow::openSessionFile(const std::string& path) {
    studio::SessionData session;
    std::string error;
    if (!studio::loadSession(path, &session, &error)) {
        MessageBoxW(window_, toWide("Sessione non leggibile:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return false;
    }
    if (!document_.isLoaded() || document_.sourcePath() != session.sourcePath) {
        if (!loadFile(session.sourcePath)) return false;
    }
    // Aprire una sessione da zero deve creare anche la riga nel progetto:
    // altrimenti il pannello resta vuoto e l'esportazione di progetto non
    // trova alcuna traccia.
    if (activeTrack_ < 0) {
        tracks_.push_back(AudioDocument{});
        trackNames_.push_back(document_.displayName());
        trackPaths_.push_back(document_.sourcePath());
        trackStatus_.push_back("analizzato");
        trackSessionRelative_.push_back({});
        trackOutputPaths_.push_back({});
        trackAnalyzed_.push_back(true);
        trackReviewed_.push_back(false);
        trackExported_.push_back(false);
        trackErrors_.push_back({});
        activeTrack_ = 0;
    }
    applySessionTo(&document_, session);
    editSettings_.breathReductionDb = session.reductionDb;
    editFadeMs_ = session.fadeMs;
    editSettings_.attackMs = static_cast<float>(session.fadeMs);
    editSettings_.releaseMs = static_cast<float>(session.fadeMs);
    editSettings_.prePadMs = 0.0f;
    editSettings_.postPadMs = 0.0f;
    if (activeTrack_ >= 0) {
        trackAnalyzed_[static_cast<size_t>(activeTrack_)] = true;
        trackSessionRelative_[static_cast<size_t>(activeTrack_)] = path;
        trackErrors_[static_cast<size_t>(activeTrack_)].clear();
        setTrackStatus(activeTrack_);
    }
    view_.setSelectedRegion(-1);
    view_.refreshDocument(false);
    markDocumentChanged(false);
    refreshTrackStatus();
    setStatusMessage("sessione aperta: " + path);
    return true;
}

void EditorWindow::commandBatchFolder() {
    std::string directory;
    if (!chooseDirectory(window_, L"Cartella con registrazioni WAV da elaborare", directory)) {
        return;
    }
    studio::Settings settings;
    settings.reductionDb = editSettings_.breathReductionDb;
    settings.fadeMs = editFadeMs_;
    settings.prePadMs = editSettings_.prePadMs;
    settings.postPadMs = editSettings_.postPadMs;
    settings.sensitivity = detectorSettings_.breathSensitivity;
    settings.threshold = detectorSettings_.breathThreshold;
    settings.detector = studioDetector_;
    settings.aiThreshold = aiThreshold_;
    runBatchWindow(window_, directory, settings);
    setStatusMessage("batch completato; cartella breathclick_out nella cartella scelta");
}

void EditorWindow::commandBatchReviewed() {
    std::string inputDirectory;
    std::string plansDirectory;
    if (!chooseDirectory(window_, L"Cartella con registrazioni WAV", inputDirectory)) return;
    if (!chooseDirectory(window_, L"Cartella con i piani .plan.json revisionati", plansDirectory)) return;
    const std::string outputDirectory = (std::filesystem::u8path(inputDirectory) /
                                         "breathclick_reviewed").u8string();
    studio::BatchReviewReport report;
    std::string error;
    if (!studio::processFolderReviewed(inputDirectory, outputDirectory, plansDirectory,
                                      &report, &error)) {
        MessageBoxW(window_, toWide("Batch revisionato non riuscito:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    std::string message = "Batch revisionato: " + std::to_string(report.applied) +
        " applicati, " + std::to_string(report.skipped) + " da rivedere/saltati.\n\n" +
        "Uscita: " + outputDirectory;
    MessageBoxW(window_, toWide(message).c_str(), L"BreathClick Studio", MB_OK);
    setStatusMessage("batch revisionato: " + std::to_string(report.applied) + " applicati");
}

void EditorWindow::commandAttenuationSettings() {
    float reduction = editSettings_.breathReductionDb;
    double fade = editFadeMs_;
    double crossfade = editCrossfadeMs_;
    if (!showAttenuationDialog(window_, reduction, fade, &crossfade)) return;

    editSettings_.breathReductionDb = reduction;
    editSettings_.attackMs = static_cast<float>(fade);
    editSettings_.releaseMs = static_cast<float>(fade);
    editSettings_.prePadMs = 0.0f;
    editSettings_.postPadMs = 0.0f;
    editFadeMs_ = fade;
    editCrossfadeMs_ = crossfade;

    for (size_t i = 0; i < document_.regions().size(); ++i) {
        EditRegion region = document_.regions()[i];
        region.reductionDb = reduction;
        document_.updateRegion(static_cast<int>(i), region);
    }
    markDocumentChanged(false);
    char message[128] = {};
    snprintf(message, sizeof(message), "attenuazione %.1f dB, fade %.0f ms", reduction, fade);
    setStatusMessage(message);
}

// ===========================================================================
//  Revisione, anteprima e applicazione del piano condiviso
// ===========================================================================
bool EditorWindow::buildEditPlan(studio::EditPlan* plan, std::string* error) {
    if (!plan) return false;
    if (!document_.isLoaded() || document_.sourcePath().empty()) {
        if (error) *error = "aprire un WAV da disco";
        return false;
    }
    plan->sourcePath = document_.sourcePath();
    plan->sampleRate = document_.sampleRate();
    plan->channels = document_.channels();
    plan->settings.reductionDb = editSettings_.breathReductionDb;
    plan->settings.fadeMs = editFadeMs_;
    plan->settings.crossfadeMs = editCrossfadeMs_;
    plan->markerScope = "voice";
    plan->settings.detector = studioDetector_;
    plan->events.clear();
    plan->markers.clear();
    for (const EditRegion& region : document_.regions()) {
        // L'inclusione e' il flag di piano; non richiede una conferma
        // individuale. Un evento escluso resta nel documento ma non entra qui.
        if (!region.enabled || !region.approved) continue;
        studio::Event event;
        event.startSample = region.startSample;
        event.endSample = region.endSample;
        event.score = region.score;
        event.enabled = true;
        event.approved = true;
        event.state = region.trainingEligible ? "confirmed"
                     : (region.fromDetection ? "proposed" : "manual");
        event.mode = static_cast<studio::EditMode>(
            std::max(0, std::min(2, region.editMode)));
        event.keepFraction = region.keepFraction;
        event.fadeMs = region.fadeMs;
        event.safetyMarginMs = region.safetyMarginMs;
        event.decisionSource = region.decisionSource;
        event.classification = region.classification;
        event.trainingEligible = region.trainingEligible;
        plan->events.push_back(event);
    }
    if (plan->events.empty()) {
        if (error) *error = "nessun evento incluso";
        return false;
    }
    return true;
}

void EditorWindow::commandRegionMode(int mode) {
    std::vector<int> indices = view_.selectedRegions();
    if (indices.empty() && view_.selectedRegion() >= 0) indices.push_back(view_.selectedRegion());
    if (indices.empty()) {
        setStatusMessage("selezionare almeno un evento");
        return;
    }
    int changed = 0;
    int pending = 0;
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(document_.regions().size())) continue;
        EditRegion region = document_.regions()[static_cast<size_t>(index)];
        // La modalita' si puo' assegnare anche a un evento escluso: viene
        // conservata e sara' applicata quando l'evento verra' reincluso.
        region.editMode = std::max(0, std::min(2, mode));
        document_.updateRegion(index, region);
        if (!region.enabled || !region.approved) ++pending;
        ++changed;
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    refreshRegionPanel();
    const char* names[] = {"Attenua", "Taglia", "Dimezza"};
    char message[160] = {};
    std::snprintf(message, sizeof(message),
                  "modalita' %s su %d eventi%s",
                  names[std::max(0, std::min(2, mode))], changed,
                  pending > 0 ? " (esclusi dal piano; modalita conservata)" : "");
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionGlobalMode(int mode) {
    if (!document_.isLoaded()) return;
    defaultEditMode_ = std::max(0, std::min(2, mode));
    int changed = 0;
    for (size_t i = 0; i < document_.regions().size(); ++i) {
        EditRegion region = document_.regions()[i];
        if (!region.enabled || !region.approved) continue; // le eccezioni restano
        region.editMode = defaultEditMode_;
        document_.updateRegion(static_cast<int>(i), region);
        ++changed;
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    refreshRegionPanel();
    const char* names[] = {"Attenua", "Taglia", "Dimezza"};
    char message[128] = {};
    std::snprintf(message, sizeof(message),
                  "modalita' globale %s applicata a %d eventi inclusi",
                  names[defaultEditMode_], changed);
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionKeepFraction() {
    std::vector<int> indices = view_.selectedRegions();
    if (indices.empty() && view_.selectedRegion() >= 0) indices.push_back(view_.selectedRegion());
    if (indices.empty()) {
        setStatusMessage("selezionare almeno un evento");
        return;
    }
    int anchor = indices.front();
    if (anchor < 0 || anchor >= static_cast<int>(document_.regions().size())) return;
    double fraction = document_.regions()[static_cast<size_t>(anchor)].keepFraction;
    if (!showKeepFractionDialog(window_, fraction)) return;
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(document_.regions().size())) continue;
        EditRegion region = document_.regions()[static_cast<size_t>(index)];
        region.keepFraction = fraction;
        document_.updateRegion(index, region);
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    char message[96] = {};
    snprintf(message, sizeof(message), "Dimezza: conserva %.0f%%", fraction * 100.0);
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionKeepPreset(double fraction) {
    std::vector<int> indices = view_.selectedRegions();
    if (indices.empty() && view_.selectedRegion() >= 0) indices.push_back(view_.selectedRegion());
    if (indices.empty()) {
        setStatusMessage("selezionare almeno un evento");
        return;
    }
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(document_.regions().size())) continue;
        EditRegion region = document_.regions()[static_cast<size_t>(index)];
        region.keepFraction = fraction;
        document_.updateRegion(index, region);
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    char message[96] = {};
    std::snprintf(message, sizeof(message), "Dimezza: conserva %.0f%%", fraction * 100.0);
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionMarginPreset(double marginMs) {
    std::vector<int> indices = view_.selectedRegions();
    if (indices.empty() && view_.selectedRegion() >= 0) indices.push_back(view_.selectedRegion());
    if (indices.empty()) {
        setStatusMessage("selezionare almeno un evento");
        return;
    }
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(document_.regions().size())) continue;
        EditRegion region = document_.regions()[static_cast<size_t>(index)];
        region.safetyMarginMs = marginMs;
        document_.updateRegion(index, region);
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    char message[96] = {};
    std::snprintf(message, sizeof(message), "margine sicurezza: %.0f ms", marginMs);
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandAuditionRegion() {
    const int index = view_.selectedRegion();
    if (index < 0 || index >= static_cast<int>(document_.regions().size())) {
        setStatusMessage("selezionare un respiro");
        return;
    }
    const EditRegion& region = document_.regions()[static_cast<size_t>(index)];
    view_.setSelection(region.startSample, region.endSample);
    abOriginal_ = true;
    commandPlayMode(true);
    setStatusMessage("ascolto dell'evento selezionato (originale)");
}

void EditorWindow::commandRegionStep(int delta) {
    const int count = static_cast<int>(document_.regions().size());
    if (count == 0) {
        setStatusMessage("nessun evento");
        return;
    }
    int index = view_.selectedRegion();
    index = index < 0 ? (delta > 0 ? 0 : count - 1) : (index + delta + count) % count;
    view_.setSelectedRegion(index);
    const EditRegion& region = document_.regions()[static_cast<size_t>(index)];
    view_.setPlayhead(region.startSample);
    updateStatusBar();
    updateCommandState();
}

void EditorWindow::commandPreview() {
    studio::EditPlan plan;
    std::string error;
    if (!buildEditPlan(&plan, &error)) {
        MessageBoxW(window_, toWide("Anteprima non disponibile:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!studio::applyEditPlan(document_.audio(), plan, &preview_, &error)) {
        MessageBoxW(window_, toWide("Anteprima non applicabile:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    auto copy = std::make_shared<std::vector<float>>(preview_.audio.samples);
    previewAudio_ = copy;
    hasPreview_ = true;
    player_.stop();
    char message[256] = {};
    snprintf(message, sizeof(message),
             "anteprima pronta: %.3f -> %.3f s (%.3f s rimossi, %d interventi)",
             document_.audio().durationSeconds(), preview_.audio.durationSeconds(),
             static_cast<double>(preview_.removedSamples) / std::max(1, document_.sampleRate()),
             preview_.appliedEvents);
    setStatusMessage(message);
    updateStatusBar();
}

void EditorWindow::commandExportPlan() {
    studio::EditPlan plan;
    std::string error;
    if (!buildEditPlan(&plan, &error)) {
        MessageBoxW(window_, toWide("Piano non esportabile:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::string path;
    if (!chooseFilePath(window_, true,
            L"Piano BreathClick (*.json)\0*.json\0Tutti i file (*.*)\0*.*\0",
            L"Esporta piano versionato", path)) {
        return;
    }
    if (!studio::writeEditPlanJson(path, plan, &error)) {
        MessageBoxW(window_, toWide("Piano non scritto:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    setStatusMessage("piano versionato esportato in " + path);
}

void EditorWindow::commandApplyPreview() {
    if (!hasPreview_) {
        commandPreview();
        if (!hasPreview_) return;
    }
    const std::string path = askSavePath("wav");
    if (path.empty()) return;
    std::error_code pathError;
    const auto sourceAbs = std::filesystem::absolute(
        std::filesystem::u8path(document_.sourcePath()), pathError).lexically_normal();
    const auto outputAbs = std::filesystem::absolute(
        std::filesystem::u8path(path), pathError).lexically_normal();
    if (!pathError && sourceAbs == outputAbs) {
        MessageBoxW(window_, L"Il file di uscita non puo' essere l'originale.",
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    const std::wstring summary = toWide(globalEditSummary(false));
    if (MessageBoxW(window_, summary.c_str(), L"BreathClick Studio - riepilogo",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    std::string error;
    if (!exportActiveTrackTo(path, &error)) {
        MessageBoxW(window_, toWide("Esportazione non riuscita:\n\n" + error).c_str(),
                    L"BreathClick Studio", MB_OK | MB_ICONERROR);
        return;
    }
    setStatusMessage("piano applicato ed esportato in " + path);
}

void EditorWindow::commandDetectionSettings() {
    DetectorSettings copia = detectorSettings_;
    if (showSettingsDialog(window_, copia)) {
        detectorSettings_ = copia;
        setStatusMessage("impostazioni di rilevamento aggiornate");
    }
}

void EditorWindow::commandAnalyze() {
    std::string error;
    if (!analyzeActiveTrack(true, &error)) {
        if (!error.empty()) setStatusMessage("analisi non riuscita: " + error);
    }
}

void EditorWindow::commandDetectorMode(const std::string& mode) {
    studioDetector_ = mode;
    std::string label = "DSP";
    if (mode == "ai") label = "Respiro-en";
    else if (mode == "fusion") label = "DSP + Respiro-en";
    setStatusMessage("metodo di analisi: " + label);
}


// ---------------------------------------------------------------------------
//  Importa le regioni dall'analisi AI
//
//  Il rilevamento con la rete neurale gira in Python: produce un file JSON
//  con le posizioni di fiati e click. Qui si legge e si trasforma in regioni
//  modificabili, esattamente come se fossero state trovate dal DSP.
//
//  La differenza rispetto ad "Analizza" e' che quelle regioni sono state
//  trovate da un modello addestrato, non da soglie: l'utente puo' comunque
//  correggerle a mano, e ogni correzione e' registrata per il riaddestramento.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
//  Esporta le correzioni come dati di addestramento
//
//  Le regioni che vedi sono il risultato finale: quelle tenute sono esempi
//  positivi, quelle cancellate esempi negativi. La differenza fra cio' che il
//  rilevatore ha proposto e cio' che hai lasciato e' esattamente cio' che il
//  modello deve imparare.
// ---------------------------------------------------------------------------
void EditorWindow::commandExportDataset() {
    if (!document_.isLoaded()) {
        setStatusMessage("aprire prima un file audio");
        return;
    }

    if (document_.corrections().empty()) {
        MessageBoxW(window_,
            L"Nessuna correzione registrata.\n\n"
            L"Si registrano quando cancelli una regione o ne cambi il tipo: "
            L"sono il segnale che il rilevatore ha sbagliato.",
            L"BreathClick", MB_OK | MB_ICONINFORMATION);
        return;
    }

    // Accanto al file audio: e' il posto in cui addestra_estrai_dataset.py
    // cerca le correzioni. Niente finestra di salvataggio a ogni correzione:
    // il gesto deve costare zero, altrimenti non lo si fa.
    std::string percorso;
    if (!document_.sourcePath().empty()) {
        percorso = document_.sourcePath() + ".dataset.json";
    } else {
        percorso = askSavePath("json");
        if (percorso.empty()) return;
    }

    std::string error;
    if (!document_.exportCorrections(percorso, &error)) {
        MessageBoxW(window_, toWide("Esportazione non riuscita:\n\n" + error).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        setStatusMessage("esportazione non riuscita: " + error);
        return;
    }

    char messaggio[512];
    snprintf(messaggio, sizeof(messaggio),
             "esportate %d correzioni per l'addestramento in %s",
             static_cast<int>(document_.corrections().size()), percorso.c_str());
    setStatusMessage(messaggio);
}

void EditorWindow::commandImportAiRegions() {
    if (!document_.isLoaded()) {
        setStatusMessage("aprire prima un file audio");
        return;
    }

    wchar_t percorso[MAX_PATH] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = window_;
    ofn.lpstrFilter = L"Regioni AI (*.json)\0*.json\0Tutti i file (*.*)\0*.*\0";
    ofn.lpstrFile = percorso;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Importa le regioni trovate dall'analisi AI";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&ofn)) return;

    const std::string utf8 = toUtf8(percorso);

    AiRegions importate;
    std::string errore;
    if (!readAiRegions(utf8, &importate, &errore)) {
        MessageBoxW(window_, toWide("Regioni non leggibili:\n\n" + errore).c_str(),
                    L"BreathClick", MB_OK | MB_ICONERROR);
        setStatusMessage("importazione non riuscita: " + errore);
        return;
    }

    const double sr = document_.sampleRate();
    const int64_t campioni = document_.frameCount();

    std::vector<Detection> rilevamenti;
    rilevamenti.reserve(importate.regions.size());

    for (const AiRegion& r : importate.regions) {
        Detection d;
        d.kind = (r.kind == AiRegion::Kind::Click) ? DetectionKind::Click
                                                   : DetectionKind::Breath;

        // I secondi del file AI diventano campioni del documento. Se la
        // frequenza non coincide (file ricampionato) le posizioni sarebbero
        // sbagliate: si segnala invece di applicare correzioni a caso.
        if (importate.sampleRate > 0 &&
            std::abs(importate.sampleRate - static_cast<int>(sr)) > 1) {
            MessageBoxW(window_,
                        toWide("Le regioni sono state calcolate a " +
                               std::to_string(importate.sampleRate) +
                               " Hz, ma il file aperto e' a " +
                               std::to_string(static_cast<int>(sr)) +
                               " Hz.\n\nRiaprire il file originale.").c_str(),
                        L"BreathClick", MB_OK | MB_ICONWARNING);
            setStatusMessage("frequenza diversa: regioni non importate");
            return;
        }

        d.startSample = static_cast<int64_t>(std::llround(r.startSeconds * sr));
        d.endSample = static_cast<int64_t>(std::llround(r.endSeconds * sr));
        d.startSample = std::max<int64_t>(0, std::min(d.startSample, campioni));
        d.endSample = std::max<int64_t>(d.startSample,
                                        std::min(d.endSample, campioni));
        if (d.endSample <= d.startSample) continue;

        d.peakScore = r.confidence;
        d.meanScore = r.confidence;
        rilevamenti.push_back(d);
    }

    if (rilevamenti.empty()) {
        setStatusMessage("il file non contiene regioni utilizzabili");
        return;
    }

    player_.stop();
    document_.setRegionsFromDetections(rilevamenti, editSettings_);
    view_.setSelectedRegion(-1);
    view_.refreshDocument(false);
    markDocumentChanged(false);

    char messaggio[256];
    snprintf(messaggio, sizeof(messaggio),
             "importate %d regioni (%d fiati, %d click)",
             static_cast<int>(rilevamenti.size()),
             importate.countOf(AiRegion::Kind::Breath),
             importate.countOf(AiRegion::Kind::Click));
    statusMessage_ = messaggio;
    analysisSummary_ = messaggio;
    updateStatusBar();
}

void EditorWindow::commandApplyRegionsToDocument(bool createRegions) {
    if (!document_.isLoaded()) return;

    if (!createRegions) {
        document_.clearRegions();
    } else {
        commandAnalyze();
        return;
    }

    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage("regioni aggiornate");
}

// ===========================================================================
//  Comandi: modifica
// ===========================================================================
void EditorWindow::commandUndo() {
    player_.stop();
    if (!document_.undo()) return;

    view_.clearSelection();
    markDocumentChanged(true);
    setStatusMessage("annullato");
}

void EditorWindow::commandRedo() {
    player_.stop();
    if (!document_.redo()) return;

    view_.clearSelection();
    markDocumentChanged(true);
    setStatusMessage("ripristinato");
}

void EditorWindow::commandDeleteSelection() {
    // Canc su un evento lo ESCLUDE dal piano, senza toglierlo dal documento:
    // deve restare visibile e riattivabile. La rimozione definitiva e' nel
    // menu contestuale "Elimina definitivamente".
    if (view_.selectedRegion() >= 0) {
        commandRegionDecision(false);
        return;
    }
    if (!view_.hasSelection()) return;

    player_.stop();
    const int64_t start = view_.selectionStart();
    const int64_t end = view_.selectionEnd();

    if (!document_.deleteRange(start, end)) return;

    view_.clearSelection();
    view_.setPlayhead(start);
    markDocumentChanged(true);
    setStatusMessage("selezione eliminata e buco chiuso");
}

void EditorWindow::commandCutSelection() {
    if (!view_.hasSelection()) return;

    player_.stop();
    const int64_t start = view_.selectionStart();
    const int64_t end = view_.selectionEnd();
    const int64_t inizio = std::max<int64_t>(0, start);
    const int64_t fine = std::min<int64_t>(end, document_.frameCount());

    // Si tiene una copia dei campioni tagliati. Sul file il risultato e' lo
    // stesso di "elimina", ma il materiale resta in memoria: e' cio' che
    // distingue un taglio da una cancellazione.
    const AudioBuffer& audio = document_.audio();
    const int canali = std::max(1, audio.channels);
    tagliato_.assign(static_cast<size_t>(std::max<int64_t>(0, fine - inizio) * canali), 0.0f);
    for (int64_t f = inizio; f < fine; ++f) {
        for (int ch = 0; ch < canali; ++ch) {
            const size_t da = static_cast<size_t>(f * canali + ch);
            if (da >= audio.samples.size()) continue;
            tagliato_[static_cast<size_t>((f - inizio) * canali + ch)] = audio.samples[da];
        }
    }
    tagliatoCanali_ = canali;

    if (!document_.deleteRange(start, end)) return;

    view_.clearSelection();
    view_.setPlayhead(start);
    markDocumentChanged(true);

    char messaggio[192];
    snprintf(messaggio, sizeof(messaggio),
             "tagliati %.3f s - buco chiuso, campioni tenuti in memoria",
             static_cast<double>(fine - inizio) /
                 std::max(1, document_.sampleRate()));
    setStatusMessage(messaggio);
}

void EditorWindow::commandSilenceSelection() {
    if (!view_.hasSelection()) return;

    player_.stop();
    if (!document_.silenceRange(view_.selectionStart(), view_.selectionEnd())) return;

    view_.clearSelection();
    markDocumentChanged(false);
    setStatusMessage("selezione silenziata");
}

void EditorWindow::commandCropToSelection() {
    if (!view_.hasSelection()) return;

    player_.stop();
    if (!document_.cropToRange(view_.selectionStart(), view_.selectionEnd())) return;

    view_.clearSelection();
    view_.setPlayhead(0);
    view_.zoomToFit();
    markDocumentChanged(true);
    setStatusMessage("ritagliato sulla selezione");
}

void EditorWindow::commandSelectAll() {
    if (!document_.isLoaded()) return;

    view_.setSelection(0, document_.frameCount());
    updateStatusBar();
    updateCommandState();
}

void EditorWindow::commandInsertSilence() {
    if (!document_.isLoaded()) return;

    player_.stop();
    const int64_t campioni =
        static_cast<int64_t>(insertSilenceSeconds_ * document_.sampleRate());
    const int64_t posizione =
        view_.hasSelection() ? view_.selectionStart() : view_.playhead();

    if (!document_.insertSilence(posizione, campioni)) return;

    view_.clearSelection();
    markDocumentChanged(true);

    char messaggio[128];
    snprintf(messaggio, sizeof(messaggio), "inseriti %.2f s di silenzio",
             insertSilenceSeconds_);
    setStatusMessage(messaggio);
}

void EditorWindow::commandShowShortcuts() {
    // Legenda dei tasti. Un messaggio di sistema e' spartano ma si legge e si
    // copia, e per un elenco di scorciatoie non vale la pena progettare una
    // finestra.
    static const wchar_t* testo =
        L"TASTI E SCORCIATOIE\n"
        L"\n"
        L"  EVENTI E CORREZIONI\n"
        L"    Clic su una regione ........ seleziona l'evento\n"
        L"    Trascina il centro ......... sposta l'evento, durata invariata\n"
        L"    Trascina un bordo .......... modifica inizio o fine\n"
        L"    Ctrl+clic .................. selezione multipla\n"
        L"    N / P ...................... evento successivo / precedente\n"
        L"    A / R ...................... includi / escludi evento o gruppo\n"
        L"    Canc ....................... esclude l'evento (non lo elimina)\n"
        L"    L .......................... ascolta il contesto\n"
        L"    G .......................... vai al respiro selezionato\n"
        L"    Ctrl+Z / Ctrl+Y ............ annulla / ripristina\n"
        L"\n"
        L"  PANNELLO CONTESTUALE\n"
        L"    Includi / Escludi .......... stato dell'evento nel piano\n"
        L"    Modifica confini... ........ inizio/fine numerici\n"
        L"    Attenua / Taglia / Dimezza . modalita' dell'evento\n"
        L"    Regioni -> Modalita' globale applica a tutti gli inclusi\n"
        L"\n"
        L"  ZOOM E VISTA\n"
        L"    Rotella o Ctrl+rotella ..... zoom orizzontale sul puntatore\n"
        L"    +  /  - .................... zoom orizzontale\n"
        L"    Adatta ..................... torna alla vista completa\n"
        L"    1x / 2x / 4x / 8x .......... ampiezza verticale (solo vista)\n"
        L"    (l'ampiezza non cambia il guadagno audio)\n"
        L"\n"
        L"  FILE, ANALISI E PROGETTO\n"
        L"    Ctrl+O ..................... apri file\n"
        L"    Ctrl+Shift+O ............... apri cartella WAV\n"
        L"    Ctrl+R o F5 ................ analizza il file\n"
        L"    F2 ......................... impostazioni di rilevamento\n"
        L"    Ctrl+S ..................... salva con nome\n"
        L"    Ctrl+E ..................... esporta audio corretto\n"
        L"    Ctrl+Shift+S ............... salva progetto\n"
        L"    Ctrl+PagSu / Ctrl+PagGiu ... file precedente / successivo\n"
        L"\n"
        L"  ASCOLTO\n"
        L"    Spazio ..................... avvia / ferma\n"
        L"    Home / Fine ................ inizio / fine\n"
        L"    Clic sul righello .......... sposta la testina\n"
        L"\n"
        L"  AIUTO\n"
        L"    F1 ......................... questa legenda\n";

    MessageBoxW(window_, testo, L"BreathClick - tasti e scorciatoie",
                MB_OK | MB_ICONINFORMATION);
}

void EditorWindow::commandAbout() {
    MessageBoxW(window_,
                L"BreathClick Studio 0.2.0-beta\n\n"
                L"Editor per la rimozione di respiri e click dal voice over.\n\n"
                L"L'audio originale non viene mai modificato: le correzioni\n"
                L"si applicano su una copia e ogni operazione e' annullabile.\n\n"
                L"Rilevamento: DSP, modello lineare o rete neurale. Il modello si\n"
        L"sceglie dal menu Modello; una rete installata in models/ si usa\n"
        L"senza ricompilare. Nessun Python a runtime.",
                L"Informazioni su BreathClick", MB_OK | MB_ICONINFORMATION);
}

// ===========================================================================
//  Comandi: regioni
// ===========================================================================
void EditorWindow::commandRegionDelete() {
    const int indice = view_.selectedRegion();
    if (indice < 0) return;

    // Cancellare un rilevamento e' un'informazione per l'addestramento: dice
    // che il modello ha sbagliato. Si registra prima di rimuovere.
    const std::vector<EditRegion>& regioni = document_.regions();
    if (indice < static_cast<int>(regioni.size())) {
        const EditRegion& r = regioni[static_cast<size_t>(indice)];
        document_.recordCorrection(r.kind, r.startSample, r.endSample, false,
                                   "cancellazione");
    }

    if (!document_.removeRegion(indice)) return;

    view_.setSelectedRegion(-1);
    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage("regione eliminata");
}

void EditorWindow::commandRegionToggleEnabled() {
    const int indice = view_.selectedRegion();
    if (indice < 0 || indice >= static_cast<int>(document_.regions().size())) return;

    const EditRegion& current = document_.regions()[static_cast<size_t>(indice)];
    const bool attiva = current.enabled;
    EditRegion updated = current;
    updated.enabled = !attiva;
    updated.approved = !attiva;
    if (!document_.updateRegion(indice, updated)) return;
    hasPreview_ = false;

    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage(attiva ? "evento escluso (resta nel progetto)" : "evento incluso");
}

void EditorWindow::commandRegionSetKind(DetectionKind kind) {
    const int indice = view_.selectedRegion();
    if (indice < 0 || indice >= static_cast<int>(document_.regions().size())) return;

    EditRegion regione = document_.regions()[static_cast<size_t>(indice)];
    regione.kind = kind;
    if (kind == DetectionKind::Click) {
        regione.reductionDb = editSettings_.clickReductionDb;
    } else {
        regione.reductionDb = editSettings_.breathReductionDb;
        regione.repair = false;
    }

    if (!document_.updateRegion(indice, regione)) return;

    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage(kind == DetectionKind::Breath ? "regione: respiro"
                                                   : "regione: click");
}

void EditorWindow::commandRegionGain(float deltaDb) {
    const int indice = view_.selectedRegion();
    if (indice < 0 || indice >= static_cast<int>(document_.regions().size())) return;

    EditRegion regione = document_.regions()[static_cast<size_t>(indice)];
    // L'attenuazione e' <= 0: "di piu'" significa piu' negativa.
    regione.reductionDb = std::max(-60.0f, std::min(0.0f, regione.reductionDb + deltaDb));

    if (!document_.updateRegion(indice, regione)) return;

    view_.refreshDocument(false);
    markDocumentChanged(false);

    char messaggio[64];
    snprintf(messaggio, sizeof(messaggio), "attenuazione: %.1f dB",
             static_cast<double>(regione.reductionDb));
    setStatusMessage(messaggio);
}

void EditorWindow::commandRegionDecision(bool confirm) {
    std::vector<int> indices = view_.selectedRegions();
    if (indices.empty()) {
        int index = view_.selectedRegion();
        if (index < 0) index = document_.regionIndexAt(view_.playhead());
        if (index >= 0) indices.push_back(index);
    }
    if (indices.empty()) {
        setStatusMessage("selezionare almeno un evento");
        return;
    }
    int changed = 0;
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(document_.regions().size())) continue;
        EditRegion region = document_.regions()[static_cast<size_t>(index)];
        region.enabled = confirm;
        region.approved = confirm;
        region.decisionSource = "user";
        region.trainingEligible = false;
        document_.updateRegion(index, region);
        document_.recordCorrection(region.kind, region.startSample, region.endSample,
                                   confirm, confirm ? "inclusione utente" : "esclusione utente");
        ++changed;
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    char message[96] = {};
    std::snprintf(message, sizeof(message), "%d eventi %s",
                  changed, confirm ? "inclusi" : "esclusi (restano nel progetto)");
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionSelectAll() {
    view_.selectAllRegions();
    setStatusMessage("tutti gli eventi selezionati");
    updateStatusBar();
}

void EditorWindow::commandRegionClearSelection() {
    view_.clearRegionSelection();
    setStatusMessage("selezione eventi vuota");
    updateStatusBar();
}

void EditorWindow::commandRegionDecisionAll(bool approve) {
    if (!document_.isLoaded()) return;
    int changed = 0;
    for (size_t i = 0; i < document_.regions().size(); ++i) {
        EditRegion region = document_.regions()[i];
        if (region.approved == approve) continue;
        region.approved = approve;
        region.enabled = approve;
        region.decisionSource = "user";
        region.trainingEligible = false;
        document_.updateRegion(static_cast<int>(i), region);
        document_.recordCorrection(region.kind, region.startSample, region.endSample,
                                   approve, approve ? "inclusione gruppo" : "esclusione gruppo");
        ++changed;
    }
    hasPreview_ = false;
    view_.refreshDocument(false);
    char message[96] = {};
    std::snprintf(message, sizeof(message), "%d eventi %s", changed,
                  approve ? "inclusi" : "esclusi");
    setStatusMessage(message);
    markDocumentChanged(false);
}

void EditorWindow::commandRegionGainReset() {
    const int indice = view_.selectedRegion();
    if (indice < 0 || indice >= static_cast<int>(document_.regions().size())) return;

    EditRegion regione = document_.regions()[static_cast<size_t>(indice)];
    regione.reductionDb = regione.kind == DetectionKind::Breath
                              ? editSettings_.breathReductionDb
                              : editSettings_.clickReductionDb;

    if (!document_.updateRegion(indice, regione)) return;

    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage("attenuazione riportata al valore predefinito");
}

void EditorWindow::commandRegionToggleRepair() {
    const int indice = view_.selectedRegion();
    if (indice < 0 || indice >= static_cast<int>(document_.regions().size())) return;

    EditRegion regione = document_.regions()[static_cast<size_t>(indice)];
    regione.repair = !regione.repair;

    if (!document_.updateRegion(indice, regione)) return;

    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage(regione.repair ? "click da riparare per interpolazione"
                                    : "click da attenuare");
}

void EditorWindow::commandShortenRegions(float keepFraction) {
    if (!document_.isLoaded()) return;

    // Si lavora sui FIATI, che sono quelli che allungano gli spot.
    const int count = document_.shortenRegions(DetectionKind::Breath, keepFraction, true);
    if (count <= 0) {
        setStatusMessage("nessun fiato da accorciare");
        return;
    }

    // Le posizioni delle regioni sono cambiate sotto: si azzera la selezione
    // per non lasciare un intervallo che non corrisponde piu' a nulla.
    view_.clearSelection();
    view_.setSelectedRegion(-1);
    view_.refreshDocument(true);
    markDocumentChanged(true);

    char buffer[128];
    snprintf(buffer, sizeof(buffer),
             "%d fiati accorciati al %d%% - il resto e' stato spostato indietro",
             count, static_cast<int>(keepFraction * 100.0f + 0.5f));
    setStatusMessage(buffer);
}

void EditorWindow::commandRegionAddAtSelection() {
    if (!view_.hasSelection()) return;

    EditRegion regione;
    regione.kind = DetectionKind::Breath;
    regione.startSample = view_.selectionStart();
    regione.endSample = view_.selectionEnd();
    regione.reductionDb = editSettings_.breathReductionDb;
    regione.fromDetection = false;   // aggiunta manuale, non label di training
    regione.approved = true;          // inclusa subito nel piano
    regione.enabled = true;
    regione.decisionSource = "user";
    regione.trainingEligible = false;
    regione.editMode = defaultEditMode_;
    regione.fadeMs = editFadeMs_;

    const int indice = document_.addRegion(regione);
    if (indice < 0) return;

    view_.setSelectedRegion(indice);
    view_.refreshDocument(false);
    markDocumentChanged(false);
    setStatusMessage("regione aggiunta sulla selezione");
}

// ===========================================================================
//  Comandi: vista
// ===========================================================================
void EditorWindow::commandZoomIn() {
    if (!document_.isLoaded()) return;
    int64_t anchor = view_.hasSelection() ? view_.selectionStart() : view_.playhead();
    const int region = view_.selectedRegion();
    if (region >= 0 && region < static_cast<int>(document_.regions().size())) {
        const EditRegion& r = document_.regions()[static_cast<size_t>(region)];
        anchor = (r.startSample + r.endSample) / 2;
    }
    view_.zoomAround(0.5, anchor);
    updateStatusBar();
}

void EditorWindow::commandZoomOut() {
    if (!document_.isLoaded()) return;
    int64_t anchor = view_.hasSelection() ? view_.selectionStart() : view_.playhead();
    const int region = view_.selectedRegion();
    if (region >= 0 && region < static_cast<int>(document_.regions().size())) {
        const EditRegion& r = document_.regions()[static_cast<size_t>(region)];
        anchor = (r.startSample + r.endSample) / 2;
    }
    view_.zoomAround(2.0, anchor);
    updateStatusBar();
}

void EditorWindow::commandZoomFit() {
    if (!document_.isLoaded()) return;
    view_.zoomToFit();
    updateStatusBar();
}

void EditorWindow::commandZoomSelection() {
    if (!view_.hasSelection()) {
        setStatusMessage("nessuna selezione da ingrandire");
        return;
    }
    // Si centra la selezione e la si porta a occupare circa un terzo della
    // vista, che e' il compromesso comodo per lavorarci sopra.
    const int64_t lunghezza = view_.selectionEnd() - view_.selectionStart();
    if (lunghezza <= 0) return;

    view_.setSelection(view_.selectionStart(), view_.selectionEnd());
    view_.zoomToFit();
    setStatusMessage("zoom sulla selezione");
    updateStatusBar();
}

// ===========================================================================
//  Comandi: trasporto
// ===========================================================================
void EditorWindow::commandPlay() {
    if (!document_.isLoaded()) return;
    if (player_.isPlaying()) {
        commandStop();
        return;
    }

    if (studioMode_) {
        if (!hasPreview_) {
            commandPlayMode(true);
            setStatusMessage("originale; premere Anteprima per ascoltare l'elaborato");
            return;
        }
        commandPlayMode(abOriginal_);
        return;
    }

    renderIfNeeded(true);
    if (!ensurePlayerOpen()) return;

    player_.play(view_.hasSelection() ? view_.selectionStart() : view_.playhead());
    updateCommandState();
}

void EditorWindow::commandPlaySelection() {
    if (!view_.hasSelection()) {
        commandPlay();
        return;
    }

    renderIfNeeded(true);
    if (!ensurePlayerOpen()) return;

    view_.setPlayhead(view_.selectionStart());
    player_.play(view_.selectionStart());
    updateCommandState();
}

void EditorWindow::commandPlayMode(bool original) {
    if (!document_.isLoaded()) return;
    if (player_.isPlaying()) commandStop();

    if (original) {
        if (!originalAudio_ || originalAudio_->size() != document_.audio().samples.size()) {
            auto copy = std::make_shared<std::vector<float>>(document_.audio().samples);
            originalAudio_ = copy;
        }
        if (!ensurePlayerOpen()) return;
        player_.setAudio(originalAudio_, document_.frameCount());
        abOriginal_ = true;
        setStatusMessage("ascolto ORIGINALE");
    } else if (studioMode_) {
        if (!hasPreview_) {
            setStatusMessage("generare prima l'anteprima per ascoltare l'elaborato");
            return;
        }
        if (!ensurePlayerOpen()) return;
        player_.setAudio(previewAudio_, preview_.audio.frameCount());
        abOriginal_ = false;
        setStatusMessage("ascolto ELABORATO (anteprima)");
    } else {
        renderIfNeeded(true);
        if (!ensurePlayerOpen()) return;
        abOriginal_ = false;
        setStatusMessage("ascolto ELABORATO");
    }
    int64_t startFrame = view_.hasSelection() ? view_.selectionStart() : view_.playhead();
    if (!original && studioMode_ && hasPreview_) {
        startFrame = std::min<int64_t>(startFrame, preview_.audio.frameCount());
    }
    player_.play(startFrame);
    updateCommandState();
}

void EditorWindow::commandStop() {
    player_.stop();
    updateCommandState();
}

void EditorWindow::commandGoToStart() {
    view_.setPlayhead(0);
    updateStatusBar();
}

void EditorWindow::commandGoToEnd() {
    if (!document_.isLoaded()) return;
    view_.setPlayhead(document_.frameCount());
    updateStatusBar();
}

// ===========================================================================
//  Comandi: fade
// ===========================================================================
void EditorWindow::commandFade() {
    if (!document_.isLoaded()) return;

    FadeSettings fade = document_.fade();
    fade.inEnabled = true;
    fade.outEnabled = true;
    fade.inSeconds = 0.05;
    fade.outSeconds = 0.05;
    fade.inShape = FadeShape::Cosine;
    fade.outShape = FadeShape::Cosine;

    document_.setFade(fade);
    markDocumentChanged(false);
    setStatusMessage("fade di ingresso e uscita applicati (50 ms)");
}

void EditorWindow::commandClearFade() {
    if (!document_.isLoaded()) return;

    FadeSettings fade = document_.fade();
    fade.inEnabled = false;
    fade.outEnabled = false;
    document_.setFade(fade);

    markDocumentChanged(false);
    setStatusMessage("fade rimossi");
}


} // namespace bc

#endif // _WIN32


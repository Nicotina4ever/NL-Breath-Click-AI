// ============================================================================
//  main.cpp - Avvio dell'editor
//
//  Uso:  bc_editor [file.wav]
// ============================================================================
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

#include "editor_window.h"

#ifdef _WIN32

namespace {

// Il percorso arriva come UTF-16 dalla riga di comando: convertirlo in UTF-8
// mantiene la coerenza con il resto del motore, che lavora in UTF-8.
std::string toUtf8(const wchar_t* text) {
    if (!text || !*text) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string result(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), needed, nullptr, nullptr);
    return result;
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    // Un'applicazione con finestre deve dichiarare di essere consapevole dei
    // DPI, altrimenti su schermi ad alta densita' Windows la scala e i
    // controlli risultano sfocati.
    SetProcessDPIAware();

    int argumentCount = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);

    std::string initialFile;
    if (arguments && argumentCount > 1) {
        initialFile = toUtf8(arguments[1]);
    }
    if (arguments) {
        LocalFree(arguments);
    }

    bc::EditorWindow window;
    if (!window.create(instance)) {
        MessageBoxW(nullptr, L"Impossibile creare la finestra dell'editor.",
                    L"BreathClick Editor", MB_ICONERROR | MB_OK);
        return 1;
    }

    if (!initialFile.empty()) {
        window.openInitialFile(initialFile);
    }

    return window.runMessageLoop();
}

#else

int main() {
    std::cerr << "L'editor e' disponibile solo su Windows.\n";
    return 1;
}

#endif

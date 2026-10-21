// ============================================================================
//  studio_main.cpp — avvio di BreathClick Studio
// ============================================================================
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

#include "editor_window.h"
#include "studio_batch.h"
#include "studio_engine.h"

#ifdef _WIN32

namespace {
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
    SetProcessDPIAware();
    int argumentCount = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    std::vector<std::string> initialFiles;
    if (arguments) {
        for (int i = 1; i < argumentCount; ++i) {
            const std::string path = toUtf8(arguments[i]);
            if (!path.empty()) initialFiles.push_back(path);
        }
        LocalFree(arguments);
    }

    if (initialFiles.size() >= 2 && initialFiles[0] == "--batch") {
        bc::studio::Settings settings;
        bc::runBatchWindow(nullptr, initialFiles[1], settings);
        return 0;
    }

    bc::EditorWindow window;
    if (!window.create(instance)) {
        MessageBoxW(nullptr, L"Impossibile creare la finestra di BreathClick Studio.",
                    L"BreathClick Studio", MB_ICONERROR | MB_OK);
        return 1;
    }
    window.setStudioMode(true);
    const bool sessionMode = initialFiles.size() >= 2 && initialFiles[0] == "--session";
    for (size_t i = 0; i < initialFiles.size(); ++i) {
        if (sessionMode) {
            if (i == 1) window.openSessionFile(initialFiles[i]);
            continue;
        }
        window.openInitialFile(initialFiles[i]);
    }
    return window.runMessageLoop();
}

#else
int main() {
    return 1;
}
#endif

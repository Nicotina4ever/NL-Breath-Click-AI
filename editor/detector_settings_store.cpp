#include "detector_settings_store.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <cmath>
#include "core/util/atomic_file.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace bc {
namespace {

std::string executableDirectory() {
#ifdef _WIN32
    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    std::wstring full(path, length);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    const std::wstring directory = full.substr(0, slash);
    const int needed = WideCharToMultiByte(CP_UTF8, 0, directory.c_str(), -1,
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string result(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, directory.c_str(), -1, result.data(), needed,
                        nullptr, nullptr);
    return result;
#else
    return {};
#endif
}

std::map<std::string, std::string> parseLines(const std::string& text) {
    std::map<std::string, std::string> values;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        values[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return values;
}

float readFloat(const std::map<std::string, std::string>& values,
                const std::string& key, float fallback) {
    const auto it = values.find(key);
    if (it == values.end()) return fallback;
    try {
        return std::stof(it->second);
    } catch (...) {
        return fallback;
    }
}

int readInt(const std::map<std::string, std::string>& values,
            const std::string& key, int fallback) {
    const auto it = values.find(key);
    if (it == values.end()) return fallback;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

bool readBool(const std::map<std::string, std::string>& values,
              const std::string& key, bool fallback) {
    const auto it = values.find(key);
    if (it == values.end()) return fallback;
    return it->second == "1" || it->second == "true";
}

std::string describeFields(const DetectorSettings& settings) {
    std::ostringstream out;
    out << "schema=1\n";
    out << std::setprecision(9);
    out << "breathThreshold=" << settings.breathThreshold << "\n";
    out << "clickThreshold=" << settings.clickThreshold << "\n";
    out << "breathSensitivity=" << settings.breathSensitivity << "\n";
    out << "clickSensitivity=" << settings.clickSensitivity << "\n";
    out << "minBreathMs=" << settings.minBreathMs << "\n";
    out << "maxBreathMs=" << settings.maxBreathMs << "\n";
    out << "minClickMs=" << settings.minClickMs << "\n";
    out << "maxClickMs=" << settings.maxClickMs << "\n";
    out << "mergeGapMs=" << settings.mergeGapMs << "\n";
    out << "pauseRadiusMs=" << settings.pauseRadiusMs << "\n";
    out << "requirePauseForBreath=" << (settings.requirePauseForBreath ? 1 : 0) << "\n";
    out << "detectBreath=" << (settings.detectBreath ? 1 : 0) << "\n";
    out << "detectClicks=" << (settings.detectClicks ? 1 : 0) << "\n";
    out << "useBreathModel=" << (settings.useBreathModel ? 1 : 0) << "\n";
    out << "breathModelThreshold=" << settings.breathModelThreshold << "\n";
    out << "usaReteNeurale=" << (settings.usaReteNeurale ? 1 : 0) << "\n";
    out << "proposteLarghe=" << (settings.proposteLarghe ? 1 : 0) << "\n";
    out << "fftSize=" << settings.fftSize << "\n";
    out << "hopSize=" << settings.hopSize << "\n";
    return out.str();
}

void applyFields(const std::map<std::string, std::string>& values,
                 DetectorSettings& settings) {
    settings.breathThreshold = readFloat(values, "breathThreshold", settings.breathThreshold);
    settings.clickThreshold = readFloat(values, "clickThreshold", settings.clickThreshold);
    settings.breathSensitivity = readFloat(values, "breathSensitivity", settings.breathSensitivity);
    settings.clickSensitivity = readFloat(values, "clickSensitivity", settings.clickSensitivity);
    settings.minBreathMs = readInt(values, "minBreathMs", settings.minBreathMs);
    settings.maxBreathMs = readInt(values, "maxBreathMs", settings.maxBreathMs);
    settings.minClickMs = readInt(values, "minClickMs", settings.minClickMs);
    settings.maxClickMs = readInt(values, "maxClickMs", settings.maxClickMs);
    settings.mergeGapMs = readInt(values, "mergeGapMs", settings.mergeGapMs);
    settings.pauseRadiusMs = readInt(values, "pauseRadiusMs", settings.pauseRadiusMs);
    settings.requirePauseForBreath =
        readBool(values, "requirePauseForBreath", settings.requirePauseForBreath);
    settings.detectBreath = readBool(values, "detectBreath", settings.detectBreath);
    settings.detectClicks = readBool(values, "detectClicks", settings.detectClicks);
    settings.useBreathModel = readBool(values, "useBreathModel", settings.useBreathModel);
    settings.breathModelThreshold =
        readFloat(values, "breathModelThreshold", settings.breathModelThreshold);
    settings.usaReteNeurale = readBool(values, "usaReteNeurale", settings.usaReteNeurale);
    settings.proposteLarghe = readBool(values, "proposteLarghe", settings.proposteLarghe);
    settings.fftSize = readInt(values, "fftSize", settings.fftSize);
    settings.hopSize = readInt(values, "hopSize", settings.hopSize);
}

} // namespace

const char* sensitivityPresetName(SensitivityPreset preset) {
    switch (preset) {
        case SensitivityPreset::Conservative: return "Conservativo";
        case SensitivityPreset::High: return "Alta sensibilità";
        default: return "Bilanciato";
    }
}

void applySensitivityPreset(DetectorSettings& settings, SensitivityPreset preset) {
    // Questi sono parametri reali del rilevatore, non etichette pubblicitarie.
    settings.requirePauseForBreath = true;
    settings.minBreathMs = 90;
    settings.maxBreathMs = 900;
    settings.mergeGapMs = 60;
    settings.pauseRadiusMs = 200;
    settings.breathThreshold = 0.02f;
    settings.breathSensitivity = 0.80f;
    settings.clickSensitivity = 0.50f;
    switch (preset) {
        case SensitivityPreset::Conservative:
            settings.breathThreshold = 0.035f;
            settings.breathSensitivity = 0.65f;
            settings.minBreathMs = 100;
            settings.mergeGapMs = 50;
            break;
        case SensitivityPreset::High:
            settings.breathThreshold = 0.012f;
            settings.breathSensitivity = 0.92f;
            settings.minBreathMs = 80;
            settings.mergeGapMs = 75;
            break;
        case SensitivityPreset::Balanced:
        default:
            break;
    }
}

std::string detectorSettingsDirectory() {
#ifdef _WIN32
    wchar_t path[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"APPDATA", path, MAX_PATH) > 0 && path[0] != 0) {
        std::wstring directory = std::wstring(path) + L"\\BreathClickStudio";
        const int needed = WideCharToMultiByte(CP_UTF8, 0, directory.c_str(), -1,
                                               nullptr, 0, nullptr, nullptr);
        if (needed > 1) {
            std::string result(static_cast<size_t>(needed - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, directory.c_str(), -1, result.data(), needed,
                                nullptr, nullptr);
            std::error_code ec;
            std::filesystem::create_directories(std::filesystem::u8path(result), ec);
            return result;
        }
    }
#endif
    const std::string base = executableDirectory();
    if (base.empty()) return ".";
    std::error_code ec;
    const auto directory = std::filesystem::u8path(base) / "BreathClickSettings";
    std::filesystem::create_directories(directory, ec);
    return directory.u8string();
}

bool loadDetectorSettings(DetectorSettings& settings, std::string* error) {
    const auto path = std::filesystem::u8path(detectorSettingsDirectory()) /
                      "detector_settings.ini";
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        if (error) error->clear();
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const auto values = parseLines(buffer.str());
    const auto schema = values.find("schema");
    if (schema == values.end() || schema->second != "1") {
        if (error) *error = "preset non supportato: schema mancante o diverso da 1";
        return false;
    }
    auto candidate = settings;
    applyFields(values, candidate);
    auto unit = [](float value) { return std::isfinite(value) && value >= 0 && value <= 1; };
    if (!unit(candidate.breathThreshold) || !unit(candidate.clickThreshold) ||
        !unit(candidate.breathSensitivity) || !unit(candidate.clickSensitivity) ||
        !unit(candidate.breathModelThreshold) || candidate.fftSize < 128 || candidate.fftSize > 32768 ||
        candidate.hopSize < 16 || candidate.hopSize > candidate.fftSize ||
        candidate.minBreathMs < 1 || candidate.maxBreathMs < candidate.minBreathMs ||
        candidate.maxBreathMs > 60000 || candidate.minClickMs < 1 ||
        candidate.maxClickMs < candidate.minClickMs || candidate.maxClickMs > 1000 ||
        candidate.mergeGapMs < 0 || candidate.mergeGapMs > 60000 ||
        candidate.pauseRadiusMs < 0 || candidate.pauseRadiusMs > 60000) {
        if (error) *error = "impostazioni non valide: valori non finiti o fuori intervallo";
        return false;
    }
    settings = candidate;
    if (error) error->clear();
    return true;
}

bool saveDetectorSettings(const DetectorSettings& settings, std::string* error) {
    const auto directory = std::filesystem::u8path(detectorSettingsDirectory());
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    return writeTextAtomic((directory / "detector_settings.ini").u8string(),
        "# BreathClick Studio - impostazioni di rilevamento confermate\n" + describeFields(settings), error);
}

bool saveDetectorPreset(const std::string& path, const DetectorSettings& settings,
                        std::string* error) {
    return writeTextAtomic(path, "# BreathClick Studio detector preset\n" + describeFields(settings), error);
}

bool loadDetectorPreset(const std::string& path, DetectorSettings& settings,
                        std::string* error) {
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    if (!input) {
        if (error) *error = "impossibile aprire il preset";
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const auto values = parseLines(buffer.str());
    const auto schema = values.find("schema");
    if (schema == values.end() || schema->second != "1") {
        if (error) *error = "preset non supportato: schema mancante o diverso da 1";
        return false;
    }
    auto candidate = settings;
    applyFields(values, candidate);
    auto unit = [](float value) { return std::isfinite(value) && value >= 0 && value <= 1; };
    if (!unit(candidate.breathThreshold) || !unit(candidate.clickThreshold) ||
        !unit(candidate.breathSensitivity) || !unit(candidate.clickSensitivity) ||
        !unit(candidate.breathModelThreshold) || candidate.fftSize < 128 || candidate.fftSize > 32768 ||
        candidate.hopSize < 16 || candidate.hopSize > candidate.fftSize ||
        candidate.minBreathMs < 1 || candidate.maxBreathMs < candidate.minBreathMs ||
        candidate.maxBreathMs > 60000 || candidate.minClickMs < 1 ||
        candidate.maxClickMs < candidate.minClickMs || candidate.maxClickMs > 1000 ||
        candidate.mergeGapMs < 0 || candidate.mergeGapMs > 60000 ||
        candidate.pauseRadiusMs < 0 || candidate.pauseRadiusMs > 60000) {
        if (error) *error = "impostazioni non valide: valori non finiti o fuori intervallo";
        return false;
    }
    settings = candidate;
    if (error) error->clear();
    return true;
}

std::vector<std::string> listDetectorPresets() {
    std::vector<std::string> presets;
    std::error_code ec;
    const auto directory = std::filesystem::u8path(detectorSettingsDirectory());
    for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec) || ec) continue;
        if (entry.path().extension() == ".bcpreset") {
            presets.push_back(entry.path().u8string());
        }
    }
    std::sort(presets.begin(), presets.end());
    return presets;
}

} // namespace bc

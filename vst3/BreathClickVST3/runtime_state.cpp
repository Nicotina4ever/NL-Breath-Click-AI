#include "runtime_state.h"

#include <array>
#include <vector>

#include "parameters.h"

namespace BreathClick {
namespace Runtime {

namespace {

Counters g_counters;

std::mutex g_stringMutex;
std::string g_deviceLabel = "inizializzazione...";
std::string g_vadStatus = "inizializzazione...";
std::string g_engineNote;

std::mutex g_parameterMutex;
std::array<double, kParamCount> g_parameterValues = {
    ParamDefaults::kBypass,
    ParamDefaults::kDirectEdit,
    ParamDefaults::kMode,
    ParamDefaults::kBreathThreshold,
    ParamDefaults::kClickThreshold,
    ParamDefaults::kBreathReduction,
    ParamDefaults::kClickReduction,
    ParamDefaults::kBreathSensitivity,
    ParamDefaults::kClickSensitivity,
    ParamDefaults::kAttack,
    ParamDefaults::kRelease,
    ParamDefaults::kMinBreathLength,
    ParamDefaults::kMinClickLength,
    ParamDefaults::kDevice};

std::atomic<uint32_t> g_parameterRevision{0};

} // namespace

Counters& counters() {
    return g_counters;
}

void setDeviceLabel(const std::string& label) {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    g_deviceLabel = label;
}

std::string deviceLabel() {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    return g_deviceLabel;
}

void setVadStatus(const std::string& status) {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    g_vadStatus = status;
}

std::string vadStatus() {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    return g_vadStatus;
}

void setEngineNote(const std::string& note) {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    g_engineNote = note;
}

std::string engineNote() {
    std::lock_guard<std::mutex> lock(g_stringMutex);
    return g_engineNote;
}

void setParameterValue(int index, double normalized) {
    if (index < 0 || index >= static_cast<int>(kParamCount)) return;
    std::lock_guard<std::mutex> lock(g_parameterMutex);
    g_parameterValues[static_cast<size_t>(index)] = normalized;
}

double parameterValue(int index) {
    if (index < 0 || index >= static_cast<int>(kParamCount)) return 0.0;
    std::lock_guard<std::mutex> lock(g_parameterMutex);
    return g_parameterValues[static_cast<size_t>(index)];
}

void bumpParameterRevision() {
    g_parameterRevision.fetch_add(1, std::memory_order_relaxed);
}

uint32_t parameterRevision() {
    return g_parameterRevision.load(std::memory_order_relaxed);
}

} // namespace Runtime
} // namespace BreathClick

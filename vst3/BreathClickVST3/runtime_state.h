// ============================================================================
//  runtime_state.h — Stato condiviso fra processore e GUI
//
//  Il thread audio non deve prendere lock, quindi i valori numerici passano da
//  atomiche. Le stringhe di stato (etichetta del dispositivo, stato del gate
//  vocale) cambiano raramente e sono protette da un mutex: vengono lette solo
//  dal thread della GUI, mai dal thread audio.
// ============================================================================
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace BreathClick {
namespace Runtime {

// 0 = sconosciuto, 1 = CPU, 2 = CUDA
enum class DeviceIndicator : int {
    Unknown = 0,
    Cpu = 1,
    Cuda = 2
};

struct Counters {
    std::atomic<float> inputLevelDb{-160.0f};
    std::atomic<float> gainReductionDb{0.0f};
    std::atomic<float> breathScore{0.0f};
    std::atomic<float> clickScore{0.0f};
    std::atomic<float> noiseFloorDb{-160.0f};
    std::atomic<bool> breathActive{false};
    std::atomic<bool> clickActive{false};
    std::atomic<bool> engineRunning{false};
    std::atomic<bool> gpuFallback{false};
    std::atomic<uint64_t> breathCount{0};
    std::atomic<uint64_t> clickCount{0};
    std::atomic<uint64_t> droppedSamples{0};
    std::atomic<int> deviceIndicator{static_cast<int>(DeviceIndicator::Unknown)};
    std::atomic<uint32_t> parameterRevision{0};
};

Counters& counters();

// Stringhe protette da mutex (lette solo dalla GUI).
void setDeviceLabel(const std::string& label);
std::string deviceLabel();

void setVadStatus(const std::string& status);
std::string vadStatus();

void setEngineNote(const std::string& note);
std::string engineNote();

// Valori correnti dei parametri, pubblicati dal controller per la GUI.
void setParameterValue(int index, double normalized);
double parameterValue(int index);
void bumpParameterRevision();
uint32_t parameterRevision();

} // namespace Runtime
} // namespace BreathClick

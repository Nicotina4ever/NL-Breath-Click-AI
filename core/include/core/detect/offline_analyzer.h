// ============================================================================
//  offline_analyzer.h — Analisi di un intero file
//
//  Sequenza:
//    1. passata VAD (ONNX, GPU in modalita' Auto offline) -> traccia di voce;
//    2. passata frame: FrameFeatures + ClickDetector + BreathDetector;
//    3. isteresi, costruzione delle regioni, rifinitura dei confini;
//    4. merge e filtraggio per durata.
//
//  E' il percorso in cui la GPU ha un vantaggio reale: la passata VAD e'
//  l'unica parte con inferenza ONNX e lavora su tutto il file.
// ============================================================================
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "core/detect/detection.h"

namespace bc {

class OfflineAnalyzer {
public:
    using ProgressCallback = std::function<void(float fraction, const char* stage)>;

    OfflineAnalyzer();
    ~OfflineAnalyzer();

    OfflineAnalyzer(const OfflineAnalyzer&) = delete;
    OfflineAnalyzer& operator=(const OfflineAnalyzer&) = delete;

    // Percorso del modello VAD. Se vuoto o non apribile, l'analisi procede
    // senza gate vocale e lo dichiara in AnalysisResult::vadStatus.
    void setVadModelPath(const std::wstring& path) { vadModelPath_ = path; }
    void setProgressCallback(ProgressCallback callback) { progress_ = std::move(callback); }

    // Analizza audio mono in [-1, 1]. Non lancia: in caso di problema ritorna
    // un risultato con error compilato.
    AnalysisResult analyze(const float* samples,
                           size_t count,
                           double sampleRate,
                           const DetectorSettings& settings);

private:
    void reportProgress(float fraction, const char* stage);

    std::wstring vadModelPath_;
    ProgressCallback progress_;
};

} // namespace bc

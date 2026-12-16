// SPDX-License-Identifier: MPL-2.0
// ============================================================================
//  clip_detector.h — Rilevamento clipping (ispirato a RX 12 De-clip)
//
//  COS'E' UN CLIPPING
//  Un sample e' "troncato" quando il convertitore o la catena di gain lo ha
//  portato oltre il full scale e il valore e' stato limitato (clampato) a
//  +/-1.0. Una regione di clip e' una sequenza di sample adiacenti tutti a
//  (o molto vicini a) il full scale: il segnale non puo' piu' salire, quindi
//  la forma d'onda e' "piatta" in cima. E' una distorsione irreversibile ma
//  localizzata, tipica di sovrattenuazione o di un gain stage troppo caldo.
//
//  PERCHE' E' DIVERSO DA UN CLICK
//  Un click e' un impulso STRETTO (1-3 campioni) che il predittore non riesce
//  a prevedere. Un clip e' invece una regione LARGA e PIATTA al full scale:
//  molti campioni consecutivi allo stesso valore massimo. Il discriminante e'
//  la durata e la "piattezza", non l'impulsivita'.
//
//  APPROCCIO — conteggio dei sample al full scale per finestra
//  Per ogni finestra si conta quanti sample superano una soglia vicina al
//  full scale (0.999). Una regione di clip e' una sequenza di finestre con un
//  numero sufficiente di sample troncati, sufficientemente lunga da non essere
//  un singolo picco legittimo. La soglia di durata (minClipMs) esclude i
//  transienti brevi; la soglia di densita' esclude i picchi isolati.
//
//  Nessuna allocazione oltre i vettori di lavoro.
// ============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <functional>
#include "core/detect/detection.h"

namespace bc {

struct ClipDetectorConfig {
    float sampleRate = 48000.0f;

    // Finestra di analisi: 256 campioni a 48 kHz = 5.3 ms.
    int windowSamples = 256;

    // Un sample e' "troncato" se |x| supera questa soglia. 0.999 lascia
    // margine al full scale reale (1.0) ma esclude i picchi normali.
    float clipLevel = 0.999f;

    // Frazione minima di sample troncati dentro una finestra perche' la
    // finestra conti come "al full scale". 0.5 = meta' della finestra.
    float densityFraction = 0.5f;

    // Sensibilita' utente 0..1 (0.5 = neutra). Alza/abbassa la soglia di
    // densita' e la durata minima.
    float sensitivity = 0.5f;
};

struct ClipScore {
    float score = 0.0f;        // 0..1
    float density = 0.0f;      // frazione di sample troncati nella finestra
    float peak = 0.0f;         // picco |x| nella finestra
    int clippedSamples = 0;    // quanti sample troncati
    int64_t startSample = -1;
    int64_t endSample = -1;    // esclusivo
    bool detected = false;
};

class ClipDetector {
public:
    explicit ClipDetector(const ClipDetectorConfig& config);
    ~ClipDetector();

    ClipDetector(const ClipDetector&) = delete;
    ClipDetector& operator=(const ClipDetector&) = delete;

    const ClipDetectorConfig& config() const { return config_; }
    int windowSamples() const { return config_.windowSamples; }

    void setSensitivity(float sensitivity);
    void reset();

    // Elabora un blocco e ritorna il punteggio complessivo. Non alloca.
    ClipScore processBlock(const float* samples, size_t count);

private:
    ClipDetectorConfig config_;
};

// Offline: trova le regioni di clip in un intero buffer mono.
std::vector<Detection> detectClipping(const float* samples, size_t count, double sampleRate,
                                      const DetectorSettings& settings, const std::function<bool()>& cancelled = {});

} // namespace bc
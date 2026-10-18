// ============================================================================
//  breath_model_eval.h - Applica il modello addestrato a un segmento
//
//  Il modello e' una regressione logistica su 14 grandezze aggregate di un
//  segmento candidato. I pesi stanno in breath_model.h, generato da
//  addestra_modello.py: sono costanti compilate, quindi non serve nessun
//  runtime, nessuna DLL, nessun file da caricare.
//
//  QUANDO SERVE
//  ------------
//  Il rilevatore DSP produce dei candidati con soglie. Questo modello li
//  riordina: dice, per ciascuno, quanto somiglia a un fiato VERO secondo gli
//  esempi con cui e' stato addestrato. E' il pezzo che impara dai tuoi
//  respiri invece di usare soglie uguali per tutti.
//
//  ATTENZIONE, ED E' IMPORTANTE
//  ----------------------------
//  I pesi attuali vengono da etichette EURISTICHE (dentro una pausa = fiato),
//  non da annotazioni vere. Il peso dominante e' in_pausa (+5.38 su ~1.0):
//  il modello sta rimandando indietro una cosa che il DSP sa gia'.
//
//  Per questo --ai, oggi, non migliora niente rispetto al DSP: serve a
//  verificare che la conduttura funzioni. Quando il modello verra'
//  riaddestrato sulle annotazioni corrette in REAPER, lo stesso identico
//  codice comincera' a dare risultati diversi senza toccare una riga.
// ============================================================================
#pragma once

#include <cmath>

#include "core/detect/breath_model.h"

namespace bc {

// Le 14 grandezze di un segmento, nello stesso ordine dell'addestramento.
struct BreathSegmentFeatures {
    float durataMs = 0.0f;
    float flatMedia = 0.0f;
    float harmMedia = 0.0f;
    float dbMedia = -160.0f;
    float centMedia = 0.0f;
    float centMin = 0.0f;
    float centMax = 0.0f;
    float zcrMedia = 0.0f;
    float bmediaMedia = 0.0f;     // banda media
    float baltaMedia = 0.0f;      // banda alta
    float viciniDb = -160.0f;
    float sottoViciniDb = 0.0f;
    float sopraFondoDb = 0.0f;
    float inPausa = 0.0f;         // 1 se il segmento cade in una pausa
};

// Probabilita' che il segmento sia un fiato, secondo il modello addestrato.
//
// 0 = sicuramente non un fiato, 1 = sicuramente un fiato.
inline float breathModelProbability(const BreathSegmentFeatures& f) {
    const float valori[breath_model::kFeatureCount] = {
        f.durataMs, f.flatMedia, f.harmMedia, f.dbMedia,
        f.centMedia, f.centMin, f.centMax, f.zcrMedia,
        f.bmediaMedia, f.baltaMedia, f.viciniDb, f.sottoViciniDb,
        f.sopraFondoDb, f.inPausa,
    };

    float somma = breath_model::kIntercetta;
    for (int i = 0; i < breath_model::kFeatureCount; ++i) {
        // Standardizzazione con la media e la deviazione viste in
        // addestramento. Una deviazione a zero produrrebbe una divisione per
        // zero: si salta la feature invece di restituire infinito.
        const float deviazione = breath_model::kDeviazione[i];
        if (deviazione <= 1e-9f) continue;

        const float normalizzato =
            (valori[i] - breath_model::kMedia[i]) / deviazione;
        somma += breath_model::kPesi[i] * normalizzato;
    }

    // Sigmoide, scritta in modo da non traboccare per somme molto negative.
    if (somma >= 0.0f) {
        const float e = std::exp(-somma);
        return 1.0f / (1.0f + e);
    }
    const float e = std::exp(somma);
    return e / (1.0f + e);
}

} // namespace bc

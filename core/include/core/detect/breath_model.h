// ============================================================================
//  breath_model.h - Modello di rilevamento dei fiati
//
//  GENERATO AUTOMATICAMENTE. Non modificare a mano: rigenerare con
//  prova_reale/addestra_modello.py
//
//  E' una regressione logistica su 14 feature.
//  Un prodotto scalare e una sigmoide: nessun runtime, nessuna DLL,
//  nessuna dipendenza esterna. Poche centinaia di byte.
//
//  Addestrato su 5162 eventi da 12 take reali, etichettati dal
//  contesto (in pausa = fiato). Il file con verita' a terra dettata
//  ascoltando e' stato ESCLUSO, e serve a misurare.
//
//  Per sostituirlo con un modello addestrato sulle correzioni
//  dell'utente basta rigenerare questo header: stessa struttura,
//  pesi diversi.
// ============================================================================
#pragma once

namespace bc {
namespace breath_model {

constexpr int kFeatureCount = 14;

// Ordine delle feature, identico a quello dell'addestramento.
enum Feature : int {
    kDurataMs = 0,
    kFlatMedia = 1,
    kHarmMedia = 2,
    kDbMedia = 3,
    kCentMedia = 4,
    kCentMin = 5,
    kCentMax = 6,
    kZcrMedia = 7,
    kBmediaMedia = 8,
    kBaltaMedia = 9,
    kViciniDb = 10,
    kSottoViciniDb = 11,
    kSopraFondoDb = 12,
    kInPausa = 13,
};

// Standardizzazione: (valore - media) / deviazione
constexpr float kMedia[kFeatureCount] = {
    125.020972f, 0.266479f, 0.639336f, -39.222091f, 4761.840671f, 2494.455056f, 7056.235955f, 0.110883f, 0.263933f, 0.445390f, -33.706567f, 5.515523f, 40.295674f, 0.252809f
};

constexpr float kDeviazione[kFeatureCount] = {
    152.351288f, 0.132733f, 0.095754f, 18.685356f, 2042.063721f, 1503.700508f, 2765.009146f, 0.080034f, 0.140965f, 0.197267f, 18.440757f, 11.004347f, 19.229588f, 0.434622f
};

// Pesi della regressione logistica.
constexpr float kPesi[kFeatureCount] = {
    -0.090133f, 0.101835f, 0.028477f, -0.540995f, 0.014884f, 0.217806f, -0.198239f, -0.036365f, 0.082120f, -0.116307f, -0.624776f, -0.128371f, -0.296998f, 5.377744f
};

constexpr float kIntercetta = -3.262232f;

// Probabilita' che l'evento sia un fiato. 0..1
//
// L'ordine delle feature e' quello dell'enum qui sopra: passarle in
// ordine sbagliato non da' errore, da' una risposta sbagliata.
inline float probabilita(const float* feature) {
    float somma = kIntercetta;
    for (int i = 0; i < kFeatureCount; ++i) {
        const float normalizzata = (feature[i] - kMedia[i]) / kDeviazione[i];
        somma += kPesi[i] * normalizzata;
    }
    return 1.0f / (1.0f + std::exp(-somma));
}

} // namespace breath_model
} // namespace bc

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
    0.319475f, 0.033819f, -0.482451f, 0.219732f, -0.323045f, 0.008304f, 0.135330f, -0.388749f, 0.051136f, 0.214438f, 0.154677f, -0.113902f, -0.860646f, 2.703139f
};

constexpr float kIntercetta = -1.783103f;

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

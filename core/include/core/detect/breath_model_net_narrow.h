// ============================================================================
//  breath_model_net_narrow.h — il modello PRECEDENTE, preservato
//
//  Perche' due modelli: il modello nuovo e' addestrato sui candidati larghi
//  (armonicita' < 0.90) e applicato a quelli DSP da' risultati peggiori
//  (misurato: 30 miss su 31). Il modello vecchio, con le feature finalmente
//  allineate, resta il migliore sui candidati DSP: --rete lo usa quando non
//  si chiede --proposte-larghe. Con --proposte-larghe si usa il nuovo.
//
//  Generato da addestra_rete.py prima del cambio di pipeline; non modificare
//  a mano. Verra' rimosso quando il modello largo sara' migliore anche qui.
// ============================================================================
// ============================================================================
//  breath_model_net_narrow.h - GENERATO (modello stretto, preservato) da addestra_rete.py, non modificare a mano
//
//  Rete neurale 14 -> 8 -> 1 (modello del 18/10 10:44), addestrata su 717 esempi (62 fiati).
//
//  Sono 129 numeri: circa 1 KB di costanti compilate. Nessun runtime,
//  nessuna DLL, nessun PyTorch. Si ricompila e basta.
//
//  A differenza di una regressione logistica, lo strato nascosto
//  permette combinazioni non lineari: 'tonale E debole E in pausa',
//  che una retta non sa esprimere.
// ============================================================================
#pragma once

namespace bc {
namespace breath_net_narrow {

constexpr int kIngressi = 14;
constexpr int kNasconsti = 8;
// Alias senza il refuso, usato dal codice.
constexpr int kHidden = 8;

constexpr float kMedia[kIngressi] = {
    121.59521478f, 0.25784581f, 0.64609192f, -38.62540552f, 4617.53316973f, 2439.43096234f, 6987.15341702f, 0.10609704f,
    0.28237589f, 0.42863139f, -33.60362622f, 5.02177930f, 42.42061958f, 0.24546722f
};

constexpr float kDeviazione[kIngressi] = {
    147.63852750f, 0.12979456f, 0.09760022f, 18.32648530f, 2022.63581095f, 1435.83352368f, 2829.04810766f, 0.07860482f,
    0.14757808f, 0.19592681f, 18.04438625f, 10.99265395f, 19.55853188f, 0.43036388f
};

// W1: ingressi x nascosti, in ordine di riga (prima tutti i pesi
// dell'ingresso 0 verso i 8 neuroni, poi quelli dell'ingresso 1...).
constexpr float kW1[kIngressi * kHidden] = {
    -0.18141674f, -0.28091233f, -2.33822071f, 0.10927707f, -0.56142621f, -0.19803391f, -0.16483729f, 0.28477607f,
    -0.39096046f, -1.25274014f, 1.40029383f, -0.25295425f, 0.07860654f, 0.34283202f, 0.10970043f, 0.39977758f,
    0.05024560f, 0.37843103f, 0.60410084f, 0.40576943f, 0.95249414f, -0.50505687f, 0.01008555f, 0.52272170f,
    -0.23758725f, 0.71078360f, 0.20184394f, 0.02366872f, 1.12407012f, -0.45668581f, -0.66734506f, -0.63480667f,
    -0.08005866f, -0.07402557f, -0.62096373f, -0.26697216f, 0.69148458f, -0.76108006f, -0.40530798f, 0.55145244f,
    -0.15329633f, 0.98450563f, -0.78159469f, -0.00472735f, 0.55646075f, 0.49365742f, -0.31881964f, -0.53673516f,
    -0.04490888f, 0.37503604f, 0.91486321f, 0.33753315f, 0.91421044f, -0.54844867f, 0.62716808f, -0.15766482f,
    -0.97278132f, -0.68812839f, 0.28845632f, 0.46863756f, 0.17255877f, -0.01667539f, 0.13950813f, 0.89065516f,
    0.30899683f, 0.11722635f, -0.19883478f, 0.71786082f, -0.22203191f, -0.19697499f, 0.27350278f, -0.29747965f,
    -0.64464416f, 0.97451370f, 0.90683019f, 0.99245071f, 0.22941411f, -0.00245913f, -0.52588767f, -1.66502976f,
    0.84468307f, 1.24232199f, 0.79384190f, -0.73324770f, 0.50487993f, 0.62416590f, -0.41158210f, -0.53855445f,
    1.78003161f, 0.85240813f, 0.97275126f, -1.24336964f, -1.05133361f, 1.78588733f, 0.44178722f, 0.16917303f,
    0.72880882f, 1.02787395f, -0.34527259f, 0.23443719f, -0.22007655f, 0.18451105f, -0.46267411f, 0.39425471f,
    0.32997058f, -0.56230071f, -0.02405339f, 1.02106883f, 0.39152358f, -0.46512064f, 0.61368705f, 0.18926451f
};

constexpr float kB1[kHidden] = {
    -2.15839865f, 0.67644464f, -0.30967147f, -2.17316391f, -1.14585151f, 0.19100997f, -1.20211097f, -0.56307839f
};

constexpr float kW2[kHidden] = {
    -2.46806076f, -2.87249151f, -3.48428911f, -2.36647889f, 2.35931546f, 2.31035622f, -1.57066417f, -2.39568090f
};

constexpr float kB2 = 1.42081215f;

} // namespace breath_net_narrow
} // namespace bc

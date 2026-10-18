"""Addestra una PICCOLA RETE NEURALE per i fiati, e la esporta in C++.

PERCHE' UNA RETE E NON UNA RETTA
--------------------------------
La regressione logistica separa con un iperpiano: "se la combinazione lineare
di queste 14 grandezze supera una soglia, e' un fiato". Funziona per i casi
medi e fallisce su quelli che stanno in mezzo (il fiato tonale a 17 s).

DIMENSIONI
----------
14 ingressi -> 8 neuroni (ReLU) -> 1 uscita (sigmoide).
Sono 129 numeri: circa 1 KB di costanti compilate. Nessun PyTorch a runtime.

MISURA ONESTA
-------------
1919 e' l'unico file davvero fuori dall'addestramento: e' la verifica.
Le altre annotazioni sono su 3 file; per loro si fa leave-one-file-out, cioe'
si addestra su 2 e si misura sul terzo. La cross-validation casuale di prima
metteva eventi dello stesso file in addestramento e in prova: sembrava meglio
di quello che era.

USO
---
    python addestra_rete.py
    python addestra_rete.py --escludi-file 01-261015_1922.wav
    python addestra_rete.py --nascosti 4 --alpha 1.0
"""

import argparse
import io
import json
import os
import sys

import numpy as np

LAVORO = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\modello"
DATASET = os.path.join(LAVORO, "dataset.json")
USCITA_JSON = os.path.join(LAVORO, "pesi_rete.json")
# Formato piatto per il C++ (caricaRete): W1 appiattito, niente JSON annidato.
USCITA_RETE = os.path.join(LAVORO, "rete.json")
USCITA_H = r"K:\AI\Auto_Editing\AI_BreathClick\core\include\core\detect\breath_model_net.h"

FEATURE = [
    "durata_ms", "flat_media", "harm_media", "db_media",
    "cent_media", "cent_min", "cent_max", "zcr_media",
    "bmedia_media", "balta_media", "vicini_db", "sotto_vicini_db",
    "sopra_fondo_db", "in_pausa",
]

ORIGINI_VERE = ("verita", "reaper", "csv", "editor")
VERITA_DA_TENERE_FUORI = "01-261015_1919.wav"
MIN_ETICHETTE_VERE = 40


def carica(escludi=None):
    with io.open(DATASET, encoding="utf-8") as fh:
        tutti = json.load(fh)

    addestramento = [
        d for d in tutti
        if d.get("origine") in ORIGINI_VERE
        and d.get("file") != VERITA_DA_TENERE_FUORI
        and (not escludi or d.get("file") != escludi)
    ]
    verifica = [d for d in tutti if d.get("file") == VERITA_DA_TENERE_FUORI]
    return addestramento, verifica


def costruisci(nascosti, alpha):
    from sklearn.neural_network import MLPClassifier
    from sklearn.pipeline import make_pipeline
    from sklearn.preprocessing import StandardScaler

    return make_pipeline(
        StandardScaler(),
        MLPClassifier(
            hidden_layer_sizes=(nascosti,),
            activation="relu",
            solver="lbfgs",
            alpha=alpha,
            max_iter=4000,
            random_state=17,
        ),
    )


def matrici(dati):
    X = np.array([[d[f] for f in FEATURE] for d in dati], dtype=float)
    y = np.array([d["etichetta"] for d in dati], dtype=int)
    return X, y


def valida_a_gruppi(dati, nascosti, alpha):
    """Leave-one-file-out: ogni file annotato viene misurato da un modello
    che non lo ha mai visto. E' l'unico numero che conta per la generalita'.
    """
    from sklearn.metrics import balanced_accuracy_score

    files = sorted(set(d["file"] for d in dati))
    punteggi = []
    print("  validazione leave-one-file-out (modello addestrato sugli altri):")
    for nome in files:
        addestro = [d for d in dati if d["file"] != nome]
        prova = [d for d in dati if d["file"] == nome]
        if len(addestro) < 20 or not prova:
            continue
        etichette_add = set(d["etichetta"] for d in addestro)
        etichette_prova = set(d["etichetta"] for d in prova)
        if len(etichette_add) < 2 or len(etichette_prova) < 2:
            print("    %-26s salto (una sola classe)" % nome)
            continue
        rete = costruisci(nascosti, alpha)
        rete.fit(*matrici(addestro))
        previsto = rete.predict(matrici(prova)[0])
        b = balanced_accuracy_score(matrici(prova)[1], previsto)
        punteggi.append(b)
        print("    %-26s %5d eventi  %2d fiati  bilanciata %.3f"
              % (nome, len(prova), sum(d["etichetta"] for d in prova), b))
    if punteggi:
        print("  media leave-one-file-out: %.3f" % (sum(punteggi) / len(punteggi)))
    else:
        print("  leave-one-file-out non calcolabile (servono >= 2 file con 2 classi)")
    return punteggi


def main():
    parser = argparse.ArgumentParser(description="Addestra la rete dei fiati.")
    parser.add_argument("--escludi-file", default=None,
                        help="file da NON usare in addestramento (fold di misura)")
    # Scelti con prova_iperparametri.py sulla validazione leave-one-file-out
    # (16/0.05: media 0.702, fit in addestramento 1.000). Non sul file 1919.
    parser.add_argument("--nascosti", type=int, default=16)
    parser.add_argument("--alpha", type=float, default=0.05)
    args = parser.parse_args()

    print()
    print("=" * 70)
    print("  RETE NEURALE PER I FIATI  (14 -> %d -> 1)" % args.nascosti)
    print("=" * 70)

    dati, verifica = carica(args.escludi_file)

    if len(dati) < MIN_ETICHETTE_VERE:
        print("  Troppo pochi esempi: %d (minimo %d)" % (len(dati), MIN_ETICHETTE_VERE))
        return 1

    X, y = matrici(dati)
    positivi = int(y.sum())
    negativi = len(y) - positivi
    print("  esempi         : %d  (%d fiati, %d altro)" % (len(y), positivi, negativi))
    print("  file           : %s" % ", ".join(sorted(set(d["file"] for d in dati))))

    if positivi < 12:
        print()
        print("  ATTENZIONE: solo %d esempi positivi. Una rete con %d pesi"
              % (positivi, args.nascosti * len(FEATURE)))
        print("  puo' impararli a memoria invece del concetto.")

    valida_a_gruppi(dati, args.nascosti, args.alpha)

    # ------------------------------------------------------------------
    #  Addestramento finale su tutti i dati disponibili (1919 escluso)
    # ------------------------------------------------------------------
    rete = costruisci(args.nascosti, args.alpha)
    rete.fit(X, y)

    scaler = rete.named_steps["standardscaler"]
    mlp = rete.named_steps["mlpclassifier"]

    media = scaler.mean_
    devia = scaler.scale_
    W1 = mlp.coefs_[0]
    b1 = mlp.intercepts_[0]
    W2 = mlp.coefs_[1].ravel()
    b2 = float(mlp.intercepts_[1][0])

    # ------------------------------------------------------------------
    #  Controllo sul file tenuto fuori dall'addestramento
    # ------------------------------------------------------------------
    if verifica:
        Xv = np.array([[d[f] for f in FEATURE] for d in verifica], dtype=float)
        prob = rete.predict_proba(Xv)[:, 1]

        print()
        print("  " + "=" * 66)
        print("  SUL FILE CON VERITA' A TERRA (mai visto in addestramento)")
        print("  " + "=" * 66)

        for tempo, etichetta in [(7.0, 1), (14.5, 1), (17.0, 1), (10.1, 0)]:
            vicini = [i for i, d in enumerate(verifica)
                      if abs(d["inizio_s"] - tempo) <= 0.6]
            if not vicini:
                print("    %5.1f s : nessun evento vicino" % tempo)
                continue
            massimo = max(prob[i] for i in vicini)
            esito = "FIATO" if massimo >= 0.5 else "-"
            atteso = "FIATO" if etichetta == 1 else "-"
            segno = "OK" if (massimo >= 0.5) == (etichetta == 1) else "SBAGLIATO"
            print("    %5.1f s  probabilita' %.3f  -> %-6s (atteso %-6s) %s"
                  % (tempo, massimo, esito, atteso, segno))

    # ------------------------------------------------------------------
    #  Esportazione
    # ------------------------------------------------------------------
    pesi = {
        "tipo": "rete",
        "nascosti": args.nascosti,
        "feature": FEATURE,
        "media": media.tolist(),
        "deviazione": devia.tolist(),
        "W1": W1.tolist(),
        "b1": b1.tolist(),
        "W2": W2.tolist(),
        "b2": b2,
        "esempi": len(y),
        "positivi": positivi,
        "alpha": args.alpha,
    }
    with io.open(USCITA_JSON, "w", encoding="utf-8") as fh:
        json.dump(pesi, fh, indent=1)

    rete = {
        "tipo": "rete",
        "ingressi": len(FEATURE),
        "nascosti": args.nascosti,
        "media": media.tolist(),
        "deviazione": devia.tolist(),
        "W1": W1.reshape(-1).tolist(),
        "b1": b1.tolist(),
        "W2": W2.tolist(),
        "b2": float(b2),
        "esempi": len(y),
        "positivi": positivi,
        "alpha": args.alpha,
    }
    with io.open(USCITA_RETE, "w", encoding="utf-8") as fh:
        json.dump(rete, fh, indent=1)

    def floats(valori, per_riga=8):
        righe = []
        for i in range(0, len(valori), per_riga):
            righe.append(", ".join("%.8ff" % v for v in valori[i:i + per_riga]))
        return ",\n    ".join(righe)

    righe = []
    righe.append("// ============================================================================")
    righe.append("//  breath_model_net.h - GENERATO da addestra_rete.py, non modificare a mano")
    righe.append("//")
    righe.append("//  Rete neurale %d -> %d -> 1, addestrata su %d esempi (%d fiati)."
                 % (len(FEATURE), args.nascosti, len(y), positivi))
    righe.append("//  Training: %s" % ", ".join(sorted(set(d["file"] for d in dati))))
    righe.append("//  Verifica (fuori): %s" % VERITA_DA_TENERE_FUORI)
    righe.append("//")
    righe.append("//  Le 14 grandezze arrivano da computeSegmentFeatures (C++). Il dataset")
    righe.append("//  e' prodotto da bc_cli candidati: addestramento e uso vedono gli")
    righe.append("//  stessi numeri.")
    righe.append("// ============================================================================")
    righe.append("#pragma once")
    righe.append("")
    righe.append("namespace bc {")
    righe.append("namespace breath_net {")
    righe.append("")
    righe.append("constexpr int kIngressi = %d;" % len(FEATURE))
    righe.append("constexpr int kNasconsti = %d;" % args.nascosti)
    righe.append("// Alias senza il refuso, usato dal codice.")
    righe.append("constexpr int kHidden = %d;" % args.nascosti)
    righe.append("")
    righe.append("constexpr float kMedia[kIngressi] = {")
    righe.append("    " + floats(media.tolist()))
    righe.append("};")
    righe.append("")
    righe.append("constexpr float kDeviazione[kIngressi] = {")
    righe.append("    " + floats(devia.tolist()))
    righe.append("};")
    righe.append("")
    righe.append("// W1: ingressi x nascosti, in ordine di riga.")
    righe.append("constexpr float kW1[kIngressi * kHidden] = {")
    righe.append("    " + floats(W1.reshape(-1).tolist()))
    righe.append("};")
    righe.append("")
    righe.append("constexpr float kB1[kHidden] = {")
    righe.append("    " + floats(b1.tolist()))
    righe.append("};")
    righe.append("")
    righe.append("constexpr float kW2[kHidden] = {")
    righe.append("    " + floats(W2.tolist()))
    righe.append("};")
    righe.append("")
    righe.append("constexpr float kB2 = %.8ff;" % b2)
    righe.append("")
    righe.append("} // namespace breath_net")
    righe.append("} // namespace bc")
    righe.append("")

    with io.open(USCITA_H, "w", encoding="utf-8") as fh:
        fh.write("\n".join(righe))

    print()
    print("  pesi esportati in : %s" % USCITA_JSON)
    print("  rete piatta (C++) : %s" % USCITA_RETE)
    print("  header C++        : %s" % USCITA_H)
    print("  dimensione        : %d numeri"
          % (len(FEATURE) * args.nascosti + args.nascosti + args.nascosti + 1))
    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())

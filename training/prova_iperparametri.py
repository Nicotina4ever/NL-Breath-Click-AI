"""Piccola ricerca onesta degli iperparametri della rete.

Non sceglie sul file di verifica (1919), che deve restare fuori: sceglie sulla
validazione leave-one-file-out dei 3 file annotati. Il fit in addestramento e'
stampato accanto, perche' un modello che non arriva a 0.5 sui PROPRI positivi
non e' pronto, per quanto bella sia la media.

USO
---
    python prova_iperparametri.py
"""

import io
import json
import os

import numpy as np
from sklearn.metrics import balanced_accuracy_score
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler

LAVORO = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\modello"
DATASET = os.path.join(LAVORO, "dataset.json")

FEATURE = [
    "durata_ms", "flat_media", "harm_media", "db_media",
    "cent_media", "cent_min", "cent_max", "zcr_media",
    "bmedia_media", "balta_media", "vicini_db", "sotto_vicini_db",
    "sopra_fondo_db", "in_pausa",
]
ORIGINI = ("verita", "reaper", "csv", "editor")
VERIFICA = "01-261015_1919.wav"


def costruisci(nascosti, alpha):
    return make_pipeline(
        StandardScaler(),
        MLPClassifier(hidden_layer_sizes=(nascosti,), activation="relu",
                      solver="lbfgs", alpha=alpha, max_iter=4000,
                      random_state=17),
    )


def matrici(dati):
    return (np.array([[d[f] for f in FEATURE] for d in dati], dtype=float),
            np.array([d["etichetta"] for d in dati], dtype=int))


def main():
    with io.open(DATASET, encoding="utf-8") as fh:
        tutti = json.load(fh)
    dati = [d for d in tutti if d.get("origine") in ORIGINI
            and d.get("file") != VERIFICA]
    X, y = matrici(dati)
    files = sorted(set(d["file"] for d in dati))
    print("eventi: %d, fiati: %d, file: %s" % (len(y), int(y.sum()), ", ".join(files)))
    print()
    print("  nasc  alpha   fit-add   media-LOFO   pieghe")
    print("  ----  -----   -------   ----------   ------------------------------")
    for nascosti in (4, 8, 16):
        for alpha in (0.01, 0.05, 0.1, 0.5):
            rete = costruisci(nascosti, alpha)
            rete.fit(X, y)
            fit = balanced_accuracy_score(y, rete.predict(X))
            pieghe = []
            for nome in files:
                addestro = [d for d in dati if d["file"] != nome]
                prova = [d for d in dati if d["file"] == nome]
                if not prova or len(set(d["etichetta"] for d in addestro)) < 2:
                    continue
                m = costruisci(nascosti, alpha)
                Xa, ya = matrici(addestro)
                Xp, yp = matrici(prova)
                m.fit(Xa, ya)
                pieghe.append(balanced_accuracy_score(yp, m.predict(Xp)))
            media = sum(pieghe) / len(pieghe) if pieghe else float("nan")
            print("  %4d  %5.2f   %7.3f   %10.3f   %s"
                  % (nascosti, alpha, fit, media,
                     "  ".join("%.3f" % p for p in pieghe)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

"""Installa un modello addestrato come profilo selezionabile.

PERCHE' SERVE
-------------
La rete compilata cambia solo ricompilando. Questo script prende la rete
prodotta da addestra_rete.py (rete.json, W1 appiattito) e crea una cartella
in models/ con manifest.txt. Da quel momento il modello compare nel menu
Modello dell'editor e nella CLI (--profile nome), senza toccare il binario.

USO
---
    python installa_modello.py --nome mio --rete ..\_lavoro\modello\rete.json
    python installa_modello.py --nome mio --rete ... --soglia 0.02 --min-ms 90
    python installa_modello.py --nome mio --rete ... --modelli <cartella>

La cartella predefinita e' build/bin/Release/models (quella che leggono
l'editor e la CLI in build). Se non esiste, usa models/ del progetto.
"""

import argparse
import json
import os
import shutil

REPO = r"K:\AI\Auto_Editing\AI_BreathClick"
MODELLI_BUILD = os.path.join(REPO, "build", "bin", "Release", "models")
MODELLI_SORGENTE = os.path.join(REPO, "models")


def cartella_predefinita():
    if os.path.isdir(MODELLI_BUILD):
        return MODELLI_BUILD
    return MODELLI_SORGENTE


def main():
    parser = argparse.ArgumentParser(
        description="Crea un profilo con la rete addestrata, selezionabile.")
    parser.add_argument("--nome", required=True)
    parser.add_argument("--rete", required=True,
                        help="rete.json prodotto da addestra_rete.py")
    parser.add_argument("--modelli", default=None)
    parser.add_argument("--descrizione", default="Rete addestrata")
    parser.add_argument("--materiale", default="grezzo")
    parser.add_argument("--soglia", type=float, default=0.02)
    parser.add_argument("--min-ms", type=int, default=90)
    parser.add_argument("--soglia-click", type=float, default=0.55)
    args = parser.parse_args()

    if not os.path.exists(args.rete):
        print("Rete non trovata: " + args.rete)
        return 2
    with open(args.rete, encoding="utf-8") as fh:
        rete = json.load(fh)
    for chiave in ("ingressi", "nascosti", "media", "deviazione", "W1", "b1", "W2", "b2"):
        if chiave not in rete:
            print("La rete non ha la chiave %r: non e' il formato di addestra_rete.py" % chiave)
            return 2

    radice = args.modelli or cartella_predefinita()
    cartella = os.path.join(radice, args.nome)
    os.makedirs(cartella, exist_ok=True)
    shutil.copyfile(args.rete, os.path.join(cartella, "rete.json"))

    manifest = []
    manifest.append("# Profilo creato da installa_modello.py")
    manifest.append("nome = " + args.nome)
    manifest.append("descrizione = " + args.descrizione)
    manifest.append("materiale = " + args.materiale)
    manifest.append("")
    manifest.append("fiati_rete = rete.json")
    manifest.append("fiati_larghi = si")
    manifest.append("fiati_soglia = " + str(args.soglia))
    manifest.append("fiati_min_ms = " + str(args.min_ms))
    manifest.append("")
    manifest.append("click_soglia = " + str(args.soglia_click))
    manifest.append("click_ripara = si")
    manifest.append("")
    with open(os.path.join(cartella, "manifest.txt"), "w", encoding="utf-8") as fh:
        fh.write("\n".join(manifest))

    print("Profilo installato in : " + cartella)
    print("  rete    : %d -> %d -> 1" % (rete["ingressi"], rete["nascosti"]))
    print("  esempi  : %s" % rete.get("esempi", "?"))
    print("  selezionalo dal menu Modello (editor) o con --profile %s (CLI)" % args.nome)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

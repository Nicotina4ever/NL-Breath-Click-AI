"""Pipeline di addestramento: dai fiati corretti a un dataset di feature.

CAMBIO DI METODO (18/10/2026)
-----------------------------
Prima questo script ricalcolava in Python le stesse 14 grandezze che il C++
calcola in uso, e le due versioni non coincidevano (vicini_db, sopra_fondo_db,
in_pausa). Usava anche ffmpeg per le pause e un glob non importato che lo
faceva fallire all'avvio.

Ora:
  1. bc_cli candidati <wav> --json <file> estrae TUTTI i candidati larghi con
     le 14 grandezze, usando le stesse funzioni dell'analisi;
  2. questo script aggiunge SOLO le etichette, da annotazioni.txt / VERITA.
Cosi' il modello vede in addestramento esattamente i numeri che vedra' in uso.

ETICHETTE
---------
  - regioni (annotazioni.txt): un candidato e' un fiato se si sovrappone a una
    regione fiato, se comincia entro 0.30 s dal suo inizio, o se contiene il
    centro della regione;
  - punti (VERITA): un candidato e' un fiato se contiene il punto (+-0.15 s) o
    se comincia entro 0.35 s dal punto. 0.35 e' largo di proposito: i punti
    sono annotati a orecchio e l'evento che comincia a 14.84 s appartiene al
    fiato segnato a 14.5 s. Con 0.25 veniva etichettato 0, cioe' il cuore del
    fiato diventava un esempio negativo.

Nei file annotati, un candidato che non corrisponde a nessuna annotazione e'
0: l'utente ha corretto le regioni, quindi cio' che resta fuori non e' un
fiato. I file senza annotazioni non entrano nell'addestramento.

USO
---
    python addestra_estrai_dataset.py
    python addestra_estrai_dataset.py --solo 01-261015_1922.wav
    python addestra_estrai_dataset.py --dry-run
"""

import argparse
import json
import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verita as V

CLI = r"K:\AI\Auto_Editing\AI_BreathClick\build\bin\Release\bc_cli.exe"
MATERIALE = V.MATERIALE
LAVORO = V.LAVORO
DATASET = os.path.join(LAVORO, "dataset.json")
CARTELLA_CANDIDATI = os.path.join(LAVORO, "candidati")


def esegui_candidati(cli, wav, uscita):
    """Esegue bc_cli candidati. Restituisce (ok, messaggio)."""
    comando = [cli, "candidati", wav, "--json", uscita]
    try:
        esito = subprocess.run(comando, capture_output=True, text=True,
                               errors="replace", timeout=600)
    except (OSError, subprocess.TimeoutExpired) as errore:
        return False, "esecuzione fallita: %s" % errore
    if esito.returncode != 0 or not os.path.exists(uscita):
        messaggio = (esito.stderr or esito.stdout or "").strip().splitlines()
        return False, "codice %d: %s" % (
            esito.returncode, messaggio[-1] if messaggio else "senza messaggio")
    return True, ""


def _sovrapposizione(a_in, a_fin, b_in, b_fin):
    return max(0.0, min(a_fin, b_fin) - max(a_in, b_in))


def etichetta_candidato(inizio, fine, verita):
    """1 se il candidato e' un fiato secondo la verita', 0 altrimenti."""
    fiati = verita.get("regioni", {}).get("fiato", [])
    for a, b in fiati:
        if _sovrapposizione(inizio, fine, a, b) > 0.0:
            return 1
        if abs(inizio - a) <= 0.30:
            return 1
        centro = (a + b) / 2.0
        if inizio - 0.10 <= centro <= fine + 0.10:
            return 1

    for t in verita.get("punti", {}).get("fiato", []):
        if inizio - 0.15 <= t <= fine + 0.15:
            return 1
        if abs(inizio - t) <= 0.35:
            return 1
    return 0


def origine_della_fonte(fonte):
    if fonte == "annotazioni":
        return "reaper"
    if fonte == "verita":
        return "verita"
    if fonte == "csv":
        return "csv"
    return "euristica"


def main():
    parser = argparse.ArgumentParser(
        description="Costruisce dataset.json dai candidati larghi della CLI.")
    parser.add_argument("--cli", default=CLI)
    parser.add_argument("--materiale", default=MATERIALE)
    parser.add_argument("--lavoro", default=LAVORO)
    parser.add_argument("--solo", default=None)
    parser.add_argument("--dry-run", action="store_true",
                        help="non scrive dataset.json, stampa solo i conteggi")
    args = parser.parse_args()

    if not os.path.exists(args.cli):
        print("CLI non trovata: " + args.cli)
        return 2

    os.makedirs(args.lavoro, exist_ok=True)
    os.makedirs(CARTELLA_CANDIDATI, exist_ok=True)

    annotazioni = V.carica_annotazioni()
    manuali = V.carica_manuali()

    nomi = ([args.solo] if args.solo
            else sorted(f for f in os.listdir(args.materiale)
                        if f.lower().endswith(".wav")))

    dataset = []
    print()
    for nome in nomi:
        verita = V.verita_per_file(nome, annotazioni, manuali)
        if verita is None:
            print("  %-26s salto (nessuna annotazione)" % nome)
            continue

        percorso = os.path.join(args.materiale, nome)
        if not os.path.exists(percorso):
            print("  %-26s salto (file assente)" % nome)
            continue

        uscita = os.path.join(CARTELLA_CANDIDATI, nome + ".json")
        ok, errore = esegui_candidati(args.cli, percorso, uscita)
        if not ok:
            print("  %-26s ERRORE: %s" % (nome, errore))
            continue

        with open(uscita, encoding="utf-8") as fh:
            dati = json.load(fh)

        origine = origine_della_fonte(verita.get("fonte"))
        positivi = 0
        for candidato in dati.get("candidati", []):
            inizio = float(candidato["inizio_s"])
            fine = float(candidato["fine_s"])
            etichetta = etichetta_candidato(inizio, fine, verita)
            positivi += etichetta

            voce = dict(candidato.get("features", {}))
            voce["file"] = nome
            voce["inizio_s"] = inizio
            voce["fine_s"] = fine
            voce["etichetta"] = etichetta
            voce["origine"] = origine
            voce["probabilita_rete"] = candidato.get("probabilita_rete")
            dataset.append(voce)

        totale = len(dati.get("candidati", []))
        print("  %-26s %4d candidati  %3d fiati  fonte=%s"
              % (nome, totale, positivi, verita.get("fonte")))

    positivi = sum(1 for d in dataset if d["etichetta"] == 1)
    print()
    print("  totale eventi  : %d" % len(dataset))
    print("  positivi       : %d" % positivi)
    print("  negativi       : %d" % (len(dataset) - positivi))

    if args.dry_run:
        print("  (dry-run: dataset.json non scritto)")
        return 0

    if os.path.exists(DATASET):
        shutil.copyfile(DATASET, DATASET + ".bak")
    with open(DATASET, "w", encoding="utf-8") as fh:
        json.dump(dataset, fh, indent=1)
    print("  salvato in     : " + DATASET)
    return 0


if __name__ == "__main__":
    sys.exit(main())

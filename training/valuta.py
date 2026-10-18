"""Valuta i rilevamenti di BreathClick contro la verita' a terra.

PERCHE' NON SI USA PIU' L'ERRORE PER CONTEGGI
---------------------------------------------
STATO_PROGETTO riportava "errore 5" come |rilevati - attesi|. Quel numero
nasconde i falsi positivi: 5 falsi positivi e 5 fiati mancati danno zero.
Qui l'errore e' miss + falsi positivi, uno a uno, con una tolleranza esplicita.

COME SI CONFRONTA
-----------------
I marcatori REAPER sono l'INIZIO del fiato. Un rilevamento e' un hit se:
  - comincia entro +-TOL secondi dal punto (onset), oppure
  - contiene il punto con margine 0.15 s.
Con le regioni annotate (annotazioni.txt) si usa la sovrapposizione.
Un rilevamento che comincia DOPO il marcatore, fra TOL e AMBIGUA secondi, e'
"ambiguo": si stampa con lo scarto, non entra nel totale. Un rilevamento che
comincia PRIMA del marcatore non e' ambiguo: e' un falso positivo.

USO
---
    python valuta.py
    python valuta.py --modi dsp,dsp1.0,rete,rete0.8 --dettagli
    python valuta.py --solo 01-261015_1919.wav
    python valuta.py --json valutazione.json
    python valuta.py --confronta baseline.json
"""

import argparse
import csv
import json
import os
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verita as V

CLI = r"K:\AI\Auto_Editing\AI_BreathClick\build\bin\Release\bc_cli.exe"
MATERIALE = V.MATERIALE

# Ogni modo e' (etichetta, argomenti extra per bc_cli analyze).
MODI = {
    "dsp":     [],
    "dsp1.0":  ["--sensitivity", "1.0"],
    "ai":      ["--ai"],
    "rete":      ["--rete"],
    "rete0.8":   ["--rete", "--sensitivity", "0.8"],
    "retelarga": ["--rete", "--proposte-larghe"],
}
MODI_PREDEFINITI = ["dsp", "dsp1.0", "rete", "rete0.8", "retelarga"]


def leggi_rilevamenti(percorso):
    """Legge il CSV di bc_cli e restituisce solo i respiri.

    Formato: tipo,inizio_s,fine_s,inizio_campioni,fine_campioni,durata_ms,...
    """
    respiri = []
    with open(percorso, newline="", encoding="utf-8-sig") as fh:
        for riga in csv.DictReader(fh):
            # Il report a schermo dice "Respiro", il CSV dice "Breath":
            # e' lo stesso enum, scritto da due funzioni diverse.
            if (riga.get("tipo") or "").strip().lower() not in ("respiro", "breath"):
                continue
            try:
                respiri.append({
                    "inizio": float(riga["inizio_s"]),
                    "fine": float(riga["fine_s"]),
                    "durata_ms": float(riga["durata_ms"]),
                })
            except (KeyError, ValueError):
                continue
    respiri.sort(key=lambda r: r["inizio"])
    return respiri


def esegui(cli, wav, modo, timeout=300):
    """Esegue bc_cli analyze --csv in una cartella temporanea.

    Restituisce (rilevamenti, errore). Non solleva: un file che il CLI non
    riesce ad analizzare deve comparire nel report, non fermare la misura.
    """
    with tempfile.TemporaryDirectory(prefix="bc_valuta_") as cartella:
        percorso_csv = os.path.join(cartella, "rilevamenti.csv")
        comando = [cli, "analyze", wav, "--csv", percorso_csv, "--quiet"] + MODI[modo]
        try:
            esito = subprocess.run(comando, capture_output=True, text=True,
                                   errors="replace", timeout=timeout)
        except (OSError, subprocess.TimeoutExpired) as errore:
            return [], "esecuzione fallita: %s" % errore
        if not os.path.exists(percorso_csv):
            messaggio = (esito.stderr or esito.stdout or "").strip().splitlines()
            return [], "nessun CSV (codice %d): %s" % (
                esito.returncode, messaggio[-1] if messaggio else "senza messaggio")
        return leggi_rilevamenti(percorso_csv), None


def _sovrapposizione(a_in, a_fin, b_in, b_fin):
    return max(0.0, min(a_fin, b_fin) - max(a_in, b_in))


def _descrivi(tempi):
    return ", ".join("%.2f" % t for t in tempi) if tempi else "-"


def valuta_file(rilevamenti, verita, tol=0.25, tol_ambigua=0.60):
    """Confronta i respiri rilevati con la verita' e restituisce il report.

    Il matching e' uno a uno: ogni rilevamento puo' spiegare al massimo un
    evento atteso, e viceversa. Altrimenti un rilevamento lungo coprirebbe
    due fiati e sembrerebbe che li ha trovati entrambi.
    """
    regioni = verita.get("regioni", {}).get("fiato", [])
    punti = verita.get("punti", {}).get("fiato", [])
    non_fiato = {
        "click": (verita.get("regioni", {}).get("click", []),
                  verita.get("punti", {}).get("click", [])),
        "rumore": (verita.get("regioni", {}).get("rumore", []),
                   verita.get("punti", {}).get("rumore", [])),
    }

    usati = set()
    trovati = []
    miss = []
    ambigui = []

    # --- regioni annotate: sovrapposizione, oppure onset vicino -------------
    for t_in, t_fin in regioni:
        migliore = None
        migliore_punteggio = None
        for indice, d in enumerate(rilevamenti):
            if indice in usati:
                continue
            sovrapposto = _sovrapposizione(d["inizio"], d["fine"], t_in, t_fin)
            scarto_onset = abs(d["inizio"] - t_in)
            if sovrapposto <= 0.0 and scarto_onset > tol:
                continue
            punteggio = (-sovrapposto, scarto_onset)
            if migliore_punteggio is None or punteggio < migliore_punteggio:
                migliore, migliore_punteggio = indice, punteggio
        if migliore is None:
            miss.append(t_in)
        else:
            usati.add(migliore)
            trovati.append({"atteso": t_in, "rilevato": rilevamenti[migliore]["inizio"]})

    # --- punti (marcatori): l'onset del rilevamento e' il confronto ---------
    for t in punti:
        migliore = None
        migliore_punteggio = None
        for indice, d in enumerate(rilevamenti):
            if indice in usati:
                continue
            contiene = d["inizio"] - 0.15 <= t <= d["fine"] + 0.15
            scarto = abs(d["inizio"] - t)
            if not contiene and scarto > tol:
                continue
            punteggio = (0 if contiene else 1, scarto)
            if migliore_punteggio is None or punteggio < migliore_punteggio:
                migliore, migliore_punteggio = indice, punteggio
        if migliore is not None:
            usati.add(migliore)
            trovati.append({"atteso": t, "rilevato": rilevamenti[migliore]["inizio"]})
            continue

        # Nessun hit certo: il rilevamento comincia dopo il punto? Allora puo'
        # essere lo stesso fiato con l'onset sbagliato. Prima no: quello e' un
        # falso positivo.
        migliore = None
        migliore_scarto = None
        for indice, d in enumerate(rilevamenti):
            if indice in usati:
                continue
            scarto = d["inizio"] - t
            if 0.0 <= scarto <= tol_ambigua and (migliore_scarto is None or scarto < migliore_scarto):
                migliore, migliore_scarto = indice, scarto
        if migliore is None:
            miss.append(t)
        else:
            usati.add(migliore)
            ambigui.append({"atteso": t, "rilevato": rilevamenti[migliore]["inizio"],
                            "scarto": migliore_scarto})

    # --- falsi positivi ------------------------------------------------------
    falsi = []
    for indice, d in enumerate(rilevamenti):
        if indice in usati:
            continue
        causa = "parlato"
        for tipo, (regioni_non, punti_non) in non_fiato.items():
            colpito = any(_sovrapposizione(d["inizio"], d["fine"], a, b) > 0.0
                          or abs(d["inizio"] - a) <= 0.15
                          for a, b in regioni_non)
            if not colpito:
                colpito = any(d["inizio"] - 0.15 <= t <= d["fine"] + 0.15 for t in punti_non)
            if colpito:
                causa = tipo
                break
        falsi.append({"inizio": d["inizio"], "fine": d["fine"], "causa": causa})

    attesi = len(regioni) + len(punti)
    errore = len(miss) + len(falsi)
    return {
        "attesi": attesi,
        "rilevati": len(rilevamenti),
        "trovati": len(trovati),
        "miss": len(miss),
        "ambigui": len(ambigui),
        "fp": len(falsi),
        "errore": errore,
        "errore_conteggi": abs(len(rilevamenti) - attesi),
        "dettagli": {
            "miss": miss,
            "ambigui": ambigui,
            "fp": falsi,
            "trovati": trovati,
        },
    }


def stampa_report(risultati, modi, dettagli=False):
    intestazione = ("%-24s %-8s %6s %8s %7s %5s %6s %4s %7s %9s"
                    % ("file", "modo", "attesi", "rilevati", "trovati",
                       "miss", "ambig", "FP", "errore", "conteggi"))
    print(intestazione)
    print("-" * len(intestazione))
    for modo in modi:
        for nome, report in risultati.get(modo, {}).get("file", {}).items():
            print("%-24s %-8s %6d %8d %7d %5d %6d %4d %7d %9d"
                  % (nome[:24], modo, report["attesi"], report["rilevati"],
                     report["trovati"], report["miss"], report["ambigui"],
                     report["fp"], report["errore"], report["errore_conteggi"]))
            if dettagli:
                d = report["dettagli"]
                if d["miss"]:
                    print("    mancano : " + _descrivi(d["miss"]))
                if d["fp"]:
                    print("    in piu' : " + ", ".join(
                        "%.2f (%s)" % (f["inizio"], f["causa"]) for f in d["fp"]))
                if d["ambigui"]:
                    print("    ambigui : " + ", ".join(
                        "%.2f contro %.2f (%.2f s)" % (a["atteso"], a["rilevato"], a["scarto"])
                        for a in d["ambigui"]))
        totali = risultati.get(modo, {}).get("totali")
        if totali:
            print("%-24s %-8s %6d %8d %7d %5d %6d %4d %7d %9d"
                  % ("TOTALE", modo, totali["attesi"], totali["rilevati"],
                     totali["trovati"], totali["miss"], totali["ambigui"],
                     totali["fp"], totali["errore"], totali["errore_conteggi"]))
        print()


def somma_totali(per_file):
    totali = {"attesi": 0, "rilevati": 0, "trovati": 0, "miss": 0,
              "ambigui": 0, "fp": 0, "errore": 0, "errore_conteggi": 0}
    for report in per_file.values():
        for chiave in totali:
            totali[chiave] += report[chiave]
    return totali


def main():
    parser = argparse.ArgumentParser(description="Valuta BreathClick contro la verita' a terra.")
    parser.add_argument("--cli", default=CLI)
    parser.add_argument("--materiale", default=MATERIALE)
    parser.add_argument("--modi", default=",".join(MODI_PREDEFINITI),
                        help="modi separati da virgola: " + ", ".join(MODI))
    parser.add_argument("--solo", default=None, help="un solo file wav")
    parser.add_argument("--tolleranza", type=float, default=0.25)
    parser.add_argument("--ambigua", type=float, default=0.60)
    parser.add_argument("--json", default=None, help="scrive il report in JSON")
    parser.add_argument("--confronta", default=None,
                        help="JSON di baseline: esce con 1 se un modo peggiora")
    parser.add_argument("--dettagli", action="store_true")
    args = parser.parse_args()

    modi = [m.strip() for m in args.modi.split(",") if m.strip()]
    sconosciuti = [m for m in modi if m not in MODI]
    if sconosciuti:
        print("Modo sconosciuto: " + ", ".join(sconosciuti))
        return 2
    if not os.path.exists(args.cli):
        print("CLI non trovata: " + args.cli)
        return 2

    annotazioni = V.carica_annotazioni()
    manuali = V.carica_manuali()
    nomi = [args.solo] if args.solo else V.tutti_i_file_annotati()
    if args.solo and not os.path.exists(os.path.join(args.materiale, args.solo)):
        print("File non trovato: " + os.path.join(args.materiale, args.solo))
        return 2

    risultati = {}
    for modo in modi:
        risultati[modo] = {"file": {}, "totali": None}
        for nome in nomi:
            percorso = os.path.join(args.materiale, nome)
            if not os.path.exists(percorso):
                continue
            verita = V.verita_per_file(nome, annotazioni, manuali)
            if verita is None:
                continue
            rilevamenti, errore = esegui(args.cli, percorso, modo)
            if errore:
                print("  %-22s %-8s ERRORE: %s" % (nome, modo, errore))
                continue
            risultati[modo]["file"][nome] = valuta_file(
                rilevamenti, verita, args.tolleranza, args.ambigua)
        if risultati[modo]["file"]:
            risultati[modo]["totali"] = somma_totali(risultati[modo]["file"])

    stampa_report(risultati, modi, args.dettagli)

    uscita = {
        "generato": time.strftime("%Y-%m-%d %H:%M:%S"),
        "cli": args.cli,
        "tolleranza": args.tolleranza,
        "ambigua": args.ambigua,
        "modi": modi,
        "risultati": risultati,
    }
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(uscita, fh, indent=1, ensure_ascii=False)
        print("Report scritto in " + args.json)

    if args.confronta:
        with open(args.confronta, encoding="utf-8") as fh:
            baseline = json.load(fh)
        peggiorati = []
        for modo in modi:
            vecchio = (baseline.get("risultati", {}).get(modo, {})
                       .get("totali"))
            nuovo = risultati.get(modo, {}).get("totali")
            if vecchio and nuovo and nuovo["errore"] > vecchio["errore"]:
                peggiorati.append("%s: %d -> %d" % (modo, vecchio["errore"], nuovo["errore"]))
        if peggiorati:
            print("PEGGIORATO rispetto alla baseline:")
            for riga in peggiorati:
                print("  " + riga)
            return 1
        print("Nessun peggioramento rispetto alla baseline.")

    return 0


if __name__ == "__main__":
    sys.exit(main())

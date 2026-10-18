"""Verita' a terra di BreathClick: un solo posto da cui leggerla.

Fonti, in ordine di priorita' per file:
  1. annotazioni.txt      regioni esportate dal pannello REAPER (inizio/fine)
  2. analisi a mano/*.csv marcatori esportati da REAPER (solo il punto)
  3. VERITA               punti annotati a orecchio, scritti qui (1919)

I marcatori REAPER sono l'INIZIO del fiato, non il centro: il confronto con i
rilevamenti va fatto sugli onset (vedi valuta.py).

Perche' un modulo a parte: lo usano sia il valutatore sia
addestra_estrai_dataset.py. Se la verita' sta in un posto solo, non puo'
divergere fra chi addestra e chi misura.
"""

import csv
import json
import os

MATERIALE = r"K:\AI\Auto_Editing\materiale_flat"
LAVORO = r"K:\AI\Auto_Editing\AI_Fiati\_lavoro\modello"
ANNOTAZIONI = os.path.join(LAVORO, "annotazioni.txt")
CARTELLA_MANUALI = os.path.join(MATERIALE, "analisi a mano")

# 1919 e' l'unico file con la verita' scritta a mano e non ancora esportata
# come regioni. Restano punti: valuta.py li tratta come onset.
# Quando verra' riannotata come regioni, questa voce sparira'.
VERITA = {
    "01-261015_1919.wav": {
        "fiati": [7.0, 14.5, 17.0],
        "rumore": [10.1],
        "click": [19.4],
    },
}


def normalizza_tipo(nome):
    """'fiato piccolo' -> fiato, 'silenzio e click' -> click, ..."""
    n = (nome or "").strip().lower()
    if "fiato" in n or "respiro" in n:
        return "fiato"
    if "click" in n:
        return "click"
    if "rumore" in n or "silenzio" in n:
        return "rumore"
    return "altro"


def carica_annotazioni(percorso=ANNOTAZIONI):
    """Regioni: {file: {'fiato': [(inizio, fine)], 'click': [...], 'rumore': [...]}}.

    Formato del pannello: una riga per evento, campi separati da TAB.
        nome_file <TAB> tipo <TAB> inizio_s <TAB> fine_s
    """
    per_file = {}
    if not os.path.exists(percorso):
        return per_file
    with open(percorso, encoding="utf-8") as fh:
        for riga in fh:
            riga = riga.strip()
            if not riga or riga.startswith("#"):
                continue
            campi = riga.split("\t")
            if len(campi) != 4:
                continue
            nome, tipo, inizio, fine = campi
            try:
                inizio = float(inizio)
                fine = float(fine)
            except ValueError:
                continue
            voce = per_file.setdefault(nome, {"fiato": [], "click": [], "rumore": []})
            voce.setdefault(normalizza_tipo(tipo), []).append((inizio, fine))
    return per_file


def _tempo(testo):
    """'0:00:06.268' oppure '6.268' -> secondi. None se non e' un tempo."""
    try:
        parti = str(testo).strip().split(":")
        if len(parti) == 3:
            return int(parti[0]) * 3600 + int(parti[1]) * 60 + float(parti[2])
        if len(parti) == 2:
            return int(parti[0]) * 60 + float(parti[1])
        return float(parti[0])
    except (ValueError, IndexError):
        return None


def carica_manuali(cartella=CARTELLA_MANUALI):
    """Marcatori CSV esportati da REAPER: {wav: {'fiato': [punti], ...}}."""
    per_file = {}
    if not os.path.isdir(cartella):
        return per_file
    for nome_csv in sorted(os.listdir(cartella)):
        if not nome_csv.lower().endswith(".csv"):
            continue
        nome_wav = nome_csv[:-4] + ".wav"
        voce = per_file.setdefault(nome_wav, {})
        with open(os.path.join(cartella, nome_csv), newline="",
                  encoding="utf-8-sig") as fh:
            for riga in csv.reader(fh):
                if len(riga) < 3:
                    continue
                tipo = normalizza_tipo(riga[1])
                t = _tempo(riga[2])
                if t is not None and tipo != "altro":
                    voce.setdefault(tipo, []).append(t)
    return per_file


def carica_correzioni_editor(cartelle=None):
    """Correzioni esportate dall'editor standalone (*.dataset.json).

    Formato (uno per file audio):
        {"file": "take.wav", "correzioni": [
            {"tipo": "respiro", "positivo": true,  "inizio_s": ..., "fine_s": ...},
            {"tipo": "respiro", "positivo": false, ...}]}

    Sono l'unico modo per far arrivare al dataset cio' che l'utente ha
    corretto nell'editor: aggiunta di una regione = positivo, cancellazione =
    negativo. Si cercano accanto ai wav (l'editor le scrive li') e nella
    cartella di lavoro.
    """
    if cartelle is None:
        cartelle = [MATERIALE, LAVORO]
    per_file = {}
    for cartella in cartelle:
        if not os.path.isdir(cartella):
            continue
        for nome_file in sorted(os.listdir(cartella)):
            if not nome_file.lower().endswith(".dataset.json"):
                continue
            percorso = os.path.join(cartella, nome_file)
            try:
                with open(percorso, encoding="utf-8") as fh:
                    dati = json.load(fh)
            except (OSError, ValueError):
                continue

            nome_wav = os.path.basename(str(dati.get("file", "")))
            if not nome_wav.lower().endswith(".wav"):
                nome_wav = os.path.basename(nome_file[:-len(".dataset.json")])
                if not nome_wav.lower().endswith(".wav"):
                    nome_wav += ".wav"

            voci = per_file.setdefault(nome_wav, [])
            for correzione in dati.get("correzioni", []):
                try:
                    inizio = float(correzione.get("inizio_s", 0.0))
                    fine = float(correzione.get("fine_s", 0.0))
                except (TypeError, ValueError):
                    continue
                tipo = normalizza_tipo(correzione.get("tipo", ""))
                if tipo == "altro" or fine <= inizio:
                    continue
                voci.append({
                    "tipo": tipo,
                    "positivo": bool(correzione.get("positivo", False)),
                    "inizio": inizio,
                    "fine": fine,
                    "file": percorso,
                })
    return per_file


def verita_per_file(nome, annotazioni=None, manuali=None, correzioni=None):
    """Verita' di un file: {'regioni': {...}, 'punti': {...}, 'fonte': str}.

    Regioni e punti non si mescolano: se per il file esistono le regioni,
    quelle sono la verita' e i punti si ignorano. Mescolarli conterebbe due
    volte lo stesso fiato.

    Restituisce None se il file non e' annotato: in quel caso non si misura.
    """
    if annotazioni is None:
        annotazioni = carica_annotazioni()
    if manuali is None:
        manuali = carica_manuali()
    if correzioni is None:
        correzioni = carica_correzioni_editor()

    voci = correzioni.get(nome, [])

    if nome in annotazioni:
        return {"regioni": annotazioni[nome], "punti": {},
                "correzioni": voci, "fonte": "annotazioni"}
    if nome in manuali:
        return {"regioni": {}, "punti": manuali[nome],
                "correzioni": voci, "fonte": "csv"}
    if nome in VERITA:
        v = VERITA[nome]
        return {
            "regioni": {},
            "punti": {
                "fiato": list(v.get("fiati", [])),
                "rumore": list(v.get("rumore", [])),
                "click": list(v.get("click", [])),
            },
            "correzioni": voci,
            "fonte": "verita",
        }
    if voci:
        # Solo correzioni dell'editor: gli eventi non corretti sono UNKNOWN,
        # non negativi. Il builder li salta.
        return {"regioni": {}, "punti": {}, "correzioni": voci, "fonte": "editor"}
    return None


def tutti_i_file_annotati():
    """Nomi dei wav per cui esiste almeno una verita' (regioni, csv o VERITA)."""
    nomi = set(carica_annotazioni())
    nomi |= set(carica_manuali())
    nomi |= set(VERITA)
    return sorted(nomi)

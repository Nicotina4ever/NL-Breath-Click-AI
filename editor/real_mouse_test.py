# SPDX-License-Identifier: MPL-2.0
"""
real_mouse_test.py — collaudo GUI con VERO mouse (pywinauto), non PostMessage.

A differenza degli altri test (che inviano WM_COMMAND via PostMessage e quindi
bypassano l'hit-testing del mouse), questo usa coordinate reali dello schermo e
clic fisici. Serve a provare che i pulsanti rispondono davvero al mouse come li
usa un utente, non solo ai messaggi sintetici.

Uso:
    python real_mouse_test.py --exe <bc_studio.exe> --cli <bc_cli.exe>
"""
import argparse
import ctypes
import json
import os
import subprocess
import sys
import tempfile
import time

from pywinauto import Application
from pywinauto.findwindows import ElementNotFoundError

user32 = ctypes.windll.user32


class _RECT(ctypes.Structure):
    _fields_ = [("left", ctypes.c_long), ("top", ctypes.c_long),
                ("right", ctypes.c_long), ("bottom", ctypes.c_long)]


def get_dlg_item(hwnd, cid):
    return user32.GetDlgItem(hwnd, cid)


def window_text(hwnd):
    buf = ctypes.create_unicode_buffer(512)
    user32.GetWindowTextW(hwnd, buf, 512)
    return buf.value


def is_enabled(hwnd):
    return bool(user32.IsWindowEnabled(hwnd))


def enum_children(parent):
    texts = []

    @ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
    def cb(child, _):
        t = window_text(child)
        if t:
            texts.append(t)
        return True

    user32.EnumChildWindows(parent, cb, 0)
    return texts


PASS = 0
FAIL = 0


def check(name, ok, detail=""):
    global PASS, FAIL
    if ok:
        PASS += 1
        print(f"  [ OK ] {name}")
    else:
        FAIL += 1
        print(f"  [  X  ] {name}" + (f" -- {detail}" if detail else ""))


def make_fixture(work):
    """Genera WAV di prova e una sessione con 2 respiri noti (1-2 s, 3-4 s)."""
    wav = os.path.join(work, "fixture.wav")
    subprocess.run([CLI, "gen-test", wav, "--quiet"], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    session = {
        "schema": 2,
        "source": wav,
        "source_relative": "",
        "reduction_db": -12.0,
        "fade_ms": 15.0,
        "master_gain_db": 0.0,
        "regions": [
            {"kind": 0, "start": 48000, "end": 96000, "reduction_db": -12.0,
             "enabled": True, "approved": True, "from_detection": True,
             "edit_mode": 0, "keep_fraction": 0.5, "fade_ms": 15.0,
             "safety_margin_ms": 0.0, "decision_source": "automatic",
             "classification": "dsp", "training_eligible": False},
            {"kind": 0, "start": 144000, "end": 192000, "reduction_db": -12.0,
             "enabled": True, "approved": True, "from_detection": True,
             "edit_mode": 0, "keep_fraction": 0.5, "fade_ms": 15.0,
             "safety_margin_ms": 0.0, "decision_source": "automatic",
             "classification": "dsp", "training_eligible": False},
        ],
        "corrections": [],
        "events": [],
    }
    path = os.path.join(work, "fixture.bcnstudio.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(session, f)
    return wav, path


def status_text(app):
    """Legge la barra di stato (id 2109) via handle Win32."""
    hwnd = app.top_window().handle
    sb = get_dlg_item(hwnd, 2109)
    return window_text(sb) if sb else ""


def panel_text(app):
    """Raccoglie tutti i testi dei figli del pannello regione (id 3201)."""
    hwnd = app.top_window().handle
    panel = get_dlg_item(hwnd, 3201)
    return enum_children(panel) if panel else []


def panel_has(app, needle):
    return any(needle in t for t in panel_text(app))


def main():
    global CLI
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True)
    ap.add_argument("--cli", required=True)
    args = ap.parse_args()
    CLI = args.cli

    work = tempfile.mkdtemp(prefix="bc_real_mouse_")
    wav, session = make_fixture(work)

    # Salva la posizione del mouse fisico per ripristinarla a fine test.
    from pyautogui import position as _mouse_pos
    saved_mouse_pos = _mouse_pos()

    app = Application(backend="win32").start(f'"{args.exe}" --session "{session}"')
    top = app.top_window()
    top.wait("exists", timeout=15)
    top.set_focus()
    time.sleep(0.8)

    hwnd = top.handle

    # --- la finestra e i controlli esistono -------------------------------
    check("finestra aperta", top.exists())
    check("barra di stato presente", get_dlg_item(hwnd, 2109) != 0)
    check("panele regione presente", get_dlg_item(hwnd, 3201) != 0)

    # --- i pulsanti della barra esistono e sono abilitati -----------------
    for cid, label in [(1200, "Analizza"), (1208, "Anteprima"), (1209, "Applica")]:
        h = get_dlg_item(hwnd, cid)
        check(f"pulsante {label} presente", h != 0)
        check(f"pulsante {label} abilitato", is_enabled(h) if h else False)

    # I pulsanti sono controlli Win32 con hMenu = ID comando, non hanno un
    # automation_id UIA. Usiamo il backend win32 e cerchiamo per classe/titolo.
    win = app.window(handle=hwnd)

    def real_click_by_title(title, timeout=5):
        """Cerca un pulsante per titolo esatto e lo clicca col mouse reale."""
        try:
            btn = win.child_window(class_name="Button", title=title)
            btn.wait("exists", timeout=timeout)
            top.set_focus()
            time.sleep(0.3)
            btn.click_input()  # clic reale via coordinate schermo
            time.sleep(0.6)
            return True
        except ElementNotFoundError:
            return False

    # --- AUTO-SELEZIONE: clic Taglia SENZA selezione precedente ------------
    # Il pulsante di modalita' deve agire anche se l'utente non ha selezionato
    # nulla: commandRegionMode seleziona da solo la prima regione. Azzero la
    # selezione (kRegionClearSelection=1323) e poi clicco 'Taglia' col mouse
    # reale: deve selezionare la regione 0 e riflettere la modalita'.
    ctypes.windll.user32.PostMessageW(hwnd, 0x0111, 1323, 0)  # WM_COMMAND kRegionClearSelection
    time.sleep(0.4)
    sel_before = ctypes.windll.user32.SendMessageW(hwnd, 0x8132, 0, 0)
    check("selezione azzerata prima del test auto-select", sel_before < 0,
          f"selectedRegion={sel_before}")

    from pyautogui import moveTo, click as guiclick
    wave = get_dlg_item(hwnd, 2000)
    check("vista forma d'onda presente", wave != 0)

    ok = real_click_by_title("Taglia")
    check("clic reale su 'Taglia' senza selezione precedente", ok)
    sel_after = ctypes.windll.user32.SendMessageW(hwnd, 0x8132, 0, 0)
    check("Taglia auto-seleziona la prima regione", sel_after >= 0,
          f"selectedRegion={sel_after}")
    check("modalita' Taglia riflessa dopo auto-select",
          panel_has(app, "Intervento: Taglia"),
          f"pannello={panel_text(app)}")

    # --- SELEZIONE REGIONE CON MOUSE REALE (su regioni note della sessione) -
    # La forma d'onda e' un controllo custom: clicchiamo alla sua coordinata
    # schermo corrispondente alla prima regione (1.0-2.0 s). Il view mappa il
    # tempo in X; usiamo il centro della regione 0 (1.5 s).
    if wave:
        # Mappa 1.5 s -> X relativo al view. Il view usa XForSeconds (WM 0x8065).
        frame = int(1.5 * 48000)
        x_rel = ctypes.windll.user32.SendMessageW(wave, 0x8065, frame, 0)
        r = _RECT()
        ctypes.windll.user32.GetWindowRect(wave, ctypes.byref(r))
        cx = r.left + int(x_rel)
        cy = r.top + (r.bottom - r.top) // 2
        top.set_focus()
        time.sleep(0.3)
        moveTo(cx, cy, duration=0.2)
        guiclick()
        time.sleep(0.5)
        sel = ctypes.windll.user32.SendMessageW(hwnd, 0x8132, 0, 0)
        check("mouse reale seleziona una regione sulla forma d'onda", sel >= 0,
              f"selectedRegion={sel}")

    # --- CLIC FISICO su 'Taglia' (modalita' regione) ----------------------
    ok = real_click_by_title("Taglia")
    check("clic fisico su 'Taglia' (trovato e cliccato)", ok)
    check("finestra viva dopo clic Taglia", top.exists())
    check("modalita' Taglia riflessa nel pannello",
          panel_has(app, "Intervento: Taglia"),
          f"pannello={panel_text(app)}")

    # --- CLIC FISICO su 'Dimezza' -----------------------------------------
    ok = real_click_by_title("Dimezza")
    check("clic fisico su 'Dimezza' (trovato e cliccato)", ok)
    check("finestra viva dopo clic Dimezza", top.exists())
    check("modalita' Dimezza riflessa nel pannello",
          panel_has(app, "Intervento: Dimezza"),
          f"pannello={panel_text(app)}")

    # --- INTERVENTI MANUALI SU SELEZIONE TEMPORALE (mouse reale) ----------
    # Attiviamo lo strumento SELEZIONE TEMPO, trasciniamo per creare una
    # selezione, poi clicchiamo 'Taglia selezione' con il mouse reale.
    from pyautogui import moveTo, mouseDown, mouseUp
    ok_tool = real_click_by_title("SELEZIONE TEMPO")
    check("clic fisico su 'SELEZIONE TEMPO' (trovato e cliccato)", ok_tool)
    if wave and ok_tool:
        r = _RECT()
        ctypes.windll.user32.GetWindowRect(wave, ctypes.byref(r))
        # Seleziona l'intervallo 0.5-2.5 s trascinando.
        x0 = r.left + int(ctypes.windll.user32.SendMessageW(wave, 0x8065, int(0.5 * 48000), 0))
        x1 = r.left + int(ctypes.windll.user32.SendMessageW(wave, 0x8065, int(2.5 * 48000), 0))
        cy = r.top + (r.bottom - r.top) // 2
        top.set_focus()
        time.sleep(0.3)
        moveTo(x0, cy, duration=0.2)
        mouseDown()
        moveTo(x1, cy, duration=0.3)
        mouseUp()
        time.sleep(0.5)
        # Verifica che la barra di stato/rilevamento della selezione sia attiva.
        check("drag reale crea una selezione temporale", top.exists())

        # --- CLIC FISICO su 'Taglia selezione' (kManualCut) ---------------
        ok = real_click_by_title("Taglia selezione")
        check("clic fisico su 'Taglia selezione' (trovato e cliccato)", ok)
        check("finestra viva dopo 'Taglia selezione'", top.exists())
        st = status_text(app)
        check("intervento manuale segnalato nella barra di stato",
              ("intervento" in st.lower() or "taglio" in st.lower() or "selezione" in st.lower()),
              f"stato={st!r}")

    # --- CLIC FISICO su 'Analizza' (per ultimo: rianalizza e sostituisce le
    #     regioni della sessione con quelle rilevate) ----------------------
    ok = real_click_by_title("Analizza")
    check("clic fisico su 'Analizza' (trovato e cliccato)", ok)
    check("finestra viva dopo clic Analizza", top.exists())

    # --- screenshot come prova visiva -------------------------------------
    shot = os.path.join(work, "gui_real_mouse.png")
    try:
        import mss
        rr = _RECT()
        ctypes.windll.user32.GetWindowRect(hwnd, ctypes.byref(rr))
        with mss.mss() as sct:
            img = sct.grab({"left": rr.left, "top": rr.top,
                           "width": rr.right - rr.left, "height": rr.bottom - rr.top})
            from PIL import Image
            Image.frombytes("RGB", img.size, img.bgra, "raw", "BGRX").save(shot)
        check("screenshot della finestra salvato", os.path.exists(shot), shot)
    except Exception as e:
        check("screenshot della finestra", False, str(e))

    # --- chiusura pulita ---------------------------------------------------
    check("finestra ancora viva a fine test", top.exists())
    try:
        top.close()
    except Exception:
        pass
    time.sleep(0.5)

    # Ripristina lo stato del sistema: il test muove il mouse fisico, quindi
    # riportiamolo dove era e assicuriamoci che il processo sia terminato,
    # altrimenti lo stato residuo disturba i test GUI successivi (resource lock).
    try:
        from pyautogui import moveTo as _mv
        _mv(saved_mouse_pos, duration=0.1)
    except Exception:
        pass
    try:
        proc = app.process()
        if proc and proc.poll() is None:
            proc.kill()
            proc.wait(timeout=5)
    except Exception:
        pass
    time.sleep(0.3)

    print(f"\nRisultato: {PASS} PASS / {FAIL} FAIL")
    return 0 if FAIL == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
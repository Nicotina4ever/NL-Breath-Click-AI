"""Test automatici P1: mock REAPER + moduli Lua.

Esegue scenari A-G senza aprire REAPER. I test in REAPER sono separati
(reaper_next/tests/P1_REAPER_TEST.lua) e non vengono dichiarati qui.
"""

import os
import sys
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import lupa
from lupa.lua54 import LuaRuntime

from mock_reaper import MockReaper, Project, Take

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CORE = os.path.join(ROOT, "bcnext_core.lua").replace("\\", "/")
ENV = os.path.join(ROOT, "bcnext_envelope.lua").replace("\\", "/")
EDIT = os.path.join(ROOT, "bcnext_edit.lua").replace("\\", "/")


class Harness:
    def __init__(self):
        self.runtime = LuaRuntime(unpack_returned_tuples=True)
        self.mock = MockReaper()
        self.runtime.globals()["reaper"] = self.mock

    def reset(self):
        self.mock = MockReaper()
        self.runtime.globals()["reaper"] = self.mock
        return self.mock

    def run(self, code):
        self.runtime.execute(code)

    def prelude(self):
        return (
            "local B = dofile([[%s]])\n"
            "local E = dofile([[%s]])\n"
            "local M = dofile([[%s]])\n"
            "local C = B.config\n"
            "local function quasi(a,b,tol) return math.abs(a-b) <= (tol or 0.001) end\n"
            "local function db(x) return 20.0 * math.log(x, 10) end\n"
        ) % (CORE, ENV, EDIT)


def crea_base(mock, n_item=1):
    tr = mock.project.add_track("VO")
    item = mock.project.add_item(tr, "a.wav", 0.0, 10.0)
    mock.project.selected_items = [item]
    return tr, item


def test_a(h):
    mock = h.reset()
    tr, item = crea_base(mock)
    for a, b in [(2.0, 2.2), (4.0, 4.3), (6.0, 6.1)]:
        mock.project.add_region(a, b, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        assert(#items == 1, "target")
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        assert(#ev == 3, "eventi " .. #ev)
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(piano.da_applicare == 3, "da applicare " .. piano.da_applicare)
        local n, err = M.applica(piano)
        assert(n == 3, tostring(err))
        local take = reaper.GetMediaItemTake(items[1], 0)
        local env = reaper.GetTakeEnvelopeByName(take, "Volume")
        assert(env ~= nil, "take envelope assente")
        local v = E.valore_attuale(env, 2.1)
        assert(quasi(db(v), -12.0, 0.05), "centro " .. db(v))
        assert(quasi(E.valore_attuale(env, 1.985), 1.0), "pre")
        assert(quasi(E.valore_attuale(env, 2.215), 1.0), "post")
        local piano2 = assert(M.pianifica({s}, B.eventi_da_regioni({s}), -12.0, 0.015, "take"))
        assert(piano2.da_applicare == 0, "doppia applicazione")
        assert(#piano2.saltati == 3, "saltati " .. #piano2.saltati)
        local ok = M.annulla()
        assert(ok, "undo")
        assert(reaper.GetTakeEnvelopeByName(take, "Volume") == nil, "envelope dopo undo")
    """)
    return "A: 3 respiri, -12 dB, fade 15 ms, idempotenza e undo"


def test_b(h):
    mock = h.reset()
    tr = mock.project.add_track("VO")
    items = []
    for i in range(10):
        it = mock.project.add_item(tr, "spot%02d.wav" % i, i * 3.0, 2.5)
        items.append(it)
        mock.project.add_region(i * 3.0 + 1.0, i * 3.0 + 1.2, "BCN: fiato")
    mock.project.selected_items = items
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        assert(#items == 10, "10 item")
        local snaps = {}
        for _, it in ipairs(items) do snaps[#snaps+1] = assert(B.snapshot(it)) end
        local ev = assert(B.eventi_da_regioni(snaps))
        assert(#ev == 10, "10 eventi")
        local piano = assert(M.pianifica(snaps, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 10, tostring(err))
        for i, it in ipairs(items) do
            local take = reaper.GetMediaItemTake(it, 0)
            local env = reaper.GetTakeEnvelopeByName(take, "Volume")
            assert(env, "envelope " .. i)
            local centro = (i - 1) * 3.0 + 1.1
            assert(quasi(db(E.valore_attuale(env, centro - it.pos)), -12.0, 0.05), "db " .. i)
        end
    """)
    return "B: 10 spot, applicazione selettiva"


def test_c(h):
    mock = h.reset()
    tr1 = mock.project.add_track("VO")
    tr2 = mock.project.add_track("BGM")
    a = mock.project.add_item(tr1, "vo.wav", 0.0, 10.0)
    b = mock.project.add_item(tr2, "bgm.wav", 0.0, 10.0)
    mock.project.selected_items = [a]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
    """)
    assert tr2.envelope is None, "seconda traccia modificata"
    assert b.take.envelope is None, "take della seconda traccia modificata"
    return "C: due tracce sovrapposte, seconda intatta"


def test_d(h):
    mock = h.reset()
    tr, item = crea_base(mock)
    take = item.take
    from mock_reaper import Envelope
    take.envelope = Envelope(take, "take")
    take.envelope.points = [[0.0, 1.0, 0, 0.0, False],
                            [1.0, 0.5, 0, 0.0, False],
                            [8.0, 1.0, 0, 0.0, False]]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],0), "Volume")
        assert(quasi(E.valore_attuale(env, 2.1), 0.578571 * 10^(-12/20), 0.01), "curva originale persa")
        assert(quasi(E.valore_attuale(env, 1.0), 0.5, 0.01), "punto utente alterato")
        assert(quasi(E.valore_attuale(env, 8.0), 1.0, 0.001), "punto finale alterato")
    """)
    # punto dentro l'intervallo -> rifiuto
    mock = h.reset()
    tr, item = crea_base(mock)
    take = item.take
    take.envelope = Envelope(take, "take")
    take.envelope.points = [[0.0, 1.0, 0, 0.0, False],
                            [2.1, 0.7, 0, 0.0, False]]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    try:
        h.run(h.prelude() + r"""
            local items = B.item_bersaglio()
            local s = assert(B.snapshot(items[1]))
            local ev = assert(B.eventi_da_regioni({s}))
            local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
            assert(piano == nil and tostring(err):find("automazione"), tostring(err))
        """)
    except Exception as e:
        raise AssertionError("D rifiuto: %s" % e)
    return "D: automazione preesistente preservata; punto interno rifiutato"


def test_e(h):
    mock = h.reset()
    tr, item = crea_base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(4.0, 4.2, "BCN: fiato")
    mock.project.add_region(6.0, 6.2, "BCN: fiato")
    # Correzione: sposta il primo, cancella il secondo, aggiungi il quarto.
    mock.project.regions[0]["start"] = 2.1
    mock.project.regions[0]["end"] = 2.4
    del mock.project.regions[1]
    mock.project.add_region(8.0, 8.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        assert(#ev == 3, "eventi corretti")
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.010, "take"))
        local n, err = M.applica(piano)
        assert(n == 3, tostring(err))
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],0), "Volume")
        assert(quasi(db(E.valore_attuale(env, 2.25)), -12.0, 0.05), "bordo spostato")
        assert(quasi(E.valore_attuale(env, 4.1), 1.0, 0.001), "regione cancellata applicata")
        assert(quasi(db(E.valore_attuale(env, 8.1)), -12.0, 0.05), "regione aggiunta")
    """)
    return "E: correzioni manuali rispettate"


def test_f(h):
    mock = h.reset()
    tr, item = crea_base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(4.0, 4.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 2, tostring(err))
        local piano2 = assert(M.pianifica({s}, B.eventi_da_regioni({s}), -12.0, 0.015, "take"))
        assert(piano2.da_applicare == 0, "secondo clic")
        assert(M.annulla(), "undo")
    """)
    # Errore durante la creazione del secondo take envelope: il primo deve
    # essere ripristinato.
    mock = h.reset()
    tr, item = crea_base(mock)
    item2 = mock.project.add_item(tr, "b.wav", 12.0, 5.0)
    mock.project.selected_items = [item, item2]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(13.0, 13.2, "BCN: fiato")
    mock.fail_take_envelope_at = 2
    try:
        h.run(h.prelude() + r"""
            local items = B.item_bersaglio()
            local snaps = {}
            for _, it in ipairs(items) do snaps[#snaps+1] = assert(B.snapshot(it)) end
            local ev = assert(B.eventi_da_regioni(snaps))
            local piano = assert(M.pianifica(snaps, ev, -12.0, 0.015, "take"))
            local n, err = M.applica(piano)
            assert(n == 0 and tostring(err):find("annullata"), tostring(err))
        """)
    except Exception as e:
        raise AssertionError("F errore: %s" % e)
    assert item.take.envelope is None, "rollback primo item fallito"
    assert item2.take.envelope is None, "rollback secondo item fallito"
    return "F: doppio clic, undo, errore con rollback"


def test_g(h):
    # rate != 1 -> rifiuto
    mock = h.reset()
    tr, item = crea_base(mock)
    item.take.rate = 0.8
    try:
        h.run(h.prelude() + r"""
            local items = B.item_bersaglio()
            local s, err = B.snapshot(items[1])
            assert(s == nil and tostring(err):find("rate"), tostring(err))
        """)
    except Exception as e:
        raise AssertionError("G rate: %s" % e)
    # MIDI -> rifiuto
    mock = h.reset()
    tr, item = crea_base(mock)
    item.take.midi = True
    try:
        h.run(h.prelude() + r"""
            local items = B.item_bersaglio()
            local s, err = B.snapshot(items[1])
            assert(s == nil and tostring(err):find("MIDI"), tostring(err))
        """)
    except Exception as e:
        raise AssertionError("G MIDI: %s" % e)
    # take offset: i punti restano relativi all'item, non al file
    mock = h.reset()
    tr, item = crea_base(mock)
    item.take.offset = 1.5
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(quasi(piano.gruppi[1].eventi_piano[1].a_env, 2.0), "tempo take offset")
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
    """)
    # piu' take: viene modificata solo la take attiva
    mock = h.reset()
    tr, item = crea_base(mock)
    t2 = Take("b.wav")
    item.takes.append(t2)
    t2.item = item
    t2.track = tr
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],0),"Volume") ~= nil)
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],1),"Volume") == nil)
    """)
    return "G: rate/MIDI rifiutati, take offset e take multiple"


def test_track_engine(h):
    mock = h.reset()
    tr, item = crea_base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "track"))
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
        local env = reaper.GetTrackEnvelopeByName(reaper.GetTrack(0,0), "Volume")
        assert(env ~= nil)
        assert(quasi(db(E.valore_attuale(env, 2.1)), -12.0, 0.05), "track db")
    """)
    # item non bersaglio sovrapposto -> rifiuto
    mock = h.reset()
    tr = mock.project.add_track("VO")
    a = mock.project.add_item(tr, "a.wav", 0.0, 10.0)
    b = mock.project.add_item(tr, "b.wav", 1.0, 2.0)  # sovrapposto in 2.0-2.2
    mock.project.selected_items = [a]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    try:
        h.run(h.prelude() + r"""
            local items = B.item_bersaglio()
            local s = assert(B.snapshot(items[1]))
            local ev = assert(B.eventi_da_regioni({s}))
            local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "track")
            assert(piano == nil and tostring(err):find("sovrappone"), tostring(err))
        """)
    except Exception as e:
        raise AssertionError("track overlap: %s" % e)
    return "Track engine: applica e rifiuta item sovrapposti"


def main():
    h = Harness()
    test = [
        ("A", test_a), ("B", test_b), ("C", test_c), ("D", test_d),
        ("E", test_e), ("F", test_f), ("G", test_g),
        ("TRACK", test_track_engine),
    ]
    falliti = []
    for nome, funzione in test:
        try:
            descrizione = funzione(h)
            print("PASS %-5s %s" % (nome, descrizione))
        except Exception:
            falliti.append(nome)
            print("FAIL %-5s" % nome)
            traceback.print_exc()
    print()
    if falliti:
        print("FALLITI: " + ", ".join(falliti))
        return 1
    print("TUTTI I TEST MOCK SUPERATI")
    return 0


if __name__ == "__main__":
    sys.exit(main())


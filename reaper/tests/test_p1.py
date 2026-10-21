"""Test automatici P1: mock REAPER + moduli Lua.

Non aprono REAPER. Verificano contratto, preflight di sola lettura, identita'
della take, rifiuto delle automazioni preesistenti, fade, rollback, undo e
idempotenza. I test REAPER reali sono separati.
"""

import os
import sys
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from lupa.lua54 import LuaRuntime

from mock_reaper import Envelope, MockReaper, Take

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CORE = os.path.join(ROOT, "bcnext_core.lua").replace("\\", "/")
ENV = os.path.join(ROOT, "bcnext_envelope.lua").replace("\\", "/")
EDIT = os.path.join(ROOT, "bcnext_edit.lua").replace("\\", "/")


class Harness:
    def __init__(self):
        self.runtime = LuaRuntime(unpack_returned_tuples=True)
        self.reset()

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


def base(mock):
    tr = mock.project.add_track("VO")
    item = mock.project.add_item(tr, "a.wav", 0.0, 10.0)
    mock.project.selected_items = [item]
    return tr, item


def test_a(h):
    mock = h.reset()
    tr, item = base(mock)
    for a, b in [(2.0, 2.2), (4.0, 4.3), (6.0, 6.1)]:
        mock.project.add_region(a, b, "BCN: fiato")
    h.run(h.prelude() + r"""
        local items = B.item_bersaglio()
        local s = assert(B.snapshot(items[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(piano.da_applicare == 3)
        local n, err = M.applica(piano)
        assert(n == 3, tostring(err))
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],0), "Volume")
        assert(env and reaper.CountEnvelopePoints(env) == 12, "punti")
        assert(quasi(db(E.valore_attuale(env, 2.1)), -12.0, 0.05), "centro")
        assert(quasi(E.valore_attuale(env, 2.215), 1.0), "post non torna a 1")
        assert(quasi(E.valore_attuale(env, 6.1), 10^(-12/20), 0.01), "ultimo centro")
        -- secondo clic: nessuna scrittura
        local prima = reaper.CountEnvelopePoints(env)
        local p2 = assert(M.pianifica({s}, B.eventi_da_regioni({s}), -12.0, 0.015, "take"))
        assert(p2.da_applicare == 0 and #p2.saltati == 3)
        assert(reaper.CountEnvelopePoints(env) == prima)
        -- undo solo BCN
        local ok, err = M.annulla()
        assert(ok, tostring(err))
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(items[1],0), "Volume") == nil)
        -- redo: i punti tornano e il piano deve riconoscerli come applicati
        assert(reaper.Undo_DoRedo2(0) == 1)
        local p_redo = assert(M.pianifica({s}, B.eventi_da_regioni({s}), -12.0, 0.015, "take"))
        assert(p_redo.da_applicare == 0 and #p_redo.saltati == 3)
        -- riapplica dopo undo definitivo
        assert(M.annulla())
        local p3 = assert(M.pianifica({s}, B.eventi_da_regioni({s}), -12.0, 0.015, "take"))
        assert(p3.da_applicare == 3)
        assert(M.applica(p3) == 3)
    """)
    return "A: 3 respiri, 12 punti, fade, idempotenza, undo e riapplica"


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
        local snaps = {}
        for _, it in ipairs(items) do snaps[#snaps+1] = assert(B.snapshot(it)) end
        local ev = assert(B.eventi_da_regioni(snaps))
        local piano = assert(M.pianifica(snaps, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 10, tostring(err))
        for i, it in ipairs(items) do
            local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(it,0), "Volume")
            assert(env and reaper.CountEnvelopePoints(env) == 4, "envelope " .. i)
            assert(quasi(db(E.valore_attuale(env, 1.1)), -12.0, 0.05), "db " .. i)
        end
    """)
    return "B: 10 spot, 10 envelope, applicazione selettiva"


def test_c(h):
    mock = h.reset()
    tr1 = mock.project.add_track("VO")
    tr2 = mock.project.add_track("BGM")
    a = mock.project.add_item(tr1, "vo.wav", 0.0, 10.0)
    b = mock.project.add_item(tr1, "sovrapposto.wav", 1.0, 2.0)
    bgm = mock.project.add_item(tr2, "bgm.wav", 0.0, 10.0)
    mock.project.selected_items = [a]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        -- Il take envelope non tocca l'item sovrapposto: e' ammesso.
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 1, tostring(err))
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,0), "Volume")
        assert(env and reaper.CountEnvelopePoints(env) == 4)
    """)
    assert b.take.envelope is None, "item sovrapposto modificato dal take engine"
    assert tr2.envelope is None and bgm.take.envelope is None, "seconda traccia modificata"
    return "C: take engine ammette item sovrapposto non bersaglio; seconda traccia intatta"


def test_d(h):
    # Automazione utente: rifiuto, nessuna modifica.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.points = [[0.0, 1.0, 0, 0.0, False],
                                 [1.0, 0.5, 1, 0.5, False],
                                 [8.0, 1.0, 0, 0.0, False]]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("automazione"), tostring(err))
        assert(reaper.CountEnvelopePoints(reaper.GetActiveTake(s.item).envelope) == 3)
        assert(quasi(E.valore_attuale(reaper.GetActiveTake(s.item).envelope, 2.1), 0.578571, 0.01))
    """)
    # Envelope vuoto: ammesso.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(M.applica(piano) == 1)
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,0), "Volume")
        assert(env and reaper.CountEnvelopePoints(env) == 4)
    """)
    # Automation item: rifiuto.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.automation_items = 1
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("automation"), tostring(err))
    """)
    # Envelope bypassato: rifiuto.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.bypass = True
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("bypass"), tostring(err))
    """)
    # Envelope inattivo: rifiuto.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.active = False
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("inattivo"), tostring(err))
    """)
    # Punto preesistente esattamente sul bordo: rifiuto, non duplicazione.
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.points = [[1.985, 1.0, 0, 0.0, False]]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("automazione"), tostring(err))
        assert(reaper.CountEnvelopePoints(reaper.GetActiveTake(s.item).envelope) == 1)
    """)
    return "D: automazioni preesistenti, bypass, inattive e punti ai bordi rifiutati"


def test_e(h):
    mock = h.reset()
    tr, item = base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(4.0, 4.2, "BCN: fiato")
    mock.project.add_region(6.0, 6.2, "BCN: fiato")
    mock.project.regions[0]["start"] = 2.1
    mock.project.regions[0]["end"] = 2.4
    del mock.project.regions[1]
    mock.project.add_region(8.0, 8.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        assert(#ev == 3)
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.010, "take"))
        assert(M.applica(piano) == 3)
        local env = reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,0), "Volume")
        assert(quasi(db(E.valore_attuale(env, 2.25)), -12.0, 0.05))
        assert(quasi(E.valore_attuale(env, 4.1), 1.0, 0.001))
        assert(quasi(db(E.valore_attuale(env, 8.1)), -12.0, 0.05))
    """)
    return "E: correzioni manuali rispettate"


def test_f(h):
    mock = h.reset()
    tr, item = base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(4.0, 4.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(M.applica(piano) == 2)
        -- Un'azione non BreathClick sopra lo stack: Annulla deve rifiutare.
        reaper.Undo_BeginBlock2(0)
        reaper.Undo_EndBlock2(0, "Altra azione", -1)
        local ok, err = M.annulla()
        assert(not ok and tostring(err):find("non e' di BreathClick"), tostring(err))
        -- L'azione estranea e' ancora annullabile.
        assert(reaper.Undo_CanUndo2(0) == "Altra azione")
    """)
    # Fault injection: secondo envelope fallisce; il primo item torna pulito.
    mock = h.reset()
    tr, item = base(mock)
    item2 = mock.project.add_item(tr, "b.wav", 12.0, 5.0)
    mock.project.selected_items = [item, item2]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.add_region(13.0, 13.2, "BCN: fiato")
    mock.fail_take_envelope_at = 2
    h.run(h.prelude() + r"""
        local snaps = {}
        for _, it in ipairs(B.item_bersaglio()) do snaps[#snaps+1] = assert(B.snapshot(it)) end
        local ev = assert(B.eventi_da_regioni(snaps))
        local piano = assert(M.pianifica(snaps, ev, -12.0, 0.015, "take"))
        local n, err = M.applica(piano)
        assert(n == 0 and tostring(err):find("annullata"), tostring(err))
    """)
    assert item.take.envelope is None, "rollback primo item fallito"
    assert item2.take.envelope is None, "rollback secondo item fallito"
    # Take attiva cambiata dopo il piano: applica deve fermarsi.
    mock = h.reset()
    tr, item = base(mock)
    t2 = Take("b.wav")
    item.takes.append(t2)
    t2.item = item
    t2.track = tr
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        reaper.SetActiveTake(reaper.GetMediaItemTake(s.item, 1))
        local n, err = M.applica(piano)
        assert(n == 0 and tostring(err):find("annullata"), tostring(err))
    """)
    assert len(item.takes[0].envelope.points if item.takes[0].envelope else []) == 0
    assert len(item.takes[1].envelope.points if item.takes[1].envelope else []) == 0
    return "F: doppio clic, undo estraneo rifiutato, rollback e take attiva cambiata"


def test_g(h):
    # rate e MIDI
    mock = h.reset()
    tr, item = base(mock)
    item.take.rate = 0.8
    h.run(h.prelude() + r"""
        local s, err = B.snapshot(B.item_bersaglio()[1])
        assert(s == nil and tostring(err):find("rate"), tostring(err))
    """)
    mock = h.reset()
    tr, item = base(mock)
    item.take.midi = True
    h.run(h.prelude() + r"""
        local s, err = B.snapshot(B.item_bersaglio()[1])
        assert(s == nil and tostring(err):find("MIDI"), tostring(err))
    """)
    # fade 0: rifiuto, nessuna scrittura.
    mock = h.reset()
    tr, item = base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.0, "take")
        assert(piano == nil and tostring(err):find("fade"), tostring(err))
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,0), "Volume") == nil)
    """)
    # fade troppo vicino al bordo: rifiuto.
    mock = h.reset()
    tr, item = base(mock)
    mock.project.add_region(0.002, 0.200, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil and tostring(err):find("bordo"), tostring(err))
    """)
    # take offset e take multiple: solo la take attiva.
    mock = h.reset()
    tr, item = base(mock)
    item.take.offset = 1.5
    t2 = Take("b.wav")
    item.takes.append(t2)
    t2.item = item
    t2.track = tr
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "take"))
        assert(quasi(piano.gruppi[1].eventi_piano[1].a_env, 2.0))
        assert(M.applica(piano) == 1)
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,0), "Volume") ~= nil)
        assert(reaper.GetTakeEnvelopeByName(reaper.GetMediaItemTake(s.item,1), "Volume") == nil)
    """)
    return "G: rate/MIDI, fade 0, fade al bordo, offset, take multiple"


def test_identity(h):
    # Take attiva diversa da quella dello snapshot.
    mock = h.reset()
    tr, item = base(mock)
    t2 = Take("b.wav")
    item.takes.append(t2)
    t2.item = item
    t2.track = tr
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        reaper.SetActiveTake(reaper.GetMediaItemTake(s.item, 1))
        local ok, err = B.verifica_snapshot(s)
        assert(not ok and tostring(err):find("attiva"), tostring(err))
    """)
    # Envelope esistente con proprietario sbagliato: E.crea deve rifiutare.
    mock = h.reset()
    tr, item = base(mock)
    t2 = Take("b.wav")
    item.takes.append(t2)
    t2.item = item
    t2.track = tr
    item.take.envelope = Envelope(t2, "take")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local env, _, err = E.crea_take_envelope(s.item, s.indice_take)
        assert(env == nil, "envelope con proprietario sbagliato accettato")
        assert(tostring(err):find("altra take"), tostring(err))
    """)
    return "Identity: take attiva cambiata e proprietario envelope verificati"


def test_readonly(h):
    mock = h.reset()
    tr, item = base(mock)
    item.take.envelope = Envelope(item.take, "take")
    item.take.envelope.points = [[1.0, 0.7, 0, 0.0, False]]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    mock.project.selected_tracks = [tr]
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local prima_punti = reaper.CountEnvelopePoints(reaper.GetActiveTake(s.item).envelope)
        local prima_sel = reaper.CountSelectedMediaItems(0)
        local prima_undo = reaper.Undo_CanUndo2(0)
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "take")
        assert(piano == nil, tostring(err))
        assert(reaper.CountEnvelopePoints(reaper.GetActiveTake(s.item).envelope) == prima_punti)
        assert(reaper.CountSelectedMediaItems(0) == prima_sel)
        assert(reaper.Undo_CanUndo2(0) == prima_undo)
        local ext_ok = reaper.GetProjExtState(0, "BCN_APPLIED", "x")
        assert(ext_ok == 0, "journal ancora scritto: " .. tostring(ext_ok))
    """)
    return "Read-only: il piano non scrive punti, selezione, undo o journal"


def test_track(h):
    mock = h.reset()
    tr, item = base(mock)
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano = assert(M.pianifica({s}, ev, -12.0, 0.015, "track"))
        assert(M.applica(piano) == 1)
        local env = reaper.GetTrackEnvelopeByName(reaper.GetTrack(0,0), "Volume")
        assert(env and reaper.CountEnvelopePoints(env) == 4)
        assert(quasi(db(E.valore_attuale(env, 2.1)), -12.0, 0.05))
        assert(M.annulla())
        assert(reaper.GetTrackEnvelopeByName(reaper.GetTrack(0,0), "Volume") == nil)
    """)
    # Item non bersaglio sovrapposto: track rifiuta.
    mock = h.reset()
    tr = mock.project.add_track("VO")
    a = mock.project.add_item(tr, "a.wav", 0.0, 10.0)
    mock.project.add_item(tr, "b.wav", 1.0, 2.0)
    mock.project.selected_items = [a]
    mock.project.add_region(2.0, 2.2, "BCN: fiato")
    h.run(h.prelude() + r"""
        local s = assert(B.snapshot(B.item_bersaglio()[1]))
        local ev = assert(B.eventi_da_regioni({s}))
        local piano, err = M.pianifica({s}, ev, -12.0, 0.015, "track")
        assert(piano == nil and tostring(err):find("sovrappone"), tostring(err))
    """)
    return "Track: applica/undo e rifiuto item sovrapposti"


def test_restore(h):
    mock = h.reset()
    tr = mock.project.add_track("VO")
    item1 = mock.project.add_item(tr, "a.wav", 0.0, 10.0)
    item2 = mock.project.add_item(tr, "b.wav", 12.0, 5.0)
    mock.project.selected_items = [item2]
    mock.project.selected_tracks = [tr]
    mock.cursor_context = 1
    mock.fail_take_envelope_at = 1
    h.runtime.globals()["item1_test"] = item1
    h.runtime.globals()["item2_test"] = item2
    h.runtime.globals()["track_test"] = tr
    h.run(h.prelude() + r"""
        local env, _, err = E.crea_take_envelope(item1_test, 0)
        assert(env == nil and tostring(err):find("non ha creato"), tostring(err))
        assert(reaper.CountSelectedMediaItems(0) == 1)
        assert(reaper.GetSelectedMediaItem(0, 0) == item2_test)
        assert(reaper.CountSelectedTracks(0) == 1)
        assert(reaper.GetSelectedTrack(0, 0) == track_test)
        assert(reaper.GetCursorContext() == 1)
    """)
    return "Restore: selezione, traccia e focus ripristinati dopo azione fallita"



def test_script_contract(h):
    """Regressione statica sui difetti dell'audit nello script REAPER."""
    percorso = os.path.join(os.path.dirname(__file__), "P1_REAPER_TEST.lua")
    with open(percorso, encoding="utf-8") as f:
        script = f.read()
    assert "RMS_DELTA_DB" in script, "manca la misura RMS relativa"
    assert "-32" not in script, "valore RMS assoluto errato ancora presente"
    assert "RENDER_BOUNDSFLAG" in script, "render senza bounds espliciti"
    assert "P1_REAPER_REPORT_%s.txt" in script, "report non timestampato"
    assert "InsertTrackAtIndex(n, true)" in script, "inserimento track non esplicito"
    assert "GetTrack(0, n)" in script, "track engine non usa la traccia nuova"
    assert "IsProjectDirty" in script, "manca guardia progetto modificato"
    assert "F_UNDO_ESTRANEO" in script, "manca test Undo estraneo"
    assert "A_ITEM_NON_MOSSI" in script, "manca verifica item non mossi"
    assert "verifica_applicazione(n, err, 12)" in script, "A_B_APPLICA non usa il controllo corretto"
    assert "ZXZhdxgAAA==" in script, "manca formato WAV PCM esplicito"
    assert "RENDER_SETTINGS" in script, "manca sorgente master esplicita"
    assert "RENDER_CHANNELS" in script and "RENDER_SRATE" in script, "mancano canali/sample rate"
    assert "verifica_wav" in script, "manca verifica del file WAV prodotto"
    assert "ripristino_errori" in script, "manca ripristino parametri render"
    assert not os.path.exists(os.path.join(os.path.dirname(__file__),
                                           "P1_Probe_TakeEnvelope.lua")),         "vecchia sonda ancora nel percorso di test"
    return "Static: script REAPER corretto per RMS, render, track, report e guardie"



def test_reaper_script_logic(h):
    """Esegue davvero le funzioni pure dello script REAPER, non cerca stringhe."""
    mock = h.reset()
    percorso = os.path.join(os.path.dirname(__file__), "P1_REAPER_TEST.lua")
    h.runtime.execute("BCN_P1_TEST_NO_RUN = true")
    h.runtime.execute("T = dofile([[" + percorso.replace("\\", "/") + "]])")
    T = h.runtime.globals()["T"]
    assert T is not None
    # B2: il valore 0 di M.applica non deve passare come successo.
    def primo(risultato):
        return risultato[0] if isinstance(risultato, tuple) else risultato
    assert primo(T["verifica_applicazione"](0, "errore", 12)) is False
    assert primo(T["verifica_applicazione"](0, None, 12)) is False
    assert primo(T["verifica_applicazione"](12, None, 12)) is True
    # B1: la funzione test_undo_estraneo deve poter chiamare il reporting
    # senza che una locale "ok" booleana lo oscuri.
    mock.project.undo = []
    mock.project.redo = []
    esito = T["test_undo_estraneo"]()
    assert esito is True
    return "Script REAPER: B1/B2 eseguiti davvero con mock"


def main():
    h = Harness()
    test = [
        ("A", test_a), ("B", test_b), ("C", test_c), ("D", test_d),
        ("E", test_e), ("F", test_f), ("G", test_g),
        ("IDENT", test_identity), ("READ", test_readonly),
        ("RESTORE", test_restore), ("STATIC", test_script_contract),
        ("REALTEST", test_reaper_script_logic),
        ("TRACK", test_track),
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

"""Mock minimale di REAPER per i test Lua di BreathClick Next P1.

Non e' un emulatore di REAPER: implementa solo le API usate dai moduli
bcnext_core / bcnext_envelope / bcnext_edit. Serve a provare la logica di
identificazione, piano, envelope, idempotenza e rollback senza aprire REAPER.
"""

import copy
import uuid


def nuovo_guid():
    return "{%s}" % str(uuid.uuid4()).upper()


class Envelope:
    def __init__(self, parent, kind):
        # Niente riferimento diretto al padre: evita cicli Python/Lupa.
        self.parent_guid = getattr(parent, "guid", None) if parent is not None else None
        self.kind = kind  # "take" | "track"
        self.points = []  # [time, value, shape, tension, selected]
        self.scaling = 0
        self.automation_items = 0
        self.active = True
        self.bypass = False

    def clone_points(self):
        return [list(p) for p in self.points]


class Take:
    def __init__(self, file, guid=None):
        self.guid = guid or nuovo_guid()
        self.file = file
        self.offset = 0.0
        self.rate = 1.0
        self.stretch = 0
        self.midi = False
        self.item = None
        self.track = None
        self.envelope = None
        self.name = file

    def __repr__(self):
        return "Take(%s)" % self.guid


class Item:
    def __init__(self, position, length, takes, guid=None):
        self.guid = guid or nuovo_guid()
        self.pos = position
        self.len = length
        self.takes = takes
        self.active = 0
        self.track = None
        for t in takes:
            t.item = self

    @property
    def take(self):
        return self.takes[self.active]

    def __repr__(self):
        return "Item(%s @%.2f)" % (self.guid, self.pos)


class Track:
    def __init__(self, name, guid=None):
        self.guid = guid or nuovo_guid()
        self.name = name
        self.items = []
        self.envelope = None

    def __repr__(self):
        return "Track(%s)" % self.name


class Project:
    def __init__(self):
        self.tracks = []
        self.regions = []  # dicts: id, start, end, name, isregion
        self.extstate = {}
        self.undo = []
        self.redo = []
        self.selected_items = []
        self.selected_tracks = []
        self.cursor = 0.0
        self.loop = (0.0, 0.0)
        self.next_region_id = 100

    # ------------------------------------------------------------------
    def add_track(self, name):
        t = Track(name)
        self.tracks.append(t)
        return t

    def add_item(self, track, file, position, length, offset=0.0,
                 rate=1.0, takes=None):
        if takes is None:
            takes = [Take(file)]
        item = Item(position, length, takes)
        item.track = track
        for tk in takes:
            tk.track = track
        track.items.append(item)
        return item

    def add_region(self, start, end, name):
        rid = self.next_region_id
        self.next_region_id += 1
        self.regions.append({"id": rid, "start": start, "end": end,
                             "name": name, "isregion": True})
        return rid

    def all_items(self):
        return [i for t in self.tracks for i in t.items]

    def all_takes(self):
        return [tk for t in self.tracks for i in t.items for tk in i.takes]


class MockReaper:
    """Espone i metodi con i nomi delle API REAPER."""

    def __init__(self):
        self.project = Project()
        self.fail_set_item_chunk_at = 0
        self.set_item_chunk_calls = 0
        self.fail_set_track_chunk_at = 0
        self.set_track_chunk_calls = 0
        self.fail_insert_point_at = 0
        self.insert_point_calls = 0
        self.fail_take_envelope_at = 0
        self.wrong_take_envelope_at = 0
        self.take_envelope_calls = 0
        self.console = []

    # ---------------------------------------------------------------- chunk
    def _item_chunk(self, item):
        righe = ["<ITEM", "  POSITION %.9f" % item.pos,
                 "  LENGTH %.9f" % item.len, "  IGUID " + item.guid]
        for tk in item.takes:
            righe.append("  <TAKE")
            righe.append("    GUID " + tk.guid)
            righe.append("    <SOURCE WAVE")
            righe.append('      FILE "%s"' % tk.file)
            righe.append("    >")
            if tk.envelope is not None:
                righe.append("    <VOLENV2")
                righe.append("      ACT %d -1" % (1 if tk.envelope.active else 0))
                if tk.envelope.bypass:
                    righe.append("      BYPASS 1")
                righe.append("      VIS 1 1 1")
                righe.append("      LANEHEIGHT 0 0")
                righe.append("      ARM 0")
                righe.append("      DEFSHAPE 0 -1 -1")
                for p in tk.envelope.points:
                    righe.append("      PT %.9f %.9f %d %.6f %d" %
                                 (p[0], p[1], int(p[2]), p[3], 1 if p[4] else 0))
                righe.append("    >")
            righe.append("  >")
        righe.append(">")
        return "\n".join(righe) + "\n"

    def _track_chunk(self, track):
        righe = ["<TRACK", "  NAME " + track.name, "  TRACKID " + track.guid]
        if track.envelope is not None:
            righe.append("  <VOLENV2")
            righe.append("    ACT %d -1" % (1 if track.envelope.active else 0))
            if track.envelope.bypass:
                righe.append("    BYPASS 1")
            righe.append("    VIS 1 1 1")
            righe.append("    LANEHEIGHT 0 0")
            righe.append("    ARM 0")
            righe.append("    DEFSHAPE 0 -1 -1")
            for p in track.envelope.points:
                righe.append("    PT %.9f %.9f %d %.6f %d" %
                             (p[0], p[1], int(p[2]), p[3], 1 if p[4] else 0))
            righe.append("  >")
        righe.append(">")
        return "\n".join(righe) + "\n"

    @staticmethod
    def _blocchi(testo, nome):
        righe = testo.replace("\r\n", "\n").split("\n")
        trovati = []
        i = 0
        while i < len(righe):
            r = righe[i].lstrip()
            if r.startswith("<" + nome) and (len(r) == len(nome) + 1 or
                                             r[len(nome) + 1] in " \t"):
                prof = 0
                chiuso = None
                for j in range(i, len(righe)):
                    prof += righe[j].count("<") - righe[j].count(">")
                    if prof <= 0:
                        chiuso = j
                        break
                if chiuso is not None:
                    trovati.append((i, chiuso, righe[i:chiuso + 1]))
                    i = chiuso + 1
                    continue
            i += 1
        return trovati

    @staticmethod
    def _punti_da_blocco(blocco):
        punti = []
        for riga in blocco:
            s = riga.strip()
            if s.startswith("PT "):
                parti = s.split()
                if len(parti) >= 3:
                    punti.append([float(parti[1]), float(parti[2]),
                                  int(float(parti[3])) if len(parti) > 3 else 0,
                                  float(parti[4]) if len(parti) > 4 else 0.0,
                                  bool(int(parti[5])) if len(parti) > 5 else False])
        return punti

    # ---------------------------------------------------------------- API
    def GetTrackGUID(self, track):
        return track.guid

    def CountTracks(self, proj):
        return len(self.project.tracks)

    def GetTrack(self, proj, idx):
        return self.project.tracks[idx] if 0 <= idx < len(self.project.tracks) else None

    def CountTrackMediaItems(self, track):
        return len(track.items)

    def GetTrackMediaItem(self, track, idx):
        return track.items[idx] if 0 <= idx < len(track.items) else None

    def CountSelectedMediaItems(self, proj):
        return len(self.project.selected_items)

    def GetSelectedMediaItem(self, proj, idx):
        return self.project.selected_items[idx] if 0 <= idx < len(self.project.selected_items) else None

    def CountSelectedTracks(self, proj):
        return len(self.project.selected_tracks)

    def GetSelectedTrack(self, proj, idx):
        return self.project.selected_tracks[idx] if 0 <= idx < len(self.project.selected_tracks) else None

    def SetMediaItemSelected(self, item, selected):
        if selected:
            if item not in self.project.selected_items:
                self.project.selected_items.append(item)
        else:
            if item in self.project.selected_items:
                self.project.selected_items.remove(item)

    def SelectAllMediaItems(self, proj, selected):
        self.project.selected_items = list(self.project.all_items()) if selected else []

    def SetOnlyTrackSelected(self, track):
        self.project.selected_tracks = [track] if track is not None else []

    def SetTrackSelected(self, track, selected):
        if selected:
            if track not in self.project.selected_tracks:
                self.project.selected_tracks.append(track)
        else:
            if track in self.project.selected_tracks:
                self.project.selected_tracks.remove(track)

    def SetCursorContext(self, mode, env=None):
        self.cursor_context = mode
        if mode == 2:
            self.selected_env = env
        return None

    def GetCursorContext(self):
        return getattr(self, "cursor_context", 0)

    def GetCursorContext2(self, want_context):
        return self.GetCursorContext(), None

    def GetSelectedEnvelope(self, proj):
        return getattr(self, "selected_env", None)

    def SetSelectedEnvelope(self, env):
        self.selected_env = env

    def GetCursorPosition(self):
        return self.project.cursor

    def GetMediaItemInfo_Value(self, item, key):
        if key == "D_POSITION":
            return item.pos
        if key == "D_LENGTH":
            return item.len
        raise KeyError(key)

    def GetSetMediaItemTakeInfo_String(self, take, key, value, set_new):
        if key == "GUID" and not set_new:
            return True, take.guid
        return False, ""

    def GetMediaItemTakeInfo_Value(self, take, key):
        if key == "D_STARTOFFS":
            return take.offset
        if key == "D_PLAYRATE":
            return take.rate
        if key == "D_VOL":
            return 1.0
        raise KeyError(key)

    def GetActiveTake(self, item):
        return item.take

    def SetActiveTake(self, take):
        if take and take.item:
            take.item.active = take.item.takes.index(take)
        return None

    def GetMediaItemNumTakes(self, item):
        return len(item.takes)

    def GetMediaItemTake(self, item, idx):
        return item.takes[idx] if 0 <= idx < len(item.takes) else None

    def TakeIsMIDI(self, take):
        return bool(take.midi)

    def GetTakeNumStretchMarkers(self, take):
        return take.stretch

    def GetMediaItemTake_Source(self, take):
        return take

    def GetMediaSourceFileName(self, source, buf):
        return source.file

    def GetMediaItemTake_Track(self, take):
        return take.track

    def GetMediaItemTake_Item(self, take):
        return take.item

    def GetMediaItemTakeByGUID(self, proj, guid):
        for tk in self.project.all_takes():
            if tk.guid == guid:
                return tk
        return None

    def GetTakeName(self, take):
        return take.name if take is not None else ""

    def ValidatePtr2(self, proj, ptr, kind):
        return ptr is not None

    def APIExists(self, name):
        return True

    def GetItemStateChunk(self, item, buf, isundo):
        return True, self._item_chunk(item)

    def SetItemStateChunk(self, item, chunk, isundo):
        self.set_item_chunk_calls += 1
        if self.fail_set_item_chunk_at and self.set_item_chunk_calls == self.fail_set_item_chunk_at:
            return False
        # Aggiorna i GUID e gli envelope delle take.
        take_blocks = self._blocchi(chunk, "TAKE")
        for idx, (_, _, blocco) in enumerate(take_blocks):
            if idx >= len(item.takes):
                break
            tk = item.takes[idx]
            for riga in blocco:
                s = riga.strip()
                if s.startswith("GUID "):
                    tk.guid = s.split(None, 1)[1].strip()
            venv = self._blocchi("\n".join(blocco), "VOLENV2")
            if venv:
                if tk.envelope is None:
                    tk.envelope = Envelope(tk, "take")
                tk.envelope.points = self._punti_da_blocco(venv[0][2])
            else:
                tk.envelope = None
        if "IGUID " in chunk:
            for riga in chunk.splitlines():
                if riga.strip().startswith("IGUID "):
                    item.guid = riga.strip().split(None, 1)[1].strip()
                    break
        return True

    def GetTrackStateChunk(self, track, buf, isundo):
        return True, self._track_chunk(track)

    def SetTrackStateChunk(self, track, chunk, isundo):
        self.set_track_chunk_calls += 1
        if self.fail_set_track_chunk_at and self.set_track_chunk_calls == self.fail_set_track_chunk_at:
            return False
        venv = self._blocchi(chunk, "VOLENV2")
        if venv:
            if track.envelope is None:
                track.envelope = Envelope(track, "track")
            track.envelope.points = self._punti_da_blocco(venv[0][2])
        else:
            track.envelope = None
        return True

    def GetTakeEnvelopeByName(self, take, name):
        if name != "Volume":
            return None
        return take.envelope

    def GetTrackEnvelopeByName(self, track, name):
        if name != "Volume":
            return None
        return track.envelope

    def GetEnvelopeName(self, env, buf):
        return True, "Volume"

    def Envelope_GetParentTake(self, env):
        if not env or env.kind != "take":
            return None
        for tk in self.project.all_takes():
            if tk.guid == env.parent_guid:
                return tk
        return None

    def Envelope_GetParentTrack(self, env):
        if not env or env.kind != "track":
            return None
        for tr in self.project.tracks:
            if tr.guid == env.parent_guid:
                return tr
        return None

    def GetEnvelopeScalingMode(self, env):
        return env.scaling

    def ScaleFromEnvelopeMode(self, mode, value):
        return value

    def ScaleToEnvelopeMode(self, mode, value):
        return value

    def CountEnvelopePoints(self, env):
        return len(env.points)

    def GetEnvelopePoint(self, env, idx):
        if idx < 0 or idx >= len(env.points):
            return False, 0.0, 1.0, 0, 0.0, False
        p = env.points[idx]
        return True, p[0], p[1], p[2], p[3], p[4]

    def InsertEnvelopePoint(self, env, time, value, shape, tension, selected, noSort):
        self.insert_point_calls += 1
        if self.fail_insert_point_at and self.insert_point_calls == self.fail_insert_point_at:
            return False
        env.points.append([time, value, shape, tension, selected])
        return True

    def Envelope_SortPoints(self, env):
        env.points.sort(key=lambda p: p[0])
        return True

    def Envelope_Evaluate(self, env, time, samplerate, samples):
        if not env.points:
            return 1, 1.0, 0.0, 0.0, 0.0
        pts = sorted(env.points, key=lambda p: p[0])
        if time <= pts[0][0]:
            return 1, pts[0][1], 0.0, 0.0, 0.0
        for i in range(1, len(pts)):
            if time <= pts[i][0]:
                a, b = pts[i - 1], pts[i]
                dt = b[0] - a[0]
                t = (time - a[0]) / dt if dt else 0.0
                return 1, a[1] + (b[1] - a[1]) * t, 0.0, 0.0, 0.0
        return 1, pts[-1][1], 0.0, 0.0, 0.0

    def CountAutomationItems(self, env):
        return env.automation_items

    def GetEnvelopeStateChunk(self, env, buf, isundo):
        if not env:
            return True, ""
        righe = ["<VOLENV2",
                 "  ACT %d -1" % (1 if env.active else 0)]
        if env.bypass:
            righe.append("  BYPASS 1")
        righe += ["  VIS 1 1 1", "  LANEHEIGHT 0 0", "  ARM 0",
                  "  DEFSHAPE 0 -1 -1"]
        for p in env.points:
            righe.append("  PT %.9f %.9f %d %.6f %d" %
                         (p[0], p[1], int(p[2]), p[3], 1 if p[4] else 0))
        righe.append(">")
        return True, "\n".join(righe)

    def SetEnvelopeStateChunk(self, env, chunk, isundo):
        # Non serve ai test: il rollback usa i chunk di item/traccia.
        return True

    # ------------------------------------------------------------ progetto
    def CountProjectMarkers(self, proj):
        regioni = len(self.project.regions)
        return regioni, 0, regioni

    def EnumProjectMarkers3(self, proj, idx):
        if idx < 0 or idx >= len(self.project.regions):
            return False, False, 0.0, 0.0, "", 0, 0
        r = self.project.regions[idx]
        return True, bool(r["isregion"]), r["start"], r["end"], r["name"], r["id"], 0

    def AddProjectMarker2(self, proj, isrgn, start, end, name, wantidx, color):
        return self.project.add_region(start, end, name) if isrgn else -1

    def GetProjExtState(self, proj, section, key):
        valore = self.project.extstate.get(section + "/" + key, "")
        return (1, valore) if valore else (0, "")

    def SetProjExtState(self, proj, section, key, value):
        self.project.extstate[section + "/" + key] = value
        return 1

    def GetSet_LoopTimeRange2(self, proj, isset, isloop, start, end, allowseek):
        if isset:
            self.project.loop = (start, end)
        return self.project.loop[0], self.project.loop[1]

    def SetEditCurPos(self, pos, seek, moveview):
        self.project.cursor = pos

    def Main_OnCommand(self, cmd, flag):
        # Azioni native usate da bcnext_envelope per creare gli envelope.
        if cmd == 40693:  # take volume envelope on/off
            self.take_envelope_calls += 1
            if self.fail_take_envelope_at and \
               self.take_envelope_calls == self.fail_take_envelope_at:
                return True
            if self.wrong_take_envelope_at and \
               self.take_envelope_calls == self.wrong_take_envelope_at:
                # Simula l'azione che crea l'envelope su una take diversa da
                # quella attiva dell'item selezionato.
                attiva = None
                if self.project.selected_items:
                    attiva = self.project.selected_items[0].take
                for tk in self.project.all_takes():
                    if tk is not attiva and tk.envelope is None:
                        tk.envelope = Envelope(tk, "take")
                        break
                return True
            if self.project.selected_items:
                take = self.project.selected_items[0].take
                if take.envelope is None:
                    take.envelope = Envelope(take, "take")
            return True
        if cmd == 40406:  # track volume envelope visible
            if self.project.selected_tracks:
                track = self.project.selected_tracks[0]
                if track.envelope is None:
                    track.envelope = Envelope(track, "track")
            return True
        return True

    def ShowMessageBox(self, text, title, flags):
        return 6

    def RecursiveCreateDirectory(self, path, reserved):
        return 0

    def ShowConsoleMsg(self, text):
        self.console.append(text)

    def UpdateArrange(self):
        return None

    def PreventUIRefresh(self, value):
        return None

    # ---------------------------------------------------------------- undo
    def _stato_envelope(self):
        stato = []
        for tk in self.project.all_takes():
            if tk.envelope is not None:
                stato.append(("take", tk, tk.envelope.clone_points()))
            else:
                stato.append(("take", tk, None))
        for tr in self.project.tracks:
            if tr.envelope is not None:
                stato.append(("track", tr, tr.envelope.clone_points()))
            else:
                stato.append(("track", tr, None))
        return stato

    def _stato(self):
        return {
            "envelopes": self._stato_envelope(),
            "regions": copy.deepcopy(self.project.regions),
            "extstate": copy.deepcopy(self.project.extstate),
        }

    def Undo_BeginBlock2(self, proj):
        stato = self._stato()
        stato["desc"] = ""
        self.project.undo.append(stato)
        return None

    def Undo_EndBlock2(self, proj, desc, flags):
        if self.project.undo:
            self.project.undo[-1]["desc"] = desc
        return None

    def Undo_CanUndo2(self, proj):
        if not self.project.undo:
            return None
        return self.project.undo[-1]["desc"]

    def Undo_CanRedo2(self, proj):
        if not self.project.redo:
            return None
        return self.project.redo[-1]["desc"]

    def _applica_stato(self, stato):
        for kind, obj, punti in stato["envelopes"]:
            if punti is None:
                obj.envelope = None
            else:
                if obj.envelope is None:
                    obj.envelope = Envelope(obj, kind)
                obj.envelope.points = [list(p) for p in punti]
        self.project.regions = copy.deepcopy(stato["regions"])
        self.project.extstate = copy.deepcopy(stato["extstate"])

    def Undo_DoUndo2(self, proj):
        if not self.project.undo:
            return 0
        stato = self.project.undo.pop()
        corrente = self._stato()
        corrente["desc"] = stato.get("desc", "")
        self.project.redo.append(corrente)
        self._applica_stato(stato)
        return 1

    def Undo_DoRedo2(self, proj):
        if not self.project.redo:
            return 0
        stato = self.project.redo.pop()
        corrente = self._stato()
        corrente["desc"] = stato.get("desc", "")
        self.project.undo.append(corrente)
        self._applica_stato(stato)
        return 1

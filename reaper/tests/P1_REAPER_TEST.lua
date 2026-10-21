-- ============================================================================
--  P1_REAPER_TEST.lua - collaudo automatico in REAPER (P1)
--
--  ESEGUIRE SOLO SU UN PROGETTO VUOTO E NON SALVATO.
--  Lo script crea tracce/item sintetici, applica l'attenuazione, misura
--  l'audio con gli audio accessor, prova undo e preflight, scrive un report.
--  NON salva il progetto e non tocca WAV originali.
--
--  Report: reaper/tests/P1_REAPER_REPORT.txt
-- ============================================================================

local funzione = debug.getinfo(1, "S").source:sub(2)
local cartella = funzione:match("^(.*)[/\\][^/\\]*$") or "."
local root = cartella .. "/.."

local B = dofile(root .. "/bcnext_core.lua")
local E = dofile(root .. "/bcnext_envelope.lua")
local M = dofile(root .. "/bcnext_edit.lua")
local C = B.config

local report_path = cartella .. "/P1_REAPER_REPORT.txt"
local rapporto = {}
local passati, falliti = 0, 0

local function riga(chiave, valore)
    rapporto[#rapporto + 1] = string.format("%s=%s", chiave, tostring(valore))
end

local function ok(nome, condizione, dettaglio)
    if condizione then
        passati = passati + 1
        riga("PASS_" .. nome, "SI")
        if dettaglio then riga("DETTAGLIO_" .. nome, dettaglio) end
    else
        falliti = falliti + 1
        riga("FAIL_" .. nome, dettaglio or "no")
    end
end

local function quasi(a, b, tolleranza)
    return type(a) == "number" and type(b) == "number" and
           math.abs(a - b) <= (tolleranza or 0.05)
end

local function db_da_ampiezza(x)
    if not x or x <= 0 then return -160.0 end
    return 20.0 * math.log(x, 10)
end

local function nuovo_item(traccia, file, pos, lunghezza)
    reaper.SetOnlyTrackSelected(traccia)
    reaper.SetEditCurPos(pos, false, false)
    reaper.InsertMedia(file, 0)
    local n = reaper.CountTrackMediaItems(traccia)
    local item = reaper.GetTrackMediaItem(traccia, n - 1)
    if not item then return nil end
    reaper.SetMediaItemInfo_Value(item, "D_POSITION", pos)
    reaper.SetMediaItemInfo_Value(item, "D_LENGTH", lunghezza)
    return item
end

local function nuovo_item_midi(traccia, pos, lunghezza)
    local item = reaper.CreateNewMIDIItemInProj(traccia, pos, pos + lunghezza, false)
    return item
end

local function selezione(items)
    reaper.SelectAllMediaItems(0, false)
    for _, it in ipairs(items) do reaper.SetMediaItemSelected(it, true) end
end

local function snapshots(items)
    local out = {}
    for _, it in ipairs(items) do
        local s, err = B.snapshot(it)
        if not s then return nil, err end
        out[#out + 1] = s
    end
    return out
end

local function eventi(snaps)
    return B.eventi_da_regioni(snaps)
end

local function applica_tutto(items, motore, db, fade)
    selezione(items)
    local snaps, err = snapshots(items)
    if not snaps then return nil, "snapshot: " .. tostring(err) end
    local ev, e2 = eventi(snaps)
    if not ev then return nil, "regioni: " .. tostring(e2) end
    local piano, e3 = M.pianifica(snaps, ev, db, fade, motore)
    if not piano then return nil, "piano: " .. tostring(e3) end
    local n, e4 = M.applica(piano)
    if not n or n == 0 then return nil, "applica: " .. tostring(e4) end
    return n, nil, piano
end

local function centro_evento(ev)
    return (ev.inizio + ev.fine) * 0.5
end

local function verifica_db_evento(ev, motore, atteso)
    local s = ev.snapshot
    local env = nil
    if motore == "take" then
        env = E.take_envelope(B.risolvi_take(s))
    else
        env = E.track_envelope(s.traccia)
    end
    if not env then return nil, "envelope assente" end
    local t = B.tempo_envelope(s, centro_evento(ev), motore)
    local v = E.valore_attuale(env, t)
    return db_da_ampiezza(v), nil
end

-- ---------------------------------------------------------------------------
--  Misure audio
-- ---------------------------------------------------------------------------
local function campioni_take(item, inizio_locale, durata)
    local take = reaper.GetActiveTake(item)
    if not take then return nil, "take assente" end
    local acc = reaper.CreateTakeAudioAccessor(take)
    if not acc then return nil, "accessor assente" end
    reaper.AudioAccessorUpdate(acc)
    local sr = 48000
    local n = math.max(1, math.floor(durata * sr))
    local buf = reaper.new_array(n)
    local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local ok = reaper.GetAudioAccessorSamples(acc, sr, 1, pos + inizio_locale, n, buf)
    reaper.AudioAccessorDestroy(acc)
    if ok == 0 or not buf then return nil, "nessun campione" end
    local tabella = buf.table and buf.table() or buf
    local out = {}
    for i = 1, #tabella do out[i] = tabella[i] end
    return out, nil
end

local function potenza_db(campioni)
    if not campioni or #campioni == 0 then return nil end
    local somma = 0.0
    for i = 1, #campioni do somma = somma + campioni[i] * campioni[i] end
    local media = somma / #campioni
    if media <= 1e-12 then return -160.0 end
    return 10.0 * math.log(media, 10)
end

local function misura_take_db(item, inizio_locale, durata)
    local c, err = campioni_take(item, inizio_locale, durata)
    if not c then return nil, err end
    return potenza_db(c), nil
end

-- ---------------------------------------------------------------------------
--  Costruzione del progetto di prova
-- ---------------------------------------------------------------------------
local function costruisci()
    local media = cartella .. "/media"
    local t1 = reaper.InsertTrackAtIndex(0, true) or reaper.GetTrack(0, 0)
    local traccia1 = reaper.GetTrack(0, 0)
    reaper.GetSetMediaTrackInfo_String(traccia1, "P_NAME", "P1 VO", true)

    local items = {}
    for i = 0, 9 do
        local file = string.format("%s/spot%02d.wav", media, i)
        local item = nuovo_item(traccia1, file, i * 3.0, 2.5)
        if not item then return nil, "item " .. i .. " non creato" end
        items[#items + 1] = item
    end

    -- Track 2: musica/rumore continuo, non deve essere toccata.
    reaper.InsertTrackAtIndex(reaper.CountTracks(0), true)
    local traccia2 = reaper.GetTrack(0, reaper.CountTracks(0) - 1)
    reaper.GetSetMediaTrackInfo_String(traccia2, "P_NAME", "P1 BGM", true)
    local bgm = nuovo_item(traccia2, media .. "/probe.wav", 0.0, 30.0)

    -- Regioni: 3 sul primo item, 1 sugli altri.
    reaper.AddProjectMarker2(0, true, 0.6, 0.85, "BCN: fiato", -1, 0)
    reaper.AddProjectMarker2(0, true, 1.2, 1.45, "BCN: fiato", -1, 0)
    reaper.AddProjectMarker2(0, true, 1.8, 2.05, "BCN: fiato", -1, 0)
    for i = 1, 9 do
        reaper.AddProjectMarker2(0, true, i * 3.0 + 0.6, i * 3.0 + 0.85,
                                "BCN: fiato", -1, 0)
    end

    return {traccia1 = traccia1, traccia2 = traccia2, items = items, bgm = bgm}
end

-- ---------------------------------------------------------------------------
--  Test
-- ---------------------------------------------------------------------------
local p = {}

local function test_a_b_c(progetto)
    local items = progetto.items
    local traccia2 = progetto.traccia2

    -- Correzione manuale: sposta il primo respiro, cancella il secondo,
    -- aggiungi un secondo respiro sull'item 4 (indice 3).
    p.regione_spostata = true
    local regioni = {}
    local totale_marker = reaper.CountProjectMarkers(0)
    for i = 0, (totale_marker or 0) - 1 do
        local ok0, isrgn, a, b, nome, id = reaper.EnumProjectMarkers3(0, i)
        if ok0 and isrgn and nome and nome:find("BCN", 1, true) then
            regioni[#regioni + 1] = {a = a, b = b, id = id, nome = nome}
        end
    end
    -- La prima regione (item 1) viene spostata di 50 ms.
    if regioni[1] then
        reaper.SetProjectMarker2(0, regioni[1].id, true,
            regioni[1].a + 0.05, regioni[1].b + 0.05, "BCN: fiato", 0)
    end
    -- La seconda regione (item 1) viene eliminata.
    if regioni[2] then
        reaper.DeleteProjectMarker(0, regioni[2].id, true)
    end
    -- Aggiungi un respiro sull'item 4.
    reaper.AddProjectMarker2(0, true, 9.0 + 1.2, 9.0 + 1.45, "BCN: fiato", -1, 0)

    local bgm_prima = campioni_take(progetto.bgm, 1.0, 0.2)

    local n, err = applica_tutto(items, "take", -12.0, 0.015)
    ok("A_B_APPLICA", n ~= nil, err)
    if not n then return end

    local snaps = assert(snapshots(items))
    local ev = assert(eventi(snaps))
    ok("A_B_NUMERO_EVENTI", #ev == 12, "#ev=" .. #ev)
    ok("A_B_APPLICATI", n == 12, "applicati=" .. tostring(n))

    local tutti_db_ok = true
    for _, e in ipairs(ev) do
        local valore, errore = verifica_db_evento(e, "take", -12.0)
        if not valore or not quasi(valore, -12.0, 0.15) then
            tutti_db_ok = false
            riga("DB_ERRORE", string.format("%.3f %s", valore or -160, tostring(errore)))
        end
    end
    ok("A_DB_12", tutti_db_ok, nil)

    -- Misura audio reale sul primo respiro: il file sintetico e' un tono a
    -- -20 dBFS, dopo -12 dB deve stare a -32 dB.
    local item1 = items[1]
    local prima = completa_numerica(item1)
    ok("A_MISURA_AUDIO", prima ~= nil and quasi(prima, -32.0, 1.5),
       "db=" .. tostring(prima))

    -- Track 2: nessun envelope e campioni identici prima/dopo.
    ok("C_TRACK2_ENV", E.track_envelope(traccia2) == nil and
       E.take_envelope(reaper.GetActiveTake(progetto.bgm)) == nil, nil)
    local c2 = campioni_take(progetto.bgm, 1.0, 0.2)
    local massimo = 0.0
    if bgm_prima and c2 then
        for i = 1, math.min(#bgm_prima, #c2) do
            massimo = math.max(massimo, math.abs(bgm_prima[i] - c2[i]))
        end
    else
        massimo = 1.0
    end
    ok("C_TRACK2_AUDIO", massimo < 1e-6, "maxdiff=" .. massimo)

    -- Idempotenza.
    selezione(items)
    local snaps2 = assert(snapshots(items))
    local ev2 = assert(eventi(snaps2))
    local piano2 = assert(M.pianifica(snaps2, ev2, -12.0, 0.015, "take"))
    ok("F_SECONDO_CLIC", piano2.da_applicare == 0 and #piano2.saltati == 12,
       string.format("app=%d saltati=%d", piano2.da_applicare, #piano2.saltati))

    -- Undo: tutti gli envelope creati devono sparire.
    local annullato = M.annulla()
    local rimasti = 0
    for _, it in ipairs(items) do
        if E.take_envelope(reaper.GetActiveTake(it)) ~= nil then
            rimasti = rimasti + 1
        end
    end
    ok("F_UNDO", annullato and rimasti == 0, "annullato=" .. tostring(annullato) ..
       " envelope_rimasti=" .. rimasti)
end

function completa_numerica(item)
    -- Il file sintetico e' un tono a -20 dBFS. Dopo -12 dB deve stare a -32.
    local valore = misura_take_db(item, 0.72, 0.10)
    if not valore then return nil end
    return valore
end

local function test_d(progetto)
    local item = progetto.items[2] -- indice 2 = terzo item (pos 6.0)
    local take = reaper.GetActiveTake(item)
    local env, nuova_take, err = E.crea_take_envelope(item, 0)
    if not env then
        ok("D_AUTOMAZIONE", false, "creazione envelope: " .. tostring(err))
        return
    end
    -- Punto utente fuori dall'intervallo del respiro (0.6-0.85).
    reaper.InsertEnvelopePoint(env, 0.2, 0.5, 0, 0.0, false, false)
    reaper.Envelope_SortPoints(env)

    local n, e2 = applica_tutto({item}, "take", -12.0, 0.015)
    ok("D_APPLICA", n ~= nil, tostring(e2))
    if not n then return end
    local env2 = E.take_envelope(reaper.GetActiveTake(item))
    local punto_utente = E.valore_attuale(env2, 0.2)
    local centro = E.valore_attuale(env2, 0.725)
    ok("D_PUNTO_UTENTE", quasi(punto_utente, 0.5, 0.01),
       "valore=" .. tostring(punto_utente))
    ok("D_ATTENUAZIONE_RELATIVA", quasi(db_da_ampiezza(centro), -18.0, 0.2),
       "db=" .. tostring(db_da_ampiezza(centro)))
end

local function test_preflight(progetto)
    local t1 = progetto.traccia1
    -- Item con rate != 1.
    local item_rate = nuovo_item(t1, cartella .. "/media/spot00.wav", 40.0, 2.0)
    if item_rate then
        local take = reaper.GetActiveTake(item_rate)
        reaper.SetMediaItemTakeInfo_Value(take, "D_PLAYRATE", 1.25)
        selezione({item_rate})
        local s, err = B.snapshot(item_rate)
        ok("G_RATE_RIFIUTATO", s == nil and tostring(err):find("rate"), tostring(err))
        reaper.DeleteTrackMediaItem(t1, item_rate)
    end

    -- Item MIDI.
    local midi = nuovo_item_midi(t1, 45.0, 2.0)
    if midi then
        selezione({midi})
        local s, err = B.snapshot(midi)
        ok("G_MIDI_RIFIUTATO", s == nil and tostring(err):find("MIDI"), tostring(err))
        reaper.DeleteTrackMediaItem(t1, midi)
    end

    -- Regione fuori dall'item.
    local item = progetto.items[5]
    local pos_item = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local id = reaper.AddProjectMarker2(0, true, pos_item + 2.0, pos_item + 3.0,
                                        "BCN: fiato", -1, 0)
    selezione({item})
    local snaps = assert(snapshots({item}))
    local ev, err = B.eventi_da_regioni(snaps)
    ok("G_REGIONE_FUORI", ev == nil, tostring(err))
    reaper.DeleteProjectMarker(0, id, true)
end

local function test_track_engine()
    local traccia = reaper.InsertTrackAtIndex(0, true) or reaper.GetTrack(0, 0)
    traccia = reaper.GetTrack(0, reaper.CountTracks(0) - 1)
    reaper.GetSetMediaTrackInfo_String(traccia, "P_NAME", "P1 TRACK", true)
    local item = nuovo_item(traccia, cartella .. "/media/spot00.wav", 60.0, 2.0)
    reaper.AddProjectMarker2(0, true, 60.6, 60.85, "BCN: fiato", -1, 0)
    local n, err = applica_tutto({item}, "track", -12.0, 0.015)
    ok("TRACK_APPLICA", n ~= nil, tostring(err))
    if not n then return end
    local env = E.track_envelope(traccia)
    ok("TRACK_ENV", env ~= nil, nil)
    if env then
        local v = E.valore_attuale(env, 60.725)
        ok("TRACK_DB", quasi(db_da_ampiezza(v), -12.0, 0.15),
           "db=" .. tostring(db_da_ampiezza(v)))
    end
    ok("TRACK_TAKE_ENV", E.take_envelope(reaper.GetActiveTake(item)) == nil, nil)
end

-- ---------------------------------------------------------------------------
--  Esecuzione
-- ---------------------------------------------------------------------------
local function esegui()
    riga("REAPER", reaper.GetAppVersion())
    riga("PROGETTO", reaper.GetProjectName(0, ""))
    if reaper.CountTracks(0) > 0 then
        riga("ERRORE", "il progetto non e' vuoto: apri un nuovo progetto e rilancia")
        return
    end

    local progetto, errore = costruisci()
    if not progetto then
        riga("ERRORE", "costruzione progetto: " .. tostring(errore))
        return
    end
    riga("ITEM_CREATI", #progetto.items)
    riga("TRACCE", reaper.CountTracks(0))

    test_a_b_c(progetto)
    test_d(progetto)
    test_preflight(progetto)
    test_track_engine()
end

local ok_esecuzione, errore_esecuzione = xpcall(esegui, function(e)
    return tostring(e) .. "\n" .. debug.traceback()
end)
if not ok_esecuzione then
    riga("ERRORE_ESECUZIONE", tostring(errore_esecuzione))
    falliti = falliti + 1
end

riga("PASSATI", passati)
riga("FALLITI", falliti)
riga("TOTALE", passati + falliti)

local fh = io.open(report_path, "w")
if fh then
    fh:write("BreathClick Next - P1 REAPER test\n")
    fh:write("Data: " .. os.date("%Y-%m-%d %H:%M:%S") .. "\n\n")
    fh:write(table.concat(rapporto, "\n"))
    fh:write("\n")
    fh:close()
end

reaper.ShowMessageBox(
    string.format("Test P1 completato.\n\nPassati: %d\nFalliti: %d\n\nReport:\n%s\n\n" ..
                  "Il progetto NON e' stato salvato: chiudi senza salvare.",
                  passati, falliti, report_path),
    "BreathClick Next - P1 test", 0)

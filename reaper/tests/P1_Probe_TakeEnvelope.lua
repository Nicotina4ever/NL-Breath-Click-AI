-- ============================================================================
--  P1_Probe_TakeEnvelope.lua
--
--  Sonda da eseguire UNA VOLTA in REAPER, su un progetto qualunque (meglio
--  vuoto). NON salva il progetto. Crea una traccia temporanea con un WAV
--  sintetico, prova la creazione del take volume envelope, le coordinate
--  temporali, lo spostamento/trim dell'item, il track envelope e l'undo.
--
--  Scrive il risultato in:
--    <cartella di questo script>/P1_PROBE_REPORT.txt
--
--  Non modifica WAV originali. Cancella la traccia temporanea alla fine.
-- ============================================================================

local funzione = debug.getinfo(1, "S").source:sub(2)
local cartella = funzione:match("^(.*)[/\\][^/\\]*$") or "."

local B = dofile(cartella .. "/../bcnext_core.lua")
local E = dofile(cartella .. "/../bcnext_envelope.lua")

local report_path = cartella .. "/P1_PROBE_REPORT.txt"
local rapporto = {}
local function scrivi(chiave, valore)
    rapporto[#rapporto + 1] = string.format("%s=%s", chiave, tostring(valore))
end

local function eval(env, tempo)
    if not env then return "nil" end
    local ok, _, valore = pcall(reaper.Envelope_Evaluate, env, tempo, 48000.0, 1)
    if not ok or type(valore) ~= "number" then return "errore" end
    return string.format("%.6f", valore)
end

local function punti_testo(env)
    if not env then return "nil" end
    local pezzi = {}
    for _, p in ipairs(E.punti(env)) do
        pezzi[#pezzi + 1] = string.format("%.4f:%.4f", p.tempo, p.valore)
    end
    return table.concat(pezzi, ",")
end

local funzione_test = function()
    scrivi("REAPER", reaper.GetAppVersion())
    scrivi("PROGETTO", reaper.GetProjectName(0, ""))

    local wav = cartella .. "/media/probe.wav"
    if not io.open(wav, "rb") then
        scrivi("ERRORE", "WAV sintetico non trovato: " .. wav)
        return
    end

    reaper.InsertTrackAtIndex(0, true)
    local traccia = reaper.GetTrack(0, 0)
    reaper.SetOnlyTrackSelected(traccia)
    reaper.SetEditCurPos(10.0, false, false)
    reaper.InsertMedia(wav, 0)
    local item = reaper.GetTrackMediaItem(traccia, 0)
    if not item then
        scrivi("ERRORE", "InsertMedia non ha creato l'item")
        return
    end
    reaper.SetMediaItemInfo_Value(item, "D_POSITION", 10.0)
    reaper.SetMediaItemInfo_Value(item, "D_LENGTH", 2.0)
    local take = reaper.GetActiveTake(item)
    reaper.SetMediaItemTakeInfo_Value(take, "D_STARTOFFS", 0.5)

    local s = assert(B.snapshot(item))
    scrivi("TAKE_GUID", tostring(s.take_guid))
    scrivi("TAKE_ENV_PRIMA", tostring(E.take_envelope(take) ~= nil))

    local chunk_prima = B.leggi_chunk_item(item) or ""
    local info_prima = B.info_take_da_chunk(chunk_prima)
    scrivi("CHUNK_ITEM", chunk_prima:sub(1, 2500))
    scrivi("TAKE_INFO_COUNT", #info_prima)
    if info_prima[1] then
        scrivi("TAKE_INFO_GUID", tostring(info_prima[1].guid))
        scrivi("TAKE_INFO_WRAPPER", tostring(info_prima[1].con_wrapper))
        scrivi("TAKE_INFO_FINE", tostring(info_prima[1].riga_fine))
    end

    reaper.Undo_BeginBlock2(0)
    local env, nuova_take, errore = E.crea_take_envelope(item, 0)
    if not env then
        scrivi("TAKE_ENV_CREATO", "NO")
        scrivi("TAKE_ENV_ERRORE", tostring(errore))
        local chunk_dopo = B.leggi_chunk_item(item) or ""
        scrivi("CHUNK_ITEM_DOPO_ERRORE", chunk_dopo:sub(1, 2500))
        reaper.Undo_EndBlock2(0, "BreathClick probe fallita", -1)
    else
        scrivi("TAKE_ENV_CREATO", "SI")
        scrivi("TAKE_ENV_CREATO_ERRORE", "")
        take = nuova_take or reaper.GetActiveTake(item)
        scrivi("CHUNK_HA_VOLENV", tostring((B.leggi_chunk_item(item) or ""):find("<VOLENV2", 1, true) ~= nil))
        scrivi("PUNTI_PRIMA", punti_testo(env))

        local piano, perr = E.attenua(env, 0.5, 0.7, -12.0, 0.015)
        if not piano then
            scrivi("ATTENUA_ERRORE", tostring(perr))
        else
            scrivi("ATTENUA", "SI")
            scrivi("PUNTI_DOPO", punti_testo(env))
            scrivi("EVAL_ITEM_REL_0.6", eval(env, 0.6))
            scrivi("EVAL_ITEM_REL_0.5", eval(env, 0.5))
            scrivi("EVAL_SOURCE_1.0", eval(env, 1.0))
            scrivi("EVAL_SOURCE_1.1", eval(env, 1.1))
            scrivi("EVAL_PROGETTO_10.6", eval(env, 10.6))
            scrivi("EVAL_PRIMA_0.4", eval(env, 0.4))
            scrivi("EVAL_DOPO_0.8", eval(env, 0.8))
        end
    end
    reaper.Undo_EndBlock2(0, "BreathClick probe: take envelope", -1)
    reaper.UpdateArrange()

    -- Dopo l'undo il take envelope deve sparire.
    reaper.Undo_DoUndo2(0)
    local take_dopo = reaper.GetActiveTake(item)
    scrivi("DOPO_UNDO_TAKE_ENV", tostring(E.take_envelope(take_dopo) ~= nil))

    -- Ricrea per le prove di coordinate.
    local env2, take2 = E.crea_take_envelope(item, 0)
    if env2 then
        take = take2 or reaper.GetActiveTake(item)
        E.attenua(env2, 0.5, 0.7, -12.0, 0.015)
        scrivi("PUNTI_MOVE_PRIMA", punti_testo(env2))
        reaper.SetMediaItemInfo_Value(item, "D_POSITION", 15.0)
        reaper.UpdateArrange()
        scrivi("PUNTI_DOPO_MOVE", punti_testo(env2))
        scrivi("EVAL_DOPO_MOVE_ITEM_0.6", eval(env2, 0.6))
        scrivi("EVAL_DOPO_MOVE_PROGETTO_15.6", eval(env2, 15.6))

        reaper.SetMediaItemTakeInfo_Value(take, "D_STARTOFFS", 1.0)
        reaper.UpdateArrange()
        scrivi("PUNTI_DOPO_TRIM", punti_testo(env2))
        scrivi("EVAL_DOPO_TRIM_ITEM_0.6", eval(env2, 0.6))
    else
        scrivi("RICREA_TAKE_ENV", "NO")
    end

    -- Track envelope (ripiego).
    local tenv, terr = E.crea_track_envelope(traccia)
    if not tenv then
        scrivi("TRACK_ENV_CREATO", "NO")
        scrivi("TRACK_ENV_ERRORE", tostring(terr))
        scrivi("TRACK_CHUNK", (B.leggi_chunk_traccia(traccia) or ""):sub(1, 2500))
    else
        scrivi("TRACK_ENV_CREATO", "SI")
        local p, pe = E.attenua(tenv, 15.5, 15.7, -12.0, 0.015)
        if not p then
            scrivi("TRACK_ATTENUA_ERRORE", tostring(pe))
        else
            scrivi("TRACK_EVAL_15.6", eval(tenv, 15.6))
            scrivi("TRACK_EVAL_15.4", eval(tenv, 15.4))
        end
    end

    -- Prova i comandi nativi usati dal motore: 40406 (traccia),
    -- 40693 (take volume envelope).
    reaper.SetOnlyTrackSelected(traccia)
    reaper.SetCursorContext(0)
    reaper.Main_OnCommand(40406, 0)
    scrivi("ACTION_40406_TRACK", tostring(E.track_envelope(traccia) ~= nil))

    local take_action = reaper.GetActiveTake(item)
    reaper.SelectAllMediaItems(0, false)
    reaper.SetMediaItemSelected(item, true)
    reaper.SetCursorContext(1)
    reaper.Main_OnCommand(40693, 0)
    scrivi("ACTION_40693_TAKE", tostring(E.take_envelope(take_action) ~= nil))
end

local ok, errore = xpcall(funzione_test, function(e)
    return tostring(e) .. "\n" .. debug.traceback()
end)
if not ok then
    scrivi("ERRORE", tostring(errore))
end

-- Rimuove la traccia temporanea (nessun salvataggio).
for i = reaper.CountTracks(0) - 1, 0, -1 do
    local traccia = reaper.GetTrack(0, i)
    -- Cancella solo la traccia che contiene il nostro WAV sintetico.
    local item = reaper.GetTrackMediaItem(traccia, 0)
    if item then
        local take = reaper.GetActiveTake(item)
        local src = take and reaper.GetMediaItemTake_Source(take)
        local file = src and reaper.GetMediaSourceFileName(src, "")
        if file and file:find("probe.wav", 1, true) then
            reaper.DeleteTrack(traccia)
        end
    end
end
reaper.UpdateArrange()

local fh = io.open(report_path, "w")
if fh then
    fh:write("BreathClick Next - P1 take envelope probe\n")
    fh:write("Data: " .. os.date("%Y-%m-%d %H:%M:%S") .. "\n\n")
    fh:write(table.concat(rapporto, "\n"))
    fh:write("\n")
    fh:close()
end

reaper.ShowMessageBox(
    "Sonda completata.\n\nReport scritto in:\n" .. report_path ..
    "\n\nIl progetto NON e' stato salvato.",
    "BreathClick Next - P1 probe", 0)



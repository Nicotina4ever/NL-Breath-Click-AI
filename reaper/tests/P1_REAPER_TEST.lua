-- ============================================================================
--  P1_REAPER_TEST.lua - collaudo P1 in REAPER
--
--  SICUREZZA:
--   * accetta solo un progetto senza tracce, item, marker/regioni e senza
--     storia Undo; altrimenti non modifica nulla;
--   * chiede conferma prima di creare il progetto sintetico;
--   * non salva il progetto;
--   * scrive un report NUOVO con data/ora, non sovrascrive report vecchi;
--   * distingue PASS, FAIL e SKIP.
--
--  Misura RMS prima/dopo su un render reale (azione 42230), non su un valore
--  assoluto atteso. I WAV sintetici hanno RMS circa -23.02 dBFS.
-- ============================================================================

local funzione = debug.getinfo(1, "S").source:sub(2)
local cartella = funzione:match("^(.*)[/\\][^/\\]*$") or "."

local B = dofile(cartella .. "/../bcnext_core.lua")
local E = dofile(cartella .. "/../bcnext_envelope.lua")
local M = dofile(cartella .. "/../bcnext_edit.lua")
local C = B.config

local passati, falliti, saltati = 0, 0, 0
local rapporto = {}
local session_id = os.date("%Y%m%d_%H%M%S")
local report_path = string.format("%s/P1_REAPER_REPORT_%s.txt", cartella, session_id)

local function riga(chiave, valore)
    rapporto[#rapporto + 1] = string.format("%s=%s", chiave, tostring(valore))
end

local function ok(nome, condizione, dettaglio)
    if condizione then
        passati = passati + 1
        riga("PASS_" .. nome, "SI")
    else
        falliti = falliti + 1
        riga("FAIL_" .. nome, dettaglio or "no")
    end
    if dettaglio then riga("DETTAGLIO_" .. nome, tostring(dettaglio)) end
end

-- Verifica pura, testabile senza REAPER: M.applica restituisce 0, messaggio
-- in caso di errore; in Lua 0 e' truthy, quindi non basta "n ~= nil".
local function verifica_applicazione(n, err, attesi)
    if err ~= nil then
        return false, "M.applica ha restituito errore: " .. tostring(err)
    end
    if type(n) ~= "number" or n ~= attesi then
        return false, "applicati=" .. tostring(n) .. " attesi=" .. tostring(attesi)
    end
    return true, nil
end

local function salta(nome, motivo)
    saltati = saltati + 1
    riga("SKIP_" .. nome, motivo or "non eseguito")
end

local function scrivi_report(esito)
    riga("SESSION_ID", session_id)
    riga("ESITO", esito)
    riga("PASSATI", passati)
    riga("FALLITI", falliti)
    riga("SALTATI", saltati)
    riga("TOTALE", passati + falliti + saltati)
    local fh = io.open(report_path, "w")
    if fh then
        fh:write("BreathClick Next - P1 REAPER test\n")
        fh:write("Data: " .. os.date("%Y-%m-%d %H:%M:%S") .. "\n\n")
        fh:write(table.concat(rapporto, "\n"))
        fh:write("\n")
        fh:close()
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

-- ---------------------------------------------------------------------------
--  WAV: lettura di PCM 16/24/32 e float 32 per misurare il render.
-- ---------------------------------------------------------------------------
local function leggi_wav(percorso)
    local f = io.open(percorso, "rb")
    if not f then return nil, "file non trovato" end
    local dati = f:read("*a")
    f:close()
    if not dati or #dati < 44 or dati:sub(1, 4) ~= "RIFF" or dati:sub(9, 12) ~= "WAVE" then
        return nil, "non e' un WAV RIFF"
    end
    local pos = 13
    local fmt = nil
    while pos + 8 <= #dati do
        local id = dati:sub(pos, pos + 3)
        local size = string.unpack("<I4", dati, pos + 4)
        local corpo = pos + 8
        if id == "fmt " and size >= 16 then
            local formato, canali, sr, _, _, bit = string.unpack("<I2I2I4I4I2I2", dati, corpo)
            fmt = {formato = formato, canali = canali, sr = sr, bit = bit}
        elseif id == "data" then
            if not fmt then return nil, "fmt prima di data" end
            return {
                formato = fmt.formato, canali = fmt.canali, sr = fmt.sr,
                bit = fmt.bit, inizio = corpo, dimensione = math.min(size, #dati - corpo + 1),
                dati = dati,
            }
        end
        pos = corpo + size + (size % 2)
    end
    return nil, "chunk data non trovato"
end

local function campione(dati, pos, bit, formato)
    if formato == 3 and bit == 32 then
        return string.unpack("<f", dati, pos)
    elseif bit == 16 then
        return string.unpack("<i2", dati, pos) / 32768.0
    elseif bit == 24 then
        local b1, b2, b3 = dati:byte(pos, pos + 2)
        local v = b1 + b2 * 256 + b3 * 65536
        if v >= 8388608 then v = v - 16777216 end
        return v / 8388608.0
    elseif bit == 32 then
        return string.unpack("<i4", dati, pos) / 2147483648.0
    end
    return nil
end

local function rms_db_da_wav(w, offset_sec, durata_sec)
    local bps = w.bit // 8
    if bps <= 0 or w.canali <= 0 then return nil, "formato non supportato" end
    local frame_bytes = bps * w.canali
    local frame_inizio = math.max(0, math.floor(offset_sec * w.sr))
    local frame_fine = math.min(math.floor((offset_sec + durata_sec) * w.sr),
                                math.floor(w.dimensione / frame_bytes))
    if frame_fine <= frame_inizio then return nil, "intervallo vuoto" end
    local somma, n = 0.0, 0
    for frame = frame_inizio, frame_fine - 1 do
        for ch = 0, w.canali - 1 do
            local p = w.inizio + frame * frame_bytes + ch * bps
            local v = campione(w.dati, p, w.bit, w.formato)
            if v then
                somma = somma + v * v
                n = n + 1
            end
        end
    end
    if n == 0 then return nil, "nessun campione" end
    local media = somma / n
    if media <= 1e-15 then return -160.0, nil end
    return 10.0 * math.log(media, 10), nil
end

local function rms_db_wav(percorso, offset_sec, durata_sec)
    local w, errore = leggi_wav(percorso)
    if not w then return nil, errore end
    return rms_db_da_wav(w, offset_sec, durata_sec)
end

-- Il test richiede un WAV PCM 48 kHz mono: se il render usa un altro
-- formato, ci si ferma invece di interpretare male i campioni.
local function verifica_wav(w)
    if not w then return false, "WAV non leggibile" end
    if w.formato ~= 1 then
        return false, "formato WAV non PCM (formato=" .. tostring(w.formato) .. ")"
    end
    if w.sr ~= 48000 then
        return false, "sample rate=" .. tostring(w.sr) .. " (atteso 48000)"
    end
    if w.canali ~= 1 then
        return false, "canali=" .. tostring(w.canali) .. " (atteso 1)"
    end
    if w.bit ~= 16 and w.bit ~= 24 and w.bit ~= 32 then
        return false, "bit depth non supportato: " .. tostring(w.bit)
    end
    local bps = w.bit // 8
    local durata = w.dimensione / (bps * w.canali * w.sr)
    if durata < 0.2 then
        return false, string.format("durata render troppo breve: %.3f s", durata)
    end
    return true, string.format("PCM %d bit, %d Hz, %d canali, %.3f s",
                               w.bit, w.sr, w.canali, durata)
end

-- ---------------------------------------------------------------------------
--  Costruzione progetto
-- ---------------------------------------------------------------------------
local media = cartella .. "/media"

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
    if not n then return nil, "applica: " .. tostring(e4) end
    return n, nil, piano
end

local function costruisci()
    reaper.InsertTrackAtIndex(0, true)
    local t1 = reaper.GetTrack(0, 0)
    reaper.GetSetMediaTrackInfo_String(t1, "P_NAME", "P1 VO", true)

    local items = {}
    for i = 0, 9 do
        local item = nuovo_item(t1, string.format("%s/spot%02d.wav", media, i), i * 3.0, 2.5)
        if not item then return nil, "item " .. i .. " non creato" end
        items[#items + 1] = item
    end

    reaper.InsertTrackAtIndex(reaper.CountTracks(0), true)
    local t2 = reaper.GetTrack(0, reaper.CountTracks(0) - 1)
    reaper.GetSetMediaTrackInfo_String(t2, "P_NAME", "P1 BGM", true)
    local bgm = nuovo_item(t2, media .. "/probe.wav", 0.0, 30.0)

    reaper.AddProjectMarker2(0, true, 0.6, 0.85, "BCN: fiato", -1, 0)
    reaper.AddProjectMarker2(0, true, 1.2, 1.45, "BCN: fiato", -1, 0)
    reaper.AddProjectMarker2(0, true, 1.8, 2.05, "BCN: fiato", -1, 0)
    for i = 1, 9 do
        reaper.AddProjectMarker2(0, true, i * 3.0 + 0.6, i * 3.0 + 0.85,
                                "BCN: fiato", -1, 0)
    end
    return {traccia1 = t1, traccia2 = t2, items = items, bgm = bgm}
end

-- ---------------------------------------------------------------------------
--  Render di un intervallo e misura RMS
-- ---------------------------------------------------------------------------
local tempdir = os.getenv("TEMP") or cartella
local renderdir = tempdir .. "\\bcn_p1_render"
pcall(reaper.RecursiveCreateDirectory, renderdir, 0)

local function leggi_info_int(chiave)
    local esito, valore = pcall(reaper.GetSetProjectInfo, 0, chiave, 0, false)
    if esito and type(valore) == "number" then return valore end
    return nil
end

local function leggi_info_str(chiave)
    local esito, _, valore = pcall(reaper.GetSetProjectInfo_String, 0, chiave, "", false)
    if esito and type(valore) == "string" then return valore end
    return nil
end

local function scrivi_info_int(chiave, valore)
    if valore == nil then return true end
    return pcall(reaper.GetSetProjectInfo, 0, chiave, valore, true)
end

local function scrivi_info_str(chiave, valore)
    if valore == nil then return true end
    return pcall(reaper.GetSetProjectInfo_String, 0, chiave, valore, true)
end

local function render_misura(nome, a, b)
    local traccia1 = reaper.GetTrack(0, 0)
    local mutati, ripristino_errori = {}, {}

    -- Configurazione esplicita: master mix, WAV PCM 24 bit, 48 kHz mono,
    -- intero progetto. I valori precedenti vengono ripristinati sempre.
    local parametri_int = {
        RENDER_SETTINGS = 0,
        RENDER_BOUNDSFLAG = 1,
        RENDER_CHANNELS = 1,
        RENDER_SRATE = 48000,
        RENDER_TAILFLAG = 0,
        RENDER_ADDTOPROJ = 0,
    }
    local vecchi_int, vecchi_str = {}, {}
    for chiave in pairs(parametri_int) do
        vecchi_int[chiave] = leggi_info_int(chiave)
    end
    for _, chiave in ipairs({"RENDER_FORMAT", "RENDER_FILE", "RENDER_PATTERN"}) do
        vecchi_str[chiave] = leggi_info_str(chiave)
    end

    for i = 0, reaper.CountTracks(0) - 1 do
        local tr = reaper.GetTrack(0, i)
        if tr ~= traccia1 then
            mutati[#mutati + 1] = {tr = tr,
                mute = reaper.GetMediaTrackInfo_Value(tr, "B_MUTE")}
            reaper.SetMediaTrackInfo_Value(tr, "B_MUTE", 1)
        end
    end

    local base = nome .. "_" .. session_id
    local percorso = renderdir .. "\\" .. base .. ".wav"
    local configurazione = {}
    local ok_render, errore_render = pcall(function()
        for chiave, valore in pairs(parametri_int) do
            scrivi_info_int(chiave, valore)
        end
        -- Base64 di un RENDER_CFG WAV PCM 24 bit (evaw + 0x18).
        scrivi_info_str("RENDER_FORMAT", "ZXZhdxgAAA==")
        scrivi_info_str("RENDER_FILE", renderdir)
        scrivi_info_str("RENDER_PATTERN", base)
        for chiave, atteso in pairs(parametri_int) do
            local letto = leggi_info_int(chiave)
            if letto ~= nil and letto ~= atteso then
                configurazione[#configurazione + 1] = string.format(
                    "%s=%s (atteso %s)", chiave, tostring(letto), tostring(atteso))
            end
        end
        if leggi_info_str("RENDER_FILE") ~= renderdir then
            configurazione[#configurazione + 1] = "RENDER_FILE non applicato"
        end
        if leggi_info_str("RENDER_PATTERN") ~= base then
            configurazione[#configurazione + 1] = "RENDER_PATTERN non applicato"
        end
        if #configurazione > 0 then
            error("configurazione render non applicata: " ..
                  table.concat(configurazione, "; "))
        end
        reaper.Main_OnCommand(42230, 0) -- render, auto-close
    end)

    for chiave, valore in pairs(vecchi_int) do
        local esito, err = scrivi_info_int(chiave, valore)
        if not esito then
            ripristino_errori[#ripristino_errori + 1] = chiave .. ": " .. tostring(err)
        elseif valore ~= nil and leggi_info_int(chiave) ~= valore then
            ripristino_errori[#ripristino_errori + 1] = chiave .. ": ripristino non confermato"
        end
    end
    for chiave, valore in pairs(vecchi_str) do
        local esito, err = scrivi_info_str(chiave, valore)
        if not esito then
            ripristino_errori[#ripristino_errori + 1] = chiave .. ": " .. tostring(err)
        elseif valore ~= nil and leggi_info_str(chiave) ~= valore then
            ripristino_errori[#ripristino_errori + 1] = chiave .. ": ripristino non confermato"
        end
    end
    for _, m in ipairs(mutati) do
        if not pcall(reaper.SetMediaTrackInfo_Value, m.tr, "B_MUTE", m.mute) or
           reaper.GetMediaTrackInfo_Value(m.tr, "B_MUTE") ~= m.mute then
            ripristino_errori[#ripristino_errori + 1] = "MUTE traccia non ripristinato"
        end
    end
    if not ok_render then
        return nil, "render fallito: " .. tostring(errore_render),
               table.concat(ripristino_errori, "; ")
    end
    if #ripristino_errori > 0 then
        return nil, "ripristino impostazioni render incompleto: " ..
                    table.concat(ripristino_errori, "; ")
    end

    -- Attesa breve: il render con auto-close e' sincrono, ma non si assume.
    local f = io.open(percorso, "rb")
    if not f then
        for _ = 1, 100 do
            if reaper.time_precise then
                local t0 = reaper.time_precise()
                while reaper.time_precise() - t0 < 0.05 do end
            end
            f = io.open(percorso, "rb")
            if f then break end
        end
    end
    if f then f:close() else
        return nil, "file render non prodotto: " .. percorso
    end

    local w, errore_wav = leggi_wav(percorso)
    if not w then return nil, "render non leggibile: " .. tostring(errore_wav) end
    local wav_ok, wav_msg = verifica_wav(w)
    if not wav_ok then return nil, "render non deterministico: " .. tostring(wav_msg) end

    local valore, err = rms_db_da_wav(w, (a + b) * 0.5 - 0.05, 0.10)
    if not valore then return nil, "RMS non calcolabile: " .. tostring(err) end
    return valore, percorso, wav_msg
end

-- ---------------------------------------------------------------------------
--  Test
-- ---------------------------------------------------------------------------
local p = {}
local progetto = nil

local function centro(ev)
    return (ev.inizio + ev.fine) * 0.5
end

local function verifica_punti(env, motore, s)
    if not env then return false, "envelope assente" end
    local punti = E.punti(env)
    if #punti ~= 12 then return false, "punti=" .. #punti end
    local ev = assert(B.eventi_da_regioni({s}))
    for _, e in ipairs(ev) do
        local t = B.tempo_envelope(s, centro(e), motore)
        local v = E.valore_attuale(env, t)
        local db = db_da_ampiezza(v)
        if not quasi(db, -12.0, 0.2) then
            return false, string.format("db %.3f a %.3f", db, e.inizio)
        end
        local fade_eff = B.fade_effettivo(e, 0.015)
        local t_post = B.tempo_envelope(s, e.fine + fade_eff + 0.001, motore)
        local v_post = E.valore_attuale(env, t_post)
        if not quasi(v_post, 1.0, 0.01) then
            return false, "post non torna a 1.0"
        end
    end
    return true, nil
end

local function test_principale()
    local items = progetto.items
    local s1 = assert(B.snapshot(items[1]))

    -- Rende esplicita la sorgente del render qualunque impostazione abbia
    -- il progetto: item della traccia voce selezionati, traccia voce attiva.
    selezione(items)
    reaper.SetOnlyTrackSelected(progetto.traccia1)
    local rms_prima, percorso_prima, formato_prima = render_misura("bcn_before", 0.5, 0.95)
    if not rms_prima then
        ok("RMS_RENDER_PRIMA", false, tostring(percorso_prima))
    else
        riga("RMS_PRIMA_DBFS", string.format("%.3f", rms_prima))
        riga("RMS_FILE_PRIMA", percorso_prima)
        riga("RMS_FORMATO_PRIMA", formato_prima or "?")
        ok("RMS_PRIMA_PLAUSIBILE", rms_prima > -60.0,
           string.format("RMS prima %.2f dBFS", rms_prima))
    end

    selezione(items)
    local _, bgm_prima = reaper.GetItemStateChunk(progetto.bgm, "", false)
    local posizioni_prima = {}
    for i, it in ipairs(items) do
        posizioni_prima[i] = {
            pos = reaper.GetMediaItemInfo_Value(it, "D_POSITION"),
            len = reaper.GetMediaItemInfo_Value(it, "D_LENGTH"),
        }
    end

    local n, err = applica_tutto(items, "take", -12.0, 0.015)
    local applicato_ok, applicato_msg = verifica_applicazione(n, err, 12)
    ok("A_B_APPLICA", applicato_ok, applicato_msg)
    if not applicato_ok then return end
    ok("A_B_APPLICATI", n == 12, "applicati=" .. tostring(n))

    local posizioni_ok = true
    for i, it in ipairs(items) do
        local pos = reaper.GetMediaItemInfo_Value(it, "D_POSITION")
        local len = reaper.GetMediaItemInfo_Value(it, "D_LENGTH")
        if not quasi(pos, posizioni_prima[i].pos, 1e-6) or
           not quasi(len, posizioni_prima[i].len, 1e-6) then
            posizioni_ok = false
        end
    end
    ok("A_ITEM_NON_MOSSI", posizioni_ok, nil)

    local tutti_item_ok = true
    local dettaglio_item = ""
    for i, it in ipairs(items) do
        local e = E.take_envelope(reaper.GetActiveTake(it))
        local attesi = (i == 1) and 12 or 4
        if not e or #E.punti(e) ~= attesi then
            tutti_item_ok = false
            dettaglio_item = "item " .. i .. " punti=" ..
                tostring(e and #E.punti(e) or "nil") .. " attesi=" .. attesi
        end
    end
    ok("A_TUTTI_ITEM", tutti_item_ok, dettaglio_item)

    local rms_dopo, percorso_dopo, formato_dopo = render_misura("bcn_after", 0.5, 0.95)
    if not rms_dopo or not rms_prima then
        ok("RMS_RELATIVO", false, tostring(percorso_dopo or "render mancante"))
    else
        riga("RMS_DOPO_DBFS", string.format("%.3f", rms_dopo))
        riga("RMS_FILE_DOPO", percorso_dopo)
        riga("RMS_FORMATO_DOPO", formato_dopo or "?")
        local delta = rms_dopo - rms_prima
        riga("RMS_DELTA_DB", string.format("%.3f", delta))
        ok("RMS_RELATIVO", quasi(delta, -12.0, 1.0),
           string.format("delta %.3f dB", delta))
    end

    local env = E.take_envelope(B.risolvi_take(s1))
    local valido, messaggio = verifica_punti(env, "take", s1)
    ok("A_PUNTI_12", valido, messaggio)

    local _, bgm_dopo = reaper.GetItemStateChunk(progetto.bgm, "", false)
    local bgm_ok = (bgm_prima == bgm_dopo) and (E.track_envelope(progetto.traccia2) == nil) and
                   (E.take_envelope(reaper.GetActiveTake(progetto.bgm)) == nil)
    ok("C_TRACK2_INTATTA", bgm_ok, "chunk/envelope della seconda traccia")

    -- Il render potrebbe aver lasciato una voce Undo propria: la si toglie
    -- solo se non e' BreathClick, per non confondere il test di Annulla.
    if reaper.Undo_CanUndo2 then
        local desc = reaper.Undo_CanUndo2(0)
        if type(desc) == "string" and desc ~= "" and
           not desc:find("BreathClick Next", 1, true) then
            pcall(reaper.Undo_DoUndo2, 0)
        end
    end

    -- Idempotenza: nessuna scrittura.
    selezione(items)
    local snaps = assert(snapshots(items))
    local ev = assert(eventi(snaps))
    local piano2 = assert(M.pianifica(snaps, ev, -12.0, 0.015, "take"))
    local punti_prima = #E.punti(env)
    ok("F_SECONDO_CLIC", piano2.da_applicare == 0 and #piano2.saltati == 12,
       string.format("app=%d saltati=%d", piano2.da_applicare, #piano2.saltati))
    ok("F_NESSUNA_SCRITTURA", #E.punti(env) == punti_prima, nil)

    -- Undo: envelope creati devono sparire.
    local annullato, undo_err = M.annulla()
    local rimasti = 0
    for _, it in ipairs(items) do
        if E.take_envelope(reaper.GetActiveTake(it)) ~= nil then rimasti = rimasti + 1 end
    end
    ok("F_UNDO", annullato and rimasti == 0,
       "annullato=" .. tostring(annullato) .. " rimasti=" .. rimasti ..
       " err=" .. tostring(undo_err))
end

local function test_fade()
    local items = progetto.items
    selezione({items[1]})
    local s = assert(B.snapshot(items[1]))
    local ev = assert(B.eventi_da_regioni({s}))

    local piano0, err0 = M.pianifica({s}, ev, -12.0, 0.0, "take")
    ok("G_FADE_ZERO", piano0 == nil and tostring(err0):find("fade") ~= nil,
       tostring(err0))
    ok("G_FADE_ZERO_NESSUNA_SCRITTURA",
       E.take_envelope(B.risolvi_take(s)) == nil, nil)

    -- Regione a 2 ms dal bordo: il fade richiesto non ci sta.
    local id = reaper.AddProjectMarker2(0, true, 9.0 + 2.5 - 0.2, 9.0 + 2.5 - 0.002,
                                        "BCN: fiato", -1, 0)
    selezione({items[4]})
    local s2 = assert(B.snapshot(items[4]))
    local ev2 = assert(B.eventi_da_regioni({s2}))
    local piano2, err2 = M.pianifica({s2}, ev2, -12.0, 0.015, "take")
    ok("G_FADE_BORDO", piano2 == nil and tostring(err2):find("bordo") ~= nil,
       tostring(err2))
    reaper.DeleteProjectMarker(0, id, true)
end

local function test_automazione()
    -- items[2] = secondo item dell'array, posizione 3.0 s (non il terzo).
    local item = progetto.items[2]
    local env, _, err = E.crea_take_envelope(item, 0)
    if not env then
        ok("D_AUTOMAZIONE", false, "creazione envelope: " .. tostring(err))
        return
    end
    reaper.InsertEnvelopePoint(env, 0.2, 0.5, 0, 0.0, false, false)
    reaper.Envelope_SortPoints(env)
    local punti_prima = E.punti(env)

    selezione({item})
    local s = assert(B.snapshot(item))
    local ev = assert(B.eventi_da_regioni({s}))
    local piano, e2 = M.pianifica({s}, ev, -12.0, 0.015, "take")
    ok("D_RIFIUTO_AUTOMAZIONE", piano == nil and tostring(e2):find("automazione") ~= nil,
       tostring(e2))
    local punti_dopo = E.punti(env)
    local uguali = #punti_prima == #punti_dopo
    if uguali then
        for i = 1, #punti_prima do
            if not quasi(punti_prima[i].tempo, punti_dopo[i].tempo, 1e-6) or
               not quasi(punti_prima[i].valore, punti_dopo[i].valore, 1e-6) then
                uguali = false
            end
        end
    end
    ok("D_NESSUNA_MODIFICA", uguali, nil)
end

local function test_track()
    local n = reaper.CountTracks(0)
    reaper.InsertTrackAtIndex(n, true)
    local traccia = reaper.GetTrack(0, n) -- la traccia appena creata
    if not traccia then
        ok("TRACK_TRACCIA", false, "traccia non creata")
        return
    end
    reaper.GetSetMediaTrackInfo_String(traccia, "P_NAME", "P1 TRACK", true)
    local item = nuovo_item(traccia, media .. "/spot00.wav", 60.0, 2.0)
    local guid = reaper.GetTrackGUID(traccia)
    reaper.AddProjectMarker2(0, true, 60.6, 60.85, "BCN: fiato", -1, 0)

    local n_app, err = applica_tutto({item}, "track", -12.0, 0.015)
    ok("TRACK_APPLICA", n_app == 1, tostring(err))
    if n_app ~= 1 then return end
    local env = E.track_envelope(traccia)
    ok("TRACK_OWNER", env ~= nil and reaper.Envelope_GetParentTrack(env) == traccia, nil)
    ok("TRACK_GUID", reaper.GetTrackGUID(traccia) == guid, nil)
    local v = env and E.valore_attuale(env, 60.725) or nil
    ok("TRACK_DB", v ~= nil and quasi(db_da_ampiezza(v), -12.0, 0.2),
       "db=" .. tostring(v and db_da_ampiezza(v)))
    ok("TRACK_TAKE_INTATTA", E.take_envelope(reaper.GetActiveTake(item)) == nil, nil)
end

local function test_preflight()
    local items = progetto.items
    local t1 = progetto.traccia1
    local rate_item = nuovo_item(t1, media .. "/spot00.wav", 40.0, 2.0)
    if rate_item then
        reaper.SetMediaItemTakeInfo_Value(reaper.GetActiveTake(rate_item), "D_PLAYRATE", 1.25)
        selezione({rate_item})
        local s, err = B.snapshot(rate_item)
        ok("G_RATE_RIFIUTATO", s == nil and tostring(err):find("rate") ~= nil, tostring(err))
        reaper.DeleteTrackMediaItem(t1, rate_item)
    end
    local midi = reaper.CreateNewMIDIItemInProj(t1, 45.0, 47.0, false)
    if midi then
        selezione({midi})
        local s, err = B.snapshot(midi)
        ok("G_MIDI_RIFIUTATO", s == nil and tostring(err):find("MIDI") ~= nil, tostring(err))
        reaper.DeleteTrackMediaItem(t1, midi)
    end
    -- Regione che esce dall'item.
    local item = items[5]
    local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local id = reaper.AddProjectMarker2(0, true, pos + 2.0, pos + 3.0,
                                        "BCN: fiato", -1, 0)
    selezione({item})
    local s = assert(B.snapshot(item))
    local ev, err = B.eventi_da_regioni({s})
    ok("G_REGIONE_FUORI", ev == nil, tostring(err))
    reaper.DeleteProjectMarker(0, id, true)
end

local function test_undo_estraneo()
    -- Crea una voce Undo non BreathClick e verifica che Annulla non la tocchi.
    reaper.Undo_BeginBlock2(0)
    local id = reaper.AddProjectMarker2(0, false, 99.0, 0.0, "P1 test altra azione", -1, 0)
    reaper.Undo_EndBlock2(0, "P1 test: altra azione", -1)
    local annullato, err = M.annulla()
    local esito = not annullato and tostring(err):find("non e' di BreathClick") ~= nil
    ok("F_UNDO_ESTRANEO", esito, tostring(err))
    -- Pulisce la voce estranea senza usare M.annulla.
    if not annullato then pcall(reaper.Undo_DoUndo2, 0) end
    return esito
end

-- ---------------------------------------------------------------------------
--  Esecuzione
-- ---------------------------------------------------------------------------
local function esegui()
    riga("REAPER", reaper.GetAppVersion())
    riga("PROGETTO", reaper.GetProjectName(0, ""))

    local tracks = reaper.CountTracks(0)
    local items = reaper.CountMediaItems(0)
    local marker = reaper.CountProjectMarkers(0)
    local undo = reaper.Undo_CanUndo2 and reaper.Undo_CanUndo2(0) or nil
    local dirty = reaper.IsProjectDirty and reaper.IsProjectDirty(0) or false
    riga("TRACCE_INIZIALI", tracks)
    riga("ITEM_INIZIALI", items)
    riga("MARKER_INIZIALI", marker or 0)
    riga("UNDO_INIZIALE", tostring(undo))
    riga("PROGETTO_MODIFICATO", tostring(dirty))
    if tracks > 0 or items > 0 or (marker or 0) > 0 or undo or dirty then
        scrivi_report("RIFIUTATO")
        reaper.ShowMessageBox(
            "Il progetto non e' vuoto o ha modifiche non salvate.\n" ..
            "Apri un NUOVO progetto vuoto e rilancia il test.\n\n" ..
            "Nessuna modifica e' stata fatta. Report:\n" .. report_path,
            "BreathClick Next - P1 test", 0)
        return
    end

    local risposta = reaper.ShowMessageBox(
        "Il test creera' tracce e item sintetici in questo progetto NUOVO.\n" ..
        "Non salva il progetto e non tocca WAV originali.\n\n" ..
        "Continuare?", "BreathClick Next - P1 test", 4)
    if risposta ~= 6 then
        scrivi_report("ANNULLATO")
        return
    end

    local creato, errore = costruisci()
    if not creato then
        riga("ERRORE_COSTRUZIONE", tostring(errore))
        scrivi_report("ERRORE")
        return
    end
    progetto = creato
    riga("ITEM_CREATI", #progetto.items)
    riga("TRACCE_CREATE", reaper.CountTracks(0))

    test_principale()
    test_fade()
    test_automazione()
    test_track()
    test_preflight()
    test_undo_estraneo()

    scrivi_report(falliti > 0 and "FALLITO" or "COMPLETATO")
    reaper.ShowMessageBox(
        string.format("Test P1 completato.\nPassati: %d\nFalliti: %d\nSaltati: %d\n\n" ..
                      "Report:\n%s\n\nIl progetto NON e' stato salvato: chiudi senza salvare.",
                      passati, falliti, saltati, report_path),
        "BreathClick Next - P1 test", 0)
end

-- Punto di ingresso per i test di regressione dello script (Lupa/mock).
-- Non esegue nulla del progetto quando BCN_P1_TEST_NO_RUN e' vero.
if _G.BCN_P1_TEST_NO_RUN then
    return {
        verifica_applicazione = verifica_applicazione,
        test_undo_estraneo = test_undo_estraneo,
    }
end

local ok_esecuzione, errore_esecuzione = xpcall(esegui, function(e)
    return tostring(e) .. "\n" .. debug.traceback()
end)
if not ok_esecuzione then
    riga("ERRORE_ESECUZIONE", tostring(errore_esecuzione))
    falliti = falliti + 1
    scrivi_report("ERRORE")
end

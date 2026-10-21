-- ============================================================================
--  bcnext_edit.lua - piano di attenuazione, idempotenza, undo e verifica
--
--  Il piano viene costruito SEMPRE dalle regioni attuali del progetto: le
--  correzioni manuali dell'utente (bordi spostati, regioni cancellate o
--  aggiunte) hanno la precedenza. Non si applica mai un elenco salvato prima.
-- ============================================================================

local function cartella_di(percorso)
    return (percorso or ""):match("^(.*)[/\\][^/\\]*$") or "."
end

local qui = cartella_di(debug.getinfo(1, "S").source:sub(2))
local B = dofile(qui .. "/bcnext_core.lua")
local E = dofile(qui .. "/bcnext_envelope.lua")
local C = B.config

local M = {}

local SEZIONE_JOURNAL = "BCN_APPLIED"

-- ---------------------------------------------------------------------------
--  Journal: serve solo a impedire una doppia attenuazione. Non e' la verita'
--  del progetto: se i punti non ci sono piu', la voce viene considerata
--  scaduta e rimossa.
-- ---------------------------------------------------------------------------
function M.journal_leggi(chiave)
    if not reaper.GetProjExtState then return nil end
    local ok, valore = reaper.GetProjExtState(0, SEZIONE_JOURNAL, chiave)
    if ok == 0 or not valore or valore == "" then return nil end
    return valore
end

function M.journal_scrivi(chiave, valore)
    if reaper.SetProjExtState then
        reaper.SetProjExtState(0, SEZIONE_JOURNAL, chiave, valore)
    end
end

function M.journal_cancella(chiave)
    if reaper.SetProjExtState then
        reaper.SetProjExtState(0, SEZIONE_JOURNAL, chiave, "")
    end
end

local function journal_db_fade(valore)
    if not valore then return nil end
    local db, fade = valore:match("^([%-%d%.]+)|([%-%d%.]+)")
    return tonumber(db), tonumber(fade)
end

-- ---------------------------------------------------------------------------
--  Controlli di sovrapposizione
-- ---------------------------------------------------------------------------
local function item_bersaglio_set(snapshots)
    local set = {}
    for _, s in ipairs(snapshots) do set[tostring(s.item)] = true end
    return set
end

local function item_non_bersaglio_sovrapposto(s, da, a, bersagli)
    local traccia = s.traccia
    local n = reaper.CountTrackMediaItems(traccia)
    for i = 0, n - 1 do
        local item = reaper.GetTrackMediaItem(traccia, i)
        if item ~= s.item and not bersagli[tostring(item)] then
            local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
            local lun = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
            if pos < a - C.eps and pos + lun > da + C.eps then
                return item
            end
        end
    end
    return nil
end

local function item_target_sovrapposti(snapshots)
    for i = 1, #snapshots do
        for j = i + 1, #snapshots do
            local a, b = snapshots[i], snapshots[j]
            if a.traccia_guid == b.traccia_guid then
                if a.pos < b.fine - C.eps and b.pos < a.fine - C.eps then
                    return a, b
                end
            end
        end
    end
    return nil, nil
end

-- ---------------------------------------------------------------------------
--  Piano
-- ---------------------------------------------------------------------------
function M.pianifica(snapshots, eventi, db, fade, motore)
    motore = motore or C.motore_envelope
    if motore ~= "take" and motore ~= "track" then
        return nil, "motore envelope non valido: " .. tostring(motore)
    end
    if type(db) ~= "number" or db > 0 or db < -60 then
        return nil, "attenuazione fuori intervallo (-60..0 dB)"
    end
    if type(fade) ~= "number" or fade < 0 or fade > 0.5 then
        return nil, "fade fuori intervallo (0..500 ms)"
    end
    if #snapshots == 0 then return nil, "nessun item selezionato" end
    if #eventi == 0 then return nil, "nessun respiro da applicare" end

    local bersagli = item_bersaglio_set(snapshots)
    local gruppi = {}

    -- Raggruppa per item, nell'ordine degli snapshot.
    for _, s in ipairs(snapshots) do
        local gruppo = { snapshot = s, eventi = {}, motore = motore }
        for _, e in ipairs(eventi) do
            if e.snapshot == s then gruppo.eventi[#gruppo.eventi + 1] = e end
        end
        if #gruppo.eventi > 0 then
            table.sort(gruppo.eventi, function(a, b)
                if a.inizio == b.inizio then return a.fine < b.fine end
                return a.inizio < b.inizio
            end)
            gruppi[#gruppi + 1] = gruppo
        end
    end

    if motore == "track" then
        local a, b = item_target_sovrapposti(snapshots)
        if a then
            return nil, "con il motore track due item bersaglio si sovrappongono: " ..
                        "seleziona item separati o usa il motore take"
        end
    end

    local piano = {
        db = db,
        fade = fade,
        motore = motore,
        gruppi = gruppi,
        totale = #eventi,
        saltati = {},
        da_applicare = 0,
    }

    for _, gruppo in ipairs(gruppi) do
        local s = gruppo.snapshot
        local ok, motivo = B.verifica_snapshot(s)
        if not ok then return nil, motivo end

        -- Fade calcolati e controllo che non si accavallino.
        local precedente = nil
        for _, evento in ipairs(gruppo.eventi) do
            evento.fade_eff = B.fade_effettivo(evento, fade)
            if evento.fine - evento.inizio < C.eps then
                return nil, "respiro troppo breve nell'item a " ..
                            B.formatta_tempo(evento.inizio)
            end
            if evento.inizio < s.pos - C.eps or evento.fine > s.fine + C.eps then
                return nil, "un respiro esce dall'item: correggi i bordi della regione"
            end
            if precedente then
                local limite = precedente.fine + precedente.fade_eff
                if evento.inizio - evento.fade_eff < limite - C.eps then
                    return nil, string.format(
                        "due respiri (%.3f e %.3f) hanno fade sovrapposti: " ..
                        "avvicina o separa le regioni",
                        precedente.inizio, evento.inizio)
                end
            end
            precedente = evento
        end

        -- Envelope del gruppo.
        local env = nil
        local needs_create = false
        if motore == "take" then
            local take = B.risolvi_take(s)
            if not take then return nil, "take non trovata: rifai l'anteprima" end
            env = E.take_envelope(take)
            needs_create = (env == nil)
        else
            env = E.track_envelope(s.traccia)
            needs_create = (env == nil)
        end

        if env then
            if E.ha_automation_items(env) then
                return nil, "l'envelope contiene automation item: non supportato in P1"
            end
        end

        gruppo.env = env
        gruppo.needs_create = needs_create
        gruppo.eventi_piano = {}

        for _, evento in ipairs(gruppo.eventi) do
            local pre = evento.inizio - evento.fade_eff
            local post = evento.fine + evento.fade_eff
            local a_env = B.tempo_envelope(s, evento.inizio, motore)
            local b_env = B.tempo_envelope(s, evento.fine, motore)
            local pre_env = a_env - evento.fade_eff
            local post_env = b_env + evento.fade_eff

            -- Nessun item non bersaglio sulla stessa traccia.
            local intruso = item_non_bersaglio_sovrapposto(s, pre, post, bersagli)
            if intruso then
                local nome = reaper.GetTakeName and
                             reaper.GetTakeName(reaper.GetActiveTake(intruso)) or "item"
                return nil, string.format(
                    "l'item '%s' sulla stessa traccia si sovrappone a %s-%s: " ..
                    "attenuerebbe anche lui", tostring(nome),
                    B.formatta_tempo(pre), B.formatta_tempo(post))
            end

            if env then
                local punti = E.punti_nel_range(env, pre_env + C.eps, post_env - C.eps)
                for _, p in ipairs(punti) do
                    if not B.vicino(p.tempo, pre_env, C.eps) and
                       not B.vicino(p.tempo, a_env, C.eps) and
                       not B.vicino(p.tempo, b_env, C.eps) and
                       not B.vicino(p.tempo, post_env, C.eps) then
                        return nil, string.format(
                            "automazione gia' presente a %s: non viene modificata",
                            B.formatta_tempo(evento.inizio))
                    end
                end
            end

            local chiave = B.chiave_evento(evento)
            local vecchio = M.journal_leggi(chiave)
            local salta = false
            if vecchio then
                local presente = false
                if env then
                    local esistenti = E.punti_nel_range(env, pre_env - C.eps,
                                                        post_env + C.eps)
                    local attesi = evento.fade_eff > 0 and 4 or 2
                    presente = (#esistenti >= attesi)
                end
                if presente then
                    local old_db, old_fade = journal_db_fade(vecchio)
                    if old_db and (math.abs(old_db - db) > 0.001 or
                                   math.abs((old_fade or fade) - fade) > 0.001) then
                        return nil, string.format(
                            "un respiro a %s e' gia' stato attenuato a %.1f dB: " ..
                            "annulla prima di riapplicare con valori diversi",
                            B.formatta_tempo(evento.inizio), old_db)
                    end
                    salta = true
                else
                    -- Voce scaduta (Ctrl+Z, envelope ricreato, ...): si puo'
                    -- riapplicare con valori diversi.
                    M.journal_cancella(chiave)
                end
            end

            if salta then
                piano.saltati[#piano.saltati + 1] = evento
            else
                gruppo.eventi_piano[#gruppo.eventi_piano + 1] = {
                    evento = evento,
                    chiave = chiave,
                    pre = pre,
                    post = post,
                    fade_eff = evento.fade_eff,
                    a_env = a_env,
                    b_env = b_env,
                    pre_env = pre_env,
                    post_env = post_env,
                }
                piano.da_applicare = piano.da_applicare + 1
            end
        end

        if #gruppo.eventi_piano == 0 then gruppo.inutile = true end
    end

    return piano
end

-- ---------------------------------------------------------------------------
--  Applicazione
-- ---------------------------------------------------------------------------
local function ripristina(gruppi)
    local errori = {}
    for i = #gruppi, 1, -1 do
        local g = gruppi[i]
        local s = g.snapshot
        if g.motore == "take" then
            if s.chunk_rollback then
                if not reaper.SetItemStateChunk(s.item, s.chunk_rollback, false) then
                    errori[#errori + 1] = "item " .. tostring(s.item)
                end
            end
        else
            if s.chunk_rollback_traccia then
                if not reaper.SetTrackStateChunk(s.traccia, s.chunk_rollback_traccia, false) then
                    errori[#errori + 1] = "traccia " .. tostring(s.traccia)
                end
            end
        end
    end
    return #errori == 0, table.concat(errori, ", ")
end

function M.applica(piano)
    if not piano then return 0, "piano mancante" end
    if piano.da_applicare == 0 then
        if #piano.saltati > 0 then
            return 0, "tutti i respiri risultano gia' applicati: nessuna modifica"
        end
        return 0, "nessun respiro da applicare"
    end

    -- Fotografia per il rollback esplicito: non ci si fida del solo blocco
    -- Undo, che puo' non coprire tutto in caso di errore a meta'.
    for _, g in ipairs(piano.gruppi) do
        if #g.eventi_piano > 0 then
            local s = g.snapshot
            if g.motore == "take" then
                local chunk, err = B.leggi_chunk_item(s.item)
                if not chunk then return 0, "preflight: " .. tostring(err) end
                s.chunk_rollback = chunk
            else
                local chunk, err = B.leggi_chunk_traccia(s.traccia)
                if not chunk then return 0, "preflight: " .. tostring(err) end
                s.chunk_rollback_traccia = chunk
            end
        end
    end

    local applicati = 0
    local dettagli = {}
    local iniziato = false
    local ok, errore = xpcall(function()
        reaper.Undo_BeginBlock2(0)
        iniziato = true
        reaper.PreventUIRefresh(1)

        for _, g in ipairs(piano.gruppi) do
            if #g.eventi_piano > 0 then
                local s = g.snapshot
                local ok_snap, motivo = B.verifica_snapshot(s)
                if not ok_snap then error(motivo) end

                local env = nil
                if g.motore == "take" then
                    local take = B.risolvi_take(s)
                    if not take then error("take non trovata") end
                    env = E.take_envelope(take)
                    if not env then
                        local nuovo_env, nuova_take, err = E.crea_take_envelope(
                            s.item, s.indice_take)
                        if not nuovo_env then
                            error("creazione take envelope fallita: " .. tostring(err))
                        end
                        env = nuovo_env
                        if nuova_take then s.take = nuova_take end
                    end
                else
                    env = E.track_envelope(s.traccia)
                    if not env then
                        local nuovo_env, err = E.crea_track_envelope(s.traccia)
                        if not nuovo_env then
                            error("creazione track envelope fallita: " .. tostring(err))
                        end
                        env = nuovo_env
                    end
                end

                for _, ep in ipairs(g.eventi_piano) do
                    local punti, err = E.attenua(env, ep.a_env, ep.b_env,
                                                 piano.db, ep.fade_eff)
                    if not punti then error(err) end
                    local valido, messaggio = E.verifica_attenuazione(env, punti)
                    if not valido then error("verifica fallita: " .. tostring(messaggio)) end
                    ep.piano_env = punti
                    applicati = applicati + 1
                    dettagli[#dettagli + 1] = {
                        evento = ep.evento,
                        guadagno = B.guadagno_a_db(punti.fattore),
                    }
                end
            end
        end
    end, function(e)
        return tostring(e) .. "\n" .. debug.traceback()
    end)

    if not ok then
        pcall(reaper.PreventUIRefresh, -1)
        local ripristinato, errore_ripristino = true, ""
        if iniziato then
            ripristinato, errore_ripristino = ripristina(piano.gruppi)
            pcall(reaper.Undo_EndBlock2, 0,
                  "BreathClick Next: operazione interrotta", -1)
        end
        if not ripristinato then
            if reaper.Undo_DoUndo2 then pcall(reaper.Undo_DoUndo2, 0) end
        end
        pcall(reaper.UpdateArrange)
        local messaggio = "Operazione annullata: " .. tostring(errore)
        if not ripristinato then
            messaggio = messaggio .. "\nRipristino incompleto (" .. errore_ripristino ..
                        "): usa Ctrl+Z e controlla il progetto."
        else
            messaggio = messaggio .. "\nIl progetto e' stato ripristinato."
        end
        return 0, messaggio
    end

    pcall(reaper.PreventUIRefresh, -1)
    reaper.Undo_EndBlock2(0, string.format(
        "BreathClick Next: attenua %d respiri (%.1f dB)", applicati, piano.db), -1)
    pcall(reaper.UpdateArrange)

    -- Il journal si scrive SOLO dopo il successo.
    for _, g in ipairs(piano.gruppi) do
        for _, ep in ipairs(g.eventi_piano or {}) do
            if ep.piano_env then
                M.journal_scrivi(ep.chiave, string.format("%.4f|%.4f|%s|%.6f",
                    piano.db, ep.fade_eff, g.motore, os.time()))
            end
        end
    end

    return applicati, nil, dettagli
end

function M.annulla()
    if not reaper.Undo_DoUndo2 then return false, "Undo non disponibile" end
    local ok, risultato = pcall(reaper.Undo_DoUndo2, 0)
    if not ok then return false, tostring(risultato) end
    if risultato == 0 then return false, "niente da annullare" end
    return true, nil
end

-- Analisi di sola lettura: utile al pannello prima di mostrare "Applica".
function M.riepilogo(piano)
    if not piano then return "nessun piano" end
    local righe = {
        string.format("%d respiri, %d da applicare, %d gia' applicati, %.1f dB, fade %.0f ms",
            piano.totale, piano.da_applicare, #piano.saltati, piano.db, piano.fade * 1000.0)
    }
    return table.concat(righe, "\n")
end

return M

-- ============================================================================
--  bcnext_edit.lua - piano di attenuazione, idempotenza, undo e verifica
--
--  P1 e' volutamente conservativo:
--   * il piano e' di sola lettura (non scrive journal, non cambia selezione);
--   * se l'envelope contiene automazione preesistente, si rifiuta;
--   * l'idempotenza si basa sui 4 punti esatti scritti da P1, non su un
--     journal esterno che potrebbe non essere annullato insieme all'operazione;
--   * "Annulla" agisce solo se l'ultima operazione Undo e' di BreathClick Next;
--   * fade nullo non e' ammesso: eviterebbe un ritorno a 1.0 dopo il respiro.
-- ============================================================================

local function cartella_di(percorso)
    return (percorso or ""):match("^(.*)[/\\][^/\\]*$") or "."
end

local qui = cartella_di(debug.getinfo(1, "S").source:sub(2))
local B = dofile(qui .. "/bcnext_core.lua")
local E = dofile(qui .. "/bcnext_envelope.lua")
local C = B.config

local M = {}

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
--  Piano (sola lettura)
-- ---------------------------------------------------------------------------
function M.pianifica(snapshots, eventi, db, fade, motore)
    motore = motore or C.motore_envelope
    if motore ~= "take" and motore ~= "track" then
        return nil, "motore envelope non valido: " .. tostring(motore)
    end
    if type(db) ~= "number" or db > 0 or db < -60 then
        return nil, "attenuazione fuori intervallo (-60..0 dB)"
    end
    if type(fade) ~= "number" or fade < C.fade_min_sec or fade > C.fade_max_sec then
        return nil, string.format(
            "fade fuori intervallo (%.0f..%.0f ms); fade 0 non e' ammesso",
            C.fade_min_sec * 1000.0, C.fade_max_sec * 1000.0)
    end
    if #snapshots == 0 then return nil, "nessun item selezionato" end
    if #eventi == 0 then return nil, "nessun respiro da applicare" end

    local bersagli = item_bersaglio_set(snapshots)
    local gruppi = {}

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

        local precedente = nil
        for _, evento in ipairs(gruppo.eventi) do
            local fade_eff, errore_fade = B.limiti_fade(evento, fade)
            if not fade_eff then
                return nil, string.format("respiro a %s: %s",
                    B.formatta_tempo(evento.inizio), tostring(errore_fade))
            end
            evento.fade_eff = fade_eff
            if evento.fine - evento.inizio < C.eps then
                return nil, "respiro troppo breve nell'item a " ..
                            B.formatta_tempo(evento.inizio)
            end
            if evento.inizio < s.pos - C.eps or evento.fine > s.fine + C.eps then
                return nil, "un respiro esce dall'item: correggi i bordi della regione"
            end
            if precedente then
                local limite = precedente.fine + precedente.fade_eff
                if evento.inizio - evento.fade_eff < limite + C.eps then
                    return nil, string.format(
                        "due respiri (%.3f e %.3f) hanno fade sovrapposti: " ..
                        "avvicina o separa le regioni",
                        precedente.inizio, evento.inizio)
                end
            end
            precedente = evento
        end

        local env = nil
        if motore == "take" then
            local take = B.risolvi_take(s)
            if not take then return nil, "take non trovata: rifai l'anteprima" end
            if reaper.GetActiveTake(s.item) ~= take then
                return nil, "la take attiva e' cambiata: rifai l'anteprima"
            end
            env = E.take_envelope(take)
        else
            env = E.track_envelope(s.traccia)
        end

        local eventi_piano = {}
        local eventi_saltati = {}
        if env then
            local okstato, messaggio_stato = E.stato_envelope(env)
            if not okstato then return nil, messaggio_stato end
            local applicati = {}
            for _, evento in ipairs(gruppo.eventi) do
                local a_env = B.tempo_envelope(s, evento.inizio, motore)
                local b_env = B.tempo_envelope(s, evento.fine, motore)
                local pre_env = a_env - evento.fade_eff
                local post_env = b_env + evento.fade_eff
                if E.evento_applicato(env, pre_env, a_env, b_env, post_env,
                                      B.db_a_guadagno(db)) then
                    applicati[#applicati + 1] = evento
                end
            end
            local punti_totali = #E.punti(env)
            local attesi_totali = 4 * #gruppo.eventi
            if #applicati == #gruppo.eventi and punti_totali == attesi_totali then
                for _, evento in ipairs(gruppo.eventi) do
                    piano.saltati[#piano.saltati + 1] = evento
                    eventi_saltati[#eventi_saltati + 1] = evento
                end
            elseif punti_totali > 0 then
                return nil, "l'envelope contiene automazione o punti non riconosciuti: " ..
                            "P1 non modifica automazioni preesistenti. " ..
                            "Annulla l'operazione o usa un item pulito."
            end
        end

        gruppo.env = env
        gruppo.eventi_piano = {}
        if #eventi_saltati < #gruppo.eventi then
            for _, evento in ipairs(gruppo.eventi) do
                local a_env = B.tempo_envelope(s, evento.inizio, motore)
                local b_env = B.tempo_envelope(s, evento.fine, motore)
                local pre_env = a_env - evento.fade_eff
                local post_env = b_env + evento.fade_eff
                if motore == "take" then
                    if pre_env < -C.eps or post_env > s.len + C.eps then
                        return nil, "i punti del take envelope uscirebbero dall'item"
                    end
                end

                if motore == "track" then
                    local intruso = item_non_bersaglio_sovrapposto(
                        s, evento.inizio - evento.fade_eff,
                        evento.fine + evento.fade_eff, bersagli)
                    if intruso then
                        return nil, string.format(
                            "l'item sulla stessa traccia si sovrappone a %s-%s: " ..
                            "il track envelope attenuerebbe anche lui",
                            B.formatta_tempo(evento.inizio - evento.fade_eff),
                            B.formatta_tempo(evento.fine + evento.fade_eff))
                    end
                end

                eventi_piano[#eventi_piano + 1] = {
                    evento = evento,
                    pre = pre_env,
                    a_env = a_env,
                    b_env = b_env,
                    post = post_env,
                    fade_eff = evento.fade_eff,
                }
            end
        end
        gruppo.eventi_piano = eventi_piano
        piano.da_applicare = piano.da_applicare + #eventi_piano
    end

    return piano
end

-- ---------------------------------------------------------------------------
--  Applicazione transazionale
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

    -- Fotografia per il rollback esplicito. Sono solo letture.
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
                    if reaper.GetActiveTake(s.item) ~= take then
                        error("la take attiva e' cambiata")
                    end
                    env = E.take_envelope(take)
                    if not env then
                        local nuovo_env, nuova_take, err =
                            E.crea_take_envelope(s.item, s.indice_take)
                        if not nuovo_env then
                            error("creazione take envelope fallita: " .. tostring(err))
                        end
                        if nuova_take and nuova_take ~= take then
                            error("la creazione ha cambiato la take: P1 si ferma")
                        end
                        env = nuovo_env
                    end
                    local parent = reaper.Envelope_GetParentTake and
                                   reaper.Envelope_GetParentTake(env) or nil
                    if not parent or parent ~= take then
                        error("l'envelope non appartiene alla take attesa")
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
                    local parent = reaper.Envelope_GetParentTrack and
                                   reaper.Envelope_GetParentTrack(env) or nil
                    if not parent or parent ~= s.traccia then
                        error("l'envelope non appartiene alla traccia attesa")
                    end
                end

                local lista = {}
                for _, ep in ipairs(g.eventi_piano) do
                    lista[#lista + 1] = {
                        pre = ep.pre,
                        a = ep.a_env,
                        b = ep.b_env,
                        post = ep.post,
                        fade = ep.fade_eff,
                        db = piano.db,
                    }
                end
                local pians, err = E.attenua_eventi(env, lista)
                if not pians then error("scrittura envelope fallita: " .. tostring(err)) end
                if #pians ~= #g.eventi_piano then
                    error("numero di piani envelope incoerente")
                end
                for i, ep in ipairs(g.eventi_piano) do
                    ep.piano_env = pians[i]
                    applicati = applicati + 1
                    dettagli[#dettagli + 1] = {
                        evento = ep.evento,
                        guadagno = B.guadagno_a_db(pians[i].fattore),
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
            -- Ultima risorsa: l'entry Undo e' quella appena chiusa. Non si usa
            -- un Undo generico se il blocco non e' stato aperto.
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
    return applicati, nil, dettagli
end

-- Annulla SOLO se l'ultima operazione e' di BreathClick Next.
function M.annulla()
    if not reaper.Undo_CanUndo2 or not reaper.Undo_DoUndo2 then
        return false, "Undo non disponibile"
    end
    local descrizione = reaper.Undo_CanUndo2(0)
    if type(descrizione) ~= "string" or descrizione == "" then
        return false, "niente da annullare"
    end
    if not descrizione:find("BreathClick Next", 1, true) then
        return false, "l'ultima operazione non e' di BreathClick Next: " ..
                      "non viene annullata"
    end
    local ok, risultato = pcall(reaper.Undo_DoUndo2, 0)
    if not ok then return false, tostring(risultato) end
    if risultato == 0 then return false, "niente da annullare" end
    return true, nil
end

function M.riepilogo(piano)
    if not piano then return "nessun piano" end
    return string.format(
        "%d respiri, %d da applicare, %d gia' applicati, %.1f dB, fade %.0f ms",
        piano.totale, piano.da_applicare, #piano.saltati, piano.db, piano.fade * 1000.0)
end

return M

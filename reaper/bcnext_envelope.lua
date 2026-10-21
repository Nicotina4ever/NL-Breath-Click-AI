-- ============================================================================
--  bcnext_envelope.lua - lettura, creazione e scrittura degli envelope
--
--  Regole:
--   * take envelope: punti relativi all'inizio dell'item (non al file);
--   * track envelope: punti in tempo di progetto;
--   * i valori letti/scritti passano da ScaleTo/FromEnvelopeMode;
--   * un'automazione gia' presente nell'intervallo NON viene appiattita:
--     si rifiuta, oppure si combinano i punti di bordo con il valore
--     originale letto dall'envelope.
-- ============================================================================

local function cartella_di(percorso)
    return (percorso or ""):match("^(.*)[/\\][^/\\]*$") or "."
end

local qui = cartella_di(debug.getinfo(1, "S").source:sub(2))
local B = dofile(qui .. "/bcnext_core.lua")
local C = B.config

local E = {}

-- ---------------------------------------------------------------------------
--  Selezione: le azioni native lavorano sull'item/traccia selezionati.
--  Si salva e si ripristina la selezione dell'utente.
-- ---------------------------------------------------------------------------
local function salva_selezione()
    local sel = {items = {}, tracks = {}}
    for i = 0, reaper.CountSelectedMediaItems(0) - 1 do
        sel.items[#sel.items + 1] = reaper.GetSelectedMediaItem(0, i)
    end
    for i = 0, reaper.CountSelectedTracks(0) - 1 do
        sel.tracks[#sel.tracks + 1] = reaper.GetSelectedTrack(0, i)
    end
    return sel
end

local function ripristina_selezione(sel)
    reaper.SelectAllMediaItems(0, false)
    for _, item in ipairs(sel.items or {}) do
        reaper.SetMediaItemSelected(item, true)
    end
    local correnti = {}
    for i = 0, reaper.CountSelectedTracks(0) - 1 do
        correnti[#correnti + 1] = reaper.GetSelectedTrack(0, i)
    end
    for _, traccia in ipairs(correnti) do
        reaper.SetTrackSelected(traccia, false)
    end
    for _, traccia in ipairs(sel.tracks or {}) do
        reaper.SetTrackSelected(traccia, true)
    end
end

-- ---------------------------------------------------------------------------
--  Envelope esistenti
-- ---------------------------------------------------------------------------
function E.take_envelope(take)
    if not take then return nil end
    if not reaper.APIExists or not reaper.APIExists("GetTakeEnvelopeByName") then
        return nil
    end
    return reaper.GetTakeEnvelopeByName(take, "Volume")
end

function E.track_envelope(traccia)
    if not traccia then return nil end
    if not reaper.APIExists or not reaper.APIExists("GetTrackEnvelopeByName") then
        return nil
    end
    return reaper.GetTrackEnvelopeByName(traccia, "Volume")
end

function E.nome(env)
    if not env then return "" end
    if reaper.GetEnvelopeName then
        local a, b = reaper.GetEnvelopeName(env, "")
        return type(a) == "string" and a or (b or "")
    end
    return "Volume"
end

function E.padre_take(env)
    if reaper.Envelope_GetParentTake then
        local take = reaper.Envelope_GetParentTake(env)
        if take then return take, "take" end
    end
    return nil, nil
end

function E.padre_traccia(env)
    if reaper.Envelope_GetParentTrack then
        local traccia = reaper.Envelope_GetParentTrack(env)
        if traccia then return traccia, "track" end
    end
    return nil, nil
end

-- ---------------------------------------------------------------------------
--  Creazione di un take volume envelope
--
--  GetTakeEnvelopeByName NON crea un envelope mancante: restituisce nil.
--  Si usa l'azione nativa di REAPER (40693, "Presa: Envelope della presa
--  volume. On/off"), che e' l'unico modo ufficiale senza SWS. Il chunk
--  <VOLENV2> inserito a mano non e' stato accettato da REAPER 7.82: non si
--  usa come scorciatoia.
-- ---------------------------------------------------------------------------
function E.crea_take_envelope(item, indice_take)
    if not item then return nil, nil, "item non valido" end
    local take = reaper.GetMediaItemTake(item, indice_take) or reaper.GetActiveTake(item)
    if not take then return nil, nil, "l'item non ha una take attiva" end

    local esistente = E.take_envelope(take)
    if esistente then return esistente, take, nil end

    local sel = salva_selezione()
    reaper.SelectAllMediaItems(0, false)
    reaper.SetMediaItemSelected(item, true)
    -- Modalita' 1 = focus sull'item; l'azione lavora sulla take attiva.
    pcall(reaper.SetCursorContext, 1)
    reaper.Main_OnCommand(C.azione_take_volume, 0)
    ripristina_selezione(sel)

    take = reaper.GetMediaItemTake(item, indice_take) or reaper.GetActiveTake(item)
    if not take then return nil, nil, "take non ritrovata dopo la creazione del take envelope" end
    local env = E.take_envelope(take)
    if not env then
        return nil, take, "REAPER non ha creato il take volume envelope " ..
                          "(azione " .. tostring(C.azione_take_volume) .. ")"
    end
    return env, take, nil
end

-- ---------------------------------------------------------------------------
--  Creazione di un track volume envelope (ripiego)
-- ---------------------------------------------------------------------------
function E.crea_track_envelope(traccia)
    if not traccia then return nil, "traccia non valida" end
    local esistente = E.track_envelope(traccia)
    if esistente then return esistente, nil end

    local sel = salva_selezione()
    reaper.SetOnlyTrackSelected(traccia)
    pcall(reaper.SetCursorContext, 0)
    reaper.Main_OnCommand(C.azione_track_volume, 0)
    ripristina_selezione(sel)

    local env = E.track_envelope(traccia)
    if not env then
        return nil, "REAPER non ha creato il track volume envelope " ..
                    "(azione " .. tostring(C.azione_track_volume) .. ")"
    end
    return env, nil
end

-- ---------------------------------------------------------------------------
--  Valori e scaling
-- ---------------------------------------------------------------------------
function E.scaling(env)
    if reaper.GetEnvelopeScalingMode then
        return reaper.GetEnvelopeScalingMode(env) or 0
    end
    return 0
end

local function da_envelope(env, valore)
    local modo = E.scaling(env)
    if reaper.ScaleFromEnvelopeMode then
        local ok, reale = pcall(reaper.ScaleFromEnvelopeMode, modo, valore)
        if ok and type(reale) == "number" then return reale end
    end
    return valore
end

local function a_envelope(env, valore)
    local modo = E.scaling(env)
    if reaper.ScaleToEnvelopeMode then
        local ok, scritto = pcall(reaper.ScaleToEnvelopeMode, modo, valore)
        if ok and type(scritto) == "number" then return scritto end
    end
    return valore
end

function E.punti(env)
    local punti = {}
    if not env then return punti end
    local n = reaper.CountEnvelopePoints(env)
    for i = 0, n - 1 do
        local ok, tempo, valore, forma, tensione, selezionato =
            reaper.GetEnvelopePoint(env, i)
        if ok then
            punti[#punti + 1] = {
                indice = i,
                tempo = tempo,
                valore = valore,
                valore_reale = da_envelope(env, valore),
                forma = forma or 0,
                tensione = tensione or 0,
                selezionato = selezionato or false,
            }
        end
    end
    table.sort(punti, function(a, b) return a.tempo < b.tempo end)
    return punti
end

function E.valore_attuale(env, tempo)
    if not env then return nil end
    -- Si interpola dai punti invece di usare Envelope_Evaluate: per un take
    -- envelope non e' documentato in modo univoco se il tempo sia quello
    -- dell'item o quello della sorgente. I punti che leggiamo con
    -- GetEnvelopePoint sono nella stessa coordinata che usiamo per scrivere,
    -- quindi l'interpolazione e' coerente in entrambi i casi.
    local punti = E.punti(env)
    if #punti == 0 then return 1.0 end
    if tempo <= punti[1].tempo then return punti[1].valore_reale end
    for i = 2, #punti do
        if tempo <= punti[i].tempo then
            local a, b = punti[i - 1], punti[i]
            local dt = b.tempo - a.tempo
            if dt <= 1e-12 then return b.valore_reale end
            local t = (tempo - a.tempo) / dt
            return a.valore_reale + (b.valore_reale - a.valore_reale) * t
        end
    end
    return punti[#punti].valore_reale
end

function E.punti_nel_range(env, da, a, eps)
    local trovati = {}
    eps = eps or C.eps
    for _, p in ipairs(E.punti(env)) do
        if p.tempo >= da - eps and p.tempo <= a + eps then
            trovati[#trovati + 1] = p
        end
    end
    return trovati
end

function E.ha_automation_items(env)
    if reaper.CountAutomationItems then
        return (reaper.CountAutomationItems(env) or 0) > 0
    end
    return false
end

-- ---------------------------------------------------------------------------
--  Scrittura dei punti
-- ---------------------------------------------------------------------------
local function inserisci(env, tempo, valore_reale)
    local valore = a_envelope(env, valore_reale)
    return reaper.InsertEnvelopePoint(env, tempo, valore, 0, 0.0, false, false)
end

-- Inserisce 4 punti (2 se fade = 0):
--   pre   -> guadagno originale
--   inizio-> guadagno originale * fattore
--   fine  -> guadagno originale * fattore
--   post  -> guadagno originale
-- Il valore originale viene LETTO dall'envelope, non assunto 1.0.
--
-- Se dentro l'intervallo c'e' gia' un punto dell'utente, l'operazione si
-- ferma: appiattire una curva esistente non e' un effetto collaterale
-- accettabile. I punti esattamente ai bordi sono ammessi solo se sono quelli
-- che stiamo per scrivere (la funzione li sostituisce/duplica in modo sicuro
-- con InsertEnvelopePoint).
function E.attenua(env, inizio_env, fine_env, db, fade)
    if not env then return nil, "envelope non valido" end
    if fine_env <= inizio_env then return nil, "intervallo non valido" end
    if db > 0 or db < -60 then return nil, "attenuazione fuori intervallo (-60..0 dB)" end
    if fade < 0 then fade = 0 end

    local fattore = B.db_a_guadagno(db)
    local pre = math.max(0.0, inizio_env - fade)
    local post = fine_env + fade

    local pre_val = E.valore_attuale(env, pre) or 1.0
    local inizio_val = E.valore_attuale(env, inizio_env) or 1.0
    local fine_val = E.valore_attuale(env, fine_env) or 1.0
    local post_val = E.valore_attuale(env, post) or 1.0
    local centro_val = E.valore_attuale(env, (inizio_env + fine_env) * 0.5) or 1.0

    -- Controllo PRIMA di scrivere: nessun punto dell'utente dentro la zona.
    -- I punti ai bordi sono tollerati solo se coincidono con i tempi che
    -- stiamo per scrivere (verranno sostituiti/affiancati da REAPER).
    local esistenti = E.punti_nel_range(env, pre + C.eps, post - C.eps)
    local bordi = 0
    for _, p in ipairs(esistenti) do
        local su_bordo = B.vicino(p.tempo, pre, C.eps) or
                         B.vicino(p.tempo, inizio_env, C.eps) or
                         B.vicino(p.tempo, fine_env, C.eps) or
                         B.vicino(p.tempo, post, C.eps)
        if not su_bordo then bordi = bordi + 1 end
    end
    if bordi > 0 then
        return nil, "automazione gia' presente nell'intervallo: non viene modificata"
    end

    local inseriti = {}
    local function aggiungi(tempo, valore)
        if not inserisci(env, tempo, valore) then
            error("InsertEnvelopePoint fallita a " .. tostring(tempo))
        end
        inseriti[#inseriti + 1] = { tempo = tempo, valore = valore }
    end

    aggiungi(pre, pre_val)
    aggiungi(inizio_env, inizio_val * fattore)
    aggiungi(fine_env, fine_val * fattore)
    if fade > 0 then aggiungi(post, post_val) end

    if not reaper.Envelope_SortPoints(env) then
        return nil, "Envelope_SortPoints fallita"
    end

    return {
        fattore = fattore,
        fade = fade,
        pre = pre,
        inizio = inizio_env,
        fine = fine_env,
        post = post,
        pre_val = pre_val,
        inizio_val = inizio_val,
        fine_val = fine_val,
        post_val = post_val,
        centro_val = centro_val,
        punti = inseriti,
    }
end

-- Verifica che, dopo la scrittura, il guadagno al centro del respiro sia
-- davvero quello atteso e che i bordi non siano stati alterati.
function E.verifica_attenuazione(env, piano, tol_db)
    tol_db = tol_db or C.tolleranza_db
    local centro = (piano.inizio + piano.fine) * 0.5
    local atteso = piano.centro_val * piano.fattore
    local valore = E.valore_attuale(env, centro)
    if not valore or valore <= 0 then
        return false, "guadagno illeggibile al centro del respiro"
    end
    if atteso > 0 then
        local errore_db = math.abs(B.guadagno_a_db(valore / atteso))
        if errore_db > tol_db then
            return false, string.format(
                "guadagno al centro %.2f dB invece di %.2f dB (errore %.2f dB)",
                B.guadagno_a_db(valore), B.guadagno_a_db(atteso), errore_db)
        end
    end

    local pre = E.valore_attuale(env, piano.pre)
    local post = E.valore_attuale(env, piano.post)
    if pre and piano.pre_val > 0 then
        local errore = math.abs(B.guadagno_a_db(pre / piano.pre_val))
        if errore > tol_db then
            return false, string.format("bordo iniziale alterato di %.2f dB", errore)
        end
    end
    if post and piano.post_val > 0 then
        local errore = math.abs(B.guadagno_a_db(post / piano.post_val))
        if errore > tol_db then
            return false, string.format("bordo finale alterato di %.2f dB", errore)
        end
    end

    local punti = E.punti_nel_range(env, piano.inizio - piano.fade - C.eps,
                                    piano.fine + piano.fade + C.eps)
    local attesi = piano.fade > 0 and 4 or 2
    if #punti < attesi then
        return false, string.format(
            "punti nell'intervallo: %d, attesi almeno %d", #punti, attesi)
    end
    return true, string.format("guadagno al centro %.2f dB",
                               B.guadagno_a_db(valore))
end

function E.chunk(env)
    if not env then return nil end
    local a, b = reaper.GetEnvelopeStateChunk(env, "", false)
    return type(a) == "string" and a or b
end

function E.ripristina_chunk(env, chunk)
    if not env or not chunk then return false end
    return reaper.SetEnvelopeStateChunk(env, chunk, false)
end

return E


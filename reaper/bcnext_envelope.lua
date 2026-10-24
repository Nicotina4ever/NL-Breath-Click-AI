-- ============================================================================
--  bcnext_envelope.lua - lettura, creazione e scrittura degli envelope
--
--  Regole P1 (conservative):
--   * take envelope: punti relativi all'inizio dell'item;
--   * track envelope: punti in tempo di progetto;
--   * i valori passano da ScaleTo/FromEnvelopeMode;
--   * un envelope con automazione preesistente NON viene modificato:
--     si rifiuta esplicitamente (P2 potra' fare merge verificati);
--   * l'azione 40693 e' un toggle: si usa solo su un envelope assente, con
--     verifica di take attiva, GUID e proprietario prima e dopo;
--   * selezione e focus vengono ripristinati anche in caso di errore.
-- ============================================================================

local function cartella_di(percorso)
    return (percorso or ""):match("^(.*)[/\\][^/\\]*$") or "."
end

local qui = cartella_di(debug.getinfo(1, "S").source:sub(2))
local B = dofile(qui .. "/bcnext_core.lua")
local C = B.config

local E = {}

-- ---------------------------------------------------------------------------
--  Contesto utente: selezione, focus, envelope selezionato.
-- ---------------------------------------------------------------------------
local function salva_contesto()
    local ctx = {
        items = {},
        tracks = {},
        envelopeselezionato = nil,
        modalita = nil,
    }
    for i = 0, reaper.CountSelectedMediaItems(0) - 1 do
        ctx.items[#ctx.items + 1] = reaper.GetSelectedMediaItem(0, i)
    end
    for i = 0, reaper.CountSelectedTracks(0) - 1 do
        ctx.tracks[#ctx.tracks + 1] = reaper.GetSelectedTrack(0, i)
    end
    if reaper.GetSelectedEnvelope then
        ctx.envelopeselezionato = reaper.GetSelectedEnvelope(0)
    end
    if reaper.GetCursorContext then
        ctx.modalita = reaper.GetCursorContext()
    end
    return ctx
end

local function ripristina_contesto(ctx)
    reaper.SelectAllMediaItems(0, false)
    for _, item in ipairs(ctx.items or {}) do
        pcall(reaper.SetMediaItemSelected, item, true)
    end

    local correnti = {}
    for i = 0, reaper.CountSelectedTracks(0) - 1 do
        correnti[#correnti + 1] = reaper.GetSelectedTrack(0, i)
    end
    for _, traccia in ipairs(correnti) do
        pcall(reaper.SetTrackSelected, traccia, false)
    end
    for _, traccia in ipairs(ctx.tracks or {}) do
        pcall(reaper.SetTrackSelected, traccia, true)
    end

    if ctx.envelopeselezionato then
        pcall(reaper.SetCursorContext, 2, ctx.envelopeselezionato)
    elseif #(ctx.items or {}) > 0 then
        pcall(reaper.SetCursorContext, 1)
    elseif #(ctx.tracks or {}) > 0 then
        pcall(reaper.SetCursorContext, 0)
    elseif ctx.modalita then
        pcall(reaper.SetCursorContext, ctx.modalita)
    end
end

local function con_contesto(funzione)
    local ctx = salva_contesto()
    local ok, errore = xpcall(funzione, function(e)
        return tostring(e) .. "\n" .. debug.traceback()
    end)
    ripristina_contesto(ctx)
    if not ok then return nil, tostring(errore) end
    return true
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
--  Creazione con azioni native: identita' e proprietario verificati.
-- ---------------------------------------------------------------------------
local function guid_take_da_chunk(item, indice)
    local take = reaper.GetMediaItemTake(item, indice)
    if take and reaper.GetSetMediaItemTakeInfo_String then
        return B.guid_take(take, item, indice)
    end
    local chunk, errore = B.leggi_chunk_item(item)
    if not chunk then return nil, errore end
    local info = B.info_take_da_chunk(chunk)
    local blocco = info[indice + 1]
    if not blocco or not blocco.guid then
        return nil, "GUID della take non leggibile"
    end
    return blocco.guid
end

function E.crea_take_envelope(item, indice_take)
    if not item then return nil, nil, "item non valido" end
    if type(indice_take) ~= "number" then
        return nil, nil, "indice della take non valido"
    end

    local take = reaper.GetMediaItemTake(item, indice_take)
    if not take then return nil, nil, "take non trovata" end
    local attiva = reaper.GetActiveTake(item)
    if not attiva or attiva ~= take then
        return nil, nil, "la take richiesta non e' quella attiva: P1 non tocca un'altra take"
    end
    local guid_atteso, err_guid = guid_take_da_chunk(item, indice_take)
    if not guid_atteso then
        return nil, nil, "GUID della take non disponibile: " .. tostring(err_guid)
    end

    local esistente = E.take_envelope(take)
    if esistente then
        local parent = reaper.Envelope_GetParentTake and
                       reaper.Envelope_GetParentTake(esistente) or nil
        if parent and parent ~= take then
            return nil, nil, "l'envelope esistente appartiene a un'altra take"
        end
        if not parent then
            return nil, nil, "impossibile verificare il proprietario dell'envelope"
        end
        return esistente, take, nil
    end

    local ok, errore = con_contesto(function()
        reaper.SelectAllMediaItems(0, false)
        reaper.SetMediaItemSelected(item, true)
        pcall(reaper.SetCursorContext, 1)
        reaper.Main_OnCommand(C.azione_take_volume, 0)
    end)
    if not ok then return nil, nil, "azione take envelope fallita: " .. tostring(errore) end

    -- Prima di tutto: la take attiva non deve essere cambiata.
    attiva = reaper.GetActiveTake(item)
    if not attiva or attiva ~= take then
        return nil, nil, "dopo l'azione la take attiva e' cambiata: P1 si ferma"
    end
    local guid_dopo = guid_take_da_chunk(item, indice_take)
    if guid_dopo ~= guid_atteso then
        return nil, nil, "dopo l'azione il GUID della take e' cambiato: P1 si ferma"
    end

    local env = E.take_envelope(take)
    if not env then
        return nil, take, "REAPER non ha creato il take volume envelope " ..
                          "(azione " .. tostring(C.azione_take_volume) .. ")"
    end
    local parent = reaper.Envelope_GetParentTake and
                   reaper.Envelope_GetParentTake(env) or nil
    if not parent then
        return nil, take, "impossibile verificare che l'envelope appartenga alla take"
    end
    if parent ~= take then
        return nil, take, "l'envelope creato appartiene a un'altra take: P1 si ferma"
    end
    local attivo, stato_err = E.stato_envelope(env)
    if not attivo then
        return nil, take, "envelope take creato ma non utilizzabile: " ..
                          tostring(stato_err)
    end
    return env, take, nil
end

function E.crea_track_envelope(traccia)
    if not traccia then return nil, "traccia non valida" end
    local esistente = E.track_envelope(traccia)
    if esistente then
        local parent = reaper.Envelope_GetParentTrack and
                       reaper.Envelope_GetParentTrack(esistente) or nil
        if parent and parent ~= traccia then
            return nil, "l'envelope esistente appartiene a un'altra traccia"
        end
        if not parent then
            return nil, "impossibile verificare il proprietario dell'envelope"
        end
        return esistente, nil
    end

    local ok, errore = con_contesto(function()
        reaper.SetOnlyTrackSelected(traccia)
        pcall(reaper.SetCursorContext, 0)
        reaper.Main_OnCommand(C.azione_track_volume, 0)
    end)
    if not ok then return nil, "azione track envelope fallita: " .. tostring(errore) end

    local env = E.track_envelope(traccia)
    if not env then
        return nil, "REAPER non ha creato il track volume envelope " ..
                    "(azione " .. tostring(C.azione_track_volume) .. ")"
    end
    local parent = reaper.Envelope_GetParentTrack and
                   reaper.Envelope_GetParentTrack(env) or nil
    if not parent then
        return nil, "impossibile verificare che l'envelope appartenga alla traccia"
    end
    if parent ~= traccia then
        return nil, "l'envelope creato appartiene a un'altra traccia: P1 si ferma"
    end
    local attivo, stato_err = E.stato_envelope(env)
    if not attivo then
        return nil, "envelope traccia creato ma non utilizzabile: " ..
                    tostring(stato_err)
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

-- Solo per envelope lineari e senza automazione preesistente. P1 non usa
-- questa funzione per decidere il valore di una curva utente: la rifiuta.
function E.valore_attuale(env, tempo)
    if not env then return nil end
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

function E.chunk(env)
    if not env then return nil end
    local a, b = reaper.GetEnvelopeStateChunk(env, "", false)
    return type(a) == "string" and a or b
end

-- Attivo e non bypassato. Se lo stato non e' leggibile, si rifiuta.
function E.stato_envelope(env)
    if not env then return false, "envelope non valido" end
    if E.ha_automation_items(env) then
        return false, "l'envelope contiene automation item: non supportato in P1"
    end
    local chunk = E.chunk(env)
    if not chunk or chunk == "" then
        return false, "stato dell'envelope non leggibile: P1 non lo modifica"
    end
    if chunk:match("%f[%w]BYPASS%s+1") then
        return false, "envelope bypassato: P1 non lo modifica"
    end
    if chunk:match("%f[%w]ACT%s+0") then
        return false, "envelope inattivo: P1 non lo modifica"
    end
    return true
end

-- Riconosce i 4 punti scritti da P1 per un evento: tempi e valori esatti.
-- Non basta "ci sono 4 punti": devono essere quelli attesi.
function E.evento_applicato(env, pre, a, b, post, fattore)
    local punti = E.punti_nel_range(env, pre - C.tolleranza_punti,
                                    post + C.tolleranza_punti,
                                    C.tolleranza_punti)
    if #punti ~= 4 then return false end
    local attesi = {
        {tempo = pre, valore = 1.0},
        {tempo = a, valore = fattore},
        {tempo = b, valore = fattore},
        {tempo = post, valore = 1.0},
    }
    for i = 1, 4 do
        local p = punti[i]
        if not B.vicino(p.tempo, attesi[i].tempo, C.tolleranza_punti) then
            return false
        end
        if math.abs(p.valore_reale - attesi[i].valore) > C.tolleranza_punti then
            return false
        end
    end
    return true
end

-- ---------------------------------------------------------------------------
--  Scrittura: solo su envelope vuoto, attivo, senza automation item.
-- ---------------------------------------------------------------------------
local function inserisci(env, tempo, valore_reale)
    local valore = a_envelope(env, valore_reale)
    return reaper.InsertEnvelopePoint(env, tempo, valore, 0, 0.0, false, false)
end

-- lista = { {pre=, a=, b=, post=, fade=}, ... }
-- Restituisce una lista di piani (stessi campi di E.attenua) o nil, errore.
function E.attenua_eventi(env, lista)
    if not env then return nil, "envelope non valido" end
    if type(lista) ~= "table" or #lista == 0 then
        return nil, "nessun evento da attenuare"
    end
    if #E.punti(env) > 0 then
        return nil, "l'envelope contiene gia' punti: P1 non modifica automazioni preesistenti"
    end
    local okstato, messaggio_stato = E.stato_envelope(env)
    if not okstato then return nil, messaggio_stato end

    for i, item in ipairs(lista) do
        if type(item.fade) ~= "number" or item.fade <= 0 then
            return nil, string.format("evento %d: fade nullo o negativo non supportato", i)
        end
        if not (item.pre < item.a and item.a < item.b and item.b < item.post) then
            return nil, string.format("evento %d: punti non ordinati o fade nullo", i)
        end
    end

    local pians = {}
    for i, item in ipairs(lista) do
        local fattore = B.db_a_guadagno(item.db or -12.0)
        local valori = {
            {item.pre, 1.0},
            {item.a, fattore},
            {item.b, fattore},
            {item.post, 1.0},
        }
        for _, v in ipairs(valori) do
            if not inserisci(env, v[1], v[2]) then
                return nil, string.format("InsertEnvelopePoint fallita (evento %d)", i)
            end
        end
        pians[#pians + 1] = {
            fattore = fattore,
            fade = item.fade,
            pre = item.pre,
            inizio = item.a,
            fine = item.b,
            post = item.post,
            pre_val = 1.0,
            inizio_val = 1.0,
            fine_val = 1.0,
            post_val = 1.0,
            centro_val = 1.0,
            db = item.db or -12.0,
        }
    end

    local ordinate = reaper.Envelope_SortPoints(env)
    if ordinate == false then
        return nil, "Envelope_SortPoints fallita"
    end

    for i, piano in ipairs(pians) do
        if not E.evento_applicato(env, piano.pre, piano.inizio, piano.fine,
                                  piano.post, piano.fattore) then
            return nil, string.format("verifica punti fallita per l'evento %d", i)
        end
        local valido, messaggio = E.verifica_attenuazione(env, piano)
        if not valido then
            return nil, string.format("verifica evento %d: %s", i, tostring(messaggio))
        end
    end
    return pians, nil
end

-- Compatibilita' per un singolo evento; P1 usa attenua_eventi.
function E.attenua(env, inizio_env, fine_env, db, fade)
    if type(fade) ~= "number" or fade <= 0 then
        return nil, "fade nullo: P1 richiede un fade positivo (minimo " ..
                    string.format("%.0f ms", C.fade_min_sec * 1000.0) .. ")"
    end
    local pians, errore = E.attenua_eventi(env, {{
        pre = inizio_env - fade,
        a = inizio_env,
        b = fine_env,
        post = fine_env + fade,
        fade = fade,
        db = db,
    }})
    if not pians then return nil, errore end
    return pians[1], nil
end

-- Verifica che il guadagno al centro sia quello atteso e che il post torni a
-- 1.0: nessuna attenuazione permanente fuori dal respiro.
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
    return true, string.format("guadagno al centro %.2f dB",
                               B.guadagno_a_db(valore))
end

function E.ripristina_chunk(env, chunk)
    if not env or not chunk then return false end
    return reaper.SetEnvelopeStateChunk(env, chunk, false)
end

return E

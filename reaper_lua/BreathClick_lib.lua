-- ============================================================================
--  BreathClick_lib.lua  -  Funzioni condivise
--
--  Non si lancia da solo: lo caricano gli altri script con dofile().
-- ============================================================================

local L = {}

-- ---------------------------------------------------------------------------
--  Caricamento della configurazione
--
--  Si cerca accanto a questo file, cosi' spostando la cartella non si rompe
--  niente e non serve un percorso assoluto scritto dentro il codice.
-- ---------------------------------------------------------------------------
function L.config()
    local percorso = debug.getinfo(1, "S").source:sub(2)
    local cartella = percorso:match("^(.*)[/\\][^/\\]*$") or "."
    local file = io.open(cartella .. "/BreathClick_config.lua", "r")

    if not file then
        reaper.ShowMessageBox(
            "Non trovo BreathClick_config.lua accanto agli script.\n\n" ..
            "Cercato in: " .. cartella,
            "BreathClick", 0)
        return nil
    end
    file:close()

    return dofile(cartella .. "/BreathClick_config.lua")
end

-- ---------------------------------------------------------------------------
--  Lettore del JSON delle regioni
--
--  Non e' un parser JSON generico, ed e' voluto.
--
--  Lo script SA GIA' quale file ha analizzato, quindi del JSON servono solo
--  le posizioni, che sono numeri. Non c'e' nessuna stringa da interpretare,
--  quindi non c'e' nessun problema con i percorsi Windows pieni di barre
--  rovesciate, e non dipendiamo da reaper.JSON_Decode, che non risulta
--  documentato nell'API di REAPER.
-- ---------------------------------------------------------------------------
local function estrai_array(testo, nome)
    -- Trova "nome" : [ ... ] e restituisce il contenuto fra le parentesi.
    local inizio = testo:find('"' .. nome .. '"%s*:%s*%[')
    if not inizio then return nil end

    local apertura = testo:find("%[", inizio)
    if not apertura then return nil end

    -- Si conta il livello delle parentesi per trovare la chiusura giusta.
    local livello = 0
    for i = apertura, #testo do
        local c = testo:sub(i, i)
        if c == "[" then
            livello = livello + 1
        elseif c == "]" then
            livello = livello - 1
            if livello == 0 then
                return testo:sub(apertura + 1, i - 1)
            end
        end
    end
    return nil
end

local function estrai_eventi(blocco, tipo, fuori)
    -- Ogni evento e' {"inizio_s": N, "fine_s": M} o con "confidenza".
    for a, b, c in blocco:gmatch(
        '"inizio_s"%s*:%s*([%d%.%-]+)%s*,%s*"fine_s"%s*:%s*([%d%.%-]+)%s*,%s*"confidenza"%s*:%s*([%d%.%-]+)') do
        fuori[#fuori + 1] = {
            tipo = tipo, inizio = tonumber(a), fine = tonumber(b),
            confidenza = tonumber(c),
        }
    end

    -- Eventi senza confidenza.
    for a, b in blocco:gmatch(
        '"inizio_s"%s*:%s*([%d%.%-]+)%s*,%s*"fine_s"%s*:%s*([%d%.%-]+)%s*}') do
        fuori[#fuori + 1] = {
            tipo = tipo, inizio = tonumber(a), fine = tonumber(b), confidenza = 0,
        }
    end
end

function L.leggi_regioni(percorso)
    local file = io.open(percorso, "r")
    if not file then return nil, "non riesco ad aprire " .. percorso end

    local testo = file:read("*a")
    file:close()

    if not testo or #testo == 0 then
        return nil, "file vuoto"
    end

    local eventi = {}

    local fiati = estrai_array(testo, "fiati")
    if fiati then estrai_eventi(fiati, "fiato", eventi) end

    local click = estrai_array(testo, "click")
    if click then estrai_eventi(click, "click", eventi) end

    -- Un evento puo' essere stato preso due volte se aveva la confidenza:
    -- il secondo giro cerca } subito dopo fine_s, che con la confidenza in
    -- mezzo non combacia. Serve comunque ordinare per tempo, perche' fiati e
    -- click arrivano da due array diversi.
    table.sort(eventi, function(x, y) return x.inizio < y.inizio end)

    if #eventi == 0 then
        return nil, "nessuna regione nel file"
    end

    return eventi
end

-- ---------------------------------------------------------------------------
--  Esecuzione della CLI
-- ---------------------------------------------------------------------------

-- Mette fra virgolette un percorso, perche' "C:\Program Files\..." senza
-- virgolette verrebbe spezzato in due argomenti.
function L.virgolette(percorso)
    return '"' .. percorso .. '"'
end

function L.file_esiste(percorso)
    local f = io.open(percorso, "r")
    if f then f:close() return true end
    return false
end

-- ---------------------------------------------------------------------------
--  Item e tracce
-- ---------------------------------------------------------------------------

-- Restituisce una tabella con tutti gli item selezionati (o quello sotto il
-- cursore se non ce n'e' nessuno selezionato).
function L.item_selezionati()
    local scelti = {}
    local n = reaper.CountSelectedMediaItems(0)

    if n > 0 then
        for i = 0, n - 1 do
            scelti[#scelti + 1] = reaper.GetSelectedMediaItem(0, i)
        end
        return scelti
    end

    -- Nessuna selezione: si prova con l'item sotto il cursore, che e' il
    -- gesto naturale quando si lavora su una traccia sola.
    local cursore = reaper.GetCursorPosition()
    for t = 0, reaper.CountTracks(0) - 1 do
        local traccia = reaper.GetTrack(0, t)
        for i = 0, reaper.CountTrackMediaItems(traccia) - 1 do
            local item = reaper.GetTrackMediaItem(traccia, i)
            local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
            local lun = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
            if cursore >= pos and cursore < pos + lun then
                return { item }
            end
        end
    end

    return {}
end

-- Percorso del file audio di un item, oppure nil.
function L.percorso_item(item)
    local take = reaper.GetActiveTake(item)
    if not take or reaper.TakeIsMIDI(take) then return nil end

    local sorgente = reaper.GetMediaItemTake_Source(take)
    if not sorgente then return nil end

    local percorso = reaper.GetMediaSourceFileName(sorgente, "")
    if not percorso or percorso == "" then return nil end

    return percorso
end

-- Analizza un item: restituisce gli eventi con i tempi gia' spostati sulla
-- timeline, oppure nil e il motivo.
function L.analizza_item(item, cfg)
    local percorso = L.percorso_item(item)
    if not percorso then
        return nil, "l'item non ha un file audio"
    end

    -- Un item puo' essere tagliato, rallentato o spostato: se il rate non e'
    -- 1.0 i tempi del file non corrispondono a quelli della timeline.
    local rate = reaper.GetMediaItemTakeInfo_Value(reaper.GetActiveTake(item),
                                                   "D_PLAYRATE")
    if math.abs(rate - 1.0) > 0.001 then
        return nil, string.format(
            "l'item ha velocita' %.3f: le posizioni non corrisponderebbero.\n\n" ..
            "Portala a 1.0 prima di analizzare.", rate)
    end

    local json = percorso .. ".breathclick.json"

    local comando
    if cfg.sorgente == "ai" then
        comando = string.format(
            '%s %s %s --solo-analisi --json %s',
            L.virgolette(cfg.python), L.virgolette(cfg.script_ai),
            L.virgolette(percorso), L.virgolette(json))
    else
        comando = string.format(
            '%s analyze %s --regioni %s --quiet --breath-threshold %s --click-threshold %s',
            L.virgolette(cfg.cli), L.virgolette(percorso),
            L.virgolette(json), tostring(cfg.soglia_fiati),
            tostring(cfg.soglia_click))
    end

    -- ExecProcess ATTENDE la fine del processo: durante l'attesa REAPER resta
    -- fermo. Per un file da 20 secondi sono un paio di secondi.
    local codice = reaper.ExecProcess(comando, cfg.timeout_ms)

    if codice == -1 then
        return nil, "analisi scaduta (oltre " .. tostring(cfg.timeout_ms) .. " ms)"
    end
    if codice ~= 0 then
        return nil, "la CLI e' uscita con codice " .. tostring(codice) ..
                    "\n\nComando: " .. comando
    end
    if not L.file_esiste(json) then
        return nil, "la CLI non ha prodotto il file delle regioni"
    end

    local eventi, errore = L.leggi_regioni(json)
    os.remove(json)

    if not eventi then
        return nil, errore
    end

    -- Gli eventi sono relativi all'inizio del FILE; le regioni vanno sulla
    -- TIMELINE, quindi si aggiunge la posizione dell'item e si toglie
    -- l'offset della take (se l'item parte da meta' del file).
    local take = reaper.GetActiveTake(item)
    local pos_item = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local offset = reaper.GetMediaItemTakeInfo_Value(take, "D_STARTOFFS")

    for _, e in ipairs(eventi) do
        e.inizio = pos_item + e.inizio - offset
        e.fine = pos_item + e.fine - offset
    end

    return eventi
end

-- ---------------------------------------------------------------------------
--  Regioni
-- ---------------------------------------------------------------------------

function L.aggiungi_regione(cfg, inizio, fine, tipo, indice, totale)
    local nome = cfg.prefisso .. tipo
    if cfg.numera_regioni and totale and totale > 1 then
        nome = nome .. " " .. tostring(indice) .. "/" .. tostring(totale)
    end

    local colore = (tipo == "fiato") and cfg.colore_fiato or cfg.colore_click

    -- AddProjectMarker2(progetto, isrgn, pos, rgnend, nome, id, colore)
    -- id = -1: REAPER assegna il primo libero.
    reaper.AddProjectMarker2(0, true, inizio, fine, nome, -1, colore)
end

-- Cancella le regioni create da BreathClick, riconoscendole dal prefisso.
-- Restituisce quante ne ha tolte.
function L.cancella_regioni(cfg)
    local tolte = 0
    local i = 0
    while i < reaper.CountProjectMarkers(0) do
        local _, isrgn, _, _, nome = reaper.EnumProjectMarkers(i)
        if isrgn and nome:sub(1, #cfg.prefisso) == cfg.prefisso then
            reaper.DeleteProjectMarker(0, i, true)
            tolte = tolte + 1
            -- Non si avanza: dopo la cancellazione lo stesso indice punta
            -- alla regione successiva.
        else
            i = i + 1
        end
    end
    return tolte
end

-- ---------------------------------------------------------------------------
--  Avviso prima di un'operazione lunga
-- ---------------------------------------------------------------------------

function L.avvisa_lungo(secondi)
    if secondi < 120 then return true end

    local risposta = reaper.ShowMessageBox(
        string.format(
            "Il file dura %.1f minuti.\n\n" ..
            "L'analisi blocchera' REAPER per alcuni secondi.\n\nContinuare?",
            secondi / 60.0),
        "BreathClick", 4)   -- 4 = Sì / No

    return risposta == 6      -- 6 = Sì
end


-- ---------------------------------------------------------------------------
--  Accorciamento delle regioni di fiato
--
--  Taglia la parte finale di ogni regione di fiato e RICHIUDE IL BUCO,
--  spostando indietro tutto cio' che segue. E' l'operazione che serve
--  nell'editing degli spot: un fiato da 1 s ne dura 0.5 e il resto va a posto
--  da solo.
--
--  frazione = quanto RESTA (0.5 = meta', 0 = taglia tutto).
--
--  Si lavora dal fondo verso l'inizio: accorciando una regione, tutto quello
--  che sta piu' avanti si sposta indietro, quindi le posizioni delle regioni
--  precedenti restano valide e non vanno ricalcolate.
-- ---------------------------------------------------------------------------
function L.accorcia_fiati(cfg, frazione)
    -- Si raccolgono le regioni di fiato con la loro posizione.
    local regioni = {}
    local totale = reaper.CountProjectMarkers(0)

    for i = 0, totale - 1 do
        local _, isrgn, pos, fine, nome = reaper.EnumProjectMarkers(i)
        if isrgn and nome:sub(1, #cfg.prefisso) == cfg.prefisso
           and nome:find("fiato") then
            regioni[#regioni + 1] = { inizio = pos, fine = fine }
        end
    end

    if #regioni == 0 then
        return 0, "nessuna regione di fiato: lancia prima 'Analizza'"
    end

    table.sort(regioni, function(a, b) return a.inizio > b.inizio end)

    local fatte = 0

    for _, r in ipairs(regioni) do
        local lunghezza = r.fine - r.inizio
        if lunghezza > 0.005 then
            local resta = lunghezza * frazione
            local togli = lunghezza - resta          -- quanto si accorcia
            local da = r.inizio + resta              -- da qui in poi si toglie
            local a = r.fine

            if togli > 0.001 then
                -- 1. si tagliano tutti gli item che attraversano il pezzo
                for t = 0, reaper.CountTracks(0) - 1 do
                    local traccia = reaper.GetTrack(0, t)

                    local i = 0
                    while i < reaper.CountTrackMediaItems(traccia) do
                        local item = reaper.GetTrackMediaItem(traccia, i)
                        local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
                        local lun = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
                        local item_fine = pos + lun

                        if item_fine > da and pos < a then
                            -- si taglia all'inizio del pezzo da togliere
                            if pos < da then
                                reaper.SplitMediaItem(item, da)
                            end
                            -- e alla fine
                            i = i + 1
                        else
                            i = i + 1
                        end
                    end
                end

                -- 2. si toglie il pezzo e si sposta indietro il resto
                for t = 0, reaper.CountTracks(0) - 1 do
                    local traccia = reaper.GetTrack(0, t)

                    local i = 0
                    while i < reaper.CountTrackMediaItems(traccia) do
                        local item = reaper.GetTrackMediaItem(traccia, i)
                        local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
                        local lun = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")

                        if pos >= da - 0.0005 and pos < a then
                            -- e' il pezzo da togliere
                            reaper.DeleteTrackMediaItem(traccia, item)
                            -- non si avanza: l'indice ora punta al successivo
                        else
                            if pos >= a - 0.0005 then
                                reaper.SetMediaItemInfo_Value(item, "D_POSITION", pos - togli)
                            end
                            i = i + 1
                        end
                    end
                end

                -- 3. si spostano indietro le regioni successive
                local n = reaper.CountProjectMarkers(0)
                for k = 0, n - 1 do
                    local _, isrgn, pos, fine, nome = reaper.EnumProjectMarkers(k)
                    if isrgn and pos >= a - 0.0005 then
                        reaper.SetProjectMarkerByIndex(0, k, true, pos - togli,
                                                       fine - togli, k, nome)
                    end
                end

                fatte = fatte + 1
            end
        end
    end

    return fatte, nil
end

return L

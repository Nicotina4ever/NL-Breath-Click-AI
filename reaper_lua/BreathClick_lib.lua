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

    -- ------------------------------------------------------------------
    --  Sorgente dell'analisi
    --
    --  "ai" non vuol dire Python: il modello addestrato e' COMPILATO dentro
    --  bc_cli.exe (breath_model.h). Costa zero dipendenze, zero memoria e
    --  zero file da caricare. Prima qui si chiamava Python con Respiro-en,
    --  che sono 33 MB di modello piu' 1 GB di PyTorch: per un secondo parere
    --  sui candidati del DSP non ne valeva la pena.
    --
    --  Il flag --ai fa applicare il modello come filtro sui fiati trovati.
    -- ------------------------------------------------------------------
    -- AI = rete neurale compilata; senza, DSP puro.
    local modello = (cfg.sorgente == "ai") and " --rete" or ""

    -- Il profilo scelto porta con se' soglie E pesi. Se non c'e', si usano
    -- le soglie del pannello e i pesi compilati.
    local profilo = ""
    if cfg.profilo and cfg.profilo ~= "" then
        profilo = " --profile " .. cfg.profilo
    end

    local comando = string.format(
        '%s analyze %s --regioni %s --quiet --breath-threshold %s --click-threshold %s%s%s',
        L.virgolette(cfg.cli), L.virgolette(percorso),
        L.virgolette(json), tostring(cfg.soglia_fiati),
        tostring(cfg.soglia_click), modello, profilo)

    -- ExecProcess ATTENDE la fine del processo: durante l'attesa REAPER resta
    -- fermo. Per un file da 20 secondi sono un paio di secondi.
    local codice = reaper.ExecProcess(comando, cfg.timeout_ms)

    -- Il messaggio d'errore riporta SEMPRE il comando eseguito: incollandolo
    -- in un prompt dei comandi si vede l'errore vero, invece di indovinare.
    if codice == -1 then
        return nil, "analisi scaduta (oltre " .. tostring(cfg.timeout_ms) .. " ms)\n\n" ..
                    "Comando: " .. comando
    end
    if codice ~= 0 then
        return nil, "la CLI e' uscita con codice " .. tostring(codice) ..
                    "\n\nComando: " .. comando
    end
    if not L.file_esiste(json) then
        return nil, "la CLI e' uscita senza errori ma non ha prodotto il file " ..
                    "delle regioni.\n\nAtteso in: " .. json ..
                    "\n\nComando: " .. comando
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


-- ---------------------------------------------------------------------------
--  Esportazione delle annotazioni per l'addestramento
--
--  COME SI USA
--  -----------
--  Lanci l'analisi, le regioni compaiono, e tu le correggi a orecchio:
--  cancelli quelle sbagliate, sposti i bordi di quelle giuste. Quello che
--  RESTA dopo la correzione e' la verita' a terra: il programma ha sbagliato,
--  tu hai sistemato, e la differenza e' esattamente cio' che deve imparare.
--
--  Premendo "Esporta annotazioni" le regioni rimaste diventano il dataset.
--
--  PERCHE' COSI' E NON UN'ALTRA FINESTRA
--  ------------------------------------
--  Perche' correggere e' un gesto che fai comunque, mentre ascolti. Chiedere
--  di annotare i secondi in un file di testo, o di segnare ogni fiato con un
--  tasto dedicato, e' lavoro in piu' che non faresti.
--
--  Si esportano i tempi RELATIVI AL FILE, non alla timeline: cosi' il dataset
--  resta valido anche se l'item viene spostato dopo.
-- ---------------------------------------------------------------------------
function L.esporta_annotazioni(cfg, percorso)
    local per_file = {}
    local totale = 0

    -- Per ogni item del progetto: si sa a quale file appartiene e dove sta.
    for t = 0, reaper.CountTracks(0) - 1 do
        local traccia = reaper.GetTrack(0, t)
        for i = 0, reaper.CountTrackMediaItems(traccia) - 1 do
            local item = reaper.GetTrackMediaItem(traccia, i)
            local file = L.percorso_item(item)

            if file then
                local take = reaper.GetActiveTake(item)
                local pos_item = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
                local offset = reaper.GetMediaItemTakeInfo_Value(take, "D_STARTOFFS")
                local lunghezza = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")

                local nome = file:match("[^/\\]+$") or file
                per_file[nome] = per_file[nome] or {
                    percorso = file, fiati = {}, click = {},
                }

                -- Le regioni che cadono dentro questo item.
                local n = reaper.CountProjectMarkers(0)
                for k = 0, n - 1 do
                    local _, isrgn, da, a, etichetta = reaper.EnumProjectMarkers(k)
                    if isrgn and etichetta:sub(1, #cfg.prefisso) == cfg.prefisso then
                        -- dentro l'item?
                        if da >= pos_item - 0.001 and a <= pos_item + lunghezza + 0.001 then
                            -- dalla timeline al tempo del FILE
                            local inizio_file = da - pos_item + offset
                            local fine_file = a - pos_item + offset

                            local voce = per_file[nome]
                            local destinazione = etichetta:find("fiato") and voce.fiati or voce.click
                            destinazione[#destinazione + 1] = {
                                inizio = inizio_file, fine = fine_file,
                            }
                            totale = totale + 1
                        end
                    end
                end
            end
        end
    end

    if totale == 0 then
        return 0, "nessuna regione da esportare: lancia prima un'analisi"
    end

    -- --- scrittura ---------------------------------------------------------
    --
    -- Formato volutamente semplice: una riga di intestazione e poi una riga
    -- per evento. Lo legge lo script Python, e si puo' anche aprire col
    -- Blocco note per controllare.
    local file = io.open(percorso, "w")
    if not file then
        return 0, "non riesco a scrivere " .. percorso
    end

    file:write("# BreathClick - annotazioni corrette a orecchio\n")
    file:write("# Ogni riga: file <TAB> tipo <TAB> inizio_s <TAB> fine_s\n")

    local nomi = {}
    for nome in pairs(per_file) do nomi[#nomi + 1] = nome end
    table.sort(nomi)

    for _, nome in ipairs(nomi) do
        local voce = per_file[nome]
        for _, e in ipairs(voce.fiati) do
            file:write(string.format("%s\tfiato\t%.4f\t%.4f\n",
                                     nome, e.inizio, e.fine))
        end
        for _, e in ipairs(voce.click) do
            file:write(string.format("%s\tclick\t%.4f\t%.4f\n",
                                     nome, e.inizio, e.fine))
        end
    end

    file:close()
    return totale, nil
end


-- ---------------------------------------------------------------------------
--  Elenco dei modelli disponibili
--
--  Un "modello" e' una cartella dentro models/ accanto alla CLI. Contiene un
--  manifest.txt con le soglie e, se e' stato addestrato, un pesi.json con i
--  pesi della rete. Sceglierne uno cambia sia le soglie sia i pesi.
-- ---------------------------------------------------------------------------
function L.profili_disponibili(cfg)
    -- La cartella dei modelli sta accanto alla CLI.
    local cartella = cfg.cli:match("^(.*)[/\\][^/\\]*$")
    if not cartella then return {} end
    cartella = cartella .. "/models"

    local elenco = {}

    -- In Lua non c'e' un modo portabile di elencare una cartella: si prova
    -- con io.popen su Windows (dir) e si tengono solo le righe che sono
    -- nomi di cartella.
    local pipe = io.popen('dir /b /ad "' .. cartella .. '" 2>nul')
    if pipe then
        for riga in pipe:lines() do
            local nome = riga:gsub("%s+$", "")
            if nome ~= "" then elenco[#elenco + 1] = nome end
        end
        pipe:close()
    end

    table.sort(elenco)

    -- "base" sempre primo: e' il profilo di partenza.
    for i, nome in ipairs(elenco) do
        if nome == "base" then
            table.remove(elenco, i)
            table.insert(elenco, 1, "base")
            break
        end
    end

    return elenco
end

return L

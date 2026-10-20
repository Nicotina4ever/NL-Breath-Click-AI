-- ============================================================================
--  BreathClick_lib.lua  -  Funzioni condivise
--
--  Non si lancia da solo: lo caricano gli altri script con dofile().
-- ============================================================================

local L = {}

-- Versione degli script. Serve a capire SUBITO se REAPER sta usando i file
-- aggiornati o una copia vecchia: il pannello e la diagnostica la mostrano.
-- Aggiornarla a ogni modifica degli script.
L.VERSIONE = "2026-10-20a"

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

-- ---------------------------------------------------------------------------
--  Analisi di un file
--
--  L'analisi lavora sul FILE SORGENTE: la CLI non sa niente di REAPER e non
--  sa dove stia l'item. Restituisce quindi eventi con i tempi del file, che
--  sono l'unico riferimento stabile quando lo stesso file compare in piu'
--  item (tagli diversi, copie sulla timeline): cosi' si analizza una volta
--  sola e i tempi si spostano dopo, item per item.
--
--  Restituisce gli eventi oppure nil e il motivo.
-- ---------------------------------------------------------------------------
function L.analizza_file(percorso, cfg)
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

    -- I candidati larghi si possono chiedere solo con la rete: la flag da sola
    -- non ha senso (il DSP non sa valutarli). Vedi C.proposte_larghe.
    local larghe = ""
    if cfg.sorgente == "ai" and cfg.proposte_larghe then
        larghe = " --proposte-larghe"
    end

    -- Il profilo scelto porta con se' soglie E pesi. Se non c'e', si usano
    -- le soglie del pannello e i pesi compilati.
    local profilo = ""
    if cfg.profilo and cfg.profilo ~= "" then
        profilo = " --profile " .. cfg.profilo
    end

    -- Per l'annotazione si possono chiedere piu' candidati: sensibilita' alta
    -- e soglia del modello bassa. Servono a far comparire i fiati difficili,
    -- che poi l'utente accetta o cancella. Non sono i valori di produzione.
    local extra = ""
    if cfg.sensibilita then
        extra = extra .. " --sensitivity " .. tostring(cfg.sensibilita)
    end
    if cfg.ai_soglia then
        extra = extra .. " --ai-soglia " .. tostring(cfg.ai_soglia)
    end
    -- I click si possono escludere dall'analisi: l'utente vuole solo i fiati.
    if cfg.rileva_click == false then
        extra = extra .. " --mode breath"
    end

    local comando = string.format(
        '%s analyze %s --regioni %s --quiet --breath-threshold %s --click-threshold %s%s%s%s%s',
        L.virgolette(cfg.cli), L.virgolette(percorso),
        L.virgolette(json), tostring(cfg.soglia_fiati),
        tostring(cfg.soglia_click), modello, larghe, profilo, extra)

    -- Un file di regioni rimasto da un'esecuzione precedente non deve far
    -- sembrare riuscita un'analisi fallita.
    if L.file_esiste(json) then os.remove(json) end

    -- ExecProcess ATTENDE la fine del processo: durante l'attesa REAPER resta
    -- fermo. Per un file da 20 secondi sono un paio di secondi.
    --
    -- Il valore di ritorno NON e' affidabile: su questa versione di REAPER
    -- arriva come stringa con byte strani / booleano / nil. tostring() diceva
    -- "0" ma tonumber() falliva, quindi il codice di uscita non serve a
    -- decidere. La prova vera e' il FILE delle regioni: se c'e' ed e'
    -- leggibile, l'analisi e' riuscita, qualunque cosa abbia restituito.
    local codice = reaper.ExecProcess(comando, cfg.timeout_ms)

    if L.file_esiste(json) then
        local eventi, errore = L.leggi_regioni(json)
        os.remove(json)
        if not eventi then
            return nil, "regioni scritte ma non leggibili: " .. tostring(errore) ..
                        "\n\nFile: " .. json
        end
        return eventi
    end

    local numero = tonumber(codice)
    if numero == -1 then
        return nil, "analisi scaduta (oltre " .. tostring(cfg.timeout_ms) .. " ms)\n\n" ..
                    "Comando: " .. comando
    end

    -- Se arriviamo qui la CLI non ha scritto le regioni. Il codice e il tipo
    -- servono a capire se non e' partita (nil), se e' uscita male, o se il
    -- percorso e' sbagliato.
    return nil, "la CLI non ha prodotto le regioni.\n\n" ..
                "Codice restituito: " .. tostring(codice) ..
                " (tipo " .. type(codice) .. ")\n\n" ..
                "Comando: " .. comando
end

-- Analizza un item: restituisce gli eventi con i tempi gia' spostati sulla
-- timeline, oppure nil e il motivo.
--
-- Resta com'e' sempre stata: sposta TUTTO quello che la CLI ha trovato, anche
-- i tempi che cadono fuori dall'item (quando l'item e' un ritaglio del file).
-- Per l'analisi di una traccia intera c'e' L.eventi_item, che invece li
-- ritaglia: vedi BreathClick_AnalizzaTraccia.lua.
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

    local eventi, errore = L.analizza_file(percorso, cfg)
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

-- Eventi di un item, a partire dagli eventi del file analizzato.
--
-- Serve quando lo stesso file e' usato da piu' item: il file si analizza una
-- volta, poi per ogni item si tengono gli eventi che stanno DENTRO l'item
-- (tenendo conto dell'offset della take, cioe' di quanto l'item e' ritagliato
-- nel file) e si spostano sulla timeline.
--
-- Si tiene l'evento il cui INIZIO cade nell'item, non quello che lo
-- attraversa appena: se due item sono adiacenti, un fiato a cavallo del taglio
-- finirebbe in tutti e due e verrebbe esportato due volte. Cosi' invece
-- appartiene al pezzo in cui comincia. Il fondo viene accorciato al bordo
-- dell'item, perche' una regione fuori dall'item non ha senso.
function L.eventi_item(eventi, pos_item, offset, lunghezza)
    local dentro = {}
    local da = offset
    local a = offset + lunghezza
    local fine_item = pos_item + lunghezza

    for _, e in ipairs(eventi) do
        if e.inizio >= da and e.inizio < a then
            local inizio = pos_item + (e.inizio - offset)
            local fine = pos_item + (e.fine - offset)

            if fine > fine_item then fine = fine_item end

            if fine > inizio then
                dentro[#dentro + 1] = {
                    tipo = e.tipo, inizio = inizio, fine = fine,
                }
            end
        end
    end

    return dentro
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
--
-- da/a (opzionali) limitano la cancellazione alle regioni che INIZIANO in
-- [da, a): serve all'anteprima, che non deve cancellare le regioni delle
-- altre tracce. Senza, cancella tutte (Pulisci).
--
-- Si parte dal FONDO e si scende: cancellare una regione non sposta gli
-- indici che restano da esaminare. Il vecchio ciclo andava avanti e, se una
-- cancellazione falliva, restava sullo stesso indice per sempre: era il
-- freeze del pannello dopo "Anteprima". Ora un fallimento non blocca niente.
function L.cancella_regioni(cfg, da, a)
    local _, num_markers, num_regions = reaper.CountProjectMarkers(0)
    local totale = (num_markers or 0) + (num_regions or 0)
    if totale <= 0 then
        totale = reaper.CountProjectMarkers(0)
    end

    local tolte = 0
    for i = totale - 1, 0, -1 do
        local _, isrgn, pos, _, nome = reaper.EnumProjectMarkers(i)
        if isrgn and nome and nome:sub(1, #cfg.prefisso) == cfg.prefisso then
            local dentro = true
            if da and a then
                dentro = (pos >= da - 0.001) and (pos < a + 0.001)
            end
            if dentro and reaper.DeleteProjectMarker(0, i, true) then
                tolte = tolte + 1
            end
        end
    end
    return tolte
end

-- ---------------------------------------------------------------------------
--  Regioni di un item e correzioni per l'addestramento
--
--  L'idea: non serve annotare TUTTI i fiati. Si guarda cosa il rilevatore ha
--  proposto e cosa e' rimasto dopo le correzioni:
--    - proposta ancora presente  -> esempio positivo (posizione corretta)
--    - proposta cancellata       -> esempio negativo
--    - regione aggiunta a mano   -> esempio positivo
--  Le proposte non toccate e i candidati mai mostrati restano SCONOSCIUTI: il
--  dataset li salta. Cosi' una persona deve solo cancellare gli errori, non
--  rifare tutto il lavoro da zero.
-- ---------------------------------------------------------------------------
function L.regioni_item(cfg, item)
    local fuori = {}
    if not item then return fuori end
    local file = L.percorso_item(item)
    if not file then return fuori end
    local take = reaper.GetActiveTake(item)
    if not take then return fuori end

    local pos_item = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local offset = reaper.GetMediaItemTakeInfo_Value(take, "D_STARTOFFS")
    local lunghezza = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
    local fine_item = pos_item + lunghezza

    local n = reaper.CountProjectMarkers(0)
    for k = 0, n - 1 do
        local _, isrgn, da, a, etichetta = reaper.EnumProjectMarkers(k)
        if isrgn and etichetta and etichetta:sub(1, #cfg.prefisso) == cfg.prefisso then
            if da >= pos_item - 0.001 and da < fine_item + 0.001 then
                local fine = math.min(a, fine_item)
                if fine > da then
                    fuori[#fuori + 1] = {
                        tipo = etichetta:find("fiato") and "fiato" or "click",
                        inizio_timeline = da,
                        fine_timeline = fine,
                        inizio = da - pos_item + offset,
                        fine = fine - pos_item + offset,
                    }
                end
            end
        end
    end
    return fuori
end

function L.correzioni_item(cfg, item, proposte)
    local correzioni = {}
    if not item then return correzioni end
    local take = reaper.GetActiveTake(item)
    if not take then return correzioni end

    local correnti = L.regioni_item(cfg, item)
    local pos_item = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local offset = reaper.GetMediaItemTakeInfo_Value(take, "D_STARTOFFS")

    local function in_file(t)
        return t - pos_item + offset
    end

    local function sovrapp(a1, a2, b1, b2)
        return math.max(0.0, math.min(a2, b2) - math.max(a1, b1))
    end

    local usate = {}
    for _, p in ipairs(proposte or {}) do
        local migliore = nil
        for i, c in ipairs(correnti) do
            if not usate[i] and c.tipo == p.tipo then
                local ov = sovrapp(p.inizio, p.fine, c.inizio_timeline, c.fine_timeline)
                local vicino = math.abs(p.inizio - c.inizio_timeline) <= 0.15
                if ov > 0.0 or vicino then
                    migliore = i
                    break
                end
            end
        end

        if migliore then
            usate[migliore] = true
            local c = correnti[migliore]
            correzioni[#correzioni + 1] = {
                tipo = c.tipo, positivo = true,
                inizio = c.inizio, fine = c.fine, motivo = "confermato",
            }
        else
            correzioni[#correzioni + 1] = {
                tipo = p.tipo, positivo = false,
                inizio = in_file(p.inizio), fine = in_file(p.fine),
                motivo = "cancellato",
            }
        end
    end

    for i, c in ipairs(correnti) do
        if not usate[i] then
            correzioni[#correzioni + 1] = {
                tipo = c.tipo, positivo = true,
                inizio = c.inizio, fine = c.fine, motivo = "aggiunto",
            }
        end
    end
    return correzioni
end

-- Scrive <file>.dataset.json nella cartella delle annotazioni.
-- Formato uguale a quello dell'editor: lo legge addestra_estrai_dataset.py.
function L.scrivi_correzioni_item(cfg, item, proposte)
    if not item then
        return 0, 0, nil, "seleziona un item e fai Anteprima"
    end
    local file = L.percorso_item(item)
    if not file then
        return 0, 0, nil, "l'item non ha un file audio"
    end

    local nome = file:match("[^/\\]+$") or file
    local cartella = tostring(cfg.annotazioni or ""):match("^(.*)[/\\][^/\\]*$")
    if not cartella then
        return 0, 0, nil, "C.annotazioni non ha una cartella valida"
    end

    local percorso = cartella .. "/" .. nome .. ".dataset.json"
    local correzioni = L.correzioni_item(cfg, item, proposte)
    local positivi, negativi = 0, 0
    for _, c in ipairs(correzioni) do
        if c.positivo then positivi = positivi + 1 else negativi = negativi + 1 end
    end

    local f = io.open(percorso, "w")
    if not f then
        return 0, 0, nil, "non riesco a scrivere " .. percorso
    end

    local sr = 0
    local take = reaper.GetActiveTake(item)
    local sorgente = take and reaper.GetMediaItemTake_Source(take)
    if sorgente and reaper.GetMediaSourceSampleRate then
        sr = reaper.GetMediaSourceSampleRate(sorgente) or 0
    end

    f:write('{\n  "file": "', nome, '",\n  "sample_rate": ', tostring(sr),
            ',\n  "correzioni": [\n')
    for i, c in ipairs(correzioni) do
        f:write(string.format(
            '    {"tipo": "%s", "positivo": %s, "motivo": "%s", "inizio_s": %.4f, "fine_s": %.4f}%s\n',
            (c.tipo == "fiato") and "respiro" or "click",
            c.positivo and "true" or "false",
            c.motivo, c.inizio, c.fine,
            (i < #correzioni) and "," or ""))
    end
    f:write("  ]\n}\n")
    f:close()
    return positivi, negativi, percorso, nil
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
                    -- EnumProjectMarkers3 restituisce anche ID e colore:
                    -- SetProjectMarkerByIndex ha 8 argomenti (l'ottavo e' il
                    -- colore). Senza, Lua passa 7 valori e REAPER va in
                    -- errore: era il crash di Taglia/Dimezza.
                    local _, isrgn, pos, fine, id, nome, colore =
                        reaper.EnumProjectMarkers3(k)
                    if isrgn and pos >= a - 0.0005 then
                        reaper.SetProjectMarkerByIndex(0, k, true,
                                                       pos - togli,
                                                       fine - togli,
                                                       id or k, nome,
                                                       colore or 0)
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
--
--  IL FILE NON SI AZZERA
--  --------------------
--  Lo stesso file raccoglie le annotazioni di TUTTI i progetti: riscriverlo
--  da zero a ogni export vorrebbe dire perdere quelle dei file che in questo
--  momento non sono aperti, e non c'e' modo di rifarle senza riaprire ogni
--  progetto. Quindi si conservano le righe dei file assenti e si sostituiscono
--  solo quelle dei file presenti; prima di scrivere resta una copia .bak del
--  file di prima.
-- ---------------------------------------------------------------------------
function L.esporta_annotazioni(cfg, percorso)
    local per_file = {}
    local totale = 0

    -- Per ogni item del progetto: si sa a quale file appartiene e dove sta.
    --
    -- per_file contiene SOLO i file che hanno almeno una regione BC dentro un
    -- item. Un file presente nel progetto ma senza regioni (magari non
    -- analizzato in questa sessione) NON va riscritto: le sue righe di prima
    -- restano. Prima venivano azzerate, e un export dopo aver analizzato una
    -- sola traccia cancellava le annotazioni delle altre.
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
                            if not voce then
                                voce = { percorso = file, fiati = {}, click = {} }
                                per_file[nome] = voce
                            end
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

    -- --- cosa c'era gia' nel file ------------------------------------------
    --
    -- Il file delle annotazioni e' un DATASET che cresce: raccoglie le
    -- correzioni di tutti i progetti, non solo di quello aperto adesso.
    -- Riscriverlo da zero cancellerebbe le annotazioni dei file che in questo
    -- momento non ci sono, e quelle non si possono rifare senza riaprire
    -- ogni progetto. Quindi si leggono le righe di prima, si tengono quelle
    -- dei file che NON stanno nel progetto, e si sostituiscono solo le altre.
    local conservate = {}     -- nome file -> righe originali, intatte
    local esisteva = L.file_esiste(percorso)

    if esisteva then
        local vecchio = io.open(percorso, "rb")
        if not vecchio then
            return 0, "il file delle annotazioni esiste ma non riesco a leggerlo:\n" ..
                      percorso .. "\n\nNon lo tocco, per non perdere le annotazioni."
        end
        local testo = vecchio:read("*a")
        vecchio:close()

        -- Copia di sicurezza PRIMA di toccare qualsiasi cosa: se la scrittura
        -- va storta, si torna indietro rinominando il .bak. Costa pochi KB ed
        -- e' l'unico modo per essere sicuri che un dataset non si perda.
        local bak = io.open(percorso .. ".bak", "wb")
        if not bak then
            return 0, "non riesco a scrivere la copia di sicurezza:\n" ..
                      percorso .. ".bak\n\nNon tocco il file originale."
        end
        bak:write(testo)
        bak:close()

        for riga in testo:gmatch("[^\r\n]+") do
            -- Intestazione e commenti si riscrivono da capo: sono nostri.
            if not riga:match("^%s*#") then
                -- Il nome del file e' il primo campo. Una riga senza TAB e'
                -- strana: si tiene lo stesso (col testo intero come nome),
                -- meglio una riga in piu' che un'annotazione persa.
                local nome = riga:match("^%s*([^\t]-)%s*\t")
                             or riga:match("^%s*(.-)%s*$")

                if nome and nome ~= "" and not per_file[nome] then
                    conservate[nome] = conservate[nome] or {}
                    conservate[nome][#conservate[nome] + 1] = riga
                end
            end
        end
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

    -- Un nome per volta, in ordine. I due insiemi non si sovrappongono (in
    -- conservate finisce solo cio' che non e' nel progetto), quindi basta
    -- unirli e ordinarli.
    local nomi = {}
    for nome in pairs(per_file) do nomi[#nomi + 1] = nome end
    for nome in pairs(conservate) do nomi[#nomi + 1] = nome end
    table.sort(nomi)

    for _, nome in ipairs(nomi) do
        local voce = per_file[nome]
        if voce then
            for _, e in ipairs(voce.fiati) do
                file:write(string.format("%s\tfiato\t%.4f\t%.4f\n",
                                         nome, e.inizio, e.fine))
            end
            for _, e in ipairs(voce.click) do
                file:write(string.format("%s\tclick\t%.4f\t%.4f\n",
                                         nome, e.inizio, e.fine))
            end
        else
            for _, riga in ipairs(conservate[nome]) do
                file:write(riga, "\n")
            end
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

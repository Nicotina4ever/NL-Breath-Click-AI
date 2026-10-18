-- ============================================================================
--  BreathClick_AnalizzaTraccia.lua
--
--  Analizza tracce INTERE: tutti gli item delle tracce selezionate (se non ce
--  n'e' nessuna, la traccia dell'item sotto il cursore).
--
--  PERCHE' NON BASTA "Analizza"
--  ---------------------------
--  BreathClick_Analizza.lua lavora sugli item scelti e per ognuno analizza il
--  file sorgente INTERO: se lo stesso file e' spezzato in dieci item viene
--  analizzato dieci volte, e gli eventi che stanno fuori dall'item finiscono
--  comunque sulla timeline, fuori dall'item.
--
--  Qui invece:
--    - ogni file si analizza UNA volta sola (dedup per percorso), anche se
--      compare in piu' item o in piu' tracce;
--    - per ogni item si creano solo le regioni degli eventi che iniziano
--      dentro l'item, accorciando quelli che lo superano in fondo;
--    - l'offset della take viene rispettato, quindi funziona anche con item
--      ritagliati dal mezzo del file.
--
--  Gli item rallentati/accelerati (rate diverso da 1) vengono saltati: i tempi
--  del file non corrisponderebbero piu' a quelli della timeline.
--
--  Come caricarlo in REAPER:
--      Azioni -> Mostra elenco azioni -> ReaScript: Carica...
--      scegliere questo file, poi assegnargli un tasto.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

-- ---------------------------------------------------------------------------
--  Controlli preliminari
-- ---------------------------------------------------------------------------

-- La CLI e' l'unica cosa che viene eseguita davvero (anche col modello
-- addestrato: la rete e' compilata dentro la CLI). Se non c'e', non serve
-- nemmeno raccogliere gli item.
if not L.file_esiste(cfg.cli) then
    reaper.ShowMessageBox(
        "Non trovo la CLI.\n\nCercata in:\n" .. cfg.cli ..
        "\n\nApri BreathClick_config.lua e correggi il percorso.",
        "BreathClick", 0)
    return
end

-- Item sotto il cursore, se c'e'. Serve per scegliere la traccia quando non ne
-- hai selezionata nessuna: e' il gesto naturale quando lavori su una traccia
-- sola.
local function item_sotto_cursore()
    local cursore = reaper.GetCursorPosition()
    for t = 0, reaper.CountTracks(0) - 1 do
        local traccia = reaper.GetTrack(0, t)
        for i = 0, reaper.CountTrackMediaItems(traccia) - 1 do
            local item = reaper.GetTrackMediaItem(traccia, i)
            local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
            local lun = reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
            if cursore >= pos and cursore < pos + lun then
                return item
            end
        end
    end
    return nil
end

local tracce = {}
local selezionate = reaper.CountSelectedTracks(0)

if selezionate > 0 then
    for i = 0, selezionate - 1 do
        tracce[#tracce + 1] = reaper.GetSelectedTrack(0, i)
    end
else
    local item = item_sotto_cursore()
    if item then
        tracce[1] = reaper.GetMediaItem_Track(item)
    end
end

if #tracce == 0 then
    reaper.ShowMessageBox(
        "Seleziona almeno una traccia.\n\n" ..
        "(Se non selezioni tracce, uso quella dell'item sotto il cursore.)",
        "BreathClick", 0)
    return
end

-- ---------------------------------------------------------------------------
--  Raccolta: item da sistemare e file da analizzare
-- ---------------------------------------------------------------------------

-- Item con i dati che servono per ritagliare gli eventi sulla timeline.
local item_lavoro = {}

-- Un percorso per file: un file usato da tre item si analizza una volta.
local file_da_analizzare = {}
local file_visto = {}
local durata_file = {}       -- percorso -> durata del file sorgente

local saltati = {}           -- item con rate diverso da 1, col motivo
local senza_file = 0         -- item MIDI o senza take attiva

for _, traccia in ipairs(tracce) do
    for i = 0, reaper.CountTrackMediaItems(traccia) - 1 do
        local item = reaper.GetTrackMediaItem(traccia, i)
        local percorso = L.percorso_item(item)

        if not percorso then
            -- MIDI, oppure item senza take attiva: non c'e' un file da
            -- analizzare. Non e' un errore, si conta e basta.
            senza_file = senza_file + 1

        else
            local take = reaper.GetActiveTake(item)
            local rate = reaper.GetMediaItemTakeInfo_Value(take, "D_PLAYRATE")

            if math.abs(rate - 1.0) > 0.001 then
                saltati[#saltati + 1] = string.format(
                    "%s: velocita' %.3f (serve 1.0)",
                    percorso:match("[^/\\]+$") or percorso, rate)

            else
                item_lavoro[#item_lavoro + 1] = {
                    percorso = percorso,
                    pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION"),
                    offset = reaper.GetMediaItemTakeInfo_Value(take, "D_STARTOFFS"),
                    lunghezza = reaper.GetMediaItemInfo_Value(item, "D_LENGTH"),
                }

                if not file_visto[percorso] then
                    file_visto[percorso] = true
                    file_da_analizzare[#file_da_analizzare + 1] = percorso

                    -- La durata serve solo per l'avviso dei file lunghi:
                    -- l'analisi blocca REAPER, e su una traccia intera i file
                    -- possono essere minuti.
                    local sorgente = reaper.GetMediaItemTake_Source(take)
                    if sorgente then
                        durata_file[percorso] = reaper.GetMediaSourceLength(sorgente)
                    end
                end
            end
        end
    end
end

if #item_lavoro == 0 then
    local testo = "Nessun item audio da analizzare."
    if #saltati > 0 then
        testo = testo .. "\n\nSaltati:\n" .. table.concat(saltati, "\n")
    end
    reaper.ShowMessageBox(testo, "BreathClick", 0)
    return
end

-- ---------------------------------------------------------------------------
--  Analisi: un file per volta
--
--  Si analizza TUTTO prima di creare regioni, come fa BreathClick_Analizza:
--  se un'analisi fallisce a meta', il progetto non resta mezzo sistemato.
-- ---------------------------------------------------------------------------

local analizzati = {}   -- percorso -> eventi (tempo file), false se fallita
local problemi = {}

for _, percorso in ipairs(file_da_analizzare) do
    -- L'avviso e' per file, non per item: e' la CLI che blocca REAPER, e la
    -- CLI lavora sul file intero.
    if not L.avvisa_lungo(durata_file[percorso] or 0) then return end

    local eventi, errore = L.analizza_file(percorso, cfg)
    if eventi then
        analizzati[percorso] = eventi
    else
        analizzati[percorso] = false
        problemi[#problemi + 1] = errore
    end
end

if #problemi == #file_da_analizzare then
    reaper.ShowMessageBox(
        "Analisi non riuscita.\n\n" .. table.concat(problemi, "\n\n"),
        "BreathClick", 0)
    return
end

-- ---------------------------------------------------------------------------
--  Creazione delle regioni
-- ---------------------------------------------------------------------------

reaper.Undo_BeginBlock()
reaper.PreventUIRefresh(1)

local create, fiati, click = 0, 0, 0

for _, voce in ipairs(item_lavoro) do
    local eventi = analizzati[voce.percorso]

    if eventi then
        -- Solo gli eventi che iniziano dentro l'item, col fondo accorciato al
        -- bordo: le regioni non devono uscire dall'item.
        local dentro = L.eventi_item(eventi, voce.pos, voce.offset, voce.lunghezza)
        local totale = #dentro

        for k, e in ipairs(dentro) do
            L.aggiungi_regione(cfg, e.inizio, e.fine, e.tipo, k, totale)
            create = create + 1
            if e.tipo == "fiato" then
                fiati = fiati + 1
            else
                click = click + 1
            end
        end
    end
end

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: analizza le tracce", -1)
reaper.UpdateArrange()

-- ---------------------------------------------------------------------------
--  Riscontro
-- ---------------------------------------------------------------------------

local testo = string.format(
    "Create %d regioni  (%d fiati, %d click).\n" ..
    "%d file analizzati, %d item su %d tracce.",
    create, fiati, click, #file_da_analizzare - #problemi, #item_lavoro, #tracce)

if senza_file > 0 then
    testo = testo .. string.format(
        "\nIgnorati %d item senza file audio.", senza_file)
end

if #saltati > 0 then
    testo = testo .. "\n\nSaltati " .. tostring(#saltati) .. " item:\n" ..
            table.concat(saltati, "\n")
end

if #problemi > 0 then
    testo = testo .. "\n\nNon riusciti " .. tostring(#problemi) .. " file:\n" ..
            table.concat(problemi, "\n\n")
end

reaper.ShowMessageBox(testo, "BreathClick", 0)

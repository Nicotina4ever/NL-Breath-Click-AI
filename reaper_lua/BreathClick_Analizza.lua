-- ============================================================================
--  BreathClick_Analizza.lua
--
--  Analizza l'item e crea le regioni.
--
--  L'analisi gira in un PROCESSO SEPARATO (la CLI): REAPER non carica nessun
--  modello, nessuna DLL, nessun thread. Quando la CLI ha finito il processo
--  muore e libera tutta la memoria.
--
--  Come caricarlo in REAPER:
--      Azioni -> Mostra elenco azioni -> ReaScript: Carica...
--      scegliere questo file, poi assegnargli un tasto.
-- ============================================================================

local L = dofile((debug.getinfo(1, "S").source:sub(2)
                  :match("^(.*)[/\\][^/\\]*$") or ".") .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

-- ---------------------------------------------------------------------------
--  Controlli preliminari
-- ---------------------------------------------------------------------------

-- La CLI contiene anche la rete: non serve nessun Python.
if not L.file_esiste(cfg.cli) then
    reaper.ShowMessageBox(
        "Non trovo la CLI.\n\nCercata in:\n" .. cfg.cli ..
        "\n\nApri BreathClick_config.lua e correggi il percorso.",
        "BreathClick", 0)
    return
end

local item = L.item_selezionati()
if #item == 0 then
    reaper.ShowMessageBox(
        "Seleziona un item audio.\n\n" ..
        "(Se non selezioni niente, uso l'item sotto il cursore.)",
        "BreathClick", 0)
    return
end

-- Si raccolgono tutte le regioni prima di toccare il progetto, cosi' se
-- l'analisi fallisce a meta' non resta un lavoro mezzo fatto.
local raccolte = {}
local problemi = {}

for _, it in ipairs(item) do
    local lunghezza = reaper.GetMediaItemInfo_Value(it, "D_LENGTH")
    if not L.avvisa_lungo(lunghezza) then return end

    local eventi, errore = L.analizza_item(it, cfg)
    if eventi then
        raccolte[#raccolte + 1] = { item = it, eventi = eventi }
    else
        problemi[#problemi + 1] = errore
    end
end

if #raccolte == 0 then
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

local create = 0
for _, gruppo in ipairs(raccolte) do
    local item = gruppo.item
    local pos = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local fine_item = pos + reaper.GetMediaItemInfo_Value(item, "D_LENGTH")

    -- L'analisi e' una fotografia, non un'aggiunta: le regioni precedenti di
    -- QUESTO item si tolgono. Le altre tracce non si toccano.
    L.cancella_regioni(cfg, pos, fine_item)

    -- Solo gli eventi che iniziano dentro l'item, accorciati al bordo.
    local dentro = {}
    for _, e in ipairs(gruppo.eventi) do
        if e.inizio >= pos - 0.001 and e.inizio < fine_item + 0.001 then
            if e.fine > fine_item then e.fine = fine_item end
            if e.fine > e.inizio then dentro[#dentro + 1] = e end
        end
    end

    local totale = #dentro
    for i, e in ipairs(dentro) do
        L.aggiungi_regione(cfg, e.inizio, e.fine, e.tipo, i, totale)
        create = create + 1
    end
end

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: analizza e crea regioni", -1)
reaper.UpdateArrange()

-- ---------------------------------------------------------------------------
--  Riscontro
-- ---------------------------------------------------------------------------

local fiati, click = 0, 0
for _, gruppo in ipairs(raccolte) do
    for _, e in ipairs(gruppo.eventi) do
        if e.tipo == "fiato" then fiati = fiati + 1 else click = click + 1 end
    end
end

local testo = string.format("Create %d regioni  (%d fiati, %d click).",
                            create, fiati, click)

if #problemi > 0 then
    testo = testo .. "\n\nNon riusciti " .. tostring(#problemi) .. ":\n" ..
            table.concat(problemi, "\n")
end

-- Non si apre una finestra a ogni analisi: sarebbe un fastidio in una
-- sessione di editing. Il conteggio basta, e sta nella barra di stato.
reaper.ShowMessageBox(testo, "BreathClick", 0)

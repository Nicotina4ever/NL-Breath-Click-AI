-- ============================================================================
--  BreathClick_Pulisci.lua
--
--  Cancella le regioni create da BreathClick, riconoscendole dal prefisso
--  "BC: " impostato nella configurazione.
--
--  Non tocca l'audio: e' solo pulizia dell'arrangiamento, e si annulla con
--  Ctrl+Z come tutto il resto.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

reaper.Undo_BeginBlock()
reaper.PreventUIRefresh(1)

local tolte = L.cancella_regioni(cfg)

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: pulisci le regioni", -1)
reaper.UpdateArrange()

reaper.ShowMessageBox(
    string.format("Cancellate %d regioni BreathClick.", tolte),
    "BreathClick", 0)

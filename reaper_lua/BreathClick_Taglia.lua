-- ============================================================================
--  BreathClick_Taglia.lua
--
--  Toglie del tutto i fiati e chiude il buco.
--
--  E' "Dimezza" con frazione 0: stessa operazione, nessuna parte che resta.
--  Si tiene separato perche' e' il gesto piu' usato e merita un tasto suo.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

reaper.Undo_BeginBlock()
reaper.PreventUIRefresh(1)

local fatte, errore = L.accorcia_fiati(cfg, 0.0)

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: taglia i fiati", -1)
reaper.UpdateArrange()

if errore then
    reaper.ShowMessageBox(errore, "BreathClick", 0)
else
    reaper.ShowMessageBox(
        string.format("Tolti %d fiati.", fatte), "BreathClick", 0)
end

-- ============================================================================
--  BreathClick_Dimezza.lua
--
--  Accorcia i fiati e chiude il buco: la parte che resta e' quella indicata
--  da C.frazione_dimezza (0.5 = meta').
--
--  Serve nell'editing degli spot: un fiato da 1 s ne dura 0.5 e tutto quello
--  che segue scorre indietro da solo.
--
--  Prima di lanciarlo va fatto "Analizza", che crea le regioni.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

reaper.Undo_BeginBlock()
reaper.PreventUIRefresh(1)

local fatte, errore = L.accorcia_fiati(cfg, cfg.frazione_dimezza)

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: dimezza i fiati", -1)
reaper.UpdateArrange()

if errore then
    reaper.ShowMessageBox(errore, "BreathClick", 0)
else
    reaper.ShowMessageBox(
        string.format("Accorciati %d fiati al %d%%.", fatte,
                      math.floor(cfg.frazione_dimezza * 100 + 0.5)),
        "BreathClick", 0)
end

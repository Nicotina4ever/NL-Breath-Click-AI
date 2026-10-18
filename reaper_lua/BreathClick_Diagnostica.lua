-- ============================================================================
--  BreathClick_Diagnostica.lua
--
--  Dice cosa sta usando REAPER DAVVERO: versione degli script, cartella,
--  percorso della CLI, versione della CLI, profili trovati. Serve quando
--  "Analizza" da errore e non si sa se il problema e' lo script vecchio, la
--  CLI sbagliata o un profilo rotto.
--
--  Non modifica niente.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")
local cfg = L.config()

local righe = {}
righe[#righe + 1] = "BreathClick " .. L.VERSIONE
righe[#righe + 1] = "Cartella script: " .. cartella
righe[#righe + 1] = ""

local function si_no(valore)
    return valore and "si" or "NO"
end

if not cfg then
    righe[#righe + 1] = "ERRORE: BreathClick_config.lua non si legge"
    righe[#righe + 1] = "o non restituisce una tabella."
else
    local cli = tostring(cfg.cli or "")
    righe[#righe + 1] = "CLI: " .. cli
    righe[#righe + 1] = "  esiste: " .. si_no(L.file_esiste(cli))

    local versione = "?"
    if L.file_esiste(cli) then
        local tmp = os.tmpname()
        reaper.ExecProcess(L.virgolette(cli) .. " --version > " ..
                           L.virgolette(tmp) .. " 2>&1", 10000)
        local f = io.open(tmp, "r")
        if f then
            versione = (f:read("*a") or ""):gsub("^%s+", ""):gsub("%s+$", "")
            f:close()
            os.remove(tmp)
        end
    end
    righe[#righe + 1] = "  versione: " .. (versione ~= "" and versione or "?")
    righe[#righe + 1] = ""

    righe[#righe + 1] = "Sorgente: " .. tostring(cfg.sorgente)
    righe[#righe + 1] = "Profilo: " .. tostring(cfg.profilo)
    righe[#righe + 1] = "Proposte larghe: " .. tostring(cfg.proposte_larghe)
    righe[#righe + 1] = "Annotazioni: " .. tostring(cfg.annotazioni)
    righe[#righe + 1] = ""

    local profili = L.profili_disponibili(cfg)
    righe[#righe + 1] = "Profili trovati: " ..
        (#profili > 0 and table.concat(profili, ", ") or "NESSUNO")
end

-- Gli script nuovi devono stare nella STESSA cartella della libreria.
righe[#righe + 1] = ""
righe[#righe + 1] = "Script nuovi nella cartella:"
for _, nome in ipairs({"BreathClick_AnalizzaTraccia.lua",
                       "BreathClick_Annota.lua",
                       "BreathClick_Diagnostica.lua"}) do
    righe[#righe + 1] = "  " .. nome .. ": " ..
        si_no(L.file_esiste(cartella .. "/" .. nome))
end

reaper.ShowMessageBox(table.concat(righe, "\n"),
                     "BreathClick - diagnostica", 0)

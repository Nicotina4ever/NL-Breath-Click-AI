-- ============================================================================
--  BreathClick_Annota.lua
--
--  Aggiunge a mano UNA regione BreathClick: serve per il caso in cui l'analisi
--  non propone un fiato che invece c'e' (il fiato a 17 s).
--
--  Se c'e' una time selection si usa quella (si disegna il fiato e si preme il
--  tasto); altrimenti si creano 0.15 s dal cursore.
--
--  Il tipo si sceglie in BreathClick_config.lua, C.annota_tipo: "fiato" o
--  "click". Il default e' fiato, che e' il caso normale; per un click si
--  cambia il valore, si lancia l'azione e si rimette com'era.
--
--  Perche' nessuna finestra e nessun dialogo: si usa mentre si ascolta, e un
--  dialogo a ogni pressione interromperebbe proprio quel gesto. Per lo stesso
--  motivo non c'e' nemmeno un messaggio finale: la regione che compare e' il
--  riscontro.
--
--  Come caricarlo in REAPER:
--      Azioni -> Mostra elenco azioni -> ReaScript: Carica...
--      scegliere questo file, poi assegnargli un tasto.
-- ============================================================================

local cartella = debug.getinfo(1, "S").source:sub(2):match("^(.*)[/\\][^/\\]*$") or "."
local L = dofile(cartella .. "/BreathClick_lib.lua")

local cfg = L.config()
if not cfg then return end

-- Quanto dura la regione quando l'unico riferimento e' il cursore.
-- 0.15 s e' la durata tipica di un fiato di questo materiale: abbastanza da
-- vederlo in arrangiamento e da poterlo poi spostare a orecchio.
local DURATA_CURSORE = 0.15

-- Il tipo si riconosce dal nome, cosi' in configurazione va bene sia "fiato"
-- sia "click", con qualunque maiuscola.
local tipo = "fiato"
local scelta = tostring(cfg.annota_tipo or ""):lower()
if scelta:find("click") then tipo = "click" end

-- Se c'e' la time selection si usa com'e'. In REAPER una selezione a lunghezza
-- zero non e' distinguibile da "nessuna selezione", quindi si tratta come
-- assente.
local inizio, fine = reaper.GetSet_LoopTimeRange2(0, false, false, 0, 0, false)

if not inizio or not fine or fine - inizio < 0.001 then
    inizio = reaper.GetCursorPosition()
    fine = inizio + DURATA_CURSORE
end

reaper.Undo_BeginBlock()
reaper.PreventUIRefresh(1)

-- indice e totale lasciati vuoti: una regione sola non va numerata "1/1".
L.aggiungi_regione(cfg, inizio, fine, tipo, nil, nil)

reaper.PreventUIRefresh(-1)
reaper.Undo_EndBlock("BreathClick: annota " .. tipo, -1)
reaper.UpdateArrange()

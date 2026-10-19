-- ============================================================================
--  BreathClick_config.lua  -  Configurazione
--
--  L'UNICO file da modificare. Gli altri script lo cercano da soli.
--
--  Perche' degli script Lua e non un'estensione C++:
--      un'estensione in UserPlugins viene caricata all'avvio di REAPER, sempre,
--      anche quando non la usi. Questi script sono file di testo: REAPER li
--      legge solo quando lanci l'azione, e il modello AI non entra mai in
--      REAPER perche' gira in un processo separato che muore subito dopo.
--      Risultato: a REAPER appena aperto, BreathClick pesa ZERO.
-- ============================================================================

local C = {}

-- ---------------------------------------------------------------------------
--  Percorsi
--
--  Si usano le stringhe lunghe [[...]] perche' i percorsi Windows contengono
--  le barre rovesciate, che nelle stringhe normali andrebbero raddoppiate e
--  sono una fonte continua di errori.
-- ---------------------------------------------------------------------------

-- La CLI che fa l'analisi e le correzioni.
-- Se il programma e' installato, di solito e' accanto a questa cartella.
C.cli = [[K:\AI\Auto_Editing\AI_BreathClick\build\bin\Release\bc_cli.exe]]

-- "dsp"  = rilevamento incorporato. Veloce, sempre disponibile, leggero.
-- "ai"   = rete neurale COMPILATA dentro bc_cli.exe. Non serve Python, ne'
--          PyTorch, ne' un modello da caricare: si passa --rete alla CLI.
--          Oggi non batte il DSP in modo stabile (servono piu' dati), quindi
--          il default resta "dsp".
C.sorgente = "dsp"

-- Solo con sorgente = "ai": usa anche i candidati larghi (armonicita' < 0.90).
-- E' l'unico modo per far vedere alla rete un fiato tonale come quello a 17 s,
-- ma oggi porta piu' falsi positivi. Provala e ascolta; il default resta spento.
C.proposte_larghe = false

-- ---------------------------------------------------------------------------
--  Analisi
-- ---------------------------------------------------------------------------

-- Soglia dei fiati. Piu' bassa = piu' fiati trovati.
-- 0.02 e' il valore misurato sui file dell'utente: con 0.55 non trovava
-- nessun fiato vero, perche' i respiri reali stavano fra 0.15 e 0.21.
C.soglia_fiati = 0.02

-- Soglia dei click.
C.soglia_click = 0.55

-- Rilevare anche i click? Se false (default) l'analisi produce solo fiati:
-- niente regioni click da correggere. I click si possono sempre aggiungere a
-- mano con "Annota click" o con BreathClick_Annota.
C.rileva_click = false

-- Quanto a lungo puo' durare l'analisi prima che lo script rinunci.
-- Attenzione: mentre la CLI lavora, REAPER resta bloccato (vedi il LEGGIMI).
C.timeout_ms = 120000

-- ---------------------------------------------------------------------------
--  Correzioni
-- ---------------------------------------------------------------------------

-- Attenuazione dei fiati, in dB (negativa).
C.attenua_fiati_db = -12.0

-- Frazione di fiato che resta dopo "Dimezza" (0.5 = meta').
C.frazione_dimezza = 0.5

-- Durata del fade applicato quando si taglia, in millisecondi.
C.fade_ms = 30

-- ---------------------------------------------------------------------------
--  Aspetto
-- ---------------------------------------------------------------------------

-- Colori delle regioni (formato REAPER: 0xBBGGRR, non RGB).
C.colore_fiato = 0x00A5FF     -- arancione
C.colore_click = 0x0000FF     -- rosso

-- Prefisso dei nomi, per poterle ritrovare e cancellare.
C.prefisso = "BC: "

-- Dove finiscono le annotazioni esportate (i fiati corretti a orecchio).
-- Questo file e' il dataset di addestramento: aggiunge dati veri a quelli
-- gia' annotati a mano.
C.annotazioni = [[K:\AI\Auto_Editing\AI_Fiati\_lavoro\modello\annotazioni.txt]]

-- Script che prepara il dataset, addestra e installa il profilo "auto".
-- Vuoto = il pulsante "Addestra e installa modello" del pannello resta spento.
C.addestra = [[K:\AI\Auto_Editing\AI_BreathClick\addestra_tutto.ps1]]

-- Vuoi che le regioni si chiamino "BC: fiato 3" invece di "BC: fiato"?
C.numera_regioni = true

-- Tipo di regione creata da BreathClick_Annota.lua, quello che aggiunge a
-- mano la regione che l'analisi non ha proposto.
-- "fiato" e' il caso normale (il fiato che il DSP non trova); "click" per
-- annotare un click. Il tipo conta per l'export e per l'addestramento.
C.annota_tipo = "fiato"

return C

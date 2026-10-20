-- ============================================================================
--  BreathClick_Main.lua  -  Pannello di controllo
--
--  Un pannello solo, con dentro tutto: sorgente, regolazioni, anteprima e
--  scelta di cosa fare. Sostituisce gli script separati.
--
--  Richiede ReaImGui (è già installato: reaper_imgui-x64.dll in UserPlugins).
--
--  PERCHE' UN PANNELLO E NON DEI PULSANTI IN UNA TOOLBAR
--  ---------------------------------------------------
--  Perché le regolazioni si cambiano mentre si ascolta. Con un pannello vedi
--  il risultato, sposti uno slider, rilanci, e sei ancora li'. Con i pulsanti
--  in toolbar ogni prova e' un giro di menu.
--
--  Il pannello non fa niente da solo: analizza solo quando premi Anteprima o
--  Applica. A REAPER chiuso, o col pannello chiuso, pesa zero.
-- ============================================================================

-- ---------------------------------------------------------------------------
--  Dove sono gli altri file: accanto a questo script.
-- ---------------------------------------------------------------------------
local funzione = debug.getinfo(1, "S").source:sub(2)
local cartella = funzione:match("^(.*)[/\\][^/\\]*$") or "."

-- ---------------------------------------------------------------------------
--  ReaImGui c'e'?
-- ---------------------------------------------------------------------------
if not reaper.ImGui_CreateContext then
    reaper.ShowMessageBox(
        "ReaImGui non e' installato.\n\n" ..
        "Serve per il pannello. Si installa da ReaPack:\n" ..
        "    Estensioni -> ReaPack -> Sincronizza i pacchetti\n" ..
        "e cerca 'ReaImGui'.\n\n" ..
        "In alternativa si possono usare gli script senza pannello\n" ..
        "(BreathClick_Analizza.lua, BreathClick_Dimezza.lua, ...).",
        "BreathClick", 0)
    return
end

local L = dofile(cartella .. "/BreathClick_lib.lua")
local cfg = L.config()
if not cfg then return end

-- ---------------------------------------------------------------------------
--  Stato del pannello
--
--  Vive quanto la finestra: chiudendola si torna ai valori del file di
--  configurazione. E' voluto: le prove non devono lasciare tracce.
-- ---------------------------------------------------------------------------
local S = {
    sorgente = cfg.sorgente == "ai" and 2 or 1,   -- 1 = DSP, 2 = AI
    profilo = "base",                             -- modello scelto
    profili = {},                                 -- elenco letto dal disco
    soglia_fiati = cfg.soglia_fiati,
    soglia_click = cfg.soglia_click,
    azione = 1,                                   -- 1 regioni, 2 taglia, 3 dimezza
    attenua_db = cfg.attenua_fiati_db,
    proponi_di_piu = false,                       -- per l'annotazione, non per l'uso
    rileva_click = cfg.rileva_click ~= false,     -- default: solo fiati
    stato = "Scegli un item e premi Anteprima.",
    colore_stato = { 0.75, 0.75, 0.75 },

    -- Risultato dell'ultima anteprima, tenuto per l'applicazione.
    eventi = nil,
    item = nil,
    anteprima_fatta = false,
}

local ctx = reaper.ImGui_CreateContext("BreathClick AI Reducer")

-- I modelli disponibili si leggono una volta all'avvio: cambiare
-- cartella mentre il pannello e' aperto non e' un caso che capiti.
S.profili = L.profili_disponibili(cfg)
if #S.profili > 0 then S.profilo = S.profili[1] end

local function messaggio(testo, r, g, b)
    S.stato = testo
    S.colore_stato = { r or 0.75, g or 0.75, b or 0.75 }
end

-- ---------------------------------------------------------------------------
--  Lavoro vero: analizza l'item selezionato
-- ---------------------------------------------------------------------------
local function analizza()
    local item = L.item_selezionati()[1]
    if not item then
        messaggio("Seleziona un item audio.", 1.0, 0.5, 0.4)
        return false
    end

    -- Le regolazioni del pannello hanno la precedenza sul file di
    -- configurazione: e' quello che l'utente sta guardando.
    local locale = {}
    for k, v in pairs(cfg) do locale[k] = v end
    locale.soglia_fiati = S.soglia_fiati
    locale.soglia_click = S.soglia_click
    locale.sorgente = (S.sorgente == 2) and "ai" or "dsp"
    locale.profilo = S.profilo
    locale.rileva_click = S.rileva_click

    -- Modalita' annotazione: piu' candidati da correggere. Non e' la modalita'
    -- di produzione (piu' falsi positivi), serve solo a far emergere i fiati
    -- difficili che poi l'utente cancella o conferma.
    if S.proponi_di_piu then
        locale.sensibilita = 1.0
        locale.ai_soglia = 0.30
    else
        locale.sensibilita = nil
        locale.ai_soglia = nil
    end

    -- La rete e' compilata dentro la CLI: nessun Python da controllare.
    if not L.file_esiste(locale.cli) then
        messaggio("Non trovo la CLI: correggi C.cli in BreathClick_config.lua.",
                  1.0, 0.5, 0.4)
        return false
    end

    local eventi, errore = L.analizza_item(item, locale)
    if not eventi then
        messaggio(tostring(errore), 1.0, 0.5, 0.4)
        return false
    end

    -- Solo gli eventi che INIZIANO dentro l'item: la CLI analizza il file
    -- intero, ma una regione fuori dall'item non ha senso (sembrava un
    -- rilevamento "discutibile" su un'altra parte della timeline).
    local da = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local fine_item = da + reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
    local dentro = {}
    for _, e in ipairs(eventi) do
        if e.inizio >= da - 0.001 and e.inizio < fine_item + 0.001 then
            if e.fine > fine_item then e.fine = fine_item end
            if e.fine > e.inizio then dentro[#dentro + 1] = e end
        end
    end
    eventi = dentro

    S.eventi = eventi
    S.item = item
    S.anteprima_fatta = true

    local fiati, click = 0, 0
    for _, e in ipairs(eventi) do
        if e.tipo == "fiato" then fiati = fiati + 1 else click = click + 1 end
    end

    messaggio(string.format("Trovati %d fiati e %d click.", fiati, click),
              0.6, 0.9, 0.6)
    return true
end

-- ---------------------------------------------------------------------------
--  Mostra le regioni trovate (anteprima, non distruttiva)
-- ---------------------------------------------------------------------------
local function intervallo_item(item)
    if not item then return nil, nil end
    local da = reaper.GetMediaItemInfo_Value(item, "D_POSITION")
    local a = da + reaper.GetMediaItemInfo_Value(item, "D_LENGTH")
    return da, a
end

local function mostra_anteprima()
    if not S.eventi then return end

    reaper.Undo_BeginBlock()
    reaper.PreventUIRefresh(1)

    -- Solo le regioni di QUESTO item: le altre tracce non si toccano.
    local da, a = intervallo_item(S.item)
    L.cancella_regioni(cfg, da, a)
    local n = #S.eventi
    for i, e in ipairs(S.eventi) do
        L.aggiungi_regione(cfg, e.inizio, e.fine, e.tipo, i, n)
    end

    reaper.PreventUIRefresh(-1)
    reaper.Undo_EndBlock("BreathClick: anteprima", -1)
    reaper.UpdateArrange()
end

-- ---------------------------------------------------------------------------
--  Applica l'azione scelta
-- ---------------------------------------------------------------------------
local function applica()
    -- Se non c'e' un'anteprima, si analizza adesso.
    --
    -- Pretendere due clic per un'operazione che l'utente ha gia' scelto e'
    -- solo un ostacolo: "Applica" significa "fai quello che ho scelto".
    if not S.anteprima_fatta then
        if not analizza() then return end
    end

    reaper.Undo_BeginBlock()
    reaper.PreventUIRefresh(1)

    local esito

    if S.azione == 1 then
        -- Solo regioni: e' esattamente l'anteprima, resa definitiva.
        mostra_anteprima()
        esito = "Regioni applicate."

    elseif S.azione == 2 then
        -- Taglia: toglie i fiati e chiude il buco.
        mostra_anteprima()
        local fatte, errore = L.accorcia_fiati(cfg, 0.0)
        esito = errore or string.format("Tolti %d fiati.", fatte)

    else
        -- Dimezza: accorcia e chiude il buco.
        mostra_anteprima()
        local fatte, errore = L.accorcia_fiati(cfg, cfg.frazione_dimezza)
        esito = errore or string.format(
            "Accorciati %d fiati al %d%%.",
            fatte, math.floor(cfg.frazione_dimezza * 100 + 0.5))
    end

    reaper.PreventUIRefresh(-1)
    reaper.Undo_EndBlock("BreathClick: applica", -1)
    reaper.UpdateArrange()

    S.anteprima_fatta = false
    messaggio(esito, 0.6, 0.9, 0.6)
end

-- ---------------------------------------------------------------------------
--  Annota a mano una regione (fiato o click) dalla time selection / cursore
-- ---------------------------------------------------------------------------
local function annota(tipo)
    local inizio, fine = reaper.GetSet_LoopTimeRange2(0, false, false, 0, 0, false)
    if not inizio or not fine or fine - inizio < 0.001 then
        inizio = reaper.GetCursorPosition()
        fine = inizio + 0.15
    end

    reaper.Undo_BeginBlock()
    reaper.PreventUIRefresh(1)
    L.aggiungi_regione(cfg, inizio, fine, tipo, nil, nil)
    reaper.PreventUIRefresh(-1)
    reaper.Undo_EndBlock("BreathClick: annota " .. tipo, -1)
    reaper.UpdateArrange()

    messaggio(string.format("Aggiunta regione %s (%.2f-%.2f).", tipo, inizio, fine),
              0.6, 0.9, 0.6)
end

-- ---------------------------------------------------------------------------
--  Gesto protetto
--
--  Se un'azione va in errore mentre l'ImGui e' aperto, l'errore non deve
--  uscire dal frame: altrimenti ReaImGui resta senza End() e il pannello
--  diventa inutilizzabile finche' non riavvii REAPER. Qui l'errore viene
--  catturato e mostrato nella riga di stato.
-- ---------------------------------------------------------------------------
local function protetto(funzione)
    local ok, errore = pcall(funzione)
    if not ok then
        messaggio("Errore: " .. tostring(errore), 1.0, 0.45, 0.4)
    end
end

-- ---------------------------------------------------------------------------
--  Il pannello
-- ---------------------------------------------------------------------------
local function loop()
    local visibile, aperto = reaper.ImGui_Begin(
    ctx, "BreathClick AI Reducer  " .. L.VERSIONE, true)

    if visibile then
        -- --- sorgente ----------------------------------------------------
        reaper.ImGui_Text(ctx, "Sorgente di analisi")
        if reaper.ImGui_RadioButton(ctx, "DSP (incorporato)", S.sorgente == 1) then
            S.sorgente = 1
        end
        reaper.ImGui_SameLine(ctx)
        if reaper.ImGui_RadioButton(ctx, "AI (modello addestrato)", S.sorgente == 2) then
            S.sorgente = 2
        end

        -- La rete e' compilata dentro la CLI: controlliamo quella.
        if not L.file_esiste(cfg.cli) then
            reaper.ImGui_TextColored(ctx,
                reaper.ImGui_ColorConvertDouble4ToU32(1.0, 0.6, 0.3, 1.0),
                "  CLI non trovata: correggi C.cli in BreathClick_config.lua.")
        end

        -- --- modello ------------------------------------------------------
        reaper.ImGui_Separator(ctx)
        reaper.ImGui_Text(ctx, "Modello")

        if #S.profili == 0 then
            reaper.ImGui_TextColored(ctx,
                reaper.ImGui_ColorConvertDouble4ToU32(1.0, 0.6, 0.3, 1.0),
                "  nessun modello trovato accanto alla CLI")
        elseif reaper.ImGui_BeginCombo(ctx, "##modello", S.profilo) then
            for _, nome in ipairs(S.profili) do
                local scelto = (nome == S.profilo)
                if reaper.ImGui_Selectable(ctx, nome, scelto) then
                    S.profilo = nome
                    -- Un modello nuovo invalida l'anteprima: le regioni a
                    -- schermo sono state fatte con un altro.
                    S.anteprima_fatta = false
                    messaggio("Modello: " .. nome, 0.75, 0.75, 0.75)
                end
                if scelto then reaper.ImGui_SetItemDefaultFocus(ctx) end
            end
            reaper.ImGui_EndCombo(ctx)
        end

        reaper.ImGui_Separator(ctx)

        -- --- regolazioni --------------------------------------------------
        reaper.ImGui_Text(ctx, "Regolazioni")
        local cambiato
        local cambiato_click
        cambiato_click, S.rileva_click = reaper.ImGui_Checkbox(
            ctx, "Rileva anche i click", S.rileva_click)
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Se spento, l'analisi produce SOLO fiati: niente regioni click\n" ..
                "da correggere. I click non sono urgenti e si possono aggiungere\n" ..
                "a mano con 'Annota click' quando servono.")
        end
        cambiato, S.soglia_fiati = reaper.ImGui_SliderDouble(
            ctx, "Soglia fiati", S.soglia_fiati, 0.005, 0.100, "%.3f")
        if S.rileva_click then
            cambiato, S.soglia_click = reaper.ImGui_SliderDouble(
                ctx, "Soglia click", S.soglia_click, 0.30, 0.90, "%.2f")
        end
        cambiato, S.attenua_db = reaper.ImGui_SliderDouble(
            ctx, "Attenuazione fiati (dB)", S.attenua_db, -36.0, 0.0, "%.1f")

        reaper.ImGui_Separator(ctx)

        -- --- cosa fare ----------------------------------------------------
        reaper.ImGui_Text(ctx, "Cosa fare con i rilevamenti")
        if reaper.ImGui_RadioButton(ctx, "Solo regioni (non tocca l'audio)",
                                     S.azione == 1) then
            S.azione = 1
        end
        if reaper.ImGui_RadioButton(ctx, "Taglia e chiudi il buco",
                                     S.azione == 2) then
            S.azione = 2
        end
        if reaper.ImGui_RadioButton(ctx, "Dimezza i fiati",
                                     S.azione == 3) then
            S.azione = 3
        end

        -- Il dimezzamento e il taglio sono distruttivi per l'arrangiamento
        -- (anche se annullabili): si dice, cosi' non e' una sorpresa.
        if S.azione ~= 1 then
            reaper.ImGui_TextColored(ctx,
                reaper.ImGui_ColorConvertDouble4ToU32(0.9, 0.8, 0.4, 1.0),
                "  Modifica l'arrangiamento. Ctrl+Z annulla.")
        end

        reaper.ImGui_Separator(ctx)

        -- --- pulsanti -----------------------------------------------------
        if reaper.ImGui_Button(ctx, "Anteprima") then
            protetto(function()
                analizza()
                mostra_anteprima()
            end)
        end

        reaper.ImGui_SameLine(ctx)

        if reaper.ImGui_Button(ctx, "Applica") then
            protetto(applica)
        end

        reaper.ImGui_SameLine(ctx)

        -- Scorciatoia per il caso piu' frequente: dimezza i fiati
        -- dell'anteprima e chiude il buco, in un colpo solo.
        if reaper.ImGui_Button(ctx, "Dimezza") then
            if not S.eventi or not S.anteprima_fatta then
                messaggio("Prima Anteprima, poi Dimezza.", 1.0, 0.7, 0.3)
            else
                protetto(function()
                    S.azione = 3
                    applica()
                end)
            end
        end
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Dimezza i fiati dell'anteprima e chiude il buco.\n" ..
                "Ctrl+Z annulla. Usa Applica per Taglia/solo regioni.")
        end

        reaper.ImGui_SameLine(ctx)

        if reaper.ImGui_Button(ctx, "Pulisci regioni") then
            protetto(function()
                reaper.Undo_BeginBlock()
                local tolte = L.cancella_regioni(cfg)
                reaper.Undo_EndBlock("BreathClick: pulisci", -1)
                reaper.UpdateArrange()
                S.anteprima_fatta = false
                messaggio(string.format("Cancellate %d regioni.", tolte),
                          0.6, 0.9, 0.6)
            end)
        end

        reaper.ImGui_SameLine(ctx)

        -- ------------------------------------------------------------------
        --  Le regioni che hai CORRETTO diventano dati di addestramento.
        --
        --  Correggere e' un gesto che fai comunque mentre ascolti:
        --  cancelli le regioni sbagliate, sposti i bordi di quelle giuste.
        --  Quello che resta e' la verita' a terra, e non costa niente in
        --  piu' rispetto al lavoro che fai gia'.
        -- ------------------------------------------------------------------
        if reaper.ImGui_Button(ctx, "Esporta verita'") then
            local n, errore = L.esporta_annotazioni(cfg, cfg.annotazioni)
            if errore then
                messaggio(tostring(errore), 1.0, 0.5, 0.4)
            else
                messaggio(string.format(
                    "Esportate %d regioni. I fiati mancanti vanno aggiunti con Annota, " ..
                    "altrimenti non entrano nella verita'.", n), 0.9, 0.8, 0.4)
            end
        end

        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Salva le regioni rimaste dopo le tue correzioni.\n" ..
                "Sono i dati con cui il modello impara dai tuoi errori.\n\n" ..
                "ATTENZIONE: vengono esportate SOLO le regioni presenti.\n" ..
                "I fiati che l'analisi non ha trovato vanno aggiunti con\n" ..
                "BreathClick_Annota, altrimenti non finiscono nella verita'.")
        end

        -- ------------------------------------------------------------------
        --  Addestramento: correzioni, modello
        --
        --  La verita' completa serve per MISURARE. Per addestrare basta
        --  molto meno: cio' che il rilevatore ha proposto e che hai lasciato
        --  diventa positivo, cio' che hai cancellato negativo, cio' che hai
        --  aggiunto positivo. Il resto resta sconosciuto.
        -- ------------------------------------------------------------------
        reaper.ImGui_Separator(ctx)
        reaper.ImGui_Text(ctx, "Addestramento del modello")
        reaper.ImGui_Text(ctx, "Correggi le regioni; aggiungi i fiati mancanti.")
        reaper.ImGui_Text(ctx, "Poi esporta le correzioni, non serve annotare tutto.")

        local cambiato, proponi = reaper.ImGui_Checkbox(
            ctx, "Proponi di piu' (per correggere)", S.proponi_di_piu)
        if cambiato then S.proponi_di_piu = proponi end
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Alza la sensibilita' e abbassa la soglia del modello:\n" ..
                "compaiono piu' candidati da accettare o cancellare.\n" ..
                "Non usarla per applicare: servono solo a etichettare.")
        end

        if reaper.ImGui_Button(ctx, "Annota fiato") then annota("fiato") end
        reaper.ImGui_SameLine(ctx)
        if reaper.ImGui_Button(ctx, "Annota click") then annota("click") end

        if reaper.ImGui_Button(ctx, "Esporta correzioni") then
            if not S.eventi then
                messaggio("Prima Anteprima, poi correggi: le proposte servono per i negativi.",
                          1.0, 0.7, 0.3)
            else
                local p, n, percorso, errore = L.scrivi_correzioni_item(
                    cfg, S.item, S.eventi)
                if errore then
                    messaggio(tostring(errore), 1.0, 0.5, 0.4)
                else
                    messaggio(string.format(
                        "Correzioni: %d positive, %d negative in %s",
                        p, n, tostring(percorso)), 0.6, 0.9, 0.6)
                end
            end
        end
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Confronta le proposte dell'anteprima con le regioni rimaste:\n" ..
                "presenti = positivo, cancellate = negativo, aggiunte = positivo.\n" ..
                "I candidati non visti restano sconosciuti.\n" ..
                "Scrive <file>.dataset.json nella cartella delle annotazioni.")
        end

        if reaper.ImGui_Button(ctx, "Addestra e installa modello") then
            if not cfg.addestra or cfg.addestra == "" then
                messaggio("Configura C.addestra in BreathClick_config.lua.", 1.0, 0.6, 0.3)
            else
                local risposta = reaper.ShowMessageBox(
                    "Addestrare adesso?\n\nREAPER restera' fermo per alcuni secondi " ..
                    "mentre girano gli script Python.\n\nContinuare?",
                    "BreathClick", 4)
                if risposta == 6 then
                    local comando = 'powershell -NoProfile -ExecutionPolicy Bypass -File ' ..
                                    L.virgolette(cfg.addestra)
                    messaggio("Addestramento in corso...", 0.9, 0.8, 0.4)
                    reaper.ExecProcess(comando, cfg.timeout_ms)

                    S.profili = L.profili_disponibili(cfg)
                    local trovato = nil
                    for _, nome in ipairs(S.profili) do
                        if nome == "auto" then trovato = nome end
                    end
                    if trovato then
                        S.profilo = trovato
                        messaggio("Modello 'auto' installato e selezionato.",
                                  0.6, 0.9, 0.6)
                    else
                        messaggio("Addestramento terminato, ma 'auto' non c'e': " ..
                                  "guarda la console o il log.", 1.0, 0.5, 0.4)
                    end
                end
            end
        end
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Esegue addestra_tutto.ps1: dataset, addestramento, profilo 'auto'.\n" ..
                "Il modello diventa selezionabile qui senza ricompilare.")
        end

        if reaper.ImGui_Button(ctx, "Diagnostica") then
            local righe = {
                "BreathClick " .. L.VERSIONE,
                "Cartella script: " .. tostring(cartella),
                "CLI: " .. tostring(cfg.cli),
                "  esiste: " .. tostring(L.file_esiste(tostring(cfg.cli))),
                "Sorgente: " .. tostring(S.sorgente),
                "Profilo: " .. tostring(S.profilo),
                "Script addestramento: " .. tostring(cfg.addestra),
            }
            for _, nome in ipairs(S.profili) do
                righe[#righe + 1] = "  modello: " .. nome
            end
            reaper.ShowMessageBox(table.concat(righe, "\n"),
                                 "BreathClick - diagnostica", 0)
        end

        reaper.ImGui_Separator(ctx)

        -- --- stato --------------------------------------------------------
        reaper.ImGui_TextColored(ctx,
            reaper.ImGui_ColorConvertDouble4ToU32(
                S.colore_stato[1], S.colore_stato[2], S.colore_stato[3], 1.0),
            S.stato)

        reaper.ImGui_End(ctx)
    end

    if aperto then
        reaper.defer(loop)
    else
        -- Alla chiusura si tolgono le regioni di anteprima: non devono
        -- restare in giro se non sono state applicate.
        if S.anteprima_fatta then
            reaper.Undo_BeginBlock()
            local da, a = intervallo_item(S.item)
            L.cancella_regioni(cfg, da, a)
            reaper.Undo_EndBlock("BreathClick: chiudi anteprima", -1)
            reaper.UpdateArrange()
        end
    end
end

reaper.defer(loop)

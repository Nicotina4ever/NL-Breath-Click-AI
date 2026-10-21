-- ============================================================================
--  BreathClickNext.lua - pannello minimo P1
--
--  Flusso: seleziona -> annota/analizza -> correggi -> applica.
--  In P1 non c'e' AI: le regioni sono create a mano (o con "Annota fiato").
--  L'audio non viene mai riscritto: si scrive un volume envelope.
--
--  Caricare questo file come ReaScript. Richiede ReaImGui.
-- ============================================================================

local funzione = debug.getinfo(1, "S").source:sub(2)
local cartella = funzione:match("^(.*)[/\\][^/\\]*$") or "."

if not reaper.ImGui_CreateContext then
    reaper.ShowMessageBox(
        "ReaImGui non e' installato.\n\n" ..
        "Si installa da ReaPack: Estensioni -> ReaPack -> Sincronizza i pacchetti,\n" ..
        "cerca 'ReaImGui' e installalo.\n\n" ..
        "BreathClick Next usa ReaImGui solo per il pannello: il motore di editing\n" ..
        "e' indipendente.",
        "BreathClick Next", 0)
    return
end

local B = dofile(cartella .. "/bcnext_core.lua")
local E = dofile(cartella .. "/bcnext_envelope.lua")
local M = dofile(cartella .. "/bcnext_edit.lua")
local C = B.config

local ctx = reaper.ImGui_CreateContext("BreathClick Next")

local S = {
    db = C.attenua_db,
    fade_ms = C.fade_ms,
    motore = C.motore_envelope == "track" and 2 or 1,
    stato = "Seleziona item o traccia, crea le regioni, poi Applica.",
    colore = { 0.75, 0.75, 0.75 },
    snapshots = {},
    eventi = {},
    piano = nil,
    ultimo = nil,
}

local function messaggio(testo, r, g, b)
    S.stato = testo
    S.colore = { r or 0.75, g or 0.75, b or 0.75 }
end

local function motore()
    return S.motore == 2 and "track" or "take"
end

-- ---------------------------------------------------------------------------
--  Lettura dello stato: sempre dalle regioni attuali, mai da una cache.
-- ---------------------------------------------------------------------------
local function aggiorna_eventi(silenzioso)
    local items, errore = B.item_bersaglio()
    if #items == 0 then
        S.snapshots, S.eventi, S.piano = {}, {}, nil
        if not silenzioso then messaggio(errore, 1, 0.55, 0.45) end
        return false
    end

    local snapshots = {}
    for _, item in ipairs(items) do
        local s, motivo = B.snapshot(item)
        if not s then
            S.snapshots, S.eventi, S.piano = {}, {}, nil
            if not silenzioso then
                messaggio("Item non supportato: " .. tostring(motivo), 1, 0.55, 0.45)
            end
            return false
        end
        snapshots[#snapshots + 1] = s
    end

    local eventi, motivo = B.eventi_da_regioni(snapshots)
    S.snapshots = snapshots
    S.piano = nil
    if not eventi then
        S.eventi = {}
        if not silenzioso then messaggio(motivo, 1, 0.75, 0.35) end
        return false
    end

    S.eventi = eventi
    if not silenzioso then
        messaggio(string.format("%d respiri su %d item. Correggi le regioni, poi Applica.",
            #eventi, #snapshots), 0.6, 0.9, 0.6)
    end
    return true
end

-- ---------------------------------------------------------------------------
--  Annota un respiro sulla time selection o sul cursore
-- ---------------------------------------------------------------------------
local function annota_fiato()
    if #S.snapshots == 0 then
        if not aggiorna_eventi(true) then
            messaggio("Seleziona prima un item o una traccia audio.", 1, 0.55, 0.45)
            return
        end
    end

    local a, b = reaper.GetSet_LoopTimeRange2(0, false, false, 0, 0, false)
    if not a or not b or (b - a) < 0.005 then
        a = reaper.GetCursorPosition()
        b = a + 0.15
    end

    local proprietario = nil
    for _, s in ipairs(S.snapshots) do
        if a >= s.pos - C.eps and b <= s.fine + C.eps then
            if proprietario then
                messaggio("La selezione cade in piu' item: seleziona un solo item.", 1, 0.55, 0.45)
                return
            end
            proprietario = s
        end
    end
    if not proprietario then
        messaggio("La selezione deve stare dentro un item analizzato.", 1, 0.55, 0.45)
        return
    end

    reaper.Undo_BeginBlock2(0)
    local id = reaper.AddProjectMarker2(0, true, a, b,
        C.prefisso .. C.nome_fiato, -1, C.colore_fiato or 0)
    reaper.Undo_EndBlock2(0, "BreathClick Next: annota fiato", -1)
    if type(id) ~= "number" or id < 0 then
        messaggio("REAPER non ha creato la regione. Ctrl+Z e riprova.", 1, 0.5, 0.4)
        return
    end
    aggiorna_eventi(true)
    messaggio(string.format("Annotato fiato a %s - %s",
        B.formatta_tempo(a), B.formatta_tempo(b)), 0.6, 0.9, 0.6)
end

-- ---------------------------------------------------------------------------
--  Ascolta la zona del primo respiro
-- ---------------------------------------------------------------------------
local function ascolta()
    local evento = S.eventi[1]
    local a, b
    if evento then
        a, b = evento.inizio, evento.fine
    else
        a, b = reaper.GetSet_LoopTimeRange2(0, false, false, 0, 0, false)
    end
    if not a or not b or b <= a then
        messaggio("Nessun respiro da ascoltare.", 1, 0.75, 0.35)
        return
    end
    reaper.GetSet_LoopTimeRange2(0, true, false, a, b, false)
    reaper.SetEditCurPos(a, true, false)
    reaper.Main_OnCommand(1007, 0) -- Trasporto: Play
    messaggio("Ascolto: " .. B.formatta_tempo(a) .. " - " .. B.formatta_tempo(b),
              0.75, 0.85, 0.9)
end

-- ---------------------------------------------------------------------------
--  Applica
-- ---------------------------------------------------------------------------
local function applica()
    -- Rilegge SEMPRE le regioni attuali: le correzioni manuali hanno la
    -- precedenza e le proposte cancellate non vengono applicate.
    if not aggiorna_eventi(true) then
        messaggio("Nessun respiro valido da applicare. Controlla le regioni.", 1, 0.6, 0.4)
        return
    end

    local piano, errore = M.pianifica(S.snapshots, S.eventi, S.db,
                                      S.fade_ms / 1000.0, motore())
    if not piano then
        messaggio(tostring(errore), 1, 0.55, 0.45)
        return
    end
    S.piano = piano

    if piano.da_applicare == 0 then
        messaggio("Nessuna nuova attenuazione: " .. M.riepilogo(piano), 0.9, 0.8, 0.4)
        return
    end

    local risposta = reaper.ShowMessageBox(string.format(
        "Attenuare %d respiri di %.1f dB con fade di %.0f ms?\n\n" ..
        "Motore: volume envelope %s.\n" ..
        "Nessun WAV viene modificato; nessun item viene spostato o diviso.\n" ..
        "Un solo Ctrl+Z annulla l'operazione.\n\n" ..
        "Consigliato: prova su una copia del progetto.",
        piano.da_applicare, S.db, S.fade_ms,
        motore() == "take" and "della take" or "della traccia"),
        "BreathClick Next - conferma", 4)
    if risposta ~= 6 then
        messaggio("Operazione annullata.", 0.75, 0.75, 0.75)
        return
    end

    local quanti, err, dettagli = M.applica(piano)
    if err then
        messaggio(tostring(err), 1, 0.5, 0.4)
        return
    end
    S.ultimo = dettagli
    S.piano = nil
    aggiorna_eventi(true)
    messaggio(string.format(
        "Attenuati %d respiri (%.1f dB). WAV intatti. Ctrl+Z per annullare.",
        quanti, S.db), 0.6, 0.9, 0.6)
end

local function annulla()
    local ok, errore = M.annulla()
    if not ok then
        messaggio("Annulla: " .. tostring(errore), 0.9, 0.8, 0.4)
        return
    end
    aggiorna_eventi(true)
    messaggio("Ultima operazione annullata.", 0.6, 0.9, 0.6)
end

local function protetto(funzione)
    local ok, errore = pcall(funzione)
    if not ok then
        messaggio("Errore: " .. tostring(errore), 1, 0.45, 0.4)
    end
end

-- ---------------------------------------------------------------------------
--  Pannello
-- ---------------------------------------------------------------------------
local function loop()
    local visibile, aperto = reaper.ImGui_Begin(
        ctx, "BreathClick Next  " .. C.versione, true)

    if visibile then
        reaper.ImGui_Text(ctx,
            "1. Seleziona item/traccia.  2. Crea le regioni del respiro.  3. Applica.")
        reaper.ImGui_Text(ctx,
            "P1: nessuna AI. Le regioni sono l'anteprima; l'audio non viene toccato.")

        reaper.ImGui_Separator(ctx)
        reaper.ImGui_Text(ctx, "Impostazioni")

        local cambiato
        cambiato, S.db = reaper.ImGui_SliderDouble(
            ctx, "Attenuazione (dB)", S.db, -36.0, 0.0, "%.1f")
        cambiato, S.fade_ms = reaper.ImGui_SliderDouble(
            ctx, "Fade (ms)", S.fade_ms, C.fade_min_ms, C.fade_max_ms, "%.0f")

        if reaper.ImGui_BeginCombo(ctx, "Motore", motore() == "take" and "Take" or "Traccia") then
            if reaper.ImGui_Selectable(ctx, "Take (consigliato)", S.motore == 1) then
                S.motore = 1
            end
            if reaper.ImGui_Selectable(ctx, "Traccia (ripiego)", S.motore == 2) then
                S.motore = 2
            end
            reaper.ImGui_EndCombo(ctx)
        end
        if reaper.ImGui_IsItemHovered(ctx) then
            reaper.ImGui_SetTooltip(ctx,
                "Take: envelope della singola take, non tocca la traccia.\n" ..
                "Traccia: envelope della traccia, puo' attenuare anche altri item\n" ..
                "che si sovrappongono (il preflight li rifiuta).")
        end

        reaper.ImGui_Separator(ctx)

        if reaper.ImGui_Button(ctx, "Analizza") then
            protetto(function() aggiorna_eventi(false) end)
        end
        reaper.ImGui_SameLine(ctx)
        if reaper.ImGui_Button(ctx, "Annota fiato") then
            protetto(annota_fiato)
        end
        reaper.ImGui_SameLine(ctx)
        if reaper.ImGui_Button(ctx, "Ascolta") then
            protetto(ascolta)
        end

        if reaper.ImGui_Button(ctx, "Applica") then
            protetto(applica)
        end
        reaper.ImGui_SameLine(ctx)
        if reaper.ImGui_Button(ctx, "Annulla (Ctrl+Z)") then
            protetto(annulla)
        end

        reaper.ImGui_Separator(ctx)

        if #S.eventi == 0 then
            reaper.ImGui_Text(ctx, "Nessun respiro nell'anteprima.")
        else
            reaper.ImGui_Text(ctx, string.format("Respiro  Inizio        Fine          Durata   Item",
                #S.eventi))
            local massimo = math.min(#S.eventi, 12)
            for i = 1, massimo do
                local e = S.eventi[i]
                local s = e.snapshot
                reaper.ImGui_Text(ctx, string.format(
                    "%2d      %-12s %-12s %5.0f ms  %.2fs",
                    i, B.formatta_tempo(e.inizio), B.formatta_tempo(e.fine),
                    e.durata * 1000.0, s.pos))
            end
            if #S.eventi > massimo then
                reaper.ImGui_Text(ctx, string.format("... e altri %d", #S.eventi - massimo))
            end
        end

        if S.piano then
            reaper.ImGui_Text(ctx, M.riepilogo(S.piano))
        end

        reaper.ImGui_Separator(ctx)
        reaper.ImGui_TextColored(ctx,
            reaper.ImGui_ColorConvertDouble4ToU32(
                S.colore[1], S.colore[2], S.colore[3], 1.0), S.stato)

        reaper.ImGui_End(ctx)
    end

    if aperto then
        reaper.defer(loop)
    end
end

reaper.defer(loop)

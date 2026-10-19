# BreathClick

Editor + CLI + script Lua per togliere respiri e click dal voice over.
L'audio originale non viene mai modificato: le correzioni si applicano su una
copia e ogni operazione e' annullabile.

**Niente VST3 e niente estensione C++**: l'integrazione con REAPER usa gli
script Lua (REAPER li carica solo quando lanci l'azione) e il modello gira
nella CLI, in un processo separato.

## Struttura

    AI_BreathClick\            questo repository
      core/                    DSP, feature, rilevatori, modelli
      cli/                     bc_cli.exe
      editor/                  bc_editor.exe
      reaper_lua/              script per REAPER (il pannello e' BreathClick_Main.lua)
      training/                copia degli strumenti di addestramento
      models/                  profili selezionabili
      tests/ tools/ installer/ scripts/ docs/
      addestra_tutto.ps1       dataset + rete + profilo "auto"
      deploy_reaper.ps1        aggiorna gli script in REAPER

    AI_Fiati\                 dati e strumenti di lavoro (fuori git)
      _lavoro\modello\        dataset.json, annotazioni, pesi, rete.json
      strumenti\               valuta.py, addestra_*.py, verita.py, installa_modello.py
      STATO_ADDESTRAMENTO.txt

    materiale_flat\           audio dell'utente, analisi a mano, progetto REAPER
    python_win\               Python con numpy/sklearn per il training
    da_eliminare\             archivio (niente cancellato: si puo' ripristinare)

## Build e prove

    .\build.ps1 -Test          # 10/10

## REAPER

    .\deploy_reaper.ps1
    # oppure
    .\installer\install.ps1 -ConScriptLua

Basta caricare in REAPER **BreathClick_Main.lua**: nel pannello ci sono
Anteprima, correzioni, Annota, Esporta correzioni, Addestra e installa,
Diagnostica. Di default l'analisi rileva **solo fiati**; i click si escludono
con la casella "Rileva anche i click" (default spenta) o con
`--mode breath` da CLI. Le altre azioni (Analizza, AnalizzaTraccia, Dimezza, Taglia,
Pulisci, Annota) servono solo se vuoi una scorciatoia separata.

## Addestramento

Il modo rapido, dal pannello:

1. Anteprima (eventualmente "Proponi di piu'");
2. correggi, aggiungi i fiati mancanti con Annota;
3. **Esporta correzioni** (non serve la verita' completa);
4. **Addestra e installa modello** -> profilo "auto".

Oppure:

    .\addestra_tutto.ps1

La verita' completa ("Esporta verita'") serve per misurare con
`AI_Fiati\strumenti\valuta.py`, non per ogni take.

## Stato e regole

- Stato aggiornato: [STATO_PROGETTO.md](STATO_PROGETTO.md)
- Guida script REAPER: [reaper_lua/LEGGIMI.txt](reaper_lua/LEGGIMI.txt)
- Regole di riordino: [AGENTS.md](AGENTS.md)
- Documenti storici: `docs\` (3.0.0, plugin/estensione); il riferimento
  attuale e' questo README + STATO_PROGETTO + reaper_lua/LEGGIMI.

Archivio del riordino 19/10: `K:\AI\Auto_Editing\da_eliminare\riordino_19-10\`
(VST3/estensione/SDK, ONNX/Respiro-en, pacchetto 3.0, riferimenti, vecchi
documenti e script).

# STATO — BreathClick Studio 1.0.0-rc.1

Aggiornato 2026-10-23. Candidate per collaudo, **non versione finale 1.0**.
Repository `K:/AI/Auto_Editing/AI_BreathClick`, branch `codex/studio-v1`.
Non ripetere la presa in carico iniziale: completata dal checkpoint
`86f9bda999375ba4ab34b49ac160e31fdb551234`. `studio-breathclick` resta su quel commit.

## Traguardi e commit locali

- `8c7a7bd`: worker anteprima cancellabile, debounce, cache feature, Prima/Dopo.
- `2f404df`: checkpoint verificato di calibratore, persistenza e riconciliazione.
- `1e8c6ed`: impostazioni complete al motore, sessioni/progetti, gain/fade e
  attenuazione/riparazione per regione, cronologia atomica e correzioni verificate.
- In consolidamento: versione unica 1.0.0-rc.1, dipendenze fissate, test con binari
  espliciti, fixture sintetiche sostitutive, packaging e verifica isolata.

## Prove realmente eseguite

- Baseline 0.2.1: Release + 26/26 CTest desktop in 69,23 s; ZIP originale
  invariato, 33 file / 33 dipendenze PE, GUI con/senza LAME e CLI selftest.
  Primo tentativo nel sandbox: sei fallimenti di accesso alle finestre;
  ripetizione desktop passata. Non sono regressioni dell'applicazione.
- Anteprima: Release + 27/27 in 72,64 s; richieste rapide 310 ms/100 cambi.
- Ripresa/checkpoint: 28/28 in 83,62 s. Fixture del test denso corretta per usare
  eventi inclusi della standalone; asserzioni mantenute, provenienza restore corretta.
- Workflow completo: **28/28 in 74,86 s**, `build/workflow-ctest.log`.
- Candidate: Release + **29/29 in 73,74 s**, nessun test saltato,
  `build/rc-final-ctest.log`. 600 regioni: **5,79 ms/ridisegno**; 100 cambi
  impostazioni: **364 ms**. Sono tempi del banco di sviluppo, non FPS audio.
- Nuova prova nativa: import/sessione/export WAV, FLAC e MP3 stereo sintetici,
  canali/durata/hash delle sorgenti. Primo tentativo del nuovo test fallito per
  import Python incorporato; corretto e ripetuto nell'intera suite verde.
- `scripts/verify_dependencies.ps1`: **111 file SHA-256 conformi**, nessun download.
- Build separata e nuova verifica ZIP: prossime verifiche, non ancora dichiarate.
- Da `6d70e46`: build separata riuscita e **29/29 in 75,31 s**, fixture private
  assenti (`build/clean-ctest.log`). Primo ZIP: audio e codec opzionale passati,
  prova progetto fallita su percorsi profondi dell'estrazione. NON consegnare
  il primo ZIP come verificato. In correzione: percorsi nativi estesi per i
  salvataggi atomici/sessioni e nomi snapshot compatti; nuovo test >260 caratteri
  passato. Ripetere suite, commit, build separata e ZIP. Log `build/verify-rc.log`.
- Correzioni finali verificate: **29/29 in 73,70 s**, log
  `build/transport-ctest.log`; percorsi lunghi e coordinate A/B/stop/follow
  allineate alla TimeMap. Ora rigenerare archivio sorgente e ZIP da questo
  checkpoint e ripetere l'intera verifica del pacchetto estratto.

## Comportamento verificato

Workflow Importa → Rileva → Revisiona → Anteprima → Esporta. Originali protetti
anche da alias di percorso. Attenua mantiene i frame; MP3 lossy, FLAC solo input.
Impostazioni avanzate passano al motore e vengono ripristinate da progetto/sessione;
cache delle feature in memoria per la vita del dialogo, nessuna cache audio su disco.
Regioni manuali, esclusioni, modifiche e conflitti conservati dalla riconciliazione.
Undo/Redo di gruppo ripristina audio, regioni e journal; il drag sospende render e
salvataggi; autosave solo con nuove modifiche. Sessioni di progetto in generazioni
immutabili: un errore non sostituisce a meta' il salvataggio precedente.

Calibratore: solo label umane abilitate; split per SHA-256 PCM, copie e doppioni
separati, soglia sul training, valutazione sul file separato con miss/FP distinti.
Misura il filtro realmente applicabile: nessun recupero fittizio dei mancati.
L'export correzioni non include decisioni editoriali o harness. Profili schema 1
rifiutati senza sovrascriverli. Nessun fine-tuning o miglioramento percettivo dichiarato.

## Prossima azione concreta

1. Commit della configurazione RC verificata (solo sorgenti/docs/test/script).
2. Checkout sorgente separato da quel commit, dipendenze condivise in sola lettura;
   configure con `BC_REQUIRE_RELEASE_TESTS=ON`, Python esplicito, fixture vuote;
   build Release e tutti i 29 CTest sul desktop.
3. Package da quei binari con `scripts/package_studio.ps1`; verifica con
   `scripts/verify_release.ps1 -PythonExecutable <python> -RunGuiTests`.
4. Registrare hash ZIP, commit sorgente, log ed esiti; aggiornare acceptance.

## Collaudi reali ancora aperti

- Windows pulito senza Visual Studio: non eseguito.
- DPI 125/150% e tema chiaro/scuro: non completamente eseguiti.
- Follow con uscita audio reale e ascolto professionale Attenua/Taglia/Dimezza.
- Calibratore end-to-end su due registrazioni umane verificate.
- WAV/MP3/FLAC reali nel contesto d'uso dell'utente.

Foglio breve: `docs/COLLAUDO_RC.md`. Fino alla chiusura la build resta RC.
Limiti: dispositivo Windows predefinito, bext TimeReference originale dopo tagli,
fusione AI/DSP da valutare su voci reali; niente installer certificato.

## Confini e ripresa

REAPER non avviato ne' modificato; originali, AI_Fiati/dataset/pesi e configurazioni
globali intatti; nessun push. `build/`, `dist/`, `third_party/` e ONNX ignorati.
ZIP baseline preservato: SHA-256
`295b462d3ef234e9341dd9a7fd7f5c54ffc7cbce1d0f05c3a4c6e246f414884c`.
Nessun file nuovo sciolto in radice; artefatti sotto build/dist. Riferimenti:
`BUILDING.md`, `docs/STUDIO_V1_PROGRESS.md`, `docs/ACCEPTANCE_V1.md`.

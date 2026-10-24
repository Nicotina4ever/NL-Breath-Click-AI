# STATO — BreathClick Studio 1.0.0-rc.2

Aggiornato 2026-10-24, branch locale `codex/studio-v1`. Missione funzionale RC2
completata e verificata sul workspace; checkpoint e packaging in preparazione.
Non chiamare 1.0 finale questa candidate. Non ripetere audit o sviluppo completato.

- Baseline RC1 `08585f6`, tag locale `studio-1.0.0-rc.1`, ZIP preservato:
  `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
- Build Release RC2 riuscita; **31/31 CTest in 102,39 s**, nessun test saltato,
  log `build/rc2-final-ctest.log`. 600 regioni 5,61 ms/ridisegno; 100 cambi 300 ms.
- Nuova suite Win32: pixel durante/dopo drag, capture/cancel/autoscroll, confini,
  Ctrl/Shift e intervallo, manuali, Undo/Redo, filtri/click, Originale/Elaborato,
  nuova analisi e label, campioni WAV preview/export entro quantizzazione.
- Copie collaudi A/B: stessi 34/14 intervalli applicati, 0 rifiutati; durata
  invariata e delta fuori interventi 0.0. B conserva 13 negativi e 3 mancati
  positivi; nessuna perdita o conversione negativa->positiva. Fusion realmente
  eseguita, 12.706/4.642 frame. Log `build/rc2-professional.log`.
- Dipendenze: 111/111 SHA conformi. Nessun modello/dataset/originale modificato;
  nessun push, REAPER o configurazione globale. File privati solo sotto build.

Registro completo e difetti corretti: `docs/RC2_PROGRESS.md`. Missione e matrice
prove: `docs/MISSION_RC2.md`, `docs/RC2_ACCEPTANCE.md`. RC1 storica:
`docs/RELEASE_VALIDATION_RC1.md`. Guida umana: `docs/COLLAUDO_RC2.md`.

## Prossima azione concreta

Creare il checkpoint locale dei soli sorgenti/docs/test verificati. Da quel
commit produrre archivio sorgente nuovo, build Release da zero e tutti i 31
test con dipendenze fissate, poi `scripts/package_studio.ps1` e verifica dello
ZIP estratto con `-PythonExecutable ... -RunGuiTests`. Registrare commit, hash
ZIP e risultati in `docs/RELEASE_VALIDATION.md`; conservare la RC1 invariata.

## Collaudi umani ancora necessari

Ascolto professionale dei raccordi e della voce, uso sul dispositivo reale,
Windows pulito senza Visual Studio, DPI/temi diversi dal banco a 96 DPI,
profilo su registrazioni indipendenti con label sufficienti. Nessuna accuratezza
percettiva o miglioramento di rilevamento dichiarato. I tre positivi di B non
bastano a creare un profilo valido. Nessun fine-tuning Respiro-en.

## Cronologia RC1 (conservata)

## Traguardi e commit locali

- `8c7a7bd`: worker anteprima cancellabile, debounce, cache feature, Prima/Dopo.
- `2f404df`: checkpoint verificato di calibratore, persistenza e riconciliazione.
- `1e8c6ed`: impostazioni complete al motore, sessioni/progetti, gain/fade e
  attenuazione/riparazione per regione, cronologia atomica e correzioni verificate.
- `6d70e46`: versione unica 1.0.0-rc.1, dipendenze fissate, test con binari
  espliciti, fixture sintetiche sostitutive, packaging e verifica isolata.
- `b100a24`: percorsi lunghi di sessioni/salvataggi e coordinate A/B dopo i tagli.
  **Commit sorgente dei binari distribuiti**, registrato anche in BUILD_INFO.json.
- Chiusura documentale successiva: esiti finali, acceptance e default del
  verificatore dipendenze compatibile con Windows PowerShell 5.1. Nessuna
  variazione dei binari o del packager rispetto a `b100a24`.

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
- Da `6d70e46`: build separata riuscita e **29/29 in 75,31 s**, fixture private
  assenti (`build/clean-ctest-6d70e46.log`). Primo ZIP: audio e codec opzionale
  passati, prova progetto fallita su percorsi profondi dell'estrazione; quel
  pacchetto e' conservato in dist/history, non e' quello corrente. Log
  `build/verify-rc-first-attempt.log`. Correzione dei percorsi e test >260
  caratteri inclusi nel checkpoint successivo.
- Correzioni finali verificate: **29/29 in 73,70 s**, log
  `build/transport-ctest.log`; percorsi lunghi e coordinate A/B/stop/follow
  allineate alla TimeMap.
- **Build da zero dell'archivio Git `b100a24`**, senza file ignorati/dati privati
  e con dipendenze condivise in sola lettura: Release riuscita senza warning,
  **29/29 CTest in 74,88 s, nessun test saltato o simulato**. Log
  `build/clean-configure.log`, `build/clean-build.log`, `build/clean-ctest.log`.
  Fixture review/batch sintetiche; 600 regioni 5,50 ms/ridisegno, 100 cambi
  impostazioni 300 ms. Percorsi del checkout/build in `build/validation/current-clean.json`.
- **ZIP corrente estratto: verifica completa riuscita**, 38 file / 33 dipendenze
  PE. CLI selftest, GUI con/senza LAME; pipeline audio, edit engine, review,
  batch e WAV/MP3/FLAC stereo sintetici, originali invariati. Senza LAME:
  import MP3 e export WAV funzionanti, export MP3 rifiutato senza audio parziale.
  Sei suite GUI reali via messaggi Win32: progetto, workflow, interazione
  (41/41), impostazioni, performance, 600 eventi. 5,26 ms/ridisegno e 312 ms/100
  cambi. PATH limitato a Windows, AppData/TEMP nuovi; non e' una VM pulita.
  Log `build/verify-rc.log`, package `build/package-rc.log`.
- Verificatore dipendenze eseguito anche senza parametri su Windows PowerShell
  5.1 dopo la correzione del default: 111/111 impronte conformi, nessun download.

## Pacchetto consegnabile

`dist/BreathClickStudio_1.0.0-rc.1.zip`, 19.782.211 byte.
SHA-256 (anche nel file `.zip.sha256`):
`39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
Sorgente binari: `b100a2424b91609e9dbf64cc7f34182b01be588c`.
Dettagli riproducibili e artefatti: `docs/RELEASE_VALIDATION.md`.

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

Eseguire il solo collaudo reale in `docs/COLLAUDO_RC.md` con questa RC e
registrare gli esiti in acceptance. Non rifare audit o implementazioni gia'
completate; non ripetere CTest se non cambiano codice/toolchain/dipendenze.
In caso di difetto: riprodurre su copia, correggere e rigenerare una nuova RC
con provenienza esplicita. Non promuovere 1.0 prima di chiudere i punti aperti.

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
Nessun file nuovo sciolto in radice; artefatti sotto build/dist. Controllati
anche i file preesistenti nel workspace: nessun riordino di audio o documenti
dell'utente; nessun file di lavoro nostro fuori posto. Nessun processo di test
bc_studio/bc_studio_cli/bc_cli rimasto attivo. Riferimenti:
`BUILDING.md`, `docs/STUDIO_V1_PROGRESS.md`, `docs/ACCEPTANCE_V1.md`.

<!-- Esiti aggiornati in STATO_PROGETTO.md; criteri finali in docs/ACCEPTANCE_V1.md. -->
# BreathClick Studio 1.0.0-rc.2

Editor Windows offline per togliere respiri e click da registrazioni vocali.
Non modifica mai il WAV originale: produce una copia con report e, quando
richiesto, un piano versionato condivisibile.

Questa è una **release candidate** per il collaudo manuale. Non è ancora
una distribuzione professionale certificata: installazione, ascolto e uso su
materiale reale vanno verificati dall'utente.

## Release corrente

- `dist\BreathClickStudio_1.0.0-rc.2.zip`
- SHA-256 in `dist\BreathClickStudio_1.0.0-rc.2.zip.sha256`
- Contiene eseguibili, runtime ONNX/VC++, modello Respiro-en, README, guida,
  protocollo beta e testi di licenza.
- Non dipende da `build/`, Python, REAPER o dal workspace di sviluppo.
- Build pulita: 31/31 test; pacchetto estratto verificato con GUI/audio e codec
  opzionale. Esiti, provenienza e limiti in [RELEASE_VALIDATION.md](docs/RELEASE_VALIDATION.md).

## Struttura del repository

```text
core/                 motore audio condiviso (WAV, DSP, document, regioni)
standalone/           GUI, CLI, EditPlan/TimeMap, batch revisionato, test Python
editor/               GUI Win32 condivisa
cli/                  bc_cli, utilità usata dai test
tests/                test C++ del motore
models/generale/      documentazione e manifest del modello Respiro-en
models/base|addestrato|esempio_trattato/
                      profili storici protetti, usati dai test dell'editor
reaper/               integrazione REAPER Next congelata (non attiva)
docs/                 guida interna, report di sviluppo, documenti P1
packaging/            testi della release candidata
LICENSES/             testi delle licenze di terze parti
dist/                 release corrente e candidate precedenti in history/
third_party/          dipendenze locali, escluse da Git
build/                output CMake, escluso da Git
tools/                toolchain locale opzionale, escluso da Git
```

Audio originale, annotazioni, dataset, pesi e materiale privato restano fuori
dal repository.

## Compilazione

Prerequisiti: Windows x64, Visual Studio 2022 con C++ e CMake. Le dipendenze
locali (`third_party/`) e il modello ONNX non sono in Git: vedere
[BUILDING.md](BUILDING.md) per ricostruire un checkout pulito.

```powershell
.\build.ps1 -Test
```

oppure, dalla radice:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

I binari sono in `build\bin\Release\`. Python serve solo ai test script, non
al runtime.

## Avvio

```powershell
build\bin\Release\bc_studio.exe
build\bin\Release\bc_studio_cli.exe selftest
```

Flusso GUI:

`Analizza → Rivedi e correggi → Scegli modalità → Anteprima → Applica → Esporta`

Dopo l’analisi gli eventi sono proposti e non approvati. Solo gli eventi
approvati entrano nel piano. Taglia e Dimezza sono bloccate sugli eventi non
approvati. La sessione può essere salvata e riaperta; l’esportazione produce
WAV, `.edit.json` e `.plan.json`.

## Workflow multi-file

La GUI 0.2.0 è pensata per una cartella di spot, non per un file alla volta:

1. **Progetto → Apri cartella di WAV** importa tutti i file nella lista a
   sinistra, con stato `da analizzare`.
2. **Progetto → Analizza tutti i file** propone gli eventi.
3. Revisione con `N`/`P` (navigazione), `L` (ascolto), `A`/`R` (approva/
   rifiuta), oppure **Approva tutti** e **Approva tutti i file**.
4. Per evento o selezione si sceglie Attenua, Taglia o Dimezza.
5. **Progetto → Salva progetto** conserva file, stati e sessioni in
   `.breathclick_sessions/`; **Apri progetto** li ripristina.
6. **Progetto → Elabora ed esporta tutti** scrive uscite atomiche e un
   manifest `breathclick_export_report.json`. Gli originali non vengono mai
   toccati.

Il crossfade di Taglia/Dimezza è configurabile in **Rilevamento →
Attenuazione e fade** (default 5 ms, 0 = vecchia rampa). La durata cala dei
campioni di overlap, riportati come `crossfade_frames` nel report.

## Revisione e training

`approved` è una decisione editoriale, non una classificazione e non una
etichetta di training. I campi `state`/`classification`, `decision_source` e
`training_eligible` sono separati. I piani generati da `review` sono
dimostrativi (`decision_source = review_harness`, `training_eligible = false`)
e non devono essere usati per addestrare.

## Documenti consegnati

- `README.md` nel pacchetto
- `GUIDA_STUDIO.md` nel pacchetto
- `BETA_TEST_PROTOCOL.md` nel pacchetto
- `THIRD_PARTY_NOTICES.md` e `LICENSES/` nel pacchetto
- `BUILDING.md` per ricostruire da sorgente

## Dipendenze e attribuzioni

- kissfft — BSD-3-Clause.
- ONNX Runtime — MIT (Microsoft).
- Respiro-en — MIT, autori Dong Yang, Tomoki Koriyama, Yuki Saito.
- Visual C++ Runtime — componenti Microsoft, condizioni di redistribuzione
  in `LICENSES/Microsoft-VC-Runtime.txt`.

Dettagli in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Dati protetti

Non vengono mai modificati o spostati audio originale, annotazioni, dataset,
pesi e configurazioni. Le prove usano copie separate.

## REAPER

L’integrazione Next è congelata in `reaper/` e sul branch locale
`reaper-p1-congelato-2026-10-21`. Non viene avviata né modificata in questa
fase.

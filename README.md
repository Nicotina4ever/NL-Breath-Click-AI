# BreathClick Studio

Editor Windows offline per togliere respiri e click da registrazioni vocali.
Non modifica mai il WAV originale: produce una copia con report e — quando
richiesto — un piano versionato condivisibile con la futura integrazione
REAPER.

**Stato attuale:** BreathClick Studio standalone, motore condiviso, revisione
obbligatoria e tre modalità (Attenua, Taglia, Dimezza). La release corrente è
`dist\BreathClickStudio_2026-10-21.zip`.

## Dove sono le cose

```text
core/                 motore audio condiviso (WAV, DSP, document, regioni)
standalone/           BreathClick Studio: GUI, CLI, EditPlan/TimeMap, report,
                      batch revisionato e test Python
editor/               GUI Win32 riutilizzata, condivisa con il vecchio editor
cli/                  bc_cli: utilità storica usata dai test (gen-test)
tests/                test C++ del motore
models/generale/      modello Respiro-en dinamico, manifest e attribuzione
models/base|addestrato|esempio_trattato/
                      profili storici protetti, usati dai test dell'editor
reaper/               integrazione REAPER Next congelata (non attiva)
docs/                 guida Studio, report correnti, documenti P1 congelati
dist/                 solo la release applicativa corrente
build/                output CMake (ignorato da Git, rigenerabile)
third_party/          dipendenze locali (ignorato da Git)
tools/                 toolchain locale CMake (ignorato da Git)
```

Il vecchio sistema (VST3/estensione, pannello Lua precedente, installer,
tool di training e documenti storici) è nell'archivio esterno:

`K:\AI\Auto_Editing\da eliminare\BreathClick\2026-10-21_193323\`

con `MANIFEST.tsv`, `MANIFEST.json` e hash di ripristino. Nessun file è stato
cancellato.

## Compilazione

Prerequisiti: Windows x64, Visual Studio 2022 con C++ e CMake. Il repository
include le dipendenze locali in `third_party/` e, opzionalmente, il toolchain
in `tools/cmake-3.28.6-windows-x86_64/`.

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick
.\build.ps1 -Test
```

oppure:

```powershell
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe -S . -B build -G "Visual Studio 17 2022" -A x64
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe --build build --config Release
.\tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe --test-dir build -C Release --output-on-failure
```

I binari sono in `build\bin\Release\`. La build non richiede Python a runtime;
Python serve solo per i test script.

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

## Revisione e training

`approved` è una decisione editoriale, non una classificazione e non una
etichetta di training. I campi `state`/`classification`, `decision_source` e
`training_eligible` sono separati. I piani generati da `review` sono
dimostrativi (`decision_source = review_harness`, `training_eligible = false`)
e non devono essere usati per addestrare.

Il rifiuto 1919 a circa 10,036 s e quello 2209 a circa 35,424 s sono scelte
dimostrative documentate; non sono etichette umane verificate. Il 2209 era
stato giudicato tollerabile, non definitivamente falso.

## Release e ascolto

- `dist\BreathClickStudio_2026-10-21.zip` — unica release applicativa corrente
  (exe, CLI, ONNX, modello, README, licenze).
- Il set corrente di collaudo — A/B, EditPlan, TimeMap, sessioni e report — è
  separato dalla release, in
  `AI_Fiati\_lavoro\breathclick_studio\2026-10-21\`
  (vedi `COLLAUDO_CORRENTE.md`).

## Dipendenze e attribuzioni

- kissfft — BSD-3-Clause.
- ONNX Runtime — MIT (Microsoft); runtime CPU in `third_party/onnxruntime`.
- Respiro-en — MIT, autori Dong Yang, Tomoki Koriyama, Yuki Saito;
  attribuzione in `models/generale/ATTRIBUZIONE.txt`.
- Visual C++ Runtime — ridistribuibile Microsoft, incluso nel pacchetto.

Dettagli in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Dati protetti

Non vengono mai modificati o spostati: `materiale_flat/`, annotazioni,
dataset, pesi/modelli addestrati e configurazioni. Le prove usano copie in
`AI_Fiati\_lavoro\`.

## REAPER

L’integrazione Next è congelata in `reaper/` e sul branch locale
`reaper-p1-congelato-2026-10-21`. Non viene avviata né modificata in questa
fase. Il vecchio `reaper_lua/` è nell’archivio esterno.

## Documenti

- [Guida BreathClick Studio](docs/BREATHCLICK_STUDIO_GUIDA.md)
- [Report test](docs/STUDIO_TEST_REPORT_2026-10-21.md)
- [Conformità WAV/BWF](docs/WAV_COMPLIANCE_2026-10-21.md)
- [Fusione](docs/FUSION_REPORT_2026-10-21.md)
- [Raccordi](docs/TRANSITION_REPORT_2026-10-21.md)
- [Riordino del workspace](docs/RIORDINO_2026-10-21.md)
- [Preflight GitHub](docs/GITHUB.md)
- [Stato progetto](STATO_PROGETTO.md)

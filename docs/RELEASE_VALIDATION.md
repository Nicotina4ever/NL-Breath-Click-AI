# Evidenze — BreathClick Studio 1.0.0-rc.2

2026-10-24, branch locale codex/studio-v1. RC1 conservata, nessun push.
RC2 tecnicamente verificata, non promossa a 1.0 finale senza ascolto dell'utente.

## Provenienza

- Commit binari: `f92bc2b35cbeadb116b7a97bda69c912619be080`.
- ZIP: `dist/BreathClickStudio_1.0.0-rc.2.zip`, **19.816.032 byte**.
- SHA-256: `3062cc5ae5f3f6f4b52b915d51ffdf50385d94e58af18316f5d5e3fa0ff165fb`.
- BUILD_INFO.json nel pacchetto: versione, commit, ONNX/VC runtime e hash dello
  script di packaging. PACKAGE_MANIFEST.json: 37 impronte, 38 file totali;
  nessun contenuto non elencato e nessun audio/sessione privata.
- Binari/DLL del pacchetto confrontati con quelli della build pulita testata.
- VC++ runtime 14.44.35211.0; ONNX Runtime 1.31.0.20261008.6.402979a.
- 111/111 file delle dipendenze conformi al lock SHA-256. Nessun download,
  sostituzione o aggiornamento di pesi. Chiusura documentale successiva al
  commit dei binari, senza cambiamenti del software distribuito.

## Build e test

Windows 11 Enterprise 10.0.26300, Core Ultra 5 245K (14 core/14 thread),
2560x1440, 96 DPI; MSVC 19.44.35229.0, SDK 10.0.26100, CMake 3.28.6.
Python esterno con NumPy e SoundFile solo per collaudo; runtime nativo senza Python.

| Ambito | Esito effettivo |
| --- | --- |
| Workspace Release RC2 | 31/31 CTest in 102,39 s |
| Archivio Git f92bc2b, build da zero | Release senza warning, 31/31 in 103,42 s |
| Fixture private assenti | Review/batch sintetici, nessun test saltato |
| GUI Win32 | Precedente 41/41; nuova RC2: pixel/capture, bordi, autoscroll, Ctrl/Shift, manuali, learning e campioni audio |
| 600 regioni / 100 cambi | Build pulita 5,36 ms/ridisegno / 296 ms; pacchetto 5,46 ms / 293 ms |

Non sono metriche di prestazione audio o accuratezza del detector. Configure
BC_REQUIRE_RELEASE_TESTS=ON, dipendenze esterne condivise in sola lettura,
Python esplicito e cartella fixture vuota. AppData/TEMP isolati.

Log: build/rc2-configure.log, rc2-build.log, rc2-final-ctest.log,
rc2-clean-configure.log, rc2-clean-build.log, rc2-clean-ctest.log.
Percorsi in build/validation/current-clean-rc2.json; radice build separata:
`build/validation/rc2_f92bc2b_48217e56d69a49f1a6a5b8606df2f9b5`.
Comandi riproducibili in ../BUILDING.md; matrice completa in RC2_ACCEPTANCE.md.

## Pacchetto estratto

verify_release.ps1 con Python esplicito e -RunGuiTests: **exit 0**, 38 file e
33 dipendenze PE. PATH solo Windows, AppData/TEMP nuovi. CLI selftest, GUI
con e senza LAME, pipeline/edit/review/batch, WAV/MP3/FLAC stereo sintetici,
import MP3 ed export WAV anche senza encoder; export MP3 assente rifiutato
senza output audio parziale. Sette suite GUI contro i binari estratti:
progetto, workflow, interazione, impostazioni, performance, bulk e RC2.
Campioni effettivamente assegnati al player Originale/Elaborato e campioni
WAV esportati verificati numericamente entro quantizzazione. Nessun giudizio
percettivo dedotto dai test. Non e' un Windows pulito senza Visual Studio.

Log build/rc2-package.log e build/rc2-verify.log. Artefatti conservati in
`build/validation/rc2_package_f25990108d994706b33a6f05dc304d65/`
`bc_release_verify_e1f630eab3374070b2b7eb082263aa6e`.

## I due collaudi reali

Solo copie sotto build/validation/rc2_real; audio e JSON originali mai riscritti.
Auditor riproducibile: standalone/tests/audit_professional_rc2.py.

| Registrazione | Regioni / incluse / escluse | Applicate / rifiutate | Frame invariati | Delta massimo fuori interventi |
| --- | --- | --- | --- | --- |
| A | 62 / 34 / 28 | 34 / 0 | 6.098.807 | 0.0 |
| B | 27 / 14 / 13 | 14 / 0 | 2.228.087 | 0.0 |

Gli intervalli inclusi coincidono esattamente con i piani originari. B conserva
13 label negative false_positive nella sessione; i tre confirmed del piano
coincidono con i tre missed_breath positivi. Non erano negativi convertiti.
Fusion CLI: 12.706/4.642 frame realmente inferiti, score AI non nulli; i
conteggi 27/4 proposte dipendono dalle impostazioni di prova e non confrontano
l'accuratezza con la GUI revisionata. Modello esplicito inesistente rifiutato
invece di usare silenziosamente il default. La fixture GUI a soglia permissiva
verifica solo il trasferimento degli score, senza addestrare o alterare pesi.
Sei file audio/plan/edit originali finali identici alle copie di presa in carico.

Log build/rc2-professional.log, evidenze locali RC2_EVIDENCE.json. Le fixture
private non sono versionate o distribuite. Nessuna accuratezza/percezione
migliorata dichiarata. Tentativi non verdi e correzioni in RC2_PROGRESS.md.

## Gate umani ancora aperti

Ascolto professionale, follow e modi sul dispositivo reale; Windows pulito
senza Visual Studio; DPI 125/150% e temi chiaro/scuro non disponibili sul banco;
profilo su registrazioni indipendenti con label sufficienti. COLLAUDO_RC2.md
raccoglie queste sole prove, senza ripetere i test automatizzati. Restano i
limiti audio dichiarati in changelog/guida, senza nasconderli.

RC1 ZIP invariato: 39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651.
Checkpoint RC1 08585f6, dettagli in RELEASE_VALIDATION_RC1.md. Branch
studio-breathclick invariato a 86f9bda999375ba4ab34b49ac160e31fdb551234.
REAPER, dataset, originali, modelli e configurazioni globali non modificati.

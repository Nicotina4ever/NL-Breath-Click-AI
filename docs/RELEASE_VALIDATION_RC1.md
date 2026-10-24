# Evidenze — BreathClick Studio 1.0.0-rc.1

2026-10-23, branch locale `codex/studio-v1`. Nessun push. La verifica tecnica
della RC e' completata; i collaudi reali sotto restano necessari per 1.0.

## Provenienza

- Binari: commit `b100a2424b91609e9dbf64cc7f34182b01be588c`.
- ZIP: `dist/BreathClickStudio_1.0.0-rc.1.zip`, **19.782.211 byte**.
- SHA-256: `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
- `BUILD_INFO.json` nel pacchetto riporta commit, versione, runtime e hash
  dello script di packaging. `PACKAGE_MANIFEST.json` registra hash e dimensioni
  del contenuto. File esterno `.zip.sha256` per verificare l'archivio.
- VC++ runtime 14.44.35211.0; ONNX Runtime 1.31.0.20261008.6.402979a.
- Dipendenze: **111/111** file conformi a `DEPENDENCIES.lock.json`, nessun
  download/sostituzione. Modello generale incluso, nessun audio/dataset/profilo privato.

La chiusura documentale e la correzione del default del verificatore dipendenze
sono successive al commit dei binari. Non cambiano binari o script di packaging.

## Ambiente e build da zero

Windows 11 Enterprise 10.0.26300, Intel Core Ultra 5 245K (14 core/14 thread),
2560x1440 a 96 DPI. Visual Studio 2022, MSVC 19.44.35229.0 (toolset
14.44.35207), SDK 10.0.26100, CMake 3.28.6. Validatore:
`K:/AI/Auto_Editing/python_win/python.exe`, NumPy e SoundFile 0.14.0.
Python serve ai test, non al runtime della standalone.

Sorgente ottenuta con `git archive` del commit indicato, estratta in una nuova
cartella senza dipendenze ignorate o dati privati. Configure con
`BC_REQUIRE_RELEASE_TESTS=ON`, Python esplicito, `THIRD_PARTY_DIR` e
`BC_MODEL_DIR` esterni condivisi in sola lettura, `BC_STUDIO_TEST_WORK` vuota.
Comandi riproducibili in `../BUILDING.md`.

- Release da zero riuscita, **nessun warning del compilatore**.
- **29/29 CTest realmente eseguiti**, nessuno saltato/simulato, **74,88 s**.
- Review e batch usano fixture sintetiche sostitutive, non registrazioni private.
- 600 regioni: **5,50 ms/ridisegno**; 100 cambi impostazioni: **300 ms**.
  Sono tempi GUI su questa macchina, non una misura di prestazione audio.

Log locali: `build/clean-configure.log`, `build/clean-build.log`,
`build/clean-ctest.log`. Percorsi esatti in `build/validation/current-clean.json`;
radice: `build/validation/final_b100a24_1dc32514fa3143d482340ec49ca2ced6`.

## Verifica del pacchetto estratto

`scripts/verify_release.ps1 -ZipPath dist/BreathClickStudio_1.0.0-rc.1.zip
-PythonExecutable K:/AI/Auto_Editing/python_win/python.exe -RunGuiTests`
ha terminato con exit 0. **38 file, 33 dipendenze PE**, hash manifest conformi.
PATH limitato a Windows, AppData/TEMP nuovi; nessuna dipendenza da vecchi
binari build o impostazioni personali. Questo isolamento non equivale a una VM.

| Prova effettiva | Esito |
| --- | --- |
| CLI selftest; avvio GUI con/senza libmp3lame.dll | Pass |
| Pipeline formati, AI/fusione, edit engine, review end-to-end, batch | Pass |
| WAV PCM24/FLAC PCM24/MP3 stereo sintetici: import, sessione, export | Pass |
| Frame WAV/FLAC, durata MP3 entro tolleranza codec, canali e hash sorgenti | Pass |
| Senza LAME: import MP3/export WAV; rifiuto MP3 senza output audio parziale | Pass |
| GUI progetto e workflow, salvataggio/ripristino in percorso profondo | Pass |
| Interazione Win32 mouse/tastiera, selezione, drag, Undo/Redo, manuali | 41/41 |
| Impostazioni: ultima generazione, Applica/OK/Annulla, riavvio | Pass |
| Performance e 600 eventi elaborati | Pass |

Sul pacchetto: **5,26 ms/ridisegno**, 100 cambi **312 ms**. Test GUI eseguiti
contro controlli Windows reali tramite messaggi Win32, non una simulazione
dichiarata come uso umano. Nessuna valutazione percettiva ricavata da questi test.

Log: `build/package-rc.log`, `build/verify-rc.log`. Artefatti conservati sotto
`build/validation/package_final_fb63ed31844e4a51beede9648c428f2c/`
`bc_release_verify_6f6bcaa11fcd4d39b7167e1e90869ce3`.
Il primo ZIP, fallito sul salvataggio in percorsi profondi, e' archiviato in
`dist/history`; il log e' `build/verify-rc-first-attempt.log`. Non e' lo ZIP corrente.

## Verifiche ancora aperte

- Windows pulito senza Visual Studio: avvio portatile e suite con tool di test.
- DPI 125/150%, tema chiaro/scuro e leggibilita' nei casi reali.
- Ascolto professionale di Attenua/Taglia/Dimezza, A/B e follow con uscita reale.
- Workflow e Undo/Redo su WAV/MP3/FLAC vocali reali.
- Profilo personale end-to-end con due registrazioni umane indipendenti e
  label verificate. Nessun miglioramento di accuratezza su voci reali dichiarato.

Usare `COLLAUDO_RC.md` per le sole prove utente; non occorre ripetere i test
tecnici gia' automatizzati. Limiti noti: dispositivo Windows predefinito,
FLAC solo ingresso, `bext` TimeReference originale dopo i tagli, fusione AI/DSP
da valutare sulle voci reali, archivio portatile senza installer certificato.

REAPER, originali, dataset, pesi e configurazioni globali non modificati.
`studio-breathclick` resta a `86f9bda999375ba4ab34b49ac160e31fdb551234`.
ZIP 0.2.1 originale invariato:
`295b462d3ef234e9341dd9a7fd7f5c54ffc7cbce1d0f05c3a4c6e246f414884c`.

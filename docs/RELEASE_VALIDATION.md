# Evidenze — BreathClick Studio 1.0.0-rc.2

2026-10-24, branch locale codex/studio-v1. Candidate verificata tecnicamente,
non promossa a 1.0 finale senza ascolto professionale e ambiente reale.

## Aggiornamento dopo il riordino

- Binari `ce57b5a94c60ac660860eea814f7514654e09ce1`; motore/sessioni/progetti
  compilati una volta nella libreria condivisa. Release e **31/31 CTest in
  107,00 s**, nessun salto; dipendenze 111/111, nessun nuovo download.
- ZIP corrente **19.826.087 byte**, SHA-256
  `aad97852325836b403bf63c7309e8714783da3038b99604f1b93dbf12cd7e0e6`.
- Verificatore ZIP exit 0: 38 file / 33 dipendenze PE, sette suite GUI, workflow
  audio WAV/MP3/FLAC e codec presente/assente, percorsi lunghi e Unicode.
  Tre EXE e due DLL estratti identici alla build testata. Performance 600 eventi:
  5,52 ms/ridisegno nella build e 5,53 ms nel pacchetto; non e' latenza audio.
- Log correnti `build/cleanup-*.log`. Manifest di archiviazione e ripristino in
  RIORDINO_2026-10-24.md; estrazione conclusa `cleanup_package_eb99aa3a976e42888f074b4fd20aeb95`
  e altri output storici sono stati spostati, senza modificarne il contenuto.
- RC1 invariata; RC2 precedente 96af725 conservata sotto
  `items/AI_BreathClick/dist/history__9bc79e2b` nell'archivio esterno. Nessuna
  nuova prova percettiva o Windows pulito dichiarata; restano i gate umani.

**Le sezioni seguenti sono le evidenze precedenti al riordino (96af725).**
I percorsi degli artefatti spostati sono storici e si traducono con il manifest.

## Provenienza

- Binari: `96af725c2d7aee56490897ff4f9ef202285b3145`, successivo al checkpoint
  editing `2c6c768`; entrambi creati dopo Release e suite complete verdi.
- ZIP: dist/BreathClickStudio_1.0.0-rc.2.zip, **19.826.141 byte**.
- SHA-256: `83a105239a79f0fef5af761f69ee70d57f473b71841139d2b8dfc3eb8f7448dc`.
- BUILD_INFO registra commit, versione, runtime e script di packaging;
  PACKAGE_MANIFEST contiene 37 impronte per 38 file totali. Inventario, dimensioni
  e SHA verificati. Tre EXE e due DLL identici ai binari della build pulita testata.
  Nessun audio, sessione, dataset o peso personale nel pacchetto.
- 111/111 file delle dipendenze conformi al lock, senza download/sostituzioni.
  VC++ runtime 14.44.35211.0, ONNX Runtime 1.31.0.20261008.6.402979a.
- RC2 precedente f92bc2b conservata in dist/history, hash storico in RC2_PROGRESS.
  RC1 ZIP invariato: `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
  Tag studio-1.0.0-rc.1 su 08585f6; studio-breathclick invariato a
  86f9bda999375ba4ab34b49ac160e31fdb551234. Nessun push.

## Build e test effettivi

Windows 11 Enterprise 10.0.26300, Core Ultra 5 245K, desktop 2560x1440 a 96 DPI;
MSVC 19.44.35229.0, SDK 10.0.26100, CMake 3.28.6. Python con NumPy/SoundFile
serve al collaudo, non al runtime dell'applicazione.

| Ambito | Esito finale |
| --- | --- |
| Workspace Release | 31/31 CTest in 107,19 s |
| Archivio Git 96af725, build da zero | Nessun warning, 31/31 in 106,83 s |
| Fixture private assenti | Casi sintetici effettivi; nessun salto o simulazione |
| ZIP estratto | exit 0, 38 file / 33 dipendenze PE, sette suite GUI e workflow audio |
| 600 regioni / 100 cambi impostazioni | Build pulita 5,56 ms/ridisegno / 295 ms; ZIP 5,57 ms / 293 ms |

Le ultime misure riguardano il ridisegno e la reattivita' GUI, non la latenza
audio o l'accuratezza del detector. BC_REQUIRE_RELEASE_TESTS=ON, dipendenze
esterne condivise in sola lettura, Python esplicito, cartella fixture vuota e
AppData/TEMP nuovi. Il test di progetto riattiva assert nel sorgente anche in
Release; nessuna sua verifica era saltata nelle esecuzioni precedenti.

Percorsi esatti: build/validation/current-clean-rc2-final.json.
Build separata: build/v_rc2_96af725_186fcdee/release, da archivio Git senza output
ignorati o dati privati. Comandi in ../BUILDING.md, matrice in RC2_ACCEPTANCE.md.
Log: build/rc2-path-build.log, rc2-path-ctest.log, rc2-path-clean-configure.log,
rc2-path-clean-build.log, rc2-path-clean-ctest.log.

## GUI, audio e pacchetto

verify_release.ps1 con Python esplicito e -RunGuiTests: PATH solo Windows,
AppData/TEMP nuovi, nessuna installazione o configurazione globale. Non e' una
VM Windows pulita senza Visual Studio. Avvio GUI con e senza libmp3lame.dll;
CLI, import WAV/MP3/FLAC stereo e export WAV/MP3; MP3 decodificabile anche senza
encoder. Export MP3 senza LAME rifiutato senza output audio parziale. Ripetuti
su percorsi lunghi/Unicode, inclusi caratteri supplementari ed escape JSON.

Sette suite Win32: progetto, workflow, interazione, impostazioni, performance,
bulk e RC2. Selezione realmente dipinta durante il drag, capture/cancel,
autoscroll, bordi e Ctrl/Shift; Attenua/Silenzia/Taglia/Dimezza, cambio modo con
un Undo, conferma/annullamento dei dialoghi da tastiera e curva visibile sopra
le regioni. Verificati campioni assegnati al player Originale/Elaborato,
riapertura/esportazione e confronto PCM/WAV entro quantizzazione. Eventi
manuali/rilevati coincidenti mantengono modi distinti; crossfade salvato
misurato sulla durata WAV. Fusion esegue ONNX e persiste score/provenienza.

Il test numerico include rampe campione per campione, intervalli molto brevi,
zero fade, label indipendenti, hash e fallimento iniettato della sostituzione
atomica: output precedente e sorgente restano identici. UTF-16/UTF-8 e JSON
Unicode condivisi; escape invalidi/NUL rifiutati prima di sostituire lo stato.

Log build/rc2-final-package.log e rc2-final-verify.log. Artefatti estratti:
build/validation/rc2_final_package_87808b039daa4bde92071f94dcbc6425/
bc_release_verify_f30a08693f3e4567b588534f93f494ae.
La precedente verifica ZIP fallita su MAX_PATH e gli errori del harness sono
registrati in RC2_PROGRESS.md; non sono contati come prove passate.

## Copie dei collaudi professionali

Solo build/validation/rc2_real; nessun file privato distribuito. Ripetuto con i
binari finali della build pulita: A 62 = 34 incluse + 28 escluse, B 27 = 14 + 13.
Intervalli uguali ai piani originari, 34/14 applicati, zero rifiutati, durata
Attenua invariata e delta massimo fuori dagli interventi **0.0** per entrambi.
Hash degli input copiati invariati. B conserva 13 false_positive e 3
missed_breath positivi, senza conversione dei negativi. Fusion CLI ha inferito
12.706/4.642 frame, con 27/4 proposte dipendenti dai parametri: non e' una
misura di accuratezza. Modello esplicito inesistente rifiutato senza fallback.

Log build/rc2-final-professional.log; RC2_EVIDENCE.json locale. Nessun ascolto
professionale, miglioramento percettivo o fine-tuning dichiarato.

## Collaudi umani ancora necessari

Ascolto professionale dei raccordi e della voce, follow/dispositivo reale;
Windows pulito senza VS; DPI 125/150% e temi diversi dal banco disponibile;
profilo personale con label sufficienti su registrazioni indipendenti.
COLLAUDO_RC2.md contiene queste sole prove, senza ripetere i test tecnici.
I limiti audio dichiarati in changelog/guida restano espliciti. REAPER,
originali, dataset, modelli e configurazioni globali intatti.

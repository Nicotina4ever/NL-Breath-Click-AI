# STATO — BreathClick Studio 1.0.0-rc.2

Aggiornato 2026-10-24. Missione RC2 completata: candidate verificata e pronta
per l'ascolto professionale, **non 1.0 definitiva**. Branch `codex/studio-v1`.
Non ripetere audit o implementazioni completate.

Aggiornamento editing in corso (filosofia di sviluppo aggiornata): cambio di
trattamento sulla stessa selezione, dialoghi, impostazioni fade/crossfade,
curva visibile e riapertura di regioni coincidenti. GUI mirata e audio passati;
Release compilata, **31/31 CTest in 106,15 s**, nessun salto, con regressione
su regioni coincidenti e crossfade misurato sulla durata WAV. Log
build/rc2-editing-build.log e rc2-editing-ctest.log; 600 regioni 5,38 ms,
100 cambi impostazioni 293 ms. Prossimo: checkpoint, build da archivio e ZIP
aggiornato; la consegna sottostante resta quella precedente fino alla verifica.
AGENTS aggiornati nel repository e nel workspace; nessuna nuova dipendenza.

Checkpoint editing `2c6c768`: build da archivio e 31/31 in 105,67 s riusciti.
Il successivo controllo ZIP ha esposto un limite MAX_PATH del writer WAV:
temporaneo di export troppo lungo, errore controllato senza perdita di lavoro.
Correzione organica in corso: I/O audio lungo/Unicode, argomenti UTF-8 delle
due CLI e decodifica condivisa degli escape Unicode JSON. Regressioni su
WAV/MP3/FLAC, hash e sostituzione atomica. **ZIP intermedio non consegnabile**;
quello verificato precedente e' conservato in dist/history con hash sotto.
Release e **31/31 in 107,19 s**, nessun salto, build/rc2-path-ctest.log;
regressioni numeriche passate anche per Unicode JSON, hash e rollback audio.
Opzioni CMake ora effettive, warning MSVC corretti. Prossimo: nuovo checkpoint,
build da archivio e verifica del nuovo ZIP prima della consegna.

## Consegna e checkpoint

- Sorgente binari: `f92bc2b35cbeadb116b7a97bda69c912619be080`.
  Checkpoint locale creato dopo Release e 31/31 test verdi; chiusura documentale
  successiva senza variazioni dei binari. Nessun push.
- ZIP: `dist/BreathClickStudio_1.0.0-rc.2.zip`, **19.816.032 byte**.
- SHA-256: `3062cc5ae5f3f6f4b52b915d51ffdf50385d94e58af18316f5d5e3fa0ff165fb`.
  Presente anche nel `.zip.sha256`; BUILD_INFO/manifest nel pacchetto.
- RC1 conservata, tag locale `studio-1.0.0-rc.1` su `08585f6`:
  `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
- `studio-breathclick` invariato a `86f9bda999375ba4ab34b49ac160e31fdb551234`.

## Traguardi completati

Selezione temporale visibile durante/dopo il drag, bordi, capture/cancel,
autoscroll, Ctrl/Shift e intervallo. Filtri e click in blocco. Attenua, Silenzia,
Taglia, Dimezza durata e Ripristina tramite piano non distruttivo, con Undo/Redo
singolo e persistenza. Originale/Elaborato separati e preview invalidata.
Gain sovrapposti non sommati, click riparati una volta, conflitti di timeline
segnalati prima di elaborare. Contatori e riepilogo learning visibili.

Provenienza e score Fusion conservati in documento/sessione/piano, metodo
realmente eseguito e frame AI registrati anche in Undo/Redo; legacy senza prova
indicate come non documentate. Modello esplicito mancante rifiutato senza
sostituzione silenziosa. Inclusioni editoriali non cancellano label verificate;
label opposte sovrapposte impediscono training. Export non crea false decisioni
umane o voci Undo per ogni regione.

## Test realmente eseguiti

- Baseline RC1: 29/29 in 73,85 s.
- Workspace RC2: **31/31 in 102,39 s**, nessuno saltato/simulato.
  Log `build/rc2-build.log`, `build/rc2-final-ctest.log`.
- Archivio Git f92bc2b separato, dipendenze condivise in sola lettura, fixture
  private assenti: **Release da zero senza warning, 31/31 in 103,42 s**.
  Log `build/rc2-clean-configure.log`, `rc2-clean-build.log`, `rc2-clean-ctest.log`.
  Percorsi esatti in `build/validation/current-clean-rc2.json`.
  600 regioni 5,36 ms/ridisegno; 100 cambi impostazioni 296 ms (non metriche audio).
- ZIP estratto: **38 file / 33 dipendenze PE**, manifest verificati, CLI/GUI,
  workflow formati/edit/review/batch, MP3 presente e assente, sette suite GUI
  incluso RC2. Anteprima/export PCM entro quantizzazione WAV; ONNX eseguito
  e score non nulli persistiti su fixture dedicata. 600 regioni 5,46 ms;
  100 cambi 293 ms. PATH Windows e AppData/TEMP nuovi; non e' una VM pulita.
  Log `build/rc2-package.log`, `build/rc2-verify.log`.
- Copie professionali: A **62 = 34 incluse + 28 escluse**, B **27 = 14 + 13**.
  Stessi intervalli dei piani originari, 34/14 applicati, zero rifiutati,
  durata invariata e delta fuori interventi **0.0** su entrambi. B conserva
  13 false_positive negativi e 3 missed_breath positivi. Fusion CLI eseguita
  su 12.706/4.642 frame; conteggi 27/4 non sono misure di accuratezza.
  Log `build/rc2-professional.log`; evidenze private solo in build/validation/rc2_real.
- 111/111 dipendenze SHA conformi; binari ZIP identici alla build pulita.
  Sei originali audio/plan/edit ancora identici alle copie di presa in carico;
  nessun audio/sessione privata nello ZIP.

Tentativi falliti e correzioni del harness/regressioni sono registrati in
`docs/RC2_PROGRESS.md`; non sono contati come test passati. Matrice delle 14
prove: `docs/RC2_ACCEPTANCE.md`. Provenienza: `docs/RELEASE_VALIDATION.md`.
RC1 storica: `docs/RELEASE_VALIDATION_RC1.md` e commit precedenti.

## Prossima azione concreta

Eseguire soltanto `docs/COLLAUDO_RC2.md` sul dispositivo/spot dell'utente e
registrare gli esiti. Non ripetere i controlli automatizzati senza modifiche
al codice o un difetto nuovo. In caso di problema riprodurre su copia, correggere,
testare e produrre una nuova candidate con provenienza e hash espliciti.

Restano: ascolto professionale dei raccordi/voce, uso reale del follow, Windows
pulito, DPI 125/150% e temi diversi dal banco 96 DPI, profilo con label sufficienti
su registrazioni indipendenti. I tre positivi di B non bastano per addestrarlo.
Nessun miglioramento percettivo o di accuratezza dichiarato, nessun fine-tuning.
Limiti noti: uscita Windows predefinita, FLAC solo input, bext TimeReference
originale dopo i tagli. Conflitti tra tagli sovrapposti vanno risolti nel piano.

REAPER, dataset, pesi e configurazioni globali intatti; nessun riordino o
cancellazione massiva. Nuovi file solo in cartelle previste; artefatti sotto
build/dist ignorati. Nessun processo di test lasciato attivo.

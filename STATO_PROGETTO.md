# Lavoro attivo - REAPER editing diretto pronto al collaudo

Branch `codex/reaper-integration`; checkpoint editing `5660823082aaf16f34263135425f7dc828ed0828`.
Registro corrente e prova breve: `docs/REAPER_PROGRESS.md`.
Build Release PASS; **34/34 CTest**, nessun salto, 110,71 s.
REAPER reale `direct_11`: **100 controlli PASS**; audio conservato delta **0.0**.
GUI `direct_gui_08`: **20 controlli mouse/tastiera PASS**, inclusa waveform
visibile durante drag, applicazione singola, etichette, Undo, sync e A/B.
Tre Dimezza cumulativi: 8 -> 7,75 -> 7,50 -> 7,25 s, stessa take/traccia.
Launcher: `reaper/Apri_BreathClick_Prova.cmd`, demo sintetica con tre intervalli,
un item, una take, una traccia e nessun esempio di training.
Una sola portable, niente deploy professionale; ZIP RC1/RC2 e rami preservati.
Launcher verificato due avvii: stesso PID 33300, pannello visibile sulla demo.
Prossimo: prova dell'utente e ascolto su copie di voce/catene FX reali. I checkpoint sotto sono quelli precedenti.

# STATO — BreathClick Studio 1.0.0-rc.2

**Lavoro attivo: integrazione REAPER**, branch `codex/reaper-integration` da
f39ae11. Riprendere da `docs/REAPER_PROGRESS.md`, senza ricopiare portable:
un solo runtime/profilo in build/reaper_sandbox/portable, test serializzati.
Prima integrazione concreta gia' passata su REAPER reale: 49 controlli API,
15 GUI con mouse/tastiera, verifica PCM dei quattro modi. Checkpoint `06db67b`;
Release pulita da archivio Git: 34/34 CTest in 109,96 s, nessun salto.
Suite workspace finale dopo fix ascolto/Repeat: 34/34 in 108,94 s, nessun salto.
Launcher verificato due volte: stessa istanza, runtime immutato, pannello aperto
nella portable di prova (PID 30480). Entrata: reaper/Apri_BreathClick_Prova.cmd.
Checkpoint finale codice/test: `3860326efde6a77068643cc412440e9f01187b9c`.
Prossimo: ascolto di copie di voce e catena FX reale, senza ripetere l'audit.
La consegna standalone e i checkpoint sotto restano conservati sul branch Studio.

Aggiornato 2026-10-24. Branch `codex/studio-v1`. RC2 aggiornata, **non 1.0
finale**. Build, suite complete e nuovo ZIP estratto verificati; candidate pronta al collaudo umano.
Riprendere da questo stato, senza ripetere audit o implementazioni concluse.

## Riordino del 24 ottobre — completato e verificato

Completati spostamenti reversibili: **6.518 file / 2.442.620.470 byte (2,27 GiB)** in
`K:\AI\Auto_Editing\da eliminare\BreathClick\2026-10-24_cleanup`, con manifest
completo e SHA-256 verificati. Nessuna cancellazione o dipendenza canonica
rimossa. Git, modelli, originali, dati e copie professionali conservati.
Motore/sessioni/progetti compilati una sola volta in BreathClick::StudioEngine
(4 unita' invece di 20); build.ps1 usa CTest locale e archivio ufficiale.
Release riuscita, **31/31 CTest in 107,00 s**, zero salti, dipendenze 111/111;
rebuild dopo rimozione vecchi intermedi e configurazione CLI minima riuscite.
Checkpoint sorgenti/binari: **ce57b5a94c60ac660860eea814f7514654e09ce1**.
ZIP rigenerato e verificato: exit 0, **38 file / 33 dipendenze PE / sette suite
GUI**, workflow sintetici WAV/MP3/FLAC e codec presente/assente. Cinque binari
estratti identici a quelli di CTest. Log correnti build/cleanup-*.log; estrazioni
e temporanei completati sono nell'archivio tramite manifest. Non sono input dei
test. Copie professionali rc2_real rimaste al loro posto.
Dettagli in docs/RIORDINO_2026-10-24.md. Prossimo: collaudo umano RC2 e successiva
integrazione REAPER isolata; leggere anche i due audit P1 conservati in archivio.
Nessun push, dato privato distribuito o modifica alle configurazioni esterne.

## Consegna e checkpoint

- Binari: `ce57b5a94c60ac660860eea814f7514654e09ce1`, checkpoint locale dopo
  Release e 31/31 CTest. Precedenti checkpoint: `96af725` e `2c6c768`.
- ZIP: `dist/BreathClickStudio_1.0.0-rc.2.zip`, **19.826.087 byte**.
- SHA-256: `aad97852325836b403bf63c7309e8714783da3038b99604f1b93dbf12cd7e0e6`.
  Sidecar SHA, BUILD_INFO e manifest nel pacchetto; nessun audio privato.
- RC2 precedente 96af725 conservata nell'archivio sotto
  `items/AI_BreathClick/dist/history__9bc79e2b`, hash
  `83a105239a79f0fef5af761f69ee70d57f473b71841139d2b8dfc3eb8f7448dc`.
  RC2 f92bc2b e intermedi in `items/AI_BreathClick/dist/history`;
  la verifica intermedia fallita non e' un PASS.
- RC1 intatta, tag locale studio-1.0.0-rc.1 su 08585f6:
  `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
- Baseline studio-breathclick invariata a 86f9bda999375ba4ab34b49ac160e31fdb551234.
  Nessun push; chiusura documentale successiva al commit dei binari.

## Traguardi completati

Selezione temporale visibile nel drag, bordi, capture/cancel, autoscroll,
Ctrl/Shift, selezione per intervallo, filtri ed esclusione multipla/click.
Attenua/Silenzia/Taglia/Dimezza/Ripristina non distruttivi, Undo/Redo singolo,
salvataggio e riapertura. Cambiare trattamento sullo stesso intervallo aggiorna
l'intervento; label e sovrapposizioni indipendenti restano conservate.

Dialoghi Attenuazione e Percentuale confermabili/annullabili da tastiera senza
uscire dall'editor. Fade globali effettivi sui respiri, trattamenti manuali e
click conservati, crossfade persistente. Regioni coincidenti ripristinate senza
sovrascrivere il primo evento. Waveform/curva visibili sopra gli sfondi, label
leggibili; rampe Attenua/Silenzia condivise con il motore. Vista sulla sorgente,
Taglia/Dimezza rappresentati come cambi di durata nell'anteprima.

Originale/Elaborato distinti, preview invalidata dopo modifiche e stesso motore
per export. Gain sovrapposti non sommati, click riparati una volta, conflitti di
timeline rifiutati prima dell'elaborazione. Score e provenienza Fusion conservati
in documento/sessione/piano e Undo/Redo; modello esplicito mancante rifiutato.
Inclusioni editoriali separate dalle label verificate; split training/validazione
controllato e label opposte sovrapposte impediscono il training.

Percorsi Windows lunghi/Unicode supportati nell'I/O audio, hash e sostituzioni
atomiche, senza policy globali. Argomenti UTF-8 nelle due CLI; decoder JSON
Unicode condiviso per sessioni, progetti e piani. Opzioni CMake applicate prima
dei sottoprogetti: UTF-8 e controlli MSVC effettivi, warning corretti.

AGENTS del workspace e del repository aggiornati con autonomia, sperimentazione
e modularita', preservando dati/ambienti professionali. Nessuna nuova dipendenza.

## Test RC2 precedenti al riordino (96af725)

Evidenze storiche effettive; i log e le build qui citati sono stati archiviati.
Usare il manifest del riordino per ritrovarli. Esiti correnti ce57b5a nella
sezione iniziale e in docs/RELEASE_VALIDATION.md.

- Workspace finale: **31/31 in 107,19 s**, nessun salto o simulazione.
  Log build/rc2-path-build.log e rc2-path-ctest.log.
- Archivio Git 96af725, dipendenze condivise in sola lettura e fixture private
  assenti: **Release da zero senza warning, 31/31 in 106,83 s**.
  Log build/rc2-path-clean-configure.log, rc2-path-clean-build.log,
  rc2-path-clean-ctest.log. Percorsi in build/validation/current-clean-rc2-final.json.
  600 regioni 5,56 ms/ridisegno; 100 cambi impostazioni 295 ms (non metriche audio).
- ZIP estratto: **exit 0**, 38 file / 33 dipendenze PE, sette suite GUI e
  workflow WAV/MP3/FLAC anche su percorsi lunghi/Unicode, LAME presente e assente.
  Binari identici alla build pulita; 37 impronte del manifest e SHA ZIP verificati.
  Log build/rc2-final-package.log e rc2-final-verify.log. 600 regioni 5,57 ms;
  100 cambi impostazioni 293 ms. PATH Windows, AppData/TEMP nuovi; non una VM.
- Copie professionali con i binari finali: A **62 = 34 incluse + 28 escluse**,
  B **27 = 14 + 13**. Intervalli identici ai piani originari, 34/14 applicati,
  zero rifiutati, durata Attenua invariata e delta esterno massimo **0.0**.
  B conserva 13 false_positive e 3 missed_breath. Fusion eseguita su
  12.706/4.642 frame; 27/4 proposte non misurano accuratezza.
  Log build/rc2-final-professional.log; copie sotto build/validation/rc2_real.
- 111/111 impronte dipendenze conformi, nessun download o sostituzione di pesi.
  WAV/MP3/FLAC anche su percorsi lunghi con accenti/caratteri supplementari;
  escape Unicode JSON, hash e fallimento di sostituzione atomica verificati.

Prove/limiti in docs/RELEASE_VALIDATION.md; matrice in docs/RC2_ACCEPTANCE.md.

## Prossima azione concreta

Eseguire soltanto docs/COLLAUDO_RC2.md: ascolto professionale dei raccordi/voce,
follow/dispositivo reale, Windows pulito senza VS, DPI 125/150% e temi diversi
dal banco 96 DPI. Profilo personale: servono registrazioni indipendenti con label
sufficienti; i tre positivi di B non bastano. Nessun miglioramento percettivo o
di accuratezza dichiarato e nessun fine-tuning.

Limiti noti: uscita Windows predefinita, FLAC solo input, bext TimeReference
originale dopo tagli. Tagli sovrapposti incompatibili da risolvere nel piano.
REAPER, originali, dataset, pesi e configurazioni globali intatti. Nessun riordino,
cancellazione massiva o pubblicazione; nuovi artefatti solo in build/dist ignorati.
Nessun processo di test lasciato attivo. Chiusura documentale locale dopo il verde.

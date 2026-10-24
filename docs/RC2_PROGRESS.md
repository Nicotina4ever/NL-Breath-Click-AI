# RC2 — stato di lavoro 2026-10-24

**Consegna aggiornata verificata**: binari `ce57b5a94c60ac660860eea814f7514654e09ce1`.
ZIP 19.826.087 byte, SHA-256
`aad97852325836b403bf63c7309e8714783da3038b99604f1b93dbf12cd7e0e6`.
Stato corrente in ../STATO_PROGETTO.md, prove in RELEASE_VALIDATION.md.
Le voci "in corso/prossimo" sotto sono il registro storico della prima RC2.

Riordino completato: 6.518 file / 2,27 GiB nell'archivio esterno, manifest con
hash e percorsi originali. Motore compilato una volta, Release 31/31 in 107,00 s,
nuovo ZIP estratto verificato con GUI/audio. Vecchi percorsi build/dist/history
nelle voci storiche sotto si risolvono con docs/RIORDINO_2026-10-24.md; copie
professionali rc2_real e RC1 restano attive. Nessuna dipendenza canonica rimossa.

- Checkpoint `2c6c768`: dialoghi e tastiera, cambio trattamento sulla stessa
  selezione, gain visibile, fade globali/crossfade persistente e regioni
  coincidenti ripristinate senza collisioni. AGENTS del workspace/repository
  aggiornati per autonomia e modularita', con protezioni dei dati conservate.
- Checkpoint `96af725`: corretto MAX_PATH nel temporaneo WAV emerso durante
  la verifica ZIP. I/O audio/hash/rename riusa nativeFilePath; CLI UTF-8 e
  decoder Unicode condiviso per sessioni, progetti e piani. Opzioni CMake
  spostate prima dei sottoprogetti, UTF-8/controlli effettivi e warning corretti.
- Finale: workspace **31/31 in 107,19 s**, archivio Git/Release da zero senza
  warning **31/31 in 106,83 s**, nessun salto. ZIP estratto: exit 0, 38 file,
  33 dipendenze PE, sette suite GUI, audio/codec presente e assente anche su
  percorsi lunghi con accenti e caratteri supplementari. Manifest e binari
  confrontati con la build testata. Copie A/B: delta esterno 0.0, durata invariata.
  Log rc2-path-*.log, rc2-final-professional/package/verify.log sotto build.
- Harness: corretti ricerca finestra (null/stringa vuota PowerShell) e input
  EDIT fra processi (WM_SETTEXT). I tentativi falliti non sono PASS. Controllo
  assert: test_project li riattivava gia' nel sorgente; nessun salto per NDEBUG
  e nessuna modifica ulteriore alla configurazione dei test.
- Precedente ZIP f92bc2b conservato in dist/history:
  `3062cc5ae5f3f6f4b52b915d51ffdf50385d94e58af18316f5d5e3fa0ff165fb`.
  L'intermedio da 2c6c768 non ha superato il test MAX_PATH e non e' la consegna.
- RC1 intatta, tag studio-1.0.0-rc.1 su 08585f6; hash
  `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
  Nessun push, REAPER e dati protetti intatti. Nessuna nuova dipendenza o policy
  di sistema modificata. Prossimo: COLLAUDO_RC2.md, senza ripetere i test tecnici.

## Collaudi ricostruiti

Copie locali in `build/validation/rc2_real`, nessun file privato da committare.
Il recovery reale in Temp/BreathClick del 24/10 alle 00:32 contiene entrambe
le tracce, a differenza del vecchio Progetto Prova che precede il collaudo.

- A: 62 regioni, 34 incluse e 28 escluse: il piano contiene correttamente
  solo le 34 incluse. Verificare anche identita' degli intervalli nel test finale.
- B: 27 regioni, 14 incluse e 13 escluse. Le 13 label `false_positive`
  sono negative, trainingEligible e user; le tre `missed_breath` positive
  spiegano i tre `state=confirmed` del piano. I negativi non sono persi:
  sono salvati nelle regioni della sessione, fuori dal piano di sola applicazione.
- CLI RC1 Fusion eseguita sulla copia B: score AI reali non nulli, quattro
  proposte. Difetto trovato: conversione Event -> Detection -> EditRegion
  scartava score/provenienza e impostava sempre classification=dsp; il piano
  ricostruito dalla GUI esportava quindi zeri. Non e' prova di fallback DSP.
- Rosso = click, giallo = respiro; grigio = escluso, blu/viola = selezione.
- Selezione temporale invisibile: drawWaveform riempiva lo sfondo DOPO la
  fascia, cancellandola. Corretto ordine, bordi/maniglie e fascia persistente.

## Implementazione in corso

Bridge eventi condiviso; provenienza/score/label in sessioni e piani.
Selezione temporale indipendente dai rilevamenti, modifica bordi/autoscroll;
filtri e selezione per intervallo, click in blocco. Interventi manuali nel
piano con sorgente immutabile; Silenzio distinto da Attenua e Dimezza durata.
Una curva di gain minima evita doppie attenuazioni; click sovrapposti uniti
prima della riparazione. Preview invalidata anche durante playback.
Inclusione editoriale separata dalle label verificate; riepilogo sempre visibile.

## Verifiche effettive e prossima azione

- Baseline build + 29/29 CTest desktop in 73,85 s, log `build/rc2-baseline-*`.
- Prima build implementazione riuscita; primo `bc_rc2_tests` passato (campioni,
  durata, TimeMap, Undo/Redo, restore, sessioni, sovrapposizioni e bridge AI).
  Warning literal int in optional<float> della nuova fixture corretto.
- Necessari: test Win32 RC2, intera suite/regressioni, copie dei due collaudi
  con Fusion e confronto numerico, checkpoint, versione rc.2, build da zero,
  ZIP e verifica estratta. Non dichiarare completamento ora.

## Ripresa dopo l'interruzione

- Harness Pixel: il percorso opzionale vuoto veniva passato a Bitmap.Save;
  ora IsNullOrEmpty evita il salvataggio quando non richiesto. Un helper LP
  collideva con un alias PowerShell: rinominato MouseParam. Non erano prove
  di un difetto della GUI. Il collaudo pixel/capture e' passato sul desktop.
- Test Win32 esteso: selezione durante/dopo drag, bordi, zoom/autoscroll,
  perdita capture, Silenzia/Taglia/Dimezza, un solo Undo, multipla/intervallo,
  click in blocco, label negativa dopo toggles/nuova analisi/autosave,
  Originale/Elaborato e confronto dei campioni WAV esportati. Prima esecuzione
  completa del test esteso passata in 28,33 s a DPI 96. Dimezza con lunghezza
  dispari arrotonda la rimozione al campione: corretta l'aspettativa del harness.
- Fusion puo' produrre zero respiri su una fixture sintetica pur eseguendo
  l'inferenza: il test controlla i frame eseguiti. Una seconda fixture vuota
  a soglia permissiva verifica separatamente score AI non nulli in GUI/sessione;
  non modifica le impostazioni di produzione e non misura accuratezza.
- Corretto il timer legacy che poteva sostituire il buffer Studio; playback
  Studio solo via EditPlan/TimeMap. Provenienza effettiva/frame AI conservati
  anche in Undo/Redo. Export non modifica decision_source o cronologia.
- Modello esplicito mancante prima sostituito silenziosamente dal default:
  ora errore, con test obbligatorio nella pipeline e nel collaudo sulle copie.
  Modello/runtime di default cercati nel pacchetto, non nel workspace corrente.
- Copie professionali: confronto esatto degli intervalli dei piani originari,
  A 34 applicati/0 rifiutati e B 14/0; durata invariata, delta esterno massimo
  **0.0** su entrambi. Label B: 13 negative, 3 missed_breath positive.
  Fusion CLI A/B: 12.706/4.642 frame, 27/4 eventi con impostazioni di prova;
  non confrontare i conteggi con la GUI revisionata. Log `build/rc2-professional.log`,
  dati locali `build/validation/rc2_real/RC2_EVIDENCE.json`.
- Suite intermedia 30/31: unico fallimento nel test precedente di Undo/pannello,
  ripetuto con diagnostica 41/41 passato. Modificatori mouse ora presi da
  wParam Win32, con test Ctrl+clic/Shift+clic espliciti. Nuova intera suite
  in corso: `build/rc2-final-ctest.log`.
- Versione codice/docs impostata a rc.2, Release riuscita. Nessun checkpoint
  delle modifiche RC2 creato prima del verde completo. Prossimo: completare
  suite, checkpoint locale, archivio sorgente/build da zero, ZIP/verifica e
  registro finale con hash. RC1 intatta.

Aggiornamento prima del checkpoint: **31/31 CTest passati in 102,39 s**, senza
salti, `build/rc2-final-ctest.log`; GUI precedente 41/41 e nuova suite RC2
passate nella stessa esecuzione. 600 regioni 5,61 ms/ridisegno, 100 cambi
300 ms. Configurazione di release obbligatoria e fixture private assenti.
Build separata/pacchetto ancora da provare: prossimo passo dopo il commit.

Nessun ascolto percettivo professionale eseguito dall'agente. DPI/tema reali
diversi dal desktop disponibile e Windows pulito restano da dichiarare.

## Chiusura RC2

- Checkpoint sorgente/binari `f92bc2b35cbeadb116b7a97bda69c912619be080`, creato
  solo dopo Release e 31/31 CTest verdi. Archivio Git distinto senza file
  ignorati: build da zero senza warning, **31/31 in 103,42 s**, nessun salto.
- ZIP ricavato da quei binari: 19.816.032 byte, hash riportato sopra. Verifica
  completa riuscita: 38 file, 33 dipendenze PE, PCM/codec/CLI e sette suite GUI
  anche sul pacchetto estratto; encoder LAME presente e assente. 5,46 ms per
  ridisegno di 600 regioni, 100 cambi 293 ms; non sono prestazioni audio.
- Hash del payload e binari confrontati con la build pulita. Sei originali
  audio/plan/edit ancora identici alle copie; RC1 e branch baseline invariati.
  Nessun audio o sessione privata nel pacchetto. Dipendenze 111/111 conformi.
- Log finali: build/rc2-clean-configure.log, rc2-clean-build.log,
  rc2-clean-ctest.log, rc2-package.log, rc2-verify.log. Matrice e comandi in
  RC2_ACCEPTANCE.md e ../BUILDING.md. La chiusura successiva e' solo documentale.
- Prossima azione: COLLAUDO_RC2.md, soltanto ascolto/ambiente reale e dati
  verificati sufficienti per il profilo. Non riaprire audit o implementazione
  senza un difetto nuovo. Non chiamare 1.0 definitiva questa RC.

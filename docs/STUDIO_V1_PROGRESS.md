# Studio V1 — registro tecnico, 2026-10-23

Branch `codex/studio-v1`, base `86f9bda`. Nessun push, REAPER non avviato.

## Baseline e rilevamento locale

Build Release e baseline desktop: 26/26 test in 69,23 s. ZIP originale
verificato (33 file / 33 dipendenze PE, GUI con/senza LAME, CLI selftest).
I sei fallimenti GUI del primo tentativo nel sandbox non si riproducono sul
desktop. Log conservati in `build/*ctest.log`.

Anteprima: worker unico con snapshot immutabile, debounce 220 ms,
cancellazione cooperativa per frame/blocco/candidato, ultima richiesta valida,
join alla chiusura. La GUI non attende l'analisi. Cache delle feature per frame
in memoria per la vita del dialogo, indipendente da soglia/sensibilita';
confronto esatto dei campioni, FFT/hop/sample rate prima del riuso. Non scrive
audio o cache su disco. Non riusa punteggi dipendenti dalla sensibilita'.

Confronto Prima/Dopo circoscritto alla finestra; preset e Predefiniti ora
programmano l'aggiornamento. Ascolto Prima dell'originale e Dopo delle proposte
DSP con attenuazione/riparazione correnti. Questa e' l'anteprima DSP locale:
non e' l'anteprima finale di Taglia/Dimezza, disponibile dal workflow principale.

Verifica: Release, **27/27 CTest in 72,64 s**; equivalenza cache/fresco,
invalidazione su edit/hop, cancellazione, 100 richieste rapide, ultima
generazione, distruzione durante il lavoro. GUI: 100 cambi in **310 ms**;
ridisegno 600 regioni **6,23 ms**. Non sono misure percettive o FPS audio.

## Prossimi macro-traguardi

- Apprendimento: soglia attualmente ottimizzata sulla validazione; baseline
  erroneamente chiamata modello generale, raccolta non filtra trainingEligible,
  GUI raccoglie potenzialmente due volte la traccia attiva. Correggere e testare.
- Persistenza/workflow: scrittura sessioni/preset/profilo non atomica;
  impostazioni avanzate GUI non passate tutte al motore Studio, solo soglia e
  sensibilita'; impostazioni progetto incomplete. Correggere errori e roundtrip.
- Riconciliazione: mostrare conflitti anche dopo l'aggiornamento della barra
  stato; verificare molti-a-uno e conservazione delle modifiche ai confini.
- Build pulita: test con path fisso `build` da rendere parametrizzabili;
  dipendenze con impronta verificabile, nessun download. Test mancanti non verdi.
- Release candidate distinta, verifica ZIP con PATH/AppData isolati, matrice
  acceptance aggiornata e collaudo breve per Windows pulito/ascolto umano.

La versione finale 1.0 non e' dichiarata. Nessun miglioramento di accuratezza
e' stato misurato su dati validati; ONNX e dati di training intatti.

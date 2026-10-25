# NL Breath Click Studio 1.0.0-rc.3 — sperimentale locale

Non pubblicata: la RC2 e i suoi asset rimangono invariati.

- Respiri/click indipendenti, categorie e annotazioni separate in standalone
  e REAPER, stesso motore DSP/CLI/SDK. Nessun nuovo modello AI.
- Ricostruzione click lineare/Burg, Originale/Elaborato/Solo rimosso,
  Undo/Redo e durata invariata. Auto rinuncia se il contesto non e' prevedibile.
- Gate di inizializzazione REAPER basato su stato reale del countdown,
  finestra principale, progetto e pannello; singola portable riutilizzata.
- Confini click a precisione di campione: parser Bordi REAPER corretto e
  dialogo standalone che conserva le frazioni di millisecondo senza chiudere l'app.

Confronti e istruzioni in USER_GUIDE.md e TESTING.md. Le misure su fixture
sintetiche e mix artificiali di registrazioni pubbliche non dimostrano qualita'
percettiva su schiocchi naturali nel parlato. Attendere l'ascolto dell'utente.

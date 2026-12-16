# BreathClick: regole del repository

- Riprendere da STATO_PROGETTO.md. Build in BUILDING.md; criteri in
  docs/ACCEPTANCE_V1.md; verifiche in docs/TESTING.md.
- Completare obiettivi organici con autonomia nelle decisioni reversibili.
  Architetture, librerie e algoritmi possono evolvere con beneficio concreto,
  licenze compatibili e regressioni verificate. Evitare riscritture superflue.
- Core e StudioEngine condivisi; GUI e adapter REAPER separati.
- Non modificare originali, dataset, annotazioni, pesi o configurazioni
  professionali esterni. Pesi legacy locali sono input opzionali ignorati da
  Git: mai nei commit, pacchetti pubblici o storia di pubblicazione.
- REAPER solo in isolamento: una portable/profilo in build/reaper_sandbox/portable,
  avvii serializzati; non interferire con un'istanza aperta o distribuire REAPER.
- Output rigenerabili in build; nessun archivio automatico o copia massiva.
  Pulizie distruttive richiedono autorizzazione e percorsi verificati.
- Test abituali in build/test_work/managed, slot nominativi con proprietario
  e lock (scripts/test_workspace.ps1): riuso, pulizia al successo, evidenze
  dell'ultimo errore fino al retry. Niente cartelle GUID permanenti per run.
  REAPER conserva le schede altrui; WorkRoot/KeepOpen sono opt-in diagnostici.
- build/rc3 contiene anche feedback d'ascolto, chiavi cieche, sessioni umane
  e profili validi: non e' tutto sacrificabile. Mai pulizie globali di build.
- Test pertinenti durante il lavoro, suite Release prima dei checkpoint.
  Distinguere test eseguiti, simulazioni e collaudo umano ancora necessario.
- Esclusione editoriale, label esplicita e dati harness rimangono distinti;
  training/validazione indipendenti. Niente affermazioni senza misure valide.
- Conservare branch di sviluppo e storia locale. Pubblicazione da ramo
  verificato con storia pulita, senza riscrivere i branch di sviluppo.
  Push e pubblicazioni richiedono autorizzazione esplicita.
- Stato sintetico: checkpoint, test, problemi e prossima azione. File nuovi
  nel sottosistema appropriato; niente documenti ripetuti o audio privato.

- Consolidamento 2026-12-16: i dati/strumenti di addestramento (ex AI_Fiati)
  vivono in AI_BreathClick/training_data (ignorato Git, dati intoccabili);
  un solo runtime Python esterno. Non duplicare o riaddestrare i dati per il
  solo riordino. L'archivio riordino unificato e in
  K:\AI\Auto_Editing\da eliminare (radice, escluso da Git); il vecchio
  da_eliminare nel repo e i wav spaiati in radice vi sono stati consolidati
  il 2026-12-16 (vedi INVENTARIO.tsv).

# Regole del progetto BreathClick Studio

Valgono per ogni sessione e per chiunque lavori qui (agente o persona).

## 1. Struttura attiva

    AI_BreathClick\        repository: core, standalone, editor, cli, tests,
                           models attivi, reaper congelato, docs, dist
    AI_Fiati\              dati e lavoro fuori git; _lavoro\modello e' protetto
    materiale_flat\        audio originale, annotazioni e progetto REAPER: intoccabili
    python_win\            Python per test/training, non nel runtime
    da_eliminare\          archivio del riordino, con manifest e hash

Il vecchio sistema (VST3/estensione, pannello Lua precedente, installer,
training tools, documenti superati) e' archiviato in
`K:\AI\Auto_Editing\da_eliminare\BreathClick\2026-10-21_193323\` con
`MANIFEST.tsv` e `MANIFEST.json`. **Non si cancella: si archivia.**

## 2. Riordino

- Niente file sciolti nella radice del repository: codice in `core/`,
  `standalone/`, `editor/`, `cli/`; test in `tests/` e `standalone/tests/`;
  documenti in `docs/`; release in `dist/`.
- Un file nuovo deve avere un percorso e uno scopo chiari. Report storici e
  prove superate vanno nell'archivio esterno, non mescolati a `docs/`.
- `build/`, `third_party/`, `tools/cmake-3.28.../` sono generati/locali: non si
  committano e non si duplicano in `dist/`.
- Dopo ogni riordino: manifest, verifica SHA-256, build pulita e test.

## 3. Dati intoccabili

- Mai modificare o spostare audio originale in `materiale_flat`.
- Mai spostare o riscrivere a mano `AI_Fiati/_lavoro/modello/`: dataset,
  annotazioni, pesi e rete sono dati di addestramento.
- Non usare le sessioni `review` dimostrative come etichette di training:
  `decision_source = review_harness` e `training_eligible = false` sono
  deliberatamente separati da una conferma umana.
- Le prove si fanno su copie; l'originale non si tocca.

## 4. Build e release

- `build.ps1 -Test` compila, esegue CTest e non cancella nulla.
- La release corrente e' `dist\BreathClickStudio_2026-10-21.zip`; il pacchetto
  deve partire senza dipendere da `build/`.
- Prima di un commit: `ctest -C Release --output-on-failure`.
- Nessuna affermazione di miglioramento senza una misura; separare sempre
  decisione editoriale, classificazione e training.

## 5. REAPER

- REAPER P1 e' congelato sul branch locale
  `reaper-p1-congelato-2026-10-21`; non si avvia e non si modifica in questa
  fase.
- `reaper/` e' l'integrazione Next congelata; il vecchio `reaper_lua/` e
  `deploy_reaper.ps1` sono archiviati.

## 6. Stato

`STATO_PROGETTO.md` e' il testimone per la sessione successiva. Va aggiornato
quando cambiano build, test, release o stato del repository. Il repository
GitHub e' privato e non si pubblica senza autorizzazione esplicita.

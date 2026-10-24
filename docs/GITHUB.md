# GitHub — stato e preflight

Documento storico del 21 ottobre 2026; remoto e snapshot non riverificati
durante il riordino del 24 ottobre. Nessuna pubblicazione autorizzata o eseguita.

## Remoto

- URL: https://github.com/Nicotina4ever/NL-Breath-Click-AI.git
- Remote locale: `origin` (nessun altro remote).
- Visibilità verificata il 21/10/2026: **pubblica**, non privata.
- Contenuto remoto attuale: solo `main` con un `README.md` iniziale.
- **Nessun push eseguito.** La pubblicazione richiede autorizzazione esplicita.

## Cosa non va pubblicato

Il `.gitignore` esclude audio, dataset, annotazioni, pesi/modelli non
ridistribuibili, build, dipendenze binarie, ZIP, cache, sessioni e piani
generati. Restano locali anche:

- `materiale_flat/` e ogni registrazione originale;
- `AI_Fiati/` e `_lavoro/modello/`;
- `models/generale/*.onnx`, `*.onnx.data`;
- `models/addestrato/pesi.json` (rimosso dall'indice Git, file locale intatto);
- `build/`, `third_party/`, `dist/`.

## Cronologia locale

Audit della cronologia (`git log --all`):

- nessun percorso `materiale_flat`, `AI_Fiati`, dataset, annotazioni o ONNX;
- 11 WAV sintetici in `reaper/tests/media/` (fixture dei test P1, non
  registrazioni private);
- vecchi file generati `build_reaper/` e il vecchio `models/addestrato/pesi.json`
  compaiono in commit storici;
- dimensione della cronologia locale: circa 1,5 MB.

Per pubblicare un repository ordinato e senza questi residui storici è
consigliata una **storia pulita**: snapshot del solo albero corrente, senza
riscrivere né cancellare la cronologia locale.

## Preflight prima del push

1. Autorizzazione esplicita dell'utente.
2. Verifica che il repository remoto sia privato (o decisione consapevole di
   pubblicarlo).
3. Scegliere tra:
   - **snapshot pulito** (consigliato): un solo commit con l'albero corrente,
     circa 125 file / 1,40 MiB, branch remoto `studio-breathclick`;
   - **cronologia locale**: 137 file / 6,45 MiB nell'albero, ma include vecchi
     artefatti nei commit; sconsigliato finché il remoto è pubblico.
4. Controllare `dist`/`build`/WAV esclusi e i segreti.
5. Primo push **senza force**, solo del branch scelto; `reaper-p1-congelato`
   resta locale.

Elenco file generato in
`AI_Fiati/_lavoro/breathclick_studio/2026-10-21/riordino_baseline/github_current_files.tsv`
e `github_clean_files.tsv`.

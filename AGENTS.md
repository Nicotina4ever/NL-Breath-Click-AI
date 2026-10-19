# Regole del progetto BreathClick

Valgono per ogni sessione e per chiunque lavori qui (agente o persona).

## 1. Struttura

    AI_BreathClick\   codice (git), script REAPER, training, modelli, installer
    AI_Fiati\         dati e strumenti di lavoro (fuori git): _lavoro\modello, strumenti
    materiale_flat\   audio originale, analisi a mano, progetto REAPER
    python_win\       Python per il training
    da_eliminare\     archivio del riordino, diviso per data

## 2. Riordino obbligatorio

- Niente file sciolti nella radice del workspace o del repository: un .txt,
  .bat o script "una volta tanto" non deve restare li'.
- Prima di creare un file, decidi dove vive:
  - documento/guida -> `docs/` oppure `STATO_*`;
  - script di lavoro -> `AI_Fiati/strumenti/`;
  - copia versionata -> `training/`;
  - dato/audio -> `materiale_flat/` o `AI_Fiati/_lavoro/`;
  - esperimento vecchio -> archivio.
- Cio' che non serve piu' si sposta in
  `K:\AI\Auto_Editing\da_eliminare\riordino_<AAAA-MM-GG>\`
  con un `README.md` che elenca cosa e' stato spostato e come ripristinarlo.
  **Non si cancella**: si archivia.
- Alla fine di ogni sessione: controllare i file nuovi, quelli piu' vecchi di
  una settimana fuori posto, e aggiornare README/STATO.

## 3. Dati intoccabili

- Mai modificare/spostare gli audio originali in `materiale_flat`.
- Mai spostare o riscrivere a mano `AI_Fiati/_lavoro/modello/` (dataset,
  annotazioni, pesi, rete.json): sono dati di addestramento. Le copie di
  sicurezza (.bak, annotazioni_2026...) restano.
- Le prove si fanno su copie; l'audio originale non si tocca.

## 4. Build e deploy

- `build/` e' solo output, non si committa.
- Il pannello REAPER e' l'azione principale: `BreathClick_Main.lua` contiene
  Annota, Diagnostica, Esporta correzioni, Addestra e installa. Le altre azioni
  sono opzionali.
- Aggiornare REAPER con `deploy_reaper.ps1` (fa il backup) o con l'installer.
- Dopo un aggiornamento degli script: riavviare il pannello (tiene la lib in
  memoria); le azioni normali rileggono i file.

## 5. Misura e commit

- Nessuna affermazione di miglioramento senza un numero misurato
  (`valuta.py`: miss + falsi positivi separati).
- `ctest -C Release` prima di committare; commit piccoli e descrittivi.
- La verita' completa serve a misurare; per addestrare bastano le correzioni
  (pannello -> Esporta correzioni).

## 6. Stato

`STATO_PROGETTO.md` e `AI_Fiati/STATO_ADDESTRAMENTO.txt` sono il testimone per
la sessione successiva: vanno aggiornati quando cambia qualcosa di importante.

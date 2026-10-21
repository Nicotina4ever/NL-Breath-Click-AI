# STATO DEL PROGETTO — release candidata 0.2.0-beta

## Versione attiva

BreathClick Studio standalone per Windows x64, con motore audio condiviso e
GUI Win32. Release candidata corrente:
`dist\BreathClickStudio_0.2.0-beta.zip`; branch di sviluppo
`studio-breathclick`.

## Cosa funziona ed è verificato

- WAV PCM16/PCM24/float, con preservazione di `fmt `, `bext`, `JUNK`; padding
  RIFF corretto e ordine chunk preservato.
- Analisi DSP e Respiro-en CPU; provenienza per evento e report di fusione.
- Revisione obbligatoria: eventi proposti non approvati finché l’utente non
  decide; Taglia/Dimezza bloccate sui non approvati.
- Modalità Attenua, Taglia, Dimezza con percentuali 25/50/75 e margine di
  sicurezza; TimeMap e report delle operazioni.
- Sessioni versionate, salvataggio/riapertura, piano `.plan.json` con
  provenienza e riferimenti relativi/fingerprint del sorgente.
- `review` e test end-to-end 1919/2209; batch revisionato solo da piani.
- Workflow multi-file 0.2.0: apertura cartella, lista con stati, progetto
  `.bcnproj.json` con sessioni per file, analisi di tutti, approvazione di
  gruppo, export di progetto atomico con manifest e autosalvataggio.
- Crossfade overlap-add configurabile per Taglia/Dimezza, con contabilità
  campioni e TimeMap; marker/regioni con viste voice/project e adapter REAPER
  puro testato senza avviare la DAW.
- Build Release e **19/19 test CTest**, inclusi progetto GUI e workflow
  headless; pacchetto estratto e `selftest` OK.

## Separazione decisione / classificazione / training

- `approved`: decisione editoriale dell’utente.
- `state` / `classification`: proposta del rilevatore.
- `decision_source`: `user`, `review_harness` o `automatic`.
- `training_eligible`: falso per le sessioni dimostrative.
Il rifiuto 1919 (~10,036 s) e 2209 (~35,424 s) è una scelta dimostrativa, non
una verità umana verificata. Il 2209 era tollerabile all’ascolto.

## Build e percorsi

- Sorgenti: `core/`, `standalone/`, `editor/`, `cli/`, `tests/`.
- Documenti release: `packaging/`, `LICENSES/`, `BUILDING.md`.
- Modello attivo: `models/generale/`.
- REAPER P1 congelato: `reaper/` e branch locale
  `reaper-p1-congelato-2026-10-21`; non compilato né avviato.
- Build: `build/` (ignorata da Git, rigenerabile).
- Release: `dist/` (una sola applicazione corrente).
- Dipendenze locali e toolchain: escluse da Git, non incluse nel pacchetto.

## Limiti residui

- Crossfade overlap-add implementato e configurabile; il giudizio d'ascolto
  sui raccordi resta manuale.
- Fusione sperimentale: sul materiale valutato coincide con AI, nessun
  contributo esclusivo DSP.
- `bext` conserva il TimeReference originale, non rimappato dopo Taglia.
- Il batch GUI è integrato nel progetto; la CLI conserva i comandi batch
  storici.
- Nessun installer, nessun test su macchina Windows pulita.

## GitHub

`origin` configurato; remoto pubblico. Lo snapshot pulito `b686266` è stato
verificato. La release prepara un nuovo snapshot pulito della versione
0.2.0-beta; nessun push è stato eseguito e non va pubblicata la cronologia
locale completa.

## Dati protetti

Intatti: `materiale_flat/`, `AI_Fiati/_lavoro/modello/`, annotazioni,
dataset, pesi addestrati e configurazioni di sistema. Le prove usano copie.

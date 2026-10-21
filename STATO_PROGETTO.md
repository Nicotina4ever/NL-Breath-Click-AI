# STATO DEL PROGETTO — 21 ottobre 2026

## Versione attiva

BreathClick Studio standalone per Windows x64, con motore audio condiviso e
GUI Win32. La release corrente è `dist\BreathClickStudio_2026-10-21.zip`;
il branch di sviluppo è `studio-breathclick`.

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
- 16/16 test CTest dopo build pulita.

## Separazione decisione / classificazione / training

- `approved`: decisione editoriale dell’utente.
- `state` / `classification`: proposta del rilevatore.
- `decision_source`: `user`, `review_harness` o `automatic`.
- `training_eligible`: falso per le sessioni dimostrative.
Il rifiuto 1919 (~10,036 s) e 2209 (~35,424 s) è una scelta dimostrativa, non
una verità umana verificata. Il 2209 era tollerabile all’ascolto.

## Build e percorsi

- Sorgenti: `core/`, `standalone/`, `editor/`, `cli/`, `tests/`.
- Modello attivo: `models/generale/`.
- REAPER P1 congelato: `reaper/` e branch locale
  `reaper-p1-congelato-2026-10-21`.
- Build: `build/` (ignorata da Git, rigenerabile).
- Release: `dist/` (una sola applicazione corrente).
- Archivio unico:
  `K:\AI\Auto_Editing\da eliminare\BreathClick\`
  con `README_ARCHIVIO.md`, `MANIFEST.tsv`/`MANIFEST.json`.
- Toolchain locale: `tools/cmake-3.28.../`, esclusa da Git.

## Limiti residui

- Raccordo fade-out/fade-in, non overlap-add.
- Fusione sperimentale: sul materiale valutato coincide con AI, nessun
  contributo esclusivo DSP.
- `bext` conserva il TimeReference originale, non rimappato dopo Taglia.
- Batch classico in attenuazione; il batch revisionato richiede piani.
- Nessun installer, nessun test su macchina pulita.
- GitHub: `origin` configurato; il remoto e' **pubblico** e contiene solo il
  README iniziale. Nessun push eseguito; snapshot pulito pronto in
  `_github_export/NL-Breath-Click-AI-clean` (123 file, 1,40 MiB).

## Dati protetti

Intatti: `materiale_flat/`, `AI_Fiati/_lavoro/modello/`, annotazioni,
dataset, pesi addestrati e configurazioni di sistema. Le prove usano copie.

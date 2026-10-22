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
- **Inclusione automatica**: tutti gli eventi rilevati entrano subito nel piano.
  Non esiste una coda di approvazioni obbligatorie. L'utente corregge solo le
  eccezioni: `Canc`/`R` escludono senza cancellare, `A`/`Includi` reinseriscono.
- Pannello contestuale con stato, inizio/fine, durata, intervento, fade,
  pulsanti Includi/Esclusi, correzione numerica, modalità e contatori
  Rilevati/Inclusi/Esclusi/Manuali.
- Mouse: clic seleziona; centro trascina la regione; bordi regolano inizio/fine;
  cursori dedicati; regioni corte afferrabili; bordi attivi dopo zoom.
- Zoom orizzontale (rotella/`Ctrl+rotella`, pulsanti `+`/`−`/Adatta, ancorato
  al puntatore o alla selezione), zoom verticale `1×/2×/4×/8×` solo visivo,
  comando **Vai al respiro selezionato**.
- Legenda sempre visibile, tooltip e aiuto completo **F1**.
- Dialogo cartelle moderno `IFileOpenDialog` con percorso modificabile,
  Unicode/spazi, cartelle sincronizzate, ultima cartella ricordata.
- Modalità Attenua, Taglia, Dimezza con percentuali 25/50/75 e margine di
  sicurezza; modalità globale sugli inclusi ed eccezioni per evento/gruppo;
  TimeMap e report delle operazioni.
- Riepilogo globale unico prima dell'esportazione, con durata tagliata stimata;
  una sola conferma, nessuna conferma per evento.
- Sessioni versionate, salvataggio/riapertura, piano `.plan.json`, progetto
  `.bcnproj.json` con sessioni per file, autosalvataggio e recupero.
- Crossfade overlap-add configurabile per Taglia/Dimezza, con contabilità
  campioni e TimeMap; marker/regioni con viste voice/project e adapter REAPER
  puro testato senza avviare la DAW.
- Build Release e **21/21 test CTest**, inclusi:
  - GUI interaction con mouse, bordi, `Canc`, pulsanti, modalità, zoom,
    dialogo cartelle moderno;
  - **600 eventi** automatici esportati senza approvazioni individuali;
  - workflow 3 WAV e **10 WAV reali** con hash degli originali invariati;
  - progetto GUI e roundtrip sessioni.
- Pacchetto estratto e `selftest` verificati; ZIP con hash in `dist`.

## Separazione decisione / classificazione / training

- `enabled` + `approved`: inclusione nel piano (compatibilità motore).
- `decision_source`: `automatic`, `user` o `review_harness`.
- `training_eligible`: **falso** per tutte le proposte automatiche e per le
  sessioni dimostrative. Una proposta inclusa non è un'etichetta umana.
- `state`: `proposed` per le proposte automatiche, anche se incluse; `excluded`
  per le eccezioni escluse; `confirmed` solo per eventi esplicitamente
  confermati come training (flusso separato, non attivo nella schermata
  principale).

## Limiti residui

- Crossfade overlap-add implementato e configurabile; il giudizio d'ascolto
  sui raccordi resta manuale.
- La selezione esplicita del dispositivo audio di uscita non è ancora esposta:
  si usa il dispositivo predefinito di Windows. ASIO, Apollo e REAPER non sono
  toccati.
- `bext` conserva il TimeReference originale, non rimappato dopo Taglia.
- Il batch CLI storico resta per compatibilità; il flusso principale è la GUI.
- Nessun installer, nessun test su macchina Windows pulita.
- La fusione AI/DSP resta sperimentale.

## Build e percorsi

- Sorgenti: `core/`, `standalone/`, `editor/`, `cli/`, `tests/`.
- Documenti release: `packaging/`, `LICENSES/`, `docs/`, `BUILDING.md`.
- Modello attivo: `models/generale/`.
- REAPER P1 congelato: `reaper/` e branch locale
  `reaper-p1-congelato-2026-10-21`; non compilato né avviato.
- Build: `build/` (ignorata da Git, rigenerabile).
- Release: `dist/` (una sola applicazione corrente).
- Dipendenze locali e toolchain: escluse da Git, non incluse nel pacchetto.

## GitHub

`origin` configurato; remoto privato. Nessun push è stato eseguito: attendere
autorizzazione esplicita e usare uno snapshot pulito, non la cronologia locale
completa.

## Dati protetti

Intatti: `materiale_flat/`, `AI_Fiati/_lavoro/modello/`, annotazioni,
dataset, pesi addestrati e configurazioni di sistema. Le prove su 10 WAV reali
hanno verificato hash identici prima/dopo.

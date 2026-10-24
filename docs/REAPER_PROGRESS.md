# REAPER preview — lavoro corrente 24 ottobre 2026

Branch `codex/reaper-integration` da `f39ae11`; `codex/studio-v1`, P1 congelato
e ZIP RC1/RC2 conservati. Nessun deploy professionale o push.

Implementati `BreathClickStudio.lua` (gfx nativo), `bc_studio_bridge.lua`,
worker cancellabile `bc_job.ps1`, JSON dati rigoroso e comandi CLI slice/hash.
Riusa Core/StudioEngine/ONNX e i binari/modelli della build esistente.
P1 fornisce snapshot/preflight; GUID take letti da API nativa anche nel primo
blocco delle take multiple. Marcatori A/B nelle take, non regioni globali.
Revisione persistente P_EXT, correzioni conservate in rianalisi/trim, quattro
trattamenti su nuove take, A/B, Undo batch e rollback da chunk completo.

**Una sola portable e un profilo**: `build/reaper_sandbox/portable`.
`run_isolated.ps1` riusa binari con hash, serializza con mutex e rifiuta
un'altra istanza sulla stessa configurazione. Run separati = fixture/progetto/
report, senza copie REAPER. Quattro vecchie portable archiviate con manifest in
`da eliminare/BreathClick/2026-10-24_reaper_probes` (fuori dal repository).
Le directory dei primi probe restano come evidenza; una cache Waves generata
dal primo scan era in uso e non e' stata letta/spostata/forzatamente chiusa.

Primi probe: scansione VST3 inattesa, interrotta solo nei PID delle copie
identificate; nessun avvio dell'installazione professionale. Configurazione
corretta con vst_scan=2, indici vuoti e directory locali. Probe 04: resource
isolato e uscita effettivi, indice VST rimasto vuoto. Profilo poi consolidato.

Verifiche gia' reali:
- Release riuscita; 13/13 scenari mock P1 e test Lua/JSON superati dopo update
  mock API GUID. I mock non valgono come prova audio.
- Test bridge nativo passato: WAV/MP3/FLAC e crop UTF-8, quattro modi, worker
  reale, cancellazione/hash divergente, nessuna sovrascrittura input.
- REAPER 7.82 `runs/integration_03`: 40 verifiche effettive, 127 heartbeat.
- `runs/integration_04`: **48 verifiche effettive**, 211 heartbeat: Fusion,
  take multiple/offset, bordi trascinati e mancanti, A/B, taglio e TimeMap,
  batch/Undo/Redo, pan, errori iniettati con rollback, cancellazione/stale
  result, trim/espansione con correzioni conservate e riapertura RPP. PASS.
  Log `build/reaper-integration.log`; report e WAV sintetici nel run.

Ultimo collaudo `runs/integration_05`: **49 controlli reali**, inclusa una take
Silenzia realmente applicata dopo il rollback iniettato. `audio_validation.json`
e `build/reaper-audio.log`: Attenua/Silenzia 216.000 frame, delta esterno **0.0**,
errore sul gain del nucleo **0.0**; Taglia 194.400 e Dimezza 205.200 frame,
segmenti conservati identici all'originale. Nessuna misura percettiva dichiarata.

Suite workspace: **34/34 CTest in 109,61 s**, nessun salto. Dopo handshake
capabilities del motore ripetuti i tre test adapter: 3/3 in 2,93 s. Gli ZIP
standalone RC1/RC2 non vengono rigenerati o sostituiti da questa preview.

GUI `runs/gui_03`: **13 verifiche da mouse/tastiera reali**, PASS. Silenzia,
checkbox, Ctrl+Z, Space/ascolto con stop, A/B, Analizza e Applica e Undo; catture
PrintWindow del solo pannello. Log `build/reaper-gui.log`. Tentativi precedenti
non sono PASS: corretti ciclo defer unico nel test, focus restituito all'arrange
durante stop e screenshot vincolato alla finestra (prima cattura non valida).

Avvio interattivo: `reaper/Apri_BreathClick_Prova.cmd`. Riusa la portable e il
progetto sintetico collaudato indicato in build/reaper_sandbox/preview.json;
se gia' aperta mostra l'istanza esistente. Il pannello viene registrato solo
nelle Azioni del profilo di prova. Nessun Python necessario per usarlo.

In chiusura: checkpoint locale, build da archivio Git con dipendenze condivise
e avvio effettivo del launcher. Prossimo: ascolto di voce copiata nell'ambiente
di prova, senza ripetere i test tecnici automatizzati.

Riferimenti API verificati: https://www.reaper.fm/sdk/reascript/reascripthelp.html
(marcatori take in tempo sorgente, GUID/P_EXT e Main_SaveProjectEx con flag 8).

Limiti iniziali: playback rate 1, niente stretch/section/reverse o envelope
take; automazione non appiattita. Taglia/Dimezza compattano solo l'item senza
ripple delle altre tracce o marker di progetto. Audio originali intatti;
media generati nella cartella BreathClick Media del progetto, da conservare.
Ascolto professionale e collaudo con FX/timing delle vere sessioni restano umani.

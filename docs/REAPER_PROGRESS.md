# REAPER editing diretto - verificato il 24 ottobre 2026

Branch `codex/reaper-integration`. La preview diretta 0.2 riusa Core,
StudioEngine, ONNX e calibratore della standalone. Nessun deploy professionale,
push o sostituzione delle ZIP RC1/RC2. Checkpoint editing: `5660823082aaf16f34263135425f7dc828ed0828`.

## Risultato e prova rapida

Aprire `reaper/Apri_BreathClick_Prova.cmd`. Una sola portable/profilo in
`build/reaper_sandbox/portable`; il launcher verifica gli hash e riusa
l'istanza esistente. La nuova demo e' `runs/direct_10/BreathClick editing diretto.rpp`:
una traccia, un item, una take, tre intervalli sintetici di 500 ms, zero esempi
di training. Media condivisi con il test, nessuna copia di runtime o modelli.

1. In Compatta voce selezionare BC01, premere Dimezza; poi BC02 e BC03.
   Durata dell'item: 8 -> 7,75 -> 7,50 -> 7,25 secondi.
   Dopo il primo intervento BC02 inizia a 3,25 e BC03 a 5,50 nell'item;
   dopo il secondo BC03 inizia a 5,25. Il progetto posiziona l'item a 10 s.
2. Ctrl+Z/Y ripristina/ripete ogni intervento completo. Nessuna seconda take
   o traccia; l'originale su disco rimane intatto.
3. Mantieni sync ripristina la durata di 8 s: le porzioni rimosse diventano
   pausa con fade interni; tutti i cue e gli inizi successivi restano fissi.
4. Correggere le maniglie gialle sulla waveform oppure usare la selezione
   temporale REAPER e Usa selezione. Interventi gia' applicati si aggiornano.
5. Originale/Elaborato confrontano sulla stessa take. Conferma respiro,
   Falso positivo e Mancato sono etichette esplicite; Escludi resta editoriale.

Ogni render parte dall'originale preparato immutabile e applica una sola volta
l'insieme cumulativo degli interventi. Identificativi BC01 brevi nella lista e
nei marker, GUID completi solo nei metadati. Il batch rimane disponibile.
Etichette e profili usano il formato della standalone; copie/crop della stessa
registrazione non diventano validazione indipendente. Nessun fine-tuning ONNX.
Conservare BreathClick Media insieme al RPP.

## Test realmente eseguiti

- Build Release PASS: `build/reaper-direct-final-build.log`.
- **34/34 CTest**, nessun salto, 110,71 s: `build/reaper-direct-final-ctest.log`.
  Include bridge CLI WAV/MP3/FLAC, quattro modi, training/validazione indipendenti,
  sessioni, GUI standalone, regressioni e mock P1.
- **100 controlli REAPER 7.82 PASS**, 276 heartbeat: `runs/direct_11/result.json`,
  `build/reaper-direct-native-final.log`. Tre Dimezza consecutivi, nessuna take
  aggiunta, Undo/Redo, sostituzione Dimezza con Taglia, sync, cue sulla take
  anche dentro tagli e fuori trim, traccia di controllo invariata, offset,
  trim/split, rate 1,25, pitch, JSFX reali su take e traccia, batch, rollback
  dopo errore iniettato, cancellazione, riapertura e migrazione preview 0.1.
- **Audio sintetico PASS**: 372000/360000/348000 frame per i tre Dimezza;
  sync 384000. PCM conservato identico, delta massimo **0.0**, anche sul
  materiale successivo in sync: `build/reaper-direct-audio-final.log`.
- **20 controlli mouse/tastiera reali PASS**: `runs/direct_gui_08/result.json`,
  `build/reaper-direct-gui08.log`. Catture PrintWindow del solo pannello prima,
  durante il drag e dopo: maniglia visibilmente spostata prima del rilascio,
  stato salvato al rilascio. Silenzia, Undo, esclusione, etichette, Spazio,
  Repeat, Dimezza, sync, A/B e rianalisi conservano stato e selezione.
- Demo preparata e verificata: `runs/direct_demo_01/result.json`.
- Launcher avviato due volte: stesso PID **33300**, una sola istanza, pannello
  visibile e tre proposte BC01/BC02/BC03; `build/reaper-direct-launcher-validation.json`
  e cattura `build/reaper-direct-launcher.png`. Lasciato aperto per la prova.
  Hash runtime verificati ad ogni avvio; AppData, Temp e CommonProgramFiles
  del solo processo rimangono nel profilo isolato, senza scansione VST globale.
- Dipendenze **111/111** riconfermate, nessun download; SHA ZIP RC1/RC2 e
  riferimenti Studio/P1 invariati. Parser PowerShell PASS; tre test REAPER CTest
  ripetuti dopo gli ultimi ritocchi all'harness: 3/3 PASS (3,94 s).

GUI `_03/_04` erano gia' passate (20 controlli ciascuna). `_05` scaduta su
Silenzia; `_06` interrotta dal puntatore condiviso. `_07` esperimento fallito:
i messaggi HWND non aggiornano le coordinate gfx, quindi non adottati. Tracce
e fallimenti conservati. `_08` verifica finale effettiva con mouse reale:
attesa inattivita', controllo posizione e proprietario prima di inviare input,
interruzione se l'utente muove il puntatore. Nessun fallimento contato come PASS.

## Protezioni, limiti e continuita'

Una sola portable con sette file runtime verificati (JSFX aggiunto nello stesso
profilo per i test FX), nessun VST globale scansionato. Quattro vecchie copie
archiviate dal precedente riordino, non ricreate. Probe waveform temporaneo
archiviato con ripristino in `da eliminare/BreathClick/2026-10-24_direct_probes`.
La precedente prova dell'utente e' salvata senza sovrascrivere il suo RPP in
`build/reaper_sandbox/recovery_8E7AB034-8368-4B0C-B2AA-63B7387F6898/project_1.rpp`.

Compatta opera dentro l'item, senza spostare gli altri item/tracce. Sync usa
pausa, non room tone sintetizzato. Stretch marker, section/reverse e take
envelope vengono rifiutati conservando il lavoro; non sono appiattiti.
Verificati FX JS statici reali: rimane il collaudo umano su copie di voce e
catene FX professionali complesse. Nessuna dichiarazione di accuratezza o di
qualita' percettiva basata sui segnali sintetici. Non e' la release standalone 1.0.

Prossima azione: prova dell'utente dei tre dimezzamenti col launcher, quindi
collaudo su copie di una sessione vocale reale. Non ripetere audit, non ricopiare
portable; per regressioni usare i runner e un nuovo run di sole fixture/report.

## Storico della prima preview (superato dall'editing diretto)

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

Suite workspace finale: **34/34 CTest in 108,94 s**, nessun salto, dopo la
correzione ascolto/Repeat. Log `build/reaper-final-ctest.log`. Una ripetizione
nel contesto ristretto non esponeva le finestre a sei harness GUI: fallimento
conservato in `build/reaper-final-ctest-restricted.log`, non contato come PASS;
gli stessi test sono passati nel contesto interattivo autorizzato.
Gli ZIP standalone RC1/RC2 non vengono rigenerati o sostituiti da questa preview.

GUI finale `runs/gui_04`: **15 verifiche da mouse/tastiera reali**, PASS. Silenzia,
checkbox, Ctrl+Z, Space avvia/ferma, ascolto con Repeat attivo e ripristinato,
A/B, Analizza e Applica e Undo; catture PrintWindow del solo pannello.
Log `build/reaper-gui-final.log`. Lo stop e la chiusura del pannello agiscono
solo sul progetto proprietario dell'ascolto; contratto coperto anche dal test Lua.
Tentativi precedenti
non sono PASS: corretti ciclo defer unico nel test, focus restituito all'arrange
durante stop e screenshot vincolato alla finestra (prima cattura non valida).

Avvio interattivo: `reaper/Apri_BreathClick_Prova.cmd`. Riusa la portable e il
progetto sintetico collaudato indicato in build/reaper_sandbox/preview.json;
se gia' aperta mostra l'istanza esistente. Il pannello viene registrato solo
nelle Azioni del profilo di prova. Nessun Python necessario per usarlo.

Checkpoint iniziale `06db67bbbf1f51ad03cc66abddad9e83b56860d4`.
Build Release pulita da archivio Git di questo checkpoint, dipendenze canoniche
condivise e profilo temporaneo: **34/34 CTest in 109,96 s**, nessun salto.
Log `build/reaper-clean-{configure,build,ctest}.log`. La successiva correzione
Lua dell'ascolto e' verificata da GUI 04 e dalla suite workspace finale.
111/111 dipendenze verificate; hash RC1/RC2 e branch Studio/P1 invariati.

Launcher avviato realmente e richiamato una seconda volta: **una sola istanza,
stesso PID 30480**, pannello e progetto visibili; hash runtime invariati.
Report `build/reaper-preview-validation.json`. Portable lasciata aperta per
il collaudo; chiuderla prima di altri test automatici che usano il profilo.
Checkpoint finale codice/test: `3860326efde6a77068643cc412440e9f01187b9c`.
Prossimo: ascolto di voce copiata nell'ambiente
di prova, senza ripetere i test tecnici automatizzati.

Riferimenti API verificati: https://www.reaper.fm/sdk/reascript/reascripthelp.html
(marcatori take in tempo sorgente, GUID/P_EXT e Main_SaveProjectEx con flag 8).

Limiti iniziali: playback rate 1, niente stretch/section/reverse o envelope
take; automazione non appiattita. Taglia/Dimezza compattano solo l'item senza
ripple delle altre tracce o marker di progetto. Audio originali intatti;
media generati nella cartella BreathClick Media del progetto, da conservare.
Ascolto professionale e collaudo con FX/timing delle vere sessioni restano umani.

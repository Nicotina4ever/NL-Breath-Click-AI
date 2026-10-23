# BreathClick Studio 1.0.0-rc.1

Release candidate Windows x64, distinta da 0.2.1-beta. La versione finale 1.0
resta subordinata ai collaudi reali di `ACCEPTANCE_V1.md`.

- Anteprima DSP locale in un worker cancellabile, debounce, ultima richiesta
  valida e cache delle feature per la vita del dialogo. Ascolto Prima/Dopo.
- Impostazioni avanzate applicate al motore e conservate in progetto/sessione;
  stesso formato validato per default globali e preset personali.
- Attenuazione/riparazione per regione, gain e fade del documento coerenti tra
  piano, anteprima ed export. Attenua conserva i campioni di durata e i metadati
  compatibili con la timeline; MP3 resta una nuova codifica lossy.
- Sessioni, preset, profilo, piani e report scritti atomicamente. Il progetto
  salva generazioni distinte delle sessioni: un errore non sostituisce a meta'
  il salvataggio precedente. Apertura preparata prima di sostituire il lavoro;
  JSON incompleti, sorgenti cambiate e sessioni incompatibili rifiutati.
- Una sola operazione Undo per drag/comandi multipli; ripristino anche del
  journal. Riconciliazione conserva modifiche, esclusioni e conflitti.
- Avvio/ascolto A/B e testina usano la TimeMap dopo Taglia/Dimezza; i salvataggi
  atomici e le sessioni supportano percorsi Windows oltre MAX_PATH.
- Calibratore con sole label umane abilitate, split per impronta PCM,
  deduplicazione, soglia scelta sul training e validazione separata. Miss e
  falsi positivi misurano il filtro realmente applicato. I profili dello
  schema precedente richiedono ricalibrazione e restano intatti su disco.
- Versione unica per GUI, CLI e risorse PE. Dipendenze fissate tramite 111
  impronte SHA-256; nessun download. Test usabili con build separata e ZIP estratto.

La suite comprende 29 test obbligatori nella configurazione di release:
audio sintetico WAV/MP3/FLAC, codec CBR/VBR, progetti, errori di scrittura,
cronologia, rilevamento, calibratore e automazione Win32 della GUI. Le fixture
private predisposte sono lette quando disponibili; in checkout separato le
prove di review/batch generano fixture sintetiche. Un test che dichiara SKIP
fallisce la validazione di release. Esiti e hash effettivi in `STATO_PROGETTO.md`.

Restano da completare: Windows pulito senza Visual Studio, DPI 125/150% e
tema chiaro/scuro, follow con uscita audio reale, ascolto professionale dei
raccordi e calibratore su due registrazioni umane verificate. Il collaudo
breve e' in `COLLAUDO_RC.md`. Nessun miglioramento di accuratezza su voci
reali e' dichiarato. Nessun fine-tuning Respiro-en; REAPER e dati di training
non modificati. Dispositivo di uscita: quello predefinito Windows.

Cache limitata alla memoria, nessuna cache audio su disco. FLAC solo ingresso.
Il `bext` TimeReference conserva quello della sorgente anche dopo Taglia/Dimezza.
Fusione AI/DSP ancora da valutare sul materiale reale. Archivio ZIP portatile,
senza installer o aggiornamenti automatici.

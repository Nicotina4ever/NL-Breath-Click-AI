# Collaudo breve — BreathClick Studio 1.0.0-rc.1

Le verifiche tecniche automatizzabili sono eseguite dall'agente sul pacchetto.
Non occorre ricompilare o ripetere CTest. Questo foglio raccoglie le prove che
richiedono il tuo ambiente e l'ascolto. Usa copie di due take, nessun originale.

## 10–15 minuti sul tuo ambiente

1. Estrai lo ZIP in una cartella nuova e apri `bc_studio.exe`. Registra versione
   e hash del file `.zip.sha256`, Windows, monitor/DPI e dispositivo audio gia'
   configurato. Quando disponibile ripeti l'avvio su Windows senza Visual Studio.
2. Importa un WAV e brevi MP3/FLAC reali. Analizza, scegli una regione e cambia
   zoom. A DPI 125/150% e tema chiaro/scuro verifica testo, bordi e maniglie.
   Annota le combinazioni effettivamente provate; non contare quelle assenti.
3. Apri Impostazioni, muovi rapidamente sensibilita'/soglia e prova Prima/Dopo.
   Annulla, poi riapri e conferma una modifica. Aggiungi/sposta una regione,
   escludine un'altra, cambia modo su piu' regioni, usa Ctrl+Z/Ctrl+Y.
   Salva il progetto, riaprilo e verifica le decisioni. La nuova analisi deve
   conservare le correzioni; i conflitti devono restare visibili nello stato.
4. Ascolta Attenua confrontandolo con l'originale: consonanti, finali di parola,
   pause, rumore di fondo e stereo. Verifica la stessa durata. Prova un raccordo
   Taglia e uno Dimezza e segnala click, buchi o parole alterate. Con vista zoomata
   verifica Segui cursore ON/OFF, scroll manuale e ritorno alla testina.
5. Esporta WAV e MP3, riaprili e ascolta i medesimi punti. Conserva progetto e
   report. Comunica l'eventuale difetto con file di test locale, timecode,
   impostazioni e modo; non occorre inviare registrazioni private.

## Profilo personale, quando hai dati verificabili

Conferma etichette realmente ascoltate su due registrazioni differenti: almeno
6 positivi e 6 negativi complessivi, con entrambe le classi sui file separati.
Le copie rinominate dello stesso take non valgono come due registrazioni.
Usa Impara dalle correzioni, annota rifiuto o metriche separate miss/falsi
positivi, prova attivazione/disattivazione e riavvio. Non creare label fittizie
per raggiungere il minimo. Dati insufficienti devono produrre un rifiuto chiaro.
Il calibratore filtra le proposte e non recupera automaticamente un respiro
mancato. Questa prova su voci reali resta necessaria per chiudere AC-12.

## Esito da registrare

- ZIP/versione/hash:
- Windows pulito senza Visual Studio: provato / non provato:
- DPI/tema effettivamente provati:
- Audio/dispositivo, take e modi provati:
- Progetto/Undo/follow/ascolto: esito e timecode di eventuali problemi:
- Profilo personale: dati disponibili, esito, miss e falsi positivi:

Finche' questi punti non sono chiusi, il nome resta **1.0.0-rc.1**.

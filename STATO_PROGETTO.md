# STATO DEL PROGETTO — 18 ottobre 2026

> **Aggiornamento 21/10/2026 — correzioni audit.** Revisione end-to-end del
> 1919 con rifiuto a 10,036 s verificata campione per campione via TimeMap;
> piano/sessione reali per 1919 e 2209; Taglia/Dimezza con margine e
> percentuali 25/50/75 documentate; writer RIFF con padding e ordine chunk,
> cue/smpl/PEAK scartati e bext preservato; report fusione con provenienza
> (nessun contributo esclusivo DSP sui file valutati, fusione sperimentale);
> batch revisionato solo da piani. 16/16 test CTest. REAPER P1 resta
> congelato.

> **Aggiornamento 21/10/2026 — revisione e tre modalità.** BreathClick Studio
> ora ha revisione obbligatoria (proposti non approvati), EditPlan schema 2,
> TimeMap, Attenua/Taglia/Dimezza, anteprima e applicazione con conservazione
> dei chunk BWF. Test: 14/14 CTest. Guida e report aggiornati. REAPER P1 resta
> congelato; la GUI non gestisce ancora marker/regioni né il batch in
> Taglia/Dimezza. La fusione è stata resa conservativa per evitare il falso
> positivo sul parlato a 00:10.036 del 1919.


> **Aggiornamento 21/10/2026 — priorità BreathClick Studio.** La standalone
> Windows è ora il banco di prova principale. Implementati: pipeline
> WAV→DSP/Respiro-en→eventi→attenuazione→nuovo WAV+report, batch CLI/GUI,
> sessioni JSON versionate, forma d'onda, ascolto A/B, correzioni e test.
> Guida: `docs/BREATHCLICK_STUDIO_GUIDA.md`. Il lavoro REAPER P1 è congelato
> sul branch locale `reaper-p1-congelato-2026-10-21`; non è stato ripreso.
> P2/standalone training/installer non sono iniziati.

> **Aggiornamento 21/10/2026 — P1 REAPER congelato.** Il motore REAPER è
> conservato sul branch locale `reaper-p1-congelato-2026-10-21` con test e
> correzioni; non è stato ripreso. Stato e limiti:
> `docs/P1_STATO_E_CONSEGNA.md`. Il vecchio sistema DSP+rete resta nel
> repository, ma il motore condiviso di BreathClick Studio è ora
> `standalone/studio_engine.cpp`.

Questo file serve a riprendere il lavoro **da una sessione nuova** senza
rileggere tutta la conversazione precedente.

Aggiornato dopo la sessione che ha misurato il sistema davvero: la pipeline
di addestramento e' stata unificata in C++, il dataset e' stato rifatto, il
modello riaddestrato e ogni numero qui sotto e' stato misurato con
`AI_Fiati/strumenti/valuta.py` (miss + falsi positivi), non con la differenza
fra conteggi.

Se stai iniziando adesso: leggi questo, poi `AI_Fiati/STATO_ADDESTRAMENTO.txt`.

---

## Cos'e' BreathClick

Editor + CLI + script Lua per togliere respiri e click dal voice over.
L'audio originale **non viene mai modificato**: le correzioni si applicano
su una copia e ogni operazione e' annullabile.

Il VST3 e l'estensione C++ non si installano piu': REAPER usa gli script Lua.

---

## Cosa e' cambiato in questa sessione

### La misura
`valuta.py` confronta i rilevamenti con la verita' a terra:
- regioni esportate dal pannello (annotazioni.txt) per 2209/1921/1922;
- punti VERITA per 1919 (ancora da rifare come regioni);
- errore = fiati mancati + falsi positivi, uno a uno. Il vecchio "errore 5"
  era |rilevati - attesi| e nascondeva i falsi positivi: non si usa piu'.

Numeri misurati oggi (31 fiati veri nei 4 file):

| modalita' | miss | falsi positivi | errore |
|---|---|---|---|
| DSP 0.8 (default) | 10 | 15 | 25 |
| DSP 1.0 | 9 | 32 | 41 |
| rete, modello precedente | 26 | 2 | 28 |
| rete 0.8, modello precedente | 28 | 0 | 28 |
| rete + --proposte-larghe | 15 | 10 | 25 |

**Il "15" della sessione precedente non esiste piu'.** Era misurato con le
feature approssimate del C++ (vicini_db = P75 globale, sopra_fondo_db =
livello - parlato, in_pausa = db < P75-12). Quando il C++ ha finalmente
calcolato le stesse feature dell'addestramento, il vecchio modello ha cambiato
risultato: da 15 a 28. Non era un miglioramento vero, era un artefatto di due
definizioni diverse. Ora le feature sono UNA sola definizione.

### Il fiato a 17 s
E' un fiato **tonale** (armonicita' 0.8-0.99, flatness 0.05-0.15): il punteggio
del DSP e' 0 quasi ovunque, con picchi isolati da 1-2 frame. Abbassare le
soglie non lo recupera: il punteggio non esiste.

Con `--rete --proposte-larghe` il runtime usa i candidati larghi
(armonicita' < 0.90, >= 40 ms), gli stessi del dataset. Il fiato a 17 s viene
trovato (probabilita' 0.999 sul file tenuto fuori). Il prezzo: su 1919
1 fiato mancato e 7 falsi positivi. Per questo la modalita' resta **opt-in**;
il default DSP non e' stato cambiato.

### La pipeline dati
- `bc_cli candidati <wav> --json <f>` estrae i candidati larghi con le 14
  feature calcolate da `computeSegmentFeatures` (C++), le stesse dell'uso.
- `addestra_estrai_dataset.py` ora chiama la CLI e aggiunge **solo le
  etichette** (regioni prima, punti come ripiego). Non usa piu' ffmpeg e non
  ricalcola le feature in Python. Il bug del `glob` non c'e' piu'.
- Dataset rifatto: **800 eventi, 71 positivi**, solo i 4 file annotati.
  1919 resta fuori dall'addestramento.
- `addestra_rete.py` valida **leave-one-file-out** (addestra su 2 file,
  misura sul terzo) e allena 14 -> 16 -> 1 (scelto con
  `prova_iperparametri.py`): media 0.702, fit in addestramento 1.000.
  Sul file tenuto fuori: 7.0 s 0.918, 14.5 s 1.000, 17.0 s 0.999, 10.1 s 0.047.
- Il modello precedente e' preservato in `breath_model_net_narrow.h` e usato
  da `--rete` senza `--proposte-larghe`.

### Il resto del codice
- Nuovo `core/detect/segment_features.{h,cpp}`: le 14 grandezze in un posto
  solo (mediana locale +-250 ms, fondo rumore, pause -42 dB / 120 ms).
- Nuovo `core/detect/candidates.{h,cpp}`: candidati larghi.
- `bc_cli candidati`; `--proposte-larghe` (implica `--rete`).
- Test: nuovo `bc_feature_tests`; `ctest -C Release` -> **10/10**.
- Lua: `BreathClick_AnalizzaTraccia.lua` (tutti gli item delle tracce
  selezionate, un file analizzato una volta, regioni ritagliate all'item),
  `BreathClick_Annota.lua` (regione BC: fiato/click al cursore o sulla time
  selection) e `esporta_annotazioni` che NON sovrascrive piu' il dataset
  (merge dei file assenti, .bak).

---

## Cosa funziona, verificato

| Componente | Stato | Prova |
|---|---|---|
| Editor `bc_editor.exe` | multi-traccia, profili, importa regioni AI | test funzionali |
| CLI `bc_cli.exe` | analyze / process / silence / regioni / candidati / selftest | selftest |
| Script Lua | 9 file, compilano | lupa 9/9 + suite finta REAPER 61/61 |
| Prove automatiche | 10/10 | `ctest -C Release` |
| Feature C++ = addestramento | si | test + confronto sul dataset |
| Il 17 s | trovato con --proposte-larghe, ma con falsi positivi | valuta.py |

---

## File lungo di prova: u87 e gli altri.wav

6:16.7, mono 48 kHz, 24 bit (54 MB), materiale **non editato** di un amico:
voci diverse dalle nostre, ricco di fiati e rumori. Non ha annotazioni, quindi
**non entra nella misura** (senza verita' non ci sono miss/FP). Serve per:

- prova di lunghezza: analisi in **2,43 s (155x realtime)**, nessun problema;
- prova di generalizzazione a un parlante diverso.

Misure del 18/10 (376,8 s):

| modalita' | respiri | al minuto | durata mediana |
|---|---|---|---|
| DSP 0.8 | 71 | 11,3 | 121 ms |
| DSP 1.0 | 126 | 20,1 | - |
| rete stretta | 32 | 5,1 | 296 ms |
| rete + larghi | 129 | 20,5 | 144 ms |

Rispetto al DSP i larghi aggiungono 99 rilevamenti, **49 dei quali sotto i
120 ms**: frammenti o falsi positivi. Coerente con gli 8 errori su 1919: la
modalita' larga non e' ancora pronta per il default.

Per usarla come test vero serve annotare una porzione (60-90 s) e tenerla
**fuori** dall'addestramento: sarebbe il primo test su un parlante diverso.
Nel pannello si puo' provare subito con `C.proposte_larghe = true` (solo con
sorgente "ai").

---

## Editor standalone: modello e dati di riferimento

Il menu **Modello** c'era ma non applicava niente: il profilo caricava i pesi e
poi l'analisi non usava il modello. Corretto:

- profilo con **rete** (`fiati_rete = rete.json`, `fiati_larghi = si`) ->
  l'analisi usa quella rete e i candidati larghi, senza ricompilare;
- profilo con **pesi.json** (retta) -> usa la regressione lineare;
- profilo **base** -> solo DSP, modello spento.
La barra di stato dice quale modello e' attivo ("rete del profilo", "rete
compilata", "modello lineare").

Per installare un modello riaddestrato:

    python AI_Fiati/strumenti/installa_modello.py --nome mio \
        --rete AI_Fiati/_lavoro/modello/rete.json

Crea `models/mio/rete.json` + `manifest.txt` nella cartella dei modelli
accanto all'eseguibile. Da quel momento compare nel menu Modello (editor) e in
`--profile mio` (CLI/REAPER). Non serve ricompilare.

**Dati di riferimento dall'editor.** "File > Esporta correzioni per
l'addestramento" ora scrive `<file>.dataset.json` **accanto al wav**, senza
finestra di salvataggio. `addestra_estrai_dataset.py` le legge come dati
etichettati: regione aggiunta = positivo, regione cancellata = negativo. Se il
file ha solo correzioni, i candidati non corretti sono **sconosciuti** e non
entrano nel dataset (non vengono etichettati 0 per finta).

Tasti aggiunti: F5 (analizza), F2 (impostazioni), Ctrl+Shift+E (correzioni),
Ctrl+Shift+R (ricarica modelli), Ctrl+Shift+B (base). F1 ha la legenda
aggiornata. I menu sono File, Modifica, Rilevamento, Regione, Vista, Fade,
Traccia, Modello, Aiuto.

Cosa l'editor non fa (per scelta): non esegue gli script Lua (sono di REAPER)
e non analizza una traccia fatta di piu' item come un'unica timeline; per
quello c'e' `BreathClick_AnalizzaTraccia.lua`. Le funzioni utili del pannello
(analizza, dimezza/taglia, cancella regioni, modello, correzioni) hanno un
comando equivalente nell'editor.

**Incrementare un modello** = aggiungere correzioni e riaddestrare: il dataset
cresce, `addestra_rete.py` allena in pochi secondi, `installa_modello.py`
crea il profilo. Non e' un fine-tuning online: con 71 positivi sarebbe
statisticamente rumore.

---

## Aggiornare REAPER (deploy)

Il repository e' la fonte; **i binari non sono in git** (si compilano). Per
aggiornare una macchina:

    cd K:\AI\Auto_Editing\AI_BreathClick
    .\build.ps1
    .\deploy_reaper.ps1

`deploy_reaper.ps1` copia i 10 script in
`%APPDATA%\REAPER\Scripts\BreathClick`, fa un backup della cartella,
aggiorna `C.cli` e aggiunge le chiavi nuove senza toccare le impostazioni
utente. Poi: riavviare REAPER (le azioni esistenti puntano a
`BreathClick/...` e usano i file nuovi) e, la prima volta, caricare le
azioni nuove: `BreathClick_AnalizzaTraccia.lua`, `BreathClick_Annota.lua`,
`BreathClick_Diagnostica.lua`.

In alternativa `installer\install.ps1 -ConScriptLua` installa programma e
script in `%LOCALAPPDATA%\BreathClick` e
`%APPDATA%\REAPER\Scripts\BreathClick`.

Versione degli script: **`2026-10-20b`** (la mostra il titolo del pannello e
`BreathClick_Diagnostica`). La diagnostica dice versione script, cartella,
CLI, versione della CLI e profili: e' il primo comando da lanciare se
un'azione da' errore.

**Scorciatoia 2026-10-20b.** Nel pannello c'e' il pulsante **Dimezza**:
dopo l'Anteprima e le correzioni, dimezza i fiati e chiude il buco in un colpo
solo (equivalente a "Dimezza i fiati" + Applica, con Ctrl+Z). Per il caso
"taglio veloce" e' il gesto principale.

**Bug corretto 2026-10-20a (Taglia/Dimezza e pannello).** Due errori:
1. `SetProjectMarkerByIndex` era chiamato con **7 argomenti invece di 8**:
   mancava il colore. Lua passava `nil`, REAPER andava in errore e il pannello
   restava senza `ImGui_End()` ("context invalid, Missing End()"). Ora si usa
   `EnumProjectMarkers3` (che restituisce anche ID e colore) e si passa
   `colore or 0`.
2. I gesti del pannello (Anteprima, Applica, Pulisci) sono ora dentro
   `pcall`: un errore viene mostrato nella riga di stato e **non** lascia il
   contesto ReaImGui rotto. Resta necessario riavviare il pannello/REAPER una
   volta per uscire dallo stato invalido creato dalla versione precedente.

**Incidente 19/10 (export annotazioni di 2209).** Il pannello ha esportato
**4 fiati + 5 click** per 2209 e ha azzerato le righe di 1921/1922. Due cause:
1. il pannello esporta **solo le regioni presenti**: il modello su 2209 ne
   trovava 4 su 13, le altre 9 non erano a schermo e quindi non sono entrate;
2. bug del merge: un file presente nel progetto ma senza regioni veniva
   riscritto a zero righe, cancellando le annotazioni precedenti.

Ripristinata la verita' del 18/10 (2209 13 fiati + 6 click, 1921 6+1,
1922 9+2+1) da `annotazioni.txt.bak`; il nuovo export e' conservato in
`annotazioni_export_20261019_2209.txt`. **Fix 2026-10-19a:** si sostituiscono
solo le righe dei file che hanno almeno una regione BC; gli altri file
conservano le righe di prima. Tooltip e stato del pannello ora avvisano che i
fiati mancanti vanno aggiunti con Annota.

**Bug corretto in 2026-10-18f (freeze di REAPER):** "Anteprima" e
"Analizza" cancellavano le regioni BreathClick con un ciclo che andava avanti
di un indice e, se `DeleteProjectMarker` non toglieva la regione (indice
sbagliato quando marker e regioni convivono), restava sullo stesso indice per
sempre. Il risultato era REAPER bloccato **dopo** l'analisi (lo stato diceva
gia' "Trovati..."), con anche il rischio di cancellare le regioni delle altre
tracce. Ora: cancellazione dal fondo (nessuno spostamento di indici, nessun
ciclo infinito), solo le regioni dell'item corrente per anteprima e Analizza,
e le regioni create sono ritagliate all'item (niente regioni fuori).
`--quiet` non stampa piu' il report (era un'altra fonte di console/attesa) e
il timeout e' sceso da 600 s a 120 s.

**Bug corretto (versioni c e d):** il valore restituito da
`reaper.ExecProcess` non e' affidabile su questa versione di REAPER: prima
era una stringa ("0"), poi `tonumber()` restituiva nil (valore non numerico).
In entrambi i casi la CLI aveva **fatto il lavoro**: il file delle regioni
esisteva davvero (verificato: `01-261013_2209.wav.breathclick.json`, 3267
byte). Da 2026-10-18d la lib **non guarda piu' il codice di uscita**: cancella
un eventuale JSON vecchio, lancia la CLI e considera riuscita l'analisi se il
file delle regioni c'e' ed e' leggibile. Se manca, l'errore mostra codice e
tipo restituiti. Il pannello, che tiene la lib in memoria, va chiuso e
riaperto (o REAPER riavviato); l'azione Analizza ricarica la lib a ogni
esecuzione.

Su questa macchina la cartella REAPER era rimasta alla versione delle 01:50
(senza AnalizzaTraccia/Annota/Diagnostica e con la lib vecchia): aggiornata il
18/10 alle 12:15 con backup in `backup_20261018_121518`.

---

## Metodo rapido di annotazione e addestramento (2026-10-19c)

**Click esclusi di default (2026-10-19c).** L'analisi produce solo fiati:
`C.rileva_click = false` in configurazione, la casella "Rileva anche i click"
nel pannello, e `bc_cli analyze file.wav --mode breath` da riga di comando.
I click non sono urgenti; si possono sempre aggiungere a mano con "Annota
click". Con i click esclusi, "Esporta verita'" non li contiene: per la misura
dei fiati va bene, per la verita' dei click vanno riattivati prima.

La verità completa (ogni fiato presente, ogni click presente) **serve per
misurare**, non per ogni take di addestramento: richiede troppo lavoro e, se
fatta a meta', insegna al modello che i fiati mancanti non esistono (incidente
2209). Per addestrare bastano le **correzioni**.

Nel pannello c'e' la sezione **Addestramento del modello**:
1. **Anteprima** (eventualmente con "Proponi di piu'" per far comparire piu'
   candidati; solo per annotare, non per l'uso);
2. correggi: cancella i falsi, sposta i bordi, aggiungi i fiati mancanti con
   **Annota fiato / Annota click** (time selection o cursore);
3. **Esporta correzioni**: confronta le proposte dell'anteprima con le regioni
   rimaste → presente = positivo, cancellata = negativo, aggiunta = positivo;
   i candidati non visti restano **sconosciuti**. Scrive
   `<file>.dataset.json` nella cartella delle annotazioni, lo stesso formato
   dell'editor;
4. **Addestra e installa modello**: esegue `addestra_tutto.ps1` (dataset,
   rete, profilo **auto**) senza ricompilare; il modello compare nel menu
   Modello.

La verità completa resta il pulsante "Esporta verita'" in alto: serve a
`valuta.py` e va usata solo quando hai controllato **tutti** i fiati.

Prova eseguita il 19/10: `addestra_tutto.ps1` → dataset 717 eventi / 60
positivi, leave-one-file-out 0.686, profilo **auto** installato; su 1919 le
probabilita' restano buone (7.0, 14.5, 17.0 riconosciuti; 10.1 no). Il modello
non batte ancora il DSP in modo stabile: servono altri take con correzioni.

La verita' di 2209 (13 fiati + 6 click) e' stata ripristinata dal .bak: le
correzioni fatte sul progetto non vanno perse come informazione, perche' nella
verita' completa i falsi positivi sono gia' negativi (tutti i candidati che non
corrispondono a una regione sono 0). Per un take nuovo, usa il giro
correzioni qui sopra.

---

## Struttura e regole (riordino 19/10/2026)

    K:\AI\Auto_Editing\
      AI_BreathClick\   repository git: core, cli, editor, reaper_lua,
                        training, models, tests, tools, docs, installer
      AI_Fiati\        dati e strumenti fuori git: _lavoro\modello (dataset,
                        annotazioni, pesi), strumenti live, STATO_ADDESTRAMENTO
      materiale_flat\  audio originale, analisi a mano, progetto REAPER
      python_win\      Python per il training
      da_eliminare\    archivio, diviso per data. NIENTE cancellato:
                        riordino_19-10 contiene VST3/estensione/SDK (~227 MB),
                        ONNX/Respiro-en (~46 MB), prova_onnx, pacchetto 3.0.0,
                        riferimenti storici, vecchi documenti e script.

Le regole stanno in [AGENTS.md](AGENTS.md) (anche nella radice del workspace):
- niente file sciolti in radice; ogni cosa ha una casa;
- cio' che non serve si archivia in `da_eliminare/riordino_<data>/` con un
  README, non si cancella;
- audio e `_lavoro/modello` non si spostano;
- per REAPER basta `BreathClick_Main.lua`: Annota, Diagnostica, Esporta
  correzioni e Addestra sono nel pannello; le altre azioni sono opzionali;
- a fine sessione: file nuovi/vecchi, test, README/STATO aggiornati.

---

## Cosa manca (in ordine)

### 1. Dati annotati (il collo di bottiglia)
Servono **2-3 take annotati nuovi** e **1919 rifatto come regioni**.
Il modello ha 71 positivi da 3 file e generalizza poco (leave-one-file-out
0.702), anche se ricorda bene l'addestramento (1.000). Senza dati nuovi non
c'e' modo di dire se la rete puo' battere il DSP in modo stabile.

Flusso:
1. apri il take in REAPER, lancia `BreathClick_Analizza` (o Analizza traccia);
2. correggi a orecchio: cancella/sposta le regioni sbagliate, aggiungi quelle
   mancanti con `BreathClick_Annota`;
3. pannello -> "Esporta annotazioni" (ora non sovrascrive: fa il merge e un .bak);
4. rilancia `addestra_estrai_dataset.py`, `addestra_rete.py`, ricompila,
   `valuta.py`.

### 2. Il 17 s
Trovato, ma con 7 falsi positivi su 1919. Resta opt-in finche' il totale non
migliora. Dopo i dati nuovi si rimisura e si decide se renderlo default.

### 3. La traccia intera
`BreathClick_AnalizzaTraccia.lua` analizza tutti gli item della traccia, ma
**ogni file sorgente separatamente**: il livello del parlato e il fondo rumore
sono per file, non per traccia. Se la traccia e' fatta di piu' registrazioni e
serve un contesto unico, la strada e' un mixdown temporaneo della traccia
analizzato come un file solo. Non e' ancora fatto.

### 4. Pulizia
- LEGGIMI e BreathClick_config.lua hanno ancora frasi vecchie su Respiro-en /
  PyTorch (non esistono piu').
- STATO_ADDESTRAMENTO.txt e DA_FARE.txt sono del mattino; il primo e' stato
  riscritto, il secondo no.
- Il modello "largo" e quello "stretto" convivono: quando il largo migliora
  anche sui candidati DSP, si toglie il secondo.

---

## Lunghezza dei file e chunk
Non c'e' un limite di lunghezza: l'analisi e' per frame, non una rete a
finestra fissa. Un file da 5,7 minuti si analizza in pochi secondi (~150x
realtime). Il limite pratico e' la memoria (tutto il file in float) e
l'attesa di REAPER (ExecProcess blocca l'interfaccia). Spezzare in chunk non
riduce i falsi positivi: aggiunge problemi di bordo. Se mai servisse, va fatto
con sovrapposizione di 1-2 s e deduplicazione; prima si preferisce analizzare
il file/traccia intera.

---

## Comandi utili

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick
.\build.ps1 -Test                      # compila e 10/10

# misura onesta
python ..\python_win\python.exe ..\AI_Fiati\strumenti\valuta.py --dettagli
python ..\python_win\python.exe ..\AI_Fiati\strumenti\valuta.py --modi retelarga

# dataset e addestramento
python ..\python_win\python.exe ..\AI_Fiati\strumenti\addestra_estrai_dataset.py
python ..\python_win\python.exe ..\AI_Fiati\strumenti\addestra_rete.py

# candidati di un file (debug del modello)
.\build\bin\Release\bc_cli.exe candidati take.wav --json candidati.json

# analisi
.\build\bin\Release\bc_cli.exe analyze take.wav
.\build\bin\Release\bc_cli.exe analyze take.wav --rete
.\build\bin\Release\bc_cli.exe analyze take.wav --rete --proposte-larghe
```

---

## Regole che ci siamo dati

1. **Mai modificare l'audio originale.** Le correzioni su una copia.
2. **Niente placeholder.** Se una cosa e' collegata ma non migliora i
   risultati, va detto: "collegato" non e' "funzionante".
3. **Misurare, non supporre.** Ogni affermazione su miglioramenti va
   accompagnata da un numero misurato, con miss e falsi positivi separati.
4. **I file di verita' a terra non entrano nell'addestramento.** 1919 resta
   fuori; gli altri si misurano leave-one-file-out.
5. **Committare spesso.**

# MISSIONE CODEX — BREATHCLICK STUDIO 1.0.0-rc.2
## Collaudo professionale, editor rapido, rilevamento e apprendimento

Riprendi lo sviluppo di BreathClick Studio sul branch `codex/studio-v1`.

Repository:
`K:\AI\Auto_Editing\AI_BreathClick`

Baseline: `1.0.0-rc.1`, checkpoint `08585f6`.

**Non ripartire da zero e non ripetere l'audit generale già eseguito.**

La prima release candidate è stata collaudata personalmente su registrazioni vocali professionali. Sono emersi problemi importanti di usabilità, classificazione degli eventi e coerenza fra rilevamento, anteprima ed esportazione.

Voglio che tu completi organicamente questa missione, senza interromperti dopo ogni singolo bug e senza aggiungere funzionalità estranee all'obiettivo.

## 1. PARTI DAI DUE COLLAUDI REALI

### Registrazione A
`01-261013_2200-01.wav`

- Circa 127 secondi, 48 kHz mono.
- GUI: 62 eventi visualizzati.
- `.plan.json`: 34 eventi inclusi.
- `.edit.json`: 34 eventi applicati, 0 rifiutati.
- Ho escluso manualmente numerosi falsi positivi.

**La differenza 62→34 non è automaticamente un errore.** Potrebbe indicare che 28 eventi esclusi dall'utente sono stati correttamente omessi dal piano.

Verifica effettivamente questa ipotesi prima di modificare il sistema di esportazione.

### Registrazione B
`01-261015_1920.wav`

- Circa 46,42 secondi, 48 kHz mono.
- 14 eventi applicati: 8 di tipo respiro e 6 di tipo click.
- Ho provato a indicare falsi positivi e a confermare alcune regioni.
- Tre eventi risultano `state=confirmed`, `training_eligible=true`, `decision_source=user`.
- Non risultano false-positive espliciti nel piano esportato.

Non dare per scontato che le etichette negative siano state perse: potrebbero essere salvate nella sessione o nell'archivio di apprendimento.

Verifica la loro effettiva persistenza e il significato dei campi.

I file `.plan.json` e `.edit.json` si riferiscono a esportazioni già eseguite. Non modificarli. Utilizza eventuali audio e sessioni locali soltanto tramite copie per i test.

## 2. CORREGGI L'INTERPRETAZIONE DELLE REGIONI

Alcune sezioni visualizzate in rosso mi sembravano già attenuate durante la riproduzione, nonostante le considerassi errate.

Individua nel codice il significato effettivo dei colori: respiro, click, selezione, esclusione o altro.

Verifica l'intera catena:

**Detector → AudioDocument → Stato evento → Waveform → Playback → EditPlan → Export.**

In particolare:

- Una regione esclusa NON deve modificare l'audio.
- L'ascolto Originale deve usare audio non elaborato.
- L'ascolto Elaborato deve rispettare il piano attuale.
- La modifica di una regione deve invalidare l'anteprima precedente.
- Salvataggio, riapertura e nuova analisi devono conservare le esclusioni.
- Gli eventi di click devono essere distinguibili dai respiri.
- Evita interventi audio duplicati su regioni sovrapposte.
- I contatori devono distinguere rilevati, inclusi, esclusi, manuali, click, applicati e rifiutati dal motore.

Non correggere comportamenti che risultino già funzionanti.

## 3. VERIFICA FUSION E IL MODELLO ONNX

Entrambi i piani riportano `detector=fusion`, ma gli eventi automatici risultano `classification=dsp`, con `ai_score=0` e `ai_max_probability=0`.

Verifica:

- Se Respiro-en viene effettivamente caricato.
- Se l'inferenza AI viene realmente eseguita.
- Se Fusion combina realmente i due rilevatori.
- Se gli score AI sono persi durante la serializzazione.
- Se esiste un fallback DSP silenzioso.
- Se le impostazioni GUI raggiungono correttamente il motore.

Non presumere che AI sia inutilizzata soltanto dai JSON: ricostruisci il flusso reale e produci una verifica.

Se Fusion non può funzionare, la GUI deve dichiararlo chiaramente, mostrando la modalità effettivamente utilizzata.

Non avviare training neurale e non modificare i pesi ONNX.

## 4. SELEZIONE TEMPORALE VISIBILE

Questo è un problema concreto riscontrato durante il collaudo.

Trascinando il mouse sulla waveform, non riesco a vedere chiaramente la porzione selezionata.

Voglio due strumenti:

**REGIONI**
- Selezione degli eventi già presenti.
- Spostamento e modifica dei confini.
- Inclusione/esclusione e modalità per evento.

**SELEZIONE TEMPORALE**
- Selezione libera di qualsiasi intervallo audio.
- Fascia colorata visibile durante il trascinamento.
- Confini verticali chiari.
- Inizio, fine e durata mostrati in tempo reale.
- Correzione dei confini dopo la selezione.
- Autoscroll ai bordi.
- Funzionamento anche dove non esistono regioni rilevate.
- Comando per cancellare la selezione senza modificare l'audio.

La selezione deve rimanere visibile dopo il rilascio del mouse e comportarsi correttamente durante zoom e navigazione.

Verifica realmente mouse capture, hit-testing, repaint e DPI Windows.

## 5. EDITING AUDIO MANUALE ESSENZIALE

Voglio applicare direttamente a una selezione temporale:

**Attenua**
Riduzione in dB configurabile, fade in/out e durata invariata.

**Sostituisci con silenzio**
Silenzio interno all'intervallo, raccordi ai confini e durata originale invariata.

**Taglia**
Rimozione della porzione, ricompattazione della timeline e TimeMap coerente.

**Dimezza durata**
Riduzione dell'intervallo al 50% della durata, con raccordi e TimeMap aggiornati. Non confondere con il dimezzamento del volume.

**Ripristina**
Rimozione dell'operazione manuale senza alterare il sorgente originale.

Usa il motore e le strutture EditPlan/TimeMap esistenti.

Le operazioni devono essere:

- Non distruttive rispetto all'originale.
- Annullabili con Undo/Redo.
- Riproducibili in anteprima.
- Salvabili e riapribili.
- Coerenti nell'esportazione.
- Accessibili da menu contestuale e comandi GUI intuitivi.

Un trascinamento o intervento manuale deve creare una sola operazione Undo.

Non costruire una DAW completa.

## 6. GESTIONE RAPIDA DEI FALSI POSITIVI

Escludere decine di regioni una per una è inaccettabile per il mio workflow.

Completa:

- Selezione multipla degli eventi.
- Selezione per intervallo di più eventi.
- Escludi selezionati in blocco.
- Reincludi selezionati in blocco.
- Filtri respiri/click/manuali/automatici/esclusi/incerti.
- Attiva/disattiva in blocco gli interventi sui click.
- Undo/Redo delle operazioni di gruppo.
- Contatori aggiornati immediatamente.
- Indicatori chiari delle proposte potenzialmente vicine al parlato.

Mantieni la filosofia: tutti i respiri rilevati sono inizialmente inclusi, senza approvazione manuale individuale.

La conferma per il training deve invece essere una decisione separata ed esplicita.

## 7. CORREGGI E VERIFICA L'APPRENDIMENTO PERSONALE

Controlla l'intera pipeline:

**Interazione GUI → LearningLabel → Sessione → Dataset locale → Calibratore → Validazione → Profilo attivo.**

Distinguere rigorosamente:

- Respiro confermato.
- Falso positivo confermato.
- Respiro mancato confermato.
- Esclusione editoriale.
- Evento non verificato.

Non equiparare «Escludi» a «Falso positivo».

Non equiparare «Includi» a «Respiro confermato».

Verifica che il comando «Falso positivo» assegni effettivamente l'etichetta negativa e che questa sopravviva a salvataggio, riapertura e nuova analisi.

Verifica anche che eventuali eventi confermati nel piano non rappresentino etichette negative convertite erroneamente in positive.

Aggiungi un riepilogo visibile dei dati di apprendimento disponibili, inclusi positivi, negativi, esclusioni editoriali ed esempi insufficienti.

Non consentire l'attivazione di un profilo addestrato su etichette ambigue, né dichiarare miglioramenti senza validazione su registrazioni indipendenti.

Il Level A resta un calibratore personale: non modificarne la natura e non implementare ora un fine-tuning completo.

## 8. PROVE AUDIO E GUI OBBLIGATORIE

Crea test riproducibili per:

1. Selezione temporale visibile durante il trascinamento.
2. Editing su zone senza eventi AI.
3. Attenua e Silenzia senza alterare la durata.
4. Taglia e Dimezza con TimeMap corretta.
5. Esclusione singola e multipla.
6. Esclusioni conservate nel progetto.
7. Eventi esclusi non elaborati in preview/export.
8. Ascolto Originale realmente originale.
9. Coerenza fra anteprima ed esportazione, tenendo conto dei codec lossy.
10. Undo/Redo e persistenza delle operazioni manuali.
11. Fusion attiva oppure fallback esplicitamente dichiarato.
12. Etichette positive e negative corrette e persistenti.
13. Gestione delle sovrapposizioni, soprattutto degli eventi click.
14. Nessuna modifica agli originali.

Quando possibile, verifica numericamente campioni audio e intervalli elaborati, non soltanto stati GUI o valori JSON.

I test GUI devono esercitare realmente le interazioni Win32.

## 9. MODALITÀ DI LAVORO

Procedi autonomamente per questo intero macro-traguardo.

Leggi `STATO_PROGETTO.md`, `docs/STUDIO_V1_PROGRESS.md` e la documentazione necessaria, ma non ricominciare dalla presa in carico generale.

Prima verifica lo stato Git e conserva la baseline RC1.

Correggi i problemi, compila, esegui i test, individua le regressioni e correggile.

Registra checkpoint Git locali reversibili e aggiorna il registro dei progressi.

Non interromperti dopo un singolo intervento.

Non chiedermi approvazioni per normali modifiche locali reversibili. Fermati soltanto davanti a operazioni distruttive, modifiche a risorse protette o decisioni non reversibili.

**Vincoli:**

- Nessun push GitHub.
- Non avviare o modificare REAPER.
- Non modificare originali, dataset privati o pesi AI.
- Nessun riordino del workspace.
- Nessuna installazione globale.
- Nessuna funzionalità decorativa fuori obiettivo.
- Mantieni la compatibilità futura con NL Audio Tools senza iniziarne l'integrazione.

## 10. CONSEGNA

Prepara una nuova release:

`BreathClickStudio_1.0.0-rc.2.zip`

Con:

- SHA-256.
- Changelog essenziale.
- Test realmente eseguiti.
- Test GUI e audio riproducibili.
- Correzioni specifiche ai due collaudi.
- Eventuali limiti ancora aperti.
- Una guida di collaudo pratico, breve.

Non chiamarla 1.0 definitiva senza il mio ascolto professionale.

**CRITERIO DI SUCCESSO: devo aprire uno spot, individuare i respiri, escludere rapidamente i falsi positivi, selezionare liberamente qualsiasi porzione audio, attenuarla/silenziarla/tagliarla, ascoltare il risultato ed esportare senza dover combattere con l'interfaccia.**

L'obiettivo è risparmiare tempo sul lavoro reale, non aumentare il numero dei test o delle finestre della GUI.

**Procedi all'implementazione completa della missione.**
# NL Breath Click Studio 1.0.0-rc.3 — sperimentale locale

Non pubblicata: la RC2 e i suoi asset rimangono invariati.

## Protezione della voce nelle riparazioni manuali

Nel nuovo confronto su cinque estratti Auto ha ricevuto due preferenze,
Lineare e Burg una ciascuno, con una parita'. Su uno degli estratti le due
alternative manuali introducevano un breve vuoto nella voce; Auto conservava
correttamente quel passaggio. Sono riscontri personali su pochi casi, non
una graduatoria generale dei metodi.

Anche scegliendo Lineare o Burg, ora un intervento troppo rischioso conserva
l'originale e segnala che il click non e' stato riparato. Puoi rivedere i
confini e ascoltare le alternative. La scelta Auto rimane identica al
confronto votato. La correzione e' nella build locale successiva al collaudo;
gli ZIP RC3 precedenti non sono stati sostituiti durante questa verifica.

## Correzioni del collaudo pre-1.0

Zoom sulla selezione ora ingrandisce davvero il passaggio scelto. In REAPER,
una nuova analisi mantiene i click dubbi in revisione e non nasconde i click
che si sovrappongono a un respiro modificato. Nei batch gli item gia' elaborati
restano invariati; gli altri possono essere corretti nello stesso comando.

Il nuovo Auto non e' stato modificato. Il rilevamento sull'intera registrazione
richiede ancora revisione: il collaudo ha trovato punti annotati senza proposte
vicine. Non e' ancora certificata una pulizia automatica completa dei click.

## Aggiornamento Auto dopo il confronto cieco

Nel primo confronto cieco sui nove estratti, Lineare ha ricevuto cinque
preferenze e Burg quattro; Auto nessuna. Sono preferenze personali su questi
estratti, non una graduatoria generale. Auto e' stato corretto per valutare
meglio entrambe le alternative e non confondere variazioni delle sillabe
vicine con un attacco dentro il click. Conserva l'originale quando il contesto
non giustifica la riparazione. Il nuovo risultato richiede ancora ascolto:
un intervento piu' frequente non dimostra da solo maggiore qualita'.

Nel menu de-click della standalone, e in **Algoritmo** in REAPER, puoi scegliere
**Auto**, **Lineare**, **Predittiva (Burg)** o **Nessuna riparazione** per evento.
Nessuna riparazione conserva il segnale; Attenua ne riduce il livello.
Le scelte sono salvate e annullabili, separate dalle classificazioni dei click.

**editor/Ascolta_RC3.cmd** apre il confronto cieco aggiornato locale: tre
estratti gia' votati e due da altre registrazioni. A/B/C usano identiche regioni,
confini e livello, con ordine casuale per estratto. Puoi scegliere una versione,
nessuna oppure una parita', e usare **Esporta risposte** per conservare le
preferenze. Queste risposte non addestrano automaticamente alcun modello.
Il confronto gia' votato e i suoi risultati rimangono conservati separatamente.
Il confronto precedente con Auto limitato ai soli eventi ammessi e le altre
strategie forzate su tutti gli eventi rimane conservato come riferimento;
non e' una prova a parita' di trattamento.

## Prova d'ascolto: respiri e click

Nella standalone estrai tutto lo ZIP e apri **bc_studio.exe**. Non serve
REAPER. Per provare dentro REAPER, il suo ZIP contiene il motore completo
e non richiede la standalone: segui il README.txt in un profilo di prova.
In questo workspace restano disponibili **editor/Prova_RC3.cmd** e
**reaper/Prova_RC3.cmd**, che riusa la singola portable isolata esistente.

1. Apri una copia di una breve registrazione con uno schiocco vicino o
   sovrapposto alla voce. Parti da un passaggio di pochi secondi.
2. Attiva **Rileva click** e disattiva **Rileva respiri** per sentire soltanto
   il lavoro sui click. Nella standalone queste opzioni sono in **F2**;
   in REAPER sono nel pannello. In seguito prova anche le altre due combinazioni.
3. Analizza e rivedi le proposte. Se manca un click, seleziona il suo breve
   intervallo. Nella standalone usa **Regioni → Aggiungi regione sulla
   selezione**, poi **Tipo: click**. In REAPER **Click mancato** aggiunge
   e conferma il click sulla selezione temporale. Correggi i bordi senza
   comprendere una sillaba intera.
4. Seleziona il click e scegli **Ripara click / De-click**, modalità **Auto**.
   Le proposte incerte richiedono revisione. Auto può conservare l'originale:
   questo esito significa che non ha trovato una ricostruzione abbastanza sicura.
5. Alterna **Originale**, **Elaborato** e **Solo rimosso**, ascoltando anche le
   parole vicine. In Solo rimosso, parti di consonanti o della voce indicano
   che l'intervento va rivisto. Per il primo confronto evita tagli sui respiri.
6. Prova **Annulla/Ripeti**, poi salva, riapri ed esporta in WAV. I click
   devono mantenere la durata. In REAPER conserva **BreathClick Media** con il progetto.

**Lineare** e **Predittiva** sono alternative da confrontare su un singolo
evento; possono peggiorare il parlato. La riparazione tratta al massimo
45 ms per evento. Non aumentare l'intervallo per includere un'intera parola.
Un click non riconosciuto resta un problema aperto anche se l'audio è preservato.

Per il riscontro bastano il tempo del punto, il trattamento scelto e una
descrizione: click ancora presente, voce alterata oppure risultato utile.
Non occorre pubblicare o inviare registrazioni private su GitHub.

### English listening trial

Extract the standalone ZIP and run **bc_studio.exe**, or install the complete
REAPER ZIP in a test profile. The products work independently.
Open a copy of a short voice recording. Enable clicks only (**F2** in the
standalone), analyze, review the boundaries and use **Auto** click repair.
Compare Original, Processed and Removed signal, including the neighbouring
words. If speech appears in the removed signal, revise or undo the edit.
Auto may leave risky audio unchanged. Linear and Predictive are forced
alternatives for careful comparison, not guaranteed improvements.
Try Undo/Redo, save/reopen and WAV export. Keep BreathClick Media with REAPER
projects. Report the timestamp and whether the click remained or the voice
changed; private recordings need not be uploaded. Natural saliva over speech
still requires listening validation before a stable release.

## Riferimenti tecnici

- Respiri/click indipendenti, categorie e annotazioni separate in standalone
  e REAPER, stesso motore DSP/CLI/SDK. Nessun nuovo modello AI.
- Ricostruzione click lineare/Burg, Originale/Elaborato/Solo rimosso,
  Undo/Redo e durata invariata. Auto rinuncia se il contesto non e' prevedibile.
- Gate di inizializzazione REAPER basato su stato reale del countdown,
  finestra principale, progetto e pannello; singola portable riutilizzata.
- Confini click a precisione di campione: parser Bordi REAPER corretto e
  dialogo standalone che conserva le frazioni di millisecondo senza chiudere l'app.

Confronti in TESTING.md; istruzioni sperimentali qui sotto. Le misure su fixture
sintetiche e mix artificiali di registrazioni pubbliche non dimostrano qualita'
percettiva su schiocchi naturali nel parlato. Attendere l'ascolto dell'utente.

## Motore Breath & Mouth Click — sperimentale RC3 locale

La RC2 pubblicata rimane invariata. Nelle impostazioni della standalone e nel
pannello REAPER, **Rileva respiri** e **Rileva click** sono indipendenti. Il
rilevamento dei click usa DSP, anche senza caricare il modello dei respiri.
Sensibilita', filtri e classificazioni rimangono distinti; i nomi digitali,
saliva e schiocco sono ipotesi da rivedere, non diagnosi o etichette umane.

Per un click selezionato scegliere **De-click / Ripara click**: Auto, Lineare
o Predittiva (Burg bidirezionale). Auto controlla la prevedibilita' sui campioni
adiacenti e l'accordo delle due ricostruzioni; quando il rischio e' alto,
conserva l'audio e lo dichiara nel report/anteprima. In REAPER compare
**AUTO: CONSERVATO**. Gli eventi incerti non vengono approvati automaticamente.
Le alternative esplicite servono per il confronto: possono danneggiare la
voce. Non estrapolare intervalli lunghi; il limite e' 45 ms. I click non
modificano la durata e non usano Taglia/Dimezza.

Usare **Originale**, **Elaborato** e **Solo rimosso** per confrontare il PCM
con lo stesso motore. Il rimosso e' allineato alle coordinate originali anche
in presenza di tagli dei respiri. In REAPER cambia la sorgente della stessa
take, senza seconda traccia; Undo/Redo e l'originale su disco restano disponibili.

Click confermato, Falso click, Click mancato, Schiocco e Preserva voce sono
annotazioni distinte da quelle dei respiri. Escludi resta editoriale. Le
annotazioni click sono persistenti ma **non addestrano il calibratore respiri**;
non viene dichiarato un nuovo modello appreso per i click.

Nel checkout Windows compilato, `reaper/Prova_RC3.cmd` apre la singola portable
di prova, il motore RC3 e un progetto sintetico separato. Non installa nulla
nel REAPER professionale. Se sono presenti le piccole fixture pubbliche in
build, la demo comprende anche click di lingua e un mix artificiale con voce.
`editor/Prova_RC3.cmd` avvia la standalone con preferenze locali di prova,
senza sovrascrivere quelle della versione stabile; accetta il percorso audio
come argomento. Il binario e' `build/bin/Release/bc_studio.exe`.
Il collaudo percettivo su veri schiocchi di saliva sovrapposti al parlato
rimane necessario prima di distribuire RC3.

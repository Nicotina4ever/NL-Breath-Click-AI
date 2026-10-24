# RC2 — missione e prove riproducibili

Versione 1.0.0-rc.2, base RC1 08585f6. La matrice copre i 14 punti della
missione, non sostituisce l'ascolto professionale o il Windows pulito.

| Requisito | Evidenza tecnica |
| --- | --- |
| 1. Selezione visibile durante drag | bc_studio_rc2_gui: pixel PrintWindow, fascia/bordi e capture |
| 2. Editing senza eventi AI | GUI su intervallo libero; bc_rc2_tests tutti i modi |
| 3. Attenua/Silenzia, durata invariata | campioni stereo, frame e WAV dopo riapertura |
| 4. Taglia/Dimezza, TimeMap | test numerico mapOriginal/mapEdited; durata GUI anche su intervalli dispari |
| 5. Esclusione singola/multipla | GUI: Ctrl/Shift, intervallo, gruppo Undo/Redo e click in blocco |
| 6. Esclusioni nel progetto | autosave di produzione, sessione riaperta ed esportata |
| 7. Esclusi non elaborati | campioni identici nel core; copie A/B con delta esterno 0.0 |
| 8. Originale originale | campioni realmente assegnati al player, confronto nonzero col sorgente |
| 9. Preview/export | campioni core identici; campioni GUI/WAV entro quantizzazione; suite MP3 lossy |
| 10. Undo/Redo e manuali persistenti | core e GUI, restore, salvataggio, nuovo export |
| 11. Fusion o errore esplicito | frame ONNX, score GUI/sessione/piano, modello mancante rifiutato |
| 12. Label positive/negative | GUI negativa dopo nuova analisi; core split/label opposte; copie B 13-/3+ |
| 13. Sovrapposizioni/click | gain minimo invece del prodotto; repair click duplicato identico al singolo; conflitti timeline rifiutati |
| 14. Originali intatti | hash nelle suite; source buffer immutabile nei manuali; copie A/B in build |

Comandi in BUILDING.md: intera suite CTest obbligatoria, oppure i nomi dei
test sopra con `-R`. La GUI esercita controlli/messaggi Win32, con letture
diagnostiche in sola lettura; non dichiara una valutazione umana simulata.
La fixture a soglia AI permissiva esercita il trasporto degli score, non la
precisione di Respiro-en. I test audio verificano valori e intervalli, non
solo stati JSON.

Risultati finali 96af725: workspace 31/31 in 107,19 s; build da archivio
31/31 in 106,83 s senza warning; ZIP estratto 38 file/33 dipendenze PE,
sette suite GUI e workflow audio passati. Nessun test obbligatorio saltato.
Aggiunte regressioni: cambio modo sullo stesso intervallo con un Undo, dialoghi
Invio/Esc, curva visibile e campioni coerenti, eventi coincidenti alla riapertura,
crossfade salvato verificato sulla durata WAV, percorsi lunghi/Unicode per i
formati e sostituzione atomica fallita senza perdita di file. Provenienza,
log, misure e hash correnti in RELEASE_VALIDATION.md.

Per i collaudi reali: il recovery piu' recente contiene A 62/34/28 e B 27/14/13.
I piani originari omettono correttamente gli esclusi; i tre confirmed di B
coincidono con i tre missed_breath, non con negativi convertiti. Nessun bisogno
di alterare i piani esportati dall'utente. Il programma ora conserva score e
provenienza che la RC1 perdeva nel bridge verso il documento.

Restano da valutare: ascolto professionale, uso sul dispositivo dell'utente,
Windows pulito, leggibilita' a DPI/temi non disponibili e profilo validato su
registrazioni indipendenti con label sufficienti. Vedere COLLAUDO_RC2.md.

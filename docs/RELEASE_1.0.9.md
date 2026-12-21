# NL Breath Click Studio 1.0.9 — prova rapida e note di rilascio

Release di manutenzione: correzioni all'interfaccia standalone, testi di
versione puliti e documentazione aggiornata. Il motore audio e il flusso di
lavoro restano quelli della 1.0.8.

## Prova rapida — standalone

1. Estrai tutto lo ZIP in una cartella scrivibile e apri `bc_studio.exe`.
2. Da **Progetto** apri una cartella di WAV/MP3/FLAC e scegli
   **Analizza tutti i file**.
3. Ascolta e correggi le proposte: seleziona un respiro e scegli **Attenua**,
   **Silenzia**, **Taglia** o **Dimezza**; trascina i bordi sulla forma d'onda.
4. Confronta **Originale**, **Elaborato** e **Solo rimosso**, salva il progetto
   ed esporta in una cartella di destinazione.
5. Per i click seleziona un evento e prova **Auto / Lineare / Burg / Intatto**;
   le ricostruzioni non sicure lasciano la voce intatta. Ascolta i raccordi.

## Prova rapida — REAPER

1. Estrai lo ZIP REAPER e segui il `README.txt` incluso (o installa con ReaPack).
2. Apri il pannello **NL Breath Click Studio** dalle Actions e premi **Analizza**
   sugli item vocali selezionati.
3. Seleziona un respiro o un click, correggi i bordi con le maniglie gialle o
   **Bordi**, applica il trattamento, confronta **Originale/Elaborato**.
4. **Compatta voce** accorcia dentro l'item; **Mantieni sincronizzazione**
   conserva la durata. Conserva **BreathClick Media** insieme al progetto.

## Novità 1.0.9

- **Standalone**: i pulsanti **Rileva clipping** e **Rileva plosive** sono ora
  visibili e cliccabili nella barra (prima coperti da Anteprima/Applica).
- **Standalone**: la finestra **Impostazioni di rilevamento** (F2) mostra
  interamente i pulsanti inferiori (Ripristina predefiniti, preset, Applica,
  Annulla, OK).
- **Standalone**: la finestra **Informazioni** mostra solo la versione
  (niente più "release candidate"); proprietà del file e `VERSION.txt` puliti.
- **Documentazione**: guide standalone e REAPER aggiornate al flusso reale
  1.0.9, rimossi i riferimenti a RC2 e alle build locali; aggiunto il
  riferimento tecnico `ANALISI_RIFERIMENTI_IZOTOPE.md`.

## Verifica

- Build Release, CTest Release 43/43, dipendenze verificate.
- Collaudo GUI standalone con screenshot (analisi, trattamenti, anteprima,
  Undo/Redo, esportazione, dialoghi).
- Test Lua e bridge REAPER superati; installazione ZIP REAPER verificata e
  idempotente. Installazione ReaPack end-to-end verificata con lo ZIP REAPER
  1.0.9 (script e motore scaricati via HTTPS al primo uso, senza standalone).
- Collaudo nativo mouse/tastiera dentro REAPER superato (16/16: trascinamento
  bordi, Silenzia, Undo/Redo, Spazio, Audizione, Dimezza, Mantieni sync, A/B,
  rianalisi) e workflow sul progetto utente (17/17).

## Limiti

Windows 10/11 x64. L'integrazione REAPER è in beta. Ascolta sempre i raccordi
di Taglia/Dimezza e le riparazioni dei click prima di una consegna. Il collaudo
su Windows pulito e l'ascolto professionale restano da completare.
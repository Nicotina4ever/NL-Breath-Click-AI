# Collaudo pratico — BreathClick Studio 1.0.0-rc.2

Usa copie di uno spot e cuffie/monitor gia' configurati. Non occorre ricompilare
o ripetere CTest e verifiche tecniche del motore.

1. Estrai la RC2 in una cartella nuova e apri bc_studio.exe e uno spot. Scegli
   DSP o Fusion e analizza. Il metodo effettivo appare nello stato; un errore
   del modello deve essere esplicito. Rosso = click, giallo = respiro, ciano =
   manuale; i colori non indicano label di training.
2. Con REGIONI usa Ctrl+clic o Shift+clic per un gruppo, oppure SELEZIONE TEMPO
   -> trascina -> Eventi nell'intervallo. Escludi/R e ascolta. Il filtro Click
   mostra i click; Escludi tutti i click disattiva gli interventi. Ctrl+Z annulla
   il gruppo, A reinserisce.
3. Con SELEZIONE TEMPO trascina anche dove non esistono regioni. Fascia e bordi
   devono restare visibili dopo rilascio e zoom. Correggi un bordo o usa
   Confini selezione. Esc cancella solo la selezione.
4. Prova Attenua selezione (dB/fade) e Silenzia selezione. Confronta Ctrl+1
   Originale e Ctrl+2 Elaborato: consonanti, code, pause, stereo. La durata
   resta invariata. Prova Taglia e Dimezza durata e ascolta i raccordi.
   Ripristina intervallo rimuove gli interventi manuali che lo intersecano;
   Ctrl+Z/Y annulla/ripristina.
5. Salva/riapri il progetto e riesegui l'analisi: le eccezioni devono restare.
   Esporta WAV/MP3, riaprili e ascolta gli stessi punti. Controlla il follow su
   vista zoomata. Segnala difetti con timecode, modo e impostazioni.

## Apprendimento: solo label ascoltate

Escludi/Includi sono scelte di montaggio. Apprendimento -> Falso positivo
registra una negativa esplicita, conservata nella sessione anche se il piano
non la applica. Conferma respiro/mancato registra una positiva. Il riepilogo
mostra i dati disponibili: non inventare label per raggiungere la soglia.
Servono almeno 6 positivi e 6 negativi su almeno due registrazioni indipendenti,
con entrambe le classi sui file separati; copie rinominate non bastano. I tre
mancati confermati di B da soli non sono sufficienti. Il calibratore non
modifica Respiro-en e non recupera automaticamente i mancati.

## Esito da annotare

Versione/hash, Windows/dispositivo audio, DPI/tema effettivamente provati, modi
ascoltati e timecode dei problemi. Quando disponibile provare avvio su Windows
senza Visual Studio e leggibilita' a DPI 125/150% e temi chiaro/scuro. Non
cambiare configurazioni globali per ripetere test gia' automatizzati. Nessun
invio di audio privato richiesto. La 1.0 finale attende questo ascolto.

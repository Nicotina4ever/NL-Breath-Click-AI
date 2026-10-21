# BreathClick Studio 0.1.0-beta

Release candidata per Windows x64, destinata al collaudo manuale.

## Contenuto

```text
bc_studio.exe                  applicazione GUI
bc_studio_cli.exe              CLI offline
onnxruntime.dll                runtime CPU
msvcp140*.dll, vcruntime*.dll  runtime Visual C++
models\generale\               modello Respiro-en e attribuzione
LICENSES\                      testi delle licenze di terze parti
README.md                      questo file
GUIDA_STUDIO.md                guida operativa
LEGGIMI_AVVIO.txt              avvio rapido
BETA_TEST_PROTOCOL.md          protocollo e checklist di collaudo
THIRD_PARTY_NOTICES.md         attribuzioni
SHA256SUMS.txt                 hash del pacchetto (fornito accanto allo ZIP)
```

## Requisiti

- Windows 10/11 x64.
- Nessuna installazione aggiuntiva richiesta.
- Il pacchetto è autosufficiente: estrarre lo ZIP in una cartella scrivibile.

## Avvio

1. Estrarre lo ZIP in una cartella dedicata.
2. Aprire `bc_studio.exe`.
3. Verificare la CLI aprendo un prompt nella cartella e digitando:

   ```powershell
   .\bc_studio_cli.exe selftest
   ```

4. Tenere una copia dell'audio originale in una cartella separata.

## Sicurezza dei dati

- Il WAV originale **non viene sovrascritto**.
- Le esportazioni vanno sempre in una cartella scelta dall'utente.
- Sessioni e piani sono file separati (`.bcnstudio.json`, `.plan.json`,
  `.edit.json`).
- Prima di un collaudo su materiale reale, conservare una copia verificata
  degli originali.

## Stato

Versione **0.1.0-beta**: funzionalità principali presenti, collaudo manuale
non ancora completato. Non è un installer e non è dichiarata compatibile con
macchine Windows pulite senza collaudo.

Vedere `BETA_TEST_PROTOCOL.md` per il piano di prova e i criteri di uscita.

## Licenze

Il codice BreathClick Studio è privato. Componenti di terze parti:

- ONNX Runtime — MIT (Microsoft)
- Respiro-en — MIT (Dong Yang, Tomoki Koriyama, Yuki Saito)
- kissfft — BSD-3-Clause (Mark Borgerding)
- Visual C++ Runtime — termini Microsoft, vedere
  `LICENSES/Microsoft-VC-Runtime.txt`

I testi completi sono in `LICENSES/`; i termini Microsoft prevalgono su
qualsiasi riepilogo.

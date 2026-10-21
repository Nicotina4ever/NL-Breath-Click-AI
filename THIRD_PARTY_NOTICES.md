# Licenze e attribuzioni — BreathClick Studio

Il codice del progetto è privato. I componenti di terze parti mantengono le
rispettive licenze; questo file non modifica né sostituisce i testi originali.

## kissfft

- Autore: Mark Borgerding.
- Licenza: BSD-3-Clause.
- Testo: `third_party/kissfft/COPYING` e `third_party/kissfft/LICENSES/BSD-3-Clause`.
- Uso: FFT compilata dai sorgenti; nessuna libreria precompilata.

## ONNX Runtime

- Titolare: Microsoft Corporation e contributori.
- Licenza: MIT.
- Uso: inferenza CPU offline del modello Respiro-en; DLL in
  `third_party/onnxruntime/onnxruntime.dll`, header C in
  `third_party/onnxruntime/include/`.
- Il runtime è distribuito nel pacchetto standalone con la licenza MIT;
  nessun modello è stato riaddestrato.

## Respiro-en

- Autori: Dong Yang, Tomoki Koriyama, Yuki Saito.
- Paper: “Frame-Wise Breath Detection with Self-Training”, INTERSPEECH 2024.
- Sorgente: https://huggingface.co/ydqmkkx/respiro-en
- Licenza dichiarata dal modello: MIT.
- Uso: modello `models/generale/respiro-en-dinamico.onnx` +
  `.onnx.data`, solo inferenza CPU offline. Attribuzione completa in
  `models/generale/ATTRIBUZIONE.txt`.
- Il modello non è stato riaddestrato da BreathClick.

## Visual C++ Runtime

- Titolare: Microsoft Corporation.
- Licenza: Microsoft Visual C++ Redistributable.
- File inclusi nel pacchetto: `msvcp140*.dll`, `vcruntime140*.dll`.
- Uso: runtime delle applicazioni Windows compilate con MSVC.

## Dipendenze di sviluppo non distribuite

- CMake 3.28.6 — toolchain locale, licenza BSD-3-Clause.
- Python, NumPy, SoundFile — solo test e strumenti di lavoro, non inclusi
  nel pacchetto standalone.
- Visual Studio 2022 / MSVC — compilatore, non ridistribuito.

## Modelli e dati protetti

`models/base`, `models/addestrato` e `models/esempio_trattato` sono profili
storici protetti usati dai test; non vengono spostati né sovrascritti.
Audio originale, annotazioni, dataset e pesi addestrati restano fuori dal
repository e non sono distribuiti.

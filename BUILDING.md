# Building BreathClick Studio from a clean checkout

Questa guida descrive come ricostruire il progetto da un checkout pulito.
Non contiene percorsi assoluti della macchina di sviluppo.

## 1. Prerequisiti

- Windows 10/11 x64.
- Visual Studio 2022 con toolchain C++ x64 e Windows SDK.
- CMake 3.16 o successivo (testato con 3.28.6).
- Python 3.11 con NumPy e SoundFile **solo per i test opzionali**.

Il repository pubblico contiene sorgenti, CMake, test e documentazione. Non
contiene binari, DLL, modelli ONNX, pesi, audio, dataset o `third_party/`.

## 2. Dipendenze esterne

### ONNX Runtime CPU

Creare `third_party/onnxruntime/` e inserire:

```text
third_party/onnxruntime/onnxruntime.dll
third_party/onnxruntime/include/onnxruntime_c_api.h
```

La release candidata è stata costruita con **ONNX Runtime 1.31.0 CPU**. Usare
la build Windows x64 della stessa versione o una versione compatibile con
l'API C usata dal progetto. La licenza MIT è in
`LICENSES/ONNX-Runtime-MIT.txt`.

### kissfft

Creare `third_party/kissfft/` con i sorgenti `kiss_fft.c`, `kiss_fftr.c` e i
relativi header, più `COPYING` e `LICENSES/BSD-3-Clause` presi dal progetto
upstream. Il testo incluso nella release è
`LICENSES/kissfft-BSD-3-Clause.txt`.

### Modello Respiro-en

Il modello non è versionato su Git perché è un artefatto esterno. Copiare in
`models/generale/`:

```text
respiro-en-dinamico.onnx
respiro-en-dinamico.onnx.data
manifest_respiro-en.json
ATTRIBUZIONE.txt
```

Il pacchetto release contiene già questi file. Per un checkout sorgente è
possibile estrarli dal pacchetto release oppure ottenerli dal distributore
del modello; verificare sempre gli hash in `manifest_respiro-en.json`:

- SHA-256 ONNX: `01209E6D6D105EF8ED379ED42CFA76AEAA31E19BCC30087470FC5515BEB0A1B1`
- SHA-256 dati esterni: `8E01A8F836B4A3B4F7E0856D9B43E287511821B4CAFE7F76BF83521BE36ECD27`

Senza il modello il programma resta utilizzabile con il rilevatore DSP; le
funzioni neurali/fusione richiedono i file ONNX.

## Profili modello per i test dell'editor

`editor_profili` usa i profili `models/base` e `models/esempio_trattato`,
inclusi nel checkout pubblico. Il profilo `models/addestrato` e il suo
`pesi.json` sono dati protetti e non vengono pubblicati: il test non deve
dipendere da quel profilo. Se una copia locale include `addestrato/pesi.json`,
il profilo aggiuntivo può comparire senza modificare il test.

## 3. Configurazione e build

Dalla radice del checkout:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

In alternativa, su Windows, `.\build.ps1` usa CMake locale o quello nel PATH:

```powershell
.\build.ps1 -Test
```

I binari sono in `build\bin\Release\`.

## 4. Test

I test Python richiedono un interprete con NumPy e SoundFile. Impostare
`BC_PYTHON_EXECUTABLE` in configurazione o passare il percorso:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DBC_PYTHON_EXECUTABLE="<python.exe>"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

I test che richiedono le fixture audio locali si saltano se
`BC_STUDIO_TEST_WORK` non è disponibile. Le fixture non sono distribuite.

## 5. Stato della verifica

Il checkout pulito dello snapshot `b686266` è stato compilato su questa
macchina Windows con Visual Studio 2022 e CMake 3.28.6, copiando localmente
`third_party/` e `models/generale/`; tutti i 16 test CTest sono passati.
**Non è stata eseguita una prova su una macchina Windows pulita o su un
sistema senza Visual Studio.** Questa distinzione va mantenuta nel collaudo.

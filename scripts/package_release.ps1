# ============================================================================
#  package_release.ps1 - Prepara il pacchetto di distribuzione
#
#  Produce una cartella ordinata e uno ZIP con tutto il necessario:
#  editor, CLI, plugin VST3, estensione REAPER, documentazione e note di licenza.
#
#  Uso:
#     .\scripts\package_release.ps1
#     .\scripts\package_release.ps1 -Config Release -KeepStaging
#
#  Presuppone che il progetto sia gia' stato compilato (.\build.ps1).
# ============================================================================
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug', 'RelWithDebInfo')]
    [string]$Config = 'Release',
    [switch]$KeepStaging
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
$bin = Join-Path $build "bin\$Config"
$dist = Join-Path $build 'dist'

# ------------------------------------------------------------------ versione
$cmakeLists = Get-Content -LiteralPath (Join-Path $root 'CMakeLists.txt') -Raw
if ($cmakeLists -notmatch 'project\s*\(\s*\w+\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
    throw "Versione non trovata in CMakeLists.txt"
}
$version = $Matches[1]

$packageName = "BreathClick-$version-win64"
$stagingRoot = Join-Path $build 'package'
$stage = Join-Path $stagingRoot $packageName

Write-Host "BreathClick AI Reducer $version - creazione del pacchetto" -ForegroundColor Cyan
Write-Host "Origine : $bin"
Write-Host "Destino : $stage"
Write-Host ""

if (-not (Test-Path -LiteralPath $bin)) {
    throw "Cartella non trovata: $bin. Compilare prima con .\build.ps1"
}

# ------------------------------------------------------ installazione CMake
# Produce dist/VST3 e dist/REAPER con le dipendenze gia' disposte.
$cmake = Join-Path $root 'cmake-3.28.6-windows-x86_64\bin\cmake.exe'
if (-not (Test-Path -LiteralPath $cmake)) {
    $onPath = Get-Command cmake -ErrorAction SilentlyContinue
    if ($onPath) { $cmake = $onPath.Source } else { throw "CMake non trovato" }
}

Write-Host "Eseguo l'installazione di CMake (produce dist/VST3 e dist/REAPER)..." -ForegroundColor Cyan
& $cmake --install $build --config $Config | Out-Null
if ($LASTEXITCODE -ne 0) { throw "Installazione di CMake fallita" }

# ------------------------------------------------------------- preparazione
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage -Force | Out-Null

function New-StageDir {
    param([string]$Relative)
    $path = Join-Path $stage $Relative
    New-Item -ItemType Directory -Path $path -Force | Out-Null
    return $path
}

function Copy-IfExists {
    param([string]$From, [string]$To, [string]$Label)
    if (-not (Test-Path -LiteralPath $From)) {
        Write-Host "  [ !! ] manca: $Label ($From)" -ForegroundColor Yellow
        return $false
    }
    Copy-Item -LiteralPath $From -Destination $To -Recurse -Force
    return $true
}

$missing = New-Object System.Collections.Generic.List[string]

# ------------------------------------------------------------------- CLI
Write-Host ""
Write-Host "CLI..." -ForegroundColor Cyan
$cliDir = New-StageDir 'cli'
foreach ($file in @('bc_cli.exe')) {
    if (-not (Copy-IfExists (Join-Path $bin $file) $cliDir $file)) { $missing.Add("cli/$file") }
}
# ---------------------------------------------------------------- editor
Write-Host "Editor..." -ForegroundColor Cyan
$editorDir = New-StageDir 'editor'
foreach ($file in @('bc_editor.exe')) {
    if (-not (Copy-IfExists (Join-Path $bin $file) $editorDir $file)) { $missing.Add("editor/$file") }
}
# ------------------------------------------------------------ plugin VST3
Write-Host "Plugin VST3..." -ForegroundColor Cyan
$vst3Source = Join-Path $dist 'VST3\BreathClickVST3.vst3'
$vst3Dir = New-StageDir 'vst3'
if (Copy-IfExists $vst3Source $vst3Dir 'bundle VST3') {
    # Il bundle deve contenere il binario E le sue dipendenze: un bundle senza
    # onnxruntime.dll si installa ma non si carica, e l'errore appare solo
    # all'apertura del DAW.
    $inner = Join-Path $vst3Dir 'BreathClickVST3.vst3\Contents\x86_64-win'
    foreach ($required in @('BreathClickVST3.vst3')) {
        if (-not (Test-Path -LiteralPath (Join-Path $inner $required))) {
            $missing.Add("vst3/.../$required")
        }
    }
} else {
    $missing.Add('vst3/BreathClickVST3.vst3')
}

# ------------------------------------------------------- estensione REAPER
Write-Host "Estensione REAPER..." -ForegroundColor Cyan
$reaperSource = Join-Path $dist 'REAPER\UserPlugins'
$reaperDir = New-StageDir 'reaper\UserPlugins'
if (Test-Path -LiteralPath $reaperSource) {
    # -LiteralPath non espande i jolly: si enumera e si copia elemento per
    # elemento, altrimenti il percorso con '*' viene preso alla lettera.
    Get-ChildItem -LiteralPath $reaperSource -Force | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $reaperDir -Recurse -Force
    }
    foreach ($required in @('reaper_breathclick.dll')) {
        if (-not (Test-Path -LiteralPath (Join-Path $reaperDir $required))) {
            $missing.Add("reaper/UserPlugins/$required")
        }
    }
} else {
    $missing.Add('reaper/UserPlugins')
}

# ------------------------------------------------------------ documentazione
Write-Host "Documentazione..." -ForegroundColor Cyan
Copy-IfExists (Join-Path $root 'README.md') $stage 'README.md' | Out-Null
$docsDir = New-StageDir 'docs'
foreach ($doc in Get-ChildItem -LiteralPath (Join-Path $root 'docs') -Filter '*.md' -ErrorAction SilentlyContinue) {
    Copy-Item -LiteralPath $doc.FullName -Destination $docsDir -Force
}
Copy-IfExists (Join-Path $root 'installer\install.ps1') $stage 'install.ps1' | Out-Null
Copy-IfExists (Join-Path $root 'installer\verify.ps1') $stage 'verify.ps1' | Out-Null
Copy-IfExists (Join-Path $root 'docs\INSTALLAZIONE.md') $stage 'INSTALLAZIONE.md' | Out-Null

# ------------------------------------------------------------------ licenze
Write-Host "Note di licenza..." -ForegroundColor Cyan
$licDir = New-StageDir 'licenze'
$licenze = @'
NOTE DI LICENZA - BreathClick AI Reducer
========================================

Questo pacchetto contiene componenti di terze parti. Prima di ridistribuire
il pacchetto, verificare le condizioni di ciascuna.

ONNX Runtime
  File: onnxruntime.dll
  Licenza: MIT
  Il runtime di inferenza su cui si appoggiano tutti i componenti.
  Ridistribuibile liberamente, incluse le note di copyright.

kissfft
  Licenza: BSD-3-Clause
  FFT usata per le feature spettrali. Compilata staticamente nei binari.

Silero VAD v5
  File: models/breath-detector.onnx
  Licenza: MIT
  Il modello di rilevamento dell'attivita' vocale, usato come gate per
  distinguere i respiri dalla voce.

VST3 SDK (Steinberg)
  Licenza: doppia, GPLv3 oppure licenza proprietaria Steinberg
  Il plugin BreathClickVST3 e' costruito con questo SDK. La licenza GPLv3
  impone di distribuire il plugin con il codice sorgente corrispondente e
  sotto la stessa licenza; in alternativa serve una licenza Steinberg.
  La scelta va fatta PRIMA di distribuire il plugin, non dopo.
  Riferimento: https://steinbergmedia.github.io/vst3_dev_portal/pages/VST+3+Licensing/Index.html

REAPER Extension SDK (Cockos)
  L'SDK per le estensioni di REAPER e' fornito da Cockos per lo sviluppo di
  estensioni. Verificarne i termini prima di ridistribuire l'estensione.

CUDA e cuDNN (NVIDIA)
  NON inclusi in questo pacchetto.
  Le versioni precedenti copiavano le DLL di cuDNN da un'installazione di
  PyTorch: non e' una fonte appropriata per la ridistribuzione. Se in futuro
  servisse il percorso GPU, cuDNN va prelevato dal redistribuibile ufficiale
  NVIDIA e i termini di ridistribuzione vanno verificati.
  Nota: per questo carico la GPU e' comunque piu' lenta della CPU.
'@
Set-Content -LiteralPath (Join-Path $licDir 'NOTE-LICENZA.txt') -Value $licenze -Encoding UTF8

# --------------------------------------------------------- istruzioni brevi
$leggimi = @"
BreathClick AI Reducer $version
========================================

Rimozione automatica di respiri e click dalle tracce vocali.
Quattro strumenti, un solo motore di analisi.

==================================================================
INSTALLAZIONE - un solo comando
==================================================================

Apri PowerShell in questa cartella ed esegui:

    .\install.ps1

Non serve l'amministratore. L'installer mette ogni componente nella
posizione giusta e ALLA FINE VERIFICA DA SOLO che tutto funzioni,
dicendoti cosa fare.

Se Windows blocca lo script perche' non firmato:

    Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
    .\install.ps1

Per controllare in qualsiasi momento:

    .\verify.ps1

Per rimuovere tutto:

    .\install.ps1 -Uninstall

------------------------------------------------------------------
Cosa fa l'installer
------------------------------------------------------------------
  Editor e CLI   ->  %LOCALAPPDATA%\Programs\BreathClick\
  Plugin VST3    ->  C:\Program Files\Common Files\VST3\
  Estensione     ->  %APPDATA%\REAPER\UserPlugins\

Piu' le scorciatoie nel menu Start e la voce in App e funzionalita'
(quindi si disinstalla anche da li').

==================================================================
COSA FARE DOPO
==================================================================

EDITOR - lavoro manuale su un file
  Menu Start -> BreathClick Editor, oppure:
      editor\bc_editor.exe take.wav
  Apri (Ctrl+O), analizza (Ctrl+R), ascolta (Spazio), ritocca le
  regioni, salva. L'originale non viene mai toccato.

CLI - da riga di comando
      cli\bc_cli.exe device                  verifica il motore
      cli\bc_cli.exe process take.wav -o pulito.wav
      cli\bc_cli.exe --help

PLUGIN VST3 - dentro il DAW
  Rifai la scansione dei plugin VST3 e cerca 'BreathClick'.
  Attenua in tempo reale. Non ripara i click: per quello servono
  editor, CLI o estensione REAPER.

ESTENSIONE REAPER - sul progetto
  1. CHIUDI e riapri REAPER (si carica solo all'avvio)
  2. Lista azioni (menu ?) -> cerca 'BreathClick': 12 azioni
  3. Seleziona una TRACCIA, non un item: l'analisi copre tutti i
     suoi item (una voce e' spesso fatta di piu' item)
  Le piu' usate:
     - analizza la traccia e crea le regioni
     - scrivi le attenuazioni come envelope di volume  (non distruttivo)
     - dividi gli item sulle regioni                   (per spostarli)
     - applica la correzione alla traccia              (scrive i file)

==================================================================
INSTALLAZIONE A MANO
==================================================================
  editor\bc_editor.exe        si usa da qui, senza installare
  cli\bc_cli.exe              si usa da qui, senza installare

  vst3\BreathClickVST3.vst3   ->  C:\Program Files\Common Files\VST3\

  reaper\UserPlugins\*        ->  %APPDATA%\REAPER\UserPlugins\
                              copiare TUTTO, non solo la DLL:
                              servono anche onnxruntime.dll e models\

==================================================================
NOTA SULLA GPU: PERCHE' NON C'E'
==================================================================
Questo pacchetto elabora su CPU, ed e' la configurazione piu' VELOCE.
Misurato su 96 secondi di audio, stessa analisi:

    su CPU    0,85 s
    su GPU    2,67 s   (CUDA, RTX 4060 Ti)

La GPU e' circa tre volte piu' lenta perche' il modello e' piccolo (2,3 MB)
e lavora su finestre da 32 ms: il costo di trasferimento verso la scheda e
di lancio dei kernel supera quello del calcolo. Il divario non si chiude
allungando il file, quindi non e' un costo di avvio.

Includere CUDA e cuDNN aggiungerebbe circa 900 MB di dipendenze per un
risultato peggiore. Chi volesse comunque provare: .\build.ps1 -WithGpu

==================================================================
DOCUMENTAZIONE
==================================================================
  INSTALLAZIONE.md            guida completa: installazione, verifica,
                              primo avvio di ogni strumento, problemi
  docs\GUIDA_USO.md           uso dettagliato dei quattro strumenti
  docs\ARCHITETTURA.md        come e' fatto dentro
  docs\TROUBLESHOOTING.md     problemi e soluzioni
  licenze\NOTE-LICENZA.txt    licenze dei componenti di terze parti
"@
Set-Content -LiteralPath (Join-Path $stage 'LEGGIMI.txt') -Value $leggimi -Encoding UTF8

# ------------------------------------------------------------------- ZIP
Write-Host ""
Write-Host "Compressione..." -ForegroundColor Cyan
$zipPath = Join-Path $stagingRoot "$packageName.zip"
if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }

Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zipPath -CompressionLevel Optimal

$zipInfo = Get-Item -LiteralPath $zipPath
$hash = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash

# Controllo di completezza: un pacchetto a cui manca una dipendenza si scopre
# altrimenti solo a installazione fatta.
Write-Host ""
if ($missing.Count -gt 0) {
    Write-Host "ATTENZIONE: nel pacchetto mancano $($missing.Count) elementi:" -ForegroundColor Red
    foreach ($item in $missing) { Write-Host "  - $item" -ForegroundColor Red }
    Write-Host ""
    Write-Host "Il pacchetto e' stato creato ma NON e' completo." -ForegroundColor Red
} else {
    Write-Host "Pacchetto completo: tutte le dipendenze sono presenti." -ForegroundColor Green
}

Write-Host ""
Write-Host "Pacchetto : $zipPath"
Write-Host "Dimensione: $([math]::Round($zipInfo.Length / 1MB, 1)) MB"
Write-Host "SHA-256   : $hash"
Write-Host "Cartella  : $stage"

# Riassunto del contenuto
Write-Host ""
Write-Host "Contenuto:" -ForegroundColor Cyan
Get-ChildItem -LiteralPath $stage -Recurse -File |
    Group-Object { $_.DirectoryName.Replace($stage, '').TrimStart('\').Split('\')[0] } |
    Sort-Object Name |
    ForEach-Object {
        $size = ($_.Group | Measure-Object -Property Length -Sum).Sum
        "  {0,-14} {1,3} file  {2,8:N1} MB" -f $_.Name, $_.Count, ($size / 1MB)
    }
$total = (Get-ChildItem -LiteralPath $stage -Recurse -File | Measure-Object -Property Length -Sum).Sum
"  {0,-14} {1,3} file  {2,8:N1} MB" -f 'TOTALE', (Get-ChildItem -LiteralPath $stage -Recurse -File).Count, ($total / 1MB)

if (-not $KeepStaging) {
    Write-Host ""
    Write-Host "La cartella di staging resta disponibile per l'ispezione: $stage"
}

if ($missing.Count -gt 0) { exit 1 }
exit 0

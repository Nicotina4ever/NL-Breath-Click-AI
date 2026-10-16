# ============================================================================
#  fetch_dependencies.ps1 - Recupera le dipendenze di terze parti
#
#  Il repository non contiene gli SDK di terze parti. Non e' solo una questione
#  di dimensione: l'SDK VST3 di Steinberg non si puo' ridistribuire dentro un
#  altro progetto senza un accordo scritto, e l'alternativa GPLv3 imporrebbe
#  quella licenza all'intero progetto. Quindi si clonano o si scaricano dalle
#  fonti ufficiali.
#
#  Uso:
#     .\scripts\fetch_dependencies.ps1
#     .\scripts\fetch_dependencies.ps1 -Force     riscarica tutto
#     .\scripts\fetch_dependencies.ps1 -Only onnxruntime
# ============================================================================
[CmdletBinding()]
param(
    [switch]$Force,
    [ValidateSet('', 'onnxruntime', 'reaper', 'vst3')]
    [string]$Only = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$thirdParty = Join-Path $root 'third_party'

# Versione fissata: aggiornarla e' una scelta deliberata, non un effetto
# collaterale di un download.
$onnxRuntimeVersion = '1.22.1'
$onnxRuntimeUrl = "https://github.com/microsoft/onnxruntime/releases/download/v$onnxRuntimeVersion/onnxruntime-win-x64-$onnxRuntimeVersion.zip"

Write-Host "BreathClick AI Reducer - recupero delle dipendenze" -ForegroundColor Cyan
Write-Host "Radice: $root"
Write-Host ""

function Test-Wanted {
    param([string]$Name)
    return ($Only -eq '' -or $Only -eq $Name)
}

function Get-Git {
    $git = Get-Command git -ErrorAction SilentlyContinue
    if (-not $git) {
        throw "git non trovato nel PATH. Serve per clonare SDK REAPER e VST3."
    }
    return $git.Source
}

# ===========================================================================
#  1. ONNX Runtime (MIT) - il runtime di inferenza
# ===========================================================================
if (Test-Wanted 'onnxruntime') {
    Write-Host "ONNX Runtime $onnxRuntimeVersion" -ForegroundColor Cyan
    $target = Join-Path $thirdParty 'onnxruntime'

    if ((Test-Path -LiteralPath $target) -and -not $Force) {
        Write-Host "  gia' presente: $target" -ForegroundColor Green
        Write-Host "  (usare -Force per riscaricarlo)"
    } else {
        New-Item -ItemType Directory -Path $thirdParty -Force | Out-Null
        $zip = Join-Path $env:TEMP "onnxruntime-$onnxRuntimeVersion.zip"

        Write-Host "  scarico $onnxRuntimeUrl"
        Write-Host "  (circa 70 MB, puo' richiedere qualche minuto)"
        $progress = $ProgressPreference
        # La barra di avanzamento di Invoke-WebRequest rallenta molto i
        # trasferimenti grandi: si disattiva per la durata del download.
        $ProgressPreference = 'SilentlyContinue'
        try {
            Invoke-WebRequest -Uri $onnxRuntimeUrl -OutFile $zip -UseBasicParsing
        } finally {
            $ProgressPreference = $progress
        }

        Write-Host "  estraggo..."
        $temp = Join-Path $env:TEMP "onnxruntime-extract-$onnxRuntimeVersion"
        if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Recurse -Force }
        Expand-Archive -LiteralPath $zip -DestinationPath $temp -Force

        # L'archivio contiene una cartella radice: si appiattisce, perche' il
        # CMake cerca third_party/onnxruntime/include e /lib direttamente.
        $inner = Get-ChildItem -LiteralPath $temp -Directory | Select-Object -First 1
        if (-not $inner) { throw "Struttura dell'archivio inattesa" }

        if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Recurse -Force }
        Move-Item -LiteralPath $inner.FullName -Destination $target

        Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath $zip -Force -ErrorAction SilentlyContinue

        Write-Host "  installato in $target" -ForegroundColor Green
    }

    $dll = Join-Path $target 'lib\onnxruntime.dll'
    if (Test-Path -LiteralPath $dll) {
        Write-Host "  onnxruntime.dll: $([math]::Round((Get-Item $dll).Length/1MB,1)) MB"
    }
    Write-Host ""
}

# ===========================================================================
#  2. SDK REAPER (licenza stile zlib) - per l'estensione
# ===========================================================================
if (Test-Wanted 'reaper') {
    Write-Host "SDK REAPER" -ForegroundColor Cyan
    $target = Join-Path $thirdParty 'reaper_sdk'

    if ((Test-Path -LiteralPath $target) -and -not $Force) {
        Write-Host "  gia' presente: $target" -ForegroundColor Green
    } else {
        $git = Get-Git
        if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Recurse -Force }
        New-Item -ItemType Directory -Path $thirdParty -Force | Out-Null

        Write-Host "  clono https://github.com/justinfrankel/reaper-sdk"
        & $git clone --depth 1 https://github.com/justinfrankel/reaper-sdk $target 2>&1 |
            Where-Object { $_ -notmatch '^\s*$' } | ForEach-Object { "    $_" }
        if ($LASTEXITCODE -ne 0) { throw "Clonazione dell'SDK REAPER fallita" }

        Remove-Item -LiteralPath (Join-Path $target '.git') -Recurse -Force -ErrorAction SilentlyContinue
        Write-Host "  installato in $target" -ForegroundColor Green
    }
    Write-Host ""
}

# ===========================================================================
#  3. SDK VST3 (Steinberg, doppia licenza) - per il plugin
# ===========================================================================
if (Test-Wanted 'vst3') {
    Write-Host "SDK VST3 (Steinberg)" -ForegroundColor Cyan
    $target = Join-Path $root 'VST_SDK\vst3sdk'

    if ((Test-Path -LiteralPath $target) -and -not $Force) {
        Write-Host "  gia' presente: $target" -ForegroundColor Green
    } else {
        $git = Get-Git
        $vstRoot = Join-Path $root 'VST_SDK'
        if (Test-Path -LiteralPath $vstRoot) { Remove-Item -LiteralPath $vstRoot -Recurse -Force }
        New-Item -ItemType Directory -Path $vstRoot -Force | Out-Null

        # Il clone ricorsivo e' obbligatorio: base, pluginterfaces e public.sdk
        # sono sottomoduli, e senza di essi non si compila nulla.
        Write-Host "  clono https://github.com/steinbergmedia/vst3sdk (con sottomoduli)"
        Write-Host "  (circa 200 MB)"
        & $git clone --recursive --depth 1 https://github.com/steinbergmedia/vst3sdk $target 2>&1 |
            Where-Object { $_ -notmatch '^\s*$' } | ForEach-Object { "    $_" }
        if ($LASTEXITCODE -ne 0) { throw "Clonazione dell'SDK VST3 fallita" }

        Write-Host "  installato in $target" -ForegroundColor Green
        Write-Host ""
        Write-Host "  NOTA SULLA LICENZA" -ForegroundColor Yellow
        Write-Host "  L'SDK VST3 e' distribuito da Steinberg sotto doppia licenza:" -ForegroundColor Yellow
        Write-Host "  licenza proprietaria Steinberg VST3, oppure GPLv3." -ForegroundColor Yellow
        Write-Host "  Se si pubblica il plugin, la scelta va fatta PRIMA:" -ForegroundColor Yellow
        Write-Host "   - GPLv3: il progetto (o almeno la parte VST3) diventa GPLv3;" -ForegroundColor Yellow
        Write-Host "   - proprietaria: serve un accordo firmato con Steinberg." -ForegroundColor Yellow
        Write-Host "  Dettagli in docs/GITHUB.md." -ForegroundColor Yellow
    }
    Write-Host ""
}

# ===========================================================================
#  Verifica finale
# ===========================================================================
Write-Host "Riepilogo" -ForegroundColor Cyan
$checks = @(
    @{ Nome = 'ONNX Runtime';  Percorso = (Join-Path $thirdParty 'onnxruntime\include\onnxruntime_cxx_api.h') },
    @{ Nome = 'SDK REAPER';    Percorso = (Join-Path $thirdParty 'reaper_sdk\sdk\reaper_plugin.h') },
    @{ Nome = 'kissfft';       Percorso = (Join-Path $thirdParty 'kissfft\kiss_fft.c') },
    @{ Nome = 'SDK VST3';      Percorso = (Join-Path $root 'VST_SDK\vst3sdk\pluginterfaces\vst\ivstaudioprocessor.h') }
)

$missing = 0
foreach ($check in $checks) {
    if (Test-Path -LiteralPath $check.Percorso) {
        Write-Host "  [ OK ] $($check.Nome)" -ForegroundColor Green
    } else {
        Write-Host "  [ -- ] $($check.Nome) non presente" -ForegroundColor DarkGray
        $missing++
    }
}

Write-Host ""
if ($missing -eq 0) {
    Write-Host "Tutte le dipendenze sono presenti. Si puo' compilare con .\build.ps1" -ForegroundColor Green
} else {
    Write-Host "Mancano $missing dipendenze. Eseguire senza -Only per scaricarle tutte." -ForegroundColor Yellow
    Write-Host "Nota: kissfft e' versionato nel repository, quindi non dovrebbe mai mancare."
}
Write-Host ""

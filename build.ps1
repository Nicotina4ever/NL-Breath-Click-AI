# ============================================================================
#  build.ps1 - Compilazione completa di BreathClick AI Reducer
#
#  Uso:
#     .\build.ps1                      compila tutto (Release, solo CPU)
#     .\build.ps1 -Config Debug        compila in Debug
#     .\build.ps1 -Clean               cancella la cartella di build e ricompila
#     .\build.ps1 -Test                compila ed esegue tutte le prove
#     .\build.ps1 -Install             installa il plugin e l'estensione per REAPER
#     .\build.ps1 -Package             produce il pacchetto di distribuzione
#  Lo script individua da solo CMake e il compilatore fra i percorsi noti, cosi'
#  non serve avere nulla nel PATH. Non ci sono dipendenze da scaricare.
#
#
#  Lo script individua da solo CMake e il compilatore fra i percorsi noti, cosi'
#  non serve avere nulla nel PATH.
# ============================================================================
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug', 'RelWithDebInfo')]
    [string]$Config = 'Release',
    [switch]$Clean,
    [switch]$Test,
    [switch]$Install,
    [switch]$Package
)


$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$build = Join-Path $root 'build'

function Find-FirstExisting {
    param([string[]]$Candidates)
    foreach ($candidate in $Candidates) {
        if ($candidate -and (Test-Path -LiteralPath $candidate)) { return $candidate }
    }
    return $null
}

Write-Host "BreathClick AI Reducer - compilazione" -ForegroundColor Cyan
Write-Host "Radice: $root"
Write-Host ""

# ---------------------------------------------------------------- CMake
$cmake = Find-FirstExisting @(
    (Join-Path $root 'cmake-3.28.6-windows-x86_64\bin\cmake.exe'),
    'C:\Program Files\CMake\bin\cmake.exe',
    'C:\Program Files (x86)\CMake\bin\cmake.exe'
)
if (-not $cmake) {
    $onPath = Get-Command cmake -ErrorAction SilentlyContinue
    if ($onPath) { $cmake = $onPath.Source }
}
if (-not $cmake) {
    throw "CMake non trovato. Installare CMake oppure lasciare la cartella cmake-3.28.6-windows-x86_64 accanto al progetto."
}
Write-Host "CMake    : $cmake"

# ------------------------------------------------------------ compilatore
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
$vsPath = $null
if (Test-Path -LiteralPath $vswhere) {
    $vsPath = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath) | Select-Object -First 1
}
if ($vsPath) { Write-Host "Visual Studio: $vsPath" } else { Write-Host "Visual Studio: rilevato automaticamente da CMake" }


# ----------------------------------------------------------------- pulizia
if ($Clean -and (Test-Path -LiteralPath $build)) {
    Write-Host ""
    Write-Host "Rimozione della cartella di build..." -ForegroundColor Yellow
    Remove-Item -LiteralPath $build -Recurse -Force
}

# ------------------------------------------------------------ configurazione
$configureArgs = @(
    '-S', $root,
    '-B', $build,
    '-G', 'Visual Studio 17 2022',
    '-A', 'x64'
)


Write-Host ""
Write-Host "Configurazione..." -ForegroundColor Cyan
& $cmake @configureArgs
if ($LASTEXITCODE -ne 0) { throw "Configurazione fallita" }

# ------------------------------------------------------------- compilazione
Write-Host ""
Write-Host "Compilazione ($Config)..." -ForegroundColor Cyan
& $cmake --build $build --config $Config
if ($LASTEXITCODE -ne 0) { throw "Compilazione fallita" }

# -------------------------------------------------------------------- test
if ($Test) {
    Write-Host ""
    Write-Host "Esecuzione delle prove..." -ForegroundColor Cyan
    & $cmake -E chdir $build ctest -C $Config --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "Alcune prove sono fallite" }
}

# -------------------------------------------------------------- installazione
if ($Install) {
    Write-Host ""
    Write-Host "Installazione..." -ForegroundColor Cyan
    & $cmake --install $build --config $Config
    if ($LASTEXITCODE -ne 0) { Write-Host "Installazione incompleta" -ForegroundColor Yellow }
}

# ----------------------------------------------------------------- pacchetto
if ($Package) {
    Write-Host ""
    Write-Host "Creazione del pacchetto..." -ForegroundColor Cyan
    & (Join-Path $root 'scripts\package_release.ps1') -Config $Config
    if ($LASTEXITCODE -ne 0) { throw "Creazione del pacchetto fallita" }
}

Write-Host ""
Write-Host "Compilazione completata." -ForegroundColor Green
Write-Host ""
Write-Host "Risultati in $(Join-Path $build "bin\$Config")" -ForegroundColor Green
Get-ChildItem -LiteralPath (Join-Path $build "bin\$Config") -File -ErrorAction SilentlyContinue |
    Where-Object { $_.Extension -in '.exe', '.vst3', '.dll' -and $_.Name -notmatch '^cudnn|^onnxruntime|^validator|^moduleinfo' } |
    Sort-Object Name |
    ForEach-Object { "  {0,-28} {1,8:N0} KB" -f $_.Name, ($_.Length / 1KB) }

Write-Host ""
Write-Host "Prossimi passi:"
Write-Host "  .\build.ps1 -Test -Install     compila, verifica e installa per REAPER"
Write-Host "  .\build.ps1 -Package           produce lo ZIP di distribuzione"


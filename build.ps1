# SPDX-License-Identifier: MPL-2.0
# ============================================================================
#  build.ps1 — NL Breath Click Studio (Windows x64)
#
#  .\build.ps1                 configura e compila Release
#  .\build.ps1 -Test           compila ed esegue CTest
#  .\build.ps1 -Clean          pulisce i target CMake, preservando portable e dati di prova
#  .\build.ps1 -Package        crea/aggiorna il pacchetto in dist
#
#  Non richiede CMake nel PATH: usa il CMake incluso in Visual Studio 2022
#  (individuato con vswhere) oppure un'installazione CMake standard.
# ============================================================================
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug', 'RelWithDebInfo')]
    [string]$Config = 'Release',
    [switch]$Clean,
    [switch]$Test,
    [switch]$Package
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$build = Join-Path $root 'build'
$cmake = $null
$candidates = @(
    'C:\Program Files\CMake\bin\cmake.exe',
    'C:\Program Files (x86)\CMake\bin\cmake.exe'
)
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path -LiteralPath $vswhere) {
    $vsRoot = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($vsRoot) {
        $candidates += (Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe')
    }
}
foreach ($candidate in $candidates) {
    if (Test-Path -LiteralPath $candidate) { $cmake = $candidate; break }
}
if (-not $cmake) {
    $onPath = Get-Command cmake -ErrorAction SilentlyContinue
    if ($onPath) { $cmake = $onPath.Source }
}
if (-not $cmake) {
    throw 'CMake non trovato: installare Visual Studio 2022 (include CMake) o CMake.'
}

Write-Host "NL Breath Click Studio — build $Config" -ForegroundColor Cyan
Write-Host "Radice: $root"

if ($Clean -and (Test-Path -LiteralPath (Join-Path $build 'CMakeCache.txt'))) {
    # Clean generated targets only. Keep the single REAPER portable and user
    # validation/recovery data in build; do not archive or duplicate the tree.
    & $cmake --build $build --config $Config --target clean
    if ($LASTEXITCODE -ne 0) { throw 'Pulizia target CMake fallita' }
}

$configureOptions = @()
if ($Test -and $Config -eq 'Release') { $configureOptions += '-DBC_REQUIRE_RELEASE_TESTS=ON' }
& $cmake -S $root -B $build -G 'Visual Studio 17 2022' -A x64 @configureOptions
if ($LASTEXITCODE -ne 0) { throw 'Configurazione CMake fallita' }
& $cmake --build $build --config $Config
if ($LASTEXITCODE -ne 0) { throw 'Compilazione fallita' }

if ($Test) {
    $ctest = Join-Path (Split-Path $cmake -Parent) 'ctest.exe'
    & $ctest --test-dir $build -C $Config --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Alcuni test sono falliti' }
}

if ($Package) {
    $packager = Join-Path $root 'scripts\package_studio.ps1'
    if (-not (Test-Path -LiteralPath $packager)) { throw 'Packager non trovato' }
    & powershell -NoProfile -ExecutionPolicy Bypass -File $packager
    if ($LASTEXITCODE -ne 0) { throw 'Packaging fallito' }
}

Write-Host ''
$binPath = Join-Path $build ('bin\' + $Config)
Write-Host ('Build completata: ' + $binPath) -ForegroundColor Green
Write-Host 'Test:     .\build.ps1 -Test'
Write-Host 'Release:  .\build.ps1 -Package'

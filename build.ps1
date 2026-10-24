# ============================================================================
#  build.ps1 — BreathClick Studio (Windows x64)
#
#  .\build.ps1                 configura e compila Release
#  .\build.ps1 -Test           compila ed esegue CTest
#  .\build.ps1 -Clean          archivia la build precedente (non la cancella)
#  .\build.ps1 -Package        crea/aggiorna il pacchetto in dist
#
#  Non richiede CMake o Visual Studio nel PATH: usa il toolchain locale in
#  tools/cmake-3.28.6-windows-x86_64/ oppure CMake standard.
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
foreach ($candidate in @(
    (Join-Path $root 'tools/cmake-3.28.6-windows-x86_64\bin\cmake.exe'),
    'C:\Program Files\CMake\bin\cmake.exe',
    'C:\Program Files (x86)\CMake\bin\cmake.exe'
)) {
    if (Test-Path -LiteralPath $candidate) { $cmake = $candidate; break }
}
if (-not $cmake) {
    $onPath = Get-Command cmake -ErrorAction SilentlyContinue
    if ($onPath) { $cmake = $onPath.Source }
}
if (-not $cmake) {
    throw 'CMake non trovato: usare il toolchain locale o installare CMake.'
}

Write-Host "BreathClick Studio — build $Config" -ForegroundColor Cyan
Write-Host "Radice: $root"

if ($Clean -and (Test-Path -LiteralPath $build)) {
    $stamp = Get-Date -Format 'yyyy-MM-dd_HHmmss'
    $archiveRoot = Join-Path (Split-Path $root -Parent) 'da eliminare\BreathClick\build_archivio'
    $archive = Join-Path $archiveRoot "$stamp\vecchie_build"
    New-Item -ItemType Directory -Force -Path $archive | Out-Null
    $dst = Join-Path $archive 'build'
    $i = 1
    while (Test-Path -LiteralPath $dst) { $dst = Join-Path $archive "build__$i"; $i++ }
    $resolvedBuild = (Resolve-Path -LiteralPath $build).Path
    $resolvedArchive = [IO.Path]::GetFullPath($dst)
    if ($resolvedBuild -ne (Join-Path $root 'build') -or
        -not $resolvedArchive.StartsWith(([IO.Path]::GetFullPath($archiveRoot) + '\'), [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Percorso di archiviazione build non valido'
    }
    Move-Item -LiteralPath $build -Destination $dst
    @(
        'Archivio build creata da build.ps1 -Clean.',
        "Percorso originale: $build",
        "Nuovo percorso: $dst",
        'Ripristino: spostare la cartella al percorso originale.',
        'Nessun file cancellato.'
    ) | Set-Content -LiteralPath (Join-Path $dst '_RIPRISTINO.txt') -Encoding UTF8
    Write-Host "Build precedente archiviata in $dst" -ForegroundColor Yellow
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

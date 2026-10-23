# ============================================================================
#  verify_release.ps1 — verifica la distribuzione, non solo il build tree.
#
#  Uso:
#    powershell -File scripts\verify_release.ps1 -ZipPath dist\...zip
#    powershell -File scripts\verify_release.ps1 -ZipPath ... -StaticOnly
#
#  Controlla:
#   - file obbligatori nel pacchetto, incluso libmp3lame.dll;
#   - dipendenze PE degli eseguibili e delle DLL distribuite;
#   - che l'encoder MP3 NON sia un'importazione obbligatoria della GUI;
#   - avvio della GUI estratta con e senza libmp3lame.dll;
#   - selftest della CLI distribuita.
# ============================================================================
param(
    [Parameter(Mandatory = $true)]
    [string]$ZipPath,
    [switch]$StaticOnly,
    [switch]$KeepTemp
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$zip = if ([System.IO.Path]::IsPathRooted($ZipPath)) {
    [System.IO.Path]::GetFullPath($ZipPath)
} else {
    [System.IO.Path]::GetFullPath((Join-Path $root $ZipPath))
}
if (-not (Test-Path -LiteralPath $zip)) { throw "ZIP non trovato: $zip" }

$work = Join-Path $env:TEMP ("bc_release_verify_" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $work | Out-Null
$extract = Join-Path $work 'package'
Expand-Archive -LiteralPath $zip -DestinationPath $extract

$required = @(
    'bc_studio.exe',
    'bc_studio_cli.exe',
    'libmp3lame.dll',
    'onnxruntime.dll',
    'msvcp140.dll',
    'vcruntime140.dll',
    'vcruntime140_1.dll',
    'THIRD_PARTY_NOTICES.md',
    'LICENSES\LGPL-2.0.txt',
    'LICENSES\LAME-SOURCE-OFFER.txt',
    'LICENSES\dr_libs-Unlicense-MIT-0.txt',
    'models\generale\respiro-en-dinamico.onnx'
)
foreach ($relative in $required) {
    $path = Join-Path $extract $relative
    if (-not (Test-Path -LiteralPath $path)) {
        throw "File obbligatorio assente nel pacchetto: $relative"
    }
}

$dumpbin = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
if ($dumpbin) { $dumpbin = $dumpbin.Source }
if (-not $dumpbin) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($install) {
            $tools = Get-ChildItem (Join-Path $install 'VC\Tools\MSVC') -Directory |
                Sort-Object Name -Descending | Select-Object -First 1
            if ($tools) {
                $candidate = Join-Path $tools.FullName 'bin\Hostx64\x64\dumpbin.exe'
                if (Test-Path -LiteralPath $candidate) { $dumpbin = $candidate }
            }
        }
    }
}
if (-not $dumpbin) { throw 'dumpbin.exe non trovato: impossibile verificare le dipendenze PE' }

$systemDlls = @{}
foreach ($dir in @($env:SystemRoot, (Join-Path $env:SystemRoot 'System32'))) {
    if ($dir -and (Test-Path -LiteralPath $dir)) {
        Get-ChildItem $dir -Filter '*.dll' -ErrorAction SilentlyContinue |
            ForEach-Object { $systemDlls[$_.Name.ToLowerInvariant()] = $true }
    }
}
$systemNames = @(
    'comctl32.dll', 'comdlg32.dll', 'winmm.dll', 'bcrypt.dll', 'shell32.dll',
    'ole32.dll', 'kernel32.dll', 'user32.dll', 'gdi32.dll', 'advapi32.dll',
    'msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll', 'msvcp140_atomic_wait.dll',
    'msvcp140_codecvt_ids.dll', 'vccorlib140.dll', 'concrt140.dll',
    'vcruntime140.dll', 'vcruntime140_1.dll', 'vcruntime140_threads.dll'
)

$peFiles = @(Get-ChildItem $extract -Filter '*.exe') + @(Get-ChildItem $extract -Filter '*.dll')
$allDeps = @{}
foreach ($file in $peFiles) {
    $output = & $dumpbin /dependents $file.FullName 2>&1 | Out-String
    $section = $false
    foreach ($line in ($output -split "`r?`n")) {
        if ($line -match 'Image has the following dependencies') { $section = $true; continue }
        if (-not $section) { continue }
        if ($line -match '^\s+([A-Za-z0-9._-]+\.dll)\s*$') {
            $dep = $Matches[1]
            $key = $dep.ToLowerInvariant()
            if (-not $allDeps.ContainsKey($key)) { $allDeps[$key] = @() }
            $allDeps[$key] += $file.Name
        } elseif ($line -match '^\s*Summary') { break }
    }
}

# L'encoder MP3 deve essere opzionale: nessun EXE deve importarlo all'avvio.
foreach ($exe in @(Get-ChildItem $extract -Filter '*.exe')) {
    $output = & $dumpbin /dependents $exe.FullName 2>&1 | Out-String
    if ($output -match '(?im)^\s+libmp3lame\.dll\s*$') {
        throw "Importazione obbligatoria di libmp3lame.dll in $($exe.Name): il codec non e' opzionale"
    }
}

# Ogni dipendenza non di sistema deve essere nel pacchetto o in Windows.
foreach ($dep in $allDeps.Keys) {
    if ($systemNames -contains $dep -or $systemDlls.ContainsKey($dep) -or $dep -like 'api-ms-win-*') { continue }
    if (-not (Test-Path -LiteralPath (Join-Path $extract $dep))) {
        throw "Dipendenza non risolta nel pacchetto: $dep (richiesta da $($allDeps[$dep] -join ', '))"
    }
}
# La CLI deve partire dalla cartella estratta, senza PATH di sviluppo.
$cli = Join-Path $extract 'bc_studio_cli.exe'
$cliProcess = Start-Process -FilePath $cli -ArgumentList 'selftest' -WorkingDirectory $extract -PassThru -Wait
if ($cliProcess.ExitCode -ne 0) { throw "bc_studio_cli selftest fallito (exit $($cliProcess.ExitCode))" }

if (-not $StaticOnly) {
    # Avvio GUI con il codec presente.
    $gui = Join-Path $extract 'bc_studio.exe'
    $guiProcess = Start-Process -FilePath $gui -WorkingDirectory $extract -PassThru
    Start-Sleep -Seconds 3
    $guiProcess.Refresh()
    if ($guiProcess.HasExited) { throw "GUI terminata subito (exit $($guiProcess.ExitCode))" }
    if ($guiProcess.MainWindowHandle -eq 0) { throw 'GUI avviata ma senza finestra principale' }
    Stop-Process -Id $guiProcess.Id -Force

    # Avvio GUI senza encoder: deve restare avviabile; l'errore MP3 e' solo
    # un messaggio al momento dell'esportazione.
    $noDll = Join-Path $work 'package_without_mp3lame'
    Copy-Item -LiteralPath $extract -Destination $noDll -Recurse
    Remove-Item -LiteralPath (Join-Path $noDll 'libmp3lame.dll') -Force
    $guiNo = Start-Process -FilePath (Join-Path $noDll 'bc_studio.exe') -WorkingDirectory $noDll -PassThru
    Start-Sleep -Seconds 3
    $guiNo.Refresh()
    if ($guiNo.HasExited) { throw "GUI terminata senza libmp3lame.dll: il codec non e opzionale" }
    if ($guiNo.MainWindowHandle -eq 0) { throw 'GUI senza libmp3lame.dll senza finestra principale' }
    Stop-Process -Id $guiNo.Id -Force
}

$files = Get-ChildItem $extract -Recurse -File
Write-Host ("RELEASE VERIFY OK: {0} file, {1} dipendenze PE controllate" -f $files.Count, $allDeps.Count)
Write-Host ("ZIP: {0}" -f $zip)
if (-not $KeepTemp) { Remove-Item -LiteralPath $work -Recurse -Force }

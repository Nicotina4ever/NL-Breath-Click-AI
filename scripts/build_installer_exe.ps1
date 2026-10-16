# ============================================================================
#  build_installer_exe.ps1 - Costruisce BreathClick-Setup-3.0.0.exe
#
#  Prende lo ZIP prodotto da package_release.ps1, lo incorpora come risorsa in
#  un piccolo eseguibile scritto in C#, e produce un installer .exe unico: un
#  doppio clic e non serve altro.
#
#  Il compilatore C# usato e' quello incluso in Windows, quindi non serve
#  installare nulla.
#
#  Uso:
#     .\scripts\build_installer_exe.ps1
# ============================================================================
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

# ------------------------------------------------------------------ versione
$cmakeLists = Get-Content -LiteralPath (Join-Path $root 'CMakeLists.txt') -Raw
if ($cmakeLists -notmatch 'project\s*\(\s*\w+\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
    throw "Versione non trovata in CMakeLists.txt"
}
$version = $Matches[1]

$zipName = "BreathClick-$version-win64.zip"
$zipPath = Join-Path $root "build\package\$zipName"
$outputName = "BreathClick-Setup-$version.exe"
$outputPath = Join-Path $root "build\package\$outputName"

$sourceFile = Join-Path $root 'installer\bootstrap\Program.cs'

Write-Host "BreathClick $version - costruzione dell'installer .exe" -ForegroundColor Cyan
Write-Host ""

# ------------------------------------------------------------- controlli
if (-not (Test-Path -LiteralPath $zipPath)) {
    throw "Pacchetto non trovato: $zipPath`nEseguire prima: .\build.ps1 -Package"
}
if (-not (Test-Path -LiteralPath $sourceFile)) {
    throw "Sorgente non trovato: $sourceFile"
}

$zipInfo = Get-Item -LiteralPath $zipPath
Write-Host "  Pacchetto : $zipName ($([math]::Round($zipInfo.Length/1MB,1)) MB)"

# Il compilatore C# incluso in Windows: nessuna installazione richiesta.
$cscCandidates = @(
    "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe",
    "$env:WINDIR\Microsoft.NET\Framework\v4.0.30319\csc.exe"
)
$csc = $null
foreach ($candidate in $cscCandidates) {
    if (Test-Path -LiteralPath $candidate) { $csc = $candidate; break }
}
if (-not $csc) {
    throw "Compilatore C# non trovato. Serve .NET Framework 4 (presente in Windows 10/11)."
}
Write-Host "  Compilatore: $csc"

# ------------------------------------------------------------- compilazione
Write-Host ""
Write-Host "  Compilazione..." -ForegroundColor Cyan

# /target:winexe  nessuna finestra di console separata oltre a quella del programma
# /resource       incorpora lo ZIP: il nome logico deve combaciare con quello
#                 che Program.cs cerca con GetManifestResourceStream

# /win32icon     l'icona dell'installer, la stessa dell'applicazione
$iconPath = Join-Path $root 'assets\breathclick.ico'

$arguments = @(
    '/nologo',
    '/target:exe',
    '/platform:anycpu',
    '/optimize+',
    "/out:$outputPath",
    "/resource:$zipPath,Payload.zip",
    "/win32icon:$iconPath",
    $sourceFile
)

& $csc @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Compilazione non riuscita (codice $LASTEXITCODE)"
}

if (-not (Test-Path -LiteralPath $outputPath)) {
    throw "L'eseguibile non e' stato prodotto"
}

# ------------------------------------------------------------- verifica
$exeInfo = Get-Item -LiteralPath $outputPath
$hash = (Get-FileHash -LiteralPath $outputPath -Algorithm SHA256).Hash

# Controllo che la risorsa sia davvero dentro: un .exe senza payload
# sembrerebbe a posto e fallirebbe solo al momento dell'uso.
$containsPayload = $exeInfo.Length -gt $zipInfo.Length
if (-not $containsPayload) {
    throw "L'eseguibile ($([math]::Round($exeInfo.Length/1MB,1)) MB) e' piu' piccolo del pacchetto: la risorsa non e' stata incorporata."
}

Write-Host ""
Write-Host "  Installer creato." -ForegroundColor Green
Write-Host ""
Write-Host "  File      : $outputPath"
Write-Host "  Dimensione: $([math]::Round($exeInfo.Length/1MB,1)) MB"
Write-Host "  SHA-256   : $hash"
Write-Host ""
Write-Host "  Un doppio clic installa tutto. Accetta gli stessi argomenti di"
Write-Host "  install.ps1, per esempio:"
Write-Host "     $outputName -Uninstall"
Write-Host "     $outputName -ReaperOnly"
Write-Host ""

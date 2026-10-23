# BreathClick Studio release package.
# Creates the current ZIP in dist/ and moves a previous ZIP to _backup/releases.
# Never deletes sources, models, WAV files or the previous ZIP.
[CmdletBinding()]
param(
    [string]$Version = '0.2.1-beta',
    [string]$RuntimeDirectory = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\bin\Release'
$stage = Join-Path $root "build\package_studio_$Version"
$zip = Join-Path $root "dist\BreathClickStudio_$Version.zip"
$backupRoot = Join-Path (Split-Path $root -Parent) '_backup'

$required = @(
    (Join-Path $build 'bc_studio.exe'),
    (Join-Path $build 'bc_studio_cli.exe'),
    (Join-Path $build 'libmp3lame.dll'),
    (Join-Path $root 'third_party\onnxruntime\onnxruntime.dll'),
    (Join-Path $root 'models\generale\respiro-en-dinamico.onnx'),
    (Join-Path $root 'models\generale\respiro-en-dinamico.onnx.data'),
    (Join-Path $root 'models\generale\manifest_respiro-en.json'),
    (Join-Path $root 'models\generale\ATTRIBUZIONE.txt'),
    (Join-Path $root 'packaging\README.md'),
    (Join-Path $root 'packaging\GUIDA_STUDIO.md'),
    (Join-Path $root 'packaging\LEGGIMI_AVVIO.txt'),
    (Join-Path $root 'packaging\BETA_TEST_PROTOCOL.md'),
    (Join-Path $root 'docs\RELEASE_0.2.1-beta.md'),
    (Join-Path $root 'THIRD_PARTY_NOTICES.md'),
    (Join-Path $root 'LICENSES\ONNX-Runtime-MIT.txt'),
    (Join-Path $root 'LICENSES\Respiro-en-MIT.txt'),
    (Join-Path $root 'LICENSES\kissfft-BSD-3-Clause.txt'),
    (Join-Path $root 'LICENSES\Microsoft-VC-Runtime.txt')
)
foreach ($path in $required) {
    if (-not (Test-Path -LiteralPath $path)) { throw "File richiesto mancante: $path" }
}

if (Test-Path -LiteralPath $stage) {
    $oldStage = Join-Path $backupRoot "staging\package_studio_$Version`_$(Get-Date -Format 'yyyyMMdd_HHmmss')"
    New-Item -ItemType Directory -Force -Path (Split-Path $oldStage -Parent) | Out-Null
    Move-Item -LiteralPath $stage -Destination $oldStage
}
New-Item -ItemType Directory -Force -Path $stage | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'models\generale') | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'LICENSES') | Out-Null

Copy-Item (Join-Path $build 'bc_studio.exe') $stage
Copy-Item (Join-Path $build 'bc_studio_cli.exe') $stage
Copy-Item (Join-Path $build 'libmp3lame.dll') $stage
Copy-Item (Join-Path $root 'third_party\onnxruntime\onnxruntime.dll') $stage
foreach ($name in @('respiro-en-dinamico.onnx', 'respiro-en-dinamico.onnx.data',
                    'manifest_respiro-en.json', 'ATTRIBUZIONE.txt')) {
    Copy-Item (Join-Path $root "models\generale\$name") (Join-Path $stage 'models\generale')
}

Copy-Item (Join-Path $root 'packaging\README.md') (Join-Path $stage 'README.md') -Force
Copy-Item (Join-Path $root 'packaging\GUIDA_STUDIO.md') (Join-Path $stage 'GUIDA_STUDIO.md') -Force
Copy-Item (Join-Path $root 'packaging\LEGGIMI_AVVIO.txt') (Join-Path $stage 'LEGGIMI_AVVIO.txt') -Force
Copy-Item (Join-Path $root 'packaging\BETA_TEST_PROTOCOL.md') (Join-Path $stage 'BETA_TEST_PROTOCOL.md') -Force
Copy-Item (Join-Path $root 'docs\RELEASE_0.2.1-beta.md') (Join-Path $stage 'CHANGELOG.md') -Force
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.md') $stage -Force
Copy-Item (Join-Path $root 'LICENSES\*') (Join-Path $stage 'LICENSES') -Recurse -Force
"BreathClick Studio $Version (selezione/Undo, anteprima, apprendimento, WAV+MP3+FLAC, LAME MP3 export)" | Set-Content (Join-Path $stage 'VERSION.txt') -Encoding UTF8

# Microsoft VC++ runtime: copy from the installed redistributable.
$runtimeCandidates = @()
if ($RuntimeDirectory) { $runtimeCandidates += $RuntimeDirectory }
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path $vswhere) {
    $vs = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath) | Select-Object -First 1
    if ($vs) {
        $redist = Join-Path $vs 'VC\Redist\MSVC'
        if (Test-Path $redist) {
            $runtimeCandidates += Get-ChildItem $redist -Directory |
                Sort-Object Name -Descending |
                ForEach-Object { Join-Path $_.FullName 'x64\Microsoft.VC143.CRT' }
        }
    }
}
$runtimeCopied = $false
foreach ($candidate in $runtimeCandidates) {
    if (Test-Path -LiteralPath $candidate) {
        $dlls = Get-ChildItem $candidate -Filter '*.dll'
        if ($dlls.Count -gt 0) {
            $dlls | Copy-Item -Destination $stage -Force
            $runtimeCopied = $true
            break
        }
    }
}
if (-not $runtimeCopied) {
    throw 'Runtime VC++ non trovato. Usare -RuntimeDirectory con la cartella Microsoft.VC143.CRT.'
}

# Move the previous ZIP outside the repository without deleting it.
if (Test-Path -LiteralPath $zip) {
    $releaseArchive = Join-Path $backupRoot 'releases'
    New-Item -ItemType Directory -Force -Path $releaseArchive | Out-Null
    $dest = Join-Path $releaseArchive (Split-Path $zip -Leaf)
    $i = 1
    while (Test-Path -LiteralPath $dest) {
        $dest = Join-Path $releaseArchive ("$([System.IO.Path]::GetFileNameWithoutExtension($zip))__$i.zip")
        $i++
    }
    Move-Item -LiteralPath $zip -Destination $dest
    Write-Host "ZIP precedente spostato in: $dest"
}
if (-not (Test-Path -LiteralPath (Join-Path $root 'dist'))) {
    New-Item -ItemType Directory -Force -Path (Join-Path $root 'dist') | Out-Null
}
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $(Split-Path $zip -Leaf)" | Set-Content (Join-Path $root 'dist\SHA256SUMS.txt') -Encoding ASCII
@"
BreathClick Studio $Version
Release candidate per Windows x64.

ZIP: $(Split-Path $zip -Leaf)
SHA-256: $hash

Contenuto: applicazione GUI, CLI, libmp3lame.dll (encoder MP3 opzionale),
runtime ONNX/VC++, modello Respiro-en, README, guida, protocollo beta e licenze.
Importazione WAV/MP3/FLAC; esportazione WAV o MP3 (Stesso formato/WAV/MP3).
Nessuna dipendenza da Python, REAPER, build/ o dal workspace di sviluppo.
"@ | Set-Content (Join-Path $root 'dist\README_RELEASE.txt') -Encoding UTF8
Write-Host "Pacchetto: $zip"
Write-Host "SHA-256:  $hash"

# Verifica statica della distribuzione: file obbligatori e dipendenze PE.
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'scripts\verify_release.ps1') -ZipPath $zip -StaticOnly

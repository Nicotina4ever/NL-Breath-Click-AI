# Package BreathClick Studio Release.
# Crea solo il pacchetto corrente in dist/ e archivia l'eventuale ZIP
# precedente fuori dal repository. Non tocca sorgenti, modelli o WAV.
[CmdletBinding()]
param(
    [string]$Version = '2026-10-21',
    [string]$RuntimeDirectory = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\bin\Release'
$stage = Join-Path $root "build\package_studio_$Version"
$zip = Join-Path $root "dist\BreathClickStudio_$Version.zip"

foreach ($required in @(
    (Join-Path $build 'bc_studio.exe'),
    (Join-Path $build 'bc_studio_cli.exe'),
    (Join-Path $root 'models\generale\respiro-en-dinamico.onnx'),
    (Join-Path $root 'models\generale\respiro-en-dinamico.onnx.data')
)) {
    if (-not (Test-Path -LiteralPath $required)) { throw "File richiesto mancante: $required" }
}

if (Test-Path -LiteralPath $stage) {
    $oldStage = "$stage`_$(Get-Date -Format 'yyyyMMdd_HHmmss')"
    Move-Item -LiteralPath $stage -Destination $oldStage
}
New-Item -ItemType Directory -Force -Path $stage | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'models\generale') | Out-Null

Copy-Item (Join-Path $build 'bc_studio.exe') $stage
Copy-Item (Join-Path $build 'bc_studio_cli.exe') $stage
Copy-Item (Join-Path $root 'third_party\onnxruntime\onnxruntime.dll') $stage
foreach ($name in @('respiro-en-dinamico.onnx','respiro-en-dinamico.onnx.data',
                    'manifest_respiro-en.json','ATTRIBUZIONE.txt','LEGGIMI_respiro-en.md')) {
    Copy-Item (Join-Path $root "models\generale\$name") (Join-Path $stage 'models\generale')
}

Copy-Item (Join-Path $root 'README.md') $stage -Force
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.md') $stage -Force

# Runtime VC++: cerca il redistributable MSVC installato.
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
    Write-Warning 'Runtime VC++ non trovato: il pacchetto richiede il redistributable installato. Usare -RuntimeDirectory per includerlo.'
}

Copy-Item (Join-Path $root 'LEGGIMI_AVVIO.txt') $stage -ErrorAction SilentlyContinue
foreach ($doc in @('BREATHCLICK_STUDIO_GUIDA.md','STUDIO_TEST_REPORT_2026-10-21.md',
                   'WAV_COMPLIANCE_2026-10-21.md','WAV_COMPLIANCE_2026-10-21.json',
                   'FUSION_REPORT_2026-10-21.md','FUSION_REPORT_2026-10-21.json',
                   'TRANSITION_REPORT_2026-10-21.md','TRANSITION_REPORT_2026-10-21.json')) {
    $src = Join-Path $root "docs\$doc"
    if (Test-Path -LiteralPath $src) { Copy-Item $src $stage }
}
$current = Get-Content (Join-Path $root 'STATO_PROGETTO.md') -Raw
@"
BreathClick Studio $Version

Avvio: bc_studio.exe
CLI:    bc_studio_cli.exe selftest

La release e' standalone e non dipende da build/, AI_Fiati/ o REAPER.
Il WAV originale non viene mai modificato.

Stato del progetto:
$current
"@ | Set-Content (Join-Path $stage 'LEGGIMI_AVVIO.txt') -Encoding UTF8

# Archivia il pacchetto precedente senza cancellarlo.
if (Test-Path -LiteralPath $zip) {
    $archive = Join-Path 'K:\AI\Auto_Editing\da eliminare\BreathClick' `
        "$(Get-Date -Format 'yyyy-MM-dd_HHmmss')\vecchi_dist"
    New-Item -ItemType Directory -Force -Path $archive | Out-Null
    $dest = Join-Path $archive (Split-Path $zip -Leaf)
    $i = 1
    while (Test-Path -LiteralPath $dest) {
        $dest = Join-Path $archive ("$([System.IO.Path]::GetFileNameWithoutExtension($zip))__$i.zip")
        $i++
    }
    Move-Item -LiteralPath $zip -Destination $dest
    Write-Host "ZIP precedente archiviato in $dest"
}
if (-not (Test-Path -LiteralPath (Join-Path $root 'dist'))) {
    New-Item -ItemType Directory -Force -Path (Join-Path $root 'dist') | Out-Null
}
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $(Split-Path $zip -Leaf)" | Set-Content (Join-Path $root 'dist\SHA256SUMS.txt') -Encoding ASCII
Write-Host "Pacchetto: $zip"
Write-Host "SHA-256:  $hash"

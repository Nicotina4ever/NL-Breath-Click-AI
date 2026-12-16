# SPDX-License-Identifier: MPL-2.0
# Interactive entry: reuse one existing portable and one profile; never deploy to REAPER AppData.
[CmdletBinding()]
param([switch]$Visible,[switch]$Development)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'tests\portable_host.ps1')
$repo=Split-Path -Parent $PSScriptRoot
$sandbox=Join-Path $repo 'build\reaper_sandbox'
$portable=Join-Path $sandbox 'portable'
$exe=Join-Path $portable 'reaper.exe'
$pointer=Join-Path $sandbox 'preview.json'
if(-not(Test-Path -LiteralPath $exe) -or (-not $Development -and -not(Test-Path -LiteralPath $pointer))) { throw 'Ambiente di prova non preparato: consultare STATO_PROGETTO.md e docs/TESTING.md' }
$gate=New-Object Threading.Mutex($false,'Local\BreathClickReaperSandbox')
if(-not $gate.WaitOne(0)) {$gate.Dispose();throw 'Un collaudo usa la portable: attendere la conclusione'}
try {
    foreach($entry in (Get-Content -LiteralPath (Join-Path $portable 'runtime_manifest.json') -Raw -Encoding UTF8|ConvertFrom-Json)) {
        $runtimePath=[IO.Path]::GetFullPath([string]$entry.Path)
        if(-not $runtimePath.StartsWith($portable+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Manifest runtime esterno alla portable'}
        if((Get-FileHash -LiteralPath $runtimePath -Algorithm SHA256).Hash -ne $entry.Hash) {throw ('Runtime portable modificato: '+$runtimePath)}
    }
    $bootstrap=Join-Path $PSScriptRoot 'preview_bootstrap.lua'
    if($Development) {
        $demo=Join-Path $sandbox 'experimental'
        New-Item -ItemType Directory -Path $demo -Force|Out-Null
        $fixture=Join-Path $demo 'fixture.wav'
        if(-not(Test-Path -LiteralPath $fixture)) {
            & (Join-Path $repo 'build/bin/Release/bc_cli.exe') gen-test $fixture --quiet
            if($LASTEXITCODE -ne 0){throw 'Generazione demo sintetica fallita'}
        }
        $project=Join-Path $demo 'Breath and Mouth RC3.rpp'
        $bootstrap=Join-Path $demo 'open.lua'
        $luaDirectory=$demo.Replace('\','/').Replace("'","\'")
        $luaEntry=(Join-Path $PSScriptRoot 'preview_bootstrap.lua').Replace('\','/').Replace("'","\'")
        $code="BCS_PREVIEW_DEVELOPMENT=true; BCS_PREVIEW_DIRECTORY='$luaDirectory'; dofile('$luaEntry')"
        [IO.File]::WriteAllText($bootstrap,$code,[Text.UTF8Encoding]::new($false))
    } else {
        $info=Get-Content -LiteralPath $pointer -Raw -Encoding UTF8|ConvertFrom-Json
        $project=[IO.Path]::GetFullPath($info.project)
        if(-not $project.StartsWith($sandbox+'\',[StringComparison]::OrdinalIgnoreCase) -or -not(Test-Path -LiteralPath $project)) { throw 'Il progetto di prova non e disponibile' }
    }
    Add-Type @'
using System;using System.Text;using System.Runtime.InteropServices;
public class BcsPreviewWindow {
 public delegate bool E(IntPtr h,IntPtr l);
 [DllImport("user32.dll")]public static extern bool EnumWindows(E e,IntPtr l);
 [DllImport("user32.dll")]public static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern int GetClassName(IntPtr h,StringBuilder b,int n);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern int GetWindowText(IntPtr h,StringBuilder b,int n);
 [DllImport("user32.dll")]public static extern bool ShowWindow(IntPtr h,int c);
 [DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr h);
 public static void ShowOwned(int process){EnumWindows((h,l)=>{uint p;GetWindowThreadProcessId(h,out p);if(p==process){var b=new StringBuilder(256);GetClassName(h,b,256);if(b.ToString()=="REAPERwnd"){ShowWindow(h,9);SetForegroundWindow(h);}}return true;},IntPtr.Zero);}
 public static bool ShowDevelopment(int process,bool visible){bool found=false;EnumWindows((h,l)=>{uint p;GetWindowThreadProcessId(h,out p);if(p==process){var b=new StringBuilder(256);GetWindowText(h,b,256);if(b.ToString()=="NL Breath Click Studio - RC3 sperimentale"){found=true;if(visible){ShowWindow(h,9);SetForegroundWindow(h);}}}return true;},IntPtr.Zero);return found;}
}
'@
    $running=@(Get-Process reaper -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe})
    if($running.Count -gt 1){throw 'Piu istanze della portable: nessun avvio effettuato'}
    if($Development -and $running.Count -eq 1 -and [BcsPreviewWindow]::ShowDevelopment($running[0].Id,$Visible.IsPresent)) {
        Write-Host 'RC3 sperimentale gia aperta nella singola portable.';return
    }
    if($running.Count -and -not $Development) {
        if($Visible){[BcsPreviewWindow]::ShowOwned($running[0].Id)}
        Write-Host ('Portable di prova gia aperta, PID '+$running[0].Id+'. Nessuna seconda istanza creata.')
        return
    }
    $env:APPDATA=Join-Path $portable 'appdata'; $env:LOCALAPPDATA=Join-Path $portable 'localappdata'
    $env:CommonProgramFiles=Join-Path $portable 'empty_common'
    $env:CommonProgramW6432=$env:CommonProgramFiles
    ${env:CommonProgramFiles(x86)}=$env:CommonProgramFiles
    New-Item -ItemType Directory -Path (Join-Path $env:CommonProgramFiles 'VST3') -Force|Out-Null
    $env:TEMP=Join-Path $portable 'temp';$env:TMP=$env:TEMP
    New-Item -ItemType Directory -Path $env:TEMP -Force|Out-Null
    $hostBootstrap=New-BcsHostBootstrap $sandbox
    $arguments='-newinst -nosplash -cfgfile "'+(Join-Path $portable 'reaper.ini')+'"'
    if(-not $Development){$arguments+=' "'+$project+'"'}
    $arguments+=' "'+$hostBootstrap+'"'
    $style=if($Visible){'Normal'}else{'Hidden'}
    $child=if($running.Count){$running[0]}else{Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -WindowStyle $style}
    Wait-BcsPortableHost -OwnedProcessId $child.Id -Report (Join-Path $sandbox 'initialization_preview.json')
    Send-BcsHostScript -OwnedProcessId $child.Id -Sandbox $sandbox -Script $bootstrap
    if($Development) {
        $readyClock=[Diagnostics.Stopwatch]::StartNew();$stableSince=-1.0
        while($readyClock.Elapsed.TotalSeconds -lt 15) {
            if([BcsPreviewWindow]::ShowDevelopment($child.Id,$false)) {
                if($stableSince -lt 0){$stableSince=$readyClock.Elapsed.TotalSeconds}
                if($readyClock.Elapsed.TotalSeconds-$stableSince -ge .5){break}
            } else {$stableSince=-1.0}
            Start-Sleep -Milliseconds 100
        }
        if($stableSince -lt 0 -or $readyClock.Elapsed.TotalSeconds-$stableSince -lt .5){throw 'Initialization: experimental panel did not become usable; see the owned REAPER window'}
        if($Visible){[void][BcsPreviewWindow]::ShowDevelopment($child.Id,$true)}
    }
    $ownerId=if($running.Count){$running[0].Id}else{$child.Id}
    $processFile=if($Development){'preview_rc3_process.json'}else{'preview_process.json'}
    [ordered]@{pid=$ownerId;project=$project;resource=$portable;development=$Development.IsPresent;started=(Get-Date -Format o)} |
        ConvertTo-Json | Set-Content -LiteralPath (Join-Path $sandbox $processFile) -Encoding UTF8
    Write-Host ('REAPER preview, PID '+$ownerId+'. Resource: '+$portable)
    Write-Host 'Pannello: NL Breath Click Studio. Progetto e media sono copie sintetiche sacrificabili.'
} finally {$gate.ReleaseMutex();$gate.Dispose()}

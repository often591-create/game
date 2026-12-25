#Requires -Version 7.4
<#
Run only against an already connected 1440x720 Android emulator.
  .\Tests\Smoke.ps1 -Serial 127.0.0.1:5695 -ServerPort 5047
  .\Tests\Smoke.ps1 -Serial emulator-5554
Reinstalls the preview in place, runs a duel and takes one in-game photo.
Use -Scenic for bridge/lighting travel, two more captures and an album restart check.
Add -Stages for all three time trials, pause, replay and restoration (includes -Scenic).
Add -Benchmark to measure 60 seconds, export a CSV and recompute all frame metrics.
Add -Album to visit all eight stops, photograph four times of day at each,
and verify 32 published PNGs. This fills the selected test emulator's album.
Every run keeps its own captures in Preview/build/smoke. No data is cleared.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9][A-Za-z0-9_.:-]*$')][string]$Serial,
    [ValidateRange(1,65535)][int]$ServerPort = 5037,
    [switch]$Scenic,
    [switch]$Stages,
    [switch]$Benchmark,
    [switch]$Album
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$preview = Join-Path (Split-Path -Parent $PSScriptRoot) 'Preview'
$apk = (Resolve-Path -LiteralPath (Join-Path $preview 'NeonDrive.apk')).Path
$sdk = $env:ANDROID_HOME ?? $env:ANDROID_SDK_ROOT ?? (Join-Path $HOME 'AppData/Local/Android/Sdk')
$adb = Join-Path $sdk 'platform-tools/adb.exe'
if (!(Test-Path -LiteralPath $adb -PathType Leaf)) {
    $adb = Get-Command adb -CommandType Application -ErrorAction Stop | Select-Object -First 1 -ExpandProperty Source
}
$device = @('-P',"$ServerPort",'-s',$Serial)
function Invoke-NeonAdb {
    & $adb @device @args
    if ($LASTEXITCODE -ne 0) { throw "adb $args failed on $Serial (exit $LASTEXITCODE)" }
}

if ((Invoke-NeonAdb shell getprop ro.kernel.qemu) -ne '1') {
    throw "Refusing to run on $Serial. The selected target is not a confirmed emulator."
}
$folder = Join-Path $preview ('build/smoke/' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$null = New-Item -ItemType Directory -Path $folder -Force
Write-Host "Saving captures to $folder"

function Assert-NeonPng([string]$Path, [switch]$Screen) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 45 -or
        [Convert]::ToHexString($bytes,0,16) -ne '89504E470D0A1A0A0000000D49484452' -or
        [Convert]::ToHexString($bytes,$bytes.Length-12,12) -ne '0000000049454E44AE426082') {
        throw "Missing or damaged PNG at $Path"
    }
    $w = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,16))
    $h = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,20))
    if ($Screen -and ($w -ne 1440 -or $h -ne 720)) {
        throw "Expected a 1440x720 landscape capture, got ${w}x${h}. Stopping before further input."
    }
}
function Save-NeonScreen([string]$Name) {
    $path = Join-Path $folder "$Name.png"
    # Direct native redirection preserves PNG bytes in PowerShell 7.4+.
    & $adb @device exec-out screencap -p > $path
    if ($LASTEXITCODE -ne 0) { throw "Screen capture failed on $Serial" }
    Assert-NeonPng $path -Screen
}
function Invoke-NeonTap([int]$X,[int]$Y,[int]$WaitMs=400) {
    Invoke-NeonAdb shell input tap $X $Y
    Start-Sleep -Milliseconds $WaitMs
}
function Get-NeonPhotos {
    Invoke-NeonAdb shell 'if [ -d /sdcard/Pictures/NeonDrive ]; then ls -1 /sdcard/Pictures/NeonDrive; fi' |
        Where-Object { $_ -cmatch '^NeonDrive_[0-9]+\.png$' }
}

Invoke-NeonAdb install --no-incremental -r $apk
$start = Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
if (!($start -match 'Status:\s+ok')) { throw "App launch failed. $start" }
Start-Sleep -Milliseconds 2300
Save-NeonScreen '00-start'
$appPid = Invoke-NeonAdb shell pidof -s tw.neondrive
if ($appPid -notmatch '^[1-9][0-9]*$') { throw 'No running NeonDrive process.' }

function Wait-NeonEvent([string]$Pattern,[int]$Timeout=5) {
    $wait = [Diagnostics.Stopwatch]::StartNew()
    do {
        $lines = Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E
        if ($lines -match 'FATAL EXCEPTION') { throw 'Android crashed during UI verification.' }
        if ($lines -match $Pattern) { return $true }
        Start-Sleep -Milliseconds 200
    } while ($wait.Elapsed.TotalSeconds -lt $Timeout)
    return $false
}

# Avoid sending the next tap to the pause menu on a slow first launch.
Invoke-NeonTap 1040 365
if (!(Wait-NeonEvent 'Garage ID=\d+ preview=1' 3)) {
    Invoke-NeonTap 1040 365
    if (!(Wait-NeonEvent 'Garage ID=\d+ preview=1')) { throw 'Garage did not open.' }
}
Invoke-NeonTap 110 590
Invoke-NeonTap 970 630
if (!(Wait-NeonEvent 'Garage ID=14 preview=1')) { throw 'GT3 RS not selected.' }
Save-NeonScreen '01-garage'
Invoke-NeonTap 1315 74 900
Invoke-NeonTap 1360 63 550
Invoke-NeonTap 1028 505
Invoke-NeonTap 715 284 600
Save-NeonScreen '02-duel'
Invoke-NeonTap 1080 213 3230
Invoke-NeonAdb shell input swipe 1302 600 1302 600 12350
# The simulator limits a single step after a long frame. Keep driving to
# the actual line under load, without weakening any result assertions.
if (!(Wait-NeonEvent '400m result' 1)) {
    Invoke-NeonAdb shell input swipe 1302 600 1302 600 4700
}
Save-NeonScreen '03-result'

$log = Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E
$log | Set-Content -LiteralPath (Join-Path $folder 'duel.log') -Encoding utf8
$reaction = $log -match 'Duel reaction [0-9.]+ s, jumped=0 opponent 13\b'
$result = $log -match '400m result car=14 0-100 3\.200 s, 400m [0-9.]+ s @ [0-9.]+ km/h'
if (!$reaction -or !$result -or ($log -match 'FATAL EXCEPTION')) {
    throw 'Expected a clean GT3 RS vs Supra duel and a 3.200 s split. Check duel.log.'
}
$reaction
$result

Invoke-NeonTap 480 530
Invoke-NeonTap 1220 510
Invoke-NeonAdb shell input swipe 320 320 860 374 480
Save-NeonScreen '04-photo-mode'
function Save-NeonPhoto([string]$Name) {
    $before = @(Get-NeonPhotos)
    Invoke-NeonTap 1310 580 720
    $wait = [Diagnostics.Stopwatch]::StartNew()
    do {
        $new = @(Get-NeonPhotos | Where-Object { $_ -notin $before })
        if ($new.Count) { break }
        Start-Sleep -Milliseconds 220
    } while ($wait.Elapsed.TotalSeconds -lt 4)
    if ($new.Count -ne 1) { throw "Expected one new NeonDrive PNG, found $($new.Count)." }
    $photo = Join-Path $folder $(if ($Name) { "$Name.png" } else { $new[0] })
    Invoke-NeonAdb pull "/sdcard/Pictures/NeonDrive/$($new[0])" $photo
    Assert-NeonPng $photo -Screen
}
Save-NeonPhoto
if ($Scenic -or $Stages) {
    Invoke-NeonTap 1336 72
    Invoke-NeonTap 1110 596
    Invoke-NeonTap 891 149
    Save-NeonScreen '05-album'
    Invoke-NeonTap 197 547
    Save-NeonScreen '06-location'
    Invoke-NeonTap 1192 606 1200
    Invoke-NeonTap 547 73 200
    Invoke-NeonTap 305 622 220
    Invoke-NeonAdb shell input swipe 390 331 816 370 490
    Start-Sleep -Milliseconds 350
    Save-NeonScreen '07-bridge'
    Save-NeonPhoto
    Invoke-NeonTap 547 73 250
    Invoke-NeonTap 547 73 250
    Save-NeonScreen '08-mono'
    Save-NeonPhoto
    $events = Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E
    $events | Set-Content -LiteralPath (Join-Path $folder 'album.log') -Encoding utf8
    $captures = @($events -match 'Photo saved stamp=20 collected=')
    if (!($events -match 'Scenic visit=20 reached=20 .* hour 18.00') -or $captures.Count -ne 2 -or
        ($captures[0] -split 'collected=')[-1] -ne ($captures[1] -split 'collected=')[-1]) {
        throw 'Time, stamp or duplicate count mismatch in album.log'
    }
    $captures
    Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
    Start-Sleep -Milliseconds 1750
    Invoke-NeonTap 1110 596
    Invoke-NeonTap 891 149 850
    Save-NeonScreen '09-resume'
    Invoke-NeonTap 197 547 900
    Save-NeonScreen '10-preview'
    Invoke-NeonTap 1323 58
    Invoke-NeonTap 1323 58
    Invoke-NeonTap 1090 280
    Invoke-NeonTap 710 180
    Invoke-NeonTap 730 556 1010
    Save-NeonScreen '11-coast'
    $tourPid = Invoke-NeonAdb shell pidof -s tw.neondrive
    $tour = Invoke-NeonAdb logcat -d --pid $tourPid -s NeonDrive:I AndroidRuntime:E
    $tour | Set-Content -LiteralPath (Join-Path $folder 'coast.log') -Encoding utf8
    if (!($tour -match 'Route built: points=534 theme=1 length=1926') -or ($tour -match 'FATAL EXCEPTION')) {
        throw 'Built-in coastal tour did not load correctly.'
    }
    Write-Host 'PASS  Bridge at sunset, repeated slot, album restart and coastal road'
}
if ($Stages) {
    # Start with an active coastal drive. Each event, including a retry,
    # must put this exact journey back when the driver leaves.
    $appPid = $tourPid
    Invoke-NeonTap 1360 64
    Invoke-NeonTap 1210 280
    Save-NeonScreen '15-stages'
    foreach ($id in 0..2) {
        $course = @('neon','bridge','mountains')[$id]
        $gates = @(6,8,16)[$id]
        Invoke-NeonTap @(257,720,1183)[$id] 366 850
        if (!(Wait-NeonEvent "Stage start id=$id car=14 length=.* gates=$gates")) {
            throw "Could not start course $id."
        }
        Save-NeonScreen "16-$course"
        if ($id -eq 0) {
            # Three taps restore the previous lamp preference. Read mode IDs
            # from the renderer so this also works on a pre-configured AVD.
            $seen = @()
            foreach ($tap in 1..3) {
                Invoke-NeonTap 1315 225 1120
                $last = (Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I | Where-Object { $_ -match 'Headlights mode=' } | Select-Object -Last 1)
                if ($last -notmatch 'Headlights mode=(\d) high=(\d) car=14') { throw 'Missing lamp state.' }
                $mode = [int]$Matches[1]
                if (($mode -eq 1 -and $Matches[2] -ne '0') -or ($mode -eq 2 -and $Matches[2] -ne '1')) {
                    throw 'High beam target does not match manual override.'
                }
                $seen += $mode
                Save-NeonScreen "16-beam-$mode"
            }
            if (($seen | Sort-Object -Unique) -join '' -ne '012') { throw 'Lamp controls did not cycle.' }
            # Steering left on release tests the real Android input mapping.
            Invoke-NeonAdb shell 'input swipe 1302 600 1302 600 3100;input swipe 128 600 128 600 630'
            Save-NeonScreen '17-aligned'
            Invoke-NeonAdb shell 'input swipe 1302 600 1302 600 3800;input tap 1360 60'
            Start-Sleep -Milliseconds 450
            Save-NeonScreen '18-paused'
            Invoke-NeonTap 988 550
            Invoke-NeonAdb shell input swipe 1302 600 1302 600 11200
        } else {
            # Deliberately stay in the right lane to exercise miss penalties.
            $first = @(0,6050,18800)[$id]
            Invoke-NeonAdb shell input swipe 1302 600 1302 600 $first
            Save-NeonScreen "19-$course"
            if ($id -eq 2) {
                Invoke-NeonAdb shell input swipe 1302 600 1302 600 4100
                Save-NeonScreen '20-hairpin'
            }
            $rest = @(0,23700,79800)[$id]
            Invoke-NeonAdb shell input swipe 1302 600 1302 600 $rest
        }
        if (!(Wait-NeonEvent "Stage result id=$id " 1)) {
            Invoke-NeonAdb shell input swipe 1302 600 1302 600 12000
        }
        if (!(Wait-NeonEvent "Stage result id=$id ")) { throw "Course $id never finished." }
        Save-NeonScreen "21-$course-result"
        $runs = @(Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I | Where-Object { $_ -match "Stage result id=$id " })
        $runs
        if ($runs.Count -ne 1 -or $runs[0] -notmatch 'car=14 elapsed=([\d.]+) passed=(\d+) missed=(\d+) time=([\d.]+) trap=([\d.]+)') {
            throw "Expected a single timed result for course $id."
        }
        if (([int]$Matches[2]+[int]$Matches[3]) -ne $gates -or [int]$Matches[2] -lt 1 -or
            [int]$Matches[3] -lt 1 -or [double]$Matches[5] -lt 10 -or
            [math]::Abs([double]$Matches[4]-[double]$Matches[1]-2*[int]$Matches[3]) -gt .002) {
            throw "Gate total, penalty or trap speed mismatch on $id."
        }
        if ($id -lt 2) { Invoke-NeonTap 988 550 730 }
    }
    Invoke-NeonTap 720 550 900
    Save-NeonScreen '22-ghost-start'
    Invoke-NeonAdb shell 'input swipe 1302 600 1302 600 3550;input swipe 1158 605 1158 605 440;input swipe 1302 600 1302 600 620'
    if (!(Wait-NeonEvent 'Ghost visible id=2 car=14 .* vertices=[1-9]')) { throw 'Replay car did not appear.' }
    Save-NeonScreen '22-ghost'
    Invoke-NeonTap 1268 144 180
    Save-NeonScreen '22-hidden'
    Invoke-NeonTap 1268 144 180
    Save-NeonScreen '22-shown'
    Invoke-NeonTap 1360 64
    Save-NeonScreen '22-retry'
    Invoke-NeonTap 452 550 900
    Save-NeonScreen '23-coast-restored'
    $events = Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E
    $events | Set-Content -LiteralPath (Join-Path $folder 'stages.log') -Encoding utf8
    $saved = @($events -match 'Race saved tour ' | ForEach-Object { ($_ -split 'Race saved tour ')[1] })
    $restored = @($events -match 'Race restored tour ' | ForEach-Object { ($_ -split 'Race restored tour ')[1] })
    if ($saved.Count -ne 3 -or $restored.Count -ne 3 -or ($saved -join '|') -ne ($restored -join '|') -or
        @($events -match 'Stage start id=2 ').Count -ne 2 -or ($events -match 'FATAL EXCEPTION')) {
        throw 'Retry or route restoration failed. Check stages.log.'
    }
    Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
    Start-Sleep -Milliseconds 2100
    Invoke-NeonTap 1210 280
    Save-NeonScreen '24-records'
    Write-Host 'PASS  3 time trials, gate penalties, replay and return to coastal tour. Inspect 24-records for saved scores.'
}
if ($Album) {
    Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
    Start-Sleep -Milliseconds 2400
    $appPid = Invoke-NeonAdb shell pidof -s tw.neondrive
    $null = New-Item -ItemType Directory -Path (Join-Path $folder 'Atlas')
    Invoke-NeonTap 1110 596 580
    foreach ($site in 0..7) {
        Invoke-NeonTap 891 149
        Invoke-NeonTap (201 + 346*($site%4)) $(if ($site -lt 4) {312} else {547})
        Invoke-NeonTap 1192 606 1300
        $startSlot = 16+$site
        if (!(Wait-NeonEvent "Scenic visit=$startSlot reached=$startSlot .* hour 18.00")) {
            throw "Wrong destination on visit $site"
        }
        if ($site -eq 0) {
            Save-NeonScreen '12-landscape'
            Invoke-NeonTap 302 530
            Save-NeonScreen '13-portrait'
            Invoke-NeonTap 302 530
        }
        # Angle changes at the open-road stops show off the other side of the car.
        if ($site -ge 4) {
            $dx = @(441,112,602,291)[$site-4]
            Invoke-NeonAdb shell input swipe 391 332 (391+$dx) 377 455
            Start-Sleep -Milliseconds 320
        }
        foreach ($period in 2,3,0,1) {
            if ($period -ne 2) { Invoke-NeonTap 748 72 600 }
            $slot = $period*8+$site
            Save-NeonPhoto ('Atlas/{0:D2}' -f $slot)
            if (!(Wait-NeonEvent "Photo saved stamp=$slot collected=")) { throw "Wrong photo stamp $slot" }
        }
        Invoke-NeonTap 1336 72
        Invoke-NeonTap 1110 596 570
        Write-Host "PASS  Four light settings at stop $site"
    }
    $log = Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E
    $log | Set-Content -LiteralPath (Join-Path $folder 'atlas.log') -Encoding utf8
    if (!($log -match 'stamp=15 collected=32') -or ($log -match 'FATAL EXCEPTION')) {
        throw 'Collection did not reach 32 slots.'
    }
    $hashes = Get-ChildItem -Path "$folder/Atlas/*.png" | Get-FileHash |
        Select-Object -ExpandProperty Hash -Unique
    if ($hashes.Count -ne 32) { throw 'Duplicate/missing captures in gallery.' }
    Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
    Start-Sleep -Milliseconds 2400
    Invoke-NeonTap 1110 596
    foreach ($period in 0..3) {
        Invoke-NeonTap (201 + 346*$period) 149 1100
        Save-NeonScreen "14-album-$period"
    }
    Write-Host 'PASS  8 destinations x 4 periods, 32 distinct PNGs, 32/32 stamps.'
}
if ($Benchmark) {
    Invoke-NeonAdb shell am start -W -S -n tw.neondrive/.Main
    Start-Sleep -Milliseconds 2150
    $appPid = Invoke-NeonAdb shell pidof -s tw.neondrive
    Invoke-NeonTap 470 604 4500
    Save-NeonScreen '25-combat'
    Start-Sleep -Seconds 56
    if (!(Wait-NeonEvent '60s: \d+ frames' 6)) { throw 'Benchmark did not finish.' }
    Save-NeonScreen '26-benchmark'
    function Get-NeonReports {
        Invoke-NeonAdb shell 'if [ -d /sdcard/Download/NeonDrive ]; then ls -1 /sdcard/Download/NeonDrive; fi' |
            Where-Object { $_ -match '^[a-zA-Z0-9_.-]+\.csv$' }
    }
    $before = @(Get-NeonReports)
    Invoke-NeonTap 550 545 1100
    if (!(Wait-NeonEvent 'Bench CSV' 7)) { throw 'No CSV export confirmation.' }
    Invoke-NeonTap 550 545 450
    Save-NeonScreen '27-exported'
    $after = @(Get-NeonReports | Where-Object { $_ -notin $before })
    if ($after.Count -ne 1) { throw "Expected one new CSV, got $($after.Count)." }
    $csv = Join-Path $folder 'benchmark.csv'
    $log = Join-Path $folder 'benchmark.log'
    Invoke-NeonAdb pull "/sdcard/Download/NeonDrive/$($after[0])" $csv
    Invoke-NeonAdb logcat -d --pid $appPid -s NeonDrive:I AndroidRuntime:E | Set-Content -LiteralPath $log -Encoding utf8
    python -I (Join-Path $PSScriptRoot 'verify_benchmark.py') $csv $log
    if ($LASTEXITCODE) { throw 'Frame metrics disagree.' }
    Invoke-NeonTap 892 545
    Save-NeonScreen '28-return'
}
Write-Host "PASS  Duel and photo saved to $folder"

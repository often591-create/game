# PowerShell 7.4+, isolated 1440 x 720 Android landscape emulator.
# Run after completing Android's initial full-screen help dialog.
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Serial,[int]$ServerPort=5037)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$adb=Join-Path ($env:ANDROID_HOME ?? $env:ANDROID_SDK_ROOT ?? "$HOME/AppData/Local/Android/Sdk") 'platform-tools/adb.exe'
$target=@('-P',"$ServerPort",'-s',$Serial)
function Invoke-NeonDevice {
    & $adb @target @args
    if($LASTEXITCODE){throw "Device command failed. $args"}
}
if((Invoke-NeonDevice shell getprop ro.kernel.qemu) -ne '1'){throw 'Requires an isolated Android emulator'}
$dir=Join-Path $root ('Preview/build/panorama/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$null=New-Item -ItemType Directory -Path $dir -Force
Write-Host "Output $dir"
function Save-DriveView([string]$Name){
    $dest=Join-Path $dir "$Name.png"
    & $adb @target exec-out screencap -p > $dest
    if($LASTEXITCODE){throw 'Screenshot failed'}
    $data=[IO.File]::ReadAllBytes($dest)
    if($data.Length -lt 30000 -or [Convert]::ToHexString($data,16,8) -ne '000005A0000002D0'){throw '1440x720 screen required'}
}
Invoke-NeonDevice install --no-incremental -r (Join-Path $root 'Preview/NeonDrive.apk')
Start-Sleep -Milliseconds 600
Invoke-NeonDevice shell am start -W -S -n tw.neondrive/.Main
Start-Sleep -Seconds 4
$gamePid=Invoke-NeonDevice shell pidof -s tw.neondrive
if($gamePid -notmatch '^\d+$'){throw 'Game not running'}
Save-DriveView Menu
$scenes='Shops','Towers','Village','Paddies','Orchard','Sunset'
foreach($id in 5,2,4,3,1,0){
    if($id -ne 5){Invoke-NeonDevice shell 'input tap 1370 52; sleep .4'}
    Invoke-NeonDevice shell 'input tap 1100 146; sleep .45'
    if($id -eq 5){Save-DriveView Departures}
    $x=if($id%2){930}else{506}
    $y=258+116*[math]::Floor($id/2)
    Invoke-NeonDevice shell "input tap $x $y; sleep 2.64"
    Save-DriveView $scenes[$id]
}
Invoke-NeonDevice shell 'input tap 1200 52; sleep 1.4'
Save-DriveView Metrics
Invoke-NeonDevice shell 'input tap 1200 52; sleep .35; input tap 1370 52; sleep .45'
foreach($index in 60,45,40,30,90,120,0){
    Invoke-NeonDevice shell 'input tap 480 510; sleep .26'
    Save-DriveView "Pace-$index"
}
Invoke-NeonDevice shell 'input tap 1100 146; sleep .4; input tap 508 374; sleep 1; input swipe 1302 600 1302 600 7500'
Save-DriveView OpenRoad
$events=Invoke-NeonDevice logcat -d --pid $gamePid -s NeonDrive:I AndroidRuntime:E
$events | Set-Content (Join-Path $dir 'scene.log') -Encoding utf8
$stops=@($events|ForEach-Object {if($_ -match 'Drive stop (\d+) at '){$Matches[1]}})
if(($stops -join ',') -ne '5,2,4,3,1,0,2' -or ($events -match 'FATAL EXCEPTION')){throw 'Destination test failed. Check scene.log'}
if((Invoke-NeonDevice shell pidof -s tw.neondrive) -ne $gamePid){throw 'Unexpected process restart'}
Write-Host 'PASS  Travel to 6 stops and return to village. Inspect Pace captures for caps.'


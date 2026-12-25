[CmdletBinding()]
param([Parameter(Mandatory)][string]$Apk)
$ErrorActionPreference='Stop'
$pkg=(Resolve-Path -LiteralPath $Apk).Path
$sdk=$env:ANDROID_HOME ?? $env:ANDROID_SDK_ROOT ?? "$env:USERPROFILE\AppData\Local\Android\Sdk"
$bin=Join-Path $sdk 'build-tools/36.0.0'
$java=if($env:JAVA_HOME){"$env:JAVA_HOME/bin/java.exe"}else{'C:/Program Files/Android/Android Studio/jbr/bin/java.exe'}
$info=& "$bin/aapt2.exe" dump badging $pkg
if($LASTEXITCODE -or !($info -match "name='tw.neondrive.unreal'") -or !($info -match "versionName='0\.15'") -or
    !($info -match "versionCode='15'") -or !($info -match "^launchable-activity: name='tw\.neondrive\.unreal\.LaunchActivity'") -or
    !($info -match "native-code:.*arm64-v8a") -or !($info -match "^launchable-activity:")){throw 'Unexpected UE package metadata'}
$info | Select-String '^(package|application-label|launchable-activity|minSdkVersion|sdkVersion|targetSdkVersion|native-code|uses-permission):' | ForEach-Object Line
if($info -match 'com.android.vending.BILLING'){throw 'Unexpected billing permission'}
$manifest=& "$bin/aapt2.exe" dump xmltree --file AndroidManifest.xml $pkg
if($LASTEXITCODE -or ($manifest -match 'RemoteFileManagerActivity')){throw 'Check Android File Server setting'}
Write-Output 'PASS No billing permission or remote file manager activity'
& "$bin/zipalign.exe" -c -P 16 4 $pkg
if($LASTEXITCODE){throw 'Unaligned Android package'}
& $java '--enable-native-access=ALL-UNNAMED' -jar "$bin/lib/apksigner.jar" verify --verbose --print-certs $pkg
if($LASTEXITCODE){throw 'Failed Android signature verification'}
python -I "$PSScriptRoot/verify_ue_apk.py" $pkg
if($LASTEXITCODE){throw 'UE content verification failed'}
Get-FileHash -LiteralPath $pkg | Format-List Algorithm,Hash

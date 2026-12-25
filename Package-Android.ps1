[CmdletBinding()]
param(
    [string]$EngineDir=$env:UE_ROOT,
    [string]$BuildRoot,
    [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
if (!$EngineDir){
    $EngineDir=Join-Path $env:ProgramFiles 'Epic Games\UE_5.8'
    $localEngine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.8'
    if(Test-Path -LiteralPath "$localEngine\Engine\Build\BatchFiles\Build.bat"){$EngineDir=$localEngine}
}
$build=Join-Path $EngineDir 'Engine\Build\BatchFiles\Build.bat'
$editor=Join-Path $EngineDir 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$uat=Join-Path $EngineDir 'Engine\Build\BatchFiles\RunUAT.bat'

# Read the toolchain without installing anything or changing machine settings.
$localRoots=@($env:LOCALAPPDATA,"$env:USERPROFILE\AppData\Local") | Select-Object -Unique
$sdk=@($env:ANDROID_HOME,$env:ANDROID_SDK_ROOT)+@($localRoots | ForEach-Object { Join-Path $_ 'Android\Sdk' })
$sdk=$sdk | Where-Object { $_ -and (Test-Path -LiteralPath "$_\platforms\android-36\android.jar") } | Select-Object -First 1
$ndk=@("$sdk\ndk\27.2.12479018",$env:NDKROOT,$env:NDK_ROOT,$env:ANDROID_NDK_ROOT) |
    Where-Object { $_ -and (Test-Path -LiteralPath "$_\source.properties") -and
        (Test-Path -LiteralPath "$_\toolchains\llvm\prebuilt\windows-x86_64\bin\clang++.exe") -and
        (Select-String -LiteralPath "$_\source.properties" -Pattern '^Pkg\.Revision\s*=\s*27\.2\.12479018\s*$' -Quiet) } |
    Select-Object -First 1
$jdks=@($env:JAVA_HOME)
foreach($root in $localRoots){
    $jdks+=@(Get-ChildItem -LiteralPath "$root\NeonDrive\Toolchains\jdk21" -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | Select-Object -ExpandProperty FullName)
}
$jdks+="$env:ProgramFiles\Android\Android Studio\jbr"
$jdk=$jdks | Where-Object { $_ -and (Test-Path -LiteralPath "$_\bin\java.exe") -and
    (Test-Path -LiteralPath "$_\bin\javac.exe") -and (Test-Path -LiteralPath "$_\release") -and
    (Select-String -LiteralPath "$_\release" -Pattern '^JAVA_VERSION="21[."]' -Quiet) } | Select-Object -First 1
$vswhere="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs=if(Test-Path -LiteralPath $vswhere){
    & $vswhere -latest -products * -version '[17.14,)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
# VS updates cl.exe inside the original toolset directory. Its product
# version can be newer than the folder name.
$compiler=if($vs){
    Get-ChildItem -Path "$vs\VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe" -File -ErrorAction SilentlyContinue |
        Where-Object { [version]$_.VersionInfo.ProductVersion -ge [version]'14.44.35211' -and
            $_.VersionInfo.ProductVersion -notlike '14.51.*' } |
        Sort-Object { [version]$_.VersionInfo.ProductVersion } -Descending | Select-Object -First 1
}
$windowsKits="${env:ProgramFiles(x86)}\Windows Kits\10\Include"
$windowsSdk=Get-ChildItem -LiteralPath $windowsKits -Directory -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -match '^10\.0\.\d+\.\d+$' -and [version]$_.Name -ge [version]'10.0.22621.0' -and
        (Test-Path -LiteralPath "$($_.FullName)\um\Windows.h") } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
$frameworkSdk=Get-ChildItem -LiteralPath 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\NETFXSDK' -ErrorAction SilentlyContinue |
    Where-Object { $_.PSChildName -match '^4\.[6-9]' } |
    ForEach-Object { $_.GetValue('KitsInstallationFolder') } |
    Where-Object { $_ -and (Test-Path -LiteralPath "$_\Include\um\mscoree.h") } | Select-Object -First 1
$autoSdk=$env:UE_SDKS_ROOT
if(!$frameworkSdk){
    if(!$autoSdk){$autoSdk=$localRoots | ForEach-Object {Join-Path $_ 'NeonDrive\Toolchains\AutoSDK'} | Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1}
    $netDir="$autoSdk\HostWin64\Win64\Windows Kits\NETFXSDK\4.6.2"
    if($autoSdk -and (Test-Path "$netDir\Include\um\mscoree.h") -and (Test-Path "$netDir\Lib\um\x64\mscoree.lib")){
        $frameworkSdk=$netDir
    }else{$autoSdk=$null}
}
$tools=[ordered]@{
    'UE 5.8 build'=$build; 'UE editor'=$editor; 'UE automation'=$uat
    'VS C++ 17.14+'=$vs; 'MSVC 14.44.35211+'=$compiler.FullName
    'Windows SDK 10.0.22621+'=if($windowsSdk){"$windowsKits\$windowsSdk"}
    '.NET Framework SDK 4.6+'=$frameworkSdk
    'Android target'=Join-Path $EngineDir 'Engine\Binaries\Android\UnrealGame.target'
    'Android SDK 36'=$sdk; 'Build tools 36.0.0'=if($sdk){"$sdk\build-tools\36.0.0\aapt2.exe"}
    'CMake 3.22.1'=if($sdk){"$sdk\cmake\3.22.1\bin\cmake.exe"}
    'NDK r27c'=$ndk; 'Java 21'=$jdk
}
$missing=foreach($entry in $tools.GetEnumerator()){
    if($entry.Value -and (Test-Path -LiteralPath $entry.Value)){
        Write-Host "Found $($entry.Key) at $($entry.Value)"
    }else{
        Write-Warning "Not found: $($entry.Key) $($entry.Value)"
        $entry.Key
    }
}
if($CheckOnly){
    if($missing){throw "Toolchain check incomplete. Missing $($missing -join ', ')"}
    return
}
# Custom AutoSDK and editor paths may also satisfy UBT. Only the programs
# actually invoked below are required here.
if($missing -match '^UE '){throw "UE 5.8 with Android target required. Check -EngineDir '$EngineDir'."}
$work=$PSScriptRoot
if($BuildRoot){
    # Optional clean ASCII project copy for Windows Gradle. Never overwrite
    # another project's sources, editor content, signing keys or build cache.
    $rootPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildRoot)
    $work=Join-Path $rootPath ('NeonDrive-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
    if($work -match '[^\x00-\x7F]'){throw 'Use an ASCII-only -BuildRoot for Gradle.'}
    $work=(New-Item -ItemType Directory -Path $work).FullName
    foreach($item in 'NeonDrive.uproject','Source','Content','Config'){
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $item) -Destination $work -Recurse
    }
    $audio=New-Item -ItemType Directory -Path "$work\Preview\assets"
    foreach($id in 4..7){
        $wave="$PSScriptRoot\Preview\assets\motor$id.wav"
        if(Test-Path -LiteralPath $wave){Copy-Item -LiteralPath $wave -Destination $audio.FullName}
    }
    Write-Host "Staged project at $work"
}
$project=Join-Path $work 'NeonDrive.uproject'
$py=Join-Path $work 'Content\Python\BuildStreet.py'
$archive=Join-Path $PSScriptRoot 'UEAndroid'
$settings=@{UE_SDKS_ROOT=$autoSdk;JAVA_HOME=$jdk; ANDROID_HOME=$sdk; ANDROID_SDK_ROOT=$sdk; NDKROOT=$ndk; NDK_ROOT=$ndk; ANDROID_NDK_ROOT=$ndk}
if($jdk){$settings.Path="$jdk\bin;$env:Path"}
$saved=@{}
Push-Location -LiteralPath $work
try {
    foreach($key in $settings.Keys){
        if(!$settings[$key]){continue}
        $saved[$key]=[Environment]::GetEnvironmentVariable($key,'Process')
        [Environment]::SetEnvironmentVariable($key,$settings[$key],'Process')
    }
    & $build NeonDriveEditor Win64 Development "-Project=$project" -WaitMutex
    if($LASTEXITCODE){throw 'Editor compilation failed'}
    & $editor $project -run=pythonscript "-script=$py" -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
    if($LASTEXITCODE){throw 'Asset generation failed'}
    foreach($name in 'MI_NeonSky','M_Paint','M_Lamp','M_Road','M_City','M_Body','motor4','motor5','motor6','motor7'){
        if(!(Test-Path -LiteralPath "Content/Drive/$name.uasset")){throw "Missing asset $name"}
    }
    $invalidMaterial=$false
    & $uat BuildCookRun "-project=$project" -noP4 -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -iostore -package -archive "-archivedirectory=$archive" -utf8output | ForEach-Object {
        # Unreal can finish cooking with a default material after a shader error.
        if($_ -match 'Failed to compile Material /Game/Drive/|LogMaterial: Warning: Cooking a material resource .*valid ShaderMap'){
            $invalidMaterial=$true
        }
        $_
    }
    if($invalidMaterial){throw 'Android material compilation failed. Review the shader log before distributing this build.'}
    if($LASTEXITCODE){throw 'Android build failed'}
    if(Test-Path -LiteralPath "$PSScriptRoot/Tests/verify_ue_cook.py"){
        & python -I "$PSScriptRoot/Tests/verify_ue_cook.py" "$work/Saved/Cooked/Android_ASTC/NeonDrive/Metadata"
        if($LASTEXITCODE){throw 'UE shader check failed'}
        & "$PSScriptRoot/Tests/VerifyUEAndroid.ps1" -Apk "$archive/Android_ASTC/NeonDrive-arm64.apk"
    }
}finally{
    foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,$saved[$key],'Process')}
    Pop-Location
}

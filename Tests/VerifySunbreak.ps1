# Validate an existing APK and its shaders with the same SDK as the builder.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$android=$env:ANDROID_HOME ?? $env:ANDROID_SDK_ROOT ?? "$HOME/AppData/Local/Android/Sdk"
$bin=Join-Path $android 'build-tools/36.0.0'
$tools=Join-Path $android 'ndk/28.2.13676358/shader-tools/windows-x86_64'
$jdk=$env:JAVA_HOME ?? 'C:/Program Files/Android/Android Studio/jbr'
Push-Location $root
try{
    $apk='Preview/NeonDrive.apk'
    python -I Tests/verify.py
    if($LASTEXITCODE){throw 'APK contents mismatch'}
    $info=& "$bin/aapt2.exe" dump badging $apk
    if($LASTEXITCODE -or !($info -match "name='tw.neondrive' versionCode='121' versionName='1.21'")){throw 'Version mismatch'}
    $info | Select-String '^(package|sdkVersion|targetSdkVersion|native-code|uses-permission):' | ForEach-Object Line
    & "$bin/zipalign.exe" -c -P 16 4 $apk
    if($LASTEXITCODE){throw 'APK alignment'}
    Write-Output 'PASS  ZIP alignment'
    & "$jdk/bin/java.exe" '--enable-native-access=ALL-UNNAMED' -jar "$bin/lib/apksigner.jar" verify --verbose --print-certs $apk
    if($LASTEXITCODE){throw 'Signature check'}
    foreach($shader in Get-ChildItem Preview/assets/*.spv){
        $rays=$shader.Name -in 'rt.spv','effect_rt.spv','rt_road.spv','rt_solid.spv','rt_water.spv','rt_control.spv'
        $target=if($rays){'vulkan1.2'}else{'vulkan1.1'}
        & "$tools/spirv-val.exe" --target-env $target $shader.FullName
        if($LASTEXITCODE){throw "$shader validation"}
        $ir=& "$tools/spirv-dis.exe" $shader.FullName
        if($LASTEXITCODE){throw "$shader disassembly"}
        if($shader.Name -eq 'city.comp.spv'){
            if(!($ir -match 'OpEntryPoint GLCompute') -or !($ir -match 'LocalSize 64 1 1') -or
               !($ir -match 'NoContraction') -or ($ir -match ' Fma ')){throw "$shader visibility arithmetic"}
        }
        $traces=@($ir -match 'OpRayQueryInitializeKHR').Count
        # Two samples of the sun's disc, one mirror ray, one for window glass,
        # and one across the river to the far side of the real city.
        $expected=switch($shader.Name){'rt.spv'{5} 'rt_road.spv'{4} 'rt_solid.spv'{3} 'rt_water.spv'{3} 'rt_control.spv'{2} 'effect_rt.spv'{2} default{0}}
        if($traces -ne $expected){throw "$shader ray query path"}
        $volume=@($ir -match 'OpTypeImage %float 3D').Count
        if(($shader.Name -in 'rt.spv','rt_road.spv','street.frag.spv','sky.spv','effect.spv') -and !$volume){throw "$shader 3D sampler"}
        Write-Output "PASS  $($shader.Name)  $target  3D textures $volume  ray query instructions $traces"
    }
    Write-Output 'Shader validation does not establish physical GPU execution.'
}finally{Pop-Location}

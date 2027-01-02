$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$ndk=Join-Path $sdk 'ndk/28.2.13676358'
$shader=Join-Path $ndk 'shader-tools/windows-x86_64'
$cc=Join-Path $ndk 'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe'
$null=New-Item -ItemType Directory -Force assets,build/lib/arm64-v8a,build/lib/x86_64
foreach ($f in 'post.vert','post.frag','street.vert','street.frag','traffic.frag','city.comp','light.comp','skycopy.frag','cloud.vert','sun.vert') {
 & "$shader/glslc.exe" -O $f -o "assets/$f.spv"
 if($LASTEXITCODE){throw "Shader $f"}
}
foreach ($variant in 'post_glow','post_fast') {
 $flag=if($variant -eq 'post_glow'){'-DGLOW_ONLY'}else{'-DLOW_GLOW'}
 & "$shader/glslc.exe" -O $flag post.frag -o "assets/$variant.spv"
 if($LASTEXITCODE){throw "Shader $variant"}
}
& "$shader/spirv-val.exe" --target-env vulkan1.1 assets/city.comp.spv
if($LASTEXITCODE){throw "City compute SPIR-V"}
& "$shader/glslc.exe" -O --target-env=vulkan1.2 -DRAYS street.frag -o assets/rt.spv
if($LASTEXITCODE){throw "Ray query shader"}
& "$shader/spirv-val.exe" --target-env vulkan1.2 assets/rt.spv
if($LASTEXITCODE){throw "SPIR-V"}
foreach ($variant in 'sky','sky_base','cloud_march','cloud_above','effect','effect_rt','bare_road','bare_solid','bare_water','bare_land','bare_wall','bare_town','rt_road','rt_solid','rt_water','rt_control') {
 [string[]]$flags = switch($variant) {
  bare_road { @('-DROAD_ONLY') }
  bare_solid { @('-DSOLID_ONLY') }
  bare_water { @('-DWATER_ONLY') }
  bare_land { @('-DLAND_ONLY') }
  bare_wall { @('-DWALL_ONLY') }
  bare_town { @('-DTOWN_ONLY') }
  rt_road { @('-DROAD_ONLY','-DRAYS','--target-env=vulkan1.2') }
  rt_solid { @('-DSOLID_ONLY','-DRAYS','--target-env=vulkan1.2') }
  rt_water { @('-DWATER_ONLY','-DRAYS','--target-env=vulkan1.2') }
  rt_control { @('-DREFLECTION_CONTROL','-DRAYS','--target-env=vulkan1.2') }
  sky { @('-DSKY_ONLY') }
  sky_base { @('-DSKY_ONLY','-DSKY_REFERENCE') }
  cloud_march { @('-DSKY_ONLY','-DCLOUD_MARCH') }
  cloud_above { @('-DSKY_ONLY','-DCLOUD_ABOVE') }
  effect { @('-DEFFECT_PROBE','-DCLOUD_PROBE') }
  effect_rt { @('-DEFFECT_PROBE','-DCLOUD_PROBE','-DRAYS','--target-env=vulkan1.2') }
 }
 & "$shader/glslc.exe" -O @flags street.frag -o "assets/$variant.spv"
 if($LASTEXITCODE){throw "Shader $variant"}
}
foreach($abi in 'arm64-v8a','x86_64'){
 $target=if($abi -eq 'arm64-v8a'){'aarch64'}else{'x86_64'}
 & $cc "--target=$target-linux-android30" -I../Source/NeonDrive -std=c++17 -O3 -Wall -fPIC -shared -static-libstdc++ '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -s renderer.cpp -landroid -llog -lvulkan -o "build/lib/$abi/libdrive.so"
 if($LASTEXITCODE){throw "Native $abi"}
}



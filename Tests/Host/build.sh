#!/bin/bash
# Linux only. bash Tests/Host/build.sh <source tree> <output directory>
set -e
here=$(cd "$(dirname "$0")" && pwd); tree=$(cd "$1" && pwd); mkdir -p "$2"; out=$(cd "$2" && pwd)
mkdir -p "$out/gen/build/jni" "$out/assets"
python3 "$here/gen_h.py" "$tree" "$out/gen/build/jni/tw_neondrive_Main.h"
sed '/^static Renderer::Session session/,$d; /^extern "C" JNIEXPORT/,$d; s/using Time=std::chrono::steady_clock/using Time=FakeClock/' "$tree/Preview/renderer.cpp" > "$out/gen/renderer_cut.cpp"
extra=; grep -q 'struct Session' "$tree/Preview/renderer.cpp" && extra=-DRESUME
grep -q 'int renderHeight' "$tree/Preview/renderer.cpp" && extra="$extra -DSCALE -DHOST_VIEW"
g++ -std=c++17 -O2 -w $extra -I"$out/gen" -I"$here/inc" -I"$tree/Preview" -I"$tree/Source/NeonDrive" "$here/main.cpp" -o "$out/host" -lvulkan -lpthread
cp "$tree/Preview/assets/clouds.bin" "$out/assets/"; cp "$tree"/Preview/assets/yuzhong*.bin "$out/assets/" 2>/dev/null || true
cd "$tree/Preview"
for f in post.vert post.frag street.vert street.frag traffic.frag city.comp light.comp skycopy.frag sun.vert; do [ -f $f ] && glslc -O $f -o "$out/assets/$f.spv"; done
v() { glslc -O "${@:2}" street.frag -o "$out/assets/$1.spv"; }
r=--target-env=vulkan1.2
v rt -DRAYS $r; v bare_road -DROAD_ONLY; v bare_solid -DSOLID_ONLY; v bare_water -DWATER_ONLY; v bare_land -DLAND_ONLY; v bare_wall -DWALL_ONLY; v bare_town -DTOWN_ONLY; v rt_road -DROAD_ONLY -DRAYS $r; v rt_solid -DSOLID_ONLY -DRAYS $r; v rt_water -DWATER_ONLY -DRAYS $r; v rt_control -DREFLECTION_CONTROL -DRAYS $r
v sky -DSKY_ONLY; [ -f CloudPass.h ] && { glslc -O cloud.vert -o "$out/assets/cloud.vert.spv"; v cloud_march -DSKY_ONLY -DCLOUD_MARCH; v cloud_above -DSKY_ONLY -DCLOUD_ABOVE; }; v sky_base -DSKY_ONLY -DSKY_REFERENCE; v effect -DEFFECT_PROBE -DCLOUD_PROBE; v effect_rt -DEFFECT_PROBE -DCLOUD_PROBE -DRAYS $r
if [ -f GlowPass.h ]; then glslc -O -DGLOW_ONLY post.frag -o "$out/assets/post_glow.spv"; glslc -O -DLOW_GLOW post.frag -o "$out/assets/post_fast.spv"; fi

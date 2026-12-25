"""Verify the UE 5.8 Android ASTC cook metadata. Does not assert GPU execution."""
import csv
import re
import sys
from pathlib import Path


def check(metadata):
    expected = {"M_Paint", "M_Lamp", "M_City", "M_Body", "M_Road", "MI_NeonSky"}
    sources = metadata / "ShaderLibrarySource"
    for platform in ("VULKAN_ES3_1_ANDROID", "VULKAN_SM5_ANDROID"):
        index, = sources.rglob("ShaderAssetInfo-NeonDrive-*-" + platform + ".assetinfo.json")
        text = index.read_text(encoding="utf-8-sig")
        assets = set(re.findall(r'/Game/Drive/([a-zA-Z0-9_]+)', text))
        assert expected <= assets, expected-assets
        if platform == "VULKAN_ES3_1_ANDROID":
            assert "/Engine/EngineSky/M_AdvancedSkyDome" in text, "Missing ES 3.1 atmospheric sky material"
            print("PASS ES 3.1 atmospheric sky dome shader")
        print(platform, "materials:", ", ".join(sorted(assets)))
        for library in ("Global", "NeonDrive"):
            archive, = sources.rglob(f"ShaderArchive-{library}-*-{platform}.ushaderbytecode")
            assert archive.stat().st_size > 0
            print(library, "bytes:", archive.stat().st_size)
    with (metadata / "ShaderTypeStats-VULKAN_SM5_ANDROID.csv").open(encoding="utf-8-sig", newline="") as fp:
        stats = {r["ShaderTypeName"]: int(r["NumShaders"]) for r in csv.DictReader(fp)}
    for name in ("FRenderVolumetricCloudRenderViewCS", "FVolumetricCloudShadowPS", "FCloudShadowTemporalProcessCS",
                 "FRenderSkyAtmospherePS", "FVolumetricFogLightScatteringCS", "FApplyLightShaftsPixelShader",
                 "FLumenReflectionHardwareRayTracingCS", "FLumenRadianceCacheHardwareRayTracingCS"):
        assert stats.get(name, 0) > 0, name
        print(name, stats[name])
    print("PASS UE Android cook. These are compiled shader counts, not samples or evidence of hardware execution.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))

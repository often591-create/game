"""Check the UE sky wiring without running the editor or claiming GPU support."""
from configparser import ConfigParser
from pathlib import Path
import os
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8-sig")


class UnrealSkyTests(unittest.TestCase):
    def test_launch_modes(self):
        launcher = read("Source/NeonDrive/Android/LaunchActivity.java")
        flags = dict(re.findall(r'private static final String (BASE|MOBILE) = "([^"]+)";', launcher))
        self.assertEqual(flags["BASE"], "-ForceDPCVars=r.Vulkan.UseChunkedPSOCache=0,r.Vulkan.PipelineCacheLoad=0")
        self.assertEqual(flags["MOBILE"], ",r.Android.DisableVulkanSM5Support=1")
        self.assertIn('i.putExtra("cmdline", BASE + (mobile ? MOBILE : ""))', launcher)
        self.assertNotIn("getIntent()", launcher)
        self.assertIn('name="android:process" value=":launcher"', read("Source/NeonDrive/Android/Launch_UPL.xml"))
        self.assertIn('Launch_UPL.xml', read("Source/NeonDrive/NeonDrive.Build.cs"))

    def test_android_renderer(self):
        engine = ConfigParser()
        engine.read_string(read("Config/DefaultEngine.ini"))
        android = engine["/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"]
        self.assertTrue(android.getboolean("bSupportsVulkan"))
        self.assertTrue(android.getboolean("bSupportsVulkanSM5"))
        # UE 5.8 BaseAndroidEngine.ini omits the cloud shaders by default.
        # SystemSettings r.VolumetricCloud only affects the runtime pass.
        renderer = engine["/Script/Engine.RendererSettings"]
        for key in ("r.VolumetricCloud.Support", "r.DistanceFields", "r.GenerateMeshDistanceFields",
                    "r.SupportSkyAtmosphere", "r.RayTracing", "r.SkinCache.CompileShaders"):
            self.assertTrue(renderer.getboolean(key), key)
        settings = engine["SystemSettings"]
        for key in ("r.VolumetricCloud", "r.VolumetricFog", "r.SkyAtmosphere",
                    "r.VolumetricCloud.ShadowMap", "r.SkyAtmosphere.SampleLightShadowmap",
                    "r.SkyLight.RealTimeReflectionCapture", "r.Lumen.HardwareRayTracing",
                    "r.Lumen.Reflections.HardwareRayTracing", "r.RayTracing.AllowInline"):
            self.assertEqual(settings.getint(key), 1, key)
        for key in ("r.RayTracing.RequireSM6", "r.DynamicRes.OperationMode",
                    "r.VolumetricRenderTarget", "r.SkyAtmosphere.FastSkyLUT",
                    "r.SkyAtmosphere.AerialPerspectiveLUT.FastApplyOnOpaque"):
            self.assertEqual(settings.getint(key), 0, key)
        self.assertEqual(settings.getint("r.ScreenPercentage"), 100)

    def test_emulator_cache_scope(self):
        # Keep the Gfxstream PSO probe workaround off physical devices.
        sections = []
        for line in read("Config/DefaultDeviceProfiles.ini").splitlines():
            line = line.strip()
            if line.startswith("["):
                section = line
            elif line.startswith("+CVars=r.Vulkan.UseChunkedPSOCache="):
                sections.append((section, line.split("=")[-1]))
        self.assertEqual(sections, [("[Android_Emulator DeviceProfile]", "0")])

    def test_fallback_rules(self):
        profiles = read("Config/DefaultDeviceProfiles.ini")
        rules = [line for line in profiles.splitlines() if line.startswith("+MatchProfile=")]
        for family, names, other in (
            ("Adreno", ("Adreno (TM) 830", "Adreno 830"), "Adreno (TM) 8300"),
            ("Mali", ("Immortalis-G925", "Mali-G925 MC12"), "Mali-G9250"),
        ):
            rule = next(line for line in rules if f'Profile="Android_{family}_Vulkan_SM5"' in line)
            for capability in ("VulkanAvailable", "SM5Available"):
                self.assertIn(f'SourceType=SRC_{capability},CompareType=CMP_Equal,MatchString="true"', rule)
            pattern = re.search(r'CMP_Regex,MatchString="([^"]+)"', rule).group(1)
            for gpu in names:
                self.assertRegex(gpu, pattern)
            self.assertNotRegex(other, pattern)

    def test_cloud_asset_and_scene(self):
        script = read("Content/Python/BuildStreet.py")
        self.assertIn("ue.MaterialDomain.MD_VOLUME", script)
        folder = re.search(r"^folder = '([^']+)'", script, re.M).group(1)
        name = re.search(r'path = folder \+ "/(MI_[^"]+)"', script).group(1)
        self.assertIn(f'DirectoriesToAlwaysCook=(Path="{folder}")', read("Config/DefaultGame.ini"))
        code = read("Source/NeonDrive/NeonMode.cpp")
        sky = code.split("void ANeonPilot::BuildSky()", 1)[1].split("void ANeonPilot::", 1)[0]
        self.assertIn(f'{folder}/{name}.{name}', sky)
        self.assertIn('IsRayTracingEnabled(World->Scene->GetShaderPlatform())', sky)
        for flag in ("GRHISupportsInlineRayTracing", "GRHISupportsRayTracingShaders",
                     "GRHISupportsRayTracingDispatchIndirect", "r.VolumetricCloud.Support"):
            self.assertIn(flag, sky)
        for component, fields in (
            ("Sun", ("bCastCloudShadows=true", "bCastShadowsOnAtmosphere=true")),
            ("Clouds", ("SetMaterial(CloudMaterial)", "bVisibleInRealTimeSkyCaptures=true")),
            ("Fill", ("SourceType=SLS_CapturedScene", "bRealTimeCapture=true")),
        ):
            registered = sky.index(f"{component}->RegisterComponent()")
            for field in fields:
                self.assertLess(sky.index(f"{component}->{field}"), registered)

    def test_installed_android_sm5(self):
        """Optional, read-only checks against the installed UE assets and target."""
        paths = [Path(os.environ["UE_ROOT"])] if os.environ.get("UE_ROOT") else [
            Path.home() / "Epic Games/UE_5.8",
            Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Epic Games/UE_5.8",
        ]
        engine = next((p / "Engine" for p in paths if (p / "Engine/Build/Build.version").is_file()), None)
        if not engine:
            self.skipTest("UE 5.8 installation unavailable")
        targets = ConfigParser(strict=False, interpolation=None)
        targets.read(engine / "Config/Android/DataDrivenPlatformInfo.ini", encoding="utf-8-sig")
        platform = targets["ShaderPlatform VULKAN_SM5_ANDROID"]
        for flag in ("bSupportsLumenGI", "bSupportsRayTracing", "bSupportsInlineRayTracing"):
            self.assertTrue(platform.getboolean(flag), flag)
        assets = engine / "Content/EngineSky/VolumetricClouds"
        self.assertTrue((assets.parent / "SM_SkySphere.uasset").is_file())
        es31_sky = (assets.parent / "M_AdvancedSkyDome.uasset").read_bytes()
        for key in (b"bIsSky", b"MaterialExpressionSkyAtmosphereViewLuminance",
                    b"MaterialExpressionSkyAtmosphereLightDiskLuminance"):
            self.assertIn(key, es31_sky)
        self.assertTrue((assets / "m_SimpleVolumetricCloud_Inst.uasset").is_file())
        material = (assets / "m_SimpleVolumetricCloud.uasset").read_bytes()
        for key in (b"bUsedWithVolumetricCloud", b"Cloud_GlobalDensity", b"UseNoise3"):
            self.assertTrue(key in material, key)


if __name__ == "__main__":
    unittest.main()

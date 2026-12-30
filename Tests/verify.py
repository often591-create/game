"""Verify deliverables with Python 3.9+ after running Preview/build.ps1."""
import ast
import hashlib
import json
from pathlib import Path
import zipfile

project = Path(__file__).resolve().parents[1]
preview = project / "Preview"
package = preview / "NeonDrive.apk"
assert json.loads((project / "NeonDrive.uproject").read_text(encoding="utf-8-sig"))["EngineAssociation"] == "5.8"
ast.parse((project / "Content/Python/BuildStreet.py").read_text(encoding="utf-8-sig"))
with zipfile.ZipFile(package) as apk:
    assert apk.testzip() is None
    for abi in ["arm64-v8a", "x86_64"]:
        assert apk.read(f"lib/{abi}/libdrive.so").startswith(b"\x7fELF")
    for name in ["street.vert", "street.frag", "sky", "sky_base", "effect", "effect_rt", "traffic.frag", "rt", "rt_road", "rt_solid", "rt_water", "rt_control", "post.vert", "post.frag", "city.comp", "light.comp", "skycopy.frag", "cloud.vert", "cloud_march", "post_glow", "post_fast"]:
        path = f"assets/{name}.spv"
        assert apk.read(path) == (preview / path).read_bytes()
    for name in ("yuzhong.bin", "yuzhong-map.bin", "yuzhong-rail.bin"):
        assert apk.read("assets/" + name) == (preview/"assets"/name).read_bytes()
    volume = apk.read("assets/clouds.bin")
    assert len(volume) == 128**3*4 and volume == (preview/"assets/clouds.bin").read_bytes()
    import io, wave, struct
    for k in range(8):
        path = f"assets/motor{k}.wav"
        assert apk.getinfo(path).compress_type == zipfile.ZIP_STORED
        assert apk.read(path) == (preview / path).read_bytes()
        with wave.open(io.BytesIO(apk.read(path))) as clip:
            assert clip.getnchannels() == 1 and clip.getframerate() == 48000 and clip.getsampwidth() == 2
            n=clip.getnframes()
            values=struct.unpack("<%dh"%n,clip.readframes(n))
            rms=(sum(x*x for x in values)/n)**.5
            assert 2000 < rms < 12000 and max(map(abs,values)) < 32000
            assert abs(values[-1]-values[0]) < 1500
            print("Loop",k,"seconds",round(n/48000,3),"rms",round(rms),"seam delta",abs(values[-1]-values[0]))
    for file in ("taipei","coast","lake"):
        path=f"assets/{file}.json"
        assert apk.read(path)==(preview/path).read_bytes()
        route=json.loads(apk.read(path))["routes"][0]
        assert route["geometry"]["type"] == "LineString"
        print(file,route["distance"],"m",len(route["geometry"]["coordinates"]),"vertices")
    data = apk.read("assets/rt.spv")
    assert data[:4] == b"\x03\x02\x23\x07"
print("APK SHA256", hashlib.sha256(package.read_bytes()).hexdigest())
print("Both ABIs and shaders present. No UE or physical GPU verification implied.")

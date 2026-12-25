from pathlib import Path
import zipfile
root = Path(__file__).resolve().parents[1]
def bundle(out, paths):
    with zipfile.ZipFile(root/out,"w",zipfile.ZIP_DEFLATED) as z:
        for pattern in paths:
            for p in root.glob(pattern):
                if p.is_file() and p.suffix not in {".pyc",".exe",".jks"}:
                    z.write(p, "NeonDrive/"+p.relative_to(root).as_posix())
    with zipfile.ZipFile(root/out) as z:
        assert not z.testzip()
        print(out,len(z.namelist()),"files")
ue = ["Source/NeonDrive/Android/*.xml","Source/NeonDrive/Android/*.java","Config/**/*.ini","Content/Python/*.py","Source/**/*.h","Source/**/*.cs","Source/**/*.cpp","NeonDrive.uproject","Package-Android.ps1","README.md"]
preview = ["Preview/*.glsl","Preview/*.comp","Tests/*.java","Preview/*.py","Preview/assets/*.bin","Preview/src/*.java","Preview/*.cpp","Preview/*.h","Preview/*.ps1","Preview/*.frag","Preview/*.vert","Preview/AndroidManifest.xml","Preview/res/**/*.xml","Preview/assets/*.spv","Preview/assets/*.json","Preview/assets/*.wav","Tests/*.py","Tests/*.cpp","Tests/*.ps1"]
bundle("NeonDrive-UE5.zip",ue+["Preview/assets/motor[4-7].wav","Tests/VerifyUEAndroid.ps1","Tests/verify_ue_apk.py","Tests/verify_ue_cook.py","Tests/test_ue_sky.py"])
bundle("NeonDrive-Source.zip",ue+preview)

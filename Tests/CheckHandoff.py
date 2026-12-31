# Stops a build whose handoff was not brought up to date: HANDOFF.md has to
# speak of the very version being built, and docs/FILES.md of every source file.
#   python3 Tests/CheckHandoff.py
import re,sys,pathlib
root=pathlib.Path(__file__).resolve().parent.parent
read=lambda p:(root/p).read_text(encoding='utf8')
version=re.search(r'versionName="([^"]+)"',read('Preview/AndroidManifest.xml')).group(1);wrong=[]
state=re.search(r'^## 現況\s*\n(.*?)(?=^## |\Z)',read('HANDOFF.md'),re.S|re.M)
if not state or not re.search(r'(?<![\d.])'+re.escape(version)+r'(?!\d)',state.group(1)):wrong.append(f'HANDOFF.md 的「現況」沒有寫到 {version}')
files=read('docs/FILES.md')
old={'NeonMode.h','EngineVoice.h','DriveTelemetry.h','PhotoJournal.h'} # The old UE version.
for folder,kinds in(('Source/NeonDrive',('.h',)),('Preview',('.h','.cpp','.frag','.vert','.glsl','.comp')),('Preview/src',('.java',))):
    for p in sorted((root/folder).iterdir()):
        if p.suffix in kinds and p.name not in old and not re.search(r'(?<![A-Za-z])'+re.escape(p.name),files):wrong.append(f'docs/FILES.md 沒有介紹 {folder}/{p.name}')
for w in wrong:print('::error::'+w)
print('交接檔沒有更新，停止打包' if wrong else f'交接檔已更新到 {version}');sys.exit(bool(wrong))

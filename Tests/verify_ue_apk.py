"""Check the APK, its embedded Android data and ARM64 ELF page alignment."""
from pathlib import Path
from struct import unpack_from
from zipfile import ZipFile
import sys


def check(apk):
    with ZipFile(apk) as outer:
        assert outer.testzip() is None
        names = outer.namelist()
        assert len(names) == len(set(names))
        assert not any(n.endswith((".jks", ".keystore", ".p12")) for n in names)
        assert "AndroidManifest.xml" in names and "classes.dex" in names
        assert "lib/arm64-v8a/libUnreal.so" in names
        with outer.open("lib/arm64-v8a/libUnreal.so") as so:
            header = so.read(64)
            assert header[:6] == b"\x7fELF\x02\x01" and unpack_from("<H", header, 18)[0] == 183
            offset = unpack_from("<Q", header, 32)[0]
            stride, count = unpack_from("<HH", header, 54)
            so.seek(offset)
            alignment = []
            for _ in range(count):
                entry = so.read(stride)
                if unpack_from("<I", entry)[0] == 1:
                    alignment.append(unpack_from("<Q", entry, 48)[0])
            assert alignment and min(alignment) >= 16384, alignment
            print("ARM64 libUnreal.so PT_LOAD alignments", alignment)
        with outer.open("assets/main.obb.png") as data, ZipFile(data) as game:
            assert game.testzip() is None
            files = game.namelist()
            for suffix in (".pak", ".ucas", ".utoc"):
                relevant = [n for n in files if n.lower().endswith(suffix)]
                assert relevant and any(game.getinfo(n).file_size > 0 for n in relevant)
                print(suffix, len(relevant), "files", sum(game.getinfo(n).file_size for n in relevant), "bytes")
    print("PASS Unreal APK, bundled data, IoStore and ARM64 checks")


if __name__ == "__main__":
    check(Path(sys.argv[1]))

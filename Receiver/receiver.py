"""Neon Drive private LAN receiver. Python 3.10+, PowerShell 7 or OpenSSL for setup."""
import argparse
import hashlib
import hmac
import ipaddress
import json
import math
import os
from pathlib import Path
import re
import secrets
import shutil
import socket
import socketserver
import ssl
import struct
import subprocess
import threading
import time
import uuid

PORT = 41972
HOME = Path(os.environ.get("LOCALAPPDATA", Path.home())) / "NeonDrive" / "Receiver"
CLOCKS = "fenceMs acquireMs recordMs presentMs gpuPrepMs gpuSceneMs gpuPostMs cpuPct gpuPct powerW batteryC".split()
EFFECTS = set(("gpuAsMs gpuCullMs gpuDepthMs gpuDynamicMs gpuWorldMs gpuSkyMs "
               "probeCloudMs probeShaftMs probeReflectionMs probeShadowMs gpuGlowEndMs "
               "cloudCover rain gameHour visibleCars below45 below60 gpuSamples gpuSkyBaseMs gpuOpaqueMs skyPairs "
               "gpuNoReflectionMs gpuWithReflectionMs reflectionPairs").split())
BASE = {"id", "app", "version", "sdk", "model", "at", "kind"}
FRAMES = set("mode width height frames ms fps low1 worstMs over100".split())
EXIT = {"reason", "status", "pssKB"}
LOCAL = [ipaddress.ip_network(x) for x in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "127.0.0.0/8")]


def private(addr):
    return any(ipaddress.ip_address(addr) in net for net in LOCAL)


def setup(home):
    home.mkdir(parents=True, exist_ok=True)
    cert, key = home/"receiver.crt", home/"receiver.pem"
    if not cert.exists() and not key.exists():
        if shutil.which("pwsh"):
            subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-Command", """
$ErrorActionPreference='Stop'
$rsa=[System.Security.Cryptography.RSA]::Create(3072)
$req=[System.Security.Cryptography.X509Certificates.CertificateRequest]::new('CN=Neon Drive LAN',$rsa,[System.Security.Cryptography.HashAlgorithmName]::SHA256,[System.Security.Cryptography.RSASignaturePadding]::Pkcs1)
$cert=$req.CreateSelfSigned([DateTimeOffset]::UtcNow.AddDays(-1),[DateTimeOffset]::UtcNow.AddYears(3))
[IO.File]::WriteAllText('receiver.pem',$rsa.ExportPkcs8PrivateKeyPem())
[IO.File]::WriteAllText('receiver.crt',$cert.ExportCertificatePem())
"""], cwd=home, check=True)
        elif shutil.which("openssl"):
            subprocess.run(["openssl","req","-x509","-newkey","rsa:3072","-nodes","-days","1095",
                            "-subj","/CN=Neon Drive LAN","-keyout",str(key),"-out",str(cert)],check=True)
        else:
            raise RuntimeError("初次使用需要 PowerShell 7 或 OpenSSL。")
        key.chmod(0o600)
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_3
    ctx.load_cert_chain(cert, key)
    return ctx, ssl.PEM_cert_to_DER_cert(cert.read_text(encoding="ascii"))


def validate(obj):
    if not isinstance(obj, dict) or obj.get("app") not in ("vulkan", "ue"):
        return False
    kind = obj.get("kind")
    if kind == "exit":
        required = BASE | EXIT
        allowed = required
    elif kind == "frames":
        required = BASE | FRAMES | ({"rtSupport"} if obj["app"] == "ue" else {"rt","traffic","cap"})
        allowed = required | set(CLOCKS)
        if obj["app"]=="vulkan":
            allowed |= EFFECTS
            if {"skyPairs","gpuSkyBaseMs","gpuOpaqueMs"} & obj.keys():
                if not {"gpuSkyMs","gpuSkyBaseMs","gpuOpaqueMs"} <= obj.keys():
                    return False
                if type(obj.get("skyPairs")) is not int or type(obj.get("gpuSamples")) is not int:
                    return False
                if not 0 < obj["skyPairs"] <= obj["gpuSamples"]:
                    return False
                if any(type(obj[k]) not in (int,float) or obj[k]<0 for k in ("gpuSkyBaseMs","gpuSkyMs","gpuOpaqueMs")):
                    return False
            if {"reflectionPairs","gpuNoReflectionMs","gpuWithReflectionMs"} & obj.keys():
                pairs=obj.get("reflectionPairs")
                if type(pairs) is not int or type(obj.get("gpuSamples")) is not int:
                    return False
                if not obj.get("rt") or not 0<pairs<=obj["gpuSamples"]-obj.get("skyPairs",0):
                    return False
                if any(type(obj.get(k)) not in (int,float) or obj[k]<0 for k in ("gpuNoReflectionMs","gpuWithReflectionMs")):
                    return False
            if "below45" in obj or "below60" in obj:
                if not all(type(obj.get(k)) is int for k in ("below45","below60","frames")):
                    return False
                if not 0 <= obj["below45"] <= obj["below60"] <= obj["frames"]:
                    return False
    else:
        return False
    if not required <= obj.keys() <= allowed:
        return False
    for name in obj.keys() - {"id","model","version","app","kind"}:
        x = obj[name]
        if type(x) not in (int,float) or abs(x)>1e15 or not math.isfinite(x):
            return False
    if any(not isinstance(obj[k],str) for k in ("id","version","model")):
        return False
    if not re.fullmatch(r"[0-9.]{1,16}", obj["version"]) or not re.fullmatch(r"[a-zA-Z0-9 ._+-]{0,48}",obj["model"]):
        return False
    try:
        return str(uuid.UUID(obj["id"])) == obj["id"] and (kind=="exit" or 0<obj["frames"]<=4096 and obj["ms"]>0)
    except ValueError:
        return False


class Inbox:
    def __init__(self, home):
        self.home = home
        self.ctx, self.der = setup(home)
        self.lock = threading.Lock()
        self.output = home/"reports"
        self.output.mkdir(exist_ok=True)
        self.keyfile = home/"clients.json"
        self.clients = json.loads(self.keyfile.read_text()) if self.keyfile.exists() else []
        print("電腦指紋", hashlib.sha256(self.der).hexdigest()[:16].upper(),flush=True)
        self.new_code()

    def new_code(self):
        self.code = f"{secrets.randbelow(100000000):08d}"
        self.until = time.monotonic()+600
        self.attempts = 0
        print("配對碼",self.code,"（10 分鐘內限用一次，每個 APK 各配對一次）",flush=True)

    def process(self, raw):
        parts = raw.split(b" ",2)
        with self.lock:
            if len(parts)==2 and parts[0]==b"PAIR":
                self.attempts += 1
                if time.monotonic()>=self.until or self.attempts>5:
                    self.new_code()
                    return ""
                if not hmac.compare_digest(parts[1],self.code.encode()):
                    return ""
                secret = secrets.token_hex(32)
                self.clients = self.clients[-15:]+[hashlib.sha256(secret.encode()).hexdigest()]
                temp = self.keyfile.with_suffix(".tmp")
                temp.write_text(json.dumps(self.clients))
                temp.replace(self.keyfile)
                print("已配對。等候遊戲報告。",flush=True)
                self.new_code()
                return secret
            if len(parts)!=3 or parts[0]!=b"REPORT" or hashlib.sha256(parts[1]).hexdigest() not in self.clients:
                return ""
            obj = json.loads(parts[2])
            if not validate(obj):
                return ""
            dest = self.output/(obj["id"]+".json")
            if not dest.exists():
                temp = dest.with_suffix(".tmp")
                temp.write_text(json.dumps(obj,sort_keys=True,indent=2),encoding="utf-8")
                temp.replace(dest)
                files = sorted(self.output.glob("????????-????-????-????-????????????.json"),key=lambda x:x.stat().st_mtime_ns)
                for old in files[:-500]:
                    old.unlink()
                msg = f'平均 {obj["fps"]} FPS，1% low {obj["low1"]}，最慢 {obj["worstMs"]} ms' if obj["kind"]=="frames" else f'異常退出 {obj["reason"]}'
                if obj["kind"]=="frames" and "below45" in obj:
                    msg += f'　低於 45 FPS {100*obj["below45"]/obj["frames"]:.1f}%'
                    for key,label in (("gpuWorldMs","道路建築"),("gpuSkyMs","天空"),("gpuDynamicMs","動態物件")):
                        if key in obj:
                            msg += f"　{label} {obj[key]:.2f} ms"
                    if "skyPairs" in obj:
                        delta=obj["gpuSkyMs"]-obj["gpuSkyBaseMs"]
                        msg += f'　體積雲差值 {delta:+.2f} ms（{obj["skyPairs"]} 組）　不透明場景 {obj["gpuOpaqueMs"]:.2f} ms'
                    if "reflectionPairs" in obj:
                        delta=obj["gpuWithReflectionMs"]-obj["gpuNoReflectionMs"]
                        msg += f'　反射差值 {delta:+.2f} ms（{obj["reflectionPairs"]} 組，含反射天空）'
                print(time.strftime("%H:%M:%S"),obj["app"],msg,flush=True)
            return obj["id"]


class Handler(socketserver.BaseRequestHandler):
    def handle(self):
        box=self.server.box
        if not private(self.client_address[0]):
            return
        try:
            self.request.settimeout(4)
            self.request.sendall(struct.pack("!H",len(box.der))+box.der)
            with box.ctx.wrap_socket(self.request,server_side=True) as conn:
                line=conn.makefile("rb").readline(4097)
                if not line.endswith(b"\n") or len(line)>4096:
                    return
                answer=box.process(line[:-1]).encode("ascii")
                conn.sendall(bytes([len(answer)])+answer)
        except (OSError,ValueError,RecursionError):
            pass


def main():
    cli=argparse.ArgumentParser()
    cli.add_argument("--test-local",type=Path,help="Isolated loopback-only test directory")
    cli.add_argument("--setup",action="store_true")
    cli.add_argument("--ip")
    args=cli.parse_args()
    home=args.test_local or HOME
    if args.setup:
        setup(home)
        return
    hosts=sorted({h for h in socket.gethostbyname_ex(socket.gethostname())[2] if private(h) and not h.startswith("127.")})
    if args.test_local:
        host="127.0.0.1"
    elif args.ip in hosts:
        host=args.ip
    elif not hosts:
        raise RuntimeError("找不到區域網路，請先連接家用網路。")
    elif len(hosts)==1:
        host=hosts[0]
    else:
        print("選擇與手機同一區網的電腦 IP")
        for i,h in enumerate(hosts,1):
            print(i,h)
        host=hosts[int(input("編號 > "))-1]
    print("夜弦飛馳  /  私人接收器\n電腦 IP",host,"\n報告保存在",home/"reports")
    box=Inbox(home)
    with socketserver.TCPServer((host,PORT),Handler) as server:
        server.box=box
        server.timeout=1
        print("請保持此視窗開啟，按 Ctrl+C 停止。",flush=True)
        while True:
            server.handle_request()
            if time.monotonic()>=box.until:
                box.new_code()


if __name__=="__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass

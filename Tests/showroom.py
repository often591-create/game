"""Build a portable player for four pairs of actual Android garage captures."""
import base64
import json
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1]) if len(sys.argv)>1 else root/"GrandTour"
preview = root/"Preview"

def table(file, key):
    text = (preview/"src"/(file+".java")).read_text(encoding="utf-8-sig")
    raw = re.search(r"\b"+key+r"=\{([^}]+)\}",text)[1]
    return [value.strip().strip('"') for value in raw.split(",")]

def embed(path, mime):
    return f"data:{mime};base64,"+base64.b64encode(path.read_bytes()).decode()

names = table("Garage","SHORT")
pitches = table("Motor","PITCH")
limits = table("Motor","REDLINE")
times = {}
for line in (out/"Checks"/"SprintTests.log").read_text(encoding="utf-8-sig").splitlines():
    fields = line.split()
    if fields and fields[0].isdigit():
        times[int(fields[0])] = fields[1:]
cars = []
for i, name in enumerate(names):
    cars.append(dict(name=name,pitch=float(pitches[i+12].rstrip("f")),limit=int(limits[i+12]),
        times=times[i+12],clip=embed(preview/"assets"/f"motor{i+4}.wav","audio/wav"),
        photos=[embed(out/"Shots"/f"{angle}{i}.png","image/png") for angle in ("Nose","Stock")]))

page="""<!DOCTYPE html>
<html lang="zh-Hant"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>夜弦飛馳・量產車庫</title>
<style>
*{box-sizing:border-box}body{margin:auto;background:#070e1a;color:#f5f9ff;max-width:1130px;padding:14px 3vw 24px;font:15px/1.6 system-ui,sans-serif;font-variant-numeric:tabular-nums}
header,.row,footer,.stat{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
header{margin:2px 0 12px}header b{font-size:20px}em{color:#78fce1;font-weight:850}small,footer{font-size:13px;color:#a7b8cd}
button{background:#1a2b41;color:#f5f9ff;border:0;border-radius:8px;font:inherit;font-weight:650;padding:9px 14px;cursor:pointer}
button:hover{background:#294663}button[aria-pressed=true],#play{background:#72ffe1;color:#09182b}
button:focus-visible{outline:3px solid #ffba67}figure{margin:0;position:relative;border:1px solid #253447;border-radius:13px;overflow:hidden}
img{display:block;width:100%;aspect-ratio:2}#choices{display:flex;position:absolute;left:16.4%;right:2.1%;bottom:2.2%;height:20.6%}#choices button,figure>button{flex:1;opacity:0;border:2px solid #7cffde;background:transparent}
#choices button:hover,#choices button:focus-visible,figure>button:hover,figure>button:focus-visible{opacity:1}
figure>button{position:absolute;top:42%;width:7%;height:16%;border-radius:48%}#prev{left:2%}#next{right:2%}
.row{padding:14px 17px;background:#0f1e31;margin-top:12px;border-radius:12px}#engine{min-width:118px}#rpm,#time{color:#ffd28d}
#rpm{min-width:76px;text-align:right}input{flex:1;min-width:50px;accent-color:#75f8e0}label{display:flex;align-items:center;gap:12px;flex:1}
#play{min-width:116px}#time{font-weight:bold;margin-left:auto}.stat{margin:12px 3px 8px}footer{margin-top:16px}
@media(max-width:690px){header b{font-size:16px}header{gap:4px}.stat{font-size:13px;gap:1px}.row{gap:10px;padding:12px}label{flex-basis:100%}small{font-size:12px}#time{margin:0}button{font-size:13px;padding:9px}}
</style>
<header><b><em>NEON / DRIVE</em>　量產車庫</b><div><button id="nose">車頭</button> <button id="tail">車尾</button></div></header>
<figure><img id="car" alt="遊戲車庫實際截圖"><button id="prev" aria-label="上一輛"></button><button id="next" aria-label="下一輛"></button><div id="choices"></div></figure>
<section class="stat"><small>點下方車款或按左右方向鍵換車，右上角切換角度。</small><span id="time"></span></section>
<div class="row"><b id="engine"></b><button id="play">▶ 試聽聲浪</button><label>模擬轉速<input id="rev" type="range" min="850" step="10" value="3400"><output id="rpm"></output></label></div>
<footer><span>來自 Android 模擬器的實際畫面與遊戲音效。首次播放需點擊試聽。</span><span>NEON DRIVE　/　0.6</span></footer>
<script>
const cars=__CARS__,byId=id=>document.getElementById(id),audio=new Audio();
let chosen=3,angle=0,playing=false;
audio.loop=true;audio.preservesPitch=false;
const btn=byId('play'),rev=byId('rev');
function tune(){
 const c=cars[chosen],load=(rev.value-850)/(c.limit-850);
 audio.playbackRate=Math.min(2,Math.max(.5,(.55+1.30*load)*c.pitch));audio.volume=.13+.28*load;
 byId('rpm').textContent=rev.value+' rpm';
}
function stop(){playing=false;audio.pause();btn.textContent='▶ 試聽聲浪'}
function play(){playing=true;btn.textContent='Ⅱ 暫停';tune();audio.play().catch(e=>{if(e.name!=='AbortError'){stop();btn.textContent='再試一次'}})}
function show(){
 const c=cars[chosen];byId('car').src=c.photos[angle];byId('car').alt=c.name+(angle?' 車尾':' 車頭');
 byId('tail').setAttribute('aria-pressed',angle===1);byId('nose').setAttribute('aria-pressed',angle===0);
}
function choose(i){
 chosen=(i+cars.length)%cars.length;
 const c=cars[chosen];rev.max=c.limit;audio.src=c.clip;
 byId('engine').textContent=c.name;
 byId('time').textContent='遊戲 400 m　'+c.times[1]+' 秒　/　'+c.times[2]+' km/h';
 tune();show();if(playing)play();
}
cars.forEach((c,i)=>{let b=document.createElement('button');b.setAttribute('aria-label',c.name);b.onclick=()=>choose(i);byId('choices').appendChild(b)});
byId('prev').onclick=()=>choose(chosen-1);byId('next').onclick=()=>choose(chosen+1);
byId('nose').onclick=()=>{angle=0;show()};byId('tail').onclick=()=>{angle=1;show()};
btn.onclick=()=>playing?stop():play();rev.oninput=tune;
document.addEventListener('keydown',e=>{if(e.target!==rev&&['ArrowLeft','ArrowRight'].includes(e.key))choose(chosen+(e.key==='ArrowRight'?1:-1))});
document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()});choose(3);
</script></html>"""
(out/"Showroom.html").write_text(page.replace("__CARS__",json.dumps(cars,ensure_ascii=False)),encoding="utf-8")


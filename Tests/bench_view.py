"""python Tests/bench_view.py <game.csv> <output.html> [--compare B.csv] (offline)."""
import argparse
import json
from pathlib import Path


HEADER = "frame,elapsed_s,frame_ms,width_px,height_px,rt_mode,rt_supported,traffic,adaptive,cpu_load,gpu_load,power,battery"
PREVIOUS = HEADER + (",battery_current_ua,battery_voltage_mv,battery_temp_c,battery_state,sample_age_ms,frame_mj"
                     ",fps_cap,traffic_mode,weather,car,camera,lamps,audio,auto_clock,game_hour,distance_m,rain,workload,version,device,emulator")
EXTENDED = PREVIOUS + ",referenceTest"
LIMIT = 16 * 1024 * 1024

PAGE = r"""<!doctype html>
<html lang="zh-Hant"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<title>夜弦飛馳 · 60 秒實測</title>
<style>
:root{color-scheme:dark;--ink:#081322;--card:#102237;--line:#284058;--text:#edf6ff;--sub:#abc1d6;--mint:#72ffe1;--amber:#ffc272}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at 12% 0%,#123347 0,transparent 40%),var(--ink);font:15px/1.5 system-ui,sans-serif;color:var(--text);font-variant-numeric:tabular-nums}
main{max-width:1060px;margin:auto;padding:30px 24px}
header,.line{display:flex;align-items:center;justify-content:space-between;gap:8px}
small,p,summary{color:var(--sub);font-size:14px}p{margin:8px 0}b{color:var(--mint)}
h1,h2{margin:0;font-size:26px;letter-spacing:.035em}h2{font-size:16px}
header small{display:block;font-size:12px;font-weight:750;color:var(--mint);letter-spacing:.15em}
label,button{border:none;position:relative;display:inline-block;color:var(--ink);background:var(--mint);font:inherit;font-weight:700;padding:11px 17px;border-radius:10px;cursor:pointer}
label:focus-within,button:focus-visible{outline:3px solid white;outline-offset:3px}
input[type=file]{position:absolute;inset:0;opacity:0;width:100%;cursor:pointer}
button{background:var(--line);color:var(--text);padding:7px 12px;font-size:14px}
#error,.warn{color:var(--amber)}#error:empty{display:none}
.grid{display:grid;gap:10px;grid-template-columns:repeat(4,minmax(0,1fr));margin:15px 0}
.grid>div,section{background:var(--card);border:1px solid var(--line);padding:16px;border-radius:14px}
.grid>div:first-child{border-color:#397d79}
.grid strong,.grid b{font-size:clamp(22px,3vw,32px);display:block;margin:3px 0}
.grid span{display:block;color:var(--sub);font-size:13px}
section{margin:12px 0;padding:20px}
canvas{display:block;width:100%;height:215px;touch-action:pan-y;cursor:crosshair}
#resolution{height:125px}
.chart{margin-top:14px}
.line output{color:var(--mint);font-size:17px;font-weight:700}
input[type=range]{width:100%;accent-color:var(--mint);height:28px;margin:0;cursor:pointer}
.selector{border-top:1px solid var(--line);padding:12px 0 0;margin-top:6px}
#point{font-size:16px;font-weight:700}
.sensors{margin-top:8px}.sensors>div{padding:12px;background:#0a192b}
.sensors>div:first-child{border-color:var(--line)}
.sensors strong{font-size:18px}.sensors canvas{height:42px}
summary{cursor:pointer}.legend{font-size:13px}
.files{display:flex;gap:8px;flex-wrap:wrap}.files label:last-child{background:var(--amber)}
#compare[hidden]{display:none}#compare{border-color:#446279}
#pairStatus{font-weight:700}#pairStatus.ok{color:var(--mint)}
table{width:100%;border-collapse:collapse;margin:12px 0;font-size:14px;table-layout:fixed}
td,th{border-bottom:1px solid var(--line);text-align:right;padding:7px 5px;overflow-wrap:anywhere}
td:first-child,th:first-child{text-align:left;color:var(--sub);width:27%}
th:nth-child(2){color:var(--mint)}th:nth-child(3){color:var(--amber)}
button[aria-pressed=true]{background:var(--mint);color:var(--ink)}
.energy strong{font-size:clamp(18px,2vw,25px)}
@media(max-width:720px){
header{flex-wrap:wrap}.files{margin:6px 0}table{font-size:12px}td,th{padding:6px 2px}
main{padding:16px 12px}.grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:7px}
section,.grid>div{padding:11px}h1{font-size:21px}h2{font-size:14px}
label{padding:10px 12px;font-size:14px}.sensors strong{font-size:15px}
small,p{font-size:13px}.line output{font-size:15px}#point{font-size:14px}
canvas{height:180px}#resolution{height:107px}
}
</style></head><body><main>
<header><div><small>夜弦飛馳　/　NEON DRIVE</small><h1>60 秒效能實測</h1></div>
<div class="files"><label>基準 A<input type="file" id="file" accept=".csv,text/csv" aria-label="開啟基準 CSV"></label>
<label>對照 B<input type="file" id="fileB" accept=".csv,text/csv" aria-label="開啟對照 CSV"></label></div></header>
<p>資料只在此瀏覽器分析。可從手機「下載」選取兩次 60 秒測試的 CSV，A 為基準。</p>
<p id="error" role="alert"></p>
<section id="compare" hidden>
<div class="line"><h2>同畫質對照</h2><div><button id="showA">檢視 A</button> <button id="showB">檢視 B</button></div></div>
<p id="pairStatus" class="warn"></p><table><thead><tr><th>測試項目</th><th id="leftTitle">A</th><th id="rightTitle">B</th></tr></thead><tbody id="pairTable"></tbody></table>
<p id="pairReason"></p>
<p>同版本請各跑一次 A 標準直繪與 B 批次繪製。開啟光追時，A 全部重建，B 優先更新既有加速結構。不同版本仍須符合下列條件。</p>
<details><summary>哪些條件要一致</summary><p>請使用同一支手機，固定螢幕亮度、音量與背景程式。報告只核對系統與機型，並未收集裝置序號。兩次都須拔除電源，使用相同解析度、光追、幀率策略、車流密度、天氣、車款、鏡頭、車燈、聲音與日夜模式。</p>
<p>起始電池溫差不得超過 2°C。每秒比對同一段城市戰鬥，允許最多 2 輛車、30 公尺、0.02 個遊戲小時及 0.05 降雨強度的取樣差異。舊版 CSV 沒有原始電流及完整負載設定，僅能列出各自數值。</p></details>
</section>
<div id="report" hidden>
<div class="line"><b id="status"></b><small id="length"></small></div>
<div class="grid">
<div><small>平均 FPS</small><b id="avg"></b><span id="gap"></span></div>
<div><small>1% Low FPS</small><strong id="low"></strong><span>最慢 1% 的平均幀率</span></div>
<div><small>超過 16.67 ms</small><strong id="slow"></strong><span id="count"></span></div>
<div><small>P99 幀時間</small><strong id="p99"></strong><span id="worst"></span></div>
</div>
<section><h2>電池放電估算</h2><div class="grid energy">
<div><small>整機平均功率</small><strong id="meanPower"></strong><span id="covered"></span></div>
<div><small>平均每幀能量</small><strong id="meanEnergy"></strong><span>估算總能量 ÷ 有效幀數</span></div>
<div><small>平均電流</small><strong id="meanCurrent"></strong><span>負值表示放電</span></div>
<div><small>起始 → 結束電池溫度</small><strong id="tempRange"></strong><span id="peakTemp"></span></div>
</div><p id="energyNote"></p><details><summary>估算方式</summary>
<p>每次讀取 Android 電池電流及電壓，以該讀值估算整機功率。每幀毫焦為功率（瓦）乘幀時（毫秒）。功率與電流依各幀時間加權，包含螢幕及背景程式，無法單獨量測遊戲、CPU 或 GPU。</p>
<p>感測器約每秒更新。啟動時只略過第一秒內尚未取得讀值的幀。有效區間至少 59 秒，之後若已接電、電流非負、缺值或讀值超過 2 秒，則不顯示整段平均。單次測試差異仍受溫度與背景工作影響。</p></details></section>
<section>
<div class="line"><h2>每幀耗時</h2><output id="ms"></output></div>
<p class="legend"><span class="warn">琥珀虛線</span> 為 60 FPS 的時間預算，越低越好。</p>
<canvas id="times" aria-label="幀時間折線圖，單位毫秒"></canvas>
<div class="line chart"><h2>內部解析度 · 垂直像素</h2><output id="pixels"></output></div>
<canvas id="resolution" aria-label="內部渲染高度折線圖"></canvas>
<div class="line selector"><output id="point"></output><button type="button" id="jump">跳至最慢幀</button></div>
<input id="slider" type="range" min="0" step="1" aria-label="逐幀檢視">
<small id="settings"></small>
</section>
<section>
<div class="line"><h2>同一時刻的手機讀值</h2><small id="moment"></small></div>
<div class="grid sensors">
<div><small>遊戲 CPU</small><strong id="cpu"></strong><canvas id="cpuGraph" aria-label="CPU 使用率"></canvas></div>
<div><small>GPU 使用率</small><strong id="gpu"></strong><canvas id="gpuGraph" aria-label="GPU 使用率"></canvas></div>
<div><small>整機放電功率</small><strong id="power"></strong><canvas id="powerGraph" aria-label="放電功率"></canvas></div>
<div><small>電量 · 電池溫度</small><strong id="battery"></strong><canvas id="batteryGraph" aria-label="電池溫度"></canvas></div>
<div><small>電池電流</small><strong id="current"></strong><canvas id="currentGraph" aria-label="電池電流"></canvas></div>
<div><small>該幀整機能量估算</small><strong id="energy"></strong><canvas id="energyGraph" aria-label="每幀毫焦"></canvas></div>
</div>
<p id="voltage"></p>
<p>感測器約每秒更新。遊戲 CPU 可跨核心超過 100%。充電中或無讀值時不估算功率，缺值區段留白。</p>
<p>小圖各自縮放，電池小圖顯示溫度。點選圖表或拖曳上方滑桿可逐幀查看。</p>
</section>
<details><summary>指標怎麼看</summary>
<p>平均 FPS 等於總幀數除以總幀時間。1% Low 取最慢的 1% 幀數（無條件進位），以其總幀數除以耗時。P99 為排序後第 99 百分位的幀時間。</p>
<p>每幀耗時超過 1000 ÷ 60 毫秒就會計入超時。即使平均達到 60 FPS，也可能有掉幀。極接近門檻時，CSV 小數精度可能使結果與遊戲稍有差異。</p>
</details></div></main>
<script type="application/json" id="initial">__DATA__</script>
<script type="application/json" id="initialB">__OTHER__</script>
<script>
'use strict';
const target=1000/60;
function parseCSV(text){
 const lines=text.replace(/^\uFEFF/,'').replace(/\r\n/g,'\n').split('\n');
 if(lines[lines.length-1]==='')lines.pop();
 const header=lines.shift(),variant=header==='__EXTENDED__',modern=variant||header==='__PREVIOUS__';
 if((!modern&&header!=='__HEADER__')||!lines.length||lines.length>200000)
  throw Error('請選擇遊戲匯出的 60 秒逐幀 CSV。');
 let sum=0,last=0;
 const data=lines.map((line,k)=>{
  const fail=()=>{throw Error('第 '+(k+2)+' 行資料不完整或數值不正確。')};
  const a=line.split(',');
  if(a.length!==(variant?35:modern?34:13))fail();
  for(let j=0;j<9;j++){
   if(!/^\d+(\.\d+)?([Ee][+-]?\d+)?$/.test(a[j]))fail();
   a[j]=Number(a[j]);
   if(!Number.isFinite(a[j])||(j!==1&&j!==2&&!Number.isSafeInteger(a[j])))fail();
  }
  sum+=a[2];
  if(a[0]!==k+1||a[1]<=last||a[2]<=0||Math.abs(sum-a[1]*1000)>=5||
     !a[3]||!a[4]||a[5]>2||a[6]>1||(!a[6]&&a[5])||a[8]>1)fail();
  last=a[1];
  for(let j=9;j<=12;j++){
   const value=a[j].replace(/^"([^"]*)"$/,'$1');
   if(!/^(—|無讀值|充電中|已接電|)$/.test(value)){
    const valid=j<11?/^\d+%$/:j===11?/^\d+(\.\d+)? W$/:/^(?:\d+%(?:\s+-?\d+(\.\d+)?°C)?|-?\d+(\.\d+)?°C)$/;
    if(value.length>40||!valid.test(value)||((j===10||j===12&&value.includes('%'))&&parseFloat(value)>100))fail();
   }
   a[j]=value||'—';
  }
  if(modern){
   if(variant&&!/^[01]$/.test(a[34]))fail();
   for(let j=13;j<34;j++){
    if(j===16||j>=30&&j<=32){if(!/^[a-zA-Z0-9_.-]{1,256}$/.test(a[j]))fail();continue}
    if(j<=18&&a[j]===''){a[j]=null;continue}
    if(!/^-?\d+(\.\d+)?([Ee][+-]?\d+)?$/.test(a[j]))fail();
    a[j]=Number(a[j]);if(!Number.isFinite(a[j]))fail();
    if(![15,18,27,28,29].includes(j)&&!Number.isSafeInteger(a[j]))fail();
   }
   if(a.slice(19,27).some(x=>x<0)||[25,26,33].some(i=>![0,1].includes(a[i]))||
      a[27]<0||a[27]>24||a[29]<0||a[29]>1)fail();
  }
  return a;
 });
 if(sum<59995||sum-data[data.length-1][2]>=60005)throw Error('CSV 未完整涵蓋一次 60 秒測試。');
 return data;
}
function metrics(data){
 const times=data.map(r=>r[2]),total=times.reduce((a,b)=>a+b,0);
 const sorted=times.slice().sort((a,b)=>a-b),n=times.length,tail=sorted.slice(-Math.ceil(n/100));
 const worst=sorted[n-1];
 return {n,total,avg:1000*n/total,low:1000*tail.length/tail.reduce((a,b)=>a+b,0),
  p99:sorted[Math.ceil(.99*n)-1],worst,index:times.indexOf(worst),slow:times.filter(t=>t>target).length};
}
const fresh=r=>r[17]!=null&&r[17]>=0&&r[17]<=2000;
function frameMJ(r){
 if(r[16]!=='discharging'||r[33]!==0||!fresh(r)||!(r[13]<0&&r[13]>-2147483648&&r[14]>0)||r[18]==null)return NaN;
 const value=-r[13]*r[14]*r[2]/1e9;
 return Math.abs(value-r[18])<=Math.max(1e-8,2e-6*Math.max(Math.abs(r[18]),value))?value:NaN;
}
function temperature(r){
 if(r.length>13)return fresh(r)&&r[15]!=null?r[15]:NaN;
 const match=r[12].match(/(-?\d+(?:\.\d+)?)°C$/);
 return match?Number(match[1]):NaN;
}
function energy(data){
 const reasons=new Set(),legacy=data[0].length===13;
 let frames=0,duration=0,sum=0,ua=0,start=NaN,end=NaN,peak=NaN;
 if(legacy)reasons.add('舊版 CSV 缺少電流、幀率策略與場景設定');
 for(const r of data){
  if(['充電中','已接電'].includes(r[11])||['plugged','charging'].includes(r[16]))reasons.add('充電中或已接電');
  if(r[33]===1)reasons.add('模擬器');
  const t=temperature(r);
  if(Number.isFinite(t)){
   if(!Number.isFinite(start)&&r[1]<=1)start=t;
   if(r[1]>=59)end=t;
   peak=Number.isFinite(peak)?Math.max(peak,t):t;
  }
  if(legacy||!frames&&r[16]==='pending'&&r[1]<=1&&r[18]==null)continue;
  const mj=frameMJ(r);
  if(!Number.isFinite(mj)){reasons.add('缺少有效放電讀值或能量記錄不符');continue}
  sum+=mj;frames++;duration+=r[2];ua+=r[13]*r[2];
 }
 if(!legacy&&duration<59000)reasons.add('放電有效區間不足 59 秒');
 const ok=!reasons.size&&frames>0;
 return {reasons:[...reasons],duration,frames,start,end,peak,watts:ok?sum/duration:NaN,
         mj:ok?sum/frames:NaN,ma:ok?ua/duration/1000:NaN};
}
function compare(a,b){
 const left=energy(a),right=energy(b),why=new Set([...left.reasons,...right.reasons]);
 const check={3:'解析度',4:'解析度',5:'光追模式',6:'光追支援',8:'畫質策略',19:'幀率策略',20:'車流設定',
  21:'天氣',22:'車款',23:'鏡頭',24:'車燈',25:'聲音',26:'日夜模式',30:'負載',32:'裝置型號或系統'};
 for(const [j,label] of Object.entries(check)){
  if(a[0][j]===undefined||b[0][j]===undefined)continue;
  if(a.some(r=>r[j]!==a[0][j])||b.some(r=>r[j]!==a[0][j]))why.add(label+'不同或有變更');
 }
 if(a[0].length>13&&b[0].length>13){
  if([a,b].some(data=>data.some(r=>r[31]!==data[0][31]||['unknown','null'].includes(r[31]))))why.add('版本缺失或有變更');
  if([a,b].some(data=>data.some(r=>r[34]!==data[0][34])))why.add('測試途中切換繪製模式');
  if(a[0][31]===b[0][31]&&(!a[0][34]||!b[0][34]||a[0][34]===b[0][34]))why.add('同版本須使用不同的 A、B 繪製模式');
  if([a,b].some(rows=>!['combat60-v1','combat60-v2'].includes(rows[0][30])))why.add('場景未核實');
  if(a[0][8]||b[0][8])why.add('畫質未鎖定');
  if(!Number.isFinite(left.start)||!Number.isFinite(right.start))why.add('缺少起始電池溫度');
  else if(Math.abs(left.start-right.start)>2)why.add('起始電池溫差逾 2°C');
  let p=0,q=0;
  for(let t=1;t<=60;t++){
   while(p<a.length-1&&a[p][1]<t)p++;
   while(q<b.length-1&&b[q][1]<t)q++;
   const r=a[p],s=b[q],dh=Math.abs(r[27]-s[27]);
   if(Math.min(dh,24-dh)>.02||Math.abs(r[29]-s[29])>.05)why.add('日照時刻或降雨不同');
   if(Math.abs(r[28]-s[28])>30)why.add('路段進度不同');
   if(Math.abs(r[7]-s[7])>2)why.add('實際車流不同');
  }
 }
 return {left,right,reasons:[...why]};
}
const $=id=>document.getElementById(id),put=(id,x)=>$(id).textContent=x;
const mint='#72ffe1',amber='#ffc272';
const fmt=(x,unit='',precision=1)=>Number.isFinite(x)?x.toFixed(precision)+unit:'—';
const signed=x=>(x>0?'+':'')+fmt(x,'%',2);
const runs=[null,null];
const strategy=r=>r[34]==='1'?'A 標準直繪'+(r[5]?' + RT 全重建':''):r[34]==='0'?'B 批次繪製'+(r[5]?' + RT refit':''):'模式未記錄';
function renderPair(){
 const [a,b]=runs;
 $('compare').hidden=!(a&&b);
 if(!a||!b)return;
 const {left,right,reasons}=compare(a,b),m=metrics(a),n=metrics(b);
 const row=$('pairTable');row.replaceChildren();
 const version=r=>r[31]?'v'+r[31]:'舊版 CSV';
 put('leftTitle','A · '+version(a[0]));put('rightTitle','B · '+version(b[0]));
 function add(label,l,r){
  const tr=document.createElement('tr');
  for(const text of [label,l,r]){const td=document.createElement('td');td.textContent=text;tr.appendChild(td)}
  row.appendChild(tr);
 }
 const resolution=r=>r[3]+' × '+r[4];
 const mode=r=>r[6]?['關閉','反射','反射與陰影'][r[5]]:'不支援';
 const pace=r=>r[19]==null?'未記錄':r[19]?r[19]+' FPS':'浮動';
 const settings=r=>r[20]==null?'未記錄':['稀疏','一般','密集','塞車'][r[20]]+' / '+['自動','晴朗','陰天','降雨'][r[21]];
 const range=e=>Number.isFinite(e.start)?fmt(e.start)+' → '+fmt(e.end,'°C'):'—';
 for(const [label,fn] of [['繪製方式',strategy],['裝置',r=>r[32]||'未記錄'],['解析度',resolution],['光追',mode],['幀率策略',pace],['車流 / 天氣',settings]])
  add(label,fn(a[0]),fn(b[0]));
 add('平均 FPS',fmt(m.avg,'',2),fmt(n.avg,'',2));
 add('1% Low',fmt(m.low,'',2),fmt(n.low,'',2));
 add('P99 幀時',fmt(m.p99,' ms',2),fmt(n.p99,' ms',2));
 add('整機平均功率',fmt(left.watts,' W',2),fmt(right.watts,' W',2));
 add('每幀能量',fmt(left.mj,' mJ',2),fmt(right.mj,' mJ',2));
 add('電池溫度',range(left),range(right));
 $('pairStatus').className=reasons.length?'warn':'ok';
 put('pairStatus',reasons.length?'能耗不可比較':'條件相符 · B 相對 A 的整機估算');
 put('pairReason',reasons.length?reasons.join('、')+'。僅列出各次測試讀值。':
     '平均功率 '+signed(100*(right.watts/left.watts-1))+'，每幀能量 '+signed(100*(right.mj/left.mj-1))+'。');
}
let rows=[],stats,graphs=[],current=0;
function draw(graph){
 const canvas=$(graph.id),ctx=canvas.getContext('2d'),ratio=Math.min(2,devicePixelRatio||1);
 const w=canvas.clientWidth,h=canvas.clientHeight,s=graph.small;
 if(!w||!h)return;
 const l=s?1:43,r=w-(s?1:14),t=s?4:12,b=h-(s?4:25),end=rows[rows.length-1][1];
 canvas.width=w*ratio;canvas.height=h*ratio;ctx.scale(ratio,ratio);
 const x=i=>l+rows[i][1]/end*(r-l),y=v=>b-(v-graph.min)/(graph.max-graph.min)*(b-t);
 function line(x1,y1,x2,y2,color){
  ctx.beginPath();ctx.strokeStyle=color;ctx.moveTo(x1,y1);ctx.lineTo(x2,y2);ctx.stroke();
 }
 if(!s){
  ctx.font='11px system-ui';ctx.fillStyle='#abc1d6';ctx.textAlign='right';
  for(let k=0;k<=2;k++){
   const value=graph.max*k/2;
   line(l,y(value),r,y(value),'#30465c');ctx.fillText(value.toFixed(0),l-6,y(value)+4);
  }
  ctx.textAlign='center';
  for(let k=0;k<=4;k++)ctx.fillText(Math.round(k*end/4)+'s',l+(r-l)*k/4,h-6);
 }
 ctx.beginPath();let active=false;
 graph.values.forEach((v,i)=>{
  if(!Number.isFinite(v)){active=false;return}
  if(active){
   if(graph.id!=='times')ctx.lineTo(x(i),y(graph.values[i-1]));
   ctx.lineTo(x(i),y(v));
  }else ctx.moveTo(x(i),y(v));
  active=true;
 });
 ctx.strokeStyle=mint;ctx.lineWidth=s?1.6:1.25;ctx.stroke();
 if(graph.id==='times'){
  ctx.setLineDash([5,4]);line(l,y(target),r,y(target),amber);ctx.setLineDash([]);
 }
 const v=graph.values[current];
 line(x(current),t,x(current),b,'#d4e7ff99');
 if(Number.isFinite(v)){
  ctx.beginPath();ctx.fillStyle=amber;ctx.arc(x(current),y(v),3,0,Math.PI*2);ctx.fill();
 }
}
function select(index){
 current=index;
 const row=rows[index],time=row[1].toFixed(3)+' s';
 $('slider').value=index;
 put('point',time+'　/　第 '+row[0]+' 幀');put('moment',time);
 put('ms',row[2].toFixed(2)+' ms');put('pixels',row[3]+' × '+row[4]);
 const rt=row[6]?['光追關閉','光追反射','光追反射與陰影'][row[5]]:'光追不可用';
 put('settings',strategy(row)+'　·　'+rt+'　·　'+(row[8]?'自適應':'固定畫質')+'　·　車流 '+row[7]+' 輛');
 ['cpu','gpu','power','battery'].forEach((id,i)=>put(id,row[9+i]==='—'?'無讀值':row[9+i]));
 put('current',row[13]&&fresh(row)?fmt(row[13]/1000,' mA'):'無讀值');
 put('energy',fmt(frameMJ(row),' mJ',2));
 put('voltage',fresh(row)?'電壓 '+fmt(row[14],' mV',0)+'　·　距上次電池取樣 '+row[17]+' ms':'此幀沒有可用的電池取樣時間');
 graphs.forEach(draw);
}
function show(run){
 const data=runs[run],m=metrics(data),e=energy(data);
 for(const [i,id] of ['showA','showB'].entries())$(id).setAttribute('aria-pressed',i===run?'true':'false');
 rows=data;stats=m;graphs=[];
 put('error','');$('report').hidden=false;
 put('length',m.n+' 幀 · '+(m.total/1000).toFixed(2)+' s');
 put('status',(run?'B　':'A　')+(!m.slow?'全程達到 60 FPS':m.avg>=60?'平均達標，部分幀超時':'平均未達 60 FPS'));
 $('status').className=m.slow?'warn':'';
 put('avg',m.avg.toFixed(2));put('gap',(m.avg<60?'距目標尚差 ':'超過目標 ')+Math.abs(m.avg-60).toFixed(2)+' FPS');
 put('low',m.low.toFixed(2));put('slow',(m.slow/m.n*100).toFixed(2)+'%');
 put('count',m.slow+' 幀超時');put('p99',m.p99.toFixed(2)+' ms');put('worst','最慢 '+m.worst.toFixed(2)+' ms');
 put('meanPower',fmt(e.watts,' W',2));put('meanEnergy',fmt(e.mj,' mJ',2));put('meanCurrent',fmt(e.ma,' mA'));
 put('covered',e.frames?fmt(e.duration/1000,' 秒有效讀值',2):'無有效讀值');
 put('tempRange',Number.isFinite(e.start)?fmt(e.start)+' → '+fmt(e.end,'°C'):'—');
 put('peakTemp','最高 '+fmt(e.peak,'°C'));
 put('energyNote',e.reasons.length?'能耗不可比較。'+e.reasons.join('、')+'。':'整機放電估算涵蓋 '+e.frames+' 幀。');
 $('energyNote').className=e.reasons.length?'warn':'';
 function graph(id,values,small=false){
  const max=values.reduce((a,v)=>Number.isFinite(v)?Math.max(a,v):a,id==='times'?target:1);
  const min=values.reduce((a,v)=>Number.isFinite(v)?Math.min(a,v):a,0);
  graphs.push({id,values,small,min:Math.floor(min*1.08),max:Math.ceil(max*1.08)});
 }
 graph('times',rows.map(r=>r[2]));graph('resolution',rows.map(r=>r[4]));
 ['cpu','gpu','power','battery'].forEach((id,k)=>graph(id+'Graph',
  rows.map(r=>k===3?temperature(r):parseFloat(r[k+9])),true));
 graph('currentGraph',rows.map(r=>r[13]&&fresh(r)?r[13]/1000:NaN),true);
 graph('energyGraph',rows.map(frameMJ),true);
 $('slider').max=rows.length-1;select(m.index);
}
function load(text,run=0){
 runs[run]=parseCSV(text);
 renderPair();show(run);
}
function atPointer(event){
 if(!rows.length)return;
 const el=event.currentTarget,box=el.getBoundingClientRect(),small=el.id.endsWith('Graph');
 const time=(event.clientX-box.left-(small?1:43))/(box.width-(small?2:57))*rows[rows.length-1][1];
 let l=0,r=rows.length-1;
 while(l<r){let i=(l+r)>>1;if(rows[i][1]<time)l=i+1;else r=i}
 if(l&&time-rows[l-1][1]<rows[l][1]-time)l--;
 select(l);
}
for(const el of document.querySelectorAll('canvas')){
 el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);atPointer(e)};
 el.onpointermove=e=>{if(el.hasPointerCapture(e.pointerId))atPointer(e)};
}
$('slider').oninput=e=>select(+e.target.value);
$('jump').onclick=()=>select(stats.index);
window.onresize=()=>graphs.forEach(draw);
$('showA').onclick=()=>show(0);$('showB').onclick=()=>show(1);
const request=[0,0];
for(const [run,name] of ['file','fileB'].entries())$(name).onchange=async event=>{
 const file=event.target.files[0];if(!file)return;
 const id=++request[run];event.target.value='';
 try{
  if(file.size>__LIMIT__)throw Error('檔案過大，請選取單次 60 秒實測的 CSV。');
  const text=await file.text();if(id===request[run])load(text,run);
 }catch(e){if(id===request[run])put('error',e.message+(rows.length?' 仍顯示前次資料。':''))}
};
try{
 load(JSON.parse($('initial').textContent));
 const other=JSON.parse($('initialB').textContent);if(other)load(other,1);
}catch(e){put('error',e.message)}
</script></body></html>"""


def render(text, other=None):
    def payload(content):
        if content is None:
            return "null"
        content = content.lstrip("\ufeff")
        if content.partition("\n")[0].rstrip("\r") not in (HEADER, PREVIOUS, EXTENDED):
            raise ValueError("請使用遊戲匯出的逐幀 CSV")
        return json.dumps(content, ensure_ascii=False).replace("<", "\\u003c")
    page = PAGE.replace("__HEADER__", HEADER).replace("__PREVIOUS__", PREVIOUS).replace("__EXTENDED__", EXTENDED).replace("__LIMIT__", str(LIMIT))
    left, right = page.split("__DATA__")
    return left + payload(text) + right.replace("__OTHER__", payload(other))


def main():
    parser = argparse.ArgumentParser(description="將夜弦飛馳的實測 CSV 轉為離線報告")
    parser.add_argument("csv", type=Path)
    parser.add_argument("html", type=Path)
    parser.add_argument("--compare", type=Path, help="加入第二份實測 CSV")
    args = parser.parse_args()
    inputs = [args.csv] + ([args.compare] if args.compare else [])
    if any(p.resolve() == args.html.resolve() for p in inputs):
        parser.error("輸出檔與輸入檔不可相同")
    try:
        if any(p.stat().st_size > LIMIT for p in inputs):
            parser.error("請選擇單次 60 秒測試的 CSV")
        page = render(*(p.read_text(encoding="utf-8-sig") for p in inputs))
        args.html.write_text(page, encoding="utf-8")
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()

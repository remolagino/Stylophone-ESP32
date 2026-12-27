#pragma once
#include <pgmspace.h>

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Stylophone S3</title>
<style>
  :root{--bg:#131417;--panel:#1e2026;--card:#272a32;--gold:#d4af37;--gold2:#f3da84;--txt:#eef0f4;--mut:#9aa1ad;--acc:#e05a3a;--bdr:#363a45}
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  body{margin:0;font-family:system-ui,-apple-system,sans-serif;background:var(--bg);color:var(--txt);padding:12px}
  .wrap{max-width:760px;margin:0 auto}
  .top{background:linear-gradient(180deg,#2c2f37,#191b20);border:1px solid var(--bdr);border-top:4px solid var(--gold);border-radius:12px;padding:14px 16px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;margin-bottom:12px}
  .brand{font-weight:800;letter-spacing:.06em;font-size:1.15rem;color:var(--gold2)}
  .status{font-size:.82rem;color:var(--mut);display:flex;align-items:center;gap:8px}
  .dot{width:10px;height:10px;border-radius:50%;background:var(--gold);box-shadow:0 0 8px var(--gold)}
  .tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-bottom:12px}
  .tab{background:var(--panel);border:1px solid var(--bdr);color:var(--mut);padding:10px;border-radius:9px;font-weight:700;cursor:pointer;text-align:center}
  .tab.active{background:linear-gradient(135deg,var(--gold2),var(--gold));color:#131417;border-color:var(--gold2)}
  .pane{display:none;background:var(--panel);border:1px solid var(--bdr);border-radius:12px;padding:14px;margin-bottom:12px}
  .pane.active{display:block}
  .row{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px;margin-bottom:10px}
  .ctrl{background:var(--card);border:1px solid var(--bdr);border-radius:9px;padding:10px}
  .ctrl label{display:flex;justify-content:space-between;font-size:.82rem;color:var(--gold2);font-weight:600;margin-bottom:6px}
  input[type=range]{width:100%;accent-color:var(--gold)}
  .btns{display:flex;gap:6px;flex-wrap:wrap}
  .btn{flex:1;min-width:64px;background:#191b20;color:var(--txt);border:1px solid var(--bdr);border-radius:7px;padding:8px 10px;font-weight:700;cursor:pointer;font-size:.85rem}
  .btn.on{background:var(--gold);color:#131417;border-color:var(--gold2)}
  .btn.acc{background:var(--acc);color:#fff;border-color:var(--acc)}
  .kbd-box{background:#0e0f12;border:1px solid var(--bdr);border-radius:12px;padding:10px}
  .kbd-title{font-size:.78rem;color:var(--mut);margin-bottom:8px;display:flex;justify-content:space-between}
  .kbd{display:grid;grid-template-columns:repeat(10,1fr);gap:4px}
  .key{height:52px;border-radius:5px;border:1px solid #96771c;background:linear-gradient(180deg,var(--gold2),var(--gold) 70%,#a8841e);color:#1a1505;font-weight:800;font-size:.75rem;display:flex;align-items:flex-end;justify-content:center;padding-bottom:5px;cursor:pointer;user-select:none}
  .key.sharp{background:linear-gradient(180deg,#3a3d47,#1c1e24);color:var(--gold2);border-color:var(--gold)}
  .key:active,.key.hit{transform:translateY(2px);filter:brightness(1.25)}
  .seq-row{display:grid;grid-template-columns:56px repeat(8,1fr);gap:4px;align-items:center;margin-bottom:6px}
  .seq-lbl{font-size:.75rem;font-weight:700;color:var(--gold2)}
  .step{height:28px;border-radius:4px;border:1px solid var(--bdr);background:#181a20;cursor:pointer}
  .step.on{background:var(--acc);border-color:#ff8668}
</style>
</head>
<body>
<div class="wrap">
  <div class="top">
    <div class="brand">STYLOPHONE · S3</div>
    <div class="status"><span class="dot" id="ledDot"></span><span id="stTxt">Connecté (192.168.4.1)</span></div>
  </div>

  <div class="tabs">
    <div class="tab active" onclick="showTab('stylo',this)">Stylophone</div>
    <div class="tab" onclick="showTab('moog',this)">Minimoog</div>
    <div class="tab" onclick="showTab('tr808',this)">TR-808</div>
  </div>

  <div id="stylo" class="pane active">
    <div class="row">
      <div class="ctrl">
        <label><span>LED RGB (GPIO21)</span><span id="vLed">Blink</span></label>
        <div class="btns">
          <button class="btn on" id="led_blink" onclick="setLed('blink')">Blink</button>
          <button class="btn" id="led_octave" onclick="setLed('octave')">Octave</button>
          <button class="btn" id="led_rainbow" onclick="setLed('rainbow')">RGB</button>
          <button class="btn" id="led_off" onclick="setLed('off')">Off</button>
        </div>
      </div>
      <div class="ctrl">
        <label><span>Octave</span><span id="vOct">0</span></label>
        <div class="btns">
          <button class="btn" onclick="stepOct(-1)">OCT -</button>
          <button class="btn" onclick="setOct(0)">Reset</button>
          <button class="btn" onclick="stepOct(1)">OCT +</button>
        </div>
      </div>
    </div>
    <div class="row">
      <div class="ctrl">
        <label><span>Forme d'onde (Switch 3 pos)</span><span id="vWave">Saw</span></label>
        <div class="btns">
          <button class="btn on" id="w_0" onclick="setWave(0,'Saw')">Saw</button>
          <button class="btn" id="w_1" onclick="setWave(1,'Square')">Square</button>
          <button class="btn" id="w_2" onclick="setWave(2,'Tri')">Tri</button>
        </div>
      </div>
      <div class="ctrl">
        <label><span>Vibrato</span><span id="vVib">25%</span></label>
        <input type="range" min="0" max="100" value="25" oninput="setParam('vibrato',this.value,'vVib','%')">
      </div>
      <div class="ctrl">
        <label><span>Réverbe</span><span id="vRev">30%</span></label>
        <input type="range" min="0" max="100" value="30" oninput="setParam('reverb',this.value,'vRev','%')">
      </div>
    </div>
  </div>

  <div id="moog" class="pane">
    <div class="row">
      <div class="ctrl"><label><span>Cutoff (Ladder 24dB)</span><span id="vCut">70%</span></label><input type="range" min="0" max="100" value="70" oninput="setParam('cutoff',this.value,'vCut','%')"></div>
      <div class="ctrl"><label><span>Résonance</span><span id="vRes">35%</span></label><input type="range" min="0" max="100" value="35" oninput="setParam('reso',this.value,'vRes','%')"></div>
      <div class="ctrl"><label><span>Glide / Portamento</span><span id="vGld">15%</span></label><input type="range" min="0" max="100" value="15" oninput="setParam('glide',this.value,'vGld','%')"></div>
    </div>
    <div class="row">
      <div class="ctrl"><label><span>Attack</span><span id="vAtk">5%</span></label><input type="range" min="0" max="100" value="5" oninput="setParam('attack',this.value,'vAtk','%')"></div>
      <div class="ctrl"><label><span>Release</span><span id="vRel">40%</span></label><input type="range" min="0" max="100" value="40" oninput="setParam('release',this.value,'vRel','%')"></div>
    </div>
  </div>

  <div id="tr808" class="pane">
    <div class="row">
      <div class="ctrl">
        <label><span>Séquenceur 808 (bat la LED !)</span><span id="vBpm">120 BPM</span></label>
        <input type="range" min="60" max="180" value="120" oninput="setParam('bpm',this.value,'vBpm',' BPM')">
      </div>
      <div class="ctrl">
        <label><span>Transport</span><span id="vTr">Stop</span></label>
        <div class="btns">
          <button class="btn" id="btnTr" onclick="toggleTr()">Play TR-808</button>
        </div>
      </div>
    </div>
    <div id="seq"></div>
  </div>

  <div class="kbd-box">
    <div class="kbd-title"><span>Clavier virtuel de test (20 touches · flash LED RGB)</span><span id="lastNote">—</span></div>
    <div class="kbd" id="kbd"></div>
  </div>
</div>

<script>
const notes=["A","A#","B","C","C#","D","D#","E","F","F#","G","G#","A2","A#2","B2","C2","C#2","D2","D#2","E2"];
let st={octave:0,wave:0,ledMode:"blink",trPlay:0};

function api(q){fetch("/api/set?"+q,{method:"POST"}).catch(()=>{});}
function showTab(id,el){
  document.querySelectorAll('.pane').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  document.getElementById(id).classList.add('active');el.classList.add('active');
}
function setLed(m){
  st.ledMode=m;document.getElementById('vLed').textContent=m;
  ['blink','octave','rainbow','off'].forEach(k=>document.getElementById('led_'+k).classList.toggle('on',k===m));
  api('ledMode='+m);
}
function setOct(v){st.octave=Math.max(-2,Math.min(2,v));document.getElementById('vOct').textContent=st.octave;api('octave='+st.octave);}
function stepOct(d){setOct(st.octave+d);}
function setWave(w,name){
  st.wave=w;document.getElementById('vWave').textContent=name;
  [0,1,2].forEach(i=>document.getElementById('w_'+i).classList.toggle('on',i===w));
  api('wave='+w);
}
function setParam(k,v,lbl,suf){document.getElementById(lbl).textContent=v+suf;api(k+'='+v);}
function toggleTr(){
  st.trPlay=st.trPlay?0:1;
  const b=document.getElementById('btnTr');
  b.textContent=st.trPlay?'Stop TR-808':'Play TR-808';
  b.classList.toggle('acc',!!st.trPlay);
  document.getElementById('vTr').textContent=st.trPlay?'Playing':'Stop';
  api('trPlay='+st.trPlay);
}

// Build 20-key test keyboard
const kbd=document.getElementById('kbd');
notes.forEach((n,i)=>{
  const d=document.createElement('div');
  d.className='key'+(n.includes('#')?' sharp':'');
  d.textContent=n;
  d.onclick=()=>{
    document.getElementById('lastNote').textContent='Note: '+n+' (oct '+st.octave+')';
    d.classList.add('hit');setTimeout(()=>d.classList.remove('hit'),160);
    api('note='+i);
  };
  kbd.appendChild(d);
});

// Build mini 8-step preview grid for TR-808 UI
const seq=document.getElementById('seq');
[["KICK",[1,0,0,0,1,0,0,0]],["SNARE",[0,0,1,0,0,0,1,0]],["HIHAT",[1,1,1,1,1,1,1,1]]].forEach(([name,pat])=>{
  const r=document.createElement('div');r.className='seq-row';
  r.innerHTML='<div class="seq-lbl">'+name+'</div>';
  pat.forEach(on=>{
    const s=document.createElement('div');s.className='step'+(on?' on':'');
    s.onclick=()=>s.classList.toggle('on');
    r.appendChild(s);
  });
  seq.appendChild(r);
});

fetch('/api/state').then(r=>r.json()).then(d=>{
  if(d.ledMode) setLed(d.ledMode);
  if(typeof d.octave==='number') setOct(d.octave);
}).catch(()=>{});
</script>
</body>
</html>
)rawliteral";

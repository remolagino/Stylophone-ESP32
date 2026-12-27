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
  .tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:12px}
  .tab{background:var(--panel);border:1px solid var(--bdr);color:var(--mut);padding:9px 4px;border-radius:9px;font-weight:700;cursor:pointer;text-align:center;font-size:.86rem}
  input[type=text],input[type=password],select{width:100%;background:#131417;color:var(--txt);border:1px solid var(--bdr);border-radius:7px;padding:8px;font-size:.9rem;margin-bottom:8px}
  a{color:var(--gold2)}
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
  .kbd-title{font-size:.78rem;color:var(--mut);margin-bottom:6px;display:flex;justify-content:space-between}
  .kbd-svg{width:100%;height:auto;display:block;border-radius:6px;touch-action:none;user-select:none}
  .kpad{cursor:pointer;transition:filter .08s}
  .kpad:hover{filter:brightness(1.12)}
  .kpad.hit{fill:#fff3b0!important;filter:brightness(1.25)}
  .klbl{font-family:system-ui,sans-serif;font-weight:700;fill:#d8dce4;pointer-events:none;user-select:none}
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
    <div class="tab" onclick="showTab('wifi',this)">Wi-Fi</div>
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

  <div id="wifi" class="pane">
    <div class="row">
      <div class="ctrl">
        <label><span>Statut Wi-Fi domestique</span><span id="wStat">Non connecté</span></label>
        <div id="wInfo" style="font-size:.86rem;color:var(--mut);margin-bottom:8px">Connecté en mode AP (192.168.4.1)</div>
        <div class="btns">
          <button class="btn" onclick="scanWifi()">Scanner Wi-Fi</button>
          <button class="btn" onclick="refreshState()">Rafraîchir</button>
          <button class="btn" onclick="forgetWifi()">Oublier</button>
        </div>
      </div>
      <div class="ctrl">
        <label><span>Connexion à ton Wi-Fi (stylophone.local)</span><span>NVS</span></label>
        <select id="wList" onchange="if(this.value)document.getElementById('wSsid').value=this.value"><option value="">— Cliquer sur Scanner Wi-Fi —</option></select>
        <input type="text" id="wSsid" placeholder="Nom du réseau Wi-Fi (SSID)">
        <input type="password" id="wPass" placeholder="Mot de passe Wi-Fi">
        <button class="btn on" style="width:100%" onclick="saveWifi()">Connecter &amp; Sauvegarder</button>
      </div>
    </div>
  </div>

  <div class="kbd-box">
    <div class="kbd-title"><span>Clavier Stylophone 20 touches (cliquable · flash LED RGB)</span><span id="lastNote">—</span></div>
    <svg id="kbdSvg" class="kbd-svg" viewBox="8 8 141 44" xmlns="http://www.w3.org/2000/svg">
      <defs>
        <linearGradient id="gNat" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#e7d294"/><stop offset="100%" stop-color="#c3a455"/></linearGradient>
        <linearGradient id="gShp" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#f3e2ae"/><stop offset="100%" stop-color="#d4b86a"/></linearGradient>
      </defs>
      <polygon points="12,24.5 20.5,16 136.5,16 145,24.5 145,44 12,44" fill="#15161a" stroke="#2f323b" stroke-width="0.4"/>
      <g id="kbdPads">
        <polygon class="kpad" data-i="0" data-n="1 (A)" points="12,44 12,24.5 20.5,16 20.63,16 20.63,28.07 22.80,30.13 25.88,30.13 25.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="2" data-n="2 (B)" points="26.13,44 26.13,30.13 29.20,30.13 31.38,28.07 31.38,16 36.38,16 36.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="3" data-n="3 (C)" points="36.63,44 36.63,16 41.63,16 41.63,28.07 43.80,30.13 46.88,30.13 46.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="5" data-n="4 (D)" points="47.13,44 47.13,30.13 50.20,30.13 52.25,28.25 54.30,30.13 57.38,30.13 57.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="7" data-n="5 (E)" points="57.63,44 57.63,30.13 60.70,30.13 62.88,28.07 62.88,16 67.88,16 67.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="8" data-n="6 (F)" points="68.13,44 68.13,16 73.13,16 73.13,28.07 75.30,30.13 78.38,30.13 78.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="10" data-n="7 (G)" points="78.63,44 78.63,30.13 81.70,30.13 83.75,28.25 85.80,30.13 88.88,30.13 88.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="12" data-n="8 (A2)" points="89.13,44 89.13,30.13 92.20,30.13 94.25,28.25 96.30,30.13 99.38,30.13 99.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="14" data-n="9 (B2)" points="99.63,44 99.63,30.13 102.70,30.13 104.88,28.07 104.88,16 109.88,16 109.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="15" data-n="10 (C2)" points="110.13,44 110.13,16 115.13,16 115.13,28.07 117.30,30.13 120.38,30.13 120.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="17" data-n="11 (D2)" points="120.63,44 120.63,30.13 123.70,30.13 125.75,28.25 127.80,30.13 130.88,30.13 130.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="19" data-n="12 (E2)" points="131.13,44 131.13,30.13 134.20,30.13 136.38,28.07 136.38,16 136.5,16 145,24.5 145,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="1" data-n="1.5 (A#)" points="20.88,16 31.13,16 31.13,27.88 29.13,29.88 22.88,29.88 20.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="4" data-n="3.5 (C#)" points="41.88,16 52.13,16 52.13,27.88 50.13,29.88 43.88,29.88 41.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="6" data-n="4.5 (D#)" points="52.38,16 62.63,16 62.63,27.88 60.63,29.88 54.38,29.88 52.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="9" data-n="6.5 (F#)" points="73.38,16 83.63,16 83.63,27.88 81.63,29.88 75.38,29.88 73.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="11" data-n="7.5 (G#)" points="83.88,16 94.13,16 94.13,27.88 92.13,29.88 85.88,29.88 83.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="13" data-n="8.5 (A#2)" points="94.38,16 104.63,16 104.63,27.88 102.63,29.88 96.38,29.88 94.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="16" data-n="10.5 (C#2)" points="115.38,16 125.63,16 125.63,27.88 123.63,29.88 117.38,29.88 115.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
        <polygon class="kpad" data-i="18" data-n="11.5 (D#2)" points="125.88,16 136.13,16 136.13,27.88 134.13,29.88 127.88,29.88 125.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.35"/>
      </g>
      <g class="klbl" font-size="3.2" text-anchor="middle">
        <text x="19.5" y="49">1</text><text x="31.25" y="49">2</text><text x="41.75" y="49">3</text><text x="52.25" y="49">4</text><text x="62.75" y="49">5</text><text x="73.25" y="49">6</text><text x="83.75" y="49">7</text><text x="94.25" y="49">8</text><text x="104.75" y="49">9</text><text x="115.25" y="49">10</text><text x="125.75" y="49">11</text><text x="137.5" y="49">12</text>
        <text x="26" y="13.2">1.5</text><text x="47" y="13.2">3.5</text><text x="57.5" y="13.2">4.5</text><text x="78.5" y="13.2">6.5</text><text x="89" y="13.2">7.5</text><text x="99.5" y="13.2">8.5</text><text x="120.5" y="13.2">10.5</text><text x="131" y="13.2">11.5</text>
      </g>
    </svg>
  </div>
</div>

<script>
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

// Interactive Stylophone SVG keyboard (click + touch)
document.querySelectorAll('#kbdPads .kpad').forEach(p=>{
  p.addEventListener('pointerdown',e=>{
    e.preventDefault();
    const idx=p.getAttribute('data-i'), name=p.getAttribute('data-n');
    document.getElementById('lastNote').textContent='Touche '+name+' · oct '+st.octave;
    p.classList.add('hit');setTimeout(()=>p.classList.remove('hit'),180);
    api('note='+idx);
  });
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

function refreshState(){
  fetch('/api/state').then(r=>r.json()).then(d=>{
    if(d.ledMode) setLed(d.ledMode);
    if(typeof d.octave==='number') setOct(d.octave);
    const stEl=document.getElementById('stTxt'), ws=document.getElementById('wStat'), wi=document.getElementById('wInfo');
    if(d.wifiConnected){
      stEl.innerHTML='Wi-Fi OK · <a href="'+d.mdns+'">stylophone.local</a>';
      ws.textContent='Connecté';
      wi.innerHTML='Réseau : <b>'+d.wifiSsid+'</b><br>IP : <b>'+d.wifiIp+'</b><br>Adresse : <a href="'+d.mdns+'">'+d.mdns+'</a>';
    } else {
      stEl.textContent='AP (192.168.4.1)';
      ws.textContent='Non connecté';
      wi.textContent=d.wifiSsid ? ('En attente de connexion à '+d.wifiSsid+'...') : 'Aucun réseau enregistré (mode AP seul)';
    }
  }).catch(()=>{});
}
function scanWifi(){
  const sel=document.getElementById('wList');
  sel.innerHTML='<option>Scan en cours...</option>';
  fetch('/api/wifi/scan').then(r=>r.json()).then(list=>{
    sel.innerHTML='<option value="">— Choisir un réseau ('+list.length+') —</option>';
    list.forEach(n=>{
      const o=document.createElement('option');o.value=n.ssid;o.textContent=n.ssid+' ('+n.rssi+' dBm)';
      sel.appendChild(o);
    });
  }).catch(()=>{sel.innerHTML='<option>Erreur de scan</option>';});
}
function saveWifi(){
  const ssid=document.getElementById('wSsid').value.trim(), pass=document.getElementById('wPass').value;
  if(!ssid){alert('Entre ou choisis un SSID');return;}
  const body='ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass);
  fetch('/api/wifi/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body})
    .then(()=>{document.getElementById('wStat').textContent='Connexion...';setTimeout(refreshState,4000);});
}
function forgetWifi(){
  fetch('/api/wifi/forget',{method:'POST'}).then(()=>setTimeout(refreshState,500));
}
refreshState();
</script>
</body>
</html>
)rawliteral";


// --- État global ---
let st = { octave:0, wave:0, vibrato:25, reverb:30, driveMode:"off", drive:50, ledMode:"blink", bpm:120, trPlay:0, webAudio:false, engine:"stylo" };
let activeTab = 'stylo';
const OWNER_SESSION_KEY = 'stylo_owner_last_session_v1';
let _ownerSessionRestored = false, _ownerSaveTimer = null, _applyingSession = false, _guestInteracted = false;
// Déclarations WebAudio tout en haut (zéro Temporal Dead Zone avant sync*UI !)
let ctx = null, voice = null, noiseBuf = null, pinkBuf = null, metal808Buf = null;
let pulseWave25 = null, pulseWaveNarrow = null, tbSquareWave = null;
let mixBus = null, junoChorus = null, junoGlobalLfo = null, arpFreeLfo = null, arpFreeLfoSqr = null;
let sharedNoise = null, fxShaper = null, fxCab = null, fxDriveTrim = null, fxRevMaster = null;
let masterComp = null, compMakeup = null, masterLim = null, masterGain = null;
let activeOh = null;
let junoBend = 0, junoMod = 0, fsScale = 1;
let recDest = null, recMedia = null, recChunks = [], recTimer = null, recStartMs = 0, recMime = '';
const _curveCache = {};
let moog = {
  o1Range:-1, o1Wave:"sawtooth", o1Vol:85, o1On:true,
  o2Range:-1, o2Wave:"sawtooth", o2Vol:75, o2On:true, o2Detune:8,
  o3Range:-2, o3Wave:"square",   o3Vol:65, o3On:true, o3Detune:-6, o3KbCtrl:true,
  noiseVol:10, noiseOn:false, noiseType:"white", extInOn:true, overload:15,
  glide:20, lfoRate:5.5, lfoWave:"triangle", lfoDepth:15,
  oscMod:true, modSrcA:"osc3", modSrcB:"lfo", modMix:100,
  driveMode:"off", drive:45, reverb:25,
  filterMode:"lowpass", filterMod:false, kbCtrl1:true, kbCtrl2:false, fDecayOn:true, lDecayOn:true,
  cutoff:1150, reso:30, contour:55, fAttack:12, fDecay:280, fSustain:20,
  attack:12, decay:220, sustain:75
};

const RANGES = [["LO",-5],["32'",-2],["16'",-1],["8'",0],["4'",1],["2'",2]];
const WAVES  = [["Tri","triangle"],["Saw","sawtooth"],["Sqr","square"],["Pls","pulse"]];
const PRESETS = {
  bass:  {o1Range:-1,o1Wave:"sawtooth",o1Vol:90,o1On:true, o2Range:-1,o2Wave:"sawtooth",o2Vol:80,o2On:true,o2Detune:9,  o3Range:-2,o3Wave:"square",o3Vol:70,o3On:true,o3Detune:-5,o3KbCtrl:true, noiseOn:false,noiseVol:5,noiseType:"white",overload:28, glide:25,lfoRate:5.5,lfoWave:"triangle",lfoDepth:10,oscMod:true,modSrcA:"osc3",modSrcB:"lfo",modMix:100, driveMode:"off",   drive:35,reverb:15, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:false,fDecayOn:true, lDecayOn:true, cutoff:780, reso:34,contour:62,fAttack:8,  fDecay:240,fSustain:15, attack:8,  decay:220,sustain:65},
  lead:  {o1Range:0, o1Wave:"sawtooth",o1Vol:85,o1On:true, o2Range:0, o2Wave:"pulse",   o2Vol:70,o2On:true,o2Detune:12, o3Range:1, o3Wave:"triangle",o3Vol:45,o3On:true,o3Detune:-8,o3KbCtrl:true,noiseOn:false,noiseVol:0,noiseType:"white",overload:25, glide:55,lfoRate:6.2,lfoWave:"triangle",lfoDepth:22,oscMod:true,modSrcA:"osc3",modSrcB:"lfo",modMix:100, driveMode:"off",   drive:45,reverb:30, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:true, lDecayOn:true, cutoff:1350,reso:36,contour:55,fAttack:12, fDecay:320,fSustain:32, attack:12, decay:300,sustain:80},
  waldo: {o1Range:0, o1Wave:"sawtooth",o1Vol:82,o1On:true, o2Range:0, o2Wave:"square",  o2Vol:72,o2On:true,o2Detune:12, o3Range:-1,o3Wave:"square",  o3Vol:48,o3On:true,o3Detune:-9, o3KbCtrl:true,noiseOn:false,noiseVol:0,noiseType:"pink", overload:35, glide:35,lfoRate:6.2,lfoWave:"triangle",lfoDepth:18,oscMod:true,modSrcA:"osc3",modSrcB:"lfo",modMix:100, driveMode:"crunch",drive:48,reverb:25, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:false,lDecayOn:true, cutoff:1650,reso:26,contour:44,fAttack:10, fDecay:260,fSustain:36, attack:10, decay:180,sustain:82},
  pad:   {o1Range:0, o1Wave:"sawtooth",o1Vol:75,o1On:true, o2Range:0, o2Wave:"pulse",   o2Vol:75,o2On:true,o2Detune:15, o3Range:-5,o3Wave:"triangle",o3Vol:0, o3On:false,o3Detune:0,o3KbCtrl:false,noiseOn:true, noiseVol:14,noiseType:"pink", overload:10, glide:80,lfoRate:1.8,lfoWave:"triangle",lfoDepth:30,oscMod:false,modSrcA:"osc3",modSrcB:"lfo",modMix:70,  driveMode:"off",   drive:0, reverb:65, filterMode:"lowpass",filterMod:true, kbCtrl1:false,kbCtrl2:true, fDecayOn:true, lDecayOn:true, cutoff:1250,reso:22,contour:32,fAttack:280,fDecay:900,fSustain:48, attack:320,decay:650,sustain:85},
  acid:  {o1Range:-1,o1Wave:"sawtooth",o1Vol:100,o1On:true,o2Range:-1,o2Wave:"square",  o2Vol:40,o2On:false,o2Detune:0, o3Range:-2,o3Wave:"sawtooth",o3Vol:0, o3On:false,o3Detune:0,o3KbCtrl:true, noiseOn:false,noiseVol:0,noiseType:"white",overload:55, glide:40,lfoRate:5.0,lfoWave:"triangle",lfoDepth:12,oscMod:false,modSrcA:"osc3",modSrcB:"lfo",modMix:100, driveMode:"off",   drive:65,reverb:20, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:false,fDecayOn:true, lDecayOn:false,cutoff:420, reso:72,contour:90,fAttack:5,  fDecay:180,fSustain:5,  attack:5,  decay:180,sustain:35},
  stylo: {o1Range:0, o1Wave:"square",  o1Vol:90,o1On:true, o2Range:0, o2Wave:"sawtooth",o2Vol:35,o2On:true,o2Detune:2,  o3Range:0, o3Wave:"triangle",o3Vol:0, o3On:false,o3Detune:0,o3KbCtrl:true, noiseOn:false,noiseVol:0,noiseType:"white",overload:15, glide:0, lfoRate:6.0,lfoWave:"triangle",lfoDepth:28,oscMod:true,modSrcA:"osc3",modSrcB:"lfo",modMix:100, driveMode:"off",   drive:40,reverb:20, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:false,lDecayOn:false,cutoff:2400,reso:15,contour:12,fAttack:5,  fDecay:100,fSustain:75, attack:5,  decay:80, sustain:90}
};

const IS_STATIC_DEMO = (location.hostname.indexOf('github.io') !== -1 || location.protocol === 'file:');
const TOKEN_KEY = 'stylo_owner_token_v1';
let espAuth = {
  token: (function(){ try{ return localStorage.getItem(TOKEN_KEY) || ''; }catch(e){ return ''; } })(),
  isOwner: false,
  hasOwner: false,
  pairing: false,
  pairingLeft: 0,
  wifiConnected: false,
  wifiIp: '',
  loaded: false
};
let _webAudioUserOff = false;
function canControlEsp(){ return !IS_STATIC_DEMO && espAuth.isOwner; }
function isLocalAudioOnly(){ return IS_STATIC_DEMO || !espAuth.isOwner; }
function espHeaders(extra){
  const h = Object.assign({}, extra || {});
  if(espAuth.token) h['X-Stylo-Token'] = espAuth.token;
  return h;
}
function saveAuthToken(tok){
  espAuth.token = tok || '';
  try{
    if(tok) localStorage.setItem(TOKEN_KEY, tok);
    else localStorage.removeItem(TOKEN_KEY);
  }catch(e){}
}
function onEspControlLost(msg){
  const wasOwner = espAuth.isOwner;
  espAuth.isOwner = false;
  saveAuthToken('');
  Object.keys(_apiPending).forEach(k=>{ delete _apiPending[k]; });
  syncAuthUI();
  if(wasOwner && msg){
    const m = document.getElementById('authMsg');
    if(m) m.textContent = msg;
  }
}
const _apiPending = {};
let _apiTimer = null, _apiInFlight = false, _apiWatchdog = null;
// File FIFO temps réel avec coalescing sur glissando (zéro accumulation de latence !)
const _noteQueue = [];
let _noteInFlight = false;
function apiNote(q){
  if(!canControlEsp()) return;
  if(q === 'noteOff=-1'){
    // Relâchement complet : annule les glissandos en attente non envoyés et envoie noteOff=-1 tout de suite !
    _noteQueue.length = 0;
    _noteQueue.push(q);
  } else if(q.indexOf('note=') === 0 && q.indexOf('&rel=') > 0 && _noteQueue.length > 0){
    // Glissando rapide : remplace le glissando en attente par la toute dernière touche (garde le rel initial, sauf si retour sur la même touche !)
    const last = _noteQueue[_noteQueue.length - 1];
    if(last.indexOf('note=') === 0){
      const relPos = last.indexOf('&rel=');
      const keepRel = relPos > 0 ? last.slice(relPos) : q.slice(q.indexOf('&rel='));
      const newNote = q.slice(0, q.indexOf('&rel='));
      _noteQueue[_noteQueue.length - 1] = (newNote.slice(5) === keepRel.slice(5)) ? newNote : (newNote + keepRel);
    } else {
      _noteQueue.push(q);
    }
  } else {
    _noteQueue.push(q);
    while(_noteQueue.length > 6){
      const dropIdx = _noteQueue.findIndex(item => item.indexOf('noteOff=') !== 0);
      if(dropIdx >= 0) _noteQueue.splice(dropIdx, 1);
      else break;
    }
  }
  _flushNoteApi();
}
function _flushNoteApi(){
  if(_noteInFlight || !_noteQueue.length) return;
  if(!canControlEsp()){ _noteQueue.length = 0; return; }
  const q = _noteQueue.shift();
  _noteInFlight = true;
  let settled = false, wd = null;
  const done = ()=>{
    if(wd){ clearTimeout(wd); wd = null; }
    if(settled) return; settled = true;
    _noteInFlight = false;
    if(_noteQueue.length) _flushNoteApi();
  };
  wd = setTimeout(done, 1500);
  fetch('/api/set', {
    method:'POST',
    headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),
    body:q
  }).then(r=>{
    if(r.status === 403) onEspControlLost();
  }).catch(()=>{}).then(done);
}
function api(q){
  if(!canControlEsp()) return;
  const eq = q.indexOf('=');
  const k = eq > 0 ? q.slice(0, eq) : q;
  _apiPending[k] = q;
  if(!_apiTimer) _apiTimer = setTimeout(_flushApi, 110);
  scheduleOwnerSessionSave();
}
function _flushApi(){
  _apiTimer = null;
  if(!canControlEsp()){ Object.keys(_apiPending).forEach(k=>{ delete _apiPending[k]; }); return; }
  if(_apiInFlight){ _apiTimer = setTimeout(_flushApi, 110); return; }
  const allKeys = Object.keys(_apiPending);
  if(!allKeys.length) return;
  // Découpe en paquets de 35 paramètres max en POST body (évite toute limite de longueur URL sur ESP32)
  const keys = allKeys.slice(0, 35);
  const body = keys.map(k=>_apiPending[k]).join('&');
  for(let i=0;i<keys.length;i++) delete _apiPending[keys[i]];
  _apiInFlight = true;
  const done = ()=>{
    if(_apiWatchdog){ clearTimeout(_apiWatchdog); _apiWatchdog = null; }
    if(!_apiInFlight) return;
    _apiInFlight = false;
    const rem = Object.keys(_apiPending).length;
    if(canControlEsp() && rem && !_apiTimer) _apiTimer = setTimeout(_flushApi, rem >= 20 ? 30 : 100);
  };
  _apiWatchdog = setTimeout(done, 2000);
  fetch('/api/set', {
    method:'POST',
    headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),
    body:body
  }).then(r=>{
    if(r.status === 403) onEspControlLost('Contrôle repris par un autre appareil -> passage en Mode Invité WebAudio.');
  }).catch(()=>{}).then(done);
}
function cancelFrom(param, t){
  try{
    if(param.cancelAndHoldAtTime) param.cancelAndHoldAtTime(t);
    else param.cancelScheduledValues(t);
  }catch(e){
    try{ param.cancelScheduledValues(t); }catch(e2){}
  }
}
function smoothParam(param, val, tau, atTime){
  if(!param || !ctx || !isFinite(val)) return;
  const now = (typeof atTime === 'number' && atTime > ctx.currentTime) ? atTime : ctx.currentTime;
  try{
    cancelFrom(param, now);
    param.setTargetAtTime(val, now, tau || 0.015);
  }catch(e){}
}
function safeCut(hz){
  const maxHz = ctx ? Math.min(13500, ctx.sampleRate * 0.30) : 13500;
  return Math.max(55, Math.min(maxHz, isFinite(hz) ? hz : 1000));
}
function safeVcfModCents(depthPct, baseCut){
  const c = Math.max(55, baseCut || 1000);
  const headroom = Math.max(180, Math.min(2400, 1200 * Math.log2(15000 / c)));
  return (Math.max(0, Math.min(100, depthPct)) / 100) * headroom;
}
function applyVcfQ(filters, resoPct, is12dB){
  if(!filters || !filters.length) return;
  const r = Math.max(0, Math.min(100, resoPct)) / 100;
  if(is12dB || filters.length === 1){
    smoothParam(filters[0].Q, 0.71 + r * 10.5, 0.015);
  } else {
    // Cascade 24 dB/oct stable : étage 1 doux + étage 2 résonant (évite le pic instable +38 dB Q1*Q2 !)
    smoothParam(filters[0].Q, 0.71 + r * 2.1, 0.015);
    smoothParam(filters[1].Q, 0.71 + r * 7.5, 0.015);
  }
}
function toggleBarFold(barId, btnId, forceState){
  const bar = document.getElementById(barId);
  const btn = document.getElementById(btnId);
  if(!bar) return;
  const col = (typeof forceState === 'boolean') ? forceState : !bar.classList.contains('collapsed');
  bar.classList.toggle('collapsed', col);
  if(btn) btn.textContent = col ? '▸' : '▾';
  try{
    const saved = JSON.parse(localStorage.getItem('stylo_folds_v1') || '{}');
    saved[barId] = col;
    localStorage.setItem('stylo_folds_v1', JSON.stringify(saved));
  }catch(e){}
  applyFsScale();
}
(function restoreBarFolds(){
  try{
    const saved = JSON.parse(localStorage.getItem('stylo_folds_v1') || '{}');
    if(saved.songBar) toggleBarFold('songBar', 'btnFoldSong', true);
    if(saved.arpBar)  toggleBarFold('arpBar',  'btnFoldArp',  true);
  }catch(e){}
})();
function toggleKbdBox(){
  const box = document.getElementById('kbdBox');
  const btn = document.getElementById('btnKbd');
  if(!box) return;
  const open = box.classList.toggle('kbd-hidden') === false;
  document.body.classList.toggle('kbd-open', open);
  if(btn) btn.classList.toggle('on', open);
  applyFsScale();
  if(open && box.scrollIntoView){
    try{ box.scrollIntoView({ behavior:'smooth', block:'nearest' }); }catch(e){}
  }
}
function isFullscreenNow(){
  if(document.fullscreenElement || document.webkitFullscreenElement) return true;
  if(window.screen && Math.abs(window.innerWidth - screen.width) <= 2 && Math.abs(window.innerHeight - screen.height) <= 2) return true;
  return false;
}
function applyFsScale(){
  const wrap = document.querySelector('.wrap');
  if(!wrap) return;
  const isFs = isFullscreenNow() && window.innerWidth >= 976;
  document.body.classList.toggle('fs-mode', isFs);
  if(!isFs){
    fsScale = 1;
    wrap.style.transform = '';
    wrap.style.marginTop = '';
    wrap.style.marginBottom = '';
    return;
  }
  wrap.style.transform = '';
  wrap.style.marginTop = '';
  wrap.style.marginBottom = '';
  const natH = Math.max(200, wrap.offsetHeight);
  const availW = window.innerWidth - 16;
  const availH = window.innerHeight - 16;
  const scaleX = availW / 960;
  const scaleY = availH / natH;
  let s = Math.min(scaleX, scaleY, 2.4);
  if(s < 0.90 && scaleX > 0.95) s = Math.min(scaleX, 0.95);
  fsScale = s;
  wrap.style.transform = 'scale(' + s.toFixed(4) + ')';
  wrap.style.marginBottom = Math.round(natH * (s - 1)) + 'px';
  const spareH = availH - natH * s;
  wrap.style.marginTop = (spareH > 4 ? Math.round(spareH / 2) : 0) + 'px';
}
function toggleFullscreen(){
  const d = document, el = d.documentElement;
  const isFs = d.fullscreenElement || d.webkitFullscreenElement;
  try{
    if(!isFs){
      const req = el.requestFullscreen || el.webkitRequestFullscreen || el.msRequestFullscreen;
      if(req){ const p = req.call(el); if(p && p.catch) p.catch(()=>{}); }
    } else {
      const ex = d.exitFullscreen || d.webkitExitFullscreen || d.msExitFullscreen;
      if(ex){ const p = ex.call(d); if(p && p.catch) p.catch(()=>{}); }
    }
  }catch(e){}
}
function syncFsBtn(){
  const isFs = !!(document.fullscreenElement || document.webkitFullscreenElement);
  const b = document.getElementById('btnFs');
  if(b){
    b.classList.toggle('on', isFs);
    b.textContent = isFs ? '✕ Quitter plein écran' : '⛶ Plein écran';
  }
  applyFsScale();
  setTimeout(applyFsScale, 120);
}
document.addEventListener('fullscreenchange', syncFsBtn);
document.addEventListener('webkitfullscreenchange', syncFsBtn);
window.addEventListener('resize', applyFsScale);
let _authPollTimer = null;
function toggleWifiDrawer(){
  const w = document.getElementById('wifi');
  const open = !w.classList.contains('active');
  w.classList.toggle('active', open);
  document.getElementById('btnWifiTop').classList.toggle('open', open);
  if(_authPollTimer){ clearInterval(_authPollTimer); _authPollTimer = null; }
  if(open && !IS_STATIC_DEMO){
    refreshState();
    _authPollTimer = setInterval(()=>{ if(w.classList.contains('active')) refreshState(); }, 2500);
  }
  applyFsScale();
}
function showTab(id,el){
  document.querySelectorAll('.pane:not(#wifi)').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  const pane = document.getElementById(id);
  if(pane) pane.classList.add('active');
  if(el) el.classList.add('active');
  activeTab = id;
  if(!_applyingSession && !espAuth.isOwner && espAuth.loaded) _guestInteracted = true;
  if(id==='stylo' || id==='moog' || id==='juno' || id==='odyssey' || id==='proone'){
    if(st.engine !== id){
      stopNote();
      stopAllJunoPoly();
      st.engine = id;
      const names = {stylo:'STYLO-S3', moog:'MINI-D', juno:'JUN-106', odyssey:'ODYSSEY MK3', proone:'PRO-1'};
      document.getElementById('engLbl').textContent = names[id];
      api('engine='+id);
      if(id==='proone' && po.drone) playNote(poLastNoteIdx, true);
    }
  }
  scheduleOwnerSessionSave();
  applyFsScale();
}
function setLed(m){
  st.ledMode=m; document.getElementById('vLed').textContent=m;
  ['blink','octave','rainbow','off'].forEach(k=>document.getElementById('led_'+k).classList.toggle('on',k===m));
  api('ledMode='+m);
}
function setOct(v){
  st.octave=Math.max(-2,Math.min(2,v));
  const txt = (st.octave>0?'+':'')+st.octave;
  document.getElementById('vOct').textContent=txt;
  const mxo=document.getElementById('mx_v_oct'); if(mxo) mxo.textContent=txt;
  if(voice && ctx && typeof voice.noteIdx === 'number'){
    const now = ctx.currentTime;
    const newHz = noteFreq(voice.noteIdx);
    voice.baseHz = newHz;
    const duoLoHz = (voice.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.min(...heldKeys)) : newHz;
    const duoHiHz = (voice.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : newHz;
    voice.oscs.forEach(x=>{
      if(x.kbTrack === false) return;
      const vn = (x.n === 11) ? 1 : x.n;
      const hz = (voice.engine==='odyssey' && vn===2) ? duoHiHz : duoLoHz;
      const f = (voice.engine==='odyssey') ? arpVcoHz(vn, hz)
        : (voice.engine==='proone') ? poOscHz(vn===2 ? 'B' : 'A', newHz)
        : (hz * Math.pow(2, x.range));
      x.osc.frequency.cancelScheduledValues(now);
      x.osc.frequency.setTargetAtTime(f, now, 0.012);
    });
    if(voice.engine==='odyssey'){
      const h1 = arpVcoHz(1, duoLoHz), h2 = arpVcoHz(2, duoHiHz);
      if(voice.ring1) smoothParam(voice.ring1.frequency, h1, 0.012);
      if(voice.ring2) smoothParam(voice.ring2.frequency, h2, 0.012);
      const syncHz = safeCut(Math.max(h1 * 1.12, h2));
      if(voice.syncBp)   smoothParam(voice.syncBp.frequency, syncHz, 0.012);
      if(voice.syncBp2)  smoothParam(voice.syncBp2.frequency, safeCut(syncHz * 2), 0.012);
      if(voice.syncPeak) smoothParam(voice.syncPeak.frequency, syncHz, 0.012);
      updateArpLivePwm(1); updateArpLivePwm(2);
    }
    if(voice.engine==='juno') updateJunoLivePwm();
  }
  if(st.engine==='juno' && ctx){
    const now = ctx.currentTime;
    Object.keys(junoPolyVoices).forEach(k=>{
      const jv = junoPolyVoices[k];
      if(!jv) return;
      const newHz = noteFreq(jv.noteIdx);
      jv.baseHz = newHz;
      jv.oscs.forEach(x=>{ smoothParam(x.osc.frequency, newHz * Math.pow(2, x.range), 0.012); });
    });
    updateJunoLivePwm();
  }
  api('octave='+st.octave);
}
function stepOct(d){ setOct(st.octave+d); }
const STYLO_WAVES = ["sawtooth","square","triangle"];
function setWave(w,name){
  st.wave=w; document.getElementById('vWave').textContent=name;
  [0,1,2].forEach(i=>document.getElementById('w_'+i).classList.toggle('on',i===w));
  if(voice && voice.engine==='stylo' && voice.oscs[0]) voice.oscs[0].osc.type = STYLO_WAVES[w];
  api('wave='+w);
}
function setParam(k,v,lbl,suf){
  st[k]=v; document.getElementById(lbl).textContent=v+suf;
  if(voice && voice.engine==='stylo' && k==='vibrato' && voice.lfoGain){
    smoothParam(voice.lfoGain.gain, (v/100)*45, 0.02);
  }
  api(k+'='+v);
}

// --- MIXER CENTRALISÉ (Volumes + Sends Drive & Reverb + Compresseur Master + Sidechain Kick) ---
const COMP_PRESETS = {
  off:     { on:false, thresh:0,   ratio:1,   atk:10, rel:150, makeup:0 },
  glue:    { on:true,  thresh:-12, ratio:2.5, atk:25, rel:150, makeup:1.5 },
  punch:   { on:true,  thresh:-15, ratio:3.5, atk:22, rel:110, makeup:3 },
  french:  { on:true,  thresh:-18, ratio:4.5, atk:14, rel:160, makeup:4 },
  limiter: { on:true,  thresh:-5,  ratio:16,  atk:2,  rel:90,  makeup:2 }
};
let mixer = {
  synth: {vol:80, mute:false, drive:false, reverb:true},
  tb:    {vol:75, mute:false, drive:true,  reverb:false},
  tr:    {vol:85, mute:false, drive:false, reverb:false},
  driveMode: 'disto', drive: 55, reverb: 35, master: 85,
  compOn: true, compPreset: 'glue', compThresh: -14, compRatio: 2.5, compAtk: 25, compRel: 160, compMakeup: 2,
  scDepth: 0, scRel: 160, scSynth: true, scTb: true
};
function setMixVol(ch, v){ mixer[ch].vol=v; document.getElementById('mx_v_'+ch).textContent=v+'%'; applyMixerAudio(); api('mx_'+ch+'_v='+v); }
function togMixSend(ch, fx){ mixer[ch][fx]=!mixer[ch][fx]; syncMixerUI(); applyMixerAudio(); api('mx_'+ch+'_'+fx+'='+(mixer[ch][fx]?1:0)); }
function togMixMute(ch){ mixer[ch].mute=!mixer[ch].mute; syncMixerUI(); applyMixerAudio(); api('mx_'+ch+'_m='+(mixer[ch].mute?1:0)); }
function setMasterDriveMode(m){ mixer.driveMode=m; syncMixerUI(); applyMixerAudio(); api('mx_dm='+m); }
function setMasterFxParam(k, v, lbl, suf){ mixer[k]=v; document.getElementById(lbl).textContent=v+suf; applyMixerAudio(); api('mx_'+k+'='+v); }
function setCompPreset(name){
  const p = COMP_PRESETS[name]; if(!p) return;
  mixer.compPreset = name;
  mixer.compOn = p.on;
  mixer.compThresh = p.thresh;
  mixer.compRatio = p.ratio;
  mixer.compAtk = p.atk;
  mixer.compRel = p.rel;
  mixer.compMakeup = p.makeup;
  syncMixerUI(); applyMixerAudio();
  api('mx_compOn='+(p.on?1:0)); api('mx_compThresh='+p.thresh); api('mx_compRatio='+p.ratio);
  api('mx_compAtk='+p.atk); api('mx_compRel='+p.rel); api('mx_compMakeup='+p.makeup);
}
function setCompParam(k, v){
  mixer[k] = v;
  mixer.compOn = true;
  mixer.compPreset = 'custom';
  syncMixerUI(); applyMixerAudio();
  api('mx_compOn=1'); api('mx_'+k+'='+v);
}
function setScPreset(pct){
  mixer.scDepth = pct;
  syncMixerUI(); applyMixerAudio();
  api('mx_scDepth='+pct);
}
function setScParam(k, v){
  mixer[k] = v;
  syncMixerUI(); applyMixerAudio();
  api('mx_'+k+'='+v);
}
function togScTarget(k){
  mixer[k] = !mixer[k];
  syncMixerUI(); applyMixerAudio();
  api('mx_'+k+'='+(mixer[k]?1:0));
}
function makeMxTicksSvg(){
  let s = '<svg viewBox="0 0 46 46">';
  for(let i = 0; i <= 10; i++){
    const a = (-135 + i * 27) * Math.PI / 180;
    const r1 = (i % 5 === 0) ? 17.5 : 19, r2 = 22;
    const x1 = (23 + r1 * Math.sin(a)).toFixed(1), y1 = (23 - r1 * Math.cos(a)).toFixed(1);
    const x2 = (23 + r2 * Math.sin(a)).toFixed(1), y2 = (23 - r2 * Math.cos(a)).toFixed(1);
    s += '<line x1="'+x1+'" y1="'+y1+'" x2="'+x2+'" y2="'+y2+'" stroke="'+(i%5===0?'#d2d8e4':'#697184')+'" stroke-width="'+(i%5===0?'1.4':'1')+'"/>';
  }
  return s + '</svg>';
}
function pushMixerToEsp(){
  ['synth','tb','tr'].forEach(ch=>{
    const m = mixer[ch];
    api('mx_'+ch+'_v='+m.vol);
    api('mx_'+ch+'_m='+(m.mute?1:0));
    api('mx_'+ch+'_drive='+(m.drive?1:0));
    api('mx_'+ch+'_reverb='+(m.reverb?1:0));
  });
  api('mx_dm='+mixer.driveMode);
  api('mx_drive='+mixer.drive);
  api('mx_reverb='+mixer.reverb);
  api('mx_master='+mixer.master);
  api('mx_compOn='+(mixer.compOn?1:0));
  api('mx_compThresh='+mixer.compThresh);
  api('mx_compRatio='+mixer.compRatio);
  api('mx_compAtk='+mixer.compAtk);
  api('mx_compRel='+mixer.compRel);
  api('mx_compMakeup='+mixer.compMakeup);
  api('mx_scDepth='+mixer.scDepth);
  api('mx_scRel='+mixer.scRel);
  api('mx_scSynth='+(mixer.scSynth?1:0));
  api('mx_scTb='+(mixer.scTb?1:0));
}
function applyMxKnobVal(k, v){
  if(k === 'drive'){ setMasterFxParam('drive', v, 'mx_v_drv', '%'); syncMixerUI(); }
  else if(k === 'reverb'){ setMasterFxParam('reverb', v, 'mx_v_rev', '%'); syncMixerUI(); }
  else if(k === 'scDepth' || k === 'scRel') setScParam(k, v);
  else setCompParam(k, v);
}
function initMixerKnobs(){
  document.querySelectorAll('.mxk').forEach(el => {
    el.insertAdjacentHTML('afterbegin', makeMxTicksSvg());
    const k = el.dataset.mx;
    const min = +el.dataset.min, max = +el.dataset.max, step = +(el.dataset.step || 1);
    const defVal = +el.dataset.def;
    let drag = false, sy = 0, sv = 0;
    const clampStep = val => {
      const c = Math.max(min, Math.min(max, val));
      return Math.round(c / step) * step;
    };
    el.addEventListener('pointerdown', e => {
      e.preventDefault(); drag = true; sy = e.clientY; sv = mixer[k];
      try{ el.setPointerCapture(e.pointerId); }catch(err){}
    });
    el.addEventListener('pointermove', e => {
      if(!drag) return;
      const nv = clampStep(sv + ((sy - e.clientY) / 115) * (max - min));
      if(nv !== mixer[k]) applyMxKnobVal(k, nv);
    });
    const end = e => {
      if(!drag) return; drag = false;
      try{ el.releasePointerCapture(e.pointerId); }catch(err){}
    };
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    el.addEventListener('wheel', e => {
      e.preventDefault();
      const nv = clampStep(mixer[k] + (e.deltaY < 0 ? step : -step));
      if(nv !== mixer[k]) applyMxKnobVal(k, nv);
    }, {passive:false});
    const resetDef = () => applyMxKnobVal(k, defVal);
    el.addEventListener('dblclick', resetDef);
    bindTouchDoubleTap(el, resetDef);
  });
}
function syncMixerUI(){
  ['synth','tb','tr'].forEach(ch=>{
    const m = mixer[ch];
    const rEl = document.getElementById('mx_r_'+ch); if(rEl) rEl.value = m.vol;
    document.getElementById('mx_v_'+ch).textContent = m.vol+'%';
    document.getElementById('mx_d_'+ch).classList.toggle('on', m.drive);
    document.getElementById('mx_r_s_'+ch).classList.toggle('on', m.reverb);
    const mb = document.getElementById('mx_m_'+ch);
    mb.classList.toggle('on', m.mute); mb.textContent = m.mute ? 'MUTED' : 'MUTE';
  });
  document.getElementById('mx_drv_lbl').textContent = mixer.driveMode.charAt(0).toUpperCase()+mixer.driveMode.slice(1);
  document.querySelectorAll('#mx_drv_sel .pill').forEach(b=>b.classList.toggle('on', b.dataset.m===mixer.driveMode));
  document.getElementById('mx_v_drv').textContent = mixer.drive+'%';
  document.getElementById('mx_v_rev').textContent = mixer.reverb+'%';
  const mstEl = document.getElementById('mx_r_mst'); if(mstEl) mstEl.value = mixer.master;
  document.getElementById('mx_v_mst').textContent = mixer.master+'%';
  // Compresseur Master
  const cLbl = document.getElementById('mx_cmp_lbl');
  if(cLbl){
    cLbl.textContent = !mixer.compOn ? 'OFF' : (mixer.compPreset==='custom' ? 'CUSTOM' : mixer.compPreset.toUpperCase());
    cLbl.style.color = mixer.compOn ? '#62d478' : '#8b92a0';
  }
  document.querySelectorAll('#mx_cmp_sel .pill').forEach(b=>b.classList.toggle('on', b.dataset.p===mixer.compPreset));
  document.getElementById('mx_v_cth').textContent = mixer.compThresh + ' dB';
  document.getElementById('mx_v_crat').textContent = mixer.compRatio + ':1';
  document.getElementById('mx_v_catk').textContent = mixer.compAtk + ' ms';
  document.getElementById('mx_v_crel').textContent = mixer.compRel + ' ms';
  document.getElementById('mx_v_cmk').textContent = (mixer.compMakeup > 0 ? '+' : '') + mixer.compMakeup + ' dB';
  // Sidechain Kick
  const scLbl = document.getElementById('mx_sc_lbl');
  if(scLbl){
    scLbl.textContent = mixer.scDepth > 0 ? (mixer.scDepth + '% PUMP') : 'OFF';
    scLbl.style.color = mixer.scDepth > 0 ? '#52d4ff' : '#8b92a0';
  }
  document.querySelectorAll('#mx_sc_sel .pill').forEach(b=>b.classList.toggle('on', +b.dataset.v===mixer.scDepth));
  document.getElementById('mx_sc_synth').classList.toggle('on', mixer.scSynth);
  document.getElementById('mx_sc_tb').classList.toggle('on', mixer.scTb);
  document.getElementById('mx_v_scd').textContent = mixer.scDepth + '%';
  document.getElementById('mx_v_scr').textContent = mixer.scRel + ' ms';
  // Rotation des potentiomètres rotatifs du rack 19"
  document.querySelectorAll('.mxk').forEach(el => {
    const k = el.dataset.mx;
    const min = +el.dataset.min, max = +el.dataset.max;
    const v = mixer[k];
    if(v === undefined) return;
    const norm = Math.max(0, Math.min(1, (v - min) / (max - min)));
    const deg = -135 + norm * 270;
    const cap = el.querySelector('.mxk-cap');
    if(cap) cap.style.transform = 'rotate(' + deg.toFixed(1) + 'deg)';
  });
}

// --- Construction des potentiomètres rotatifs authentiques Minimoog Model D ---
const MOOG_WAVES_5 = [["Tri","triangle"],["Saw","sawtooth"],["Sqr","square"],["Pls L","pulse"],["Pls E","pulse_n"]];
const MOOG_KNOB_VALS = {
  glide:'v_gld', modMix:'v_mmx', lfoDepth:'v_lfd', lfoRate:'v_lfr',
  o2Detune:'v_o2d', o3Detune:'v_o3d', overload:'v_ovl',
  cutoff:'v_cut', reso:'v_res', contour:'v_cnt',
  fAttack:'v_fatk', fDecay:'v_fdk', fSustain:'v_fsus',
  attack:'v_atk', decay:'v_dec', sustain:'v_sus'
};
function fmtMoogVal(k, v){
  if(k==='lfoRate') return (v<1 ? v.toFixed(2) : (v<20 ? v.toFixed(1) : Math.round(v))) + 'Hz';
  if(k==='cutoff')  return v>=1000 ? (v/1000).toFixed(1)+'k' : (Math.round(v)+'Hz');
  if(k==='glide' || k==='fAttack' || k==='fDecay' || k==='attack' || k==='decay')
    return v>=1000 ? (v/1000).toFixed(1)+'s' : (Math.round(v)+'ms');
  if(k==='o3Detune' && moog.o3Range === -5){
    const hz = moogOscFreq(3, 220, -5, v, false);
    return (hz < 10 ? hz.toFixed(1) : Math.round(hz)) + 'Hz';
  }
  if(k==='o2Detune' || k==='o3Detune'){
    if(v === 0) return '0ct';
    const sg = v > 0 ? '+' : '';
    return (Math.abs(v) >= 100 && v % 100 === 0) ? (sg + (v/100) + 'st') : (sg + v + 'ct');
  }
  if(k==='modMix'){
    const aN = moog.modSrcA==='osc3' ? 'O3' : 'FEG';
    const bN = moog.modSrcB==='lfo'  ? 'LFO' : 'NS';
    if(v >= 99) return '100% ' + bN;
    if(v <= 1)  return '100% ' + aN;
    return (100-v) + '/' + v;
  }
  return Math.round(v) + '%';
}
function mkValToNorm(el, val){
  const mn = +el.dataset.min, mx = +el.dataset.max;
  if(el.dataset.log === '1'){
    const c = Math.max(mn, Math.min(mx, val));
    return Math.log(c / mn) / Math.log(mx / mn);
  }
  return Math.max(0, Math.min(1, (val - mn) / (mx - mn)));
}
function mkNormToVal(el, norm){
  const n = Math.max(0, Math.min(1, norm));
  const mn = +el.dataset.min, mx = +el.dataset.max;
  if(el.dataset.log === '1'){
    const raw = mn * Math.pow(mx / mn, n);
    if(el.dataset.k === 'lfoRate'){
      if(raw < 1) return Math.round(raw * 100) / 100;
      if(raw < 20) return Math.round(raw * 10) / 10;
      return Math.round(raw);
    }
    return Math.round(raw);
  }
  return Math.round(mn + n * (mx - mn));
}
function setMkAngle(el, deg){
  const sk = el ? el.querySelector('.mk-skirt') : null;
  if(sk) sk.style.setProperty('--ang', deg.toFixed(1) + 'deg');
}
function makeMoogTicksSvg(scale){
  const cx = 28, cy = 28;
  const pt = (deg, r) => {
    const rad = (deg - 90) * Math.PI / 180;
    return [cx + r * Math.cos(rad), cy + r * Math.sin(rad)];
  };
  let s = '';
  const tick = (deg, r1, r2, w) => {
    const a = pt(deg, r1), b = pt(deg, r2);
    s += '<line x1="'+a[0].toFixed(1)+'" y1="'+a[1].toFixed(1)+'" x2="'+b[0].toFixed(1)+'" y2="'+b[1].toFixed(1)+'" stroke="#e4e1d8" stroke-width="'+(w||1)+'"/>';
  };
  const lbl = (deg, r, txt, sz) => {
    const p = pt(deg, r);
    s += '<text x="'+p[0].toFixed(1)+'" y="'+(p[1]+1.6).toFixed(1)+'" fill="#d8d5cc" font-size="'+(sz||4.8)+'" font-weight="800" text-anchor="middle" font-family="system-ui,sans-serif">'+txt+'</text>';
  };
  if(scale === 'range'){
    const angs = [-125, -75, -25, 25, 75, 125];
    RANGES.forEach((r, i) => { tick(angs[i], 18.5, 21.5, 1.2); lbl(angs[i], 25.5, r[0], 4.7); });
  } else if(scale === 'wave'){
    const angs = [-115, -57.5, 0, 57.5, 115];
    const paths = [
      'M-3.5,2 L0,-2.2 L3.5,2',                       // Tri
      'M-3.5,2 L2.5,-2.2 V2',                         // Saw
      'M-3.5,2 V-2 H0 V2 H3.5',                       // Sqr 50%
      'M-3.5,2 V-2 H-1 V2 H3.5',                      // Pls Wide
      'M-3.5,2 V-2 H-2.2 V2 H3.5'                     // Pls Narrow
    ];
    angs.forEach((a, i) => {
      tick(a, 18.5, 21, 1.1);
      const p = pt(a, 25.2);
      s += '<path d="'+paths[i]+'" transform="translate('+p[0].toFixed(1)+','+p[1].toFixed(1)+')" fill="none" stroke="#e4e1d8" stroke-width="1.15" stroke-linejoin="round"/>';
    });
  } else if(scale === 'detune'){
    for(let i=0; i<=14; i++){
      const d = -135 + i * (270/14);
      tick(d, 19, (i===7||i===0||i===14)?22.5:21.2, i===7?1.4:0.9);
    }
    lbl(-135, 26, '-7', 4.5); lbl(-58, 26, '-3', 4.5); lbl(0, 25.5, '0', 4.7); lbl(58, 26, '+3', 4.5); lbl(135, 26, '+7', 4.5);
  } else if(scale === 'cut'){
    for(let i=0; i<=8; i++){
      const d = -135 + i * (270/8);
      tick(d, 19, (i%2===0)?22.2:21, i===4?1.3:0.9);
    }
    lbl(-135, 26, '-4', 4.6); lbl(-67.5, 26, '-2', 4.6); lbl(0, 25.5, '0', 4.7); lbl(67.5, 26, '+2', 4.6); lbl(135, 26, '+4', 4.6);
  } else if(scale === 'time'){
    for(let i=0; i<=10; i++){
      const d = -135 + i * 27;
      tick(d, 19, (i%2===0)?22:20.8, 0.9);
    }
    lbl(-130, 26.2, 'MS', 4.2); lbl(0, 25.5, '.5', 4.4); lbl(130, 26.2, 'S', 4.4);
  } else {
    for(let i=0; i<=10; i++){
      const d = -135 + i * 27;
      tick(d, 19, (i%2===0)?22:20.8, i%2===0?1.1:0.8);
      if(i%2===0) lbl(d, 26, String(i), 4.6);
    }
  }
  return '<svg class="mk-ticks" viewBox="0 0 56 56">' + s + '</svg>';
}
function setMoogOscRange(n, val){
  moog['o'+n+'Range'] = val;
  syncMoogUI();
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    const now = ctx.currentTime;
    voice.oscs.forEach(x=>{
      if(x.n===n){
        x.range = val;
        const targetF = moogOscFreq(n, voice.baseHz, val, x.detune, x.kbTrack);
        x.osc.frequency.cancelScheduledValues(now);
        x.osc.frequency.setTargetAtTime(targetF, now, 0.015);
        x.osc.detune.setTargetAtTime(val === -5 ? 0 : x.detune, now, 0.015);
      }
    });
  }
  api('o'+n+'Range='+val);
}
function setMoogOscWave(n, val){
  moog['o'+n+'Wave'] = val;
  syncMoogUI();
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    voice.oscs.forEach(x=>{ if(x.n===n) setOscShape(x.osc, val); });
  }
  api('o'+n+'Wave='+val);
}
function initMoogKnobs(){
  document.querySelectorAll('#moog .mk').forEach(el => {
    const dial = el.querySelector('.mk-dial');
    if(dial && !dial.querySelector('.mk-ticks')){
      dial.insertAdjacentHTML('afterbegin', makeMoogTicksSvg(el.dataset.scale || '0-10'));
    }
    const role = el.dataset.role;
    if(role === 'range' || role === 'wave'){
      const n = +el.dataset.osc;
      const list = (role === 'range') ? RANGES : MOOG_WAVES_5;
      let startY = 0, startIdx = 0, moved = false;
      const curIdx = () => {
        const cur = moog['o'+n+(role==='range'?'Range':'Wave')];
        const idx = list.findIndex(x => x[1] === cur);
        return idx >= 0 ? idx : 0;
      };
      const applyIdx = idx => {
        const c = Math.max(0, Math.min(list.length - 1, idx));
        if(role === 'range') setMoogOscRange(n, list[c][1]);
        else                 setMoogOscWave(n, list[c][1]);
      };
      el.addEventListener('pointerdown', e => {
        e.preventDefault();
        try{ el.setPointerCapture(e.pointerId); }catch(err){}
        startY = e.clientY; startIdx = curIdx(); moved = false;
        el.classList.add('dragging');
      });
      el.addEventListener('pointermove', e => {
        if(!el.classList.contains('dragging')) return;
        const dy = startY - e.clientY;
        if(Math.abs(dy) >= 6) moved = true;
        const step = Math.round(dy / 22);
        const target = Math.max(0, Math.min(list.length - 1, startIdx + step));
        if(target !== curIdx()) applyIdx(target);
      });
      const endDrag = () => {
        if(!el.classList.contains('dragging')) return;
        el.classList.remove('dragging');
        if(!moved) applyIdx((curIdx() + 1) % list.length);
      };
      el.addEventListener('pointerup', endDrag);
      el.addEventListener('pointercancel', () => el.classList.remove('dragging'));
      el.addEventListener('wheel', e => {
        e.preventDefault();
        applyIdx(curIdx() + (e.deltaY < 0 ? 1 : -1));
      }, { passive: false });
      return;
    }

    const k = el.dataset.k;
    let startY = 0, startNorm = 0;
    el.addEventListener('pointerdown', e => {
      e.preventDefault();
      try{ el.setPointerCapture(e.pointerId); }catch(err){}
      startY = e.clientY;
      startNorm = mkValToNorm(el, moog[k]);
      el.classList.add('dragging');
    });
    el.addEventListener('pointermove', e => {
      if(!el.classList.contains('dragging')) return;
      const sens = (e.shiftKey ? 360 : 125) * fsScale;
      const norm = Math.max(0, Math.min(1, startNorm + (startY - e.clientY) / sens));
      const val = mkNormToVal(el, norm);
      if(val !== moog[k]) setMoog(k, val);
    });
    const stopDrag = () => el.classList.remove('dragging');
    el.addEventListener('pointerup', stopDrag);
    el.addEventListener('pointercancel', stopDrag);
    el.addEventListener('wheel', e => {
      e.preventDefault();
      const step = e.shiftKey ? 0.01 : 0.035;
      const norm = Math.max(0, Math.min(1, mkValToNorm(el, moog[k]) + (e.deltaY < 0 ? step : -step)));
      setMoog(k, mkNormToVal(el, norm));
    }, { passive: false });
    el.addEventListener('dblclick', () => {
      if(el.dataset.def !== undefined) setMoog(k, +el.dataset.def);
    });
    if(el.dataset.def !== undefined){
      bindTouchDoubleTap(el, () => setMoog(k, +el.dataset.def));
    }
  });
}
function bindTouchDoubleTap(el, onReset){
  let lastT = 0, lastX = 0, lastY = 0, dnX = 0, dnY = 0, moved = false;
  el.addEventListener('pointerdown', e => {
    if(e.pointerType === 'mouse') return;
    dnX = e.clientX; dnY = e.clientY; moved = false;
  }, { passive: true });
  el.addEventListener('pointermove', e => {
    if(e.pointerType === 'mouse' || moved) return;
    if(Math.abs(e.clientX - dnX) > 9 || Math.abs(e.clientY - dnY) > 9) moved = true;
  }, { passive: true });
  el.addEventListener('pointerup', e => {
    if(e.pointerType === 'mouse') return;
    if(moved){ lastT = 0; return; }
    const now = Date.now();
    if(lastT && (now - lastT) <= 320 && Math.abs(e.clientX - lastX) <= 24 && Math.abs(e.clientY - lastY) <= 24){
      lastT = 0;
      onReset();
    } else {
      lastT = now; lastX = e.clientX; lastY = e.clientY;
    }
  }, { passive: true });
}
document.querySelectorAll('[ondblclick]').forEach(el => {
  bindTouchDoubleTap(el, () => {
    try{ el.dispatchEvent(new MouseEvent('dblclick', { bubbles: true, cancelable: true })); }catch(err){}
  });
});
initMoogKnobs();

function moogOscFreq(n, baseHz, rng, det, kbTrk){
  // En mode LO (-5), le potard Frequency/Detune balaie 0.26..34 Hz (vrai LFO Minimoog !)
  if(rng === -5){
    const octShift = (det / 1200) * 3.5;
    return Math.max(0.2, Math.min(40, 3.0 * Math.pow(2, octShift)));
  }
  const refHz = kbTrk ? baseHz : 220;
  return refHz * Math.pow(2, rng);
}
function setDetune(n, val){
  setMoog('o'+n+'Detune', val);
}
function updateMoogLiveMix(){
  if(!(st.engine==='moog' && voice && voice.engine==='moog' && ctx)) return;
  const activeSum =
    (moog.o1On ? moog.o1Vol/100 : 0) +
    (moog.o2On ? moog.o2Vol/100 : 0) +
    (moog.o3On ? moog.o3Vol/100 : 0) +
    (moog.noiseOn ? (moog.noiseVol/100)*0.6 : 0);
  const mixNorm = 0.62 / Math.max(0.8, Math.sqrt(activeSum));
  if(voice.oscGains){
    [1,2,3].forEach(n=>{
      const g = voice.oscGains[n];
      if(g) smoothParam(g.gain, moog[`o${n}On`] ? (moog[`o${n}Vol`]/100)*mixNorm : 0, 0.015);
    });
  }
  if(voice.noiseGain){
    smoothParam(voice.noiseGain.gain, moog.noiseOn ? (moog.noiseVol/100)*0.55*mixNorm : 0, 0.015);
  }
}
function moogContourCut(baseCut, contourPct, levelFrac){
  // Contour VCF 1V/oct exponentiel (façon vrai Minimoog : 0..3.6 octaves, plafond doux 8.5 kHz anti-aigus criards)
  const c = Math.max(55, baseCut);
  const octs = (Math.max(0, Math.min(100, contourPct)) / 100) * 3.6 * levelFrac;
  return safeCut(Math.min(Math.max(c, 8500), c * Math.pow(2, octs)));
}
function updateMoogLiveCut(useSustain){
  if(!(st.engine==='moog' && voice && voice.engine==='moog' && ctx && voice.filters)) return;
  const tc = trackedCutoff(voice.baseHz);
  voice.baseCut = tc;
  const target = useSustain ? moogContourCut(tc, moog.contour, moog.fSustain/100) : tc;
  voice.filters.forEach(fl=>smoothParam(fl.frequency, target, 0.015));
  if(voice.filtModGain){
    smoothParam(voice.filtModGain.gain, moog.filterMod ? safeVcfModCents(moog.lfoDepth, target) : 0, 0.015);
  }
}
function lfoPosToHz(pos){
  const hz = 0.1 * Math.pow(2000, Math.max(0, Math.min(1000, pos)) / 1000);
  if(hz < 1) return Math.round(hz * 100) / 100;
  if(hz < 20) return Math.round(hz * 10) / 10;
  return Math.round(hz);
}
function lfoHzToPos(hz){
  const c = Math.max(0.1, Math.min(200, hz));
  return Math.round(1000 * Math.log(c / 0.1) / Math.log(2000));
}
function fmtLfoHz(hz){
  if(hz < 1) return hz.toFixed(2) + ' Hz';
  if(hz < 20) return hz.toFixed(1) + ' Hz';
  return Math.round(hz) + ' Hz';
}
function setMoog(k,v,lbl,suf,signed){
  moog[k]=v;
  const valId = lbl || MOOG_KNOB_VALS[k];
  if(valId){
    const tx = document.getElementById(valId);
    if(tx) tx.textContent = fmtMoogVal(k, v);
  }
  const kEl = document.querySelector('#moog .mk[data-k="'+k+'"]');
  if(kEl) setMkAngle(kEl, -135 + mkValToNorm(kEl, v) * 270);
  if(k==='modMix') updateModMixLabel();
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    if(k==='o2Detune' || k==='o3Detune'){
      voice.oscs.forEach(x=>{
        if((k==='o2Detune' && x.n===2) || (k==='o3Detune' && x.n===3)){
          x.detune = v;
          if(x.range === -5){
            smoothParam(x.osc.frequency, moogOscFreq(x.n, voice.baseHz, x.range, v, x.kbTrack), 0.015);
            smoothParam(x.osc.detune, 0, 0.01);
          } else {
            smoothParam(x.osc.detune, v, 0.01);
          }
        }
      });
    } else if(k==='o1Vol' || k==='o2Vol' || k==='o3Vol' || k==='noiseVol'){
      updateMoogLiveMix();
    } else if(k==='cutoff'){
      updateMoogLiveCut(false);
    } else if(k==='fSustain' || k==='contour'){
      updateMoogLiveCut(true);
    } else if(k==='sustain' && voice.vca){
      smoothParam(voice.vca.gain, Math.max(0.0001, 0.27*(v/100)), 0.02);
    } else if(k==='reso' && voice.filters){
      applyVcfQ(voice.filters, v, false);
      if(voice.fbGain) smoothParam(voice.fbGain.gain, moogFbGain(moogEffOverload(), v), 0.015);
    } else if(k==='lfoRate' && voice.lfo){
      smoothParam(voice.lfo.frequency, v, 0.015);
    } else if(k==='lfoDepth'){
      if(voice.pitchModGain) smoothParam(voice.pitchModGain.gain, moog.oscMod ? (v/100)*120 : 0, 0.015);
      if(voice.filtModGain)  smoothParam(voice.filtModGain.gain, moog.filterMod ? safeVcfModCents(v, voice.baseCut) : 0, 0.015);
    } else if(k==='modMix' && voice.modAGain && voice.modBGain){
      smoothParam(voice.modAGain.gain, 1 - v/100, 0.015);
      smoothParam(voice.modBGain.gain, v/100, 0.015);
    } else if(k==='overload'){
      applyMoogLiveOverload();
    }
  }
  if(k==='overload'){
    updateOvlLed(moogEffOverload());
    api('overload=' + moogEffOverload());
    return;
  }
  api(k+'='+v);
}
function moogEffOverload(){
  return (moog.extInOn === false) ? 0 : moog.overload;
}
function moogFbGain(ovlPct, resoPct){
  if(ovlPct <= 15) return 0;
  const r = Math.max(0, Math.min(100, resoPct)) / 100;
  const qGain = (0.71 + r * 2.1) * (0.71 + r * 7.5);
  const rawAmt = Math.pow((ovlPct - 15) / 85, 1.35) * 0.42;
  // Boucle injectée dans f1 (post-ovlShaper) : gain ouvert <= 0.82 à toute fréquence & toute résonance !
  const safeMax = 0.82 / Math.max(1.0, qGain);
  return Math.min(rawAmt, safeMax);
}
function makeUnitClipCurve(){
  if(_curveCache.unit) return _curveCache.unit;
  // Limiteur soft pente unitaire (d/dx = 1.0 à x = 0 -> n'amplifie jamais le petit signal dans la boucle !)
  const n = 513, curve = new Float32Array(n);
  for(let i=0;i<n;i++){ const x=(i*2)/(n-1)-1; curve[i]=Math.tanh(x); }
  curve[(n-1)>>1] = 0;
  _curveCache.unit = curve;
  return curve;
}
function applyMoogLiveOverload(){
  const ev = moogEffOverload();
  updateOvlLed(ev);
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    if(voice.ovlShaper)  voice.ovlShaper.curve = makeAsymOverloadCurve(ev);
    if(voice.ovlPreGain) smoothParam(voice.ovlPreGain.gain, 1.0 + Math.pow(ev/100, 1.35)*2.4, 0.015);
    if(voice.ovlTrim)    smoothParam(voice.ovlTrim.gain, 1.0 - (ev/100)*0.32, 0.015);
    if(voice.postOvl)    voice.postOvl.curve = makeOverloadCurve(Math.max(0, ev - 15) * 0.65);
    if(voice.fbGain)     smoothParam(voice.fbGain.gain, moogFbGain(ev, moog.reso), 0.015);
  }
}
function updateOvlLed(pct){
  const el = document.getElementById('ovlLed');
  if(!el) return;
  if(pct < 25){
    el.style.background = '#3a1410';
    el.style.boxShadow = 'none';
  } else {
    const t = Math.min(1, (pct - 25) / 65);
    const r = Math.round(140 + t * 115);
    const g = Math.round(20 + t * 35);
    el.style.background = `rgb(${r},${g},20)`;
    el.style.boxShadow = `0 0 ${Math.round(4 + t*9)}px rgba(255,48,24,${(0.35 + t*0.65).toFixed(2)})`;
  }
}
function togMoog(k,el){
  moog[k]=!moog[k];
  syncMoogUI();
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    if(k==='o1On' || k==='o2On' || k==='o3On' || k==='noiseOn'){
      updateMoogLiveMix();
    } else if(k==='extInOn'){
      applyMoogLiveOverload();
    } else if(k==='oscMod' && voice.pitchModGain){
      smoothParam(voice.pitchModGain.gain, moog.oscMod ? (moog.lfoDepth/100)*120 : 0, 0.015);
    } else if(k==='filterMod' && voice.filtModGain){
      smoothParam(voice.filtModGain.gain, moog.filterMod ? safeVcfModCents(moog.lfoDepth, voice.baseCut) : 0, 0.015);
    } else if(k==='kbCtrl1' || k==='kbCtrl2'){
      updateMoogLiveCut(false);
    } else if(k==='o3KbCtrl'){
      voice.oscs.forEach(x=>{
        if(x.n===3){
          x.kbTrack = moog.o3KbCtrl;
          smoothParam(x.osc.frequency, moogOscFreq(3, voice.baseHz, x.range, x.detune, x.kbTrack), 0.015);
        }
      });
    }
  }
  if(k==='extInOn'){
    updateOvlLed(moogEffOverload());
    api('overload=' + moogEffOverload());
    return;
  }
  api(k+'='+(moog[k]?1:0));
}
function togNoiseType(){
  moog.noiseType = (moog.noiseType==='white') ? 'pink' : 'white';
  syncMoogUI();
  api('noiseType='+moog.noiseType);
}
function togFilterMode(){
  moog.filterMode = (moog.filterMode==='lowpass') ? 'highpass' : 'lowpass';
  syncMoogUI();
  if(st.engine==='moog' && voice && voice.engine==='moog' && voice.filters){
    voice.filters.forEach(fl=>{ fl.type = moog.filterMode; });
  }
  api('filterMode='+moog.filterMode);
}
function togLfoWave(){
  moog.lfoWave = (moog.lfoWave==='triangle') ? 'square' : 'triangle';
  syncMoogUI();
  if(st.engine==='moog' && voice && voice.engine==='moog' && voice.lfo){
    voice.lfo.type = moog.lfoWave;
  }
  api('lfoWave='+moog.lfoWave);
}
function togModSrcA(){
  moog.modSrcA = (moog.modSrcA==='osc3') ? 'feg' : 'osc3';
  syncMoogUI();
  api('modSrcA='+moog.modSrcA);
}
function togModSrcB(){
  moog.modSrcB = (moog.modSrcB==='lfo') ? 'noise' : 'lfo';
  syncMoogUI();
  api('modSrcB='+moog.modSrcB);
}
function updateModMixLabel(){
  const el = document.getElementById('v_mmx');
  if(el) el.textContent = fmtMoogVal('modMix', moog.modMix);
}
function keyTrackAmount(){
  return (moog.kbCtrl1 ? 1/3 : 0) + (moog.kbCtrl2 ? 2/3 : 0);
}
function trackedCutoff(baseHz){
  // Asservissement du filtre à la note jouée (référence A3 = 220 Hz), borné loin de Nyquist
  const kt = keyTrackAmount();
  const c = moog.cutoff * Math.pow(baseHz / 220, kt);
  return safeCut(c);
}
function syncMoogUI(){
  const rngAngs = [-125, -75, -25, 25, 75, 125];
  const wavAngs = [-115, -57.5, 0, 57.5, 115];
  [1,2,3].forEach(n=>{
    const rv = moog['o'+n+'Range'], wv = moog['o'+n+'Wave'];
    const ri = Math.max(0, RANGES.findIndex(x => x[1] === rv));
    const wi = Math.max(0, MOOG_WAVES_5.findIndex(x => x[1] === wv));
    setMkAngle(document.getElementById('mk_o'+n+'r'), rngAngs[ri]);
    setMkAngle(document.getElementById('mk_o'+n+'w'), wavAngs[wi]);
    const rTxt = RANGES[ri][0], wTxt = MOOG_WAVES_5[wi][0];
    const info = document.getElementById('m_o'+n+'_info');
    if(info) info.textContent = rTxt + ' · ' + wTxt;
  });
  document.querySelectorAll('#moog .mk[data-k]').forEach(el => {
    const k = el.dataset.k, v = moog[k];
    setMkAngle(el, -135 + mkValToNorm(el, v) * 270);
    const valId = MOOG_KNOB_VALS[k];
    if(valId){
      const tx = document.getElementById(valId);
      if(tx) tx.textContent = fmtMoogVal(k, v);
    }
  });
  // Rockers ON/OFF (bleu clair Mixer, orange Mod/KB, blanc Decay)
  [['sw_o1','o1On','sl_o1'],['sw_ext','extInOn','sl_ext'],['sw_o2','o2On','sl_o2'],['sw_ns','noiseOn','sl_ns'],
   ['sw_o3','o3On','sl_o3'],['sw_omod','oscMod','sl_omod'],['sw_fmod','filterMod','sl_fmod'],
   ['sw_kb1','kbCtrl1','sl_kb1'],['sw_kb2','kbCtrl2','sl_kb2'],
   ['sw_fdec','fDecayOn','sl_fdec'],['sw_ldec','lDecayOn','sl_ldec']].forEach(([id,k,slId])=>{
    const b = document.getElementById(id);
    if(b) b.classList.toggle('on', !!moog[k]);
    const sl = document.getElementById(slId);
    if(sl){
      sl.textContent = moog[k] ? 'ON' : 'OFF';
      sl.classList.toggle('act', !!moog[k]);
      sl.style.color = moog[k] ? '#fff' : '#8d929c';
    }
  });
  // Rockers bi-position (OSC 3 CTRL, White/Pink, Filter Mode LO/HI, Mod Src A/B, LFO Wave)
  const o3kb = document.getElementById('sw_o3kb'), slo3 = document.getElementById('sl_o3kb');
  if(o3kb) o3kb.classList.toggle('on', !!moog.o3KbCtrl);
  if(slo3){ slo3.textContent = moog.o3KbCtrl ? 'KB' : 'FREE'; slo3.style.color = moog.o3KbCtrl ? '#f3cb7d' : '#ff9860'; }

  const nt = document.getElementById('sw_nt');
  const isWht = (moog.noiseType === 'white');
  if(nt) nt.classList.toggle('on', isWht);
  const nt0 = document.getElementById('sl_nt0'), nt1 = document.getElementById('sl_nt1');
  if(nt0) nt0.style.color = isWht ? '#fff' : '#8d929c';
  if(nt1) nt1.style.color = isWht ? '#8d929c' : '#fff';

  const fm = document.getElementById('sw_fmode');
  const isHi = (moog.filterMode === 'highpass');
  if(fm) fm.classList.toggle('on', isHi);
  const fm0 = document.getElementById('sl_fm0'), fm1 = document.getElementById('sl_fm1');
  if(fm0) fm0.classList.toggle('act', !isHi);
  if(fm1) fm1.classList.toggle('act', isHi);

  const msa = document.getElementById('sw_msa');
  const isFeg = (moog.modSrcA === 'feg');
  if(msa) msa.classList.toggle('on', isFeg);
  const ma0 = document.getElementById('sl_msa0'), ma1 = document.getElementById('sl_msa1');
  if(ma0) ma0.classList.toggle('act', !isFeg);
  if(ma1) ma1.classList.toggle('act', isFeg);

  const msb = document.getElementById('sw_msb');
  const isLfo = (moog.modSrcB === 'lfo');
  if(msb) msb.classList.toggle('on', isLfo);
  const mb0 = document.getElementById('sl_msb0'), mb1 = document.getElementById('sl_msb1');
  if(mb0) mb0.classList.toggle('act', !isLfo);
  if(mb1) mb1.classList.toggle('act', isLfo);

  const lfw = document.getElementById('sw_lfw');
  const isSqr = (moog.lfoWave === 'square');
  if(lfw) lfw.classList.toggle('on', isSqr);
  const lw0 = document.getElementById('sl_lfw0'), lw1 = document.getElementById('sl_lfw1');
  if(lw1) lw1.style.color = isSqr ? '#fff' : '#8d929c';
  if(lw0) lw0.style.color = isSqr ? '#8d929c' : '#fff';

  updateModMixLabel();
  updateOvlLed(moogEffOverload());
  document.getElementById('v_kbPct').textContent = Math.round(keyTrackAmount()*100) + '%';
}
function pushMoogToEsp(){
  const skip = { driveMode:1, drive:1, reverb:1, extInOn:1 };
  Object.keys(moog).forEach(k=>{
    if(skip[k]) return;
    const v = (k === 'overload') ? moogEffOverload() : moog[k];
    api(k+'='+(typeof v === 'boolean' ? (v ? 1 : 0) : v));
  });
}
function loadPreset(name, btn){
  const p = PRESETS[name];
  moog.extInOn = true;
  Object.assign(moog, p);
  document.querySelectorAll('#moog .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  // Applique aussi le send Drive/Reverb suggéré par le preset dans le Mixer
  if(p.driveMode){
    mixer.synth.drive = (p.driveMode !== 'off');
    api('mx_synth_drive='+(mixer.synth.drive?1:0));
    if(p.driveMode !== 'off'){
      mixer.driveMode = p.driveMode; mixer.drive = p.drive || 50;
      api('mx_dm='+mixer.driveMode); api('mx_drive='+mixer.drive);
    }
  }
  if(typeof p.reverb === 'number'){
    mixer.synth.reverb = (p.reverb > 15); mixer.reverb = p.reverb;
    api('mx_synth_reverb='+(mixer.synth.reverb?1:0)); api('mx_reverb='+mixer.reverb);
  }
  syncMoogUI(); syncMixerUI(); applyMixerAudio();
  pushMoogToEsp();
}
syncMoogUI();

// --- ROLAND JUNO-106 (DCO vrai PWM + Sub divisé + HPF Bass Boost + Polarité ENV +/- + VCA ENV/GATE + Stereo Chorus + Poly 1/2 & Unisson + Portamento) ---
let junoPolyVoices = {}, junoLastHz = 0;
let juno = {
  range:0, sqr:true, saw:true, pwmMode:"lfo", pwm:45, sub:55, noise:5,
  lfoRate:4.2, lfoDelay:150, lfoDepth:10,
  hpf:1, cutoff:1800, reso:25, envPol:1, envMod:55, vcfLfo:10, kybd:70,
  vcaMode:"env", chorus:1, a:35, d:350, s:70, r:280, reverb:35,
  keyMode:"poly1", porta:0,
  bendDco:2, bendVcf:25, modDco:45, modVcf:40, modPwm:0
};
const JUNO_PRESETS = {
  brass:   {range:0,  sqr:true, saw:true,  pwmMode:"man",pwm:30, sub:55, noise:5,  lfoRate:4.2, lfoDelay:180,lfoDepth:8,  hpf:1, cutoff:1400, reso:22, envPol:1,  envMod:68, vcfLfo:6,  kybd:70, vcaMode:"env", chorus:1, a:45,  d:340, s:65, r:240, reverb:30, keyMode:"poly1",  porta:0},
  pad:     {range:0,  sqr:true, saw:true,  pwmMode:"lfo",pwm:60, sub:40, noise:6,  lfoRate:1.2, lfoDelay:300,lfoDepth:0,  hpf:1, cutoff:1200, reso:18, envPol:1,  envMod:35, vcfLfo:16, kybd:80, vcaMode:"env", chorus:2, a:380, d:700, s:85, r:850, reverb:65, keyMode:"poly1",  porta:40},
  bass:    {range:-1, sqr:true, saw:true,  pwmMode:"man",pwm:55, sub:90, noise:0,  lfoRate:5.0, lfoDelay:0,  lfoDepth:0,  hpf:0, cutoff:620,  reso:35, envPol:1,  envMod:75, vcfLfo:0,  kybd:50, vcaMode:"env", chorus:1, a:20,  d:210, s:45, r:110, reverb:15, keyMode:"unison", porta:35},
  strings: {range:1,  sqr:true, saw:true,  pwmMode:"lfo",pwm:75, sub:30, noise:6,  lfoRate:2.6, lfoDelay:200,lfoDepth:10, hpf:2, cutoff:2600, reso:12, envPol:1,  envMod:20, vcfLfo:10, kybd:90, vcaMode:"env", chorus:3, a:260, d:500, s:90, r:650, reverb:55, keyMode:"poly1",  porta:25},
  pluck:   {range:0,  sqr:true, saw:false, pwmMode:"man",pwm:70, sub:35, noise:0,  lfoRate:5.5, lfoDelay:0,  lfoDepth:6,  hpf:2, cutoff:900,  reso:48, envPol:1,  envMod:85, vcfLfo:0,  kybd:65, vcaMode:"gate",chorus:2, a:3,   d:180, s:10, r:160, reverb:45, keyMode:"poly2",  porta:55}
};
function getActiveJunoVoices(){
  const list = [];
  if(voice && voice.engine==='juno') list.push(voice);
  Object.keys(junoPolyVoices).forEach(k=>{ if(junoPolyVoices[k]) list.push(junoPolyVoices[k]); });
  return list;
}
function stopAllJunoPoly(){
  Object.keys(junoPolyVoices).forEach(k=>{
    const jv = junoPolyVoices[k];
    delete junoPolyVoices[k];
    if(jv) releaseVoiceObj(jv);
    const p = padByIdx(+k);
    if(p && p !== activePad) p.classList.remove('hit');
  });
}
function applyJunoHpf(hpf, mode){
  if(mode === 0){ hpf.type='lowshelf'; hpf.frequency.value=110; hpf.gain.value=6.5; }
  else if(mode === 1){ hpf.type='lowshelf'; hpf.frequency.value=110; hpf.gain.value=0; }
  else { hpf.type='highpass'; hpf.frequency.value=(mode===2 ? 240 : 700); hpf.Q.value=0.7; }
}
function updateJunoLiveMix(){
  if(!(st.engine==='juno' && ctx)) return;
  const activeCnt = (juno.saw?1:0) + (juno.sqr?1:0) + (juno.sub>0?0.75:0) + (juno.noise>0?0.3:0);
  const norm = 0.60 / Math.max(0.8, Math.sqrt(activeCnt));
  getActiveJunoVoices().forEach(jv=>{
    const sc = jv.unisonScale || 1.0;
    if(jv.sawGain)   smoothParam(jv.sawGain.gain, juno.saw ? norm*sc : 0, 0.015);
    if(jv.pulseGain) smoothParam(jv.pulseGain.gain, juno.sqr ? norm*0.95*sc : 0, 0.015);
    if(jv.subGain)   smoothParam(jv.subGain.gain, (juno.sub/100)*norm*0.78*sc, 0.015);
    if(jv.noiseGain) smoothParam(jv.noiseGain.gain, (juno.noise/100)*0.35*norm*sc, 0.015);
  });
}
function junoPwmCalc(dcoFreq){
  const amt = Math.max(0, Math.min(98, juno.pwm + junoMod * (juno.modPwm || 0))) / 100;
  const f = Math.max(25, dcoFreq);
  const clampDt = d => Math.max(0.00002, Math.min(0.045, d / f));
  if(juno.pwmMode === 'man'){
    // 0% = carré 50%, 100% = impulsion fine 4% (effet très marqué !)
    return { base: clampDt(0.50 - amt * 0.46), mod: 0, peak: clampDt(0.50 - amt * 0.46), sus: clampDt(0.50 - amt * 0.46) };
  }
  if(juno.pwmMode === 'lfo'){
    // Balayage LFO ample entre 50% (carré gras) et 4% (aiguille nasillarde)
    const swing = amt * 0.23;
    return { base: clampDt(0.50 - swing), mod: Math.min(0.022, swing / f), peak: clampDt(0.50 - swing), sus: clampDt(0.50 - swing) };
  }
  // Mode ENV (façon Juno-6 / Juno-60) : l'ADSR pince la largeur d'impulsion de 50% vers 4% puis revient au sustain
  const maxPinch = amt * 0.46;
  return {
    base: clampDt(0.50),
    mod: 0,
    peak: clampDt(0.50 - maxPinch),
    sus:  clampDt(0.50 - maxPinch * (juno.s / 100))
  };
}
function updateJunoLivePwm(){
  if(!(st.engine==='juno' && ctx)) return;
  getActiveJunoVoices().forEach(jv=>{
    if(!jv.pwmDelay) return;
    const dcoFreq = jv.baseHz * Math.pow(2, juno.range);
    const p = junoPwmCalc(dcoFreq);
    smoothParam(jv.pwmDelay.delayTime, (juno.pwmMode==='env') ? p.sus : p.base, 0.015);
    if(jv.pwmMod) smoothParam(jv.pwmMod.gain, p.mod, 0.015);
  });
}
function applyJunoChorusLive(){
  if(!ctx || !junoChorus) return;
  const c = junoChorus;
  const chCfg = [
    {r:0.51, d:0.0,     b:0.0036, w:0.0},
    {r:0.51, d:0.0015,  b:0.0036, w:0.50},
    {r:0.86, d:0.0016,  b:0.0038, w:0.52},
    {r:7.50, d:0.00025, b:0.0032, w:0.48}
  ][juno.chorus];
  smoothParam(c.chLfo.frequency, chCfg.r, 0.02);
  smoothParam(c.dlyL.delayTime, chCfg.b, 0.02);
  smoothParam(c.dlyR.delayTime, chCfg.b, 0.02);
  smoothParam(c.depL.gain, chCfg.d, 0.02);
  smoothParam(c.depR.gain, -chCfg.d, 0.02);
  smoothParam(c.wetL.gain, chCfg.w, 0.02);
  smoothParam(c.wetR.gain, chCfg.w, 0.02);
}
function setJunoKeyMode(m){
  juno.keyMode = m;
  stopNote();
  stopAllJunoPoly();
  apiNote('noteOff=-1');
  syncJunoUI();
  api('j_km='+m);
}
function fmtJunoVal(k, v, suf){
  if(k === 'lfoRate') return v.toFixed(1) + 'Hz';
  if(k === 'cutoff')  return v >= 1000 ? (v/1000).toFixed(1) + 'k' : (v + 'Hz');
  if(k === 'lfoDelay' || k === 'a' || k === 'd' || k === 'r') return v >= 1000 ? (v/1000).toFixed(1) + 's' : (v + 'ms');
  if(k === 'porta')   return v + ' ms';
  if(k === 'bendDco') return v + ' st';
  return v + (suf || '');
}
function junoBendCutMult(){
  return Math.pow(2, junoBend * ((juno.bendVcf || 0) / 100) * 2.5);
}
function applyJunoPerformanceLive(){
  if(!(st.engine === 'juno' && ctx)) return;
  const now = ctx.currentTime;
  const bendOct = (junoBend * (juno.bendDco || 0)) / 12;
  const cutMult = junoBendCutMult();
  getActiveJunoVoices().forEach(jv=>{
    if(jv.oscs){
      jv.oscs.forEach(x=>{
        smoothParam(x.osc.frequency, jv.baseHz * Math.pow(2, x.range + bendOct), 0.01);
      });
    }
    if(jv.filters){
      const tc = safeCut(juno.cutoff * Math.pow(jv.baseHz/220, juno.kybd/100));
      jv.baseCut = tc;
      const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*tc*0.88);
      const baseTarget = (now >= (jv.fEnvEnd || 0)) ? safeCut(tc + envSpan*(juno.s/100)) : tc;
      jv.filters.forEach(fl=>smoothParam(fl.frequency, safeCut(baseTarget * cutMult), 0.012));
    }
    if(jv.lfoPitch){
      const pDepth = (juno.lfoDepth/100)*45 + junoMod*((juno.modDco || 0)/100)*75;
      smoothParam(jv.lfoPitch.gain, pDepth, 0.015);
    }
    if(jv.vcfLfoGain){
      const vDepth = Math.min(100, juno.vcfLfo + junoMod*(juno.modVcf || 0));
      smoothParam(jv.vcfLfoGain.gain, safeVcfModCents(vDepth, jv.baseCut), 0.015);
    }
  });
  updateJunoLivePwm();
}
function setJunoBend(v){
  junoBend = Math.max(-100, Math.min(100, v)) / 100;
  const el = document.getElementById('jv_bend');
  if(el) el.textContent = (v > 0 ? '+' : '') + v + '%';
  applyJunoPerformanceLive();
  api('pitchBend=' + v);
}
function releaseJunoBend(){
  const sl = document.getElementById('jr_bend');
  if(sl && +sl.value !== 0) sl.value = 0;
  if(junoBend !== 0) setJunoBend(0);
}
function setJunoMod(v){
  const clamped = Math.max(0, Math.min(100, v));
  junoMod = clamped / 100;
  const sl = document.getElementById('jr_modw');
  if(sl && +sl.value !== clamped) sl.value = clamped;
  const el = document.getElementById('jv_modw');
  if(el) el.textContent = clamped + '%';
  applyJunoPerformanceLive();
  api('modWheel=' + clamped);
}
function setJuno(k, v, lbl, suf){
  juno[k] = v;
  if(lbl){
    const el = document.getElementById(lbl);
    if(el) el.textContent = fmtJunoVal(k, v, suf);
  }
  if(k==='range' || k==='hpf') syncJunoUI();
  if(st.engine==='juno' && ctx){
    if(k==='lfoRate' && junoGlobalLfo){
      smoothParam(junoGlobalLfo.frequency, v, 0.015);
    }
    const list = getActiveJunoVoices();
    if(k==='pwm'){
      updateJunoLivePwm();
    } else if(k==='sub' || k==='noise'){
      updateJunoLiveMix();
    } else if(k==='bendDco' || k==='bendVcf' || k==='modDco' || k==='modVcf' || k==='modPwm'){
      applyJunoPerformanceLive();
    } else {
      const bendOct = (junoBend * (juno.bendDco || 0)) / 12;
      const cutMult = junoBendCutMult();
      list.forEach(jv=>{
        if((k==='cutoff' || k==='kybd' || k==='envMod') && jv.filters){
          const tc = safeCut(juno.cutoff * Math.pow(jv.baseHz/220, juno.kybd/100));
          jv.baseCut = tc;
          const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*tc*0.88);
          const target = (ctx.currentTime >= (jv.fEnvEnd || 0)) ? safeCut(tc + envSpan*(juno.s/100)) : tc;
          jv.filters.forEach(fl=>smoothParam(fl.frequency, safeCut(target * cutMult), 0.015));
          if(jv.vcfLfoGain) smoothParam(jv.vcfLfoGain.gain, safeVcfModCents(Math.min(100, juno.vcfLfo + junoMod*(juno.modVcf||0)), tc), 0.015);
        } else if(k==='reso' && jv.filters){
          applyVcfQ(jv.filters, v, false);
        } else if(k==='lfoDepth' && jv.lfoPitch){
          smoothParam(jv.lfoPitch.gain, (v/100)*45 + junoMod*((juno.modDco||0)/100)*75, 0.015);
        } else if(k==='vcfLfo' && jv.vcfLfoGain){
          smoothParam(jv.vcfLfoGain.gain, safeVcfModCents(Math.min(100, v + junoMod*(juno.modVcf||0)), jv.baseCut), 0.015);
        } else if(k==='hpf' && jv.hpf){
          applyJunoHpf(jv.hpf, v);
        } else if(k==='range'){
          jv.oscs.forEach(x=>{
            x.range = (x.n===3) ? (v-1) : v;
            smoothParam(x.osc.frequency, jv.baseHz * Math.pow(2, x.range + bendOct), 0.015);
          });
        } else if(k==='s' && juno.vcaMode==='env' && jv.vca){
          const vAmp = jv.polyAmp || 0.32;
          smoothParam(jv.vca.gain, Math.max(0.0001, vAmp*(v/100)), 0.02);
        }
      });
      if(k==='range') updateJunoLivePwm();
    }
  }
  api('j_'+k+'='+v);
}
function togJuno(k){ juno[k]=!juno[k]; syncJunoUI(); updateJunoLiveMix(); api('j_'+k+'='+(juno[k]?1:0)); }
function setJunoPwmMode(mode){
  juno.pwmMode = mode;
  syncJunoUI(); updateJunoLivePwm(); api('j_pwmm='+mode);
}
function togJunoPwmMode(){
  const order = ['lfo', 'man', 'env'];
  setJunoPwmMode(order[(order.indexOf(juno.pwmMode) + 1) % 3]);
}
function togJunoEnvPol(){ juno.envPol = -juno.envPol; syncJunoUI(); api('j_pol='+juno.envPol); }
function togJunoVcaMode(){ juno.vcaMode=(juno.vcaMode==='env')?'gate':'env'; syncJunoUI(); api('j_vca='+juno.vcaMode); }
function setJunoChorus(c){ juno.chorus=c; syncJunoUI(); applyJunoChorusLive(); api('j_chorus='+c); }
function syncJunoUI(){
  document.querySelectorAll('#j_rng .juno-rng-btn').forEach(b=>b.classList.toggle('on',+b.dataset.v===juno.range));
  document.getElementById('j_rng_v').textContent = juno.range<0?"16'":(juno.range>0?"4'":"8'");
  document.getElementById('jw_sqr').classList.toggle('on', juno.sqr);
  document.getElementById('jw_saw').classList.toggle('on', juno.saw);
  const pm = document.getElementById('jw_pwmm');
  pm.classList.remove('pos-lfo','pos-man','pos-env');
  pm.classList.add('pos-' + (juno.pwmMode || 'lfo'));
  const pol = document.getElementById('jw_pol');
  pol.classList.toggle('is-top', juno.envPol > 0);
  pol.classList.toggle('is-bot', juno.envPol <= 0);
  const vm = document.getElementById('jw_vca');
  vm.classList.toggle('is-top', juno.vcaMode === 'env');
  vm.classList.toggle('is-bot', juno.vcaMode !== 'env');
  document.getElementById('jr_hpf').value = juno.hpf;
  document.getElementById('jv_hpf').textContent = ['+6dB','Flat','240Hz','700Hz'][juno.hpf];
  document.querySelectorAll('#j_kmode .juno-kbtn').forEach(b=>b.classList.toggle('on',b.dataset.v===juno.keyMode));
  document.getElementById('jv_ch').textContent = ['OFF','I','II','I+II'][juno.chorus];
  [0,1,2,3].forEach(i=>{
    const b=document.getElementById('jch_'+i);
    if(b) b.classList.toggle('on', juno.chorus===i);
  });
  [['jr_lfdel','lfoDelay','jv_lfdel','ms'],['jr_pwm','pwm','jv_pwm','%'],
   ['jr_sub','sub','jv_sub','%'],['jr_ns','noise','jv_ns','%'],['jr_lfd','lfoDepth','jv_lfd','%'],
   ['jr_cut','cutoff','jv_cut','Hz'],['jr_res','reso','jv_res','%'],['jr_env','envMod','jv_env','%'],
   ['jr_flfo','vcfLfo','jv_flfo','%'],['jr_kyb','kybd','jv_kyb','%'],
   ['jr_a','a','jv_a','ms'],['jr_d','d','jv_d','ms'],['jr_s','s','jv_s','%'],
   ['jr_r','r','jv_r','ms'],['jr_prt','porta','jv_prt',' ms'],
   ['jr_bdco','bendDco','jv_bdco',' st'],['jr_bvcf','bendVcf','jv_bvcf','%'],
   ['jr_mdco','modDco','jv_mdco','%'],['jr_mvcf','modVcf','jv_mvcf','%'],
   ['jr_mpwm','modPwm','jv_mpwm','%']].forEach(([id,k,lb,sf])=>{
    const sl = document.getElementById(id), tx = document.getElementById(lb);
    const val = (juno[k] !== undefined) ? juno[k] : 0;
    if(sl) sl.value = val;
    if(tx) tx.textContent = fmtJunoVal(k, val, sf);
  });
  document.getElementById('jr_lfr').value=Math.round(juno.lfoRate*10);
  document.getElementById('jv_lfr').textContent=fmtJunoVal('lfoRate', juno.lfoRate, 'Hz');
}
function pushJunoToEsp(){
  const rename = { pwmMode:'pwmm', envPol:'pol', vcaMode:'vca', keyMode:'km' };
  Object.keys(juno).forEach(k=>{
    if(k === 'reverb') return;
    const v = juno[k];
    const ak = rename[k] || k;
    api('j_'+ak+'='+(typeof v === 'boolean' ? (v ? 1 : 0) : v));
  });
}
function loadJunoPreset(name, btn){
  Object.assign(juno, JUNO_PRESETS[name]);
  stopNote(); stopAllJunoPoly();
  if(junoGlobalLfo && ctx) smoothParam(junoGlobalLfo.frequency, juno.lfoRate, 0.015);
  document.querySelectorAll('#juno .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  if(mixer.synth.drive){ mixer.synth.drive = false; api('mx_synth_drive=0'); }
  mixer.synth.reverb = (juno.reverb > 15);
  api('mx_synth_reverb='+(mixer.synth.reverb?1:0));
  syncJunoUI(); syncMixerUI(); applyMixerAudio(); applyJunoChorusLive();
  pushJunoToEsp();
}
syncJunoUI();

// --- ARP ODYSSEY REV 3 (VCO1/2 authentiques : Coarse/Fine, AUDIO/LF KYBD, 2×FM, Pulse Width + PWM, LFO Key/Tempo Sync, S/H Mixer 2 entrées + Lag, Sync, Ring Mod, VCF 4023/4035/4075 -> HPF -> VCA Gain/Drive, ADSR & AR + LFO/Auto Repeat) ---
const ARP_LFO_DIVS = [
  ['1/1', 0.25], ['1/2', 0.5], ['1/2T', 0.75], ['1/4', 1],
  ['1/4T', 1.5], ['1/8', 2], ['1/8T', 3], ['1/16', 4], ['1/32', 8]
];
const ARP_PRESETS = {
  herbie: {lfoRate:5.4, lfoKeySync:false,lfoTempoSync:false,sh1:0,  sh1Src:'vco1_saw',sh2:85,sh2Src:'noise',   shTrig:'lfo', lag:10, porta:22, duo:false,vcaGain:0,  v1Coarse:0,  v1Fine:0, v1Kybd:true, v1Wav:'sawtooth', v1Fm1:4, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:0, v1Pwm:0, v1PwmSrc:'lfo', v2Coarse:0,  v2Fine:7,  sync:false, v2Wav:'pulse',    v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:0, v2Fm2Src:'adsr',v2Pw:28,v2Pwm:35,v2PwmSrc:'lfo', m1:90,m2:85,auxSrc:'ring', noiseType:'white',mAux:0,  rev:1,cut:480, res:48,vcfM0Src:'kybd',kybd:85,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:72,hpf:65, drive:true, vcaLvl:88,vcaEnv:'ar',  adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:4, arR:130,a:4,  d:240,s:25,r:150},
  sync:   {lfoRate:5.6, lfoKeySync:false,lfoTempoSync:false,sh1:0,  sh1Src:'vco1_saw',sh2:80,sh2Src:'noise',   shTrig:'lfo', lag:15, porta:65, duo:false,vcaGain:0,  v1Coarse:0,  v1Fine:0, v1Kybd:true, v1Wav:'sawtooth', v1Fm1:5, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:0, v1Pwm:0, v1PwmSrc:'lfo', v2Coarse:5,  v2Fine:0,  sync:true,  v2Wav:'sawtooth', v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:92,v2Fm2Src:'adsr',v2Pw:0, v2Pwm:0, v2PwmSrc:'lfo', m1:32,m2:100,auxSrc:'ring',noiseType:'white',mAux:0,  rev:2,cut:4200,res:38,vcfM0Src:'kybd',kybd:85,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:35,hpf:70, drive:true, vcaLvl:88,vcaEnv:'adsr',adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:10,arR:260,a:110,d:580,s:45,r:300},
  cars:   {lfoRate:5.2, lfoKeySync:false,lfoTempoSync:false,sh1:0,  sh1Src:'vco1_saw',sh2:80,sh2Src:'noise',   shTrig:'lfo', lag:10, porta:18, duo:false,vcaGain:0,  v1Coarse:0,  v1Fine:0, v1Kybd:true, v1Wav:'sawtooth', v1Fm1:3, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:0, v1Pwm:0, v1PwmSrc:'lfo', v2Coarse:14, v2Fine:0,  sync:true,  v2Wav:'pulse',    v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:95,v2Fm2Src:'adsr',v2Pw:35,v2Pwm:0, v2PwmSrc:'lfo', m1:12,m2:100,auxSrc:'ring',noiseType:'white',mAux:0,  rev:3,cut:6500,res:18,vcfM0Src:'kybd',kybd:90,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:20,hpf:110,drive:false,vcaLvl:90,vcaEnv:'ar',  adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:2, arR:120,a:2,  d:145,s:0, r:120},
  jarre:  {lfoRate:1.8, lfoKeySync:false,lfoTempoSync:false,sh1:20, sh1Src:'vco1_saw',sh2:75,sh2Src:'noise',   shTrig:'lfo', lag:65, porta:22, duo:false,vcaGain:0,  v1Coarse:-12,v1Fine:0, v1Kybd:true, v1Wav:'sawtooth', v1Fm1:3, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:0, v1Pwm:0, v1PwmSrc:'lfo', v2Coarse:-12,v2Fine:-9, sync:false, v2Wav:'pulse',    v2Fm1:3, v2Fm1Src:'lfo',   v2Fm2:0, v2Fm2Src:'adsr',v2Pw:35,v2Pwm:50,v2PwmSrc:'lfo', m1:95,m2:85,auxSrc:'noise',noiseType:'pink', mAux:6,  rev:2,cut:520, res:44,vcfM0Src:'kybd',kybd:70,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:68,hpf:24, drive:false,vcaLvl:90,vcaEnv:'adsr',adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:10,arR:180,a:8,  d:310,s:42,r:220},
  r2d2:   {lfoRate:9.2, lfoKeySync:false,lfoTempoSync:false,sh1:15, sh1Src:'vco1_sqr',sh2:95,sh2Src:'noise',   shTrig:'lfo', lag:14, porta:0,  duo:false,vcaGain:0,  v1Coarse:12, v1Fine:0, v1Kybd:true, v1Wav:'pulse',    v1Fm1:0, v1Fm1Src:'lfo_sqr',v1Fm2:55,v1Fm2Src:'sh',  v1Pw:55,v1Pwm:30,v1PwmSrc:'lfo', v2Coarse:17, v2Fine:0,  sync:false, v2Wav:'sawtooth', v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:62,v2Fm2Src:'sh',  v2Pw:0, v2Pwm:0, v2PwmSrc:'lfo', m1:60,m2:50,auxSrc:'ring', noiseType:'white',mAux:45, rev:1,cut:1600,res:64,vcfM0Src:'kybd',kybd:40,vcfM1Src:'sh', vcfM1:78,vcfM2Src:'adsr',vcfM2:28,hpf:220,drive:false,vcaLvl:82,vcaEnv:'ar',  adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:5, arR:180,a:8,  d:200,s:60,r:180},
  ring:   {lfoRate:3.8, lfoKeySync:false,lfoTempoSync:false,sh1:85, sh1Src:'vco1_saw',sh2:25,sh2Src:'vco2_sqr',shTrig:'lfo', lag:20, porta:10, duo:true, vcaGain:0,  v1Coarse:0,  v1Fine:0, v1Kybd:true, v1Wav:'pulse',    v1Fm1:3, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:40,v1Pwm:25,v1PwmSrc:'lfo', v2Coarse:7,  v2Fine:0,  sync:false, v2Wav:'pulse',    v2Fm1:3, v2Fm1Src:'lfo',   v2Fm2:0, v2Fm2Src:'adsr',v2Pw:40,v2Pwm:30,v2PwmSrc:'adsr',m1:55,m2:45,auxSrc:'ring', noiseType:'white',mAux:70, rev:3,cut:2400,res:32,vcfM0Src:'kybd',kybd:75,vcfM1Src:'lfo',vcfM1:6, vcfM2Src:'adsr',vcfM2:58,hpf:140,drive:false,vcaLvl:88,vcaEnv:'adsr',adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:5, arR:250,a:3,  d:360,s:10,r:340},
  drone:  {lfoRate:4.8, lfoKeySync:false,lfoTempoSync:true, sh1:25, sh1Src:'vco1_saw',sh2:90,sh2Src:'noise',   shTrig:'lfo', lag:85, porta:60, duo:false,vcaGain:68, v1Coarse:-12,v1Fine:0, v1Kybd:true, v1Wav:'sawtooth', v1Fm1:0, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:20,v1Pwm:35,v1PwmSrc:'lfo', v2Coarse:7,  v2Fine:-6, sync:false, v2Wav:'pulse',    v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:0, v2Fm2Src:'sh',  v2Pw:35,v2Pwm:60,v2PwmSrc:'lfo', m1:85,m2:75,auxSrc:'noise',noiseType:'pink', mAux:18, rev:2,cut:650, res:62,vcfM0Src:'kybd',kybd:65,vcfM1Src:'sh', vcfM1:72,vcfM2Src:'adsr',vcfM2:20,hpf:35, drive:false,vcaLvl:85,vcaEnv:'ar',  adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:40,arR:500,a:80, d:500,s:70,r:500},
  init:   {lfoRate:5.0, lfoKeySync:false,lfoTempoSync:false,sh1:0,  sh1Src:'vco1_saw',sh2:0, sh2Src:'noise',   shTrig:'lfo', lag:0,  porta:0,  duo:false,vcaGain:0,  v1Coarse:0,  v1Fine:0,  v1Kybd:true, v1Wav:'sawtooth',v1Fm1:0, v1Fm1Src:'lfo_sin',v1Fm2:0, v1Fm2Src:'sh',  v1Pw:0, v1Pwm:0, v1PwmSrc:'lfo', v2Coarse:0,  v2Fine:0,  sync:false,v2Wav:'sawtooth', v2Fm1:0, v2Fm1Src:'lfo',   v2Fm2:0, v2Fm2Src:'adsr',v2Pw:0, v2Pwm:0, v2PwmSrc:'lfo', m1:0, m2:0, auxSrc:'noise',noiseType:'white',mAux:0,  rev:3,cut:16000,res:0, vcfM0Src:'kybd',  kybd:0,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:0, hpf:16, drive:false,vcaLvl:0, vcaEnv:'ar',  adsrTrig:'kybd',arTrig:'kybd',repeatMode:'kybd',arA:2, arR:15, a:2,  d:20, s:0, r:15}
};
let arp = Object.assign({}, ARP_PRESETS.herbie);
let arpLastNoteIdx = 3;
function arpDroneActive(){
  return st.engine==='odyssey' && arp.vcaGain > 0;
}
function arpAutoRepeatActive(){
  return st.engine==='odyssey' && arp.repeatMode==='auto' && (arp.adsrTrig==='lfo' || arp.arTrig==='lfo');
}
function pushArpToEsp(){
  Object.keys(arp).forEach(k=>{
    const v = arp[k];
    api('a_'+k+'='+(typeof v === 'boolean' ? (v ? 1 : 0) : v));
  });
}
function arpDriveAmt(){
  return (typeof arp.drive === 'boolean') ? (arp.drive ? 32 : 0) : Math.max(0, Math.min(100, arp.drive || 0));
}
function arpFreqFromSlider(pos){
  return Math.round(16 * Math.pow(1000, Math.max(0, Math.min(1000, pos)) / 1000));
}
function arpFreqToSlider(hz){
  const h = Math.max(16, Math.min(16000, hz));
  return Math.round(1000 * Math.log(h / 16) / Math.log(1000));
}
function fmtArpHz(hz){
  return hz >= 1000 ? (hz / 1000).toFixed(hz >= 10000 ? 0 : 1) + ' k' : Math.round(hz) + ' Hz';
}
function arpEffLfoInfo(){
  if(arp.lfoTempoSync){
    const norm = Math.max(0, Math.min(1, (arp.lfoRate - 0.2) / 19.8));
    const idx = Math.min(ARP_LFO_DIVS.length - 1, Math.floor(norm * ARP_LFO_DIVS.length));
    const d = ARP_LFO_DIVS[idx];
    return { hz: Math.max(0.2, Math.min(25, (st.bpm / 60) * d[1])), label: d[0] };
  }
  const hz = Math.max(0.2, Math.min(20, arp.lfoRate));
  return { hz: hz, label: hz.toFixed(1) + ' Hz' };
}
function updateArpLfoLed(){
  const info = arpEffLfoInfo();
  const lbl = document.getElementById('av_lfr');
  if(lbl) lbl.textContent = info.label;
  return info;
}
function ensureArpFreeLfos(){
  if(!ctx) return null;
  const hz = arpEffLfoInfo().hz;
  if(!arpFreeLfo){
    arpFreeLfo = ctx.createOscillator(); arpFreeLfo.type = 'sine'; arpFreeLfo.frequency.value = hz; arpFreeLfo.start();
    arpFreeLfoSqr = ctx.createOscillator(); arpFreeLfoSqr.type = 'square'; arpFreeLfoSqr.frequency.value = hz; arpFreeLfoSqr.start();
  }
  return { sin: arpFreeLfo, sqr: arpFreeLfoSqr };
}
function updateArpLiveLfoRate(){
  const info = updateArpLfoLed();
  if(!ctx) return;
  if(arpFreeLfo) smoothParam(arpFreeLfo.frequency, info.hz, 0.015);
  if(arpFreeLfoSqr) smoothParam(arpFreeLfoSqr.frequency, info.hz, 0.015);
  if(st.engine==='odyssey' && voice && voice.engine==='odyssey'){
    if(voice.lfo) smoothParam(voice.lfo.frequency, info.hz, 0.015);
    if(voice.lfoSqr) smoothParam(voice.lfoSqr.frequency, info.hz, 0.015);
    if(voice.syncShTimer) voice.syncShTimer();
    if(voice.syncEgTimer) voice.syncEgTimer();
  }
}
function arpVcoHz(n, noteHz){
  if(n === 1){
    if(!arp.v1Kybd){
      const st = arp.v1Coarse + arp.v1Fine / 100;
      return Math.max(0.2, Math.min(25, 2.0 * Math.pow(2, st / 7.5)));
    }
    return noteHz * Math.pow(2, (arp.v1Coarse * 100 + arp.v1Fine) / 1200);
  }
  return noteHz * Math.pow(2, (arp.v2Coarse * 100 + arp.v2Fine) / 1200);
}
function arpPwmParams(hz, pwPct, modPct){
  const f = Math.max(20, hz), period = 1 / f;
  const duty = 0.50 - (pwPct / 100) * 0.44;
  const maxSwing = Math.min(duty - 0.04, 0.96 - duty);
  return { delay: duty * period, mod: (modPct / 100) * Math.max(0.02, maxSwing) * period };
}
function retriggerArpIfActive(){
  if(st.engine==='odyssey' && voice && voice.engine==='odyssey'){
    const idx = (typeof voice.noteIdx==='number') ? voice.noteIdx : arpLastNoteIdx;
    const droneOnly = !voice.gateHeld && !arpAutoRepeatActive();
    stopNote();
    playNote(idx, droneOnly);
  }
}
function updateArpLiveMix(){
  if(!(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx)) return;
  const sumMix = (arp.m1 + arp.m2 + arp.mAux) / 100;
  const norm = 0.68 / Math.max(0.85, Math.sqrt(sumMix));
  if(voice.g1) smoothParam(voice.g1.gain, (arp.m1/100)*norm, 0.015);
  if(voice.g2) smoothParam(voice.g2.gain, (arp.m2/100)*norm, 0.015);
  if(voice.auxGain){
    const auxScale = (arp.auxSrc==='ring') ? 0.85 : 0.55;
    smoothParam(voice.auxGain.gain, (arp.mAux/100)*norm*auxScale, 0.015);
  }
}
function updateArpLiveOscPitch(n){
  if(!(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx)) return;
  const base1 = voice.baseHz;
  const base2 = (arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : voice.baseHz;
  const h1 = arpVcoHz(1, base1), h2 = arpVcoHz(2, base2);
  if(n===1){
    voice.oscs.forEach(x=>{ if(x.n===1 || x.n===11) smoothParam(x.osc.frequency, h1, 0.01); });
    if(voice.ring1) smoothParam(voice.ring1.frequency, h1, 0.01);
  } else {
    voice.oscs.forEach(x=>{ if(x.n===2) smoothParam(x.osc.frequency, h2, 0.01); });
    if(voice.ring2) smoothParam(voice.ring2.frequency, h2, 0.01);
  }
  const syncHz = safeCut(Math.max(h1 * 1.12, h2));
  if(voice.syncBp)   smoothParam(voice.syncBp.frequency, syncHz, 0.01);
  if(voice.syncBp2)  smoothParam(voice.syncBp2.frequency, safeCut(syncHz * 2), 0.01);
  if(voice.syncPeak) smoothParam(voice.syncPeak.frequency, syncHz, 0.01);
  updateArpLivePwm(n);
}
function updateArpLivePwm(n){
  if(!(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx)) return;
  const dly = (n===1) ? voice.v1PwmDly : voice.v2PwmDly;
  const mod = (n===1) ? voice.v1PwmMod : voice.v2PwmMod;
  if(!dly) return;
  const base = (n===2 && arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : voice.baseHz;
  const hz = arpVcoHz(n, base);
  const p = arpPwmParams(hz, n===1 ? arp.v1Pw : arp.v2Pw, n===1 ? arp.v1Pwm : arp.v2Pwm);
  smoothParam(dly.delayTime, p.delay, 0.015);
  if(mod) smoothParam(mod.gain, p.mod, 0.015);
}
function setArp(k, v, lbl, suf, signed){
  arp[k] = v;
  if(k==='lfoRate'){
    updateArpLiveLfoRate();
    api('a_'+k+'='+v);
    return;
  }
  if(lbl){
    if(k==='v1Pw' || k==='v2Pw'){
      document.getElementById(lbl).textContent = Math.round(50 - (v/100)*44) + '%';
    } else if(k==='cut' || k==='hpf'){
      document.getElementById(lbl).textContent = fmtArpHz(v);
    } else {
      document.getElementById(lbl).textContent = (signed && v>0 ? '+' : '') + v + (suf||'');
    }
  }
  if(k==='rev'){ syncArpUI(); retriggerArpIfActive(); }
  if(k==='vcaGain'){
    if(st.engine==='odyssey' && st.webAudio){
      if(v > 0){
        if(!voice || voice.engine!=='odyssey') playNote(arpLastNoteIdx, true);
        else if(voice.vcaInit) smoothParam(voice.vcaInit.gain, (v/100)*0.32, 0.02);
      } else {
        if(voice && voice.engine==='odyssey'){
          if(voice.vcaInit) smoothParam(voice.vcaInit.gain, 0.0, 0.02);
          if(!voice.gateHeld && !arpAutoRepeatActive()) stopNote();
        }
      }
    }
    api('a_vcaGain='+v);
    return;
  }
  if(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx){
    if((k==='cut' || k==='kybd') && voice.filters){
      const tc = safeCut(arp.cut * (arp.vcfM0Src==='kybd' ? Math.pow(voice.baseHz/220, arp.kybd/100) : 1));
      voice.baseCut = tc;
      const envOff = (voice.gateHeld && ctx.currentTime >= (voice.fEnvEnd || 0))
        ? ((arp.vcfM2Src==='adsr') ? (arp.vcfM2/100)*(arp.s/100)*7200 : (arp.vcfM2/100)*7200)
        : 0;
      voice.filters.forEach(fl=>smoothParam(fl.frequency, safeCut(tc + envOff), 0.015));
      if(voice.vcfM1Gain) smoothParam(voice.vcfM1Gain.gain, safeVcfModCents(arp.vcfM1, tc), 0.015);
      if(k==='kybd' && voice.vcfM0Gain) smoothParam(voice.vcfM0Gain.gain, (v/100)*2200, 0.015);
    } else if((k==='vcfM2' || k==='s') && voice.filters && voice.gateHeld && ctx.currentTime >= (voice.fEnvEnd || 0)){
      const envOff = (arp.vcfM2Src==='adsr') ? (arp.vcfM2/100)*(arp.s/100)*7200 : (arp.vcfM2/100)*7200;
      voice.filters.forEach(fl=>smoothParam(fl.frequency, safeCut(voice.baseCut + envOff), 0.015));
      if(k==='s' && arp.vcaEnv==='adsr' && voice.vca) smoothParam(voice.vca.gain, 0.36*(arp.s/100), 0.02);
    } else if(k==='res' && voice.filters){
      applyVcfQ(voice.filters, v, arp.rev===1);
    } else if(k==='hpf' && voice.hpf){
      smoothParam(voice.hpf.frequency, v, 0.015);
    } else if(k==='vcaLvl' && voice.vcaTrim){
      smoothParam(voice.vcaTrim.gain, Math.max(0, v/100), 0.015);
    } else if(k==='sh1'){
      if(voice.sh1Gain) smoothParam(voice.sh1Gain.gain, v/100, 0.015);
      else if(v > 0 && (arp.v2Fm1Src==='sh_mix' || arp.vcfM0Src==='sh_mix')) retriggerArpIfActive();
    } else if(k==='sh2'){
      if(voice.sh2Gain) smoothParam(voice.sh2Gain.gain, v/100, 0.015);
      else if(v > 0 && (arp.v2Fm1Src==='sh_mix' || arp.vcfM0Src==='sh_mix')) retriggerArpIfActive();
    } else if(k==='m1' || k==='m2' || k==='mAux'){
      if((k==='m2' && v > 0 && !voice.g2) || (k==='mAux' && v > 0 && !voice.auxGain)){
        retriggerArpIfActive();
      } else {
        updateArpLiveMix();
      }
    } else if(k==='v1Coarse' || k==='v1Fine'){
      updateArpLiveOscPitch(1);
    } else if(k==='v2Coarse' || k==='v2Fine'){
      updateArpLiveOscPitch(2);
    } else if(k==='v1Fm1' && voice.v1Fm1Gain){
      smoothParam(voice.v1Fm1Gain.gain, (v/100)*120, 0.015);
    } else if(k==='v1Fm2' && voice.v1Fm2Gain){
      smoothParam(voice.v1Fm2Gain.gain, (v/100)*(arp.v1Fm2Src==='sh' ? 750 : 1200), 0.015);
    } else if(k==='v2Fm1' && voice.v2Fm1Gain){
      smoothParam(voice.v2Fm1Gain.gain, (v/100)*(arp.v2Fm1Src==='sh_mix' ? 900 : 120), 0.015);
    } else if(k==='v2Fm2'){
      if(arp.sync && voice.syncFormantGain){
        smoothParam(voice.syncFormantGain.gain, (v/100)*(arp.v2Fm2Src==='sh' ? 1600 : 3400), 0.015);
      } else if(voice.v2Fm2Gain){
        smoothParam(voice.v2Fm2Gain.gain, (v/100)*(arp.v2Fm2Src==='sh' ? 900 : 1200), 0.015);
      }
    } else if(k==='v1Pw' || k==='v1Pwm'){
      updateArpLivePwm(1);
    } else if(k==='v2Pw' || k==='v2Pwm'){
      updateArpLivePwm(2);
    } else if(k==='vcfM1' && voice.vcfM1Gain){
      smoothParam(voice.vcfM1Gain.gain, safeVcfModCents(v, voice.baseCut), 0.015);
    }
  }
  api('a_'+k+'='+v);
}
function togArp(k){
  arp[k]=!arp[k]; syncArpUI();
  if(k==='v1Kybd') updateArpLiveOscPitch(1);
  if(k==='lfoTempoSync') updateArpLiveLfoRate();
  if(k==='drive' && st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx && voice.vcaDrivePre){
    const d = arpDriveAmt();
    smoothParam(voice.vcaDrivePre.gain, 1 + (d/100)*1.6, 0.02);
    if(voice.vcaDriveShaper) voice.vcaDriveShaper.curve = makeOverloadCurve(d);
    if(voice.vcaDriveTrim) smoothParam(voice.vcaDriveTrim.gain, 1 - (d/100)*0.22, 0.02);
  }
  if(k==='sync' || k==='v1Kybd' || k==='lfoKeySync') retriggerArpIfActive();
  api('a_'+k+'='+(arp[k]?1:0));
}
function togArpChoice(k, arr){
  const i = arr.indexOf(arp[k]);
  arp[k] = arr[(i+1) % arr.length];
  syncArpUI();
  if(k==='adsrTrig' || k==='arTrig' || k==='repeatMode'){
    if(arpAutoRepeatActive()){
      if(st.webAudio && (!voice || voice.engine!=='odyssey')) playNote(arpLastNoteIdx);
      else if(voice && voice.syncEgTimer) voice.syncEgTimer();
    } else {
      if(voice && voice.syncEgTimer) voice.syncEgTimer();
      if(!arpDroneActive() && heldKeys.length===0 && !pointerDown && voice && voice.engine==='odyssey') stopNote();
    }
  } else if(k==='shTrig'){
    if(voice && voice.engine==='odyssey' && voice.syncShTimer) voice.syncShTimer();
  } else {
    retriggerArpIfActive();
  }
  api('a_'+k+'='+arp[k]);
}
function syncArpUI(){
  const setTsw = (id, isTop) => {
    const el = document.getElementById(id);
    if(!el) return;
    el.classList.toggle('is-top', !!isTop);
    el.classList.toggle('is-bot', !isTop);
  };
  const revEl = document.getElementById('a_rev');
  if(revEl){
    revEl.classList.remove('pos-1','pos-2','pos-3');
    revEl.classList.add('pos-' + (arp.rev || 2));
  }
  setTsw('aw_v1kb',   arp.v1Kybd);
  setTsw('aw_sync',   !arp.sync); // Haut = SYNC OFF, Bas = ON (comme sur la façade originale !)
  setTsw('aw_v1fm1s', arp.v1Fm1Src !== 'lfo_sqr');
  setTsw('aw_v1fm2s', arp.v1Fm2Src !== 'adsr');
  setTsw('aw_v1pwms', arp.v1PwmSrc !== 'adsr');
  setTsw('aw_v2fm1s', arp.v2Fm1Src !== 'sh_mix');
  setTsw('aw_v2fm2s', arp.v2Fm2Src !== 'adsr');
  setTsw('aw_v2pwms', arp.v2PwmSrc !== 'adsr');
  setTsw('aw_aux',    arp.auxSrc !== 'ring'); // Haut = NOISE, Bas = RING MOD
  setTsw('aw_v1w',    arp.v1Wav !== 'pulse');
  setTsw('aw_v2w',    arp.v2Wav !== 'pulse');
  setTsw('aw_kybs',   arp.vcfM0Src !== 'sh_mix');
  setTsw('aw_lks',    !arp.lfoKeySync);   // Haut = OFF, Bas = ON
  setTsw('aw_lts',    !arp.lfoTempoSync); // Haut = OFF, Bas = ON
  setTsw('aw_sh1s',   arp.sh1Src !== 'vco1_sqr');
  setTsw('aw_sh2s',   arp.sh2Src !== 'vco2_sqr');
  setTsw('aw_sht',    arp.shTrig === 'lfo');
  setTsw('aw_nt',     arp.noiseType !== 'pink'); // Haut = WHITE, Bas = PINK
  setTsw('aw_fm1s',   arp.vcfM1Src === 'sh');
  setTsw('aw_fm2s',   arp.vcfM2Src === 'adsr');
  setTsw('aw_drv',    !arpDriveAmt()); // Haut = OFF, Bas = ON
  setTsw('aw_ve',     arp.vcaEnv === 'ar');
  setTsw('aw_adsrt',  arp.adsrTrig !== 'lfo');
  setTsw('aw_rpt',    arp.repeatMode !== 'auto');
  setTsw('aw_art',    arp.arTrig !== 'lfo');
  document.getElementById('aw_duo').classList.toggle('on', arp.duo);
  document.getElementById('aw_duo').textContent = arp.duo ? 'DUO (2V)' : 'MONO';
  const mapA = [
    ['ar_sh1','sh1','av_sh1','%'], ['ar_sh2','sh2','av_sh2','%'],
    ['ar_lag','lag','av_lag',' ms'], ['ar_prt','porta','av_prt',' ms'], ['ar_vg','vcaGain','av_vg','%'],
    ['ar_v1c','v1Coarse','av_v1c',' st',true], ['ar_v1f','v1Fine','av_v1f',' ct',true],
    ['ar_v1fm1','v1Fm1','av_v1fm1','%'], ['ar_v1fm2','v1Fm2','av_v1fm2','%'], ['ar_v1pwm','v1Pwm','av_v1pwm','%'],
    ['ar_v2c','v2Coarse','av_v2c',' st',true], ['ar_v2f','v2Fine','av_v2f',' ct',true],
    ['ar_v2fm1','v2Fm1','av_v2fm1','%'], ['ar_v2fm2','v2Fm2','av_v2fm2','%'], ['ar_v2pwm','v2Pwm','av_v2pwm','%'],
    ['ar_m1','m1','av_m1','%'], ['ar_m2','m2','av_m2','%'], ['ar_ma','mAux','av_ma','%'],
    ['ar_res','res','av_res','%'], ['ar_kyb','kybd','av_kyb','%'],
    ['ar_fm1','vcfM1','av_fm1','%'], ['ar_fm2','vcfM2','av_fm2','%'],
    ['ar_vcal','vcaLvl','av_vcal','%'],
    ['ar_ara','arA','av_ara',' ms'], ['ar_arr','arR','av_arr',' ms'],
    ['ar_a','a','av_a',' ms'], ['ar_d','d','av_d',' ms'], ['ar_s','s','av_s','%'], ['ar_r','r','av_r',' ms']
  ];
  mapA.forEach(([id,k,lb,sf,sgn])=>{
    document.getElementById(id).value = arp[k];
    document.getElementById(lb).textContent = (sgn&&arp[k]>0?'+':'')+arp[k]+sf;
  });
  document.getElementById('ar_cut').value = arpFreqToSlider(arp.cut);
  document.getElementById('av_cut').textContent = fmtArpHz(arp.cut);
  document.getElementById('ar_hpf').value = arpFreqToSlider(arp.hpf);
  document.getElementById('av_hpf').textContent = fmtArpHz(arp.hpf);
  document.getElementById('ar_v1pw').value = arp.v1Pw;
  document.getElementById('av_v1pw').textContent = Math.round(50 - (arp.v1Pw/100)*44) + '%';
  document.getElementById('ar_v2pw').value = arp.v2Pw;
  document.getElementById('av_v2pw').textContent = Math.round(50 - (arp.v2Pw/100)*44) + '%';
  document.getElementById('ar_lfr').value = Math.round(arp.lfoRate*10);
  updateArpLiveLfoRate();
}
function loadArpPreset(name, btn){
  Object.assign(arp, ARP_PRESETS[name]);
  document.querySelectorAll('#odyssey .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  // Évite qu'un Drive Mixer activé par un autre synthé (ex: Waldo 70s) ne salisse les presets Odyssey
  if(mixer.synth.drive){
    mixer.synth.drive = false;
    api('mx_synth_drive=0');
    syncMixerUI(); applyMixerAudio();
  }
  syncArpUI();
  pushArpToEsp();
  if(st.engine === 'odyssey' && st.webAudio){
    if(arp.vcaGain > 0){
      stopNote();
      playNote(arpLastNoteIdx, true);
    } else if((arp.vcaLvl === 0 && arp.vcaGain === 0) || (!arpAutoRepeatActive() && heldKeys.length===0 && !pointerDown)){
      stopNote();
    }
  }
}
syncArpUI();

// --- SEQUENTIAL CIRCUITS PRO-ONE (CEM3340 Osc A/B + CEM3320 24dB + Matrice 2 Bus DIRECT/WHEEL + Poly-Mod + Hard Sync) ---
const PO_PRESETS = {
  vince:   {aFreq:0,  aOct:0, aSaw:true, aPulse:true,  aPw:25, sync:false, bFreq:8,   bOct:0, bSaw:true,  bTri:false, bPulse:false, bPw:0,  bLoFreq:false, bKybd:true,  lfoRate:5.2, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:0,  mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:18, mLfoWh:true,  dAFreq:2, dAPw:0, dBFreq:0, dBPw:0, dFilt:0, mixA:90, mixB:80, mixNoise:0,  glide:18, autoGlide:true,  retrig:false, repeat:false, drone:false, cut:460,  res:36, envAmt:74, kybd:65, fA:4,  fD:220, fS:18, fR:140, aA:4,  aD:260, aS:65, aR:120, tune:0, vol:88, pitchWh:0, modWh:0},
  letsgo:  {aFreq:600,aOct:1, aSaw:true, aPulse:true,  aPw:55, sync:true,  bFreq:0,   bOct:1, bSaw:true,  bTri:false, bPulse:false, bPw:0,  bLoFreq:false, bKybd:true,  lfoRate:5.5, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:86, mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:16, mLfoWh:true,  dAFreq:1, dAPw:0, dBFreq:0, dBPw:0, dFilt:0, mixA:98, mixB:28, mixNoise:0,  glide:14, autoGlide:true,  retrig:false, repeat:false, drone:false, cut:1450, res:38, envAmt:56, kybd:85, fA:2,  fD:240, fS:10, fR:150, aA:2,  aD:280, aS:82, aR:140, tune:0, vol:88, pitchWh:0, modWh:0},
  polymod: {aFreq:0,  aOct:2, aSaw:false,aPulse:true,  aPw:0,  sync:false, bFreq:615, bOct:2, bSaw:false, bTri:true,  bPulse:false, bPw:0,  bLoFreq:false, bKybd:true,  lfoRate:4.2, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:0,  mFilWh:false, mOscBAmt:78, mOscBWh:false, mLfoAmt:12, mLfoWh:true,  dAFreq:1, dAPw:0, dBFreq:0, dBPw:0, dFilt:1, mixA:95, mixB:0,  mixNoise:0,  glide:0,  autoGlide:true,  retrig:true,  repeat:false, drone:false, cut:950,  res:32, envAmt:72, kybd:90, fA:2,  fD:650, fS:8,  fR:900, aA:2,  aD:1100,aS:0,  aR:1100,tune:0, vol:88, pitchWh:0, modWh:0},
  sync:    {aFreq:700,aOct:1, aSaw:true, aPulse:true,  aPw:20, sync:true,  bFreq:0,   bOct:0, bSaw:true,  bTri:false, bPulse:false, bPw:0,  bLoFreq:false, bKybd:true,  lfoRate:5.8, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:86, mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:18, mLfoWh:true,  dAFreq:1, dAPw:0, dBFreq:0, dBPw:0, dFilt:0, mixA:100,mixB:28, mixNoise:0,  glide:55, autoGlide:true,  retrig:false, repeat:false, drone:false, cut:4800, res:24, envAmt:35, kybd:85, fA:65, fD:520, fS:25, fR:240, aA:6,  aD:300, aS:82, aR:220, tune:0, vol:88, pitchWh:0, modWh:0},
  zap:     {aFreq:0,  aOct:1, aSaw:true, aPulse:false, aPw:0,  sync:false, bFreq:-500,bOct:0, bSaw:false, bTri:false, bPulse:true,  bPw:40, bLoFreq:false, bKybd:true,  lfoRate:7.5, lfoSaw:true,  lfoTri:false, lfoSqr:false, mFilAmt:45, mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:30, mLfoWh:false, dAFreq:0, dAPw:1, dBFreq:0, dBPw:0, dFilt:1, mixA:75, mixB:65, mixNoise:18, glide:0,  autoGlide:true,  retrig:true,  repeat:false, drone:false, cut:220,  res:86, envAmt:92, kybd:45, fA:2,  fD:165, fS:0,  fR:110, aA:2,  aD:210, aS:10, aR:140, tune:0, vol:85, pitchWh:0, modWh:0},
  pluck:   {aFreq:0,  aOct:1, aSaw:true, aPulse:true,  aPw:45, sync:false, bFreq:6,   bOct:1, bSaw:false, bTri:false, bPulse:true,  bPw:30, bLoFreq:false, bKybd:true,  lfoRate:3.4, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:0,  mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:42, mLfoWh:false, dAFreq:0, dAPw:1, dBFreq:0, dBPw:1, dFilt:0, mixA:85, mixB:80, mixNoise:0,  glide:0,  autoGlide:true,  retrig:true,  repeat:false, drone:false, cut:380,  res:28, envAmt:78, kybd:75, fA:2,  fD:180, fS:8,  fR:180, aA:2,  aD:240, aS:12, aR:210, tune:0, vol:88, pitchWh:0, modWh:0},
  drone:   {aFreq:0,  aOct:0, aSaw:true, aPulse:true,  aPw:35, sync:false, bFreq:700, bOct:0, bSaw:true,  bTri:true,  bPulse:false, bPw:0,  bLoFreq:false, bKybd:false, lfoRate:0.45,lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:0,  mFilWh:false, mOscBAmt:28, mOscBWh:false, mLfoAmt:58, mLfoWh:false, dAFreq:0, dAPw:1, dBFreq:0, dBPw:0, dFilt:1, mixA:82, mixB:70, mixNoise:14, glide:80, autoGlide:false, retrig:false, repeat:false, drone:true,  cut:520,  res:54, envAmt:22, kybd:50, fA:180,fD:900, fS:55, fR:700, aA:150,aD:800, aS:85, aR:650, tune:0, vol:82, pitchWh:0, modWh:0},
  init:    {aFreq:0,  aOct:1, aSaw:true, aPulse:false, aPw:0,  sync:false, bFreq:0,   bOct:1, bSaw:false, bTri:false, bPulse:false, bPw:0,  bLoFreq:false, bKybd:true,  lfoRate:4.0, lfoSaw:false, lfoTri:true,  lfoSqr:false, mFilAmt:0,  mFilWh:false, mOscBAmt:0,  mOscBWh:false, mLfoAmt:0,  mLfoWh:false, dAFreq:0, dAPw:0, dBFreq:0, dBPw:0, dFilt:0, mixA:85, mixB:0,  mixNoise:0,  glide:0,  autoGlide:true,  retrig:false, repeat:false, drone:false, cut:15000,res:0,  envAmt:0,  kybd:50, fA:2,  fD:200, fS:50, fR:120, aA:2,  aD:200, aS:85, aR:100, tune:0, vol:88, pitchWh:0, modWh:0}
};
let po = Object.assign({}, PO_PRESETS.vince);
let poLastNoteIdx = 3;
let poLastHz = 0;

function poDroneActive(){ return st.engine === 'proone' && !!po.drone; }
function poRepeatActive(){ return st.engine === 'proone' && !!po.repeat; }
function poSetGateLed(on){
  const el = document.getElementById('poGateLed');
  if(el) el.classList.toggle('on', !!on);
}
function poOscHz(which, noteHz){
  const bendSt = (po.pitchWh / 100) * 2; // ±2 demi-tons sur Pitch Bend
  const masterMult = Math.pow(2, (po.tune + bendSt * 100) / 1200);
  if(which === 'A'){
    const oct = (po.aOct - 1);
    return Math.max(16, Math.min(14000, noteHz * Math.pow(2, oct + po.aFreq / 1200) * masterMult));
  }
  if(po.bLoFreq){
    const norm = (po.bFreq + 1200) / 2400; // 0..1
    return Math.max(0.15, Math.min(35, 0.2 * Math.pow(150, norm) * Math.pow(2, po.bOct * 0.5)));
  }
  const ref = po.bKybd ? noteHz : 110;
  const oct = (po.bOct - 1);
  return Math.max(16, Math.min(14000, ref * Math.pow(2, oct + po.bFreq / 1200) * masterMult));
}
function poPwmDelaySec(hz, pwPct){
  const f = Math.max(20, hz);
  const duty = 0.50 - (Math.max(0, Math.min(100, pwPct)) / 100) * 0.44;
  return Math.max(0.0001, Math.min(0.048, duty / f));
}
function pushProOneToEsp(){
  Object.keys(po).forEach(k=>{
    const v = po[k];
    if(k === 'pitchWh') api('pitchBend=' + v);
    else if(k === 'modWh') api('modWheel=' + v);
    else api('p_' + k + '=' + (typeof v === 'boolean' ? (v ? 1 : 0) : v));
  });
}
function pkValToNorm(el, val){
  const mn = +el.dataset.min, mx = +el.dataset.max;
  if(el.dataset.log){
    const a = Math.max(0.001, mn), b = Math.max(a + 0.001, mx);
    return Math.max(0, Math.min(1, Math.log(Math.max(a, val) / a) / Math.log(b / a)));
  }
  return Math.max(0, Math.min(1, (val - mn) / (mx - mn)));
}
function pkNormToVal(el, norm){
  const n = Math.max(0, Math.min(1, norm));
  const mn = +el.dataset.min, mx = +el.dataset.max;
  let v;
  if(el.dataset.log){
    const a = Math.max(0.001, mn), b = Math.max(a + 0.001, mx);
    v = a * Math.pow(b / a, n);
  } else {
    v = mn + n * (mx - mn);
  }
  if(el.dataset.step){
    const stp = +el.dataset.step;
    return Math.round(v / stp) * stp;
  }
  if(el.dataset.pk === 'lfoRate') return Math.round(v * 10) / 10;
  return Math.round(v);
}
function fmtPoVal(k, v){
  if(k === 'aOct' || k === 'bOct') return ["16'","8'","4'","2'"][Math.max(0, Math.min(3, v))] || "8'";
  if(k === 'aFreq' || k === 'bFreq' || k === 'tune') return (v > 0 ? '+' : '') + v + ' ct';
  if(k === 'aPw' || k === 'bPw') return Math.round(50 - (v / 100) * 44) + '%';
  if(k === 'lfoRate') return (v < 10 ? v.toFixed(1) : Math.round(v)) + ' Hz';
  if(k === 'cut') return v >= 1000 ? (v / 1000).toFixed(v >= 10000 ? 0 : 1) + ' k' : Math.round(v) + ' Hz';
  if(k === 'glide' || k === 'fA' || k === 'fD' || k === 'fR' || k === 'aA' || k === 'aD' || k === 'aR'){
    return v >= 1000 ? (v / 1000).toFixed(2) + ' s' : Math.round(v) + ' ms';
  }
  return Math.round(v) + '%';
}
function syncPoUI(){
  document.querySelectorAll('#proone .pk').forEach(el=>{
    const k = el.dataset.pk;
    const v = po[k];
    const norm = pkValToNorm(el, v);
    const deg = -135 + norm * 270;
    const cap = el.querySelector('.pk-cap');
    if(cap) cap.style.transform = 'rotate(' + deg.toFixed(1) + 'deg)';
    const lbl = document.getElementById('pv_' + k);
    if(lbl) lbl.textContent = fmtPoVal(k, v);
  });
  ['mFilWh','mOscBWh','mLfoWh','aSaw','aPulse','sync','bSaw','bTri','bPulse','bLoFreq','bKybd','lfoSaw','lfoTri','lfoSqr','autoGlide','retrig','repeat','drone'].forEach(k=>{
    const el = document.getElementById('pw_' + k);
    if(el){
      el.classList.toggle('is-top', !!po[k]);
      el.classList.toggle('is-bot', !po[k]);
    }
  });
  ['dAFreq','dAPw','dBFreq','dBPw','dFilt'].forEach(k=>{
    const el = document.getElementById('pd_' + k);
    if(el){
      const d = po[k] || 0;
      el.classList.remove('p-off','p-dir','p-wh');
      el.classList.add(d === 2 ? 'p-wh' : (d === 1 ? 'p-dir' : 'p-off'));
    }
  });
  const pw = document.getElementById('poPitchWh'); if(pw) pw.value = po.pitchWh;
  const mw = document.getElementById('poModWh');   if(mw) mw.value = po.modWh;
  const vp = document.getElementById('pv_pitch');  if(vp) vp.textContent = (po.pitchWh > 0 ? '+' : '') + po.pitchWh + '%';
  const vm = document.getElementById('pv_mod');    if(vm) vm.textContent = po.modWh + '%';
}
function applyPoLiveParam(k){
  if(!(st.engine === 'proone' && voice && voice.engine === 'proone' && ctx)) return;
  const now = ctx.currentTime;
  const v = voice;
  if(k === 'aFreq' || k === 'aOct' || k === 'bFreq' || k === 'bOct' || k === 'tune' || k === 'pitchWh'){
    const hA = poOscHz('A', v.baseHz), hB = poOscHz('B', v.baseHz);
    v.oscs.forEach(x=>{
      const f = (x.n === 2) ? hB : (po.sync ? hB : hA);
      smoothParam(x.osc.frequency, f, 0.012);
    });
    if(v.syncBp){
      const sh = safeCut(Math.max(hB * 1.15, hA));
      smoothParam(v.syncBp.frequency, sh, 0.012);
      if(v.syncBp2) smoothParam(v.syncBp2.frequency, safeCut(sh * 2), 0.012);
      if(v.syncPeak) smoothParam(v.syncPeak.frequency, sh, 0.012);
    }
    if(v.aPwmDly) smoothParam(v.aPwmDly.delayTime, poPwmDelaySec(po.sync ? hB : hA, po.aPw), 0.012);
    if(v.bPwmDly) smoothParam(v.bPwmDly.delayTime, poPwmDelaySec(hB, po.bPw), 0.012);
  }
  if(k === 'aPw' && v.aPwmDly) smoothParam(v.aPwmDly.delayTime, poPwmDelaySec(po.sync ? poOscHz('B', v.baseHz) : poOscHz('A', v.baseHz), po.aPw), 0.012);
  if(k === 'bPw' && v.bPwmDly) smoothParam(v.bPwmDly.delayTime, poPwmDelaySec(poOscHz('B', v.baseHz), po.bPw), 0.012);
  if(k === 'lfoRate'){
    if(v.lfoOscs) v.lfoOscs.forEach(o=>smoothParam(o.frequency, po.lfoRate, 0.015));
    if(v.syncRptTimer) v.syncRptTimer();
  }
  if(k === 'mixA' || k === 'mixB' || k === 'mixNoise'){
    const s = (po.mixA + po.mixB + po.mixNoise) / 100;
    const norm = 0.65 / Math.max(0.85, Math.sqrt(s));
    if(v.gA) smoothParam(v.gA.gain, (po.mixA / 100) * norm, 0.015);
    if(v.gB) smoothParam(v.gB.gain, (po.mixB / 100) * norm, 0.015);
    if(v.gN) smoothParam(v.gN.gain, (po.mixNoise / 100) * 0.55 * norm, 0.015);
  }
  if(k === 'cut' || k === 'kybd' || k === 'fS' || k === 'envAmt'){
    const tc = safeCut(po.cut * Math.pow(v.baseHz / 220, po.kybd / 100));
    v.baseCut = tc;
    if(now >= (v.fEnvEnd || 0) && (v.gateHeld || po.drone)){
      const susCut = safeCut(tc + (po.envAmt / 100) * (po.fS / 100) * 7600);
      v.filters.forEach(fl=>smoothParam(fl.frequency, susCut, 0.015));
    }
  }
  if(k === 'aS' && v.vca && now >= (v.aEnvEnd || 0) && (v.gateHeld || po.drone)){
    const floor = po.drone ? 0.85 : 0.0001;
    smoothParam(v.vca.gain, Math.max(floor, po.aS / 100), 0.015);
  }
  if(k === 'res' && v.filters){
    const r = po.res / 100;
    smoothParam(v.filters[0].Q, 0.72 + r * 3.0, 0.015);
    smoothParam(v.filters[1].Q, 0.72 + r * 10.5, 0.015);
  }
  if(k === 'vol' && v.vcaVol) smoothParam(v.vcaVol.gain, 0.36 * (po.vol / 100), 0.015);
  if(k === 'modWh'){
    if(v.whBusGain) smoothParam(v.whBusGain.gain, po.modWh / 100, 0.015);
    if(v.gOscBLinFm && po.mOscBWh) smoothParam(v.gOscBLinFm.gain, poOscHz('A', v.baseHz) * 2.2 * (po.mOscBAmt / 100) * (po.modWh / 100), 0.015);
  }
  if(k === 'mFilAmt' && v.gFilSrc) smoothParam(v.gFilSrc.gain, po.mFilAmt / 100, 0.015);
  if(k === 'mOscBAmt'){
    if(v.gOscBSrc) smoothParam(v.gOscBSrc.gain, po.mOscBAmt / 100, 0.015);
    if(v.gOscBLinFm) smoothParam(v.gOscBLinFm.gain, poOscHz('A', v.baseHz) * 2.2 * (po.mOscBAmt / 100) * (po.mOscBWh ? po.modWh / 100 : 1), 0.015);
  }
  if(k === 'mLfoAmt' && v.gLfoSrc) smoothParam(v.gLfoSrc.gain, po.mLfoAmt / 100, 0.015);
}
function retriggerPoIfActive(){
  if(st.engine === 'proone' && voice && voice.engine === 'proone'){
    const idx = (typeof voice.noteIdx === 'number') ? voice.noteIdx : poLastNoteIdx;
    const droneOnly = !voice.gateHeld && !poRepeatActive();
    stopNote();
    playNote(idx, droneOnly);
  }
}
function setPo(k, val){
  po[k] = val;
  syncPoUI();
  api('p_' + k + '=' + val);
  applyPoLiveParam(k);
}
function togPo(k){
  po[k] = !po[k];
  syncPoUI();
  api('p_' + k + '=' + (po[k] ? 1 : 0));
  if(k === 'drone'){
    if(po.drone){
      if(!voice && st.engine === 'proone') playNote(poLastNoteIdx, true);
      else retriggerPoIfActive();
    } else {
      if(voice && voice.engine === 'proone' && !voice.gateHeld && !poRepeatActive()) stopNote();
      else retriggerPoIfActive();
    }
    return;
  }
  if(k === 'repeat'){
    if(po.repeat && !voice && st.engine === 'proone') playNote(poLastNoteIdx, true);
    else if(voice && voice.engine === 'proone'){
      if(voice.syncRptTimer) voice.syncRptTimer();
      if(!po.repeat && !po.drone && !voice.gateHeld) stopNote();
    }
    return;
  }
  retriggerPoIfActive();
}
function cycPoDest(k){
  // Cycle 3 positions : 0 (OFF) -> 1 (DIR) -> 2 (WH) -> 0
  po[k] = ((po[k] || 0) + 1) % 3;
  syncPoUI();
  api('p_' + k + '=' + po[k]);
  retriggerPoIfActive();
}
function setPoWheel(which, val){
  const k = (which === 'pitch') ? 'pitchWh' : 'modWh';
  po[k] = val;
  syncPoUI();
  api((which === 'pitch' ? 'pitchBend=' : 'modWheel=') + val);
  applyPoLiveParam(k);
}
function resetPoPitch(){
  if(po.pitchWh === 0) return;
  setPoWheel('pitch', 0);
}
function loadPoPreset(name, btn){
  Object.assign(po, PO_PRESETS[name]);
  stopNote();
  document.querySelectorAll('#proone .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  syncPoUI();
  pushProOneToEsp();
  if(st.engine === 'proone' && (po.drone || po.repeat)) playNote(poLastNoteIdx, true);
}
function makePoTicksSvg(scale){
  let s = '<svg class="pk-ticks" viewBox="0 0 60 60">';
  const cx = 30, cy = 30;
  let labels;
  if(scale === 'oct4')      labels = ['0','1','2','3'];
  else if(scale === 'tune') labels = ['5','4','3','2','1','0','1','2','3','4','5'];
  else                      labels = ['0','1','2','3','4','5','6','7','8','9','10'];
  const n = labels.length;
  for(let i = 0; i < n; i++){
    const deg = -135 + (i / (n - 1)) * 270;
    const rad = (deg - 90) * Math.PI / 180;
    const x1 = (cx + Math.cos(rad) * 14.5).toFixed(1), y1 = (cy + Math.sin(rad) * 14.5).toFixed(1);
    const x2 = (cx + Math.cos(rad) * 18.8).toFixed(1), y2 = (cy + Math.sin(rad) * 18.8).toFixed(1);
    const tx = (cx + Math.cos(rad) * 24.4).toFixed(1), ty = (cy + Math.sin(rad) * 24.4 + 2.0).toFixed(1);
    s += '<line x1="' + x1 + '" y1="' + y1 + '" x2="' + x2 + '" y2="' + y2 + '" stroke="#cfd5df" stroke-width="1.15"/>';
    s += '<text x="' + tx + '" y="' + ty + '" fill="#dde3ed" font-size="6.2" font-weight="800" font-family="system-ui,sans-serif" text-anchor="middle">' + labels[i] + '</text>';
  }
  return s + '</svg>';
}
function initPoKnobs(){
  document.querySelectorAll('#proone .pk').forEach(el=>{
    const dial = el.querySelector('.pk-dial');
    if(dial && !dial.querySelector('.pk-ticks')){
      dial.insertAdjacentHTML('afterbegin', makePoTicksSvg(el.dataset.scale || '0-10'));
    }
    const k = el.dataset.pk;
    let startY = 0, startNorm = 0;
    el.addEventListener('pointerdown', e=>{
      e.preventDefault();
      try{ el.setPointerCapture(e.pointerId); }catch(err){}
      startY = e.clientY;
      startNorm = pkValToNorm(el, po[k]);
      el.classList.add('dragging');
    });
    el.addEventListener('pointermove', e=>{
      if(!el.classList.contains('dragging')) return;
      const sens = (e.shiftKey ? 360 : 125) * fsScale;
      const norm = Math.max(0, Math.min(1, startNorm + (startY - e.clientY) / sens));
      const val = pkNormToVal(el, norm);
      if(val !== po[k]) setPo(k, val);
    });
    const stopDrag = ()=>el.classList.remove('dragging');
    el.addEventListener('pointerup', stopDrag);
    el.addEventListener('pointercancel', stopDrag);
    el.addEventListener('wheel', e=>{
      e.preventDefault();
      const step = el.dataset.step ? (1 / (+el.dataset.max - +el.dataset.min)) : (e.shiftKey ? 0.01 : 0.035);
      const norm = Math.max(0, Math.min(1, pkValToNorm(el, po[k]) + (e.deltaY < 0 ? step : -step)));
      setPo(k, pkNormToVal(el, norm));
    }, { passive: false });
    el.addEventListener('dblclick', ()=>{
      if(el.dataset.def !== undefined) setPo(k, +el.dataset.def);
    });
    if(el.dataset.def !== undefined){
      bindTouchDoubleTap(el, () => setPo(k, +el.dataset.def));
    }
  });
}
initPoKnobs();
syncPoUI();

// --- MOTEUR WEBAUDIO CENTRALISÉ (3 tranches Mixer -> Bus Drive + Bus Reverb -> Master Comp) ---
function makeOverloadCurve(pct){
  const key = 'o_' + Math.round(pct);
  if(_curveCache[key]) return _curveCache[key];
  // Longueur impaire (513) : l'indice central 256 correspond exactement à x = 0 -> zéro offset DC !
  const n = 513, curve = new Float32Array(n), k = 1 + (pct/100)*5.5, norm = Math.tanh(k);
  for(let i=0;i<n;i++){ const x=(i*2)/(n-1)-1; curve[i]=Math.tanh(x*k)/norm; }
  curve[(n-1)>>1] = 0;
  _curveCache[key] = curve;
  return curve;
}
function makeAsymOverloadCurve(pct){
  const key = 'a_' + Math.round(pct);
  if(_curveCache[key]) return _curveCache[key];
  // Saturation asymétrique façon étage transistor pré-filtre Model D (harmoniques paires + impaires, zéro DC à x=0)
  const n = 513, curve = new Float32Array(n);
  const amt = Math.max(0, Math.min(100, pct)) / 100;
  const k = 1.0 + amt * 9.5;
  const bias = amt * 0.24;
  const dc = Math.tanh(bias), norm = Math.tanh(k + bias) - dc;
  for(let i=0;i<n;i++){
    const x = (i*2)/(n-1) - 1;
    curve[i] = (Math.tanh(x*k + bias) - dc) / (norm || 1);
  }
  curve[(n-1)>>1] = 0;
  _curveCache[key] = curve;
  return curve;
}
function ensureAudio(){
  if(!ctx){
    const AC = window.AudioContext || window.webkitAudioContext;
    try{ ctx = new AC({ latencyHint: 'playback' }); }catch(e){ ctx = new AC(); }
    // PeriodicWave Pulse Large (30%) et Pulse Étroit (12%) pour le Model D (synthèse de Fourier propre)
    const makePulseWave = duty => {
      const H = 48, real = new Float32Array(H), imag = new Float32Array(H);
      for(let k=1;k<H;k++){ real[k] = (2/(k*Math.PI)) * Math.sin(k*Math.PI*duty); }
      return ctx.createPeriodicWave(real, imag);
    };
    pulseWave25 = makePulseWave(0.30);
    pulseWaveNarrow = makePulseWave(0.12);
    tbSquareWave = makePulseWave(0.42); // Impulsion asymétrique ~42% façon transistor shaper TB-303
    const len = ctx.sampleRate * 2;
    noiseBuf = ctx.createBuffer(1, len, ctx.sampleRate);
    pinkBuf  = ctx.createBuffer(1, len, ctx.sampleRate);
    metal808Buf = ctx.createBuffer(1, Math.round(ctx.sampleRate * 1.5), ctx.sampleRate);
    const w = noiseBuf.getChannelData(0), p = pinkBuf.getChannelData(0), m8 = metal808Buf.getChannelData(0);
    // Banc métallique TR-808 authentique : 6 oscillateurs carrés inharmoniques (205, 304, 370, 523, 540, 800 Hz)
    const f808 = [205.3, 304.4, 369.6, 522.7, 540.0, 800.0];
    const srInv = 1 / ctx.sampleRate;
    let b0=0,b1=0,b2=0,b3=0,b4=0,b5=0,b6=0;
    for(let i=0;i<len;i++){
      const white = Math.random()*2 - 1;
      w[i] = white;
      b0 = 0.99886*b0 + white*0.0555179; b1 = 0.99332*b1 + white*0.0750759;
      b2 = 0.96900*b2 + white*0.1538520; b3 = 0.86650*b3 + white*0.3104856;
      b4 = 0.55000*b4 + white*0.5329522; b5 = -0.7616*b5 - white*0.0168980;
      p[i] = (b0+b1+b2+b3+b4+b5+b6 + white*0.5362) * 0.11; b6 = white*0.115926;
      if(i < m8.length){
        const tSec = i * srInv;
        let sq = 0;
        for(let k=0;k<6;k++) sq += ((tSec * f808[k]) % 1 < 0.5) ? 1 : -1;
        m8[i] = (sq / 6) * 0.82 + white * 0.18;
      }
    }

    masterComp = ctx.createDynamicsCompressor();
    masterComp.threshold.value = -14; masterComp.knee.value = 14; masterComp.ratio.value = 2.5;
    masterComp.attack.value = 0.025; masterComp.release.value = 0.16;
    compMakeup = ctx.createGain(); compMakeup.gain.value = Math.pow(10, 2/20);
    // Limiteur de sécurité transparent post-makeup (évite tout clip numérique même avec Makeup +12 dB)
    masterLim = ctx.createDynamicsCompressor();
    masterLim.threshold.value = -1.5; masterLim.knee.value = 3; masterLim.ratio.value = 20;
    masterLim.attack.value = 0.002; masterLim.release.value = 0.06;
    masterGain = ctx.createGain(); masterGain.gain.value = 0.7;
    masterComp.connect(compMakeup); compMakeup.connect(masterLim); masterLim.connect(masterGain); masterGain.connect(ctx.destination);
    if(ctx.createMediaStreamDestination){
      recDest = ctx.createMediaStreamDestination();
      masterGain.connect(recDest);
    }

    // Bus Drive partagé (+ filtre coupe-DC 22 Hz anti-plop pour enceinte JBL)
    const driveIn = ctx.createGain();
    fxShaper = ctx.createWaveShaper(); fxShaper.oversample = 'none';
    const dcBlock = ctx.createBiquadFilter(); dcBlock.type = 'highpass'; dcBlock.frequency.value = 22;
    fxCab = ctx.createBiquadFilter(); fxCab.type = 'lowpass'; fxCab.frequency.value = 4800;
    fxDriveTrim = ctx.createGain(); fxDriveTrim.gain.value = 0.50;
    driveIn.connect(fxShaper); fxShaper.connect(dcBlock); dcBlock.connect(fxCab); fxCab.connect(fxDriveTrim); fxDriveTrim.connect(masterComp);

    // Bus Réverbe / Écho stéréo 70s SANS boucle de feedback (graphe acyclique pur = zéro gel navigateur, zéro résonance en peigne)
    const revIn = ctx.createGain();
    const revHp = ctx.createBiquadFilter(); revHp.type = 'highpass'; revHp.frequency.value = 85;
    const revLp1 = ctx.createBiquadFilter(); revLp1.type = 'lowpass'; revLp1.frequency.value = 3800; revLp1.Q.value = 0.5;
    const revLp2 = ctx.createBiquadFilter(); revLp2.type = 'lowpass'; revLp2.frequency.value = 2100; revLp2.Q.value = 0.5;
    const d1 = ctx.createDelay(0.6); d1.delayTime.value = 0.160;
    const d2 = ctx.createDelay(0.6); d2.delayTime.value = 0.189;
    const d3 = ctx.createDelay(0.6); d3.delayTime.value = 0.349;
    const d4 = ctx.createDelay(0.6); d4.delayTime.value = 0.509;
    const rg1 = ctx.createGain(); rg1.gain.value = 0.62;
    const rg2 = ctx.createGain(); rg2.gain.value = 0.44;
    const rg3 = ctx.createGain(); rg3.gain.value = 0.22;
    const rg4 = ctx.createGain(); rg4.gain.value = 0.10;
    fxRevMaster = ctx.createGain(); fxRevMaster.gain.value = 0.25;
    revIn.connect(revHp); revHp.connect(revLp1); revLp1.connect(revLp2);
    revLp1.connect(d1); d1.connect(rg1);
    revLp1.connect(d2); d2.connect(rg2);
    revLp2.connect(d3); d3.connect(rg3);
    revLp2.connect(d4); d4.connect(rg4);
    if(ctx.createStereoPanner){
      const rPanL = ctx.createStereoPanner(); rPanL.pan.value = -0.75;
      const rPanR = ctx.createStereoPanner(); rPanR.pan.value =  0.75;
      rg1.connect(rPanL); rg3.connect(rPanL); rPanL.connect(fxRevMaster);
      rg2.connect(rPanR); rg4.connect(rPanR); rPanR.connect(fxRevMaster);
    } else {
      rg1.connect(fxRevMaster); rg2.connect(fxRevMaster); rg3.connect(fxRevMaster); rg4.connect(fxRevMaster);
    }
    fxRevMaster.connect(masterComp);

    // 3 tranches indépendantes (synth, tb, tr) avec routage Clean / Drive + Reverb Send (+ protection soft-clip sur synth)
    const synthGuard = ctx.createWaveShaper(); synthGuard.oversample = 'none';
    synthGuard.curve = makeOverloadCurve(12);
    mixBus = {};
    ['synth','tb','tr'].forEach(ch=>{
      const input = ctx.createGain();
      const duck = (ch === 'synth' || ch === 'tb') ? ctx.createGain() : null;
      if(duck) duck.gain.value = 1.0;
      const vol = ctx.createGain();
      const toClean = ctx.createGain();
      const toDrive = ctx.createGain();
      const toRev = ctx.createGain();
      if(ch === 'synth'){ input.connect(synthGuard); synthGuard.connect(duck); duck.connect(vol); }
      else if(ch === 'tb'){ input.connect(duck); duck.connect(vol); }
      else { input.connect(vol); }
      vol.connect(toClean); toClean.connect(masterComp);
      vol.connect(toDrive); toDrive.connect(driveIn);
      vol.connect(toRev);   toRev.connect(revIn);
      mixBus[ch] = {input, duck, vol, toClean, toDrive, toRev};
    });

    // Bus Chorus BBD stéréo persistant pour le Juno-106 (1 seul circuit MN3009 partagé -> zéro allocation par note !)
    const jIn = ctx.createGain();
    const chLfo = ctx.createOscillator(); chLfo.frequency.value = 0.51;
    const dlyL = ctx.createDelay(0.04); dlyL.delayTime.value = 0.0036;
    const dlyR = ctx.createDelay(0.04); dlyR.delayTime.value = 0.0036;
    const depL = ctx.createGain(); depL.gain.value = 0.0015;
    const depR = ctx.createGain(); depR.gain.value = -0.0015;
    const wetL = ctx.createGain(); wetL.gain.value = 0.50;
    const wetR = ctx.createGain(); wetR.gain.value = 0.50;
    chLfo.connect(depL); depL.connect(dlyL.delayTime);
    chLfo.connect(depR); depR.connect(dlyR.delayTime);
    jIn.connect(mixBus.synth.input);
    jIn.connect(dlyL); dlyL.connect(wetL);
    jIn.connect(dlyR); dlyR.connect(wetR);
    if(ctx.createStereoPanner){
      const panL = ctx.createStereoPanner(); panL.pan.value = -0.85;
      const panR = ctx.createStereoPanner(); panR.pan.value =  0.85;
      wetL.connect(panL); panL.connect(mixBus.synth.input);
      wetR.connect(panR); panR.connect(mixBus.synth.input);
    } else {
      wetL.connect(mixBus.synth.input); wetR.connect(mixBus.synth.input);
    }
    chLfo.start();
    junoChorus = { input: jIn, chLfo, dlyL, dlyR, depL, depR, wetL, wetR };
    // LFO global unique partagé entre toutes les voix polyphoniques du Juno-6/106 (PWM & vibrato en phase !)
    junoGlobalLfo = ctx.createOscillator(); junoGlobalLfo.type = 'sine'; junoGlobalLfo.frequency.value = juno.lfoRate; junoGlobalLfo.start();
    // Générateur de bruit blanc partagé (évite de recréer un AudioBufferSourceNode à chaque note Juno)
    sharedNoise = ctx.createBufferSource(); sharedNoise.buffer = noiseBuf; sharedNoise.loop = true; sharedNoise.start();
    applyJunoChorusLive();
    applyMixerAudio();
  }
  if(ctx.state === 'suspended') ctx.resume();
}
function audioCurve(pct){
  // Courbe logarithmique/exponentielle (potentiomètre audio) : 0% -> 0, 50% -> -15 dB, 100% -> 0 dB
  const x = Math.max(0, Math.min(100, pct)) / 100;
  return x * x * Math.sqrt(x);
}
let _lastDriveKey = '';
function applyMixerAudio(){
  if(!ctx || !mixBus) return;
  const drvActive = (mixer.driveMode !== 'off' && mixer.drive > 1);
  ['synth','tb','tr'].forEach(ch=>{
    const m = mixer[ch], b = mixBus[ch];
    const g = m.mute ? 0 : audioCurve(m.vol);
    smoothParam(b.vol.gain, g, 0.02);
    const useDrv = drvActive && m.drive;
    smoothParam(b.toDrive.gain, useDrv ? 0.85 : 0.0, 0.02);
    smoothParam(b.toClean.gain, useDrv ? 0.0 : 1.0, 0.02);
    smoothParam(b.toRev.gain, m.reverb ? 0.85 : 0.0, 0.02);
  });
  const dKey = mixer.driveMode + ':' + mixer.drive;
  if(dKey !== _lastDriveKey){
    _lastDriveKey = dKey;
    fxShaper.curve = makeDriveCurve(mixer.driveMode, mixer.drive);
  }
  smoothParam(fxCab.frequency, mixer.driveMode==='fuzz' ? 3400 : 5200, 0.02);
  const amt = mixer.drive / 100;
  let trim = 0.72;
  if(mixer.driveMode === 'crunch')     trim = 0.72 * (1.0 - 0.25 * amt);
  else if(mixer.driveMode === 'disto') trim = 0.65 * (0.88 - 0.30 * amt);
  else if(mixer.driveMode === 'fuzz')  trim = 0.58 * (0.78 - 0.30 * amt);
  smoothParam(fxDriveTrim.gain, trim, 0.02);
  smoothParam(fxRevMaster.gain, audioCurve(mixer.reverb) * 0.65, 0.02);
  // Master Bus Compressor + Makeup Gain
  if(masterComp && compMakeup){
    if(mixer.compOn){
      smoothParam(masterComp.threshold, mixer.compThresh, 0.02);
      smoothParam(masterComp.knee, mixer.compRatio >= 12 ? 4 : 14, 0.02);
      smoothParam(masterComp.ratio, Math.max(1, mixer.compRatio), 0.02);
      smoothParam(masterComp.attack, Math.max(0.001, mixer.compAtk / 1000), 0.02);
      smoothParam(masterComp.release, Math.max(0.03, mixer.compRel / 1000), 0.02);
      smoothParam(compMakeup.gain, Math.pow(10, mixer.compMakeup / 20), 0.02);
    } else {
      smoothParam(masterComp.threshold, 0, 0.02);
      smoothParam(masterComp.ratio, 1, 0.02);
      smoothParam(compMakeup.gain, 1.0, 0.02);
    }
  }
  // Si Sidechain désactivé pour une tranche, garantit le retour à gain = 1.0
  if(mixBus.synth && mixBus.synth.duck && (mixer.scDepth <= 0 || !mixer.scSynth)){
    smoothParam(mixBus.synth.duck.gain, 1.0, 0.02);
  }
  if(mixBus.tb && mixBus.tb.duck && (mixer.scDepth <= 0 || !mixer.scTb)){
    smoothParam(mixBus.tb.duck.gain, 1.0, 0.02);
  }
  smoothParam(masterGain.gain, audioCurve(mixer.master), 0.02);
}
// VU-mètre de réduction de gain (GR) léger : WebAudio OU télémétrie ESP32 (/api/state -> compGr + audioCpu)
let _scLedTimer = null, _espCompGr = 0, _espCompGrSmooth = 0, _espAudioCpu = -1, _espMeterBusy = false, _espMeterTick = 0, _lastGrRed = -1;
const _mxPaneEl = document.getElementById('mixer');
const _grFillEl = document.getElementById('grFill');
const _grValEl = document.getElementById('grVal');
const _grNeedleEl = document.getElementById('grNeedle');
function updateEspCpuBadge(cpu){
  const el = document.getElementById('mxEspCpu');
  if(!el || typeof cpu !== 'number' || !isFinite(cpu)) return;
  _espAudioCpu = cpu;
  el.style.display = 'inline-block';
  el.textContent = 'ESP DSP ' + cpu.toFixed(0) + '%';
  el.style.color = cpu >= 80 ? '#ff6f5c' : (cpu >= 60 ? '#f0c45a' : '#7de694');
}
setInterval(()=>{
  if(document.hidden || !_mxPaneEl || !_mxPaneEl.classList.contains('active') || !_grFillEl || !_grValEl) return;
  // Sondage léger (~4 Hz) de l'ESP32 uniquement en mode contrôle ESP32 et quand l'onglet Mixer est affiché
  if(canControlEsp() && !st.webAudio && (++_espMeterTick % 3 === 0) && !_espMeterBusy){
    _espMeterBusy = true;
    fetch('/api/state', {headers:espHeaders()}).then(r=>r.json()).then(d=>{
      if(typeof d.compGr === 'number') _espCompGr = Math.max(0, d.compGr);
      if(typeof d.audioCpu === 'number') updateEspCpuBadge(d.audioCpu);
    }).catch(()=>{}).then(()=>{ _espMeterBusy = false; });
  }
  let red = 0;
  if(ctx && masterComp && st.webAudio && mixer.compOn){
    red = Math.max(0, -(masterComp.reduction || 0));
  } else if(!st.webAudio && mixer.compOn && canControlEsp()){
    _espCompGrSmooth = _espCompGrSmooth * 0.55 + _espCompGr * 0.45;
    red = _espCompGrSmooth;
  }
  if(Math.abs(red - _lastGrRed) < 0.05 && !(red < 0.05 && _lastGrRed >= 0.05)) return;
  _lastGrRed = red;
  const norm = Math.min(1, red / 18);
  _grFillEl.style.transform = 'scaleX(' + norm.toFixed(3) + ')';
  _grValEl.textContent = (red >= 0.05 ? ('-' + red.toFixed(1)) : '0.0') + ' dB';
  if(_grNeedleEl){
    const ang = -42 + norm * 84;
    _grNeedleEl.setAttribute('transform', 'rotate(' + ang.toFixed(1) + ' 60 54)');
  }
}, 85);
function updateMasterFx(){ applyMixerAudio(); }
function toggleAudioRec(){
  const b = document.getElementById('btnRec');
  if(recMedia && recMedia.state === 'recording'){
    try{ recMedia.stop(); }catch(e){}
    if(recTimer){ clearInterval(recTimer); recTimer = null; }
    if(b){ b.classList.remove('rec'); b.textContent = '⏺ Rec'; }
    return;
  }
  if(!st.webAudio) toggleWebAudio();
  else ensureAudio();
  if(!recDest || typeof MediaRecorder === 'undefined'){
    alert('Enregistrement audio non supporté par ce navigateur.');
    return;
  }
  const cands = ['audio/webm;codecs=opus', 'audio/ogg;codecs=opus', 'audio/webm', 'audio/mp4'];
  recMime = '';
  for(let i=0;i<cands.length;i++){
    if(MediaRecorder.isTypeSupported && MediaRecorder.isTypeSupported(cands[i])){ recMime = cands[i]; break; }
  }
  recChunks = [];
  try{
    recMedia = recMime ? new MediaRecorder(recDest.stream, { mimeType: recMime }) : new MediaRecorder(recDest.stream);
  }catch(e){
    recMedia = new MediaRecorder(recDest.stream);
  }
  recMedia.ondataavailable = ev => { if(ev.data && ev.data.size > 0) recChunks.push(ev.data); };
  recMedia.onstop = () => {
    const mime = (recMedia && recMedia.mimeType) || recMime || 'audio/webm';
    const ext = mime.indexOf('ogg') >= 0 ? 'ogg' : (mime.indexOf('mp4') >= 0 ? 'm4a' : 'webm');
    const blob = new Blob(recChunks, { type: mime });
    recChunks = [];
    const nowD = new Date();
    const pad2 = n => (n < 10 ? '0' : '') + n;
    const stamp = nowD.getFullYear() + pad2(nowD.getMonth()+1) + pad2(nowD.getDate()) + '_' + pad2(nowD.getHours()) + pad2(nowD.getMinutes()) + pad2(nowD.getSeconds());
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url; a.download = 'stylophone_' + stamp + '.' + ext;
    document.body.appendChild(a); a.click(); document.body.removeChild(a);
    setTimeout(()=>{ try{ URL.revokeObjectURL(url); }catch(e){} }, 5000);
  };
  recMedia.start(200);
  recStartMs = Date.now();
  if(b){ b.classList.add('rec'); b.textContent = '⏹ 0:00'; }
  recTimer = setInterval(()=>{
    const sec = Math.floor((Date.now() - recStartMs) / 1000);
    const mm = Math.floor(sec / 60), ss = sec % 60;
    if(b) b.textContent = '⏹ ' + mm + ':' + (ss < 10 ? '0' : '') + ss;
  }, 250);
}
function syncWebAudioBtn(){
  const b = document.getElementById('btnWebAudio');
  if(!b) return;
  b.classList.toggle('on', st.webAudio);
  b.textContent = st.webAudio ? '🔊 Son navigateur : ON' : '🔇 Son navigateur : OFF';
}
function toggleWebAudio(fromAuto){
  st.webAudio = !st.webAudio;
  if(!fromAuto) _webAudioUserOff = !st.webAudio;
  syncWebAudioBtn();
  if(st.webAudio) ensureAudio();
  else { stopArpNow(true); stopNote(); stopAllJunoPoly(); silenceTb(); }
}
// Déverrouille proprement l'AudioContext au 1er geste utilisateur quand Son navigateur est ON par défaut (Mode Invité / Démo)
(function bindAudioGestureUnlock(){
  const unlock = ()=>{ if(st.webAudio) ensureAudio(); };
  window.addEventListener('pointerdown', unlock, { passive:true });
  window.addEventListener('keydown', unlock, { passive:true });
})();
function noteFreq(idx){
  // Touche 0 = A3 (220 Hz) à octave 0
  return 220 * Math.pow(2, (idx + st.octave*12) / 12);
}
// --- Courbes de saturation analogique 70s (Crunch / Disto / Fuzz, longueur impaire centrée à 0) ---
function makeDriveCurve(mode, amount){
  const n = 513, curve = new Float32Array(n);
  const amt = Math.max(0, Math.min(100, amount)) / 100;
  const crunchDc = Math.tanh(0.12 * amt);
  for(let i=0;i<n;i++){
    const x = (i*2)/(n-1) - 1;
    if(mode==='off' || amt<=0.01){
      curve[i] = x;
    } else if(mode==='crunch'){
      const k = 1 + amt * 7;
      curve[i] = (Math.tanh(x * k + 0.12 * amt) - crunchDc) * 0.92;
    } else if(mode==='disto'){
      const k = 4 + amt * 26;
      curve[i] = ((1 + k) * x) / (1 + k * Math.abs(x)) * 0.85;
    } else {
      const k = 10 + amt * 65;
      const y = Math.tanh(x * k);
      curve[i] = (y > 0 ? Math.pow(y, 0.55) : -Math.pow(-y, 0.7)) * 0.78;
    }
  }
  curve[(n-1)>>1] = 0;
  return curve;
}

function setOscShape(osc, wav){
  if(wav === 'pulse_n' && pulseWaveNarrow) osc.setPeriodicWave(pulseWaveNarrow);
  else if(wav === 'pulse' && pulseWave25) osc.setPeriodicWave(pulseWave25);
  else osc.type = (wav === 'pulse' || wav === 'pulse_n') ? 'square' : wav;
}
function playNote(idx, droneOnly, atTime){
  if(!st.webAudio) return;
  ensureAudio();
  const now = (typeof atTime === 'number' && atTime > ctx.currentTime) ? atTime : ctx.currentTime;
  const baseHz = noteFreq(idx);

  // Si déjà une note active dans le même moteur, glissando fluide (+ suivi clavier du filtre + Duophonie ARP + Auto-Glide/Retrig Pro-One !)
  if(voice && voice.engine === st.engine){
    const g = (st.engine === 'moog') ? (moog.glide / 1000)
      : (st.engine === 'odyssey' ? (arp.porta / 1000)
      : (st.engine === 'proone' ? (po.glide / 1000)
      : (st.engine === 'juno' ? (juno.porta / 1000) : 0.008)));
    const tau = Math.max(0.004, g/3);
    voice.noteIdx = idx;
    voice.baseHz = baseHz;
    if(st.engine === 'juno') junoLastHz = baseHz;
    if(st.engine === 'proone'){ poLastNoteIdx = idx; poLastHz = baseHz; }
    // Duophonie ARP Odyssey : si >=2 touches sur clavier AZERTY, VCO 1 = grave, VCO 2 = aiguë !
    const duoLoHz = (st.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.min(...heldKeys)) : baseHz;
    const duoHiHz = (st.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : baseHz;
    voice.oscs.forEach(({n, osc, range, detune, kbTrack})=>{
      if(kbTrack === false) return;
      const vn = (n === 11) ? 1 : n;
      const hz = (st.engine==='odyssey' && vn===2) ? duoHiHz : duoLoHz;
      const jBendOct = (st.engine==='juno') ? ((junoBend * (juno.bendDco || 0)) / 12) : 0;
      const f = (st.engine==='odyssey') ? arpVcoHz(vn, hz)
        : (st.engine==='proone') ? poOscHz(vn===2 ? 'B' : 'A', baseHz)
        : (hz * Math.pow(2, range + jBendOct));
      cancelFrom(osc.frequency, now);
      osc.frequency.setTargetAtTime(f, now, tau);
      if(st.engine!=='odyssey' && st.engine!=='proone') osc.detune.setValueAtTime(detune, now);
    });
    if(st.engine === 'proone'){
      const hA = poOscHz('A', baseHz), hB = poOscHz('B', baseHz);
      if(voice.syncBp){
        const sh = safeCut(Math.max(hB * 1.15, hA));
        smoothParam(voice.syncBp.frequency, sh, tau, now);
        if(voice.syncBp2) smoothParam(voice.syncBp2.frequency, safeCut(sh * 2), tau, now);
        if(voice.syncPeak) smoothParam(voice.syncPeak.frequency, sh, tau, now);
      }
      if(voice.aPwmDly) smoothParam(voice.aPwmDly.delayTime, poPwmDelaySec(po.sync ? hB : hA, po.aPw), tau, now);
      if(voice.bPwmDly) smoothParam(voice.bPwmDly.delayTime, poPwmDelaySec(hB, po.bPw), tau, now);
      if(voice.filters){
        const tc = safeCut(po.cut * Math.pow(baseHz / 220, po.kybd / 100));
        voice.baseCut = tc;
        if(!po.retrig && po.kybd > 0 && now >= (voice.fEnvEnd || 0)){
          const susCut = safeCut(tc + (po.envAmt / 100) * (po.fS / 100) * 7600);
          voice.filters.forEach(fl=>smoothParam(fl.frequency, susCut, tau, now));
        }
      }
      if(!droneOnly && (po.retrig || !voice.gateHeld) && voice.triggerGate){
        voice.triggerGate(now);
      }
    }
    if(st.engine === 'odyssey'){
      arpLastNoteIdx = idx;
      const h1 = arpVcoHz(1, duoLoHz), h2 = arpVcoHz(2, duoHiHz);
      if(voice.ring1) smoothParam(voice.ring1.frequency, h1, tau, now);
      if(voice.ring2) smoothParam(voice.ring2.frequency, h2, tau, now);
      const syncHz = safeCut(Math.max(h1 * 1.12, h2));
      if(voice.syncBp)   smoothParam(voice.syncBp.frequency, syncHz, tau, now);
      if(voice.syncBp2)  smoothParam(voice.syncBp2.frequency, safeCut(syncHz * 2), tau, now);
      if(voice.syncPeak) smoothParam(voice.syncPeak.frequency, syncHz, tau, now);
      updateArpLivePwm(1); updateArpLivePwm(2);
      if(arp.shTrig === 'kybd' && voice.stepSH) voice.stepSH();
      if(voice.filters && arp.vcfM0Src === 'kybd'){
        const tc = safeCut(arp.cut * Math.pow(duoLoHz/220, arp.kybd/100));
        voice.baseCut = tc;
        // Single-trigger legato : ne coupe jamais une enveloppe filtre en cours !
        if(arp.kybd > 0 && now >= (voice.fEnvEnd || 0)){
          const envOff = voice.gateHeld
            ? ((arp.vcfM2Src === 'adsr') ? (arp.vcfM2/100)*(arp.s/100)*7200 : (arp.vcfM2/100)*7200)
            : 0;
          voice.filters.forEach(fl=>smoothParam(fl.frequency, safeCut(tc + envOff), tau, now));
        }
      }
      // Si la voix tournait en drone sans touche appuyée, déclencher les enveloppes sur ce nouveau gate !
      if(!droneOnly && !voice.gateHeld && voice.triggerGate){
        voice.triggerGate(now);
      }
    }
    if(st.engine === 'juno' && voice.pwmDelay){
      const dcoFreq = baseHz * Math.pow(2, juno.range);
      const p = junoPwmCalc(dcoFreq);
      if(juno.pwmMode !== 'env' || now >= (voice.fEnvEnd || 0)){
        smoothParam(voice.pwmDelay.delayTime, (juno.pwmMode==='env') ? p.sus : p.base, tau, now);
      }
      if(voice.pwmMod) smoothParam(voice.pwmMod.gain, p.mod, tau, now);
    }
    if(st.engine === 'moog' && voice.filters){
      const tc = trackedCutoff(baseHz);
      voice.baseCut = tc;
      if(keyTrackAmount() > 0 && now >= (voice.fEnvEnd || 0)){
        const susCut = moogContourCut(tc, moog.contour, moog.fSustain/100);
        voice.filters.forEach(fl=>smoothParam(fl.frequency, susCut, tau, now));
      }
    } else if(st.engine === 'juno' && voice.filters){
      const tc = safeCut(juno.cutoff * Math.pow(baseHz/220, juno.kybd/100));
      voice.baseCut = tc;
      if(juno.kybd > 0 && now >= (voice.fEnvEnd || 0)){
        const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*tc*0.88);
        const susCut = safeCut((tc + envSpan*(juno.s/100)) * junoBendCutMult());
        voice.filters.forEach(fl=>smoothParam(fl.frequency, susCut, tau, now));
      }
    }
    return;
  }
  if(voice) stopNote(now);

  // --- MOTEUR 1 : STYLOPHONE CLASSIQUE (1 OSC + Vibrato + coloration mini-HP nasillard S-1) ---
  if(st.engine === 'stylo'){
    const osc = ctx.createOscillator();
    osc.type = STYLO_WAVES[st.wave] || 'sawtooth';
    osc.frequency.setValueAtTime(baseHz, now);

    const tone = ctx.createBiquadFilter();
    tone.type = 'lowpass'; tone.frequency.value = 2800; tone.Q.value = 1.4;
    const nasal = ctx.createBiquadFilter();
    nasal.type = 'peaking'; nasal.frequency.value = 1350; nasal.Q.value = 1.6; nasal.gain.value = 4.5;

    const vca = ctx.createGain();
    vca.gain.setValueAtTime(0.0, ctx.currentTime);
    vca.gain.setValueAtTime(0.0001, now);
    vca.gain.linearRampToValueAtTime(0.28, now + 0.006);

    const lfo = ctx.createOscillator(), lfoGain = ctx.createGain();
    lfo.frequency.value = 6.2;
    lfoGain.gain.value = (st.vibrato / 100) * 45;
    lfo.connect(lfoGain); lfoGain.connect(osc.detune); lfo.start(now);

    osc.connect(tone); tone.connect(nasal); nasal.connect(vca); vca.connect(mixBus.synth.input);

    osc.start(now);
    voice = { engine:'stylo', noteIdx:idx, baseHz, startAt:now, oscs:[{osc, range:0, detune:0, kbTrack:true}], lfo, lfoGain, extraStops:[], extraDisconnects:[tone, nasal], vca };
    return;
  }

  // --- MOTEUR 3 : ROLAND JUNO-106 (DCO PWM + Sub + HPF + VCF +/- + VCA ENV/GATE + Chorus + Portamento + Poly 1/2 & Unisson) ---
  if(st.engine === 'juno'){
    voice = createJunoVoice(idx, false, now);
    return;
  }

  // --- MOTEUR 4 : ARP ODYSSEY REV 3 (Mixer -> VCF Rev I/II/III -> HPF -> VCA, Ring Mod VCO1×VCO2, S/H + Lag, ADSR + AR, Duophonie) ---
  if(st.engine === 'odyssey'){
    const extraStops = [];
    const extraDisconnects = [];
    const mixSum = ctx.createGain(); extraDisconnects.push(mixSum);
    const duoLoHz = (arp.duo && heldKeys.length>=2) ? noteFreq(Math.min(...heldKeys)) : baseHz;
    const duoHiHz = (arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : baseHz;

    // 1. VCF 3 révisions : Rev I = 12 dB/oct mordant, Rev II = 24 dB gras (saturé), Rev III = 24 dB doux
    const f1 = ctx.createBiquadFilter(); f1.type = 'lowpass';
    const filters = [f1];
    let vcfOut = f1;
    if(arp.rev === 1){
      f1.Q.value = 0.71 + (arp.res/100) * 10.5;
      mixSum.connect(f1);
    } else {
      const f2 = ctx.createBiquadFilter(); f2.type = 'lowpass';
      f1.Q.value = 0.71 + (arp.res/100) * 2.1;
      f2.Q.value = 0.71 + (arp.res/100) * 7.5;
      if(arp.rev === 2){
        const rev2Sat = ctx.createWaveShaper(); rev2Sat.curve = makeOverloadCurve(32);
        mixSum.connect(rev2Sat); rev2Sat.connect(f1);
      } else {
        mixSum.connect(f1);
      }
      f1.connect(f2); filters.push(f2); vcfOut = f2;
    }

    // 2. HPF continu placé APRÈS le VCF -> Sommation parallèle [VCA Enveloppe × VCA Level] + [VCA Initial Gain (Drone)] -> VCA Drive OFF/ON
    const hpf = ctx.createBiquadFilter(); hpf.type = 'highpass'; hpf.frequency.value = arp.hpf; hpf.Q.value = 0.7;
    const vca = ctx.createGain(); vca.gain.setValueAtTime(0.0, ctx.currentTime);
    const vcaTrim = ctx.createGain(); vcaTrim.gain.value = Math.max(0, arp.vcaLvl / 100);
    const vcaInit = ctx.createGain(); vcaInit.gain.setValueAtTime((arp.vcaGain / 100) * 0.32, now);
    const vcaSum = ctx.createGain();
    const drvAmt = arpDriveAmt();
    const vcaDrivePre = ctx.createGain(); vcaDrivePre.gain.value = 1 + (drvAmt / 100) * 1.6;
    const vcaDriveShaper = ctx.createWaveShaper(); vcaDriveShaper.curve = makeOverloadCurve(drvAmt);
    const vcaDriveTrim = ctx.createGain(); vcaDriveTrim.gain.value = 1 - (drvAmt / 100) * 0.22;
    vcfOut.connect(hpf);
    hpf.connect(vca); vca.connect(vcaTrim); vcaTrim.connect(vcaSum);
    hpf.connect(vcaInit); vcaInit.connect(vcaSum);
    vcaSum.connect(vcaDrivePre);
    vcaDrivePre.connect(vcaDriveShaper); vcaDriveShaper.connect(vcaDriveTrim); vcaDriveTrim.connect(mixBus.synth.input);

    // 3 & 4. Enveloppes VCF / VCA + Support LFO REPEAT (ADSR & AR) et AUTO REPEAT
    arpLastNoteIdx = idx;
    const cut = safeCut(arp.cut * (arp.vcfM0Src==='kybd' ? Math.pow(duoLoHz/220, arp.kybd/100) : 1));
    filters.forEach(fl=>fl.frequency.setValueAtTime(cut, now));
    const effLfoHz = arpEffLfoInfo().hz;
    let lfo = null, lfoSqr = null, lfoSinOut = null, lfoSqrOut = null, onKillArp = null;
    if(arp.lfoKeySync){
      lfo = ctx.createOscillator(); lfo.type = 'sine'; lfo.frequency.value = effLfoHz; lfo.start(now);
      lfoSqr = ctx.createOscillator(); lfoSqr.type = 'square'; lfoSqr.frequency.value = effLfoHz; lfoSqr.start(now);
      extraStops.push(lfoSqr);
      lfoSinOut = lfo; lfoSqrOut = lfoSqr;
    } else {
      const fl = ensureArpFreeLfos();
      const tapSin = ctx.createGain(); tapSin.gain.value = 1;
      const tapSqr = ctx.createGain(); tapSqr.gain.value = 1;
      fl.sin.connect(tapSin); fl.sqr.connect(tapSqr);
      lfoSinOut = tapSin; lfoSqrOut = tapSqr;
      onKillArp = ()=>{
        try{ fl.sin.disconnect(tapSin); }catch(e){}
        try{ fl.sqr.disconnect(tapSqr); }catch(e){}
        try{ tapSin.disconnect(); }catch(e){}
        try{ tapSqr.disconnect(); }catch(e){}
      };
    }

    let adsrCv = null;
    if(ctx.createConstantSource){
      adsrCv = ctx.createConstantSource();
      adsrCv.offset.setValueAtTime(0, now);
      adsrCv.start(now); extraStops.push(adsrCv);
    }

    const triggerAdsr = (t, isRpt)=>{
      const aS = Math.max(0.002, arp.a/1000), dS = Math.max(0.01, arp.d/1000), rS = Math.max(0.015, arp.r/1000);
      const perS = 1 / Math.max(0.2, arpEffLfoInfo().hz);
      const gateS = Math.max(0.02, perS * 0.52);
      const tc = (voice && voice.engine==='odyssey' && voice.baseCut) ? voice.baseCut : cut;
      const fPk = safeCut(tc + (arp.vcfM2/100) * 7200);
      const fSu = safeCut(tc + (arp.vcfM2/100) * (arp.s/100) * 7200);
      if(adsrCv){
        adsrCv.offset.cancelScheduledValues(t);
        adsrCv.offset.setValueAtTime(0, t);
        adsrCv.offset.linearRampToValueAtTime(1.0, t + Math.min(aS, isRpt ? gateS*0.6 : aS));
        adsrCv.offset.linearRampToValueAtTime(arp.s/100, t + Math.min(aS+dS, isRpt ? gateS : aS+dS));
        if(isRpt) adsrCv.offset.setTargetAtTime(0, t + gateS, Math.min(rS, perS*0.35)/3);
      }
      if(arp.vcfM2Src === 'adsr'){
        filters.forEach(fl=>{
          fl.frequency.cancelScheduledValues(t);
          fl.frequency.setValueAtTime(tc, t);
          fl.frequency.linearRampToValueAtTime(fPk, t + Math.min(aS, isRpt ? gateS*0.6 : aS));
          fl.frequency.exponentialRampToValueAtTime(Math.max(55, fSu), t + Math.min(aS+dS, isRpt ? gateS : aS+dS));
          if(isRpt) fl.frequency.setTargetAtTime(Math.max(55, tc), t + gateS, Math.min(rS, perS*0.35)/3);
        });
      }
      if(arp.vcaEnv === 'adsr'){
        vca.gain.cancelScheduledValues(t);
        vca.gain.setValueAtTime(0.0001, t);
        vca.gain.linearRampToValueAtTime(0.36, t + Math.min(aS, isRpt ? gateS*0.6 : aS));
        vca.gain.linearRampToValueAtTime(Math.max(0.0001, 0.36*(arp.s/100)), t + Math.min(aS+dS, isRpt ? gateS : aS+dS));
        if(isRpt) vca.gain.setTargetAtTime(0.0, t + gateS, Math.min(rS, perS*0.35)/3);
      }
    };
    const triggerAr = (t, isRpt)=>{
      const aS = Math.max(0.002, arp.arA/1000), rS = Math.max(0.015, arp.arR/1000);
      const perS = 1 / Math.max(0.2, arpEffLfoInfo().hz);
      const gateS = Math.max(0.02, perS * 0.5);
      const tc = (voice && voice.engine==='odyssey' && voice.baseCut) ? voice.baseCut : cut;
      const fPk = safeCut(tc + (arp.vcfM2/100) * 7200);
      if(arp.vcfM2Src === 'ar'){
        filters.forEach(fl=>{
          fl.frequency.cancelScheduledValues(t);
          fl.frequency.setValueAtTime(tc, t);
          fl.frequency.linearRampToValueAtTime(fPk, t + Math.min(aS, isRpt ? gateS : aS));
          if(isRpt) fl.frequency.setTargetAtTime(Math.max(55, tc), t + gateS, Math.min(rS, perS*0.38)/3);
        });
      }
      if(arp.vcaEnv === 'ar'){
        vca.gain.cancelScheduledValues(t);
        vca.gain.setValueAtTime(0.0001, t);
        vca.gain.linearRampToValueAtTime(0.36, t + Math.min(aS, isRpt ? gateS : aS));
        if(isRpt) vca.gain.setTargetAtTime(0.0, t + gateS, Math.min(rS, perS*0.38)/3);
      }
    };
    const triggerGate = (t)=>{
      if(voice && voice.engine==='odyssey'){
        voice.gateHeld = true;
        voice.fEnvEnd = t + ((arp.vcfM2Src==='adsr'?(arp.a+arp.d):arp.arA)/1000);
      }
      triggerAdsr(t, arp.adsrTrig === 'lfo');
      triggerAr(t, arp.arTrig === 'lfo');
    };
    const releaseEnvs = (atT)=>{
      if(!ctx) return;
      const t = (typeof atT === 'number' && atT > ctx.currentTime) ? atT : ctx.currentTime;
      if(voice && voice.engine==='odyssey') voice.gateHeld = false;
      const tc = (voice && voice.engine==='odyssey' && voice.baseCut) ? voice.baseCut : cut;
      const fRel = Math.max(0.035, (arp.vcfM2Src==='adsr' ? arp.r : arp.arR)/1000);
      const vRel = Math.max(0.035, (arp.vcaEnv==='ar' ? arp.arR : arp.r)/1000);
      if(!(arpAutoRepeatActive() && (arp.vcfM2Src==='adsr' ? arp.adsrTrig==='lfo' : arp.arTrig==='lfo'))){
        filters.forEach(fl=>{ cancelFrom(fl.frequency, t); fl.frequency.setTargetAtTime(Math.max(55, tc), t, fRel/3); });
      }
      if(!(arpAutoRepeatActive() && (arp.vcaEnv==='ar' ? arp.arTrig==='lfo' : arp.adsrTrig==='lfo'))){
        cancelFrom(vca.gain, t); vca.gain.setTargetAtTime(0.0, t, vRel/4);
      }
      if(adsrCv && !(arpAutoRepeatActive() && arp.adsrTrig==='lfo')){
        cancelFrom(adsrCv.offset, t); adsrCv.offset.setTargetAtTime(0.0, t, Math.max(0.035, arp.r/1000)/3);
      }
    };

    if(!droneOnly){
      triggerAdsr(now, arp.adsrTrig === 'lfo');
      triggerAr(now, arp.arTrig === 'lfo');
    }

    let egTimer = null;
    const syncEgTimer = ()=>{
      if(egTimer){ clearInterval(egTimer); egTimer = null; }
      if(voice && voice.engine==='odyssey') voice.egTimer = null;
      if(arp.adsrTrig === 'lfo' || arp.arTrig === 'lfo'){
        const ms = Math.max(45, Math.round(1000 / Math.max(0.2, arpEffLfoInfo().hz)));
        egTimer = setInterval(()=>{
          if(!ctx || !voice || voice.engine!=='odyssey') return;
          if(!voice.gateHeld && arp.repeatMode !== 'auto') return;
          const t = ctx.currentTime;
          if(arp.adsrTrig === 'lfo') triggerAdsr(t, true);
          if(arp.arTrig === 'lfo') triggerAr(t, true);
        }, ms);
        if(voice && voice.engine==='odyssey') voice.egTimer = egTimer;
      }
    };
    syncEgTimer();

    const hz1 = arpVcoHz(1, duoLoHz);
    const hz2 = arpVcoHz(2, duoHiHz);
    let shNode = null, shTimer = null, shPink = 0;
    const shStartTime = now;
    const stepSH = ()=>{
      if(!shNode || !ctx) return;
      const curBase = (voice && voice.engine==='odyssey' && voice.baseHz) ? voice.baseHz : duoLoHz;
      const curH1 = arpVcoHz(1, curBase);
      const curH2 = arpVcoHz(2, curBase);
      const elapsed = Math.max(0, ctx.currentTime - shStartTime);
      const p1 = (elapsed * curH1) % 1;
      const p2 = (elapsed * curH2) % 1;
      const s1 = (arp.sh1 / 100) * (arp.sh1Src === 'vco1_sqr' ? (p1 < 0.5 ? 1 : -1) : (p1 * 2 - 1));
      const rnd = Math.random() * 2 - 1;
      shPink = shPink * 0.62 + rnd * 0.55;
      const nVal = (arp.noiseType === 'pink') ? Math.max(-1, Math.min(1, shPink * 1.4)) : rnd;
      const s2 = (arp.sh2 / 100) * (arp.sh2Src === 'vco2_sqr' ? (p2 < 0.5 ? 1 : -1) : nVal);
      const val = Math.max(-1, Math.min(1, s1 + s2));
      const tau = Math.max(0.003, (arp.lag / 1000) / 3);
      const tNow = ctx.currentTime;
      shNode.offset.cancelScheduledValues(tNow);
      shNode.offset.setTargetAtTime(val, tNow, tau);
    };
    const syncShTimer = ()=>{
      if(shTimer){ clearInterval(shTimer); shTimer = null; }
      if(voice && voice.engine==='odyssey') voice.shTimer = null;
      if(arp.shTrig === 'lfo' && shNode){
        shTimer = setInterval(stepSH, Math.max(40, Math.round(1000 / Math.max(0.2, arpEffLfoInfo().hz))));
        if(voice && voice.engine==='odyssey') voice.shTimer = shTimer;
      }
    };
    if(ctx.createConstantSource){
      shNode = ctx.createConstantSource(); shNode.offset.value = 0; shNode.start(now); extraStops.push(shNode);
      stepSH();
      syncShTimer();
    }

    // VCF Mod 1 (LFO ou S/H) en cents sur .detune (exponentiel V/Oct -> jamais négatif !)
    const m1Src = (arp.vcfM1Src === 'sh' && shNode) ? shNode : lfoSinOut;
    const vcfM1Gain = ctx.createGain();
    vcfM1Gain.gain.value = safeVcfModCents(arp.vcfM1, cut);
    m1Src.connect(vcfM1Gain); filters.forEach(fl=>vcfM1Gain.connect(fl.detune));

    // 6. VCO-1 & VCO-2 authentiques (Coarse/Fine, AUDIO/LF KYBD, 2×FM, vrai PWM continu, Sync, S/H Mixer Cross-FM, Ring Mod)
    const sumMix = (arp.m1 + arp.m2 + arp.mAux) / 100;
    const norm = 0.68 / Math.max(0.85, Math.sqrt(sumMix));
    const oscs = [];
    const buildArpVco = (n, hz, wav, pwPct, pwmPct, pwmSrc, kbTrk, fm1SrcNode, fm1Depth, fm2SrcNode, fm2Depth) => {
      const outBus = ctx.createGain();
      const oA = ctx.createOscillator(); oA.type = 'sawtooth'; oA.frequency.value = hz;
      const gFm1 = ctx.createGain(); gFm1.gain.value = fm1Depth;
      const gFm2 = ctx.createGain(); gFm2.gain.value = fm2Depth;
      if(fm1SrcNode) fm1SrcNode.connect(gFm1);
      if(fm2SrcNode) fm2SrcNode.connect(gFm2);
      gFm1.connect(oA.detune); gFm2.connect(oA.detune);
      oscs.push({n, osc:oA, range:0, detune:0, kbTrack:kbTrk});
      let pwmDly = null, pwmMod = null;
      if(wav === 'pulse'){
        // Vrai PWM continu : sawA (+) + sawB inversée (-) retardée de duty / hz + coupe-DC 22 Hz
        const oB = ctx.createOscillator(); oB.type = 'sawtooth'; oB.frequency.value = hz;
        gFm1.connect(oB.detune); gFm2.connect(oB.detune);
        const inv = ctx.createGain(); inv.gain.value = -1;
        pwmDly = ctx.createDelay(0.06);
        const pp = arpPwmParams(hz, pwPct, pwmPct);
        pwmDly.delayTime.value = pp.delay;
        pwmMod = ctx.createGain(); pwmMod.gain.value = pp.mod;
        const pSrc = (pwmSrc === 'adsr' && adsrCv) ? adsrCv : lfoSinOut;
        pSrc.connect(pwmMod); pwmMod.connect(pwmDly.delayTime);
        const dc = ctx.createBiquadFilter(); dc.type = 'highpass'; dc.frequency.value = 22;
        oA.connect(dc); oB.connect(inv); inv.connect(pwmDly); pwmDly.connect(dc);
        dc.connect(outBus);
        oA.start(now); oB.start(now);
        oscs.push({n, osc:oB, range:0, detune:0, kbTrack:kbTrk});
      } else {
        oA.connect(outBus); oA.start(now);
      }
      return { oA, outBus, gFm1, gFm2, pwmDly, pwmMod };
    };

    const v1Fm1Node = (arp.v1Fm1Src === 'lfo_sqr') ? lfoSqrOut : lfoSinOut;
    const v1Fm2Node = (arp.v1Fm2Src === 'adsr' && adsrCv) ? adsrCv : (shNode || lfoSinOut);
    const v1 = buildArpVco(1, hz1, arp.v1Wav, arp.v1Pw, arp.v1Pwm, arp.v1PwmSrc, arp.v1Kybd,
      v1Fm1Node, (arp.v1Fm1/100)*120,
      v1Fm2Node, (arp.v1Fm2/100)*(arp.v1Fm2Src==='sh' ? 750 : 1200));
    const g1 = ctx.createGain(); g1.gain.value = (arp.m1/100) * norm;
    v1.outBus.connect(g1); g1.connect(mixSum);

    // Bus audio S/H MIXER réel (alloué uniquement si IN1 ou IN2 > 0 -> allège fortement le graphe quand muté)
    let sh1Gain = null, sh2Gain = null, vcfM0Gain = null, v2Fm1Node = lfoSinOut;
    if((arp.v2Fm1Src === 'sh_mix' || arp.vcfM0Src === 'sh_mix') && (arp.sh1 > 0 || arp.sh2 > 0)){
      const shMixBus = ctx.createGain(); extraDisconnects.push(shMixBus);
      sh1Gain = ctx.createGain(); sh1Gain.gain.value = arp.sh1 / 100; extraDisconnects.push(sh1Gain);
      if(arp.sh1Src === 'vco1_sqr'){
        const s1o = ctx.createOscillator(); s1o.type = 'square'; s1o.frequency.value = hz1; s1o.start(now);
        s1o.connect(sh1Gain); extraStops.push(s1o); oscs.push({n:1, osc:s1o, range:0, detune:0, kbTrack:arp.v1Kybd});
      } else {
        v1.oA.connect(sh1Gain);
      }
      sh1Gain.connect(shMixBus);
      sh2Gain = ctx.createGain(); sh2Gain.gain.value = arp.sh2 / 100; extraDisconnects.push(sh2Gain);
      if(arp.sh2Src === 'vco2_sqr'){
        const s2o = ctx.createOscillator(); s2o.type = 'square'; s2o.frequency.value = hz2; s2o.start(now);
        s2o.connect(sh2Gain); extraStops.push(s2o); oscs.push({n:2, osc:s2o, range:0, detune:0, kbTrack:true});
      } else {
        const sn = ctx.createBufferSource(); sn.buffer = (arp.noiseType==='pink') ? pinkBuf : noiseBuf; sn.loop = true; sn.start(now);
        sn.connect(sh2Gain); extraStops.push(sn);
      }
      sh2Gain.connect(shMixBus);
      if(arp.v2Fm1Src === 'sh_mix') v2Fm1Node = shMixBus;
      if(arp.vcfM0Src === 'sh_mix'){
        vcfM0Gain = ctx.createGain(); vcfM0Gain.gain.value = (arp.kybd / 100) * 2200;
        shMixBus.connect(vcfM0Gain); extraDisconnects.push(vcfM0Gain);
        filters.forEach(fl=>vcfM0Gain.connect(fl.detune));
      }
    }

    const v2Fm2Node = (arp.v2Fm2Src === 'adsr' && adsrCv) ? adsrCv : (shNode || lfoSinOut);
    // VCO-2 + Hard Sync : alloué uniquement si VCO-2 > 0% dans le mixer (sinon recréé en live dès qu'on monte le fader)
    let v2 = null, syncBp = null, syncBp2 = null, syncPeak = null, syncFormantGain = null, g2 = null;
    if(arp.m2 > 0){
      g2 = ctx.createGain(); g2.gain.value = (arp.m2/100) * norm; extraDisconnects.push(g2);
      if(arp.sync){
        v2 = buildArpVco(11, hz1, arp.v2Wav, arp.v2Pw, arp.v2Pwm, arp.v2PwmSrc, arp.v1Kybd,
          v1Fm1Node, (arp.v1Fm1/100)*120,
          v1Fm2Node, (arp.v1Fm2/100)*(arp.v1Fm2Src==='sh' ? 750 : 1200));
        const syncHz = safeCut(Math.max(hz1 * 1.12, hz2));
        const syncPre = ctx.createBiquadFilter(); syncPre.type = 'highshelf'; syncPre.frequency.value = 650; syncPre.gain.value = 11;
        syncBp = ctx.createBiquadFilter(); syncBp.type = 'bandpass'; syncBp.frequency.value = syncHz; syncBp.Q.value = 9.5;
        syncBp2 = ctx.createBiquadFilter(); syncBp2.type = 'bandpass'; syncBp2.frequency.value = safeCut(syncHz * 2); syncBp2.Q.value = 6.0;
        syncPeak = ctx.createBiquadFilter(); syncPeak.type = 'peaking'; syncPeak.frequency.value = syncHz; syncPeak.Q.value = 3.5; syncPeak.gain.value = 9.0;
        syncFormantGain = ctx.createGain();
        syncFormantGain.gain.value = (arp.v2Fm2/100) * (arp.v2Fm2Src==='sh' ? 1600 : 3400);
        v2Fm2Node.connect(syncFormantGain);
        syncFormantGain.connect(syncBp.detune); syncFormantGain.connect(syncBp2.detune); syncFormantGain.connect(syncPeak.detune);
        if(arp.v2Fm1 > 0){
          const syncLfoG = ctx.createGain(); syncLfoG.gain.value = (arp.v2Fm1/100) * 500;
          v2Fm1Node.connect(syncLfoG); syncLfoG.connect(syncBp.detune); syncLfoG.connect(syncBp2.detune); syncLfoG.connect(syncPeak.detune);
          extraDisconnects.push(syncLfoG);
        }
        const syncBody = ctx.createGain(); syncBody.gain.value = 0.14;
        const syncEdge = ctx.createGain(); syncEdge.gain.value = 2.6;
        const syncEdge2 = ctx.createGain(); syncEdge2.gain.value = 1.15;
        const syncShp  = ctx.createWaveShaper(); syncShp.curve = makeOverloadCurve(24);
        v2.outBus.connect(syncPre);
        v2.outBus.connect(syncBody); syncBody.connect(syncPeak);
        syncPre.connect(syncBp);     syncBp.connect(syncEdge);   syncEdge.connect(syncPeak);
        syncPre.connect(syncBp2);    syncBp2.connect(syncEdge2); syncEdge2.connect(syncPeak);
        syncPeak.connect(syncShp);   syncShp.connect(g2);
        extraDisconnects.push(syncPre, syncFormantGain, syncBody, syncEdge, syncEdge2, syncShp);
      } else {
        v2 = buildArpVco(2, hz2, arp.v2Wav, arp.v2Pw, arp.v2Pwm, arp.v2PwmSrc, true,
          v2Fm1Node, (arp.v2Fm1/100)*(arp.v2Fm1Src==='sh_mix' ? 900 : 120),
          v2Fm2Node, (arp.v2Fm2/100)*(arp.v2Fm2Src==='sh' ? 900 : 1200));
        v2.outBus.connect(g2);
      }
      g2.connect(mixSum);
      extraDisconnects.push(v2.outBus, v2.gFm1, v2.gFm2);
      if(v2.pwmDly) extraDisconnects.push(v2.pwmDly, v2.pwmMod);
    }

    // Auxiliaire : Ring Mod ou Noise alloué uniquement si fader Aux > 0%
    let ring1 = null, ring2 = null, auxGain = null;
    if(arp.mAux > 0){
      if(arp.auxSrc === 'ring'){
        ring1 = ctx.createOscillator(); ring1.type='square'; ring1.frequency.value = hz1;
        ring2 = ctx.createOscillator(); ring2.type='square'; ring2.frequency.value = hz2;
        const rmMult = ctx.createGain(); rmMult.gain.value = 0;
        auxGain = ctx.createGain(); auxGain.gain.value = (arp.mAux/100) * norm * 0.85;
        ring1.connect(rmMult); ring2.connect(rmMult.gain);
        rmMult.connect(auxGain); auxGain.connect(mixSum);
        ring1.start(now); ring2.start(now); extraStops.push(ring1, ring2);
        extraDisconnects.push(rmMult, auxGain);
      } else {
        const nSrc = ctx.createBufferSource(); nSrc.buffer = (arp.noiseType==='pink') ? pinkBuf : noiseBuf; nSrc.loop = true;
        auxGain = ctx.createGain(); auxGain.gain.value = (arp.mAux/100) * 0.55 * norm;
        nSrc.connect(auxGain); auxGain.connect(mixSum); nSrc.start(now); extraStops.push(nSrc);
        extraDisconnects.push(auxGain);
      }
    }
    extraDisconnects.push(g1, v1.outBus, v1.gFm1, v1.gFm2, vcfM1Gain, vcaSum, vcaDriveTrim);
    if(v1.pwmDly) extraDisconnects.push(v1.pwmDly, v1.pwmMod);

    voice = { engine:'odyssey', noteIdx:idx, baseHz:duoLoHz, startAt:now, gateHeld:!droneOnly, fEnvEnd:now+((arp.vcfM2Src==='adsr'?(arp.a+arp.d):arp.arA)/1000), oscs, g1, g2, auxGain, sh1Gain, sh2Gain, vcfM0Gain, syncBp, syncBp2, syncPeak, syncFormantGain, v1Fm1Gain:v1.gFm1, v1Fm2Gain:v1.gFm2, v2Fm1Gain:v2?v2.gFm1:null, v2Fm2Gain:v2?v2.gFm2:null, v1PwmDly:v1.pwmDly, v1PwmMod:v1.pwmMod, v2PwmDly:v2?v2.pwmDly:null, v2PwmMod:v2?v2.pwmMod:null, vcfM1Gain, ring1, ring2, filters, hpf, baseCut:cut, lfo, lfoSqr, shTimer, stepSH, syncShTimer, egTimer, syncEgTimer, triggerGate, releaseEnvs, extraStops, extraDisconnects, onKill:onKillArp, vca, vcaInit, vcaTrim, vcaDrivePre, vcaDriveShaper, vcaDriveTrim };
    return;
  }

  // --- MOTEUR 5 : SEQUENTIAL CIRCUITS PRO-ONE (CEM3340 Osc A/B + Hard Sync + Matrice 2 Bus DIRECT/WHEEL + Poly-Mod + CEM3320 24 dB) ---
  if(st.engine === 'proone'){
    poLastNoteIdx = idx;
    const useStartGlide = (!po.autoGlide && po.glide > 4 && poLastHz > 0);
    const startBaseHz = useStartGlide ? poLastHz : baseHz;
    const startTau = Math.max(0.006, (po.glide / 1000) / 3);
    poLastHz = baseHz;
    const hA = poOscHz('A', baseHz), hB = poOscHz('B', baseHz);
    const sA = poOscHz('A', startBaseHz), sB = poOscHz('B', startBaseHz);

    const extraStops = [], extraDisconnects = [], oscs = [], lfoOscs = [];
    const mixSum = ctx.createGain();
    // Légère chaleur analogique pré-CEM3320
    const preDrive = ctx.createWaveShaper(); preDrive.curve = makeOverloadCurve(16);
    const f1 = ctx.createBiquadFilter(); f1.type = 'lowpass';
    const f2 = ctx.createBiquadFilter(); f2.type = 'lowpass';
    const r = po.res / 100;
    f1.Q.value = 0.72 + r * 3.0;
    f2.Q.value = 0.72 + r * 10.5;
    const filters = [f1, f2];
    const cut = safeCut(po.cut * Math.pow(baseHz / 220, po.kybd / 100));

    const vca = ctx.createGain();
    const vcaVol = ctx.createGain(); vcaVol.gain.value = 0.36 * (po.vol / 100);
    mixSum.connect(preDrive); preDrive.connect(f1); f1.connect(f2); f2.connect(vca); vca.connect(vcaVol);
    vcaVol.connect(mixBus.synth.input);
    extraDisconnects.push(mixSum, preDrive, f1, f2, vcaVol);

    // 1. Sources de la matrice : Filter Env CV, Osc B (Poly-Mod audio/LFO), LFO cumulable (Saw/Tri/Sqr)
    const dirBus = ctx.createGain(); dirBus.gain.value = 1.0;
    const whBusIn = ctx.createGain(); whBusIn.gain.value = 1.0;
    const whBusGain = ctx.createGain(); whBusGain.gain.value = po.modWh / 100;
    whBusIn.connect(whBusGain);
    extraDisconnects.push(dirBus, whBusIn, whBusGain);

    let filEnvCv = null;
    if(ctx.createConstantSource){
      filEnvCv = ctx.createConstantSource(); filEnvCv.offset.value = 0; filEnvCv.start(now);
      extraStops.push(filEnvCv);
    }
    const gFilSrc = ctx.createGain(); gFilSrc.gain.value = po.mFilAmt / 100;
    if(filEnvCv){
      filEnvCv.connect(gFilSrc);
      gFilSrc.connect(po.mFilWh ? whBusIn : dirBus);
    }
    extraDisconnects.push(gFilSrc);

    const lfoMix = ctx.createGain();
    const lfoCnt = (po.lfoSaw ? 1 : 0) + (po.lfoTri ? 1 : 0) + (po.lfoSqr ? 1 : 0);
    const lfoNorm = lfoCnt > 0 ? (1 / Math.sqrt(lfoCnt)) : 0;
    [['lfoSaw','sawtooth'],['lfoTri','triangle'],['lfoSqr','square']].forEach(([flag, typ])=>{
      if(!po[flag]) return;
      const lo = ctx.createOscillator(); lo.type = typ; lo.frequency.value = po.lfoRate;
      const lg = ctx.createGain(); lg.gain.value = lfoNorm;
      lo.connect(lg); lg.connect(lfoMix); lo.start(now);
      extraStops.push(lo); extraDisconnects.push(lg); lfoOscs.push(lo);
    });
    const gLfoSrc = ctx.createGain(); gLfoSrc.gain.value = po.mLfoAmt / 100;
    lfoMix.connect(gLfoSrc);
    gLfoSrc.connect(po.mLfoWh ? whBusIn : dirBus);
    extraDisconnects.push(lfoMix, gLfoSrc);

    const busFor = dst => (dst === 1 ? dirBus : (dst === 2 ? whBusGain : null));

    // 2. Oscillateur B (CEM3340 : Saw + Tri + Pulse cumulables, LO FREQ, KYBD OFF, sortie Poly-Mod)
    const oscBOut = ctx.createGain();
    const bWaves = (po.bSaw ? 1 : 0) + (po.bTri ? 1 : 0) + (po.bPulse ? 1 : 0);
    const bNorm = bWaves > 0 ? (1 / Math.sqrt(bWaves)) : 0;
    const bPitchBus = busFor(po.dBFreq);
    let bPitchMod = null;
    if(bPitchBus){
      bPitchMod = ctx.createGain(); bPitchMod.gain.value = 1200;
      bPitchBus.connect(bPitchMod); extraDisconnects.push(bPitchMod);
    }
    const wireOscB = (typ) => {
      const o = ctx.createOscillator(); o.type = typ;
      o.frequency.setValueAtTime(sB, now);
      if(useStartGlide && !po.bLoFreq && po.bKybd) o.frequency.setTargetAtTime(hB, now, startTau);
      if(bPitchMod) bPitchMod.connect(o.detune);
      oscs.push({n:2, osc:o, range:0, detune:0, kbTrack:(!po.bLoFreq && po.bKybd)});
      return o;
    };
    if(po.bSaw){
      const o = wireOscB('sawtooth'); const g = ctx.createGain(); g.gain.value = bNorm;
      o.connect(g); g.connect(oscBOut); o.start(now); extraDisconnects.push(g);
    }
    if(po.bTri){
      const o = wireOscB('triangle'); const g = ctx.createGain(); g.gain.value = bNorm * 1.1;
      o.connect(g); g.connect(oscBOut); o.start(now); extraDisconnects.push(g);
    }
    let bPwmDly = null;
    if(po.bPulse){
      const o1 = wireOscB('sawtooth'), o2 = wireOscB('sawtooth');
      const inv = ctx.createGain(); inv.gain.value = -1;
      bPwmDly = ctx.createDelay(0.06); bPwmDly.delayTime.value = poPwmDelaySec(hB, po.bPw);
      const bPwBus = busFor(po.dBPw);
      if(bPwBus){
        const gPw = ctx.createGain(); gPw.gain.value = Math.min(0.018, 0.35 / Math.max(25, hB));
        bPwBus.connect(gPw); gPw.connect(bPwmDly.delayTime); extraDisconnects.push(gPw);
      }
      const dc = ctx.createBiquadFilter(); dc.type = 'highpass'; dc.frequency.value = 22;
      const g = ctx.createGain(); g.gain.value = bNorm * 0.42; // o1 - o2_delayed vaut ±2.0 -> ×0.42 = même niveau perçu que Saw (±1.0)
      o1.connect(dc); o2.connect(inv); inv.connect(bPwmDly); bPwmDly.connect(dc);
      dc.connect(g); g.connect(oscBOut); o1.start(now); o2.start(now);
      extraDisconnects.push(inv, bPwmDly, dc, g);
    }
    // Sortie Poly-Mod de Osc B -> Matrice (même si Osc B est à 0 dans le Mixer !)
    // Si Osc B est en audio-rate vers Osc A Freq, on utilise de la vraie FM linéaire sur .frequency (cristallin, 0 dérive de pitch !)
    const useAudioLinFm = (!po.bLoFreq && !po.sync && po.dAFreq === (po.mOscBWh ? 2 : 1));
    const gOscBSrc = ctx.createGain(); gOscBSrc.gain.value = po.mOscBAmt / 100;
    let gOscBLinFm = null;
    if(useAudioLinFm){
      gOscBLinFm = ctx.createGain();
      gOscBLinFm.gain.value = hA * 2.2 * (po.mOscBAmt / 100) * (po.mOscBWh ? po.modWh / 100 : 1);
      oscBOut.connect(gOscBLinFm);
      extraDisconnects.push(gOscBLinFm);
    } else {
      oscBOut.connect(gOscBSrc);
      gOscBSrc.connect(po.mOscBWh ? whBusIn : dirBus);
    }
    // Si Osc B module aussi le Filtre en audio-rate, on route quand même sur le bus dédié si besoin
    if(useAudioLinFm && po.dFilt === (po.mOscBWh ? 2 : 1)){
      const gFiltFm = ctx.createGain(); gFiltFm.gain.value = (po.mOscBAmt / 100) * 1800 * (po.mOscBWh ? po.modWh / 100 : 1);
      oscBOut.connect(gFiltFm); f1.detune && gFiltFm.connect(f1.detune); f2.detune && gFiltFm.connect(f2.detune);
      extraDisconnects.push(gFiltFm);
    }
    extraDisconnects.push(oscBOut, gOscBSrc);

    // 3. Oscillateur A (CEM3340 : Saw + Pulse cumulables + Hard Sync verrouillé sur Osc B)
    const oscAOut = ctx.createGain();
    const aWaves = (po.aSaw ? 1 : 0) + (po.aPulse ? 1 : 0);
    const aNorm = aWaves > 0 ? (1 / Math.sqrt(aWaves)) : 0;
    const aPitchBus = busFor(po.dAFreq);
    let aPitchMod = null;
    if(aPitchBus && !po.sync){
      aPitchMod = ctx.createGain(); aPitchMod.gain.value = 1400;
      aPitchBus.connect(aPitchMod); extraDisconnects.push(aPitchMod);
    }
    const baseA = po.sync ? hB : hA;
    const startA = po.sync ? sB : sA;
    const wireOscA = (typ) => {
      const o = ctx.createOscillator(); o.type = typ;
      o.frequency.setValueAtTime(startA, now);
      if(useStartGlide) o.frequency.setTargetAtTime(baseA, now, startTau);
      if(aPitchMod) aPitchMod.connect(o.detune);
      if(gOscBLinFm) gOscBLinFm.connect(o.frequency);
      oscs.push({n:po.sync ? 11 : 1, osc:o, range:0, detune:0, kbTrack:true});
      return o;
    };
    if(po.aSaw){
      const o = wireOscA('sawtooth'); const g = ctx.createGain(); g.gain.value = aNorm;
      o.connect(g); g.connect(oscAOut); o.start(now); extraDisconnects.push(g);
    }
    let aPwmDly = null;
    if(po.aPulse){
      const o1 = wireOscA('sawtooth'), o2 = wireOscA('sawtooth');
      const inv = ctx.createGain(); inv.gain.value = -1;
      aPwmDly = ctx.createDelay(0.06); aPwmDly.delayTime.value = poPwmDelaySec(baseA, po.aPw);
      const aPwBus = busFor(po.dAPw);
      if(aPwBus){
        const gPw = ctx.createGain(); gPw.gain.value = Math.min(0.018, 0.35 / Math.max(25, baseA));
        aPwBus.connect(gPw); gPw.connect(aPwmDly.delayTime); extraDisconnects.push(gPw);
      }
      const dc = ctx.createBiquadFilter(); dc.type = 'highpass'; dc.frequency.value = 22;
      const g = ctx.createGain(); g.gain.value = aNorm * 0.42; // o1 - o2_delayed vaut ±2.0 -> ×0.42 = même niveau perçu que Saw (±1.0)
      o1.connect(dc); o2.connect(inv); inv.connect(aPwmDly); aPwmDly.connect(dc);
      dc.connect(g); g.connect(oscAOut); o1.start(now); o2.start(now);
      extraDisconnects.push(inv, aPwmDly, dc, g);
    }

    // Mixer (Osc A + Hard Sync Formant si Sync ON, Osc B, Noise)
    const sumMix = (po.mixA + po.mixB + po.mixNoise) / 100;
    const mNorm = 0.65 / Math.max(0.85, Math.sqrt(sumMix));
    const gA = ctx.createGain(); gA.gain.value = (po.mixA / 100) * mNorm;
    const gB = ctx.createGain(); gB.gain.value = (po.mixB / 100) * mNorm;
    const gN = ctx.createGain(); gN.gain.value = (po.mixNoise / 100) * 0.55 * mNorm;
    oscBOut.connect(gB); gB.connect(mixSum);
    let syncBp = null, syncBp2 = null, syncPeak = null;
    if(po.sync){
      const syncHz = safeCut(Math.max(hB * 1.15, hA));
      const syncPre = ctx.createBiquadFilter(); syncPre.type = 'highshelf'; syncPre.frequency.value = 650; syncPre.gain.value = 6;
      syncBp = ctx.createBiquadFilter(); syncBp.type = 'bandpass'; syncBp.frequency.value = syncHz; syncBp.Q.value = 6.5;
      syncBp2 = ctx.createBiquadFilter(); syncBp2.type = 'bandpass'; syncBp2.frequency.value = safeCut(syncHz * 2); syncBp2.Q.value = 4.5;
      syncPeak = ctx.createBiquadFilter(); syncPeak.type = 'peaking'; syncPeak.frequency.value = syncHz; syncPeak.Q.value = 3.0; syncPeak.gain.value = 7.0;
      if(aPitchBus){
        const sg = ctx.createGain(); sg.gain.value = 2400;
        aPitchBus.connect(sg); sg.connect(syncBp.detune); sg.connect(syncBp2.detune); sg.connect(syncPeak.detune);
        extraDisconnects.push(sg);
      }
      const sBody = ctx.createGain(); sBody.gain.value = 0.28;
      const sEdge = ctx.createGain(); sEdge.gain.value = 1.9;
      const sEdge2 = ctx.createGain(); sEdge2.gain.value = 0.75;
      const sShp = ctx.createWaveShaper(); sShp.curve = makeOverloadCurve(20);
      oscAOut.connect(syncPre); oscAOut.connect(sBody); sBody.connect(syncPeak);
      syncPre.connect(syncBp); syncBp.connect(sEdge); sEdge.connect(syncPeak);
      syncPre.connect(syncBp2); syncBp2.connect(sEdge2); sEdge2.connect(syncPeak);
      syncPeak.connect(sShp); sShp.connect(gA);
      extraDisconnects.push(syncPre, syncBp, syncBp2, syncPeak, sBody, sEdge, sEdge2, sShp);
    } else {
      oscAOut.connect(gA);
    }
    gA.connect(mixSum);
    if(po.mixNoise > 0){
      const nSrc = ctx.createBufferSource(); nSrc.buffer = noiseBuf; nSrc.loop = true;
      nSrc.connect(gN); gN.connect(mixSum); nSrc.start(now); extraStops.push(nSrc);
    }
    extraDisconnects.push(oscAOut, gA, gB, gN);

    // Destination Matrice -> Filter Cutoff
    const filtBus = busFor(po.dFilt);
    if(filtBus){
      const gFm = ctx.createGain(); gFm.gain.value = 3400;
      filtBus.connect(gFm); f1.detune && gFm.connect(f1.detune); f2.detune && gFm.connect(f2.detune);
      extraDisconnects.push(gFm);
    }

    // 4. Enveloppes Filter ADSR & Amplifier ADSR + Repeat + Drone + Gate LED
    vca.gain.setValueAtTime(0.0, ctx.currentTime);
    const triggerGate = (t0, isRepeatPulse) => {
      const t = (typeof t0 === 'number') ? t0 : ctx.currentTime;
      const tc = voice && voice.engine === 'proone' ? voice.baseCut : cut;
      const fA = Math.max(0.002, po.fA / 1000), fD = Math.max(0.015, po.fD / 1000);
      const aA = Math.max(0.002, po.aA / 1000), aD = Math.max(0.015, po.aD / 1000);
      const peakCut = safeCut(tc + (po.envAmt / 100) * 7600);
      const susCut  = safeCut(tc + (po.envAmt / 100) * (po.fS / 100) * 7600);
      filters.forEach(fl=>{
        cancelFrom(fl.frequency, t);
        fl.frequency.setValueAtTime(Math.max(40, tc), t);
        fl.frequency.linearRampToValueAtTime(peakCut, t + fA);
        fl.frequency.exponentialRampToValueAtTime(Math.max(40, susCut), t + fA + fD);
      });
      if(filEnvCv){
        cancelFrom(filEnvCv.offset, t);
        filEnvCv.offset.setValueAtTime(0, t);
        filEnvCv.offset.linearRampToValueAtTime(1.0, t + fA);
        filEnvCv.offset.linearRampToValueAtTime(po.fS / 100, t + fA + fD);
      }
      cancelFrom(vca.gain, t);
      const floor = po.drone ? 0.85 : 0.0001;
      vca.gain.setValueAtTime(Math.max(floor, 0.0001), t);
      vca.gain.linearRampToValueAtTime(1.0, t + aA);
      vca.gain.linearRampToValueAtTime(Math.max(floor, po.aS / 100), t + aA + aD);
      if(voice && voice.engine === 'proone'){
        voice.fEnvEnd = t + fA + fD;
        voice.aEnvEnd = t + aA + aD;
        if(!isRepeatPulse) voice.gateHeld = true;
      }
      poSetGateLed(true);
    };
    const releaseEnvs = (t0) => {
      const t = (typeof t0 === 'number') ? t0 : ctx.currentTime;
      if(voice && voice.engine === 'proone') voice.gateHeld = false;
      const fRel = Math.max(0.025, po.fR / 1000);
      const aRel = Math.max(0.025, po.aR / 1000);
      const tc = voice && voice.engine === 'proone' ? voice.baseCut : cut;
      filters.forEach(fl=>{ cancelFrom(fl.frequency, t); fl.frequency.setTargetAtTime(Math.max(40, tc), t, fRel / 3); });
      if(filEnvCv){ cancelFrom(filEnvCv.offset, t); filEnvCv.offset.setTargetAtTime(0, t, fRel / 3); }
      cancelFrom(vca.gain, t);
      vca.gain.setTargetAtTime(po.drone ? 0.85 : 0.0, t, aRel / 3);
      if(!po.drone) poSetGateLed(false);
    };

    if(droneOnly && !po.repeat){
      filters.forEach(fl=>fl.frequency.setValueAtTime(cut, now));
      vca.gain.setValueAtTime(0.0001, now);
      vca.gain.linearRampToValueAtTime(0.85, now + 0.04);
      poSetGateLed(true);
    } else {
      triggerGate(now, false);
    }

    let egTimer = null;
    const syncRptTimer = () => {
      if(egTimer){ clearInterval(egTimer); egTimer = null; }
      if(po.repeat){
        const ms = Math.max(45, Math.round(1000 / Math.max(0.2, po.lfoRate)));
        egTimer = setInterval(()=>{
          if(!ctx || !voice || voice.engine !== 'proone') return;
          triggerGate(ctx.currentTime, true);
        }, ms);
        if(voice && voice.engine === 'proone') voice.egTimer = egTimer;
      }
    };
    syncRptTimer();

    const onKillPo = () => {
      poSetGateLed(false);
      if(egTimer){ clearInterval(egTimer); egTimer = null; }
    };

    voice = { engine:'proone', noteIdx:idx, baseHz, startAt:now, gateHeld:!droneOnly, fEnvEnd:now+(po.fA+po.fD)/1000, oscs, lfoOscs, gA, gB, gN, aPwmDly, bPwmDly, syncBp, syncBp2, syncPeak, whBusGain, gFilSrc, gOscBSrc, gOscBLinFm, gLfoSrc, filters, baseCut:cut, lfo:{stop:()=>{}}, egTimer, syncRptTimer, triggerGate, releaseEnvs, extraStops, extraDisconnects, onKill:onKillPo, vca, vcaVol };
    return;
  }

  // --- MOTEUR 2 : MINIMOOG / BEHRINGER MODEL D (Bus Mod normalisé + Vraie boucle Feedback Ext In/Overload + Mordant post-filtre + Ladder 24dB) ---
  const mixSum = ctx.createGain();
  const effOvl = moogEffOverload();
  const ovlPreGain = ctx.createGain(); ovlPreGain.gain.value = 1.0 + Math.pow(effOvl/100, 1.35)*2.4;
  const ovlShaper = ctx.createWaveShaper(); ovlShaper.oversample='none';
  ovlShaper.curve = makeAsymOverloadCurve(effOvl);
  const ovlTrim = ctx.createGain(); ovlTrim.gain.value = 1.0 - (effOvl/100)*0.32;

  const f1 = ctx.createBiquadFilter(); f1.type = moog.filterMode;
  const f2 = ctx.createBiquadFilter(); f2.type = moog.filterMode;
  f1.Q.value = 0.71 + (moog.reso/100)*2.1;
  f2.Q.value = 0.71 + (moog.reso/100)*7.5;
  const cut = trackedCutoff(baseHz);
  const peak = moogContourCut(cut, moog.contour, 1.0);
  const fSus = moogContourCut(cut, moog.contour, moog.fSustain/100);
  [f1,f2].forEach(f=>{
    f.frequency.setValueAtTime(cut, now);
    f.frequency.linearRampToValueAtTime(peak, now + moog.fAttack/1000);
    f.frequency.exponentialRampToValueAtTime(Math.max(55, fSus), now + (moog.fAttack + moog.fDecay)/1000);
  });

  // Étage de chaleur & mordant analogique post-ladder (hors boucle : sature le pic résonant acide sans jamais décrocher !)
  const postOvl = ctx.createWaveShaper(); postOvl.oversample = 'none';
  postOvl.curve = makeOverloadCurve(Math.max(0, effOvl - 15) * 0.65);
  const warmShelf = ctx.createBiquadFilter(); warmShelf.type = 'highshelf';
  warmShelf.frequency.value = 2800; warmShelf.gain.value = -3.4;

  // Boucle de feedback authentique Model D injectée dans f1 (post-ovlShaper) : gros gras basse + gain ouvert <= 0.82
  const fbDly = ctx.createDelay(0.02); fbDly.delayTime.value = 0.002;
  const fbHp  = ctx.createBiquadFilter(); fbHp.type = 'highpass'; fbHp.frequency.value = 35;
  const fbLp  = ctx.createBiquadFilter(); fbLp.type = 'lowpass';  fbLp.frequency.value = 480;
  const fbClip = ctx.createWaveShaper(); fbClip.oversample = 'none'; fbClip.curve = makeUnitClipCurve();
  const fbGain = ctx.createGain(); fbGain.gain.value = moogFbGain(effOvl, moog.reso);

  const vca = ctx.createGain();
  vca.gain.setValueAtTime(0.0, ctx.currentTime);
  vca.gain.setValueAtTime(0.0001, now);
  vca.gain.linearRampToValueAtTime(0.27, now + moog.attack/1000);
  vca.gain.linearRampToValueAtTime(Math.max(0.0001, 0.27*(moog.sustain/100)), now + (moog.attack+moog.decay)/1000);

  mixSum.connect(ovlPreGain); ovlPreGain.connect(ovlShaper); ovlShaper.connect(ovlTrim);
  ovlTrim.connect(f1); f1.connect(f2); f2.connect(postOvl); postOvl.connect(warmShelf); warmShelf.connect(vca); vca.connect(mixBus.synth.input);
  f2.connect(fbDly); fbDly.connect(fbHp); fbHp.connect(fbLp); fbLp.connect(fbClip); fbClip.connect(fbGain); fbGain.connect(f1);
  const extraDisconnects = [postOvl, warmShelf, fbDly, fbHp, fbLp, fbClip, fbGain];

  const extraStops = [];
  // Bus de modulation normalisé Model D : Source A (OSC 3 ou Filter EG) <-> Source B (LFO ou Noise)
  const modBus = ctx.createGain();
  const modAGain = ctx.createGain(); modAGain.gain.value = 1 - (moog.modMix / 100);
  const modBGain = ctx.createGain(); modBGain.gain.value = moog.modMix / 100;
  modAGain.connect(modBus); modBGain.connect(modBus);

  const lfo = ctx.createOscillator();
  lfo.type = moog.lfoWave; lfo.frequency.value = moog.lfoRate;
  lfo.start(now);
  if(moog.modSrcB === 'lfo'){
    lfo.connect(modBGain);
  } else {
    const mn = ctx.createBufferSource(); mn.buffer = (moog.noiseType==='pink') ? pinkBuf : noiseBuf; mn.loop = true;
    const ml = ctx.createBiquadFilter(); ml.type='lowpass'; ml.frequency.value = 140;
    mn.connect(ml); ml.connect(modBGain); mn.start(now); extraStops.push(mn);
  }
  if(moog.modSrcA === 'feg' && ctx.createConstantSource){
    const feg = ctx.createConstantSource();
    feg.offset.setValueAtTime(0, now);
    feg.offset.linearRampToValueAtTime(1.0, now + moog.fAttack/1000);
    feg.offset.linearRampToValueAtTime(moog.fSustain/100, now + (moog.fAttack+moog.fDecay)/1000);
    feg.connect(modAGain); feg.start(now); extraStops.push(feg);
  }

  const pitchModGain = ctx.createGain();
  pitchModGain.gain.value = moog.oscMod ? (moog.lfoDepth/100) * 120 : 0;
  modBus.connect(pitchModGain);

  const filtModGain = ctx.createGain();
  filtModGain.gain.value = moog.filterMod ? safeVcfModCents(moog.lfoDepth, cut) : 0;
  modBus.connect(filtModGain);
  filtModGain.connect(f1.detune); filtModGain.connect(f2.detune);

  // Normalisation douce du mixeur
  const activeSum =
    (moog.o1On ? moog.o1Vol/100 : 0) +
    (moog.o2On ? moog.o2Vol/100 : 0) +
    (moog.o3On ? moog.o3Vol/100 : 0) +
    (moog.noiseOn ? (moog.noiseVol/100)*0.6 : 0);
  const mixNorm = 0.62 / Math.max(0.8, Math.sqrt(activeSum));

  const oscs = [], oscGains = {};
  [[1, moog.o1On, moog.o1Range, moog.o1Wave, moog.o1Vol, 0, true],
   [2, moog.o2On, moog.o2Range, moog.o2Wave, moog.o2Vol, moog.o2Detune, true],
   [3, moog.o3On, moog.o3Range, moog.o3Wave, moog.o3Vol, moog.o3Detune, moog.o3KbCtrl]].forEach(([n,on,rng,wav,vol,det,kbTrk])=>{
    const o = ctx.createOscillator();
    setOscShape(o, wav);
    o.frequency.value = moogOscFreq(n, baseHz, rng, det, kbTrk);
    o.detune.value = (rng === -5) ? 0 : det;
    if(kbTrk && rng !== -5) pitchModGain.connect(o.detune);
    const g = ctx.createGain();
    g.gain.value = on ? (vol/100) * mixNorm : 0;
    o.connect(g); g.connect(mixSum);
    oscGains[n] = g;
    if(n === 3 && moog.modSrcA === 'osc3'){
      o.connect(modAGain); // OSC 3 -> Mod Bus (même si muté dans le Mixer audio !)
    }
    o.start(now);
    oscs.push({n, osc:o, range:rng, detune:det, kbTrack:kbTrk});
  });

  const nSrc = ctx.createBufferSource(); nSrc.buffer = (moog.noiseType==='pink') ? pinkBuf : noiseBuf; nSrc.loop = true;
  const noiseGain = ctx.createGain();
  noiseGain.gain.value = moog.noiseOn ? (moog.noiseVol/100) * 0.55 * mixNorm : 0;
  nSrc.connect(noiseGain); noiseGain.connect(mixSum); nSrc.start(now); extraStops.push(nSrc);

  voice = { engine:'moog', noteIdx:idx, baseHz, startAt:now, fEnvEnd:now+(moog.fAttack+moog.fDecay)/1000, oscs, oscGains, noiseGain, filters:[f1,f2], baseCut:cut, lfo, modAGain, modBGain, pitchModGain, filtModGain, ovlPreGain, ovlShaper, ovlTrim, postOvl, fbGain, extraStops, extraDisconnects, vca };
}
function createJunoVoice(idx, isPolyChord, atTime){
  ensureAudio();
  const now = (typeof atTime === 'number' && atTime > ctx.currentTime) ? atTime : ctx.currentTime;
  const baseHz = noteFreq(idx);
  const isUnison = (juno.keyMode === 'unison');
  const usePorta = (juno.porta > 4 && junoLastHz > 0 && (juno.keyMode === 'poly2' || isUnison || !isPolyChord));
  const startBaseHz = usePorta ? junoLastHz : baseHz;
  const portaTau = Math.max(0.008, (juno.porta / 1000) / 3);
  junoLastHz = baseHz;

  // 1. HPF 4 positions authentique : 0 = Bass Boost (+6.5dB @ 110Hz), 1 = Flat, 2 = 240Hz, 3 = 700Hz
  const hpf = ctx.createBiquadFilter();
  applyJunoHpf(hpf, juno.hpf);

  // 2. VCF 24 dB/oct + Polarité ENV (+ ou -)
  const f1 = ctx.createBiquadFilter(); f1.type='lowpass';
  const f2 = ctx.createBiquadFilter(); f2.type='lowpass';
  f1.Q.value = 0.71 + (juno.reso/100)*2.1;
  f2.Q.value = 0.71 + (juno.reso/100)*7.5;

  const cut = safeCut(juno.cutoff * Math.pow(baseHz/220, juno.kybd/100));
  const bendCM = junoBendCutMult();
  const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*cut*0.88);
  const peak = safeCut((cut + envSpan) * bendCM);
  const fSus = safeCut((cut + envSpan*(juno.s/100)) * bendCM);
  [f1,f2].forEach(f=>{
    f.frequency.setValueAtTime(safeCut(cut * bendCM), now);
    f.frequency.linearRampToValueAtTime(peak, now + juno.a/1000);
    f.frequency.exponentialRampToValueAtTime(Math.max(55, fSus), now + (juno.a + juno.d)/1000);
  });

  // 3. VCA (Mode ENV = ADSR partagé, Mode GATE = orgue instantané ; volume adapté si accord polyphonique)
  const polyAmp = isPolyChord ? 0.21 : 0.32;
  const vca = ctx.createGain();
  vca.gain.setValueAtTime(0.0, ctx.currentTime);
  if(juno.vcaMode === 'gate'){
    vca.gain.setValueAtTime(0.0001, now);
    vca.gain.linearRampToValueAtTime(polyAmp * 0.94, now + 0.005);
  } else {
    vca.gain.setValueAtTime(0.0001, now);
    vca.gain.linearRampToValueAtTime(polyAmp, now + juno.a/1000);
    vca.gain.linearRampToValueAtTime(Math.max(0.0001, polyAmp*(juno.s/100)), now + (juno.a+juno.d)/1000);
  }

  hpf.connect(f1); f1.connect(f2); f2.connect(vca);
  vca.connect(junoChorus.input);
  const extraStops = [];

  // 4. LFO global Juno partagé entre toutes les voix + Delay Time individuel par note !
  const lfoEnv = ctx.createGain(), lfoPitch = ctx.createGain();
  if(junoGlobalLfo) junoGlobalLfo.frequency.setTargetAtTime(juno.lfoRate, now, 0.015);
  const effDelay = (junoMod > 0.02) ? Math.min(juno.lfoDelay, 40) : juno.lfoDelay;
  if(effDelay > 10){
    lfoEnv.gain.setValueAtTime(0.0001, now);
    lfoEnv.gain.linearRampToValueAtTime(1.0, now + effDelay/1000);
  } else {
    lfoEnv.gain.setValueAtTime(1.0, now);
  }
  lfoPitch.gain.value = (juno.lfoDepth/100) * 45 + junoMod * ((juno.modDco || 0)/100) * 75;
  if(junoGlobalLfo) junoGlobalLfo.connect(lfoEnv);
  lfoEnv.connect(lfoPitch);
  const vcfLfoGain = ctx.createGain();
  vcfLfoGain.gain.value = safeVcfModCents(Math.min(100, juno.vcfLfo + junoMod*(juno.modVcf || 0)), cut);
  lfoEnv.connect(vcfLfoGain); vcfLfoGain.connect(f1.detune); vcfLfoGain.connect(f2.detune);

  // 5. DCO cumulable (+ empilement 3 couches désaccordées ±12 ct en mode UNISON !)
  const oscs = [];
  const bendMult = Math.pow(2, (junoBend * (juno.bendDco || 0)) / 12);
  const dcoFreq = baseHz * Math.pow(2, juno.range) * bendMult;
  const startDcoFreq = startBaseHz * Math.pow(2, juno.range) * bendMult;
  const activeCnt = (juno.saw?1:0) + (juno.sqr?1:0) + (juno.sub>0?0.75:0) + (juno.noise>0?0.3:0);
  const norm = 0.60 / Math.max(0.8, Math.sqrt(activeCnt));
  const unisonScale = isUnison ? 0.64 : 1.0;

  const setFreqWithPorta = (osc, mult) => {
    osc.frequency.setValueAtTime(startDcoFreq * mult, now);
    if(usePorta) osc.frequency.setTargetAtTime(dcoFreq * mult, now, portaTau);
  };

  const extraDisc = [hpf, f1, f2, lfoEnv, lfoPitch, vcfLfoGain];
  let sawGain = null, pulseGain = null, pwmDelay = null, pwmMod = null, subGain = null, noiseGain = null;

  if(juno.saw){
    sawGain = ctx.createGain(); sawGain.gain.value = norm * unisonScale;
    sawGain.connect(hpf); extraDisc.push(sawGain);
    const uniDetunes = isUnison ? [-12, 0, 12] : [0];
    uniDetunes.forEach(det => {
      const o = ctx.createOscillator();
      o.type = 'sawtooth'; o.detune.value = det;
      setFreqWithPorta(o, 1);
      lfoPitch.connect(o.detune); o.connect(sawGain); o.start(now);
      oscs.push({n:1, osc:o, range:juno.range, detune:det, kbTrack:true});
    });
  }

  // Vrai PWM continu (alloué uniquement si Pulse est actif -> divise par 2 le CPU en arpège sur Raspberry Pi !)
  if(juno.sqr){
    const oA=ctx.createOscillator(), oB=ctx.createOscillator();
    oA.type='sawtooth'; oB.type='sawtooth';
    setFreqWithPorta(oA, 1); setFreqWithPorta(oB, 1);
    const inv=ctx.createGain(); inv.gain.value=-1;
    pwmDelay = ctx.createDelay(0.05);
    const pCfg = junoPwmCalc(dcoFreq);
    pwmMod = ctx.createGain();
    pwmMod.gain.value = pCfg.mod;
    lfoEnv.connect(pwmMod); pwmMod.connect(pwmDelay.delayTime);
    if(juno.pwmMode === 'env'){
      pwmDelay.delayTime.setValueAtTime(pCfg.base, now);
      pwmDelay.delayTime.linearRampToValueAtTime(pCfg.peak, now + juno.a/1000);
      pwmDelay.delayTime.linearRampToValueAtTime(pCfg.sus, now + (juno.a + juno.d)/1000);
    } else {
      pwmDelay.delayTime.setValueAtTime(pCfg.base, now);
    }
    const pulseDc = ctx.createBiquadFilter(); pulseDc.type='highpass'; pulseDc.frequency.value=22;
    pulseGain=ctx.createGain(); pulseGain.gain.value = norm * 0.95 * unisonScale;
    lfoPitch.connect(oA.detune); lfoPitch.connect(oB.detune);
    oA.connect(pulseDc); oB.connect(inv); inv.connect(pwmDelay); pwmDelay.connect(pulseDc);
    pulseDc.connect(pulseGain); pulseGain.connect(hpf);
    oA.start(now); oB.start(now);
    oscs.push({n:2, osc:oA, range:juno.range, detune:0, kbTrack:true});
    oscs.push({n:22, osc:oB, range:juno.range, detune:0, kbTrack:true});
    extraDisc.push(inv, pwmDelay, pwmMod, pulseDc, pulseGain);
  }

  if(juno.sub > 0){
    const oSub=ctx.createOscillator();
    subGain=ctx.createGain();
    oSub.type='square'; setFreqWithPorta(oSub, 0.5);
    subGain.gain.value=(juno.sub/100)*norm*0.78*unisonScale;
    lfoPitch.connect(oSub.detune);
    oSub.connect(subGain); subGain.connect(hpf); oSub.start(now);
    oscs.push({n:3, osc:oSub, range:juno.range-1, detune:0, kbTrack:true});
    extraDisc.push(subGain);
  }

  if(juno.noise > 0){
    noiseGain=ctx.createGain(); noiseGain.gain.value=(juno.noise/100)*0.35*norm*unisonScale;
    sharedNoise.connect(noiseGain); noiseGain.connect(hpf);
    extraDisc.push(noiseGain);
  }

  return { engine:'juno', noteIdx:idx, baseHz, startAt:now, polyAmp, unisonScale, fEnvEnd:now+(juno.a+juno.d)/1000, oscs, hpf, pwmDelay, pwmMod, sawGain, pulseGain, subGain, noiseGain, filters:[f1,f2], baseCut:cut, lfo:null, lfoPitch, vcfLfoGain, extraStops, extraDisconnects:extraDisc, onKill:()=>{ if(noiseGain) try{sharedNoise.disconnect(noiseGain);}catch(e){} try{if(junoGlobalLfo) junoGlobalLfo.disconnect(lfoEnv);}catch(e){} }, vca };
}
function playJunoPolyNote(idx){
  if(!st.webAudio) return;
  // POLY 2 : vole la queue de la même note si déjà en release pour garder une attaque propre
  if(juno.keyMode === 'poly2'){
    for(let i=dyingVoices.length-1; i>=0; i--){
      if(dyingVoices[i].v && dyingVoices[i].v.engine==='juno' && dyingVoices[i].v.noteIdx===idx){
        killVoiceNow(dyingVoices.splice(i, 1)[0]);
      }
    }
  }
  if(junoPolyVoices[idx]){
    releaseVoiceObj(junoPolyVoices[idx]);
    delete junoPolyVoices[idx];
  }
  // Limite à 3 voix simultanées max (ultra fluide sur Raspberry Pi & tablette 2019)
  const keys = Object.keys(junoPolyVoices);
  if(keys.length >= 3){
    const oldest = keys[0];
    releaseVoiceObj(junoPolyVoices[oldest]);
    delete junoPolyVoices[oldest];
    const op = padByIdx(+oldest);
    if(op && op !== activePad) op.classList.remove('hit');
  }
  junoPolyVoices[idx] = createJunoVoice(idx, true);
}
function stopJunoPolyNote(idx){
  const jv = junoPolyVoices[idx];
  if(!jv) return;
  delete junoPolyVoices[idx];
  releaseVoiceObj(jv);
}

const dyingVoices = [];
function killVoiceNow(entry){
  if(!entry) return;
  if(entry.timer){ clearTimeout(entry.timer); entry.timer = null; }
  const v = entry.v;
  if(!v) return;
  v.oscs.forEach(x=>{ try{x.osc.stop();}catch(e){} try{x.osc.disconnect();}catch(e){} });
  try{v.lfo.stop();}catch(e){} try{v.lfo.disconnect();}catch(e){}
  if(v.extraStops) v.extraStops.forEach(n=>{ try{n.stop();}catch(e){} try{n.disconnect();}catch(e){} });
  if(v.extraDisconnects) v.extraDisconnects.forEach(n=>{ try{n.disconnect();}catch(e){} });
  if(v.filters) v.filters.forEach(n=>{ try{n.disconnect();}catch(e){} });
  [v.hpf, v.vcaInit, v.vcaTrim, v.vcaDrivePre, v.vcaDriveShaper, v.syncBp, v.syncBp2, v.syncPeak].forEach(n=>{ if(n) try{n.disconnect();}catch(e){} });
  if(v.shTimer) clearInterval(v.shTimer);
  if(v.egTimer) clearInterval(v.egTimer);
  if(v.onKill) try{v.onKill();}catch(e){}
  try{v.vca.disconnect();}catch(e){}
  entry.v = null;
}
function releaseVoiceObj(v, atTime){
  if(!v || !ctx) return;
  const now = (typeof atTime === 'number' && atTime > ctx.currentTime) ? atTime : ctx.currentTime;
  const rel = (v.engine === 'stylo') ? 0.045
    : (v.engine === 'juno') ? (juno.vcaMode==='gate' ? 0.025 : Math.max(0.035, juno.r/1000))
    : (v.engine === 'odyssey') ? Math.max(0.035, (arp.vcaEnv==='ar' ? arp.arR : arp.r)/1000)
    : (v.engine === 'proone') ? Math.max(0.03, po.aR/1000)
    : (moog.lDecayOn ? Math.max(0.04, moog.decay/1000) : 0.035);
  if(v.engine === 'proone') poSetGateLed(false);
  if(v.shTimer) clearInterval(v.shTimer);
  if(v.egTimer) clearInterval(v.egTimer);
  if(v.filters){
    if(v.engine === 'moog'){
      const fRel = moog.fDecayOn ? Math.max(0.04, moog.fDecay/1000) : 0.025;
      v.filters.forEach(fl=>{ cancelFrom(fl.frequency, now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
    } else if(v.engine === 'juno'){
      const fRel = Math.max(0.035, juno.r/1000);
      v.filters.forEach(fl=>{ cancelFrom(fl.frequency, now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
      if(juno.pwmMode === 'env' && v.pwmDelay){
        const dcoFreq = Math.max(25, v.baseHz * Math.pow(2, juno.range));
        cancelFrom(v.pwmDelay.delayTime, now);
        v.pwmDelay.delayTime.setTargetAtTime(Math.min(0.045, 0.50 / dcoFreq), now, fRel / 3);
      }
    } else if(v.engine === 'odyssey'){
      const fRel = Math.max(0.035, (arp.vcfM2Src==='adsr' ? arp.r : arp.arR)/1000);
      v.filters.forEach(fl=>{ cancelFrom(fl.frequency, now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
    } else if(v.engine === 'proone'){
      const fRel = Math.max(0.03, po.fR/1000);
      v.filters.forEach(fl=>{ cancelFrom(fl.frequency, now); fl.frequency.setTargetAtTime(Math.max(40, v.baseCut), now, fRel / 3); });
    }
  }
  const tau = Math.max(0.012, rel / 4);
  cancelFrom(v.vca.gain, now);
  v.vca.gain.setTargetAtTime(0.0, now, tau);
  if(v.vcaInit){
    cancelFrom(v.vcaInit.gain, now);
    v.vcaInit.gain.setTargetAtTime(0.0, now, Math.min(tau, 0.03));
  }
  const stopAt = now + tau * 6 + 0.03;
  v.oscs.forEach(x=>{try{x.osc.stop(stopAt);}catch(e){}});
  try{v.lfo.stop(stopAt);}catch(e){}
  if(v.extraStops) v.extraStops.forEach(n=>{try{n.stop(stopAt);}catch(e){}});
  // Garde jusqu'à 10 voix mourantes/pré-programmées et n'évince JAMAIS une voix planifiée dans le futur (lookahead arpège 1/32 !)
  const curT = ctx.currentTime;
  while(dyingVoices.length >= 10){
    const evIdx = dyingVoices.findIndex(e => !e || e.startAt <= curT);
    if(evIdx < 0) break;
    killVoiceNow(dyingVoices.splice(evIdx, 1)[0]);
  }
  const entry = {v, startAt: v.startAt || 0, stopAt, timer:null};
  const killDelayMs = Math.max(40, Math.ceil((stopAt - ctx.currentTime)*1000) + 80);
  entry.timer = setTimeout(()=>{
    const idx = dyingVoices.indexOf(entry);
    if(idx !== -1) dyingVoices.splice(idx, 1);
    killVoiceNow(entry);
  }, killDelayMs);
  dyingVoices.push(entry);
}
function stopNote(atTime){
  if(!voice || !ctx) return;
  const v = voice; voice = null;
  releaseVoiceObj(v, atTime);
}

// --- TR-808 & TR-909 RHYTHM COMPOSER (10 instruments + Accents par pas LED blanche + Shuffle) ---
let trModel = '808', trSel = 0, trShuffle = 0, trAccent = 65;
// Valeurs de pat[] : 0 = OFF, 1 = ON (LED rouge), 2 = ACCENT (LED blanche)
const TR_TRACKS = [
  {id:"BD", n808:"BassDrum", n909:"BassDrum", level:90, tone:50, decay:55, extra:55, alt:false, altLbl:null,       pat:[2,0,0,0, 0,0,1,0, 2,0,0,0, 0,0,0,0]},
  {id:"SD", n808:"Snare",    n909:"Snare",    level:85, tone:55, decay:45, extra:55, alt:false, altLbl:null,       pat:[0,0,0,0, 2,0,0,0, 0,0,0,0, 2,0,0,0]},
  {id:"LT", n808:"LowTom",   n909:"LowTom",   level:75, tone:35, decay:45, alt:false, altLbl:"LowConga", pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1]},
  {id:"MT", n808:"MidTom",   n909:"MidTom",   level:75, tone:55, decay:42, alt:false, altLbl:"MidConga", pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0]},
  {id:"HT", n808:"HiTom",    n909:"HiTom",    level:75, tone:75, decay:38, alt:false, altLbl:"HiConga",  pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,1,0,0]},
  {id:"RS", n808:"RimShot",  n909:"RimShot",  level:72, tone:55, decay:30, alt:false, altLbl:"Claves",   pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0]},
  {id:"CP", n808:"HandClap", n909:"Clap",     level:80, tone:60, decay:40, alt:false, altLbl:"Maracas",  pat:[0,0,0,0, 1,0,0,0, 0,0,0,0, 2,0,0,0]},
  {id:"CB", n808:"Cowbell",  n909:"Ride",     level:70, tone:55, decay:35, alt:false, altLbl:null,       pat:[0,0,1,0, 0,0,0,0, 0,0,1,0, 0,1,0,0]},
  {id:"CY", n808:"Cymbal",   n909:"Crash",    level:65, tone:60, decay:65, alt:false, altLbl:null,       pat:[1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0]},
  {id:"OH", n808:"OpenHH",   n909:"OpenHH",   level:65, tone:65, decay:55, alt:false, altLbl:null,       pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0]},
  {id:"CH", n808:"ClsdHH",   n909:"ClsdHH",   level:75, tone:70, decay:25, alt:false, altLbl:null,       pat:[2,0,1,0, 2,0,1,0, 2,0,1,0, 2,0,0,1]}
];
const TR_PRESETS = {
  electro: {m:'808',bpm:124,shuf:0,  p:[
    [2,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,1], [0,0,2,0,0,0,0,1,0,0,2,0,0,0,0,0],
    [1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [2,1,1,0,2,0,1,1,2,0,1,0,2,1,0,1]
  ]},
  hiphop:  {m:'808',bpm:92, shuf:28, p:[
    [2,0,0,0,0,0,0,1,0,0,2,0,0,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0], [2,0,1,0,2,0,0,0,2,0,1,0,2,0,0,1]
  ]},
  house:   {m:'909',bpm:124,shuf:18, p:[
    [2,0,0,0,2,0,0,0,2,0,0,0,2,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0], [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,2,0,0,0,2,0,0,0,2,0,0,0,2,0], [1,0,0,0,1,0,0,1,1,0,0,0,1,0,0,1]
  ]},
  techno:  {m:'909',bpm:136,shuf:0,  p:[
    [2,0,0,0,2,0,0,0,2,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,1,0,0,1,0,0,0,0,1,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,2,0,0,0,2,0,0,0,2,0,0,0,2,0], [1,1,0,1,1,1,0,1,1,1,0,1,1,1,0,1]
  ]},
  clear:   {m:null, bpm:null,shuf:null,p:Array.from({length:11},()=>Array(16).fill(0))}
};

function setTrModel(m){
  trModel = m;
  const box = document.getElementById('trBox');
  box.className = 'tr-box ' + (m==='808' ? 'm808' : 'm909');
  document.getElementById('trBrand').innerHTML = (m==='808')
    ? 'Rhythm Composer <small>Beat-808</small>'
    : 'Beat-909 <small>RHYTHM COMPOSER</small>';
  document.getElementById('btnM808').className = (m==='808' ? 'on808' : '');
  document.getElementById('btnM909').className = (m==='909' ? 'on909' : '');
  renderTrUI();
  api('trModel='+m);
}
let _trSyncTimer = null;
let trBarMuted = false, tbBarMuted = false;
function pushTrToEsp(immediate){
  if(!canControlEsp()) return;
  scheduleOwnerSessionSave();
  if(_trSyncTimer){ clearTimeout(_trSyncTimer); _trSyncTimer = null; }
  const sendNow = ()=>{
    _trSyncTimer = null;
    if(!canControlEsp()) return;
    const enc = TR_TRACKS.map(t=>((trBarMuted || t.muted)?0:t.level)+'.'+t.tone+'.'+t.decay+'.'+t.pat.map(v=>v||0).join('')+'.'+(t.alt?1:0)+'.'+(t.extra!==undefined?t.extra:55)).join(';');
    fetch('/api/tr', {
      method:'POST',
      headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),
      body:'all='+encodeURIComponent(enc)
    }).then(r=>{
      if(r.status === 403) onEspControlLost();
    }).catch(()=>{});
  };
  if(immediate) sendNow();
  else _trSyncTimer = setTimeout(sendNow, 110);
}
function trigDrumWithEsp(ti){
  trigDrum(TR_TRACKS[ti]);
  if(canControlEsp()) fetch('/api/tr?trig='+ti, {method:'POST',headers:espHeaders()}).then(r=>{
    if(r.status === 403) onEspControlLost();
  }).catch(()=>{});
}
function loadTrPreset(name, btn){
  const pr = TR_PRESETS[name];
  if(pr.m) setTrModel(pr.m);
  if(pr.bpm){ document.getElementById('rBpm').value=pr.bpm; setBpm(pr.bpm); }
  if(pr.shuf!==null){ document.getElementById('rShuf').value=pr.shuf; setShuffle(pr.shuf); }
  TR_TRACKS.forEach((t,i)=>t.pat = pr.p[i].slice());
  document.querySelectorAll('#trBox .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  renderTrUI();
  pushTrToEsp();
  scheduleAutoSaveBank();
}
function makeTrTicksSvg(big){
  const s = big ? 74 : 36, c = s / 2;
  const r1 = big ? 27 : 12.5, r2 = big ? 32 : 16.5;
  let out = '<svg class="' + (big ? 'tr-bk-ticks' : 'trk-ticks') + '" viewBox="0 0 ' + s + ' ' + s + '">';
  for(let i = 0; i < 11; i++){
    const deg = -135 + (i / 10) * 270;
    const rad = (deg - 90) * Math.PI / 180;
    const x1 = (c + Math.cos(rad) * r1).toFixed(1), y1 = (c + Math.sin(rad) * r1).toFixed(1);
    const x2 = (c + Math.cos(rad) * r2).toFixed(1), y2 = (c + Math.sin(rad) * r2).toFixed(1);
    out += '<line x1="' + x1 + '" y1="' + y1 + '" x2="' + x2 + '" y2="' + y2 + '" stroke="' + (big ? '#1a1c20' : '#d6d2c8') + '" stroke-width="' + (big ? '1.3' : '1.1') + '"/>';
  }
  return out + '</svg>';
}
function bindTrKnob(el, min, max, defVal, getVal, onVal){
  let startY = 0, startV = 0;
  const clamp = v => Math.max(min, Math.min(max, Math.round(v)));
  el.addEventListener('click', e=>{ e.stopPropagation(); });
  el.addEventListener('pointerdown', e=>{
    e.stopPropagation(); e.preventDefault();
    try{ el.setPointerCapture(e.pointerId); }catch(err){}
    startY = e.clientY; startV = getVal();
    el.classList.add('dragging');
  });
  el.addEventListener('pointermove', e=>{
    if(!el.classList.contains('dragging')) return;
    const sens = (e.shiftKey ? 320 : 110) * fsScale;
    const nv = clamp(startV + ((startY - e.clientY) / sens) * (max - min));
    if(nv !== getVal()) onVal(nv);
  });
  const stopD = ()=>el.classList.remove('dragging');
  el.addEventListener('pointerup', stopD);
  el.addEventListener('pointercancel', stopD);
  el.addEventListener('wheel', e=>{
    e.stopPropagation(); e.preventDefault();
    const stp = Math.max(1, Math.round((max - min) * (e.shiftKey ? 0.01 : 0.04)));
    onVal(clamp(getVal() + (e.deltaY < 0 ? stp : -stp)));
  }, { passive: false });
  const reset = ()=>{ onVal(defVal); };
  el.addEventListener('dblclick', e=>{ e.stopPropagation(); reset(); });
  bindTouchDoubleTap(el, reset);
}
function syncTrMasterKnobs(){
  const tCap = document.getElementById('trTempoCap');
  if(tCap) tCap.style.transform = 'rotate(' + (-135 + ((st.bpm - 60) / 120) * 270).toFixed(1) + 'deg)';
  const sCap = document.getElementById('trShufCap');
  if(sCap) sCap.style.transform = 'rotate(' + (-135 + (trShuffle / 60) * 270).toFixed(1) + 'deg)';
  const aCap = document.getElementById('trAccCap');
  if(aCap) aCap.style.transform = 'rotate(' + (-135 + (trAccent / 100) * 270).toFixed(1) + 'deg)';
  const rb = document.getElementById('rBpm'); if(rb) rb.value = st.bpm;
  const rs = document.getElementById('rShuf'); if(rs) rs.value = trShuffle;
  const ra = document.getElementById('rTrAcc'); if(ra) ra.value = trAccent;
}
function setShuffle(v){ trShuffle=v; const el=document.getElementById('vShuf'); if(el) el.textContent=v+'%'; syncTrMasterKnobs(); api('trShuffle='+v); }
function setTrAccent(v){ trAccent=v; const el=document.getElementById('vTrAcc'); if(el) el.textContent=v+'%'; syncTrMasterKnobs(); api('trAccent='+v); }
(function initTrMasterKnobs(){
  const tk = document.getElementById('trTempoKnob');
  if(tk){
    const ring = tk.querySelector('.tr-bk-ring');
    if(ring && !ring.querySelector('.tr-bk-ticks')) ring.insertAdjacentHTML('afterbegin', makeTrTicksSvg(true));
    bindTrKnob(tk, 60, 180, 120, ()=>st.bpm, v=>setBpm(v));
  }
  const sk = document.getElementById('trShufKnob');
  if(sk){
    const dial = sk.querySelector('.trk-dial');
    if(dial && !dial.querySelector('.trk-ticks')) dial.insertAdjacentHTML('afterbegin', makeTrTicksSvg(false));
    bindTrKnob(sk, 0, 60, 0, ()=>trShuffle, v=>setShuffle(v));
  }
})();

function renderTrUI(){
  const sBox = document.getElementById('trStrips'); sBox.innerHTML = '';
  const ticksSmall = makeTrTicksSvg(false);
  const rot = v => 'transform:rotate(' + (-135 + (v / 100) * 270).toFixed(1) + 'deg)';
  const mkKnobHtml = (lbl, pName, val, extraCls) =>
    '<div class="trk ' + (extraCls||'') + '" data-p="' + pName + '"><span class="trk-lbl">' + lbl + '</span><div class="trk-dial">' + ticksSmall + '<div class="trk-cap" style="' + rot(val) + '"></div></div></div>';
  const wireTrackKnobs = (container, tr) => {
    container.querySelectorAll('.trk[data-p]').forEach(kEl=>{
      const pName = kEl.dataset.p;
      const cap = kEl.querySelector('.trk-cap');
      const defV = (pName === 'level') ? 80 : 50;
      bindTrKnob(kEl, 0, 100, defV, ()=>tr[pName], v=>{
        tr[pName] = v;
        if(cap) cap.style.transform = 'rotate(' + (-135 + (v / 100) * 270).toFixed(1) + 'deg)';
        kEl.title = tr.id + ' ' + pName + ' (' + v + '%)';
        pushTrToEsp();
      });
    });
  };

  if(trModel === '909'){
    // === LAYOUT AUTHENTIQUE TR-909 : 2 RANGÉES EXACTES DE POTARDS EN 9 GROUPES ===
    sBox.className = 'tr-909-grid';
    // 1. TOTAL ACCENT
    const accG = document.createElement('div');
    accG.className = 'tr9-grp acc-g';
    accG.innerHTML =
      '<div class="tr9-hdr">ACCENT</div>' +
      '<div class="tr9-body one">' +
        '<div class="trk" id="trAccKnob"><span class="trk-lbl">LEVEL</span><div class="trk-dial">' + ticksSmall + '<div class="trk-cap" id="trAccCap"></div></div></div>' +
        '<span id="vTrAcc" class="tr-acc-val" style="font-size:.50rem;font-family:ui-monospace,monospace;font-weight:900;color:#b83a08">' + trAccent + '%</span>' +
      '</div>';
    sBox.appendChild(accG);
    const ak = accG.querySelector('#trAccKnob');
    if(ak) bindTrKnob(ak, 0, 100, 65, ()=>trAccent, v=>setTrAccent(v));

    // 2..6. Groupes individuels 2×2 : BD (Tune/Level + Attack/Decay), SD (Tune/Level + Tone/Snappy), LT/MT/HT (Tune/Level + Decay)
    [
      {ti:0, title:'BASS DRUM',  l3:'ATTACK', p3:'extra', l4:'DECAY',  p4:'decay'},
      {ti:1, title:'SNARE DRUM', l3:'TONE',   p3:'extra', l4:'SNAPPY', p4:'decay'},
      {ti:2, title:'LOW TOM',    l3:'DECAY',  p3:'decay', l4:null,     p4:null},
      {ti:3, title:'MID TOM',    l3:'DECAY',  p3:'decay', l4:null,     p4:null},
      {ti:4, title:'HI TOM',     l3:'DECAY',  p3:'decay', l4:null,     p4:null}
    ].forEach(cfg=>{
      const tr = TR_TRACKS[cfg.ti];
      const g = document.createElement('div');
      g.className = 'tr9-grp';
      const v3 = (tr[cfg.p3] !== undefined) ? tr[cfg.p3] : 55;
      const k4 = cfg.l4 ? mkKnobHtml(cfg.l4, cfg.p4, tr[cfg.p4]) : '<div></div>';
      g.innerHTML =
        '<div class="tr9-hdr ' + (trSel===cfg.ti ? 'sel' : '') + '"><span class="inst-led" id="iled_' + cfg.ti + '"></span>' + cfg.title + '</div>' +
        '<div class="tr9-body">' +
          mkKnobHtml('TUNE', 'tone', tr.tone) +
          mkKnobHtml('LEVEL', 'level', tr.level) +
          mkKnobHtml(cfg.l3, cfg.p3, v3) +
          k4 +
        '</div>';
      g.onclick = ()=>{ trSel = cfg.ti; renderTrUI(); trigDrumWithEsp(cfg.ti); };
      wireTrackKnobs(g, tr);
      sBox.appendChild(g);
    });

    // 7. RIM / CLAP regroupés dans 1 bloc (Level uniquement, pas de Tone)
    const rcG = document.createElement('div');
    rcG.className = 'tr9-grp';
    rcG.innerHTML =
      '<div class="tr9-split-hdr">' +
        '<div class="tr9-hdr ' + (trSel===5 ? 'sel' : '') + '" data-ti="5"><span class="inst-led" id="iled_5"></span>RIM</div>' +
        '<div class="tr9-hdr ' + (trSel===6 ? 'sel' : '') + '" data-ti="6"><span class="inst-led" id="iled_6"></span>CLAP</div>' +
      '</div>' +
      '<div class="tr9-body">' +
        '<div class="tr9-sub ' + (trSel===5 ? 'sel' : '') + '" data-ti="5">' + mkKnobHtml('LEVEL', 'level', TR_TRACKS[5].level) + '</div>' +
        '<div class="tr9-sub ' + (trSel===6 ? 'sel' : '') + '" data-ti="6">' + mkKnobHtml('LEVEL', 'level', TR_TRACKS[6].level) + '</div>' +
      '</div>';
    rcG.querySelectorAll('[data-ti]').forEach(el=>{
      const ti = +el.dataset.ti;
      el.onclick = e=>{ e.stopPropagation(); trSel = ti; renderTrUI(); trigDrumWithEsp(ti); };
    });
    wireTrackKnobs(rcG.querySelector('.tr9-sub[data-ti="5"]'), TR_TRACKS[5]);
    wireTrackKnobs(rcG.querySelector('.tr9-sub[data-ti="6"]'), TR_TRACKS[6]);
    sBox.appendChild(rcG);

    // 8. HI HAT regroupé (CLSD HH + OPEN HH : Level + Decay chacun, pas de Tone)
    const hhG = document.createElement('div');
    hhG.className = 'tr9-grp';
    hhG.innerHTML =
      '<div class="tr9-split-hdr">' +
        '<div class="tr9-hdr ' + (trSel===10 ? 'sel' : '') + '" data-ti="10"><span class="inst-led" id="iled_10"></span>CH</div>' +
        '<div class="tr9-hdr ' + (trSel===9  ? 'sel' : '') + '" data-ti="9"><span class="inst-led" id="iled_9"></span>OH</div>' +
      '</div>' +
      '<div class="tr9-body">' +
        '<div class="tr9-sub ' + (trSel===10 ? 'sel' : '') + '" data-ti="10">' + mkKnobHtml('LEVEL', 'level', TR_TRACKS[10].level) + mkKnobHtml('DECAY', 'decay', TR_TRACKS[10].decay) + '</div>' +
        '<div class="tr9-sub ' + (trSel===9  ? 'sel' : '') + '" data-ti="9">'  + mkKnobHtml('LEVEL', 'level', TR_TRACKS[9].level)  + mkKnobHtml('DECAY', 'decay', TR_TRACKS[9].decay)  + '</div>' +
      '</div>';
    hhG.querySelectorAll('[data-ti]').forEach(el=>{
      const ti = +el.dataset.ti;
      el.onclick = e=>{ e.stopPropagation(); trSel = ti; renderTrUI(); trigDrumWithEsp(ti); };
    });
    wireTrackKnobs(hhG.querySelector('.tr9-sub[data-ti="10"]'), TR_TRACKS[10]);
    wireTrackKnobs(hhG.querySelector('.tr9-sub[data-ti="9"]'),  TR_TRACKS[9]);
    sBox.appendChild(hhG);

    // 9. CYMBAL regroupé (CRASH + RIDE : Level + Decay chacun, pas de Tone)
    const cyG = document.createElement('div');
    cyG.className = 'tr9-grp';
    cyG.innerHTML =
      '<div class="tr9-split-hdr">' +
        '<div class="tr9-hdr ' + (trSel===8 ? 'sel' : '') + '" data-ti="8"><span class="inst-led" id="iled_8"></span>CRASH</div>' +
        '<div class="tr9-hdr ' + (trSel===7 ? 'sel' : '') + '" data-ti="7"><span class="inst-led" id="iled_7"></span>RIDE</div>' +
      '</div>' +
      '<div class="tr9-body">' +
        '<div class="tr9-sub ' + (trSel===8 ? 'sel' : '') + '" data-ti="8">' + mkKnobHtml('LEVEL', 'level', TR_TRACKS[8].level) + mkKnobHtml('DECAY', 'decay', TR_TRACKS[8].decay) + '</div>' +
        '<div class="tr9-sub ' + (trSel===7 ? 'sel' : '') + '" data-ti="7">' + mkKnobHtml('LEVEL', 'level', TR_TRACKS[7].level) + mkKnobHtml('DECAY', 'decay', TR_TRACKS[7].decay) + '</div>' +
      '</div>';
    cyG.querySelectorAll('[data-ti]').forEach(el=>{
      const ti = +el.dataset.ti;
      el.onclick = e=>{ e.stopPropagation(); trSel = ti; renderTrUI(); trigDrumWithEsp(ti); };
    });
    wireTrackKnobs(cyG.querySelector('.tr9-sub[data-ti="8"]'), TR_TRACKS[8]);
    wireTrackKnobs(cyG.querySelector('.tr9-sub[data-ti="7"]'), TR_TRACKS[7]);
    sBox.appendChild(cyG);
  } else {
    // === LAYOUT AUTHENTIQUE TR-808 : 12 TRANCHES VERTICALES ===
    sBox.className = 'tr-strips';
    const accStrip = document.createElement('div');
    accStrip.className = 'tr-strip';
    accStrip.title = 'Force des pas Accent (LED blanche sur les pads)';
    accStrip.innerHTML =
      '<div class="tr-strip-top"><span style="font-size:.42rem;font-weight:900;color:#b8b2a6">ACC</span></div>' +
      '<div class="trk org" id="trAccKnob"><span class="trk-lbl">LEVEL</span><div class="trk-dial">' + ticksSmall + '<div class="trk-cap" id="trAccCap"></div></div></div>' +
      '<div style="flex:1;display:flex;align-items:center"><span id="vTrAcc" class="tr-acc-val" style="font-size:.48rem;font-family:ui-monospace,monospace;font-weight:900;color:#f2c96b">' + trAccent + '%</span></div>' +
      '<div class="tr-tag">ACCENT</div>';
    sBox.appendChild(accStrip);
    const ak = accStrip.querySelector('#trAccKnob');
    if(ak) bindTrKnob(ak, 0, 100, 65, ()=>trAccent, v=>setTrAccent(v));

    TR_TRACKS.forEach((tr, ti)=>{
      const stp = document.createElement('div');
      stp.className = 'tr-strip' + (ti === trSel ? ' sel' : '');
      const nm = tr.n808;
      const lbl2 = (tr.id==='SD' ? 'TONE' : (tr.id==='LT'||tr.id==='MT'||tr.id==='HT' ? 'TUNING' : 'TONE'));
      const lbl3 = (tr.id==='SD') ? 'SNAPPY' : 'DECAY';
      const hasAlt = !!tr.altLbl;
      const midHtml = hasAlt
        ? (mkKnobHtml(lbl2, 'tone', tr.tone) +
           '<div class="tr-tag alt-top ' + (tr.alt ? 'on' : 'dim') + '" data-alt="1" title="Basculer vers ' + tr.altLbl + '">' + tr.altLbl + '</div>' +
           '<div class="tr-altsw ' + (tr.alt ? 'is-alt' : '') + '" data-altsw="1" title="Switch ' + tr.altLbl + ' / ' + nm + '"></div>' +
           '<div class="tr-tag ' + (tr.alt ? 'dim' : '') + '" data-alt="0">' + nm + '</div>')
        : (mkKnobHtml(lbl2, 'tone', tr.tone) +
           mkKnobHtml(lbl3, 'decay', tr.decay) +
           '<div class="tr-tag">' + nm + '</div>');
      stp.innerHTML =
        '<div class="tr-strip-top"><span class="inst-led" id="iled_' + ti + '"></span></div>' +
        mkKnobHtml('LEVEL', 'level', tr.level, 'org') +
        midHtml;
      stp.onclick = ()=>{ trSel = ti; renderTrUI(); trigDrumWithEsp(ti); };
      const sw = stp.querySelector('[data-altsw]');
      if(sw) sw.onclick = e=>{ e.stopPropagation(); tr.alt = !tr.alt; trSel = ti; renderTrUI(); pushTrToEsp(); trigDrumWithEsp(ti); };
      stp.querySelectorAll('[data-alt]').forEach(tag=>{
        tag.onclick = e=>{ e.stopPropagation(); tr.alt = (tag.dataset.alt === '1'); trSel = ti; renderTrUI(); pushTrToEsp(); trigDrumWithEsp(ti); };
      });
      wireTrackKnobs(stp, tr);
      sBox.appendChild(stp);
    });
  }
  syncTrMasterKnobs();

  // 2. Les 16 gros pads TR-808/909 (3 états : 0=OFF -> 1=ON LED rouge -> 2=ACCENT LED blanche)
  const cur = TR_TRACKS[trSel];
  const pads = document.getElementById('trPads'); pads.innerHTML = '';
  for(let s=0;s<16;s++){
    const d = document.createElement('div');
    const grp = 'g'+(Math.floor(s/4)+1);
    const stVal = cur.pat[s] || 0;
    d.className = 'tpad ' + grp + (stVal===1 ? ' on' : (stVal===2 ? ' acc' : ''));
    d.id = 'tpad_' + s;
    d.innerHTML = '<span class="pled"></span><span class="num">' + (s+1) + '</span>';
    d.onclick = ()=>{
      cur.pat[s] = ((cur.pat[s] || 0) + 1) % 3;
      const v = cur.pat[s];
      d.classList.toggle('on', v===1);
      d.classList.toggle('acc', v===2);
      const md = document.getElementById('md_' + trSel + '_' + s);
      if(md){ md.classList.toggle('on', v===1); md.classList.toggle('acc', v===2); }
      pushTrToEsp();
      scheduleAutoSaveBank();
    };
    pads.appendChild(d);
  }
  // 3. Mini vue globale 10×16
  const mini = document.getElementById('trMini'); mini.innerHTML = '';
  TR_TRACKS.forEach((tr,ti)=>{
    const r = document.createElement('div'); r.className='tr-mini-row' + (tr.muted ? ' muted' : '');
    const lb = document.createElement('div'); lb.className='tr-mini-lbl'; lb.textContent=tr.id;
    lb.title = 'Cliquer pour Muter / Démuter ' + tr.id;
    lb.onclick=()=>{ tr.muted = !tr.muted; r.classList.toggle('muted', !!tr.muted); pushTrToEsp(); };
    r.appendChild(lb);
    for(let s=0;s<16;s++){
      const c = document.createElement('div');
      const v = tr.pat[s] || 0;
      c.className = 'tr-mini-dot' + (v===1 ? ' on' : (v===2 ? ' acc' : ''));
      c.id = 'md_' + ti + '_' + s;
      c.onclick = ()=>{
        tr.pat[s] = ((tr.pat[s] || 0) + 1) % 3;
        const nv = tr.pat[s];
        c.classList.toggle('on', nv===1); c.classList.toggle('acc', nv===2);
        if(ti===trSel){
          const tp=document.getElementById('tpad_' + s);
          if(tp){ tp.classList.toggle('on',nv===1); tp.classList.toggle('acc',nv===2); }
        }
        pushTrToEsp();
        scheduleAutoSaveBank();
      };
      r.appendChild(c);
    }
    mini.appendChild(r);
  });
}
function toggleTrMini(){
  const w = document.getElementById('trMiniWrap');
  const b = document.getElementById('btnTrMiniFold');
  if(!w) return;
  const col = w.classList.toggle('collapsed');
  if(b) b.textContent = col ? '▸' : '▾';
  applyFsScale();
}
renderTrUI();

let trTimer=null, trStep=0;
function freeOnEnd(src, outNode, onEnd){
  src.onended = ()=>{
    src.onended = null;
    if(onEnd) try{ onEnd(); }catch(e){}
    try{ outNode.disconnect(); }catch(e){}
    try{ src.disconnect(); }catch(e){}
  };
}
function trigDrum(tr, when, isAcc){
  if(!st.webAudio) return;
  if(tr.muted && when !== undefined) return;
  ensureAudio();
  // Mini-lookahead 12 ms en clic live pour qu'aucun son ultra-sec (RimShot 14 ms / CH 35 ms) ne soit jamais avalé par le buffer audio !
  const now = (when !== undefined) ? when : (ctx.currentTime + 0.012);
  const out = mixBus.tr.input;
  const accMult = isAcc ? (1.0 + (trAccent / 100) * 0.72) : 0.85;
  // Headroom propre (-4.5 dB) pour que le Master Bus Compressor respire et pompe sans saturer à 100% !
  const vol = (tr.level/100) * 0.76 * accMult;
  if(vol <= 0.005) return;
  const t = tr.tone/100, d = tr.decay/100;
  const is909 = (trModel === '909');

  if(tr.id === "BD"){
    // Sidechain Kick : baisse brièvement Synthé et/ou TB-303 à chaque coup de grosse caisse !
    if(mixer.scDepth > 0 && mixBus){
      const scAmt = mixer.scDepth / 100;
      const floor = Math.max(0.05, 1.0 - scAmt * 0.92);
      const relSec = Math.max(0.05, mixer.scRel / 1000);
      if(mixer.scSynth && mixBus.synth && mixBus.synth.duck){
        const sg = mixBus.synth.duck.gain;
        sg.cancelScheduledValues(now);
        sg.setValueAtTime(1.0, now);
        sg.linearRampToValueAtTime(floor, now + 0.010);
        sg.linearRampToValueAtTime(1.0, now + 0.028 + relSec);
      }
      if(mixer.scTb && mixBus.tb && mixBus.tb.duck){
        const tg = mixBus.tb.duck.gain;
        tg.cancelScheduledValues(now);
        tg.setValueAtTime(1.0, now);
        tg.linearRampToValueAtTime(floor, now + 0.010);
        tg.linearRampToValueAtTime(1.0, now + 0.028 + relSec);
      }
      if(!document.hidden){
        const mxPane = document.getElementById('mixer');
        if(mxPane && mxPane.classList.contains('active')){
          const delayMs = Math.max(0, (now - ctx.currentTime) * 1000);
          setTimeout(()=>{
            const led = document.getElementById('scLed');
            if(!led) return;
            led.classList.add('pump');
            if(_scLedTimer) clearTimeout(_scLedTimer);
            _scLedTimer = setTimeout(()=>led.classList.remove('pump'), Math.min(180, Math.round(mixer.scRel * 0.6)));
          }, delayMs);
        }
      }
    }
    const o = ctx.createOscillator(), g = ctx.createGain();
    const atkAmt = ((tr.extra !== undefined ? tr.extra : 55) / 100);
    // Plage 909 authentique : TUNE 38..105 Hz, DECAY 70..750 ms, ATTACK = clic batte 2.6 kHz + pic de pitch
    const fStart = is909 ? (150 + t*190 + atkAmt*140) : (122 + t*55);
    const fEnd   = is909 ? (38 + t*66)                : (42 + t*18);
    const dur    = is909 ? (0.07 + d*0.68)            : (0.18 + d*0.68);
    o.frequency.setValueAtTime(fStart, now);
    o.frequency.exponentialRampToValueAtTime(fEnd, now + (is909 ? (0.032 + d*0.035) : 0.085));
    g.gain.setValueAtTime(vol * (is909 ? 1.08 : 0.95), now);
    g.gain.exponentialRampToValueAtTime(0.001, now + dur);
    if(is909){
      const shp = ctx.createWaveShaper(); shp.curve = makeOverloadCurve(32);
      o.connect(shp); shp.connect(g);
    } else {
      o.connect(g);
    }
    g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now + dur + 0.03);
    if(is909 && atkAmt > 0.02){
      // Vrai clic de batte 909 bien audible : hold 3 ms + decay 22 ms, gain compensé pour bandpass !
      const n = ctx.createBufferSource(); n.buffer = noiseBuf;
      const bp = ctx.createBiquadFilter(); bp.type='bandpass'; bp.frequency.value = 1600 + atkAmt * 1800; bp.Q.value = 1.2;
      const ng = ctx.createGain();
      const cAmp = vol * atkAmt * 3.4;
      ng.gain.setValueAtTime(cAmp, now);
      ng.gain.setValueAtTime(cAmp, now + 0.003);
      ng.gain.exponentialRampToValueAtTime(0.005, now + 0.025);
      ng.gain.linearRampToValueAtTime(0.0001, now + 0.030);
      n.connect(bp); bp.connect(ng); ng.connect(out); freeOnEnd(n, ng); n.start(now); n.stop(now + 0.07);
    }
  } else if(tr.id === "SD"){
    // Plage 909 authentique : TUNE (corps 145..320 Hz), TONE (durée 40..420 ms + filtre 1.8..9.5 kHz), SNAPPY (niveau bruit 0..100%)
    const sdTone = (is909 && tr.extra !== undefined) ? (tr.extra / 100) : 0.55;
    const o = ctx.createOscillator(), og = ctx.createGain();
    o.type = 'triangle';
    const f1 = is909 ? (145 + t * 175) : (172 + (t - 0.5) * 70);
    const f2 = is909 ? (230 + t * 260) : (345 + (t - 0.5) * 110);
    o.frequency.setValueAtTime(f1, now);
    o.frequency.exponentialRampToValueAtTime(f1 * 0.72, now+0.055);
    og.gain.setValueAtTime(vol*1.05, now); og.gain.exponentialRampToValueAtTime(0.001, now+0.11);
    o.connect(og); og.connect(out); freeOnEnd(o, og); o.start(now); o.stop(now+0.14);
    const o2 = ctx.createOscillator(), og2 = ctx.createGain();
    o2.type = 'sine';
    o2.frequency.setValueAtTime(f2, now);
    o2.frequency.exponentialRampToValueAtTime(f2 * 0.75, now+0.048);
    og2.gain.setValueAtTime(vol*(is909?0.48:0.65), now); og2.gain.exponentialRampToValueAtTime(0.001, now+0.085);
    o2.connect(og2); og2.connect(out); freeOnEnd(o2, og2); o2.start(now); o2.stop(now+0.11);

    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = is909 ? (900 + sdTone * 1900) : 1200;
    const lp = ctx.createBiquadFilter(); lp.type='lowpass';  lp.frequency.value = is909 ? (1800 + sdTone * 8200) : 5400;
    const pk = ctx.createBiquadFilter(); pk.type='peaking';  pk.frequency.value = 3550; pk.Q.value = 1.1; pk.gain.value = 5;
    const ng = ctx.createGain();
    const sDur = is909 ? (0.040 + sdTone * 0.38) : (0.085 + d * 0.18);
    const nAmp = is909 ? (vol * Math.max(0.001, d * 2.4)) : (vol * (0.65 + d * 0.95));
    ng.gain.setValueAtTime(nAmp, now); ng.gain.exponentialRampToValueAtTime(0.001, now + sDur);
    n.connect(hp); hp.connect(lp); lp.connect(pk); pk.connect(ng); ng.connect(out); freeOnEnd(n, ng); n.start(now); n.stop(now + Math.max(0.08, sDur + 0.03));
  } else if(tr.id === "LT" || tr.id === "MT" || tr.id === "HT"){
    const o = ctx.createOscillator(), g = ctx.createGain();
    if(tr.alt){
      // Calibré A/B TR-808 Congas : LC 194 Hz (184ms), MC 258 Hz (94ms), HC 388 Hz (84ms), niveau aligné sur BD
      const base = (tr.id==="LT") ? 194 : (tr.id==="MT" ? 258 : 388);
      const f0 = base * (0.78 + t * 0.44);
      const dur = (tr.id==="LT" ? 0.20 : 0.13) + d * 0.20;
      o.frequency.setValueAtTime(f0 * 1.15, now); o.frequency.exponentialRampToValueAtTime(f0 * 0.92, now + 0.038);
      g.gain.setValueAtTime(vol * 1.28, now); g.gain.exponentialRampToValueAtTime(0.001, now + dur);
      o.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now + dur + 0.03);
    } else {
      // Calibré A/B : 808 Toms = 86 / 129 / 172 Hz | 909 Toms = 129 / 151 / 194 Hz (decay plus long en 909)
      const base = (tr.id==="LT") ? (is909?129:86) : (tr.id==="MT" ? (is909?151:129) : (is909?194:172));
      const f0 = base * (0.76 + t * 0.48);
      const dur = is909 ? ((tr.id==="LT" ? 0.28 : 0.22) + d * 0.28) : ((tr.id==="LT" ? 0.22 : 0.14) + d * 0.24);
      o.frequency.setValueAtTime(f0 * 1.25, now); o.frequency.exponentialRampToValueAtTime(f0 * 0.72, now+dur);
      g.gain.setValueAtTime(vol * 1.24, now); g.gain.exponentialRampToValueAtTime(0.001, now+dur);
      o.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now+dur+0.03);
    }
  } else if(tr.id === "RS"){
    if(tr.alt && !is909){
      // Calibré A/B TR-808 Claves : 2412 Hz boisé sec (+7 dB vs précédent)
      const o = ctx.createOscillator(), g = ctx.createGain();
      o.type = 'sine';
      o.frequency.setValueAtTime(2412 * (0.88 + t * 0.24), now);
      const dur = 0.035 + d * 0.030;
      const amp = vol * 1.75;
      g.gain.setValueAtTime(amp, now);
      g.gain.exponentialRampToValueAtTime(Math.max(0.008, amp * 0.02), now + dur);
      g.gain.linearRampToValueAtTime(0.0001, now + dur + 0.008);
      o.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now + Math.max(0.08, dur + 0.02));
    } else if(is909){
      // Calibré A/B TR-909 RimShot (RIM127.WAV) : 215 Hz + 452 Hz + 904 Hz boisé, T-20dB 29 ms !
      const o1 = ctx.createOscillator(), o2 = ctx.createOscillator(), o3 = ctx.createOscillator();
      o1.type = 'triangle'; o1.frequency.setValueAtTime(215, now);
      o2.type = 'triangle'; o2.frequency.setValueAtTime(452, now);
      o3.type = 'sine';     o3.frequency.setValueAtTime(904, now);
      const g2 = ctx.createGain(); g2.gain.value = 0.65;
      const g3 = ctx.createGain(); g3.gain.value = 0.40;
      const shp = ctx.createWaveShaper(); shp.curve = makeAsymOverloadCurve(40);
      const g = ctx.createGain();
      const dur = 0.032 + d * 0.020;
      const amp = vol * 2.30;
      g.gain.setValueAtTime(amp, now);
      g.gain.exponentialRampToValueAtTime(0.008, now + dur);
      g.gain.linearRampToValueAtTime(0.0001, now + dur + 0.006);
      o1.connect(shp); o2.connect(g2); g2.connect(shp); o3.connect(g3); g3.connect(shp);
      shp.connect(g); g.connect(out); freeOnEnd(o1, g);
      o1.start(now); o2.start(now); o3.start(now);
      o1.stop(now + 0.08); o2.stop(now + 0.08); o3.stop(now + 0.08);
    } else {
      // Calibré A/B sur RS.WAV : corps 474 Hz (0 dB) + 1723 Hz sinus (-6 dB) -> saturation douce + clac 14 ms (osc stoppé à 80 ms -> jamais avalé par le Pi !)
      const o1 = ctx.createOscillator(), o2 = ctx.createOscillator();
      const mult = 0.85 + t * 0.30;
      o1.type = 'triangle'; o1.frequency.setValueAtTime(474 * mult, now);
      o2.type = 'sine';     o2.frequency.setValueAtTime(1723 * mult, now);
      const g1 = ctx.createGain(); g1.gain.value = 1.0;
      const g2 = ctx.createGain(); g2.gain.value = 0.50;
      const shp = ctx.createWaveShaper(); shp.curve = makeAsymOverloadCurve(45);
      const hp = ctx.createBiquadFilter(); hp.type = 'highpass'; hp.frequency.value = 280;
      const lp = ctx.createBiquadFilter(); lp.type = 'lowpass';  lp.frequency.value = 3400;
      const g = ctx.createGain();
      const hold = 0.003;
      const dur = 0.014 + d * 0.014;
      const amp = vol * 1.85;
      g.gain.setValueAtTime(amp, now);
      g.gain.setValueAtTime(amp, now + hold);
      g.gain.exponentialRampToValueAtTime(0.006, now + hold + dur);
      g.gain.linearRampToValueAtTime(0.0001, now + hold + dur + 0.004);
      o1.connect(g1); g1.connect(shp); o2.connect(g2); g2.connect(shp);
      shp.connect(hp); hp.connect(lp); lp.connect(g); g.connect(out);
      freeOnEnd(o1, g);
      o1.start(now); o2.start(now); o1.stop(now + 0.08); o2.stop(now + 0.08);
    }
  } else if(tr.id === "CP"){
    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    if(tr.alt){
      // Calibré A/B TR-808 Maracas : Cent 11.3 kHz, T-20dB 29 ms, +20 dB pour compenser la perte du HPF 7.2 kHz !
      const hp = ctx.createBiquadFilter(); hp.type = 'highpass'; hp.frequency.value = 7200 + t * 2200;
      const pk = ctx.createBiquadFilter(); pk.type = 'peaking'; pk.frequency.value = 10700; pk.Q.value = 1.5; pk.gain.value = 7;
      const g = ctx.createGain();
      const dur = 0.036 + d * 0.040;
      const amp = vol * 4.8;
      g.gain.setValueAtTime(0.001, now);
      g.gain.linearRampToValueAtTime(amp, now + 0.006);
      g.gain.exponentialRampToValueAtTime(0.005, now + dur);
      g.gain.linearRampToValueAtTime(0.0001, now + dur + 0.006);
      n.connect(hp); hp.connect(pk); pk.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now + Math.max(0.09, dur + 0.02));
    } else {
      // Calibré A/B TR-808 HandClap : +18 dB pour compenser la perte RMS du bandpass Q=1.65 !
      const bp = ctx.createBiquadFilter(); bp.type='bandpass'; bp.frequency.value = is909 ? 1180 : 1280; bp.Q.value = 1.65;
      const g = ctx.createGain();
      const dur = (is909 ? 0.075 : 0.11) + d * 0.18;
      const amp = vol * 3.8;
      g.gain.setValueAtTime(0.001, now);
      [0, 0.011, 0.022].forEach(off=>{ g.gain.setValueAtTime(amp*0.92, now+off); g.gain.exponentialRampToValueAtTime(0.14*amp, now+off+0.009); });
      g.gain.setValueAtTime(amp, now+0.030);
      g.gain.exponentialRampToValueAtTime(0.001, now+0.030+dur);
      n.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now+0.05+dur);
    }
  } else if(tr.id === "CB"){
    if(is909){
      // Calibré A/B TR-909 Ride (RIDED8.WAV) : Cent 11.9 kHz, pics 5.1 kHz + 13.1 kHz, +3 dB
      const n = ctx.createBufferSource(); n.buffer = metal808Buf || noiseBuf; n.loop = true;
      const hp = ctx.createBiquadFilter(); hp.type = 'highpass'; hp.frequency.value = 5400 + t * 1800;
      const pk1 = ctx.createBiquadFilter(); pk1.type = 'peaking'; pk1.frequency.value = 5100 + t * 600; pk1.Q.value = 2.4; pk1.gain.value = 7;
      const pk2 = ctx.createBiquadFilter(); pk2.type = 'highshelf'; pk2.frequency.value = 10500; pk2.gain.value = 9;
      const g = ctx.createGain();
      const dur = 0.42 + d * 0.78;
      g.gain.setValueAtTime(vol * 1.55, now); g.gain.exponentialRampToValueAtTime(0.001, now + dur);
      n.connect(hp); hp.connect(pk1); pk1.connect(pk2); pk2.connect(g); g.connect(out);
      freeOnEnd(n, g); n.start(now); n.stop(now + dur + 0.03);
    } else {
      // Calibré A/B TR-808 Cowbell : 560 Hz + 818 Hz (+3 dB)
      const o1=ctx.createOscillator(), o2=ctx.createOscillator(), bp=ctx.createBiquadFilter(), g=ctx.createGain();
      o1.type='square'; o2.type='square';
      const mult = 0.88 + t*0.24;
      o1.frequency.value = 560*mult; o2.frequency.value = 818*mult;
      bp.type='bandpass'; bp.frequency.value=880; bp.Q.value=2.1;
      const dur = 0.085 + d*0.28;
      g.gain.setValueAtTime(vol*0.88, now); g.gain.exponentialRampToValueAtTime(0.001, now+dur);
      o1.connect(bp); o2.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(o1, g);
      o1.start(now); o2.start(now); o1.stop(now+dur+0.03); o2.stop(now+dur+0.03);
    }
  } else if(tr.id === "CY"){
    // Calibré A/B : 808 Cymbal & 909 Crash (métallique net, zéro wash continu !)
    const n = ctx.createBufferSource(); n.buffer = metal808Buf || noiseBuf; n.loop = true;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = (is909 ? 4800 : 5000) + t*1600;
    const bp = ctx.createBiquadFilter(); bp.type='peaking'; bp.frequency.value = is909 ? 5880 : 6700; bp.Q.value = 2.0; bp.gain.value = 7;
    const g = ctx.createGain();
    const dur = (is909 ? 0.34 : 0.42) + d * 0.78;
    g.gain.setValueAtTime(vol * (is909 ? 1.05 : 1.22), now);
    g.gain.exponentialRampToValueAtTime(0.001, now + dur);
    n.connect(hp); hp.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now + dur + 0.03);
  } else if(tr.id === "OH" || tr.id === "CH"){
    // Calibré A/B : OH 909 métallique & plus sec (0.11..0.35 s) pour éviter tout wash sur House 909 !
    if(tr.id === "CH" && activeOh){
      try{
        cancelFrom(activeOh.g.gain, now);
        activeOh.g.gain.setTargetAtTime(0.0001, now, 0.002);
        activeOh.g.gain.setValueAtTime(0.0, now + 0.016);
      }catch(e){}
      activeOh = null;
    }
    const n = ctx.createBufferSource(); n.buffer = metal808Buf || noiseBuf; n.loop = true;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = (is909 ? 6200 : 4800) + t*1800;
    const pk = ctx.createBiquadFilter(); pk.type='peaking'; pk.frequency.value = is909 ? 7600 : 6700; pk.Q.value = 2.2; pk.gain.value = 8;
    const g = ctx.createGain();
    const dur = (tr.id==="OH") ? (is909 ? (0.11 + d*0.24) : (0.16 + d*0.38)) : (0.045 + d*0.070);
    const amp = vol * (tr.id==="CH" ? (is909 ? 2.5 : 2.9) : (is909 ? 1.25 : 1.70));
    g.gain.setValueAtTime(amp, now);
    g.gain.exponentialRampToValueAtTime(Math.max(0.008, amp * 0.03), now + dur);
    g.gain.linearRampToValueAtTime(0.0001, now + dur + 0.010);
    n.connect(hp); hp.connect(pk); pk.connect(g); g.connect(out);
    freeOnEnd(n, g, tr.id === "OH" ? ()=>{ if(activeOh && activeOh.n === n) activeOh = null; } : null);
    n.start(now); n.stop(now + Math.max(0.09, dur + 0.02));
    if(tr.id === "OH") activeOh = { n, g };
  }
}

// --- ROLAND TB-303 BASS LINE (Synchro Master Clock avec TR-808/909) ---
const TB_NOTES = ["—","C","C#","D","D#","E","F","F#","G","G#","A","A#","B"];
let tbPlay = 0;
let tb = { wave:"sawtooth", tune:0, cutoff:520, reso:76, envMod:78, decay:240, accent:75, drive:45, vol:75 };
// Chaque pas : n (0=silence, 1..12=C..B), o (-1,0,+1 octave), a (accent), s (slide)
let tbSteps = [
  {n:1,o:0,a:1,s:0}, {n:1,o:0,a:0,s:1}, {n:1,o:1,a:0,s:0}, {n:0,o:0,a:0,s:0},
  {n:4,o:0,a:1,s:1}, {n:6,o:0,a:0,s:0}, {n:1,o:0,a:0,s:0}, {n:8,o:0,a:1,s:1},
  {n:1,o:0,a:0,s:0}, {n:0,o:0,a:0,s:0}, {n:11,o:0,a:1,s:0},{n:8,o:0,a:0,s:1},
  {n:6,o:0,a:0,s:0}, {n:4,o:0,a:1,s:0}, {n:1,o:1,a:0,s:1}, {n:8,o:0,a:0,s:0}
];
const TB_PRESETS = {
  acid1:   {w:"sawtooth",cut:520, res:76,env:78,dec:240,acc:75,drv:45, st:[{n:1,o:0,a:1,s:0},{n:1,o:0,a:0,s:1},{n:1,o:1,a:0,s:0},{n:0,o:0,a:0,s:0},{n:4,o:0,a:1,s:1},{n:6,o:0,a:0,s:0},{n:1,o:0,a:0,s:0},{n:8,o:0,a:1,s:1},{n:1,o:0,a:0,s:0},{n:0,o:0,a:0,s:0},{n:11,o:0,a:1,s:0},{n:8,o:0,a:0,s:1},{n:6,o:0,a:0,s:0},{n:4,o:0,a:1,s:0},{n:1,o:1,a:0,s:1},{n:8,o:0,a:0,s:0}]},
  dafunk:  {w:"sawtooth",cut:680, res:74,env:84,dec:280,acc:85,drv:82, bpm:111, st:[{n:11,o:-1,a:0,s:0},{n:6,o:1,a:0,s:0},{n:3,o:0,a:0,s:1},{n:1,o:1,a:0,s:0},{n:11,o:0,a:1,s:1},{n:8,o:0,a:0,s:0},{n:7,o:-1,a:1,s:1},{n:9,o:0,a:0,s:0},{n:11,o:1,a:0,s:1},{n:10,o:-1,a:0,s:0},{n:1,o:1,a:0,s:1},{n:3,o:1,a:1,s:1},{n:6,o:0,a:0,s:0},{n:3,o:0,a:0,s:1},{n:6,o:-1,a:0,s:1},{n:4,o:0,a:0,s:1}]},
  phuture: {w:"sawtooth",cut:460, res:84,env:82,dec:210,acc:80,drv:55, st:[{n:10,o:0,a:1,s:0},{n:10,o:0,a:0,s:0},{n:10,o:1,a:1,s:1},{n:1,o:1,a:0,s:0},{n:10,o:0,a:0,s:0},{n:8,o:0,a:1,s:1},{n:5,o:0,a:0,s:0},{n:10,o:0,a:0,s:0},{n:10,o:0,a:1,s:0},{n:0,o:0,a:0,s:0},{n:1,o:1,a:1,s:1},{n:3,o:1,a:0,s:0},{n:10,o:0,a:0,s:1},{n:8,o:0,a:0,s:0},{n:5,o:0,a:1,s:0},{n:8,o:0,a:0,s:1}]},
  tekno:   {w:"square",  cut:580, res:80,env:85,dec:190,acc:82,drv:70, st:[{n:1,o:0,a:1,s:0},{n:1,o:0,a:0,s:0},{n:1,o:0,a:1,s:1},{n:1,o:1,a:0,s:0},{n:1,o:0,a:0,s:0},{n:4,o:0,a:1,s:1},{n:1,o:0,a:0,s:0},{n:8,o:0,a:1,s:0},{n:1,o:0,a:0,s:0},{n:1,o:1,a:1,s:1},{n:11,o:0,a:0,s:0},{n:8,o:0,a:0,s:1},{n:6,o:0,a:1,s:0},{n:1,o:0,a:0,s:0},{n:4,o:0,a:1,s:1},{n:1,o:0,a:0,s:0}]}
};

let tbSelStep = 0;
let tbAutoNext = true;
let tbVoice = null, tbAccCap = 0;

function tkValToNorm(el, val){
  const mn = +el.dataset.min, mx = +el.dataset.max;
  if(el.dataset.log){
    const a = Math.max(0.001, mn), b = Math.max(a + 0.001, mx);
    return Math.max(0, Math.min(1, Math.log(Math.max(a, val) / a) / Math.log(b / a)));
  }
  return Math.max(0, Math.min(1, (val - mn) / (mx - mn)));
}
function tkNormToVal(el, norm){
  const n = Math.max(0, Math.min(1, norm));
  const mn = +el.dataset.min, mx = +el.dataset.max;
  let v = el.dataset.log ? (mn * Math.pow(mx / mn, n)) : (mn + n * (mx - mn));
  return Math.round(v);
}
function makeTbTicksSvg(){
  let s = '<svg class="tk-ticks" viewBox="0 0 60 60">';
  for(let i = 0; i < 11; i++){
    const deg = -135 + (i / 10) * 270;
    const rad = (deg - 90) * Math.PI / 180;
    const major = (i === 0 || i === 5 || i === 10);
    const r1 = major ? 18.5 : 19.5, r2 = major ? 26.0 : 24.0;
    const x1 = (30 + Math.cos(rad) * r1).toFixed(1), y1 = (30 + Math.sin(rad) * r1).toFixed(1);
    const x2 = (30 + Math.cos(rad) * r2).toFixed(1), y2 = (30 + Math.sin(rad) * r2).toFixed(1);
    s += '<line x1="' + x1 + '" y1="' + y1 + '" x2="' + x2 + '" y2="' + y2 + '" stroke="#1e2228" stroke-width="' + (major ? '1.8' : '1.2') + '" stroke-linecap="round"/>';
  }
  return s + '</svg>';
}
function syncTbKnobs(){
  const vw = document.getElementById('vTbWav'); if(vw) vw.textContent = (tb.wave==='sawtooth'?'SAW':'SQR');
  const sw = document.getElementById('tbWavSw');
  if(sw){ sw.classList.toggle('is-saw', tb.wave==='sawtooth'); sw.classList.toggle('is-sqr', tb.wave==='square'); }
  const lblMap = {tune:'vTbTun', cutoff:'vTbCut', reso:'vTbRes', envMod:'vTbEnv', decay:'vTbDec', accent:'vTbAcc'};
  const sufMap = {tune:' st', cutoff:' Hz', reso:'%', envMod:'%', decay:' ms', accent:'%'};
  document.querySelectorAll('#tb303 .tk').forEach(el=>{
    const k = el.dataset.tk;
    const v = tb[k];
    const deg = -135 + tkValToNorm(el, v) * 270;
    const cap = el.querySelector('.tk-cap');
    if(cap) cap.style.transform = 'rotate(' + deg.toFixed(1) + 'deg)';
    const lb = document.getElementById(lblMap[k]);
    if(lb) lb.textContent = (k === 'tune' && v > 0 ? '+' : '') + v + sufMap[k];
  });
}
function initTbKnobs(){
  const lblMap = {tune:'vTbTun', cutoff:'vTbCut', reso:'vTbRes', envMod:'vTbEnv', decay:'vTbDec', accent:'vTbAcc'};
  const sufMap = {tune:' st', cutoff:' Hz', reso:'%', envMod:'%', decay:' ms', accent:'%'};
  document.querySelectorAll('#tb303 .tk').forEach(el=>{
    const dial = el.querySelector('.tk-dial');
    if(dial && !dial.querySelector('.tk-ticks')) dial.insertAdjacentHTML('afterbegin', makeTbTicksSvg());
    const k = el.dataset.tk;
    const applyVal = (val) => {
      if(val === tb[k]) return;
      setTbParam(k, val, lblMap[k], sufMap[k]);
      syncTbKnobs();
    };
    let startY = 0, startNorm = 0;
    el.addEventListener('pointerdown', e=>{
      e.preventDefault();
      try{ el.setPointerCapture(e.pointerId); }catch(err){}
      startY = e.clientY;
      startNorm = tkValToNorm(el, tb[k]);
      el.classList.add('dragging');
    });
    el.addEventListener('pointermove', e=>{
      if(!el.classList.contains('dragging')) return;
      const sens = (e.shiftKey ? 360 : 125) * fsScale;
      const norm = Math.max(0, Math.min(1, startNorm + (startY - e.clientY) / sens));
      applyVal(tkNormToVal(el, norm));
    });
    const stopDrag = ()=>el.classList.remove('dragging');
    el.addEventListener('pointerup', stopDrag);
    el.addEventListener('pointercancel', stopDrag);
    el.addEventListener('wheel', e=>{
      e.preventDefault();
      const step = e.shiftKey ? 0.01 : 0.035;
      const norm = Math.max(0, Math.min(1, tkValToNorm(el, tb[k]) + (e.deltaY < 0 ? step : -step)));
      applyVal(tkNormToVal(el, norm));
    }, { passive: false });
    const resetDef = ()=>{ if(el.dataset.def !== undefined) applyVal(+el.dataset.def); };
    el.addEventListener('dblclick', resetDef);
    if(el.dataset.def !== undefined) bindTouchDoubleTap(el, resetDef);
  });
}
function applyTbOscWave(osc, w){
  if(!osc) return;
  if(w === 'square' && tbSquareWave) osc.setPeriodicWave(tbSquareWave);
  else osc.type = w;
}
function setTbWave(w, fromSync){
  tb.wave = w;
  const vw = document.getElementById('vTbWav'); if(vw) vw.textContent = (w==='sawtooth'?'SAW':'SQR');
  const sw = document.getElementById('tbWavSw');
  if(sw){ sw.classList.toggle('is-saw', w==='sawtooth'); sw.classList.toggle('is-sqr', w==='square'); }
  if(tbVoice && tbVoice.osc) applyTbOscWave(tbVoice.osc, w);
  api('tbWave='+w);
  if(!fromSync) scheduleAutoSaveBank();
}
let tbTransposeOn = false, tbTransposeSt = 0;
const TB_TR_NAMES = ['A','A#','B','C','C#','D','D#','E','F','F#','G','G#','A2','A#2','B2','C2','C#2','D2','D#2','E2'];
function syncTbTransposeUI(){
  const btn = document.getElementById('btnTbTr');
  const lbl = document.getElementById('vTbTr');
  if(btn) btn.classList.toggle('on', tbTransposeOn);
  if(lbl){
    if(!tbTransposeOn){ lbl.textContent = 'OFF'; }
    else {
      const sign = tbTransposeSt > 0 ? '+' : '';
      const nm = TB_TR_NAMES[tbTransposeSt + 3] || '';
      lbl.textContent = sign + tbTransposeSt + ' st' + (nm ? ' (' + nm + ')' : '');
    }
  }
}
function toggleTbTranspose(){
  tbTransposeOn = !tbTransposeOn;
  if(!tbTransposeOn) tbTransposeSt = 0;
  syncTbTransposeUI();
  api('tb_tr=' + (tbTransposeOn ? tbTransposeSt : 'off'));
}
function resetTbTranspose(){
  tbTransposeSt = 0;
  syncTbTransposeUI();
  if(tbTransposeOn) api('tb_tr=0');
}
function applyTbTransposeFromKey(idx){
  if(!tbTransposeOn) return false;
  tbTransposeSt = idx - 3; // Touche 3 (C) = 0 st (tonalité d'origine du pattern 303)
  syncTbTransposeUI();
  api('tb_tr=' + tbTransposeSt);
  return true;
}
function setTbParam(k,v,lbl,suf){
  tb[k]=v; document.getElementById(lbl).textContent=v+suf;
  if(tbVoice && ctx){
    if(k==='cutoff'){
      smoothParam(tbVoice.f1.frequency, Math.max(80, v), 0.015);
      smoothParam(tbVoice.f2.frequency, Math.max(80, v), 0.015);
    } else if(k==='reso'){
      const q = (1.0 + (v/100)*13) * 0.65;
      smoothParam(tbVoice.f1.Q, q, 0.015);
      smoothParam(tbVoice.f2.Q, q, 0.015);
    }
  }
  api('tb_'+k+'='+v);
  scheduleAutoSaveBank();
}
let _tbSyncTimer = null;
function pushTbStepsToEsp(immediate){
  if(!canControlEsp()) return;
  scheduleOwnerSessionSave();
  if(_tbSyncTimer){ clearTimeout(_tbSyncTimer); _tbSyncTimer = null; }
  const sendNow = ()=>{
    _tbSyncTimer = null;
    if(!canControlEsp()) return;
    const enc = tbSteps.map(s=>tbBarMuted ? '0.0.0.0' : ((s.n||0)+'.'+(s.o||0)+'.'+(s.a?1:0)+'.'+(s.s?1:0))).join(',');
    fetch('/api/tb', {
      method:'POST',
      headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),
      body:'s='+encodeURIComponent(enc)
    }).then(r=>{
      if(r.status === 403) onEspControlLost();
    }).catch(()=>{});
  };
  if(immediate) sendNow();
  else _tbSyncTimer = setTimeout(sendNow, 110);
}
function pushTbKnobsToEsp(){
  api('tbWave='+tb.wave);
  ['tune','cutoff','reso','envMod','decay','accent'].forEach(k=>api('tb_'+k+'='+tb[k]));
}
function loadTbPreset(name, btn){
  const p = TB_PRESETS[name];
  tbSteps = p.st.map(x=>Object.assign({},x));
  tb.wave=p.w; tb.cutoff=p.cut; tb.reso=p.res; tb.envMod=p.env; tb.decay=p.dec; tb.accent=p.acc;
  if(p.drv){
    mixer.tb.drive = true; mixer.driveMode = 'disto'; mixer.drive = p.drv;
    api('mx_tb_drive=1'); api('mx_dm=disto'); api('mx_drive='+p.drv);
    syncMixerUI(); applyMixerAudio();
  }
  if(p.bpm){ document.getElementById('rBpm').value=p.bpm; setBpm(p.bpm); }
  syncTbKnobs();
  pushTbKnobsToEsp();
  pushTbStepsToEsp();
  document.querySelectorAll('#tb303 .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  renderTbSeq();
  scheduleAutoSaveBank();
}
function randomizeTb(){
  const scale = [1, 4, 6, 8, 11]; // Pentatonique mineure (C Eb F G Bb) — toujours musical !
  tbSteps = Array.from({length:16}, (_,i)=>({
    n: (Math.random() < 0.22 && i>0) ? 0 : scale[Math.floor(Math.random()*scale.length)],
    o: Math.random() < 0.25 ? 1 : (Math.random() < 0.15 ? -1 : 0),
    a: Math.random() < 0.35 ? 1 : 0,
    s: Math.random() < 0.30 ? 1 : 0
  }));
  document.querySelectorAll('#tb303 .preset-btn').forEach(b=>b.classList.remove('on'));
  renderTbSeq();
  pushTbStepsToEsp();
  scheduleAutoSaveBank();
}
function clearTb(btn){
  tbSteps = Array.from({length:16}, ()=>({n:0, o:0, a:0, s:0}));
  document.querySelectorAll('#tb303 .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  silenceTb();
  renderTbSeq();
  pushTbStepsToEsp();
  scheduleAutoSaveBank();
}
function toggleTbAutoNext(){
  tbAutoNext = !tbAutoNext;
  const b = document.getElementById('btnTbAutoNext');
  if(b) b.classList.toggle('on', tbAutoNext);
}
function syncTbKbdUI(){
  const s = tbSteps[tbSelStep] || {n:0,o:0,a:0,s:0};
  const lbl = document.getElementById('tbEditLbl');
  if(lbl) lbl.textContent = 'STEP ' + String(tbSelStep + 1).padStart(2, '0') + '/16';
  const rBtn = document.getElementById('tbRestBtn');
  if(rBtn) rBtn.classList.toggle('on', s.n === 0);
  document.querySelectorAll('#tb303 .tb-wkey, #tb303 .tb-bkey').forEach(el=>{
    const tn = +el.dataset.tn;
    const match = (tn === 13) ? (s.n === 1 && s.o === 1) : (s.n === tn && !(tn === 1 && s.o === 1));
    el.classList.toggle('on', match);
    const led = el.querySelector('.tb-led');
    if(led) led.classList.toggle('on', match);
  });
  [['tbm_dn', s.o < 0], ['tbm_up', s.o > 0], ['tbm_acc', !!s.a], ['tbm_sld', !!s.s]].forEach(([id, on])=>{
    const el = document.getElementById(id);
    if(el){
      el.classList.toggle('on', on);
      const led = el.querySelector('.tb-led');
      if(led) led.classList.toggle('on', on);
    }
  });
}
function tbSelectStep(idx){
  tbSelStep = ((idx % 16) + 16) % 16;
  document.querySelectorAll('#tbSeq .tb-step').forEach((el, i)=>el.classList.toggle('sel', i === tbSelStep));
  syncTbKbdUI();
}
function tbStepNav(delta){
  tbSelectStep(tbSelStep + delta);
}
function tbPressNote(noteVal, forceOct){
  const s = tbSteps[tbSelStep]; if(!s) return;
  s.n = noteVal;
  if(forceOct === 1) s.o = 1;
  else if(s.o === 1 && noteVal === 1 && forceOct === 0) s.o = 0;
  // Petite pré-écoute immédiate quand le séquenceur est à l'arrêt (s:0 forcé pour toujours couper proprement la note !)
  if(!tbPlay && st.webAudio) trigTbStep({ n: s.n, o: s.o, a: s.a, s: 0 }, 160);
  pushTbStepsToEsp();
  scheduleAutoSaveBank();
  if(tbAutoNext) tbSelStep = (tbSelStep + 1) % 16;
  renderTbSeq();
}
function tbPressRest(){
  const s = tbSteps[tbSelStep]; if(!s) return;
  s.n = 0;
  pushTbStepsToEsp();
  scheduleAutoSaveBank();
  if(tbAutoNext) tbSelStep = (tbSelStep + 1) % 16;
  renderTbSeq();
}
function tbToggleMod(which){
  const s = tbSteps[tbSelStep]; if(!s) return;
  if(which === 'dn') s.o = (s.o === -1) ? 0 : -1;
  else if(which === 'up') s.o = (s.o === 1) ? 0 : 1;
  else if(which === 'acc') s.a = s.a ? 0 : 1;
  else if(which === 'sld') s.s = s.s ? 0 : 1;
  pushTbStepsToEsp();
  scheduleAutoSaveBank();
  renderTbSeq();
}
function renderTbSeq(){
  const box = document.getElementById('tbSeq'); if(!box) return;
  box.innerHTML = '';
  tbSteps.forEach((s,i)=>{
    const d = document.createElement('div');
    d.className = 'tb-step' + (s.n===0 ? ' rest' : '') + (i===tbSelStep ? ' sel' : '');
    d.id = 'tb_st_' + i;
    d.onclick = ()=>tbSelectStep(i);
    const octCls = s.o>0 ? 'up' : (s.o<0 ? 'dn' : '');
    const octTxt = s.o>0 ? '+1' : (s.o<0 ? '-1' : '0');
    d.innerHTML =
      '<div class="tb-st-top"><span class="tb-snum">' + (i+1) + '</span><span class="tb-sled"></span></div>' +
      '<div class="tb-snote">' + (TB_NOTES[s.n] || '—') + '</div>' +
      '<div class="tb-st-badges">' +
        '<span class="tb-bdg a ' + (s.a?'on':'') + '">A</span>' +
        '<span class="tb-bdg s ' + (s.s?'on':'') + '">S</span>' +
        '<span class="tb-bdg o ' + octCls + '">' + octTxt + '</span>' +
      '</div>';
    box.appendChild(d);
  });
  syncTbKbdUI();
}
initTbKnobs();
syncTbKnobs();
renderTbSeq();

// Moteur WebAudio TB-303 persistant -> routé vers la tranche TB-303 du Mixer
function ensureTbVoice(){
  if(!st.webAudio) return null;
  ensureAudio();
  if(!tbVoice){
    const osc = ctx.createOscillator(); applyTbOscWave(osc, tb.wave); osc.frequency.value = 65.41;
    const f1 = ctx.createBiquadFilter(); f1.type='lowpass';
    const f2 = ctx.createBiquadFilter(); f2.type='lowpass';
    const vca = ctx.createGain(); vca.gain.value = 0;
    osc.connect(f1); f1.connect(f2); f2.connect(vca);
    vca.connect(mixBus.tb.input);
    osc.start();
    tbVoice = {osc, f1, f2, vca, prevSlide:false};
  }
  return tbVoice;
}
function trigTbStep(stepObj, stepMs, when){
  if(!st.webAudio) return;
  const v = ensureTbVoice(); if(!v) return;
  const now = (when !== undefined) ? when : ctx.currentTime;
  if(stepObj.n === 0){
    v.vca.gain.cancelScheduledValues(now);
    v.vca.gain.setTargetAtTime(0, now, 0.012);
    v.vca.gain.setValueAtTime(0, now + 0.09);
    v.prevSlide = false;
    tbAccCap *= 0.45;
    return;
  }
  // C2 = 65.41 Hz (base 303), décalé par octave + tuning + Key Transpose live
  const trOff = tbTransposeOn ? tbTransposeSt : 0;
  const midi = 36 + (stepObj.n - 1) + stepObj.o * 12 + tb.tune + trOff;
  const freq = 440 * Math.pow(2, (midi - 69) / 12);
  if(v._lastWave !== tb.wave){ applyTbOscWave(v.osc, tb.wave); v._lastWave = tb.wave; }
  v.osc.frequency.cancelScheduledValues(now);
  if(v.prevSlide){
    v.osc.frequency.setTargetAtTime(freq, now, 0.022); // Vrai slide 303 (~60 ms)
  } else {
    v.osc.frequency.setValueAtTime(freq, now);
  }

  // Circuit Accent "Wow" (condensateur C13 Roland : s'accumule légèrement sur accents consécutifs !)
  tbAccCap = stepObj.a ? Math.min(1.35, tbAccCap * 0.55 + 0.85) : (tbAccCap * 0.45);
  const accBoost = stepObj.a ? ((tb.accent / 100) * tbAccCap) : 0;
  const Q = (1.0 + (tb.reso / 100) * (13 + accBoost * 5.2)) * 0.65;
  if(v._lastQ === undefined || Math.abs(Q - v._lastQ) > 0.02){
    v.f1.Q.cancelScheduledValues(now); v.f2.Q.cancelScheduledValues(now);
    v.f1.Q.setValueAtTime(Q, now);     v.f2.Q.setValueAtTime(Q, now);
    v._lastQ = Q;
  }

  const baseCut = tb.cutoff;
  const envPeak = Math.min(14000, baseCut + (tb.envMod/100) * (4200 + accBoost * 4800));
  const decSec  = (tb.decay / 1000) * (stepObj.a ? 0.62 : 1.0); // Accent = decay plus nerveux
  if(!v.prevSlide){
    [v.f1, v.f2].forEach(fl=>{
      fl.frequency.cancelScheduledValues(now);
      fl.frequency.setValueAtTime(envPeak, now);
      fl.frequency.exponentialRampToValueAtTime(Math.max(80, baseCut), now + decSec);
    });
  }

  const amp = Math.min(0.75, 0.44 + accBoost * 0.24); // Volume TB-303 propre anti-clipping
  const gateSec = stepObj.s ? (stepMs/1000) * 1.15 : (stepMs/1000) * 0.55;
  v.vca.gain.cancelScheduledValues(now);
  v.vca.gain.linearRampToValueAtTime(amp, now + 0.006);
  if(!stepObj.s){
    v.vca.gain.setValueAtTime(amp, now + gateSec);
    v.vca.gain.linearRampToValueAtTime(0, now + gateSec + 0.045);
  }
  v.prevSlide = !!stepObj.s;
}
function silenceTb(atTime){
  if(tbVoice && ctx){
    const now = (typeof atTime === 'number' && atTime > ctx.currentTime) ? atTime : ctx.currentTime;
    tbVoice.vca.gain.cancelScheduledValues(now);
    tbVoice.vca.gain.setTargetAtTime(0, now, 0.012);
    tbVoice.vca.gain.setValueAtTime(0, now + 0.10);
    tbVoice.prevSlide = false;
  }
}

// --- BANQUES DE PATTERNS TR & 303 INDÉPENDANTES (A–H + BREAK) + MODE SONG v3 ---
const BANK_IDS = ['A','B','C','D','E','F','G','H'];
let activeTrBank = 'A', activeTbBank = 'A', playMode = 'pattern', songPos = 0;
let songBars = [{tr:'A',tb:null},{tr:'A',tb:'A'},{tr:'B',tb:'A'},{tr:'B',tb:'B'}];
let trBanks = {}, tbBanks = {};
let bankClipboard = null, bankClipSrc = '', bankClipType = '';
let _autoSaveTimer = null;

function snapshotTr(){
  return { trModel, trPats: TR_TRACKS.map(t=>t.pat.slice()) };
}
function snapshotTb(){
  return { tbSteps: tbSteps.map(s=>Object.assign({},s)), tb: Object.assign({}, tb) };
}
function normBar(b){
  if(typeof b === 'string') return { tr: b, tb: b };
  if(b && typeof b === 'object') return { tr: b.tr || null, tb: b.tb || null };
  return { tr: 'A', tb: 'A' };
}
function fmtBarPair(trId, tbId){
  return (trId || '—') + ' / ' + (tbId || '—');
}
function showSavedBadge(txt){
  const el = document.getElementById('bankSavedLbl');
  if(el) el.textContent = txt || ('✓ TR:' + (activeTrBank || '—') + ' · 303:' + (activeTbBank || '—'));
}
function scheduleAutoSaveBank(){
  if(playMode === 'song' && (st.trPlay || tbPlay)) return;
  if(_autoSaveTimer) clearTimeout(_autoSaveTimer);
  _autoSaveTimer = setTimeout(()=>{
    _autoSaveTimer = null;
    if(activeTrBank) trBanks[activeTrBank] = snapshotTr();
    if(activeTbBank) tbBanks[activeTbBank] = snapshotTb();
    persistRebirth();
    showSavedBadge('✓ TR:' + (activeTrBank || '—') + ' · 303:' + (activeTbBank || '—') + ' sauvé');
    renderSongBar();
  }, 250);
}
function applyTrBank(id, keepLive, opts){
  const deferUi = !!(opts && opts.deferUi);
  const immediateEsp = !!(opts && opts.immediateEsp);
  // Collage en mode Dupliquer TR (ou annulation propre si clic sur —)
  if(bankClipboard && bankClipType === 'tr' && !keepLive){
    if(!id){ cancelCopyBank(); return; }
    trBanks[id] = JSON.parse(JSON.stringify(bankClipboard));
    const src = bankClipSrc;
    bankClipboard = null; bankClipSrc = ''; bankClipType = '';
    persistRebirth();
    activeTrBank = id; trBarMuted = false;
    const b = trBanks[id];
    if(b.trModel && b.trModel !== trModel) setTrModel(b.trModel);
    if(b.trPats) TR_TRACKS.forEach((t,i)=>{ t.pat = b.trPats[i] ? b.trPats[i].slice() : Array(16).fill(0); });
    renderTrUI(); pushTrToEsp();
    showSavedBadge('✓ TR ' + src + ' → ' + id + ' copié !');
    renderSongBar();
    return;
  }
  if(!keepLive && activeTrBank && activeTrBank !== id){
    trBanks[activeTrBank] = snapshotTr();
    persistRebirth();
  }
  if(!id){
    activeTrBank = null; trBarMuted = true;
    pushTrToEsp(immediateEsp);
    if(!keepLive) showSavedBadge('✓ TR en silence (break)');
    if(!deferUi) renderSongBar();
    return;
  }
  trBarMuted = false;
  activeTrBank = id;
  if(trBanks[id]){
    const b = trBanks[id];
    if(b.trModel && b.trModel !== trModel){
      if(deferUi){ trModel = b.trModel; api('trModel=' + b.trModel); }
      else setTrModel(b.trModel);
    }
    if(b.trPats) TR_TRACKS.forEach((t,i)=>{ t.pat = b.trPats[i] ? b.trPats[i].slice() : Array(16).fill(0); });
    if(!deferUi) renderTrUI();
    pushTrToEsp(immediateEsp);
  } else if(!keepLive){
    trBanks[id] = snapshotTr();
    persistRebirth();
  }
  if(!keepLive) showSavedBadge('✓ TR:' + id + ' · 303:' + (activeTbBank || '—'));
  if(!deferUi) renderSongBar();
}
function applyTbBank(id, keepLiveKnobs, opts){
  const deferUi = !!(opts && opts.deferUi);
  const immediateEsp = !!(opts && opts.immediateEsp);
  const stepTime = opts ? opts.stepTime : undefined;
  // Collage en mode Dupliquer 303 (ou annulation propre si clic sur —)
  if(bankClipboard && bankClipType === 'tb' && !keepLiveKnobs){
    if(!id){ cancelCopyBank(); return; }
    tbBanks[id] = JSON.parse(JSON.stringify(bankClipboard));
    const src = bankClipSrc;
    bankClipboard = null; bankClipSrc = ''; bankClipType = '';
    persistRebirth();
    activeTbBank = id; tbBarMuted = false;
    const b = tbBanks[id];
    if(b.tbSteps) tbSteps = b.tbSteps.map(s=>Object.assign({},s));
    if(b.tb){ Object.assign(tb, b.tb); syncTbKnobs(); pushTbKnobsToEsp(); }
    renderTbSeq(); pushTbStepsToEsp();
    showSavedBadge('✓ 303 ' + src + ' → ' + id + ' copié !');
    renderSongBar();
    return;
  }
  if(!keepLiveKnobs && activeTbBank && activeTbBank !== id){
    tbBanks[activeTbBank] = snapshotTb();
    persistRebirth();
  }
  if(!id){
    activeTbBank = null; tbBarMuted = true;
    silenceTb(stepTime); pushTbStepsToEsp(immediateEsp);
    if(!keepLiveKnobs) showSavedBadge('✓ 303 en silence (break)');
    if(!deferUi) renderSongBar();
    return;
  }
  tbBarMuted = false;
  activeTbBank = id;
  if(tbBanks[id]){
    const b = tbBanks[id];
    if(b.tbSteps) tbSteps = b.tbSteps.map(s=>Object.assign({},s));
    if(b.tb && !keepLiveKnobs){ Object.assign(tb, b.tb); syncTbKnobs(); pushTbKnobsToEsp(); }
    if(!deferUi) renderTbSeq();
    pushTbStepsToEsp(immediateEsp);
  } else if(!keepLiveKnobs){
    tbBanks[id] = snapshotTb();
    persistRebirth();
  }
  if(!keepLiveKnobs) showSavedBadge('✓ TR:' + (activeTrBank || '—') + ' · 303:' + id);
  if(!deferUi) renderSongBar();
}
function applySongBar(bar, keepLiveKnobs){
  const nb = normBar(bar);
  applyTrBank(nb.tr, keepLiveKnobs);
  applyTbBank(nb.tb, keepLiveKnobs);
}
function persistRebirth(){
  try{
    localStorage.setItem('stylo_rebirth_v2', JSON.stringify({
      version: 3, trBanks, tbBanks, songBars, activeTrBank, activeTbBank
    }));
  }catch(e){}
  scheduleOwnerSessionSave();
}
function migrateLegacyBanks(saved){
  const trB = {}, tbB = {};
  if(saved.banks){
    Object.keys(saved.banks).forEach(id=>{
      const b = saved.banks[id]; if(!b) return;
      trB[id] = { trModel: b.trModel || '808', trPats: b.trPats ? b.trPats.map(r=>r.slice()) : TR_TRACKS.map(t=>t.pat.slice()) };
      tbB[id] = { tbSteps: b.tbSteps ? b.tbSteps.map(s=>Object.assign({},s)) : tbSteps.map(s=>Object.assign({},s)), tb: b.tb ? Object.assign({}, b.tb) : Object.assign({}, tb) };
    });
  }
  const bars = (saved.songBars && saved.songBars.length) ? saved.songBars.map(normBar) : [{tr:'A',tb:'A'}];
  return { trBanks: trB, tbBanks: tbB, songBars: bars };
}
function initRebirthBanks(){
  let restored = false;
  try{
    const v2 = JSON.parse(localStorage.getItem('stylo_rebirth_v2') || 'null');
    if(v2 && v2.trBanks && v2.tbBanks){
      trBanks = v2.trBanks; tbBanks = v2.tbBanks;
      if(v2.songBars && v2.songBars.length) songBars = v2.songBars.map(normBar);
      if(v2.activeTrBank !== undefined) activeTrBank = v2.activeTrBank;
      if(v2.activeTbBank !== undefined) activeTbBank = v2.activeTbBank;
      restored = true;
    } else {
      const v1 = JSON.parse(localStorage.getItem('stylo_rebirth_v1') || 'null');
      if(v1 && v1.banks){
        const m = migrateLegacyBanks(v1);
        trBanks = m.trBanks; tbBanks = m.tbBanks; songBars = m.songBars;
        restored = true;
      }
    }
  }catch(e){}
  if(!trBanks.A) trBanks.A = snapshotTr();
  if(!trBanks.B) trBanks.B = { trModel: '909', trPats: TR_PRESETS.house.p.map(r=>r.slice()) };
  if(!tbBanks.A) tbBanks.A = snapshotTb();
  if(!tbBanks.B) tbBanks.B = {
    tbSteps: TB_PRESETS.dafunk.st.map(s=>Object.assign({},s)),
    tb: Object.assign({}, tb, {wave:'sawtooth',cutoff:680,reso:72,envMod:84,decay:280,accent:85,drive:82})
  };
  if(restored){
    if(activeTrBank && trBanks[activeTrBank]){
      trBarMuted = false;
      const b = trBanks[activeTrBank];
      if(b.trModel && b.trModel !== trModel) setTrModel(b.trModel);
      if(b.trPats) TR_TRACKS.forEach((t,i)=>{ if(b.trPats[i]) t.pat = b.trPats[i].slice(); });
      renderTrUI(); pushTrToEsp();
    } else if(!activeTrBank){
      trBarMuted = true;
    }
    if(activeTbBank && tbBanks[activeTbBank]){
      tbBarMuted = false;
      const b = tbBanks[activeTbBank];
      if(b.tbSteps) tbSteps = b.tbSteps.map(s=>Object.assign({},s));
      if(b.tb){ Object.assign(tb, b.tb); syncTbKnobs(); pushTbKnobsToEsp(); }
      renderTbSeq(); pushTbStepsToEsp();
    } else if(!activeTbBank){
      tbBarMuted = true;
    }
  }
  renderSongBar();
  renderMemSessions();
}
function saveCurrentBank(){
  if(activeTrBank) trBanks[activeTrBank] = snapshotTr();
  if(activeTbBank) tbBanks[activeTbBank] = snapshotTb();
  persistRebirth();
  showSavedBadge('✓ TR:' + (activeTrBank || '—') + ' · 303:' + (activeTbBank || '—') + ' sauvé');
  renderSongBar();
}
function startCopyBank(which){
  if(bankClipboard && bankClipType === which){ cancelCopyBank(); return; }
  const srcId = (which === 'tr') ? activeTrBank : activeTbBank;
  if(!srcId){ showSavedBadge('Sélectionne d\'abord un pattern A–H à dupliquer'); return; }
  if(which === 'tr'){
    trBanks[srcId] = snapshotTr();
    bankClipboard = JSON.parse(JSON.stringify(trBanks[srcId]));
  } else {
    tbBanks[srcId] = snapshotTb();
    bankClipboard = JSON.parse(JSON.stringify(tbBanks[srcId]));
  }
  bankClipSrc = srcId; bankClipType = which;
  renderSongBar();
}
function cancelCopyBank(){
  bankClipboard = null; bankClipSrc = ''; bankClipType = '';
  renderSongBar();
}
function addBarToSong(){
  if(activeTrBank) trBanks[activeTrBank] = snapshotTr();
  if(activeTbBank) tbBanks[activeTbBank] = snapshotTb();
  songBars.push({ tr: activeTrBank, tb: activeTbBank });
  persistRebirth();
  renderSongBar();
}
function doubleSong(){
  if(songBars.length >= 32) return;
  const copy = songBars.map(b=>({ tr: b.tr, tb: b.tb }));
  songBars = songBars.concat(copy).slice(0, 32);
  persistRebirth();
  renderSongBar();
}
function clearSong(){
  songBars = [{ tr: activeTrBank, tb: activeTbBank }];
  songPos = 0;
  persistRebirth();
  renderSongBar();
}
function removeSongBar(idx){
  if(songBars.length <= 1) return;
  songBars.splice(idx, 1);
  if(songPos >= songBars.length) songPos = 0;
  persistRebirth();
  renderSongBar();
}
function cycleSongBarPart(idx, which){
  const bar = songBars[idx]; if(!bar) return;
  const map = (which === 'tr') ? trBanks : tbBanks;
  const opts = BANK_IDS.filter(id => !!map[id]);
  opts.push(null);
  const cur = bar[which] || null;
  const pos = opts.indexOf(cur);
  bar[which] = opts[(pos + 1) % opts.length];
  if(playMode === 'song' && idx === songPos){
    if(which === 'tr') applyTrBank(bar.tr, true);
    else applyTbBank(bar.tb, true);
  }
  persistRebirth();
  renderSongBar();
}
function jumpSongBar(idx){
  songPos = idx;
  applySongBar(songBars[idx], playMode==='song');
  renderSongBar();
}
function buildFullSession(){
  if(activeTrBank) trBanks[activeTrBank] = snapshotTr();
  if(activeTbBank) tbBanks[activeTbBank] = snapshotTb();
  return {
    version: 3,
    savedAt: Date.now(),
    activeTab: activeTab,
    playMode: playMode,
    bpm: st.bpm,
    trShuffle, trAccent,
    trBanks: JSON.parse(JSON.stringify(trBanks)),
    tbBanks: JSON.parse(JSON.stringify(tbBanks)),
    songBars: songBars.map(b=>({ tr: b.tr, tb: b.tb })),
    activeTrBank, activeTbBank,
    stylo: { engine: st.engine, octave: st.octave, wave: st.wave, vibrato: st.vibrato, ledMode: st.ledMode },
    trKit: TR_TRACKS.map(t=>({ id:t.id, level:t.level, tone:t.tone, decay:t.decay, extra:(t.extra!==undefined?t.extra:55), alt:!!t.alt, muted:!!t.muted })),
    moog: Object.assign({}, moog),
    juno: Object.assign({}, juno),
    odyssey: Object.assign({}, arp),
    proone: Object.assign({}, po),
    arpMod: { on:arpMod.on, hold:arpMod.hold, chord:arpMod.chord, inv:arpMod.inv, octs:arpMod.octs, dir:arpMod.dir, div:arpMod.div, gate:arpMod.gate },
    mixer: JSON.parse(JSON.stringify(mixer)),
    tbTranspose: { on: tbTransposeOn, st: tbTransposeSt }
  };
}
function saveOwnerSessionNow(){
  if(_applyingSession || !canControlEsp()) return;
  try{ localStorage.setItem(OWNER_SESSION_KEY, JSON.stringify(buildFullSession())); }catch(e){}
}
function scheduleOwnerSessionSave(){
  if(_applyingSession || !canControlEsp()) return;
  if(_ownerSaveTimer) clearTimeout(_ownerSaveTimer);
  _ownerSaveTimer = setTimeout(()=>{
    _ownerSaveTimer = null;
    saveOwnerSessionNow();
  }, 650);
}
function restoreOwnerSessionIfAvailable(){
  try{
    const raw = localStorage.getItem(OWNER_SESSION_KEY);
    if(!raw) return false;
    const saved = JSON.parse(raw);
    if(!saved || (!saved.trBanks && !saved.banks)) return false;
    return applyFullSession(saved, '✓ Session précédente restaurée');
  }catch(e){
    return false;
  }
}
function pushAllStudioToEsp(){
  if(!canControlEsp()) return;
  api('engine=' + st.engine);
  api('ledMode=' + st.ledMode);
  api('octave=' + st.octave);
  api('wave=' + st.wave);
  api('vibrato=' + st.vibrato);
  api('bpm=' + st.bpm);
  api('trModel=' + trModel);
  api('trShuffle=' + trShuffle);
  api('trAccent=' + trAccent);
  if(st.engine === 'odyssey') pushArpToEsp();
  else if(st.engine === 'proone') pushProOneToEsp();
  else if(st.engine === 'moog') pushMoogToEsp();
  else if(st.engine === 'juno') pushJunoToEsp();
  pushTrToEsp(true);
  pushTbKnobsToEsp();
  pushTbStepsToEsp(true);
  pushMixerToEsp();
  pushArpModToEsp();
  api('tb_tr=' + (tbTransposeOn ? tbTransposeSt : 'off'));
}
window.addEventListener('pagehide', saveOwnerSessionNow);
document.addEventListener('visibilitychange', ()=>{ if(document.hidden) saveOwnerSessionNow(); });
function applyFullSession(d, badgeTxt){
  if(!d || (!d.trBanks && !d.banks)) return false;
  _applyingSession = true;
  try{
    if(d.trBanks && d.tbBanks){
      trBanks = JSON.parse(JSON.stringify(d.trBanks));
      tbBanks = JSON.parse(JSON.stringify(d.tbBanks));
      songBars = (d.songBars && d.songBars.length) ? d.songBars.map(normBar) : [{tr:'A',tb:'A'}];
    } else {
      const m = migrateLegacyBanks(d);
      trBanks = m.trBanks; tbBanks = m.tbBanks; songBars = m.songBars;
    }
    if(typeof d.bpm === 'number'){ document.getElementById('rBpm').value = d.bpm; setBpm(d.bpm); }
    if(typeof d.trShuffle === 'number'){ document.getElementById('rShuf').value = d.trShuffle; setShuffle(d.trShuffle); }
    if(typeof d.trAccent === 'number'){ document.getElementById('rTrAcc').value = d.trAccent; setTrAccent(d.trAccent); }
    if(Array.isArray(d.trKit)){
      d.trKit.forEach(tk=>{
        const tr = TR_TRACKS.find(x=>x.id === tk.id);
        if(tr){
          if(typeof tk.level === 'number') tr.level = tk.level;
          if(typeof tk.tone  === 'number') tr.tone  = tk.tone;
          if(typeof tk.decay === 'number') tr.decay = tk.decay;
          if(typeof tk.extra === 'number') tr.extra = tk.extra;
          if(typeof tk.alt   === 'boolean') tr.alt  = tk.alt;
          if(typeof tk.muted === 'boolean') tr.muted = tk.muted;
        }
      });
    }
    if(d.stylo){
      if(d.stylo.engine && ['stylo','moog','juno','odyssey','proone'].indexOf(d.stylo.engine) !== -1){
        const tBtn = document.querySelector('.tab[onclick*="showTab(\'' + d.stylo.engine + '\'"]');
        if(tBtn) showTab(d.stylo.engine, tBtn);
      }
      if(d.stylo.ledMode && ['blink','octave','rainbow','off'].indexOf(d.stylo.ledMode) !== -1){
        setLed(d.stylo.ledMode);
      }
      if(typeof d.stylo.octave === 'number') setOct(d.stylo.octave);
      if(typeof d.stylo.wave === 'number'){
        const wNames = ['Saw','Square','Tri'];
        setWave(d.stylo.wave, wNames[d.stylo.wave] || 'Saw');
      }
      if(typeof d.stylo.vibrato === 'number'){
        const rv = document.getElementById('rVib'); if(rv) rv.value = d.stylo.vibrato;
        setParam('vibrato', d.stylo.vibrato, 'vVib', '%');
      }
    }
    if(d.activeTab && ['stylo','moog','juno','odyssey','proone','tb303','tr808','mixer'].indexOf(d.activeTab) !== -1){
      const tabEl = document.querySelector('.tab[onclick*="showTab(\'' + d.activeTab + '\'"]');
      if(tabEl) showTab(d.activeTab, tabEl);
    }
    if(d.moog){ Object.assign(moog, d.moog); syncMoogUI(); pushMoogToEsp(); }
    if(d.juno){ Object.assign(juno, d.juno); syncJunoUI(); applyJunoChorusLive(); if(junoGlobalLfo && ctx) smoothParam(junoGlobalLfo.frequency, juno.lfoRate, 0.015); pushJunoToEsp(); }
    if(d.odyssey){ Object.assign(arp, d.odyssey); syncArpUI(); pushArpToEsp(); }
    if(d.proone){ Object.assign(po, d.proone); syncPoUI(); pushProOneToEsp(); }
    if(d.arpMod){ Object.assign(arpMod, d.arpMod); syncArpModUI(); pushArpModToEsp(); }
    if(d.mixer){
      ['synth','tb','tr'].forEach(ch=>{ if(d.mixer[ch]) Object.assign(mixer[ch], d.mixer[ch]); });
      ['driveMode','drive','reverb','master','compOn','compPreset','compThresh','compRatio','compAtk','compRel','compMakeup','scDepth','scRel','scSynth','scTb'].forEach(k=>{
        if(d.mixer[k] !== undefined) mixer[k] = d.mixer[k];
      });
      syncMixerUI(); applyMixerAudio(); pushMixerToEsp();
    }
    if(d.tbTranspose){
      tbTransposeOn = !!d.tbTranspose.on;
      tbTransposeSt = typeof d.tbTranspose.st === 'number' ? d.tbTranspose.st : 0;
      syncTbTransposeUI();
      api('tb_tr=' + (tbTransposeOn ? tbTransposeSt : 'off'));
    }
    playMode = (d.playMode === 'song') ? 'song' : 'pattern';
    const bs = document.getElementById('btnModeSong');
    if(bs) bs.classList.toggle('on', playMode === 'song');
    songPos = 0;
    if(playMode === 'pattern' && (d.activeTrBank !== undefined || d.activeTbBank !== undefined)){
      applyTrBank(d.activeTrBank !== undefined ? d.activeTrBank : 'A', false);
      applyTbBank(d.activeTbBank !== undefined ? d.activeTbBank : 'A', false);
    } else {
      const first = songBars[0] || { tr: 'A', tb: 'A' };
      applySongBar(first, false);
    }
    persistRebirth();
    renderSongBar();
    showSavedBadge(badgeTxt || (d.version >= 2 ? '✓ Studio chargé' : '✓ Session chargée'));
  } finally {
    _applyingSession = false;
  }
  scheduleOwnerSessionSave();
  return true;
}
const MEM_STORAGE_KEY = 'stylo_sessions_v1';
function getSavedSessions(){
  try{ return JSON.parse(localStorage.getItem(MEM_STORAGE_KEY) || '{}') || {}; }catch(e){ return {}; }
}
function setSavedSessions(map){
  try{ localStorage.setItem(MEM_STORAGE_KEY, JSON.stringify(map)); return true; }
  catch(e){ alert('Mémoire du navigateur pleine'); return false; }
}
function renderMemSessions(selectName){
  const sel = document.getElementById('memSel'); if(!sel) return;
  const map = getSavedSessions();
  const names = Object.keys(map).sort();
  const prev = selectName !== undefined ? selectName : sel.value;
  sel.innerHTML = '';
  if(!names.length){
    const o = document.createElement('option');
    o.value = ''; o.textContent = '— Aucun morceau sauvé —';
    sel.appendChild(o);
    return;
  }
  names.forEach(nm=>{
    const s = map[nm];
    const bars = (s && s.songBars) ? s.songBars.length : 1;
    const bpm  = (s && s.bpm) ? s.bpm : 120;
    const o = document.createElement('option');
    o.value = nm; o.textContent = nm + ' (' + bars + ' mes. · ' + bpm + ' BPM)';
    sel.appendChild(o);
  });
  if(prev && map[prev]) sel.value = prev;
}
function saveBrowserSession(){
  const sel = document.getElementById('memSel');
  const map = getSavedSessions();
  const cur = (sel && sel.value) ? sel.value : ('Morceau ' + (Object.keys(map).length + 1));
  const name = prompt('Nom de la session à enregistrer dans ce navigateur :', cur);
  if(!name) return;
  const clean = name.trim(); if(!clean) return;
  map[clean] = buildFullSession();
  if(setSavedSessions(map)){
    renderMemSessions(clean);
    showSavedBadge('✓ « ' + clean + ' » sauvé');
  }
}
function loadBrowserSession(){
  const sel = document.getElementById('memSel');
  const nm = sel && sel.value;
  if(!nm){ alert('Enregistre d\'abord une session avec « Sauver ».'); return; }
  const map = getSavedSessions();
  if(!map[nm]) return;
  applyFullSession(map[nm], '✓ « ' + nm + ' » chargé');
}
function deleteBrowserSession(){
  const sel = document.getElementById('memSel');
  const nm = sel && sel.value;
  if(!nm) return;
  if(!confirm('Supprimer la session « ' + nm + ' » de la mémoire du navigateur ?')) return;
  const map = getSavedSessions();
  delete map[nm];
  setSavedSessions(map);
  renderMemSessions('');
  showSavedBadge('✓ « ' + nm + ' » supprimé');
}
function exportSessionJson(){
  const payload = JSON.stringify(buildFullSession(), null, 2);
  const blob = new Blob([payload], {type:'application/json'});
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = 'stylophone-studio.json';
  a.click();
  setTimeout(()=>{ try{ URL.revokeObjectURL(a.href); }catch(e){} }, 1000);
}
function importSessionJson(inp){
  const f = inp.files && inp.files[0]; if(!f) return;
  const r = new FileReader();
  r.onload = ()=>{
    try{
      const d = JSON.parse(r.result);
      applyFullSession(d, d && d.version >= 2 ? '✓ Studio JSON importé' : '✓ Session JSON importée');
    }catch(e){ alert('Fichier JSON invalide'); }
    inp.value = '';
  };
  r.readAsText(f);
}
function setPlayMode(m){
  if(playMode==='pattern'){
    if(activeTrBank) trBanks[activeTrBank] = snapshotTr();
    if(activeTbBank) tbBanks[activeTbBank] = snapshotTb();
    persistRebirth();
  }
  playMode = m;
  const bs = document.getElementById('btnModeSong');
  if(bs) bs.classList.toggle('on', m==='song');
  if(m==='song' && songBars.length){ songPos = 0; applySongBar(songBars[0], true); }
  renderSongBar();
}
function toggleMasterPlay(){
  const running = (st.trPlay || tbPlay);
  if(running){
    if(st.trPlay){
      st.trPlay = 0;
      document.getElementById('btnTr').classList.remove('playing');
      document.getElementById('vTr').textContent = 'STOP';
      api('trPlay=0');
    }
    if(tbPlay){
      tbPlay = 0;
      document.getElementById('btnTb').classList.remove('on');
      const rl = document.getElementById('tbRunLed'); if(rl) rl.classList.remove('on');
      document.getElementById('vTbRun').textContent = 'STOP';
      silenceTb();
      api('tbPlay=0');
    }
    ensureMasterClock();
  } else {
    if(isLocalAudioOnly() && !st.webAudio) toggleWebAudio();
    if(playMode==='song' && songBars.length){ songPos = 0; applySongBar(songBars[0], true); }
    st.trPlay = 1;
    document.getElementById('btnTr').classList.add('playing');
    document.getElementById('vTr').textContent = 'PLAY';
    api('trPlay=1');
    tbPlay = 1;
    document.getElementById('btnTb').classList.add('on');
    const rl = document.getElementById('tbRunLed'); if(rl) rl.classList.add('on');
    document.getElementById('vTbRun').textContent = 'RUN';
    api('tbPlay=1');
    ensureMasterClock();
  }
  renderSongBar();
}
function renderSongBar(){
  const trEl = document.getElementById('trBankBtns');
  if(trEl){
    trEl.innerHTML = '';
    BANK_IDS.forEach(id=>{
      const b = document.createElement('button');
      const has = !!trBanks[id];
      const kit = has ? (trBanks[id].trModel || '808') : '·';
      const isCur = (activeTrBank === id);
      const isTarget = (bankClipboard && bankClipType === 'tr' && id !== bankClipSrc);
      b.className = 'bk' + (has?' has':'') + (isCur ? (playMode==='song' ? ' song-now' : ' sel') : '') + (isTarget ? ' copy-target' : '');
      b.innerHTML = '<span>'+id+'</span><small>'+kit+'</small>';
      b.title = isTarget ? ('Coller TR '+bankClipSrc+' dans '+id) : ('Pattern TR '+id+(has?' (TR-'+kit+')':' (nouveau)'));
      b.onclick = ()=>{
        if(!(bankClipboard && bankClipType === 'tr') && playMode !== 'pattern'){
          playMode = 'pattern';
          const bs = document.getElementById('btnModeSong'); if(bs) bs.classList.remove('on');
        }
        applyTrBank(id);
      };
      trEl.appendChild(b);
    });
    const bm = document.createElement('button');
    bm.className = 'bk mute-bk' + (!activeTrBank ? (playMode==='song' ? ' song-now' : ' sel') : '');
    bm.innerHTML = '<span>—</span><small>off</small>';
    bm.title = 'Silence / Break TR (coupe la batterie sur cette mesure)';
    bm.onclick = ()=>{
      if(playMode !== 'pattern'){
        playMode = 'pattern';
        const bs = document.getElementById('btnModeSong'); if(bs) bs.classList.remove('on');
      }
      applyTrBank(null);
    };
    trEl.appendChild(bm);
  }
  const tbEl = document.getElementById('tbBankBtns');
  if(tbEl){
    tbEl.innerHTML = '';
    BANK_IDS.forEach(id=>{
      const b = document.createElement('button');
      const has = !!tbBanks[id];
      const nNotes = (has && tbBanks[id].tbSteps) ? tbBanks[id].tbSteps.filter(s=>s && s.n > 0).length : 0;
      const sub = has ? (nNotes > 0 ? (nNotes + 'n') : 'vide') : '·';
      const isCur = (activeTbBank === id);
      const isTarget = (bankClipboard && bankClipType === 'tb' && id !== bankClipSrc);
      b.className = 'bk tb-bk' + (has?' has':'') + (isCur ? (playMode==='song' ? ' song-now' : ' sel') : '') + (isTarget ? ' copy-target' : '');
      b.innerHTML = '<span>'+id+'</span><small>'+sub+'</small>';
      b.title = isTarget ? ('Coller 303 '+bankClipSrc+' dans '+id) : ('Pattern Acid-303 '+id+(has?' ('+nNotes+' notes)':' (nouveau)'));
      b.onclick = ()=>{
        if(!(bankClipboard && bankClipType === 'tb') && playMode !== 'pattern'){
          playMode = 'pattern';
          const bs = document.getElementById('btnModeSong'); if(bs) bs.classList.remove('on');
        }
        applyTbBank(id);
      };
      tbEl.appendChild(b);
    });
    const bm = document.createElement('button');
    bm.className = 'bk tb-bk mute-bk' + (!activeTbBank ? (playMode==='song' ? ' song-now' : ' sel') : '');
    bm.innerHTML = '<span>—</span><small>off</small>';
    bm.title = 'Silence / Break 303 (coupe la basse sur cette mesure)';
    bm.onclick = ()=>{
      if(playMode !== 'pattern'){
        playMode = 'pattern';
        const bs = document.getElementById('btnModeSong'); if(bs) bs.classList.remove('on');
      }
      applyTbBank(null);
    };
    tbEl.appendChild(bm);
  }
  const dTr = document.getElementById('btnDupTr');
  if(dTr) dTr.classList.toggle('on', !!(bankClipboard && bankClipType === 'tr'));
  const dTb = document.getElementById('btnDupTb');
  if(dTb) dTb.classList.toggle('on', !!(bankClipboard && bankClipType === 'tb'));
  const addBtn = document.getElementById('btnAddBar');
  if(addBtn) addBtn.textContent = '+ Mesure ' + fmtBarPair(activeTrBank, activeTbBank);
  const ban = document.getElementById('copyBanner');
  if(ban){
    ban.classList.toggle('show', !!bankClipboard);
    const bt = document.getElementById('copyBannerTxt');
    if(bt && bankClipboard){
      const lbl = bankClipType === 'tr' ? 'TR' : 'Acid-303';
      bt.textContent = 'Copie ' + lbl + ' ' + bankClipSrc + ' prête — clique sur une lettre cible ' + lbl + ' (A–H) pour coller !';
    }
  }
  const sc = document.getElementById('songChain');
  sc.innerHTML = '<span style="color:var(--mut);font-weight:700">Morceau (' + songBars.length + ' mes.) :</span>';
  songBars.forEach((bar,i)=>{
    const c = document.createElement('span');
    c.className = 'sbar-chip' + (playMode==='song' && i===songPos ? ' now' : '');
    const num = document.createElement('span');
    num.className = 'sbar-num';
    num.textContent = (i+1) + ':';
    num.title = 'Cliquer pour charger / sauter à la mesure ' + (i+1);
    num.onclick = ()=>jumpSongBar(i);
    c.appendChild(num);
    const bTr = document.createElement('button');
    bTr.className = 'sbar-part ' + (bar.tr ? 'tr' : 'off');
    bTr.textContent = bar.tr || '—';
    bTr.title = 'Pattern TR mesure ' + (i+1) + ' (clic : changer)';
    bTr.onclick = ev=>{ ev.stopPropagation(); cycleSongBarPart(i, 'tr'); };
    c.appendChild(bTr);
    const bTb = document.createElement('button');
    bTb.className = 'sbar-part ' + (bar.tb ? 'tb' : 'off');
    bTb.textContent = bar.tb || '—';
    bTb.title = 'Pattern 303 mesure ' + (i+1) + ' (clic : changer)';
    bTb.onclick = ev=>{ ev.stopPropagation(); cycleSongBarPart(i, 'tb'); };
    c.appendChild(bTb);
    if(songBars.length > 1){
      const x = document.createElement('button');
      x.className = 'sbar-del'; x.textContent = '×'; x.title = 'Supprimer cette mesure';
      x.onclick = ev=>{ ev.stopPropagation(); removeSongBar(i); };
      c.appendChild(x);
    }
    sc.appendChild(c);
  });
  const mp = document.getElementById('btnMasterPlay');
  if(mp){
    const run = (st.trPlay || tbPlay);
    mp.textContent = run ? '⏹ Stop All' : '▶ Play All';
    mp.classList.toggle('on', !!run);
  }
}

// --- ARPÉGIATEUR UNIVERSEL (Accords + Renversements + 5 Modes + Synchro Horloge TR-808/909) ---
const ARP_CHORDS = {
  oct:   [0, 12],
  pow:   [0, 7, 12],
  maj:   [0, 4, 7],
  min:   [0, 3, 7],
  maj7:  [0, 4, 7, 11],
  min7:  [0, 3, 7, 10],
  dom7:  [0, 4, 7, 10],
  sus2:  [0, 2, 7],
  sus4:  [0, 5, 7],
  min9:  [0, 3, 7, 10, 14],
  dim7:  [0, 3, 6, 9],
  phryg: [0, 1, 7, 8, 12]
};
let arpMod = {
  on: false, hold: false, active: false,
  chord: 'min', inv: 0, octs: 2, dir: 'up', div: '16', gate: 65,
  root: 3, pos: 0, lastRand: -1
};
let arpTimers = [], arpGateTimer = null, arpLitPad = null;

let _arpSeqCacheKey = '', _arpSeqCache = [];
function buildArpOffsets(){
  const key = arpMod.chord + '|' + arpMod.inv + '|' + arpMod.octs + '|' + arpMod.dir;
  if(key === _arpSeqCacheKey) return _arpSeqCache;
  const raw = (ARP_CHORDS[arpMod.chord] || ARP_CHORDS.min).slice();
  const base = raw.slice();
  // Renversements musicaux centrés sur la note jouée (0 reste toujours dans l'accord !)
  const steps = arpMod.inv % base.length;
  for(let r=0; r<steps; r++){
    base.sort((a,b)=>a-b);
    base[0] += 12;
  }
  base.sort((a,b)=>a-b);
  // Si la fondamentale (0) a été montée à +12 lors du renversement, on ramène d'une octave pour garder 0 dans les notes jouées
  if(base.indexOf(0) === -1 && base.indexOf(12) !== -1){
    for(let i=0; i<base.length; i++) base[i] -= 12;
  }
  // Étendue sur 1, 2 ou 3 octaves (sans doublons)
  const notes = [];
  for(let o=0; o<arpMod.octs; o++){
    for(let i=0; i<base.length; i++){
      const v = base[i] + o*12;
      if(notes.indexOf(v) === -1) notes.push(v);
    }
  }
  notes.sort((a,b)=>a-b);
  let res = notes;
  if(arpMod.dir === 'down') res = notes.slice().reverse();
  else if(arpMod.dir === 'updn_ex') res = (notes.length <= 2) ? notes : notes.concat(notes.slice(1, -1).reverse());
  else if(arpMod.dir === 'updn_in') res = notes.concat(notes.slice().reverse());
  _arpSeqCacheKey = key;
  _arpSeqCache = res;
  return res;
}
function nextArpNoteIdx(){
  const seq = buildArpOffsets();
  if(!seq.length) return arpMod.root;
  let off;
  if(arpMod.dir === 'rand'){
    let pick = Math.floor(Math.random() * seq.length);
    if(seq.length > 1 && pick === arpMod.lastRand) pick = (pick + 1) % seq.length;
    arpMod.lastRand = pick;
    off = seq[pick];
  } else {
    off = seq[arpMod.pos % seq.length];
    arpMod.pos = (arpMod.pos + 1) % seq.length;
  }
  return arpMod.root + off;
}
function clearArpTimers(){
  for(let i=0; i<arpTimers.length; i++) clearTimeout(arpTimers[i]);
  arpTimers.length = 0;
  if(arpGateTimer){ clearTimeout(arpGateTimer); arpGateTimer = null; }
  if(arpLitPad){ arpLitPad.classList.remove('arp-lit'); arpLitPad = null; }
}
function stopArpNow(keepHoldFlag){
  arpMod.active = false;
  if(!keepHoldFlag) arpMod.hold = false;
  clearArpTimers();
  // Annule proprement toute note d'arpège pré-programmée dans le lookahead (zéro note fantôme à l'arrêt)
  if(ctx){
    const tNow = ctx.currentTime;
    for(let i=dyingVoices.length-1; i>=0; i--){
      if(dyingVoices[i] && dyingVoices[i].startAt > tNow - 0.01){
        killVoiceNow(dyingVoices.splice(i, 1)[0]);
      }
    }
  }
  stopNote();
  syncArpModUI();
  ensureMasterClock();
}
function scheduleArpNoteAt(tStart, durSec){
  if(!arpMod.on || !arpMod.active) return;
  const noteIdx = nextArpNoteIdx();
  const isLegato = (arpMod.gate >= 100);
  const gateSec = Math.max(0.02, durSec * (arpMod.gate / 100));
  // Planification audio 100% verrouillée sur l'horloge matérielle WebAudio (zéro setTimeout = 0 ms de jitter face à TR-808/TB-303 !)
  if(st.webAudio){
    ensureAudio();
    const t0 = (typeof tStart === 'number' && tStart > ctx.currentTime) ? tStart : ctx.currentTime;
    if(isLegato){
      playNote(noteIdx, false, t0);
    } else {
      if(voice) stopNote(t0);
      playNote(noteIdx, false, t0);
      const tOff = t0 + gateSec;
      if(arpDroneActive() || arpAutoRepeatActive() || poDroneActive() || poRepeatActive()){
        if(voice && voice.releaseEnvs) voice.releaseEnvs(tOff);
      } else {
        stopNote(tOff);
      }
    }
  }
  // Surbrillance visuelle sur le clavier SVG uniquement (découplée du moteur audio)
  if(!document.hidden){
    const uiMs = (ctx && typeof tStart === 'number') ? Math.max(0, (tStart - ctx.currentTime) * 1000) : 0;
    const tid = setTimeout(()=>{
      const ix = arpTimers.indexOf(tid);
      if(ix !== -1) arpTimers.splice(ix, 1);
      const nextPad = (noteIdx >= 0 && noteIdx <= 19) ? padByIdx(noteIdx) : null;
      if(arpLitPad && arpLitPad !== nextPad){ arpLitPad.classList.remove('arp-lit'); arpLitPad = null; }
      if(nextPad && nextPad !== arpLitPad){ nextPad.classList.add('arp-lit'); arpLitPad = nextPad; }
      if(!isLegato){
        if(arpGateTimer){ clearTimeout(arpGateTimer); arpGateTimer = null; }
        arpGateTimer = setTimeout(()=>{
          arpGateTimer = null;
          if(arpLitPad){ arpLitPad.classList.remove('arp-lit'); arpLitPad = null; }
        }, Math.max(20, Math.round(gateSec * 1000)));
      }
    }, uiMs);
    arpTimers.push(tid);
  }
}
function scheduleArpForStep(curStep, stepTime, stepSec){
  if(!arpMod.on || !arpMod.active) return;
  const beatSec = 60.0 / st.bpm;
  const hits = [];
  if(arpMod.div === '16'){
    hits.push({ t: stepTime, dur: stepSec });
  } else if(arpMod.div === '8'){
    if(curStep % 2 === 0) hits.push({ t: stepTime, dur: beatSec / 2 });
  } else if(arpMod.div === '4'){
    if(curStep % 4 === 0) hits.push({ t: stepTime, dur: beatSec });
  } else if(arpMod.div === '316'){
    if(curStep % 3 === 0 && curStep < 15) hits.push({ t: stepTime, dur: (beatSec * 3) / 4 });
  } else if(arpMod.div === '332'){
    if(curStep % 3 === 0 && curStep < 15){
      const d = (beatSec * 3) / 8;
      hits.push({ t: stepTime, dur: d });
      hits.push({ t: stepTime + d, dur: d });
    }
  } else if(arpMod.div === '32'){
    hits.push({ t: stepTime, dur: stepSec / 2 });
    hits.push({ t: stepTime + stepSec / 2, dur: stepSec / 2 });
  } else if(arpMod.div === '8t'){
    if(curStep % 4 === 0){
      const d = beatSec / 3;
      hits.push({ t: stepTime, dur: d });
      hits.push({ t: stepTime + d, dur: d });
      hits.push({ t: stepTime + d*2, dur: d });
    }
  }
  for(let i=0; i<hits.length; i++){
    scheduleArpNoteAt(hits[i].t, hits[i].dur);
  }
}
function toggleArpMod(){
  arpMod.on = !arpMod.on;
  if(!arpMod.on){
    stopArpNow(true);
  } else {
    stopNote(); stopAllJunoPoly();
    if(heldKeys.length > 0 || pointerDown){
      arpMod.active = true; arpMod.pos = 0;
      ensureMasterClock();
    }
  }
  syncArpModUI();
  api('arpOn='+(arpMod.on?1:0));
}
function toggleArpHold(){
  arpMod.hold = !arpMod.hold;
  if(!arpMod.hold && heldKeys.length === 0 && !pointerDown){
    stopArpNow(true);
  } else if(arpMod.hold && arpMod.on && !arpMod.active){
    arpMod.active = true; arpMod.pos = 0;
    ensureMasterClock();
  }
  syncArpModUI();
  api('arpHold='+(arpMod.hold?1:0));
}
function setArpMod(k, v){
  arpMod[k] = v;
  if(k === 'gate') document.getElementById('vArpGate').textContent = (v >= 100) ? 'LEG' : (v + '%');
  syncArpModUI();
  api('arp_'+k+'='+v);
}
function pushArpModToEsp(){
  api('arpOn=' + (arpMod.on ? 1 : 0));
  api('arpHold=' + (arpMod.hold ? 1 : 0));
  api('arp_chord=' + arpMod.chord);
  api('arp_inv=' + arpMod.inv);
  api('arp_octs=' + arpMod.octs);
  api('arp_dir=' + arpMod.dir);
  api('arp_div=' + arpMod.div);
  api('arp_gate=' + arpMod.gate);
}
function syncArpModUI(){
  const bar = document.getElementById('arpBar');
  if(bar) bar.classList.toggle('on', arpMod.on);
  const bOn = document.getElementById('btnArpOn');
  if(bOn){ bOn.classList.toggle('on', arpMod.on); bOn.textContent = arpMod.on ? 'ARP ON' : 'ARP OFF'; }
  const bH = document.getElementById('btnArpHold');
  if(bH){ bH.classList.toggle('on', arpMod.hold); bH.textContent = arpMod.hold ? 'HOLD ON' : 'HOLD'; }
  const chSel = document.getElementById('arpChord');
  if(chSel && chSel.value !== arpMod.chord) chSel.value = arpMod.chord;
  const gtIn = document.getElementById('arpGate');
  if(gtIn) gtIn.value = arpMod.gate;
  const gtLbl = document.getElementById('vArpGate');
  if(gtLbl) gtLbl.textContent = (arpMod.gate >= 100) ? 'LEG' : (arpMod.gate + '%');
  document.querySelectorAll('#arpInv .pill').forEach(b=>b.classList.toggle('on', +b.dataset.v===arpMod.inv));
  document.querySelectorAll('#arpOct .pill').forEach(b=>b.classList.toggle('on', +b.dataset.v===arpMod.octs));
  document.querySelectorAll('#arpDir .pill').forEach(b=>b.classList.toggle('on', b.dataset.v===arpMod.dir));
  document.querySelectorAll('#arpDiv .pill').forEach(b=>b.classList.toggle('on', b.dataset.v===arpMod.div));
  const sl = document.getElementById('arpSyncLbl');
  if(sl) sl.textContent = 'Sync TR · ' + st.bpm + ' BPM';
}
syncArpModUI();

// --- HORLOGE MASTER AUDIO-CLOCK (Lookahead 220 ms : TR-808/909 + TB-303 + Arpeggiator 100% synchronisés) ---
let nextNoteTime = 0, _lastStepIdx = -1;
const _trPaneEl = document.getElementById('tr808');
const _tbPaneEl = document.getElementById('tb303');
function clearStepNowAt(prevIdx){
  if(prevIdx < 0) return;
  const tp = document.getElementById('tpad_' + prevIdx); if(tp) tp.classList.remove('now');
  for(let ti=0; ti<TR_TRACKS.length; ti++){
    const md = document.getElementById('md_' + ti + '_' + prevIdx); if(md) md.classList.remove('now');
  }
  const ts = document.getElementById('tb_st_' + prevIdx); if(ts) ts.classList.remove('now');
}
function highlightStepUI(stepIdx, hitDrums){
  if(document.hidden) return;
  const trVis = !!(_trPaneEl && _trPaneEl.classList.contains('active'));
  const tbVis = !!(_tbPaneEl && _tbPaneEl.classList.contains('active'));
  if(_lastStepIdx !== stepIdx) clearStepNowAt(_lastStepIdx);
  _lastStepIdx = stepIdx;
  if(trVis){
    const tp = document.getElementById('tpad_' + stepIdx); if(tp) tp.classList.add('now');
    for(let ti=0; ti<TR_TRACKS.length; ti++){
      const md = document.getElementById('md_' + ti + '_' + stepIdx); if(md) md.classList.add('now');
    }
    for(let i=0; i<hitDrums.length; i++){
      const led = document.getElementById('iled_' + hitDrums[i]);
      if(led){ led.classList.add('lit'); setTimeout(()=>led.classList.remove('lit'), 90); }
    }
  }
  if(tbVis){
    const ts = document.getElementById('tb_st_' + stepIdx); if(ts) ts.classList.add('now');
  }
}
function runOneStep(stepTime){
  let uiTrChanged = false, uiTbChanged = false, uiSongChanged = false, uiTrModelChanged = false;
  if(trStep === 0 && playMode === 'song' && songBars.length > 0){
    const bar = normBar(songBars[songPos]);
    const prevTrModel = trModel;
    const barOpts = { stepTime: stepTime, deferUi: true, immediateEsp: true };
    if(bar.tr !== activeTrBank){ applyTrBank(bar.tr, true, barOpts); uiTrChanged = true; if(trModel !== prevTrModel) uiTrModelChanged = true; }
    if(bar.tb !== activeTbBank){ applyTbBank(bar.tb, true, barOpts); uiTbChanged = true; }
    uiSongChanged = true;
  }
  const baseStepSec = (60.0 / st.bpm) / 4.0;
  const swingSec = (trShuffle / 100.0) * 0.45 * baseStepSec;
  const stepSec = (trStep % 2 === 0) ? (baseStepSec + swingSec) : Math.max(0.025, baseStepSec - swingSec);

  const curStep = trStep;
  const hitDrums = [];
  if(st.trPlay && !trBarMuted){
    for(let ti=0; ti<TR_TRACKS.length; ti++){
      const tr = TR_TRACKS[ti];
      const v = tr.pat[curStep] || 0;
      if(v > 0){
        trigDrum(tr, stepTime, v === 2);
        hitDrums.push(ti);
      }
    }
  }
  if(tbPlay && !tbBarMuted){
    trigTbStep(tbSteps[curStep], stepSec * 1000, stepTime);
  }
  if(arpMod.on && arpMod.active){
    scheduleArpForStep(curStep, stepTime, stepSec);
  }

  const trVis = !!(_trPaneEl && _trPaneEl.classList.contains('active'));
  const tbVis = !!(_tbPaneEl && _tbPaneEl.classList.contains('active'));
  const needUi = !document.hidden && (trVis || tbVis || uiTrChanged || uiTbChanged || uiSongChanged);
  if(needUi){
    const uiDelay = ctx ? Math.max(0, (stepTime - ctx.currentTime) * 1000) : 0;
    setTimeout(()=>{
      if(uiTrModelChanged){
        const box = document.getElementById('trBox');
        if(box) box.className = 'tr-box ' + (trModel==='808' ? 'm808' : 'm909');
        const br = document.getElementById('trBrand');
        if(br) br.innerHTML = (trModel==='808') ? 'Rhythm Composer <small>Beat-808</small>' : 'Beat-909 <small>RHYTHM COMPOSER</small>';
        const b8 = document.getElementById('btnM808'); if(b8) b8.className = (trModel==='808' ? 'on808' : '');
        const b9 = document.getElementById('btnM909'); if(b9) b9.className = (trModel==='909' ? 'on909' : '');
      }
      if(uiTrChanged) renderTrUI();
      if(uiTbChanged) renderTbSeq();
      if(uiSongChanged) renderSongBar();
      highlightStepUI(curStep, hitDrums);
    }, uiDelay);
  }

  trStep = (trStep + 1) % 16;
  if(trStep === 0 && playMode === 'song' && songBars.length > 0){
    songPos = (songPos + 1) % songBars.length;
  }
  return stepSec;
}
function clockNeeded(){ return !!(st.trPlay || tbPlay || (arpMod.on && arpMod.active)); }
function schedulerTick(){
  if(!clockNeeded()) return;
  if(st.webAudio){
    ensureAudio();
    if(nextNoteTime < ctx.currentTime - 0.15) nextNoteTime = ctx.currentTime + 0.02;
    // Lookahead 220 ms : absorbe sans broncher les pauses GC du navigateur sur Raspberry Pi !
    while(nextNoteTime < ctx.currentTime + 0.22){
      nextNoteTime += runOneStep(nextNoteTime);
    }
  } else {
    // Mode sans WebAudio (LED / visu seule)
    const nowSec = performance.now() / 1000;
    if(nextNoteTime < nowSec - 0.2) nextNoteTime = nowSec;
    if(nowSec >= nextNoteTime){
      nextNoteTime += runOneStep(undefined);
    }
  }
}
function ensureMasterClock(){
  const need = clockNeeded();
  if(need && !trTimer){
    trStep = 0;
    if(st.webAudio){ ensureAudio(); nextNoteTime = ctx.currentTime + 0.025; }
    else { nextNoteTime = performance.now() / 1000; }
    trTimer = setInterval(schedulerTick, 25);
    schedulerTick();
  } else if(!need && trTimer){
    clearInterval(trTimer); trTimer = null;
    clearStepNowAt(_lastStepIdx);
    _lastStepIdx = -1;
    document.querySelectorAll('.tpad.now,.tr-mini-dot.now,.tb-step.now').forEach(el=>el.classList.remove('now'));
  }
  renderSongBar();
}
function setBpm(v){ st.bpm=v; document.getElementById('vBpm').textContent=v+' BPM'; syncTrMasterKnobs(); syncArpModUI(); updateArpLiveLfoRate(); api('bpm='+v); }
function toggleTr(){
  if(isLocalAudioOnly() && !st.webAudio) toggleWebAudio();
  st.trPlay = st.trPlay ? 0 : 1;
  document.getElementById('btnTr').classList.toggle('playing', !!st.trPlay);
  document.getElementById('vTr').textContent = st.trPlay ? 'PLAY' : 'STOP';
  api('trPlay='+(st.trPlay ? 1 : 0));
  ensureMasterClock();
}
function toggleTb(){
  if(isLocalAudioOnly() && !st.webAudio) toggleWebAudio();
  tbPlay = tbPlay ? 0 : 1;
  document.getElementById('btnTb').classList.toggle('on', !!tbPlay);
  const rl = document.getElementById('tbRunLed'); if(rl) rl.classList.toggle('on', !!tbPlay);
  document.getElementById('vTbRun').textContent = tbPlay ? 'RUN' : 'STOP';
  if(!tbPlay) silenceTb();
  api('tbPlay='+(tbPlay ? 1 : 0));
  ensureMasterClock();
}
initRebirthBanks();
initMixerKnobs();
syncMixerUI();

// --- Clavier Stylophone SVG (clic + glissando continu + pilotage Arpégiateur) ---
let pointerDown = false, activePad = null;
function hitPad(pad){
  if(!pad) return;
  if(isLocalAudioOnly() && !st.webAudio) toggleWebAudio();
  if(pad === activePad && !(arpMod.on && !arpMod.active)) return;
  const prevIdx = activePad ? +activePad.getAttribute('data-i') : -1;
  if(activePad) activePad.classList.remove('hit');
  activePad = pad;
  pad.classList.add('hit');
  const idx = +pad.getAttribute('data-i'), name = pad.getAttribute('data-n');
  if(tbTransposeOn){
    applyTbTransposeFromKey(idx);
    const tbTabActive = document.getElementById('tb303').classList.contains('active');
    if(tbTabActive){
      const sign = tbTransposeSt > 0 ? '+' : '';
      document.getElementById('lastNote').textContent = '303 Transpose ' + name + ' (' + sign + tbTransposeSt + ' st)';
      return;
    }
  }
  document.getElementById('lastNote').textContent = (arpMod.on ? 'Arp base ' : 'Touche ') + name + ' · oct ' + st.octave;
  apiNote((prevIdx >= 0 && prevIdx !== idx) ? ('note=' + idx + '&rel=' + prevIdx) : ('note=' + idx));
  if(arpMod.on){
    arpMod.root = idx;
    if(!arpMod.active){
      arpMod.active = true;
      arpMod.pos = 0;
      ensureMasterClock();
    }
    return;
  }
  playNote(idx);
}
function releasePad(){
  pointerDown = false;
  if(activePad){ activePad.classList.remove('hit'); activePad = null; }
  apiNote('noteOff=-1');
  if(arpMod.on){
    if(!arpMod.hold) stopArpNow(true);
    return;
  }
  if(arpDroneActive() || arpAutoRepeatActive() || poDroneActive() || poRepeatActive()){ if(voice && voice.releaseEnvs) voice.releaseEnvs(); } else stopNote();
}
function onPointerRelease(){
  if(!pointerDown) return;
  pointerDown = false;
  const isJunoPoly = (!arpMod.on && st.engine === 'juno' && (juno.keyMode === 'poly1' || juno.keyMode === 'poly2'));
  if(isJunoPoly && heldKeys.length > 0){
    const padIdx = activePad ? +activePad.getAttribute('data-i') : -1;
    if(activePad){
      if(heldKeys.indexOf(padIdx) === -1) activePad.classList.remove('hit');
      activePad = null;
    }
    if(padIdx >= 0 && heldKeys.indexOf(padIdx) === -1) apiNote('noteOff=' + padIdx);
    stopNote();
    return;
  }
  if(heldKeys.length > 0){
    const p = padByIdx(heldKeys[heldKeys.length - 1]);
    if(p) hitPad(p);
  } else {
    releasePad();
  }
}
const kbdSvg = document.getElementById('kbdSvg');
kbdSvg.addEventListener('pointerdown', e=>{
  const p = e.target.closest('.kpad');
  if(!p) return;
  e.preventDefault(); pointerDown = true; hitPad(p);
});
window.addEventListener('pointermove', e=>{
  if(!pointerDown) return;
  const el = document.elementFromPoint(e.clientX, e.clientY);
  const p = el && el.closest ? el.closest('.kpad') : null;
  if(p) hitPad(p);
});
window.addEventListener('pointerup', onPointerRelease);
window.addEventListener('pointercancel', onPointerRelease);
if(!window.PointerEvent){
  kbdSvg.addEventListener('touchstart', e=>{
    const t=e.touches[0], el=t && document.elementFromPoint(t.clientX, t.clientY);
    const p=el && el.closest ? el.closest('.kpad') : null;
    if(p){ e.preventDefault(); pointerDown=true; hitPad(p); }
  }, {passive:false});
  kbdSvg.addEventListener('touchmove', e=>{
    if(!pointerDown) return;
    const t=e.touches[0], el=t && document.elementFromPoint(t.clientX, t.clientY);
    const p=el && el.closest ? el.closest('.kpad') : null;
    if(p){ e.preventDefault(); hitPad(p); }
  }, {passive:false});
  window.addEventListener('touchend', onPointerRelease);
  window.addEventListener('touchcancel', onPointerRelease);
}

// --- Mapping Clavier PC AZERTY (< .. ! = La .. Ré2 + dièses q d f h j k m ù) ---
const AZERTY_MAP = {
  '<':0,  '>':0,  // 1 (A)
  'q':1,          // 1.5 (A#)
  'w':2,          // 2 (B)
  'x':3,          // 3 (C)
  'd':4,          // 3.5 (C#)
  'c':5,          // 4 (D)
  'f':6,          // 4.5 (D#)
  'v':7,          // 5 (E)
  'b':8,          // 6 (F)
  'h':9,          // 6.5 (F#)
  'n':10,         // 7 (G)
  'j':11,         // 7.5 (G#)
  ',':12, '?':12, // 8 (A2)
  'k':13,         // 8.5 (A#2)
  ';':14, '.':14, // 9 (B2)
  ':':15, '/':15, // 10 (C2)
  'm':16,         // 10.5 (C#2)
  '!':17, '§':17, // 11 (D2)
  'ù':18, '%':18  // 11.5 (D#2)
};
const heldKeys = [];
function padByIdx(idx){ return document.querySelector(`#kbdPads .kpad[data-i="${idx}"]`); }

window.addEventListener('keydown', e=>{
  if(e.repeat || e.ctrlKey || e.metaKey || e.altKey) return;
  const tag = (e.target && e.target.tagName) || '';
  const typ = (e.target && e.target.type) || '';
  // On n'ignore le clavier AZERTY QUE dans les champs texte/mot de passe (ex: Wi-Fi) — jamais sur les sliders/boutons !
  if(tag==='TEXTAREA' || (tag==='INPUT' && (typ==='text' || typ==='password' || typ==='search' || typ==='email'))) return;
  const k = e.key.toLowerCase();
  if(!(k in AZERTY_MAP)) return;
  e.preventDefault();
  const idx = AZERTY_MAP[k];
  if(!heldKeys.includes(idx)) heldKeys.push(idx);
  const p = padByIdx(idx);
  const tbTransposeSolo = tbTransposeOn && document.getElementById('tb303').classList.contains('active');
  // Juno-106 en mode POLY 1 / POLY 2 : vraie polyphonie 4 voix sur le clavier AZERTY (sauf si Arpeggiator ou Transpose solo 303 actif)
  if(!tbTransposeSolo && !arpMod.on && st.engine==='juno' && (juno.keyMode==='poly1' || juno.keyMode==='poly2')){
    if(isLocalAudioOnly() && !st.webAudio) toggleWebAudio();
    if(tbTransposeOn) applyTbTransposeFromKey(heldKeys.length ? Math.min(...heldKeys) : idx);
    if(p){
      p.classList.add('hit');
      document.getElementById('lastNote').textContent = 'Accord · '+p.getAttribute('data-n')+' · oct '+st.octave;
    }
    apiNote('note='+idx);
    playJunoPolyNote(idx);
    return;
  }
  if(p) hitPad(p);
});
window.addEventListener('keyup', e=>{
  const k = e.key.toLowerCase();
  if(!(k in AZERTY_MAP)) return;
  const idx = AZERTY_MAP[k];
  const pos = heldKeys.indexOf(idx);
  if(pos !== -1) heldKeys.splice(pos, 1);
  const tbTransposeSolo = tbTransposeOn && document.getElementById('tb303').classList.contains('active');
  if(!tbTransposeSolo && !arpMod.on && st.engine==='juno' && (juno.keyMode==='poly1' || juno.keyMode==='poly2')){
    apiNote('noteOff='+idx);
    stopJunoPolyNote(idx);
    const p = padByIdx(idx);
    if(p && p !== activePad) p.classList.remove('hit');
    return;
  }
  if(heldKeys.length > 0){
    const prev = padByIdx(heldKeys[heldKeys.length - 1]);
    if(prev) hitPad(prev);
  } else if(!pointerDown){
    releasePad();
  }
});
window.addEventListener('blur', ()=>{
  heldKeys.length = 0;
  stopAllJunoPoly();
  if(!arpMod.hold) releasePad();
});

// --- Contrôle Exclusif ESP32-S3, Wi-Fi & État ---
function syncAuthUI(){
  const topBtn = document.getElementById('btnWifiTop');
  const stEl   = document.getElementById('stTxt');
  const aSec   = document.getElementById('authSection');
  const gView  = document.getElementById('authGuestView');
  const oView  = document.getElementById('authOwnerView');
  const wRow   = document.getElementById('wifiCfgRow');
  const pBtn   = document.getElementById('btnClaimPair');
  const pStat  = document.getElementById('authPairStat');
  if(!topBtn || !stEl) return;

  topBtn.classList.remove('owner', 'guest', 'pairing');
  if(IS_STATIC_DEMO){
    if(aSec) aSec.style.display = 'none';
    if(wRow) wRow.style.display = '';
    stEl.textContent = 'Démo · GitHub Pages';
    if(!st.webAudio && !_webAudioUserOff){ st.webAudio = true; syncWebAudioBtn(); }
    return;
  }
  if(aSec) aSec.style.display = '';
  if(espAuth.isOwner){
    topBtn.classList.add('owner');
    stEl.textContent = '🎛️ ESP32 · ' + (espAuth.wifiConnected && espAuth.wifiIp ? espAuth.wifiIp : 'AP');
    if(gView) gView.style.display = 'none';
    if(oView) oView.style.display = '';
    if(wRow)  wRow.style.display = '';
  } else {
    if(espAuth.loaded && !st.webAudio && !_webAudioUserOff){ st.webAudio = true; syncWebAudioBtn(); }
    if(espAuth.pairing){
      topBtn.classList.add('pairing');
      stEl.textContent = '🔵 Appairage (' + espAuth.pairingLeft + 's)';
    } else {
      topBtn.classList.add('guest');
      stEl.textContent = '🎧 Invité · WebAudio';
    }
    if(gView) gView.style.display = '';
    if(oView) oView.style.display = 'none';
    if(wRow)  wRow.style.display = 'none';
    if(pBtn){
      pBtn.classList.toggle('pair-live', !!espAuth.pairing);
      pBtn.textContent = espAuth.pairing
        ? ('🔵 Cliquer pour associer maintenant (' + espAuth.pairingLeft + ' s)')
        : '🔵 Associer cet appareil (après appui 2 s AUX)';
    }
    if(pStat){
      pStat.textContent = espAuth.pairing ? ('OUVERT · ' + espAuth.pairingLeft + ' s') : 'Fermé';
    }
  }
}
function _handleAuthClaimResult(r, d){
  const m = document.getElementById('authMsg');
  if(r.ok && d && d.ok && d.token){
    saveAuthToken(d.token);
    espAuth.isOwner = true;
    espAuth.pairing = false;
    espAuth.pairingLeft = 0;
    const pinIn = document.getElementById('authPinIn');
    if(pinIn) pinIn.value = '';
    if(m) m.textContent = '✓ Contrôle ESP32-S3 activé sur cet appareil !';
    syncAuthUI();
    if(!_ownerSessionRestored){
      _ownerSessionRestored = true;
      if(!_guestInteracted) restoreOwnerSessionIfAvailable();
    }
    pushAllStudioToEsp();
    saveOwnerSessionNow();
    refreshState();
    return;
  }
  const err = (d && d.error) || '';
  if(err === 'pairing_closed')      { if(m) m.textContent = '⏳ Appairage fermé : maintiens d\'abord le bouton AUX 2 s sur le Stylophone (LED bleue).'; }
  else if(err === 'bad_pin')        { if(m) m.textContent = '✗ Code PIN incorrect.'; }
  else if(err === 'locked')         { if(m) m.textContent = '⏳ Trop d\'essais PIN : réessaie dans ' + ((d && d.retryAfter) || 15) + ' s (ou utilise le bouton AUX).'; }
  else                              { if(m) m.textContent = '✗ Échec d\'authentification.'; }
}
function claimEspPair(){
  if(IS_STATIC_DEMO) return;
  const m = document.getElementById('authMsg');
  if(m) m.textContent = 'Association en cours...';
  fetch('/api/auth/claim', {
    method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'mode=pair'
  }).then(r=>r.json().catch(()=>({})).then(d=>_handleAuthClaimResult(r, d)))
    .catch(()=>{ if(m) m.textContent = '✗ ESP32 injoignable.'; });
}
function claimEspPin(){
  if(IS_STATIC_DEMO) return;
  const pinEl = document.getElementById('authPinIn');
  const pin = pinEl ? pinEl.value.trim() : '';
  const m = document.getElementById('authMsg');
  if(!pin){ if(m) m.textContent = 'Entre le code PIN maître.'; return; }
  if(m) m.textContent = 'Vérification du PIN...';
  fetch('/api/auth/claim', {
    method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'pin='+encodeURIComponent(pin)
  }).then(r=>r.json().catch(()=>({})).then(d=>_handleAuthClaimResult(r, d)))
    .catch(()=>{ if(m) m.textContent = '✗ ESP32 injoignable.'; });
}
function releaseEspControl(){
  if(!canControlEsp()) return;
  const m = document.getElementById('authMsg');
  fetch('/api/auth/release', {method:'POST',headers:espHeaders()})
    .catch(()=>{})
    .then(()=>{
      onEspControlLost('');
      if(m) m.textContent = '✓ Contrôle libéré : cet appareil est maintenant en mode Invité WebAudio.';
      refreshState();
    });
}
function changeEspPin(){
  if(!canControlEsp()) return;
  const el = document.getElementById('authNewPin');
  const pin = el ? el.value.trim() : '';
  const m = document.getElementById('authMsg');
  if(!/^[0-9]{4,8}$/.test(pin)){
    if(m) m.textContent = 'Le code PIN doit contenir entre 4 et 8 chiffres.';
    return;
  }
  fetch('/api/auth/pin', {
    method:'POST',
    headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),
    body:'pin='+encodeURIComponent(pin)
  }).then(r=>r.json().catch(()=>({})).then(d=>{
    if(r.ok && d && d.ok){
      if(el) el.value = '';
      if(m) m.textContent = '✓ Nouveau code PIN maître sauvegardé en NVS !';
    } else if(r.status === 403){
      onEspControlLost('Session expirée : reconnecte-toi.');
    } else {
      if(m) m.textContent = '✗ Impossible de modifier le PIN.';
    }
  })).catch(()=>{ if(m) m.textContent = '✗ Erreur réseau.'; });
}
function refreshState(){
  if(IS_STATIC_DEMO){
    const ws=document.getElementById('wStat'), wi=document.getElementById('wInfo');
    syncAuthUI();
    if(ws) ws.textContent='Démo autonome';
    if(wi) wi.innerHTML='Mode démo WebAudio hébergé sur <b>GitHub Pages</b>.<br>Les réglages Wi-Fi &amp; mDNS sont actifs sur le boîtier <b>ESP32-S3</b>.<br><a href="./">← Retour à la documentation du projet</a>';
    return;
  }
  fetch('/api/state', {headers:espHeaders()}).then(r=>r.json()).then(d=>{
    espAuth.loaded = true;
    espAuth.isOwner = !!d.isOwner;
    espAuth.hasOwner = !!d.hasOwner;
    espAuth.pairing = !!d.pairing;
    espAuth.pairingLeft = d.pairingLeft || 0;
    espAuth.wifiConnected = !!d.wifiConnected;
    espAuth.wifiIp = d.wifiIp || '';
    if(typeof d.compGr === 'number') _espCompGr = Math.max(0, d.compGr);
    if(typeof d.audioCpu === 'number') updateEspCpuBadge(d.audioCpu);
    if(!espAuth.isOwner && espAuth.token) saveAuthToken('');
    syncAuthUI();
    if(espAuth.isOwner){
      if(!_ownerSessionRestored){
        _ownerSessionRestored = true;
        const restored = restoreOwnerSessionIfAvailable();
        if(restored){
          pushAllStudioToEsp();
        } else {
          if(d.ledMode){
            st.ledMode=d.ledMode;
            const vl=document.getElementById('vLed'); if(vl) vl.textContent=d.ledMode;
            ['blink','octave','rainbow','off'].forEach(k=>{ const b=document.getElementById('led_'+k); if(b) b.classList.toggle('on',k===d.ledMode); });
          }
          if(typeof d.octave==='number'){
            st.octave=d.octave;
            const octTxt = (d.octave>0?'+':'')+d.octave;
            const vo=document.getElementById('vOct'); if(vo) vo.textContent=octTxt;
            const mxo=document.getElementById('mx_v_oct'); if(mxo) mxo.textContent=octTxt;
          }
          pushAllStudioToEsp();
          saveOwnerSessionNow();
        }
      } else {
        if(d.ledMode){
          st.ledMode=d.ledMode;
          const vl=document.getElementById('vLed'); if(vl) vl.textContent=d.ledMode;
          ['blink','octave','rainbow','off'].forEach(k=>{ const b=document.getElementById('led_'+k); if(b) b.classList.toggle('on',k===d.ledMode); });
        }
        if(typeof d.octave==='number'){
          st.octave=d.octave;
          const octTxt = (d.octave>0?'+':'')+d.octave;
          const vo=document.getElementById('vOct'); if(vo) vo.textContent=octTxt;
          const mxo=document.getElementById('mx_v_oct'); if(mxo) mxo.textContent=octTxt;
        }
      }
    }
    const ws=document.getElementById('wStat'), wi=document.getElementById('wInfo');
    if(d.wifiConnected){
      if(ws) ws.textContent='Connecté';
      if(wi){
        wi.textContent = '';
        const addLine = (lbl, val, isLink) => {
          wi.appendChild(document.createTextNode(lbl));
          if(isLink && typeof val === 'string' && /^https?:\/\//i.test(val)){
            const a = document.createElement('a'); a.href = val; a.textContent = val; wi.appendChild(a);
          } else {
            const b = document.createElement('b'); b.textContent = String(val || ''); wi.appendChild(b);
          }
        };
        addLine('Réseau : ', d.wifiSsid, false);
        wi.appendChild(document.createElement('br'));
        addLine('IP : ', d.wifiIp, false);
        wi.appendChild(document.createElement('br'));
        addLine('Adresse : ', d.mdns, true);
      }
    } else {
      if(ws) ws.textContent='Non connecté';
      if(wi) wi.textContent=d.wifiSsid ? ('En attente de connexion à '+d.wifiSsid+'...') : 'Aucun réseau enregistré (mode AP seul)';
    }
  }).catch(()=>{ espAuth.loaded = true; syncAuthUI(); });
}
function scanWifi(){
  if(!canControlEsp()) return;
  const sel=document.getElementById('wList'); sel.innerHTML='<option>Scan en cours...</option>';
  fetch('/api/wifi/scan', {headers:espHeaders()}).then(r=>{
    if(r.status===403){ onEspControlLost(); return []; }
    return r.json();
  }).then(list=>{
    sel.innerHTML='<option value="">— Choisir un réseau ('+list.length+') —</option>';
    list.forEach(n=>{ const o=document.createElement('option'); o.value=n.ssid; o.textContent=n.ssid+' ('+n.rssi+' dBm)'; sel.appendChild(o); });
  }).catch(()=>{ sel.innerHTML='<option>Erreur de scan</option>'; });
}
function saveWifi(){
  if(!canControlEsp()) return;
  const ssid=document.getElementById('wSsid').value.trim(), pass=document.getElementById('wPass').value;
  if(!ssid){ alert('Entre ou choisis un SSID'); return; }
  const body='ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass);
  fetch('/api/wifi/save',{method:'POST',headers:espHeaders({'Content-Type':'application/x-www-form-urlencoded'}),body})
    .then(r=>{
      if(r.status===403){ onEspControlLost(); return; }
      document.getElementById('wStat').textContent='Connexion...'; setTimeout(refreshState,4000);
    });
}
function forgetWifi(){
  if(!canControlEsp()) return;
  fetch('/api/wifi/forget',{method:'POST',headers:espHeaders()}).then(r=>{
    if(r.status===403){ onEspControlLost(); return; }
    setTimeout(refreshState,500);
  });
}
syncAuthUI();
refreshState();

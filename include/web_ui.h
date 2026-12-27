#pragma once
// AUTO-GENERATED from web/index.html by scripts/sync_web_ui.py — do not edit directly.
#include <pgmspace.h>

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Stylophone S3 · Minimoog · TR-808</title>
<style>
  :root{
    --bg:#121110; --chassis:#1c1b1a; --panel:#232220; --card:#1a1918;
    --wood1:#5c3317; --wood2:#3b1f0d; --gold:#d4af37; --gold2:#f4dc8a;
    --cream:#f0e6d2; --txt:#ece7dc; --mut:#9e9688; --bdr:#3a3630;
    --moog-blue:#2c6fb8; --moog-red:#c93b2b; --tr-org:#e85d24; --tr-yel:#e6b830;
  }
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  body{
    margin:0; font-family:"Segoe UI",system-ui,-apple-system,sans-serif;
    background:radial-gradient(circle at top,#272420 0%,var(--bg) 70%);
    color:var(--txt); padding:10px;
  }
  .wrap{max-width:960px;margin:0 auto}

  /* --- Bandeau supérieur façon Stylophone S-1 (grille chrome + badge) --- */
  .top{
    background:
      repeating-linear-gradient(180deg, rgba(255,255,255,.11) 0 2px, rgba(0,0,0,.55) 2px 5px),
      linear-gradient(180deg,#2c2a27,#171615);
    border:2px solid #49443c; border-top:3px solid var(--gold);
    border-radius:12px; padding:12px 16px;
    display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:10px;
    box-shadow:0 12px 30px rgba(0,0,0,.55); margin-bottom:10px;
  }
  .brand-plate{
    background:#121212; border:1px solid #6a6358; border-radius:6px;
    padding:5px 14px; box-shadow:inset 0 1px 0 rgba(255,255,255,.18);
  }
  .brand{
    font-weight:900; letter-spacing:.12em; font-size:1.1rem; color:var(--cream);
    text-transform:uppercase; font-style:italic;
  }
  .brand span{color:var(--gold2);font-style:normal;font-size:.82rem;margin-left:6px;letter-spacing:.08em}
  .top-right{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
  .status{
    background:rgba(16,15,14,.88); border:1px solid var(--bdr); border-radius:999px;
    padding:5px 11px; font-size:.78rem; color:var(--cream);
    display:flex; align-items:center; gap:7px;
  }
  .dot{width:9px;height:9px;border-radius:50%;background:var(--gold);box-shadow:0 0 8px var(--gold)}
  .audio-btn{
    background:#1b1a18; color:var(--cream); border:1px solid var(--gold);
    border-radius:999px; padding:5px 12px; font-size:.78rem; font-weight:700;
    cursor:pointer; letter-spacing:.03em;
  }
  .audio-btn.on{background:linear-gradient(135deg,var(--gold2),var(--gold));color:#14120e;box-shadow:0 0 12px rgba(212,175,55,.45)}

  /* --- Onglets --- */
  .tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:10px}
  .tab{
    background:linear-gradient(180deg,#2a2825,#1c1a18); border:1px solid var(--bdr);
    color:var(--mut); padding:9px 6px; border-radius:8px;
    font-weight:800; letter-spacing:.05em; text-transform:uppercase; font-size:.78rem;
    cursor:pointer; text-align:center;
  }
  .tab.active{
    background:linear-gradient(180deg,var(--gold2),var(--gold));
    color:#17140d; border-color:var(--gold2); box-shadow:0 4px 12px rgba(212,175,55,.25);
  }

  .pane{display:none;margin-bottom:10px}
  .pane.active{display:block}

  /* --- Panneaux génériques rétro --- */
  .panel{
    background:linear-gradient(180deg,#262421,#191816);
    border:1px solid var(--bdr); border-radius:12px; padding:12px;
    box-shadow:inset 0 1px 0 rgba(255,255,255,.06), 0 8px 20px rgba(0,0,0,.4);
  }
  .row{display:grid;grid-template-columns:repeat(auto-fit,minmax(175px,1fr));gap:10px;margin-bottom:10px}
  .ctrl{
    background:var(--card); border:1px solid #332f29; border-radius:8px; padding:10px;
  }
  .ctrl label{
    display:flex; justify-content:space-between; font-size:.76rem;
    color:var(--gold2); font-weight:700; text-transform:uppercase; letter-spacing:.04em; margin-bottom:6px;
  }
  .ctrl label span:last-child{color:var(--cream);font-family:ui-monospace,monospace}

  /* --- Sliders façon potentiomètres rétro --- */
  input[type=range]{
    -webkit-appearance:none; appearance:none; width:100%; height:6px;
    background:#0f0e0d; border:1px solid #3f3a33; border-radius:999px; outline:none;
  }
  input[type=range]::-webkit-slider-thumb{
    -webkit-appearance:none; appearance:none; width:18px; height:18px; border-radius:50%;
    background:radial-gradient(circle at 35% 35%, #555, #141414 70%);
    border:2px solid var(--cream); cursor:pointer; box-shadow:0 2px 6px rgba(0,0,0,.7);
  }
  input[type=text],input[type=password],select{
    width:100%; background:#11100f; color:var(--txt); border:1px solid var(--bdr);
    border-radius:6px; padding:7px 8px; font-size:.86rem; margin-bottom:7px;
  }
  a{color:var(--gold2)}

  .btns{display:flex;gap:5px;flex-wrap:wrap}
  .btn{
    flex:1; min-width:54px; background:linear-gradient(180deg,#2c2a27,#191816);
    color:var(--cream); border:1px solid #484239; border-radius:6px;
    padding:7px 8px; font-weight:700; cursor:pointer; font-size:.78rem;
  }
  .btn.on{background:linear-gradient(180deg,var(--gold2),var(--gold));color:#15120c;border-color:var(--gold2)}
  .btn.acc{background:var(--moog-red);color:#fff;border-color:#e86454}

  /* --- MINIMOOG / MODEL D CHASSIS (joues noyer + liserés blancs + rockers rouges/bleus/blancs) --- */
  .moog-chassis{
    background:linear-gradient(90deg, var(--wood1) 0%, var(--wood2) 12px, #121213 14px, #1a1a1c 50%, #121213 calc(100% - 14px), var(--wood2) calc(100% - 12px), var(--wood1) 100%);
    border:2px solid #2b1709; border-radius:12px; padding:12px 18px;
    box-shadow:0 14px 32px rgba(0,0,0,.65), inset 0 1px 0 rgba(255,255,255,.1);
  }
  .moog-head{
    display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px;
    border-bottom:1px solid #444448; padding-bottom:8px; margin-bottom:10px;
  }
  .moog-logo{font-family:Georgia,serif;font-weight:900;font-size:1.12rem;letter-spacing:.08em;color:#f5f2ea;display:flex;align-items:center;gap:8px}
  .d-badge{
    display:inline-block; background:#ece7dc; color:#141416; font-family:system-ui,sans-serif;
    font-weight:900; font-size:.82rem; padding:1px 7px; border-radius:3px; letter-spacing:0;
  }
  .moog-logo small{font-family:system-ui,sans-serif;font-size:.68rem;color:var(--gold2);letter-spacing:.12em;text-transform:uppercase}
  .preset-bar{display:flex;gap:5px;flex-wrap:wrap}
  .preset-btn{
    background:#121213; color:#dcd8ce; border:1px solid #525257; border-radius:4px;
    padding:4px 8px; font-size:.7rem; font-weight:700; cursor:pointer; text-transform:uppercase; letter-spacing:.04em;
  }
  .preset-btn.on{background:var(--moog-red);color:#fff;border-color:#f07466}

  .moog-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(205px,1fr));gap:9px}
  .moog-sec{
    background:#151517; border:1.5px solid #8c8a84; border-radius:7px; padding:9px 10px 7px;
    display:flex; flex-direction:column; justify-content:space-between;
  }
  .moog-sec-foot{
    text-align:center; font-size:.68rem; font-weight:900; letter-spacing:.18em;
    color:#d8d4ca; text-transform:uppercase; border-top:1px solid #35353a;
    padding-top:5px; margin-top:8px;
  }
  .osc-row{border-bottom:1px dashed #2e2e33; padding-bottom:6px; margin-bottom:6px}
  .osc-row:last-child{border-bottom:none;padding-bottom:0;margin-bottom:0}
  .osc-hdr{display:flex;justify-content:space-between;align-items:center;font-size:.7rem;font-weight:800;color:#ece7dc;letter-spacing:.06em;margin-bottom:4px}
  .osc-hdr span:last-child{color:var(--gold2)}
  .mini-sel{display:flex;gap:3px;flex-wrap:wrap;margin-bottom:5px}
  .pill{
    flex:1; min-width:28px; background:#202024; color:#b8b5ad; border:1px solid #45454b;
    border-radius:3px; padding:3px 4px; font-size:.66rem; font-weight:800; cursor:pointer; text-align:center;
  }
  .pill.on{background:#ece7dc;color:#111;border-color:#fff}

  /* Rocker switches façon Model D : Rouge (Mixer), Bleu (Filter/KB Ctrl), Blanc (Decay) */
  .mix-line{display:grid;grid-template-columns:46px 1fr 44px;gap:6px;align-items:center;margin-bottom:7px}
  .mix-lbl{font-size:.69rem;font-weight:800;color:#e8e4da;letter-spacing:.04em}
  .rocker{
    border:1px solid #0b0b0c; border-radius:3px; padding:4px 3px; font-size:.63rem; font-weight:900;
    cursor:pointer; text-align:center; color:#c8ccd4; background:#25262b;
    box-shadow:inset 0 2px 3px rgba(0,0,0,.55); letter-spacing:.04em;
  }
  .rocker.red.on{background:linear-gradient(180deg,#ee5342,var(--moog-red));color:#fff;box-shadow:0 0 8px rgba(201,59,43,.55)}
  .rocker.blue.on{background:linear-gradient(180deg,#4c96eb,var(--moog-blue));color:#fff;box-shadow:0 0 8px rgba(44,111,184,.55)}
  .rocker.white.on{background:linear-gradient(180deg,#ffffff,#d8d4cc);color:#141416;box-shadow:0 0 8px rgba(255,255,255,.35)}
  .rocker-col{display:grid;grid-template-columns:1fr 1fr;gap:5px;margin-bottom:8px}
  .rocker-item{display:flex;flex-direction:column;gap:2px}
  .rocker-item small{font-size:.6rem;color:#b8b4aa;text-align:center;font-weight:700;letter-spacing:.05em;text-transform:uppercase}
  .knob-line{margin-bottom:7px}
  .knob-line:last-child{margin-bottom:0}
  .knob-line label{display:flex;justify-content:space-between;font-size:.68rem;font-weight:700;color:#d6d2c8;margin-bottom:3px;text-transform:uppercase;letter-spacing:.04em}
  .knob-line label span:last-child{color:var(--gold2);font-family:ui-monospace,monospace}
  .sub-hd{font-size:.64rem;font-weight:900;letter-spacing:.1em;color:#a8a49b;text-transform:uppercase;text-align:center;border-top:1px solid #2e2e33;padding-top:5px;margin:6px 0 5px}

  /* --- TR-808 --- */
  .tr-grid{overflow-x:auto;padding-bottom:4px}
  .seq-row{display:grid;grid-template-columns:46px repeat(16,minmax(22px,1fr));gap:3px;align-items:center;margin-bottom:5px;min-width:440px}
  .seq-lbl{font-size:.72rem;font-weight:900;color:var(--gold2)}
  .step{
    height:26px; border-radius:4px; border:1px solid #3c3832; background:#171615; cursor:pointer;
    position:relative;
  }
  .step.g1{border-top:3px solid var(--moog-red)}
  .step.g2{border-top:3px solid var(--tr-org)}
  .step.g3{border-top:3px solid var(--tr-yel)}
  .step.g4{border-top:3px solid var(--cream)}
  .step.on{background:var(--tr-org);border-color:#ff9e74;box-shadow:inset 0 0 6px rgba(255,255,255,.35)}
  .step.now{outline:2px solid #fff;z-index:2}

  /* --- Clavier Stylophone SVG --- */
  .kbd-box{
    background:linear-gradient(180deg,#201e1c,#11100f);
    border:2px solid #3c372f; border-radius:12px; padding:10px;
    box-shadow:0 10px 24px rgba(0,0,0,.55);
  }
  .kbd-title{font-size:.75rem;color:var(--mut);margin-bottom:6px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px}
  .kbd-svg{width:100%;height:auto;display:block;border-radius:6px;touch-action:none;user-select:none}
  .kpad{cursor:pointer;transition:filter .06s}
  .kpad:hover{filter:brightness(1.1)}
  .kpad.hit{fill:#fff5ba!important;filter:brightness(1.25)}
  .klbl{font-family:system-ui,sans-serif;font-weight:800;fill:#e5dfd2;pointer-events:none;user-select:none}
</style>
</head>
<body>
<div class="wrap">

  <!-- EN-TÊTE FAÇON DUBREQ STYLOPHONE -->
  <div class="top">
    <div class="brand-plate">
      <div class="brand">Stylophone <span>ESP32-S3</span></div>
    </div>
    <div class="top-right">
      <button class="audio-btn" id="btnWebAudio" onclick="toggleWebAudio()">🔇 Son navigateur : OFF</button>
      <div class="status"><span class="dot" id="ledDot"></span><span id="stTxt">Connexion...</span></div>
    </div>
  </div>

  <!-- ONGLETS -->
  <div class="tabs">
    <div class="tab" onclick="showTab('stylo',this)">Stylophone</div>
    <div class="tab active" onclick="showTab('moog',this)">Minimoog</div>
    <div class="tab" onclick="showTab('tr808',this)">TR-808</div>
    <div class="tab" onclick="showTab('wifi',this)">Wi-Fi</div>
  </div>

  <!-- ONGLET 1 : STYLOPHONE -->
  <div id="stylo" class="pane">
    <div class="panel">
      <div class="row">
        <div class="ctrl">
          <label><span>LED RGB (GPIO21)</span><span id="vLed">blink</span></label>
          <div class="btns">
            <button class="btn on" id="led_blink" onclick="setLed('blink')">Blink</button>
            <button class="btn" id="led_octave" onclick="setLed('octave')">Octave</button>
            <button class="btn" id="led_rainbow" onclick="setLed('rainbow')">RGB</button>
            <button class="btn" id="led_off" onclick="setLed('off')">Off</button>
          </div>
        </div>
        <div class="ctrl">
          <label><span>Octave (OCT- / OCT+)</span><span id="vOct">0</span></label>
          <div class="btns">
            <button class="btn" onclick="stepOct(-1)">OCT -</button>
            <button class="btn" onclick="setOct(0)">Reset</button>
            <button class="btn" onclick="stepOct(1)">OCT +</button>
          </div>
        </div>
      </div>
      <div class="row">
        <div class="ctrl">
          <label><span>Switch 3 positions</span><span id="vWave">Saw</span></label>
          <div class="btns">
            <button class="btn on" id="w_0" onclick="setWave(0,'Saw')">1 · Saw</button>
            <button class="btn" id="w_1" onclick="setWave(1,'Square')">2 · Square</button>
            <button class="btn" id="w_2" onclick="setWave(2,'Tri')">3 · Tri</button>
          </div>
        </div>
        <div class="ctrl">
          <label><span>Vibrato (Façade)</span><span id="vVib">25%</span></label>
          <input type="range" id="rVib" min="0" max="100" value="25" oninput="setParam('vibrato',+this.value,'vVib','%')">
        </div>
        <div class="ctrl">
          <label><span>Réverbe / Espace</span><span id="vRev">30%</span></label>
          <input type="range" id="rRev" min="0" max="100" value="30" oninput="setParam('reverb',+this.value,'vRev','%')">
        </div>
      </div>
      <div class="row">
        <div class="ctrl">
          <label><span>Saturation 70s</span><span id="vSDrvM">Off</span></label>
          <div class="btns">
            <button class="btn on" id="sd_off" onclick="setStyloDriveMode('off')">Off</button>
            <button class="btn" id="sd_crunch" onclick="setStyloDriveMode('crunch')">Crunch</button>
            <button class="btn" id="sd_disto" onclick="setStyloDriveMode('disto')">Disto</button>
            <button class="btn" id="sd_fuzz" onclick="setStyloDriveMode('fuzz')">Fuzz</button>
          </div>
        </div>
        <div class="ctrl">
          <label><span>Drive (Quantité)</span><span id="vSDrv">50%</span></label>
          <input type="range" id="rSDrv" min="0" max="100" value="50" oninput="setParam('drive',+this.value,'vSDrv','%')">
        </div>
      </div>
    </div>
  </div>

  <!-- ONGLET 2 : MINIMOOG / MODEL D -->
  <div id="moog" class="pane active">
    <div class="moog-chassis">
      <div class="moog-head">
        <div class="moog-logo"><span class="d-badge">D</span> MODEL D <small>Synthèse Analogique · DSP</small></div>
        <div class="preset-bar">
          <button class="preset-btn on" onclick="loadPreset('bass',this)">Fat Bass</button>
          <button class="preset-btn" onclick="loadPreset('lead',this)">Funk Lead</button>
          <button class="preset-btn" onclick="loadPreset('waldo',this)">Waldo 70s</button>
          <button class="preset-btn" onclick="loadPreset('pad',this)">Cosmic Pad</button>
          <button class="preset-btn" onclick="loadPreset('acid',this)">Acid 24dB</button>
          <button class="preset-btn" onclick="loadPreset('stylo',this)">Stylo 70s</button>
        </div>
      </div>

      <div class="moog-grid">
        <!-- 1. OSCILLATOR BANK -->
        <div class="moog-sec">
          <div>
            <div class="osc-row">
              <div class="osc-hdr"><span>OSCILLATOR 1</span><span id="m_o1_info">8' · Saw</span></div>
              <div class="mini-sel" id="o1_rng"></div>
              <div class="mini-sel" id="o1_wav"></div>
            </div>
            <div class="osc-row">
              <div class="osc-hdr"><span>OSCILLATOR 2</span><span id="m_o2_info">8' · Saw</span></div>
              <div class="mini-sel" id="o2_rng"></div>
              <div class="mini-sel" id="o2_wav"></div>
              <div class="knob-line"><label><span>Detune (-7..+7 st)</span><span id="v_o2d">+8 ct</span></label><input type="range" id="m_o2d" min="-700" max="700" value="8" oninput="setMoog('o2Detune',+this.value,'v_o2d',' ct',true)"></div>
              <div class="mini-sel">
                <button class="pill" onclick="setDetune(2,-700)">-5te</button>
                <button class="pill" onclick="setDetune(2,0)">0</button>
                <button class="pill" onclick="setDetune(2,300)">+3m</button>
                <button class="pill" onclick="setDetune(2,400)">+3M</button>
                <button class="pill" onclick="setDetune(2,700)">+5te</button>
              </div>
            </div>
            <div class="osc-row">
              <div class="osc-hdr"><span>OSCILLATOR 3</span><span id="m_o3_info">16' · Sqr</span></div>
              <div class="mini-sel" id="o3_rng"></div>
              <div class="mini-sel" id="o3_wav"></div>
              <div class="knob-line"><label><span>Detune (-7..+7 st)</span><span id="v_o3d">-6 ct</span></label><input type="range" id="m_o3d" min="-700" max="700" value="-6" oninput="setMoog('o3Detune',+this.value,'v_o3d',' ct',true)"></div>
              <div class="mini-sel">
                <button class="pill" onclick="setDetune(3,-700)">-5te</button>
                <button class="pill" onclick="setDetune(3,0)">0</button>
                <button class="pill" onclick="setDetune(3,300)">+3m</button>
                <button class="pill" onclick="setDetune(3,400)">+3M</button>
                <button class="pill" onclick="setDetune(3,700)">+5te</button>
              </div>
            </div>
          </div>
          <div class="moog-sec-foot">Oscillator Bank</div>
        </div>

        <!-- 2. MIXER & CONTROLLERS (Rockers ROUGES comme Model D) -->
        <div class="moog-sec">
          <div>
            <div class="mix-line">
              <span class="mix-lbl">OSC 1</span>
              <input type="range" id="m_v1" min="0" max="100" value="85" oninput="setMoog('o1Vol',+this.value)">
              <button class="rocker red on" id="sw_o1" onclick="togMoog('o1On',this)">ON</button>
            </div>
            <div class="mix-line">
              <span class="mix-lbl">OSC 2</span>
              <input type="range" id="m_v2" min="0" max="100" value="75" oninput="setMoog('o2Vol',+this.value)">
              <button class="rocker red on" id="sw_o2" onclick="togMoog('o2On',this)">ON</button>
            </div>
            <div class="mix-line">
              <span class="mix-lbl">OSC 3</span>
              <input type="range" id="m_v3" min="0" max="100" value="65" oninput="setMoog('o3Vol',+this.value)">
              <button class="rocker red on" id="sw_o3" onclick="togMoog('o3On',this)">ON</button>
            </div>
            <div class="mix-line">
              <span class="mix-lbl">NOISE</span>
              <input type="range" id="m_vn" min="0" max="100" value="10" oninput="setMoog('noiseVol',+this.value)">
              <button class="rocker red" id="sw_ns" onclick="togMoog('noiseOn',this)">OFF</button>
            </div>
            <div class="mix-line" style="margin-bottom:8px">
              <span class="mix-lbl">TYPE</span>
              <div style="font-size:.66rem;color:var(--mut)">White / Pink Noise</div>
              <button class="rocker red on" id="sw_nt" onclick="togNoiseType(this)">WHT</button>
            </div>

            <div class="sub-hd">Controllers &amp; 70s FX</div>
            <div class="knob-line"><label><span>Glide</span><span id="v_gld">20 ms</span></label><input type="range" id="m_gld" min="0" max="300" value="20" oninput="setMoog('glide',+this.value,'v_gld',' ms')"></div>
            <div class="knob-line"><label><span>LFO Rate / Depth</span><span id="v_lfr">5.5 Hz</span></label><input type="range" id="m_lfr" min="10" max="120" value="55" oninput="setMoog('lfoRate',+this.value/10,'v_lfr',' Hz')"></div>
            <div class="knob-line"><label><span>Mod Depth</span><span id="v_lfd">15%</span></label><input type="range" id="m_lfd" min="0" max="100" value="15" oninput="setMoog('lfoDepth',+this.value,'v_lfd','%')"></div>

            <div class="osc-hdr" style="margin-top:6px"><span>OVERLOAD / DRIVE</span><span id="v_mdrvM">Off</span></div>
            <div class="mini-sel" id="m_drv_sel">
              <button class="pill on" data-m="off" onclick="setMoogDriveMode('off')">Off</button>
              <button class="pill" data-m="crunch" onclick="setMoogDriveMode('crunch')">Crunch</button>
              <button class="pill" data-m="disto" onclick="setMoogDriveMode('disto')">Disto</button>
              <button class="pill" data-m="fuzz" onclick="setMoogDriveMode('fuzz')">Fuzz</button>
            </div>
            <div class="knob-line"><label><span>Drive</span><span id="v_mdrv">45%</span></label><input type="range" id="m_drv" min="0" max="100" value="45" oninput="setMoog('drive',+this.value,'v_mdrv','%')"></div>
            <div class="knob-line"><label><span>Réverbe</span><span id="v_mrev">25%</span></label><input type="range" id="m_rev" min="0" max="100" value="25" oninput="setMoog('reverb',+this.value,'v_mrev','%')"></div>
          </div>
          <div class="moog-sec-foot">Mixer &amp; Controllers</div>
        </div>

        <!-- 3. MODIFIERS (Rockers BLEUS Filtre + Suivi Clavier 1/2 + Rockers BLANCS Decay) -->
        <div class="moog-sec">
          <div>
            <div class="rocker-col">
              <div class="rocker-item"><small>Filter Mode</small><button class="rocker blue on" id="sw_fmode" onclick="togFilterMode(this)">LO (LPF)</button></div>
              <div class="rocker-item"><small>Filter Mod</small><button class="rocker blue" id="sw_fmod" onclick="togMoog('filterMod',this)">OFF</button></div>
              <div class="rocker-item"><small>KB Ctrl 1 (33%)</small><button class="rocker blue on" id="sw_kb1" onclick="togMoog('kbCtrl1',this)">ON</button></div>
              <div class="rocker-item"><small>KB Ctrl 2 (67%)</small><button class="rocker blue" id="sw_kb2" onclick="togMoog('kbCtrl2',this)">OFF</button></div>
              <div class="rocker-item"><small>Filter Decay</small><button class="rocker white on" id="sw_fdec" onclick="togMoog('fDecayOn',this)">ON</button></div>
              <div class="rocker-item"><small>Loud Decay</small><button class="rocker white on" id="sw_ldec" onclick="togMoog('lDecayOn',this)">ON</button></div>
            </div>
            <div style="text-align:center;font-size:.66rem;color:var(--gold2);margin-bottom:6px">Suivi clavier filtre : <b id="v_kbPct">33%</b></div>

            <div class="knob-line"><label><span>Cutoff Frequency</span><span id="v_cut">1400 Hz</span></label><input type="range" id="m_cut" min="80" max="10000" value="1400" oninput="setMoog('cutoff',+this.value,'v_cut',' Hz')"></div>
            <div class="knob-line"><label><span>Emphasis (Reso)</span><span id="v_res">38%</span></label><input type="range" id="m_res" min="0" max="95" value="38" oninput="setMoog('reso',+this.value,'v_res','%')"></div>
            <div class="knob-line"><label><span>Amount of Contour</span><span id="v_cnt">60%</span></label><input type="range" id="m_cnt" min="0" max="100" value="60" oninput="setMoog('contour',+this.value,'v_cnt','%')"></div>

            <div class="sub-hd">Filter Contour (ADS)</div>
            <div class="knob-line"><label><span>F. Attack</span><span id="v_fatk">10 ms</span></label><input type="range" id="m_fatk" min="2" max="800" value="10" oninput="setMoog('fAttack',+this.value,'v_fatk',' ms')"></div>
            <div class="knob-line"><label><span>F. Decay</span><span id="v_fdk">280 ms</span></label><input type="range" id="m_fdk" min="30" max="2000" value="280" oninput="setMoog('fDecay',+this.value,'v_fdk',' ms')"></div>
            <div class="knob-line"><label><span>F. Sustain</span><span id="v_fsus">20%</span></label><input type="range" id="m_fsus" min="0" max="100" value="20" oninput="setMoog('fSustain',+this.value,'v_fsus','%')"></div>

            <div class="sub-hd">Loudness Contour (ADS)</div>
            <div class="knob-line"><label><span>Attack</span><span id="v_atk">10 ms</span></label><input type="range" id="m_atk" min="2" max="800" value="10" oninput="setMoog('attack',+this.value,'v_atk',' ms')"></div>
            <div class="knob-line"><label><span>Decay</span><span id="v_dec">220 ms</span></label><input type="range" id="m_dec" min="20" max="1500" value="220" oninput="setMoog('decay',+this.value,'v_dec',' ms')"></div>
            <div class="knob-line"><label><span>Sustain</span><span id="v_sus">75%</span></label><input type="range" id="m_sus" min="0" max="100" value="75" oninput="setMoog('sustain',+this.value,'v_sus','%')"></div>
          </div>
          <div class="moog-sec-foot">Modifiers (Filter &amp; Loudness)</div>
        </div>
      </div>
    </div>
  </div>

  <!-- ONGLET 3 : TR-808 -->
  <div id="tr808" class="pane">
    <div class="panel">
      <div class="row">
        <div class="ctrl">
          <label><span>Tempo TR-808</span><span id="vBpm">120 BPM</span></label>
          <input type="range" min="60" max="180" value="120" oninput="setBpm(+this.value)">
        </div>
        <div class="ctrl">
          <label><span>Transport (LED + WebAudio)</span><span id="vTr">Stop</span></label>
          <div class="btns">
            <button class="btn" id="btnTr" onclick="toggleTr()">▶ Play TR-808</button>
          </div>
        </div>
      </div>
      <div class="tr-grid" id="seq"></div>
    </div>
  </div>

  <!-- ONGLET 4 : WI-FI -->
  <div id="wifi" class="pane">
    <div class="panel">
      <div class="row">
        <div class="ctrl">
          <label><span>Statut Wi-Fi domestique</span><span id="wStat">Non connecté</span></label>
          <div id="wInfo" style="font-size:.84rem;color:var(--mut);margin-bottom:8px">Mode AP (192.168.4.1)</div>
          <div class="btns">
            <button class="btn" onclick="scanWifi()">Scanner Wi-Fi</button>
            <button class="btn" onclick="refreshState()">Rafraîchir</button>
            <button class="btn" onclick="forgetWifi()">Oublier</button>
          </div>
        </div>
        <div class="ctrl">
          <label><span>Connexion Wi-Fi (stylophone.local)</span><span>NVS</span></label>
          <select id="wList" onchange="if(this.value)document.getElementById('wSsid').value=this.value"><option value="">— Cliquer sur Scanner Wi-Fi —</option></select>
          <input type="text" id="wSsid" placeholder="Nom du réseau Wi-Fi (SSID)">
          <input type="password" id="wPass" placeholder="Mot de passe Wi-Fi">
          <button class="btn on" style="width:100%" onclick="saveWifi()">Connecter &amp; Sauvegarder</button>
        </div>
      </div>
    </div>
  </div>

  <!-- CLAVIER STYLOPHONE 20 TOUCHES (GLISSANDO + CLAVIER AZERTY) -->
  <div class="kbd-box">
    <div class="kbd-title">
      <span>Clavier Stylophone · Moteur : <b id="engLbl" style="color:var(--gold2)">MINIMOOG</b> · AZERTY : <code>&lt; w x c v b n , ; : !</code> + dièses <code>q d f h j k m ù</code></span>
      <span id="lastNote" style="color:var(--gold2);font-weight:700">—</span>
    </div>
    <svg id="kbdSvg" class="kbd-svg" viewBox="8 8 141 44" xmlns="http://www.w3.org/2000/svg">
      <defs>
        <linearGradient id="gNat" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#ebd79b"/><stop offset="100%" stop-color="#c3a352"/></linearGradient>
        <linearGradient id="gShp" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#f6e6b6"/><stop offset="100%" stop-color="#d4b767"/></linearGradient>
      </defs>
      <polygon points="12,24.5 20.5,16 136.5,16 145,24.5 145,44 12,44" fill="#141312" stroke="#3a352e" stroke-width="0.4"/>
      <g id="kbdPads">
        <polygon class="kpad" data-i="0"  data-n="1 (A)"    points="12,44 12,24.5 20.5,16 20.63,16 20.63,28.07 22.80,30.13 25.88,30.13 25.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="2"  data-n="2 (B)"    points="26.13,44 26.13,30.13 29.20,30.13 31.38,28.07 31.38,16 36.38,16 36.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="3"  data-n="3 (C)"    points="36.63,44 36.63,16 41.63,16 41.63,28.07 43.80,30.13 46.88,30.13 46.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="5"  data-n="4 (D)"    points="47.13,44 47.13,30.13 50.20,30.13 52.25,28.25 54.30,30.13 57.38,30.13 57.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="7"  data-n="5 (E)"    points="57.63,44 57.63,30.13 60.70,30.13 62.88,28.07 62.88,16 67.88,16 67.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="8"  data-n="6 (F)"    points="68.13,44 68.13,16 73.13,16 73.13,28.07 75.30,30.13 78.38,30.13 78.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="10" data-n="7 (G)"    points="78.63,44 78.63,30.13 81.70,30.13 83.75,28.25 85.80,30.13 88.88,30.13 88.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="12" data-n="8 (A2)"   points="89.13,44 89.13,30.13 92.20,30.13 94.25,28.25 96.30,30.13 99.38,30.13 99.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="14" data-n="9 (B2)"   points="99.63,44 99.63,30.13 102.70,30.13 104.88,28.07 104.88,16 109.88,16 109.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="15" data-n="10 (C2)"  points="110.13,44 110.13,16 115.13,16 115.13,28.07 117.30,30.13 120.38,30.13 120.38,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="17" data-n="11 (D2)"  points="120.63,44 120.63,30.13 123.70,30.13 125.75,28.25 127.80,30.13 130.88,30.13 130.88,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="19" data-n="12 (E2)"  points="131.13,44 131.13,30.13 134.20,30.13 136.38,28.07 136.38,16 136.5,16 145,24.5 145,44" fill="url(#gNat)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="1"  data-n="1.5 (A#)" points="20.88,16 31.13,16 31.13,27.88 29.13,29.88 22.88,29.88 20.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="4"  data-n="3.5 (C#)" points="41.88,16 52.13,16 52.13,27.88 50.13,29.88 43.88,29.88 41.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="6"  data-n="4.5 (D#)" points="52.38,16 62.63,16 62.63,27.88 60.63,29.88 54.38,29.88 52.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="9"  data-n="6.5 (F#)" points="73.38,16 83.63,16 83.63,27.88 81.63,29.88 75.38,29.88 73.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="11" data-n="7.5 (G#)" points="83.88,16 94.13,16 94.13,27.88 92.13,29.88 85.88,29.88 83.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="13" data-n="8.5 (A#2)" points="94.38,16 104.63,16 104.63,27.88 102.63,29.88 96.38,29.88 94.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="16" data-n="10.5 (C#2)" points="115.38,16 125.63,16 125.63,27.88 123.63,29.88 117.38,29.88 115.38,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
        <polygon class="kpad" data-i="18" data-n="11.5 (D#2)" points="125.88,16 136.13,16 136.13,27.88 134.13,29.88 127.88,29.88 125.88,27.88" fill="url(#gShp)" stroke="#232018" stroke-width="0.3"/>
      </g>
      <g class="klbl" font-size="3.1" text-anchor="middle">
        <text x="19.5" y="49">1</text><text x="31.25" y="49">2</text><text x="41.75" y="49">3</text><text x="52.25" y="49">4</text><text x="62.75" y="49">5</text><text x="73.25" y="49">6</text><text x="83.75" y="49">7</text><text x="94.25" y="49">8</text><text x="104.75" y="49">9</text><text x="115.25" y="49">10</text><text x="125.75" y="49">11</text><text x="137.5" y="49">12</text>
        <text x="26" y="13.2">1.5</text><text x="47" y="13.2">3.5</text><text x="57.5" y="13.2">4.5</text><text x="78.5" y="13.2">6.5</text><text x="89" y="13.2">7.5</text><text x="99.5" y="13.2">8.5</text><text x="120.5" y="13.2">10.5</text><text x="131" y="13.2">11.5</text>
      </g>
    </svg>
  </div>
</div>

<script>
// --- État global ---
let st = { octave:0, wave:0, vibrato:25, reverb:30, driveMode:"off", drive:50, ledMode:"blink", bpm:120, trPlay:0, webAudio:false, engine:"moog" };
let moog = {
  o1Range:-1, o1Wave:"sawtooth", o1Vol:85, o1On:true,
  o2Range:-1, o2Wave:"sawtooth", o2Vol:75, o2On:true, o2Detune:8,
  o3Range:-2, o3Wave:"square",   o3Vol:65, o3On:true, o3Detune:-6,
  noiseVol:10, noiseOn:false, noiseType:"white",
  glide:20, lfoRate:5.5, lfoDepth:15,
  driveMode:"off", drive:45, reverb:25,
  filterMode:"lowpass", filterMod:false, kbCtrl1:true, kbCtrl2:false, fDecayOn:true, lDecayOn:true,
  cutoff:1400, reso:38, contour:60, fAttack:10, fDecay:280, fSustain:20,
  attack:10, decay:220, sustain:75
};

const RANGES = [["32'",-2],["16'",-1],["8'",0],["4'",1],["2'",2]];
const WAVES  = [["Tri","triangle"],["Saw","sawtooth"],["Sqr","square"]];
const PRESETS = {
  bass:  {o1Range:-1,o1Wave:"sawtooth",o1Vol:90,o1On:true, o2Range:-1,o2Wave:"sawtooth",o2Vol:80,o2On:true,o2Detune:9,  o3Range:-2,o3Wave:"square",o3Vol:70,o3On:true,o3Detune:-5, noiseOn:false,noiseVol:5,noiseType:"white",  glide:25,lfoRate:5.5,lfoDepth:10, driveMode:"crunch",drive:35,reverb:15, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:false,fDecayOn:true, lDecayOn:true, cutoff:900, reso:42,contour:70,fAttack:5,  fDecay:240,fSustain:15, attack:5,  decay:220,sustain:65},
  lead:  {o1Range:0, o1Wave:"sawtooth",o1Vol:85,o1On:true, o2Range:0, o2Wave:"square",  o2Vol:70,o2On:true,o2Detune:12, o3Range:1, o3Wave:"triangle",o3Vol:45,o3On:true,o3Detune:-8,noiseOn:false,noiseVol:0,noiseType:"white",  glide:55,lfoRate:6.2,lfoDepth:28, driveMode:"disto", drive:45,reverb:30, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:true, lDecayOn:true, cutoff:1800,reso:48,contour:65,fAttack:8,  fDecay:320,fSustain:35, attack:8,  decay:300,sustain:80},
  waldo: {o1Range:0, o1Wave:"sawtooth",o1Vol:95,o1On:true, o2Range:0, o2Wave:"square",  o2Vol:85,o2On:true,o2Detune:14, o3Range:-1,o3Wave:"square",  o3Vol:60,o3On:true,o3Detune:-10,noiseOn:false,noiseVol:0,noiseType:"pink",   glide:35,lfoRate:6.5,lfoDepth:22, driveMode:"fuzz",  drive:80,reverb:25, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:false,lDecayOn:true, cutoff:2400,reso:36,contour:55,fAttack:5,  fDecay:260,fSustain:40, attack:5,  decay:180,sustain:90},
  pad:   {o1Range:0, o1Wave:"sawtooth",o1Vol:75,o1On:true, o2Range:0, o2Wave:"triangle",o2Vol:75,o2On:true,o2Detune:15, o3Range:-1,o3Wave:"sawtooth",o3Vol:60,o3On:true,o3Detune:-14,noiseOn:true,noiseVol:14,noiseType:"pink",   glide:80,lfoRate:3.2,lfoDepth:20, driveMode:"off",   drive:0, reverb:65, filterMode:"lowpass",filterMod:true, kbCtrl1:false,kbCtrl2:true, fDecayOn:true, lDecayOn:true, cutoff:1400,reso:22,contour:35,fAttack:280,fDecay:900,fSustain:50, attack:320,decay:650,sustain:85},
  acid:  {o1Range:-1,o1Wave:"sawtooth",o1Vol:100,o1On:true,o2Range:-1,o2Wave:"square",  o2Vol:40,o2On:false,o2Detune:0, o3Range:-2,o3Wave:"sawtooth",o3Vol:0,o3On:false,o3Detune:0, noiseOn:false,noiseVol:0,noiseType:"white",  glide:40,lfoRate:5.0,lfoDepth:18, driveMode:"disto", drive:65,reverb:20, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:false,fDecayOn:true, lDecayOn:false,cutoff:420, reso:82,contour:95,fAttack:3,  fDecay:180,fSustain:5,  attack:3,  decay:180,sustain:35},
  stylo: {o1Range:0, o1Wave:"square",  o1Vol:90,o1On:true, o2Range:0, o2Wave:"sawtooth",o2Vol:35,o2On:true,o2Detune:2,  o3Range:0, o3Wave:"triangle",o3Vol:0,o3On:false,o3Detune:0, noiseOn:false,noiseVol:0,noiseType:"white",  glide:0, lfoRate:6.0,lfoDepth:35, driveMode:"crunch",drive:40,reverb:20, filterMode:"lowpass",filterMod:false,kbCtrl1:true, kbCtrl2:true, fDecayOn:false,lDecayOn:false,cutoff:3600,reso:15,contour:10,fAttack:2,  fDecay:100,fSustain:80, attack:2,  decay:80, sustain:95}
};

function api(q){ fetch("/api/set?"+q,{method:"POST"}).catch(()=>{}); }
function showTab(id,el){
  document.querySelectorAll('.pane').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  document.getElementById(id).classList.add('active'); el.classList.add('active');
  if(id==='stylo' || id==='moog'){
    if(st.engine !== id){
      stopNote();
      st.engine = id;
      document.getElementById('engLbl').textContent = (id==='stylo') ? 'STYLOPHONE' : 'MINIMOOG';
      api('engine='+id);
    }
  }
}
function setLed(m){
  st.ledMode=m; document.getElementById('vLed').textContent=m;
  ['blink','octave','rainbow','off'].forEach(k=>document.getElementById('led_'+k).classList.toggle('on',k===m));
  api('ledMode='+m);
}
function setOct(v){ st.octave=Math.max(-2,Math.min(2,v)); document.getElementById('vOct').textContent=st.octave; api('octave='+st.octave); }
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
  if(voice && voice.engine==='stylo'){
    if(k==='vibrato' && voice.lfoGain) voice.lfoGain.gain.setTargetAtTime((v/100)*45, ctx.currentTime, 0.02);
    if(k==='reverb') updateMasterFx(st.driveMode, st.drive, v);
    if(k==='drive')  updateMasterFx(st.driveMode, v, st.reverb);
  }
  api(k+'='+v);
}
function setStyloDriveMode(m){
  st.driveMode = m;
  document.getElementById('vSDrvM').textContent = m.charAt(0).toUpperCase()+m.slice(1);
  ['off','crunch','disto','fuzz'].forEach(k=>document.getElementById('sd_'+k).classList.toggle('on',k===m));
  if(st.engine==='stylo') updateMasterFx(m, st.drive, st.reverb);
  api('driveMode='+m);
}
function setMoogDriveMode(m){
  moog.driveMode = m;
  syncMoogUI();
  if(st.engine==='moog') updateMasterFx(m, moog.drive, moog.reverb);
  api('mDriveMode='+m);
}

// --- Construction des sélecteurs d'oscillateurs Minimoog ---
function buildOscUI(n){
  const rBox = document.getElementById(`o${n}_rng`);
  const wBox = document.getElementById(`o${n}_wav`);
  RANGES.forEach(([txt,val])=>{
    const b=document.createElement('button'); b.className='pill'; b.textContent=txt; b.dataset.v=val;
    b.onclick=()=>{ moog[`o${n}Range`]=val; syncMoogUI(); api(`o${n}Range=${val}`); };
    rBox.appendChild(b);
  });
  WAVES.forEach(([txt,val])=>{
    const b=document.createElement('button'); b.className='pill'; b.textContent=txt; b.dataset.v=val;
    b.onclick=()=>{ moog[`o${n}Wave`]=val; syncMoogUI(); api(`o${n}Wave=${val}`); };
    wBox.appendChild(b);
  });
}
[1,2,3].forEach(buildOscUI);

function setDetune(n, val){
  const k = `o${n}Detune`, lbl = `v_o${n}d`, inp = `m_o${n}d`;
  document.getElementById(inp).value = val;
  setMoog(k, val, lbl, ' ct', true);
}
function setMoog(k,v,lbl,suf,signed){
  moog[k]=v;
  if(lbl){
    const s = (signed && v>0 ? '+' : '') + v + (suf||'');
    document.getElementById(lbl).textContent=s;
  }
  if(st.engine==='moog'){
    if(k==='drive')  updateMasterFx(moog.driveMode, v, moog.reverb);
    if(k==='reverb') updateMasterFx(moog.driveMode, moog.drive, v);
    if((k==='o2Detune' || k==='o3Detune') && voice && voice.engine==='moog'){
      voice.oscs.forEach(x=>{
        if(k==='o2Detune' && x.n===2){ x.detune=v; x.osc.detune.setTargetAtTime(v, ctx.currentTime, 0.01); }
        if(k==='o3Detune' && x.n===3){ x.detune=v; x.osc.detune.setTargetAtTime(v, ctx.currentTime, 0.01); }
      });
    }
  }
  api(k+'='+v);
}
function togMoog(k,el){
  moog[k]=!moog[k];
  syncMoogUI();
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
  api('filterMode='+moog.filterMode);
}
function keyTrackAmount(){
  return (moog.kbCtrl1 ? 1/3 : 0) + (moog.kbCtrl2 ? 2/3 : 0);
}
function trackedCutoff(baseHz){
  // Asservissement du filtre à la note jouée (référence A3 = 220 Hz)
  const kt = keyTrackAmount();
  const c = moog.cutoff * Math.pow(baseHz / 220, kt);
  return Math.max(60, Math.min(18000, c));
}
function syncMoogUI(){
  [1,2,3].forEach(n=>{
    const rv=moog[`o${n}Range`], wv=moog[`o${n}Wave`];
    document.querySelectorAll(`#o${n}_rng .pill`).forEach(b=>b.classList.toggle('on',+b.dataset.v===rv));
    document.querySelectorAll(`#o${n}_wav .pill`).forEach(b=>b.classList.toggle('on',b.dataset.v===wv));
    const rTxt=(RANGES.find(x=>x[1]===rv)||["8'"])[0];
    const wTxt=(WAVES.find(x=>x[1]===wv)||["Saw"])[0];
    document.getElementById(`m_o${n}_info`).textContent=rTxt+' · '+wTxt;
  });
  const mapVal = [
    ['m_o2d','o2Detune','v_o2d',' ct',true], ['m_o3d','o3Detune','v_o3d',' ct',true],
    ['m_v1','o1Vol'], ['m_v2','o2Vol'], ['m_v3','o3Vol'], ['m_vn','noiseVol'],
    ['m_gld','glide','v_gld',' ms'], ['m_lfd','lfoDepth','v_lfd','%'],
    ['m_drv','drive','v_mdrv','%'], ['m_rev','reverb','v_mrev','%'],
    ['m_cut','cutoff','v_cut',' Hz'], ['m_res','reso','v_res','%'],
    ['m_cnt','contour','v_cnt','%'], ['m_fatk','fAttack','v_fatk',' ms'],
    ['m_fdk','fDecay','v_fdk',' ms'], ['m_fsus','fSustain','v_fsus','%'],
    ['m_atk','attack','v_atk',' ms'], ['m_dec','decay','v_dec',' ms'],
    ['m_sus','sustain','v_sus','%']
  ];
  mapVal.forEach(([id,k,lbl,suf,sgn])=>{
    document.getElementById(id).value = moog[k];
    if(lbl) document.getElementById(lbl).textContent=(sgn&&moog[k]>0?'+':'')+moog[k]+(suf||'');
  });
  document.getElementById('m_lfr').value = Math.round(moog.lfoRate*10);
  document.getElementById('v_lfr').textContent = moog.lfoRate.toFixed(1)+' Hz';
  [['sw_o1','o1On'],['sw_o2','o2On'],['sw_o3','o3On'],['sw_ns','noiseOn'],
   ['sw_fmod','filterMod'],['sw_kb1','kbCtrl1'],['sw_kb2','kbCtrl2'],
   ['sw_fdec','fDecayOn'],['sw_ldec','lDecayOn']].forEach(([id,k])=>{
    const b=document.getElementById(id); b.classList.toggle('on',moog[k]); b.textContent=moog[k]?'ON':'OFF';
  });
  const nt=document.getElementById('sw_nt'); nt.textContent=(moog.noiseType==='white')?'WHT':'PNK';
  const fm=document.getElementById('sw_fmode'); fm.textContent=(moog.filterMode==='lowpass')?'LO (LPF)':'HI (HPF)';
  document.getElementById('v_kbPct').textContent = Math.round(keyTrackAmount()*100) + '%';
  document.getElementById('v_mdrvM').textContent = moog.driveMode.charAt(0).toUpperCase()+moog.driveMode.slice(1);
  document.querySelectorAll('#m_drv_sel .pill').forEach(b=>b.classList.toggle('on',b.dataset.m===moog.driveMode));
}
function loadPreset(name, btn){
  Object.assign(moog, PRESETS[name]);
  document.querySelectorAll('.preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  syncMoogUI();
}
syncMoogUI();

// --- MOTEUR WEBAUDIO LOCAL LÉGER (1 bus FX partagé + normalisation + limiteur doux) ---
let ctx = null, voice = null, noiseBuf = null, pinkBuf = null;
let fxIn = null, fxShaper = null, fxCab = null, fxDriveTrim = null, fxRevWet = null, masterComp = null;
function ensureAudio(){
  if(!ctx){
    const AC = window.AudioContext || window.webkitAudioContext;
    ctx = new AC();
    const len = ctx.sampleRate * 2;
    noiseBuf = ctx.createBuffer(1, len, ctx.sampleRate);
    pinkBuf  = ctx.createBuffer(1, len, ctx.sampleRate);
    const w = noiseBuf.getChannelData(0), p = pinkBuf.getChannelData(0);
    let b0=0,b1=0,b2=0,b3=0,b4=0,b5=0,b6=0;
    for(let i=0;i<len;i++){
      const white = Math.random()*2 - 1;
      w[i] = white;
      b0 = 0.99886*b0 + white*0.0555179; b1 = 0.99332*b1 + white*0.0750759;
      b2 = 0.96900*b2 + white*0.1538520; b3 = 0.86650*b3 + white*0.3104856;
      b4 = 0.55000*b4 + white*0.5329522; b5 = -0.7616*b5 - white*0.0168980;
      p[i] = (b0+b1+b2+b3+b4+b5+b6 + white*0.5362) * 0.11; b6 = white*0.115926;
    }
    // Bus FX unique + compresseur/limiteur master pour un volume homogène
    fxIn = ctx.createGain();
    fxShaper = ctx.createWaveShaper();
    fxShaper.oversample = 'none';
    fxCab = ctx.createBiquadFilter(); fxCab.type = 'lowpass'; fxCab.frequency.value = 4800;
    fxDriveTrim = ctx.createGain(); fxDriveTrim.gain.value = 1.0;

    masterComp = ctx.createDynamicsCompressor();
    masterComp.threshold.value = -14;
    masterComp.knee.value = 12;
    masterComp.ratio.value = 6;
    masterComp.attack.value = 0.005;
    masterComp.release.value = 0.12;
    masterComp.connect(ctx.destination);

    const dly = ctx.createDelay(0.5); dly.delayTime.value = 0.16;
    const fb = ctx.createGain(); fb.gain.value = 0.38;
    fxRevWet = ctx.createGain(); fxRevWet.gain.value = 0.15;

    fxIn.connect(fxShaper); fxShaper.connect(fxCab); fxCab.connect(fxDriveTrim);
    fxDriveTrim.connect(masterComp);
    fxDriveTrim.connect(dly); dly.connect(fb); fb.connect(dly);
    dly.connect(fxRevWet); fxRevWet.connect(masterComp);
  }
  if(ctx.state === 'suspended') ctx.resume();
}
function updateMasterFx(driveMode, driveAmt, reverbAmt){
  if(!ctx || !fxShaper) return;
  fxShaper.curve = makeDriveCurve(driveMode, driveAmt);
  fxCab.frequency.setTargetAtTime(driveMode==='fuzz' ? 3400 : 5200, ctx.currentTime, 0.02);
  // Compensation de gain automatique selon le mode de saturation
  const amt = Math.max(0, Math.min(100, driveAmt)) / 100;
  let trim = 1.0;
  if(driveMode === 'crunch')     trim = 1.0 - 0.30 * amt;
  else if(driveMode === 'disto') trim = 0.85 - 0.35 * amt;
  else if(driveMode === 'fuzz')  trim = 0.72 - 0.34 * amt;
  fxDriveTrim.gain.setTargetAtTime(trim, ctx.currentTime, 0.02);
  fxRevWet.gain.setTargetAtTime((reverbAmt/100)*0.55, ctx.currentTime, 0.02);
}
function toggleWebAudio(){
  st.webAudio = !st.webAudio;
  const b = document.getElementById('btnWebAudio');
  b.classList.toggle('on', st.webAudio);
  b.textContent = st.webAudio ? '🔊 Son navigateur : ON' : '🔇 Son navigateur : OFF';
  if(st.webAudio) ensureAudio();
  else stopNote();
}
function noteFreq(idx){
  // Touche 0 = A3 (220 Hz) à octave 0
  return 220 * Math.pow(2, (idx + st.octave*12) / 12);
}
// --- Courbes de saturation analogique 70s (Crunch / Disto / Fuzz) ---
function makeDriveCurve(mode, amount){
  const n = 256, curve = new Float32Array(n);
  const amt = Math.max(0, Math.min(100, amount)) / 100;
  for(let i=0;i<n;i++){
    const x = (i*2)/n - 1;
    if(mode==='off' || amt<=0.01){
      curve[i] = x;
    } else if(mode==='crunch'){
      const k = 1 + amt * 7;
      curve[i] = Math.tanh(x * k + 0.12 * amt) * 0.92;
    } else if(mode==='disto'){
      const k = 4 + amt * 26;
      curve[i] = ((1 + k) * x) / (1 + k * Math.abs(x)) * 0.85;
    } else {
      const k = 10 + amt * 65;
      const y = Math.tanh(x * k);
      curve[i] = (y > 0 ? Math.pow(y, 0.55) : -Math.pow(-y, 0.7)) * 0.78;
    }
  }
  return curve;
}

function playNote(idx){
  if(!st.webAudio) return;
  ensureAudio();
  const now = ctx.currentTime;
  const baseHz = noteFreq(idx);

  // Si déjà une note active dans le même moteur, glissando fluide (+ suivi clavier du filtre !)
  if(voice && voice.engine === st.engine){
    const g = (st.engine === 'moog') ? (moog.glide / 1000) : 0.008;
    const tau = Math.max(0.004, g/3);
    voice.oscs.forEach(({osc, range, detune})=>{
      const f = baseHz * Math.pow(2, range);
      osc.frequency.cancelScheduledValues(now);
      osc.frequency.setTargetAtTime(f, now, tau);
      osc.detune.setValueAtTime(detune, now);
    });
    if(st.engine === 'moog' && voice.filters){
      const tc = trackedCutoff(baseHz);
      const susCut = Math.min(18000, tc + (moog.contour/100)*(moog.fSustain/100)*6500);
      voice.filters.forEach(fl=>{
        fl.frequency.cancelScheduledValues(now);
        fl.frequency.setTargetAtTime(susCut, now, tau);
      });
    }
    return;
  }
  if(voice) stopNote();

  // --- MOTEUR 1 : STYLOPHONE CLASSIQUE (1 OSC + Vibrato + Drive 70s + Réverbe) ---
  if(st.engine === 'stylo'){
    const osc = ctx.createOscillator();
    osc.type = STYLO_WAVES[st.wave] || 'sawtooth';
    osc.frequency.setValueAtTime(baseHz, now);

    const tone = ctx.createBiquadFilter();
    tone.type = 'lowpass'; tone.frequency.value = 3800; tone.Q.value = 1.2;

    const vca = ctx.createGain();
    vca.gain.setValueAtTime(0.0001, now);
    vca.gain.linearRampToValueAtTime(0.28, now + 0.006);

    const lfo = ctx.createOscillator(), lfoGain = ctx.createGain();
    lfo.frequency.value = 6.2;
    lfoGain.gain.value = (st.vibrato / 100) * 45;
    lfo.connect(lfoGain); lfoGain.connect(osc.detune); lfo.start(now);

    osc.connect(tone); tone.connect(vca); vca.connect(fxIn);
    updateMasterFx(st.driveMode, st.drive, st.reverb);

    osc.start(now);
    voice = { engine:'stylo', oscs:[{osc, range:0, detune:0}], lfo, lfoGain, nSrc:null, vca };
    return;
  }

  // --- MOTEUR 2 : MODEL D (3 OSC + White/Pink Noise + Filtre 24dB LO/HI + KB Ctrl 1/2 + Filter Mod) ---
  const f1 = ctx.createBiquadFilter(); f1.type = moog.filterMode;
  const f2 = ctx.createBiquadFilter(); f2.type = moog.filterMode;
  const Q = 0.7 + (moog.reso/100)*14;
  f1.Q.value = Q*0.65; f2.Q.value = Q*0.65;
  const cut = trackedCutoff(baseHz);
  const peak = Math.min(18000, cut + (moog.contour/100)*7500);
  const fSus = Math.min(18000, cut + (moog.contour/100)*(moog.fSustain/100)*7500);
  [f1,f2].forEach(f=>{
    f.frequency.setValueAtTime(cut, now);
    f.frequency.linearRampToValueAtTime(peak, now + moog.fAttack/1000);
    f.frequency.exponentialRampToValueAtTime(Math.max(60, fSus), now + (moog.fAttack + moog.fDecay)/1000);
  });

  const vca = ctx.createGain();
  vca.gain.setValueAtTime(0.0001, now);
  vca.gain.linearRampToValueAtTime(0.32, now + moog.attack/1000);
  vca.gain.linearRampToValueAtTime(0.32*(moog.sustain/100), now + (moog.attack+moog.decay)/1000);

  f1.connect(f2); f2.connect(vca); vca.connect(fxIn);
  updateMasterFx(moog.driveMode, moog.drive, moog.reverb);

  const lfo = ctx.createOscillator(), lfoGain = ctx.createGain();
  lfo.frequency.value = moog.lfoRate;
  lfoGain.gain.value = (moog.lfoDepth/100) * 35;
  lfo.connect(lfoGain);
  if(moog.filterMod){
    const fmGain = ctx.createGain();
    fmGain.gain.value = (moog.lfoDepth/100) * cut * 0.65;
    lfo.connect(fmGain); fmGain.connect(f1.frequency); fmGain.connect(f2.frequency);
  }
  lfo.start(now);

  // Normalisation douce du mixeur (évite les écarts entre 1 osc et 3 osc + noise)
  const activeSum =
    (moog.o1On ? moog.o1Vol/100 : 0) +
    (moog.o2On ? moog.o2Vol/100 : 0) +
    (moog.o3On ? moog.o3Vol/100 : 0) +
    (moog.noiseOn ? (moog.noiseVol/100)*0.6 : 0);
  const mixNorm = 0.72 / Math.max(0.8, Math.sqrt(activeSum));

  const oscs = [];
  [[1,moog.o1On,moog.o1Range,moog.o1Wave,moog.o1Vol,0],
   [2,moog.o2On,moog.o2Range,moog.o2Wave,moog.o2Vol,moog.o2Detune],
   [3,moog.o3On,moog.o3Range,moog.o3Wave,moog.o3Vol,moog.o3Detune]].forEach(([n,on,rng,wav,vol,det])=>{
    if(!on || vol<=0) return;
    const o = ctx.createOscillator(), g = ctx.createGain();
    o.type = wav; o.frequency.value = baseHz * Math.pow(2, rng); o.detune.value = det;
    g.gain.value = (vol/100) * mixNorm;
    lfoGain.connect(o.detune);
    o.connect(g); g.connect(f1); o.start(now);
    oscs.push({n, osc:o, range:rng, detune:det});
  });

  let nSrc = null;
  if(moog.noiseOn && moog.noiseVol>0){
    nSrc = ctx.createBufferSource(); nSrc.buffer = (moog.noiseType==='pink') ? pinkBuf : noiseBuf; nSrc.loop = true;
    const ng = ctx.createGain(); ng.gain.value = (moog.noiseVol/100) * 0.55 * mixNorm;
    nSrc.connect(ng); ng.connect(f1); nSrc.start(now);
  }
  voice = { engine:'moog', oscs, filters:[f1,f2], baseCut:cut, lfo, lfoGain, nSrc, vca };
}
function stopNote(){
  if(!voice || !ctx) return;
  const now = ctx.currentTime;
  const rel = (voice.engine === 'stylo') ? 0.035 : (moog.lDecayOn ? Math.max(0.03, moog.decay/1000) : 0.025);
  const v = voice; voice = null;
  if(v.engine === 'moog' && v.filters && moog.fDecayOn){
    const fRel = Math.max(0.03, moog.fDecay/1000);
    v.filters.forEach(fl=>{
      fl.frequency.cancelScheduledValues(now);
      fl.frequency.setValueAtTime(Math.max(60, fl.frequency.value), now);
      fl.frequency.exponentialRampToValueAtTime(Math.max(60, v.baseCut), now + fRel);
    });
  }
  v.vca.gain.cancelScheduledValues(now);
  v.vca.gain.setValueAtTime(Math.max(0.0001, v.vca.gain.value), now);
  v.vca.gain.exponentialRampToValueAtTime(0.0001, now + rel);
  setTimeout(()=>{
    v.oscs.forEach(x=>{try{x.osc.stop();}catch(e){}});
    try{v.lfo.stop();}catch(e){}
    if(v.nSrc) try{v.nSrc.stop();}catch(e){}
    try{v.vca.disconnect();}catch(e){}
  }, rel*1000 + 60);
}

// --- TR-808 Séquenceur 16 pas + synthèse WebAudio ---
const TR_TRACKS = [
  {name:"BD", pat:[1,0,0,0, 1,0,0,0, 1,0,0,0, 1,0,1,0]},
  {name:"SD", pat:[0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,0]},
  {name:"CH", pat:[1,0,1,0, 1,0,1,0, 1,0,1,0, 1,0,1,1]},
  {name:"CP", pat:[0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,0]}
];
const seqBox = document.getElementById('seq');
TR_TRACKS.forEach((tr,ti)=>{
  const r=document.createElement('div'); r.className='seq-row';
  r.innerHTML=`<div class="seq-lbl">${tr.name}</div>`;
  tr.pat.forEach((on,si)=>{
    const s=document.createElement('div');
    const grp = 'g'+(Math.floor(si/4)+1);
    s.className=`step ${grp}`+(on?' on':'');
    s.dataset.t=ti; s.dataset.s=si;
    s.onclick=()=>{ tr.pat[si]=tr.pat[si]?0:1; s.classList.toggle('on',!!tr.pat[si]); };
    r.appendChild(s);
  });
  seqBox.appendChild(r);
});

let trTimer=null, trStep=0;
function trig808(name){
  if(!st.webAudio) return;
  ensureAudio();
  const now=ctx.currentTime;
  const out = masterComp || ctx.destination;
  if(name==="BD"){
    const o=ctx.createOscillator(), g=ctx.createGain();
    o.frequency.setValueAtTime(145,now); o.frequency.exponentialRampToValueAtTime(42,now+0.12);
    g.gain.setValueAtTime(0.65,now); g.gain.exponentialRampToValueAtTime(0.001,now+0.35);
    o.connect(g); g.connect(out); o.start(now); o.stop(now+0.36);
  } else if(name==="SD" || name==="CP"){
    const n=ctx.createBufferSource(); n.buffer=noiseBuf;
    const f=ctx.createBiquadFilter(); f.type='bandpass'; f.frequency.value=(name==="CP"?1500:1100);
    const g=ctx.createGain(); g.gain.setValueAtTime(0.32,now); g.gain.exponentialRampToValueAtTime(0.001,now+0.16);
    n.connect(f); f.connect(g); g.connect(out); n.start(now); n.stop(now+0.17);
  } else if(name==="CH"){
    const n=ctx.createBufferSource(); n.buffer=noiseBuf;
    const f=ctx.createBiquadFilter(); f.type='highpass'; f.frequency.value=7500;
    const g=ctx.createGain(); g.gain.setValueAtTime(0.20,now); g.gain.exponentialRampToValueAtTime(0.001,now+0.045);
    n.connect(f); f.connect(g); g.connect(out); n.start(now); n.stop(now+0.05);
  }
}
function startTrLoop(){
  if(trTimer) clearInterval(trTimer);
  const stepMs = (60000 / st.bpm) / 4;
  trTimer = setInterval(()=>{
    document.querySelectorAll('.step.now').forEach(el=>el.classList.remove('now'));
    TR_TRACKS.forEach((tr,ti)=>{
      const el=document.querySelector(`.step[data-t="${ti}"][data-s="${trStep}"]`);
      if(el) el.classList.add('now');
      if(tr.pat[trStep]) trig808(tr.name);
    });
    trStep = (trStep + 1) % 16;
  }, stepMs);
}
function setBpm(v){
  st.bpm=v; document.getElementById('vBpm').textContent=v+' BPM'; api('bpm='+v);
  if(st.trPlay) startTrLoop();
}
function toggleTr(){
  st.trPlay = st.trPlay ? 0 : 1;
  const b=document.getElementById('btnTr');
  b.textContent = st.trPlay ? '⏹ Stop TR-808' : '▶ Play TR-808';
  b.classList.toggle('acc', !!st.trPlay);
  document.getElementById('vTr').textContent = st.trPlay ? 'Playing' : 'Stop';
  api('trPlay='+st.trPlay);
  if(st.trPlay){ trStep=0; startTrLoop(); }
  else { clearInterval(trTimer); trTimer=null; document.querySelectorAll('.step.now').forEach(el=>el.classList.remove('now')); }
}

// --- Clavier Stylophone SVG (clic + glissando continu) ---
let pointerDown = false, activePad = null;
function hitPad(pad){
  if(!pad || pad === activePad) return;
  if(activePad) activePad.classList.remove('hit');
  activePad = pad;
  pad.classList.add('hit');
  const idx = +pad.getAttribute('data-i'), name = pad.getAttribute('data-n');
  document.getElementById('lastNote').textContent = 'Touche '+name+' · oct '+st.octave;
  api('note='+idx);
  playNote(idx);
}
function releasePad(){
  pointerDown = false;
  if(activePad){ activePad.classList.remove('hit'); activePad = null; }
  stopNote();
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
window.addEventListener('pointerup', releasePad);
window.addEventListener('pointercancel', releasePad);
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
  window.addEventListener('touchend', releasePad);
  window.addEventListener('touchcancel', releasePad);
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
  if(tag==='INPUT' || tag==='TEXTAREA' || tag==='SELECT') return;
  const k = e.key.toLowerCase();
  if(!(k in AZERTY_MAP)) return;
  e.preventDefault();
  const idx = AZERTY_MAP[k];
  if(!heldKeys.includes(idx)) heldKeys.push(idx);
  const p = padByIdx(idx);
  if(p) hitPad(p);
});
window.addEventListener('keyup', e=>{
  const k = e.key.toLowerCase();
  if(!(k in AZERTY_MAP)) return;
  const idx = AZERTY_MAP[k];
  const pos = heldKeys.indexOf(idx);
  if(pos !== -1) heldKeys.splice(pos, 1);
  if(heldKeys.length > 0){
    const prev = padByIdx(heldKeys[heldKeys.length - 1]);
    if(prev) hitPad(prev);
  } else if(!pointerDown){
    releasePad();
  }
});

// --- Wi-Fi & État ESP32 ---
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
  const sel=document.getElementById('wList'); sel.innerHTML='<option>Scan en cours...</option>';
  fetch('/api/wifi/scan').then(r=>r.json()).then(list=>{
    sel.innerHTML='<option value="">— Choisir un réseau ('+list.length+') —</option>';
    list.forEach(n=>{ const o=document.createElement('option'); o.value=n.ssid; o.textContent=n.ssid+' ('+n.rssi+' dBm)'; sel.appendChild(o); });
  }).catch(()=>{ sel.innerHTML='<option>Erreur de scan</option>'; });
}
function saveWifi(){
  const ssid=document.getElementById('wSsid').value.trim(), pass=document.getElementById('wPass').value;
  if(!ssid){ alert('Entre ou choisis un SSID'); return; }
  const body='ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass);
  fetch('/api/wifi/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body})
    .then(()=>{ document.getElementById('wStat').textContent='Connexion...'; setTimeout(refreshState,4000); });
}
function forgetWifi(){ fetch('/api/wifi/forget',{method:'POST'}).then(()=>setTimeout(refreshState,500)); }
refreshState();
</script>
</body>
</html>

)rawliteral";

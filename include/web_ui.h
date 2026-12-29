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
    display:flex; align-items:center; gap:7px; cursor:pointer;
  }
  .status:hover{border-color:var(--gold2)}
  .status.open{border-color:var(--gold);background:#29241a}
  .dot{width:9px;height:9px;border-radius:50%;background:var(--gold);box-shadow:0 0 8px var(--gold)}
  .audio-btn{
    background:#1b1a18; color:var(--cream); border:1px solid var(--gold);
    border-radius:999px; padding:5px 12px; font-size:.78rem; font-weight:700;
    cursor:pointer; letter-spacing:.03em;
  }
  .audio-btn.on{background:linear-gradient(135deg,var(--gold2),var(--gold));color:#14120e;box-shadow:0 0 12px rgba(212,175,55,.45)}

  /* --- Onglets (6 machines + Mixer) --- */
  .tabs{display:grid;grid-template-columns:repeat(auto-fit,minmax(86px,1fr));gap:4px;margin-bottom:10px}
  .tab{
    background:linear-gradient(180deg,#2a2825,#1c1a18); border:1px solid var(--bdr);
    color:var(--mut); padding:8px 3px; border-radius:8px;
    font-weight:800; letter-spacing:.03em; text-transform:uppercase; font-size:.69rem;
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
  .ovl-led{display:inline-block;width:8px;height:8px;border-radius:50%;background:#3a1410;border:1px solid #111;vertical-align:middle;margin-left:5px;transition:background .08s,box-shadow .08s}
  .sub-hd{font-size:.64rem;font-weight:900;letter-spacing:.1em;color:#a8a49b;text-transform:uppercase;text-align:center;border-top:1px solid #2e2e33;padding-top:5px;margin:6px 0 5px}

  /* --- TR-808 & TR-909 CHASSIS (Double skin authentique) --- */
  .tr-box{border-radius:12px;padding:12px 14px;border:2px solid #2b2926;box-shadow:0 12px 28px rgba(0,0,0,.55);transition:background .2s,color .2s}
  .tr-box.m808{background:linear-gradient(180deg,#252423,#171615);color:#ece7dc;border-color:#44413c}
  .tr-box.m909{background:linear-gradient(180deg,#dfdcd0,#ccc8ba);color:#1f1e1c;border-color:#9b9687}
  .tr-head{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;padding-bottom:8px;margin-bottom:10px;border-bottom:2px solid rgba(128,128,128,.35)}
  .tr-brand{font-weight:900;font-size:1.1rem;letter-spacing:.06em;display:flex;align-items:center;gap:8px}
  .m808 .tr-brand{color:#e8632b}
  .m808 .tr-brand small{color:#d8d2c5;font-size:.72rem;letter-spacing:.12em}
  .m909 .tr-brand{color:#232325}
  .m909 .tr-brand small{color:#e06224;font-size:.72rem;letter-spacing:.12em}
  .tr-sw{display:flex;gap:4px}
  .tr-sw button{padding:5px 11px;border-radius:5px;border:1px solid #555;font-weight:900;font-size:.74rem;cursor:pointer;background:#1a1918;color:#ccc}
  .tr-sw button.on808{background:#e8632b;color:#fff;border-color:#ff9364}
  .tr-sw button.on909{background:#e6e2d5;color:#1a1a1c;border-color:#e06224;box-shadow:inset 0 0 0 1px #e06224}

  .tr-top{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:8px;margin-bottom:10px}
  .tr-ctl{border-radius:7px;padding:8px 10px;border:1px solid rgba(128,128,128,.3)}
  .m808 .tr-ctl{background:#121110}
  .m909 .tr-ctl{background:#c5c1b2}
  .tr-ctl label{display:flex;justify-content:space-between;font-size:.68rem;font-weight:800;text-transform:uppercase;margin-bottom:5px;letter-spacing:.05em}
  .m808 .tr-ctl label{color:#e8c56b}
  .m909 .tr-ctl label{color:#2c2b28}

  .tr-insts{display:grid;grid-template-columns:repeat(5,1fr);gap:5px;margin-bottom:10px}
  .inst-btn{
    border-radius:6px;padding:6px 4px;cursor:pointer;text-align:center;font-weight:900;font-size:.72rem;
    border:1px solid rgba(128,128,128,.4);position:relative;display:flex;flex-direction:column;align-items:center;gap:3px;
  }
  .m808 .inst-btn{background:#1c1b1a;color:#e6dfc8}
  .m808 .inst-btn.sel{background:#e8dfbe;color:#151412;border-color:#fff}
  .m909 .inst-btn{background:#3a3936;color:#f08843}
  .m909 .inst-btn.sel{background:#e06224;color:#fff;border-color:#222}
  .inst-led{width:7px;height:7px;border-radius:50%;background:#3a1410}
  .inst-led.lit{background:#ff3b22;box-shadow:0 0 7px #ff3b22}

  .tr-params{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px;margin-bottom:10px}
  .tr-pads-wrap{overflow-x:auto;padding-bottom:4px}
  .tr-pads{display:grid;grid-template-columns:repeat(16,minmax(32px,1fr));gap:4px;min-width:540px}
  .tpad{
    border-radius:5px;padding:5px 2px 7px;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:6px;
    border:1px solid #111;user-select:none;transition:transform .05s;
  }
  .tpad:active{transform:translateY(1px)}
  .tpad .num{font-size:.64rem;font-weight:800;opacity:.85}
  .tpad .pled{width:8px;height:8px;border-radius:50%;background:#2b1111;border:1px solid rgba(0,0,0,.4)}
  .tpad.on .pled{background:#ff2e1a;box-shadow:0 0 8px #ff2e1a}
  .tpad.acc .pled{background:#ffffff;box-shadow:0 0 10px #ffffff, 0 0 4px #ffe580;border-color:#fff}
  .tpad.now{outline:2px solid #fff;z-index:2}
  .m909 .tpad.now{outline:2px solid #e06224}
  /* Couleurs iconiques TR-808 */
  .m808 .tpad.g1{background:linear-gradient(180deg,#e64b3c,#b82e22);color:#fff}
  .m808 .tpad.g2{background:linear-gradient(180deg,#f07d32,#c95a14);color:#fff}
  .m808 .tpad.g3{background:linear-gradient(180deg,#edd047,#c4a41d);color:#1a1608}
  .m808 .tpad.g4{background:linear-gradient(180deg,#f2ebd9,#cfc5ad);color:#1a1608}
  /* Boutons carrés gris-beige TR-909 */
  .m909 .tpad{background:linear-gradient(180deg,#ece8db,#bdb8a8);color:#222;border-color:#7c786c}
  .m909 .tpad.on{background:linear-gradient(180deg,#f7f3e8,#cfc9b8)}
  .tr-start{
    width:100%;padding:8px;border-radius:6px;font-weight:900;letter-spacing:.06em;cursor:pointer;font-size:.82rem;
    border:2px solid #181715;background:linear-gradient(180deg,#f3873e,#d45318);color:#fff;
  }
  .tr-start.playing{background:linear-gradient(180deg,#44c45c,#248a38);border-color:#13471d}
  .m909 .tr-start{background:linear-gradient(180deg,#f5f2e8,#d5d0c1);color:#1f1e1c;border-color:#5a574f}
  .m909 .tr-start.playing{background:#e06224;color:#fff;border-color:#8a340b}
  .tr-mini-grid{margin-top:8px;display:grid;gap:3px}
  .tr-mini-row{display:grid;grid-template-columns:34px repeat(16,1fr);gap:2px;align-items:center}
  .tr-mini-lbl{font-size:.6rem;font-weight:800;opacity:.75;cursor:pointer}
  .tr-mini-dot{height:8px;border-radius:2px;background:rgba(128,128,128,.22);cursor:pointer}
  .m808 .tr-mini-dot.on{background:#e8632b}
  .m909 .tr-mini-dot.on{background:#2c2b28}
  .tr-mini-dot.acc{background:#ffffff!important;box-shadow:0 0 5px rgba(255,255,255,.8)}
  .tr-mini-dot.now{outline:1px solid #fff}

  /* --- ROLAND TB-303 BASS LINE (Façade aluminium brossé argentée) --- */
  .tb-box{
    background:linear-gradient(180deg,#d7dbe0,#bcc1c7 55%,#c8ccd2);
    color:#16181c; border:2px solid #7d828a; border-radius:12px; padding:12px 14px;
    box-shadow:0 12px 28px rgba(0,0,0,.55), inset 0 1px 0 rgba(255,255,255,.7);
  }
  .tb-head{
    display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px;
    border-bottom:2px solid #2b2e33; padding-bottom:8px; margin-bottom:10px;
  }
  .tb-title{font-weight:900;font-size:1.15rem;letter-spacing:.04em;color:#141619;display:flex;align-items:baseline;gap:8px}
  .tb-title small{font-size:.7rem;font-weight:700;letter-spacing:.08em;color:#41464f;text-transform:uppercase}
  .tb-knobs{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:8px;margin-bottom:10px}
  .tb-ctl{background:rgba(255,255,255,.45);border:1px solid #8a9099;border-radius:6px;padding:7px 9px}
  .tb-ctl label{display:flex;justify-content:space-between;font-size:.66rem;font-weight:900;text-transform:uppercase;color:#1d2026;margin-bottom:4px;letter-spacing:.04em}
  .tb-ctl label span:last-child{color:#b03a16;font-family:ui-monospace,monospace}
  .tb-run{
    width:100%;padding:7px;border-radius:5px;font-weight:900;cursor:pointer;font-size:.78rem;
    background:linear-gradient(180deg,#eef0f2,#b7bcc4);color:#141619;border:2px solid #444850;
  }
  .tb-run.on{background:linear-gradient(180deg,#ff6a3a,#d63a14);color:#fff;border-color:#7d1f09}
  .tb-seq-wrap{overflow-x:auto;padding-bottom:4px}
  .tb-seq{display:grid;grid-template-columns:repeat(16,minmax(42px,1fr));gap:4px;min-width:690px}
  .tb-step{
    background:#e7eaee;border:1px solid #7c828b;border-radius:5px;padding:4px 2px;
    display:flex;flex-direction:column;align-items:center;gap:3px;
  }
  .tb-step.rest{opacity:.55;background:#cfd3d8}
  .tb-step.now{outline:2px solid #e0421b;background:#fff4ec;z-index:2}
  .tb-snum{font-size:.6rem;font-weight:800;color:#4a5059}
  .tb-note{
    width:100%;background:#1e2126;color:#f5d57a;border:none;border-radius:3px;
    font-size:.68rem;font-weight:900;padding:3px 1px;text-align:center;cursor:pointer;
  }
  .tb-step.rest .tb-note{background:#555a63;color:#cfd3d8}
  .tb-flags{display:flex;gap:2px;width:100%}
  .tb-flg{
    flex:1;font-size:.55rem;font-weight:900;border:1px solid #7d838c;border-radius:3px;
    background:#d5d9de;color:#333;padding:2px 0;cursor:pointer;text-align:center;
  }
  .tb-flg.acc.on{background:#e03e1a;color:#fff;border-color:#8a200a}
  .tb-flg.sld.on{background:#2468b8;color:#fff;border-color:#123b6e}
  .tb-flg.oct.up{background:#222;color:#f5d57a}
  .tb-flg.oct.dn{background:#5c4033;color:#fff}

  /* --- ROLAND JUNO-106 (Gris-bleu sombre + bandes Bleu/Rouge + Chorus jaune/orange) --- */
  .juno-box{
    background:linear-gradient(180deg,#232730,#181b22);
    color:#eef1f6; border:2px solid #3c424f; border-top:4px solid #2e78c7;
    border-radius:12px; padding:12px 14px;
    box-shadow:0 12px 28px rgba(0,0,0,.6);
  }
  .juno-head{
    display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px;
    border-bottom:2px solid #d94b34; padding-bottom:8px; margin-bottom:10px;
  }
  .juno-logo{font-weight:900;font-size:1.15rem;letter-spacing:.08em;color:#fff;display:flex;align-items:center;gap:8px}
  .juno-logo .jnum{color:#2e78c7;background:#eef1f6;padding:1px 7px;border-radius:3px;font-size:.86rem}
  .juno-logo small{font-size:.66rem;color:#d94b34;letter-spacing:.12em;text-transform:uppercase}
  .juno-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:9px}
  .juno-sec{background:#14171d;border:1px solid #39404f;border-radius:7px;overflow:hidden}
  .juno-bar{padding:4px 8px;font-size:.68rem;font-weight:900;letter-spacing:.14em;text-transform:uppercase;text-align:center;color:#fff}
  .juno-bar.blue{background:#2e78c7}
  .juno-bar.red{background:#d94b34}
  .juno-body{padding:9px 10px}
  .juno-ch{display:grid;grid-template-columns:repeat(4,1fr);gap:4px;margin-bottom:8px}
  .ch-btn{
    padding:7px 3px;border-radius:5px;border:1px solid #111;font-weight:900;font-size:.72rem;
    cursor:pointer;background:#262b35;color:#cfd5e0;
  }
  .ch-btn.on0{background:#525866;color:#fff}
  .ch-btn.on1{background:linear-gradient(180deg,#f5d742,#d4a914);color:#181508;box-shadow:0 0 10px rgba(245,215,66,.5)}
  .ch-btn.on2{background:linear-gradient(180deg,#ff8a3d,#d94b34);color:#fff;box-shadow:0 0 10px rgba(217,75,52,.55)}
  .ch-btn.on3{background:linear-gradient(180deg,#ffe066,#e85828);color:#141008;box-shadow:0 0 12px rgba(255,140,50,.65)}

  /* --- ARP ODYSSEY REV 3 (Noir mat + sérigraphie Orange vif & Blanc) --- */
  .arp-box{
    background:linear-gradient(180deg,#19191b,#101012);
    color:#f2efe9; border:2px solid #f06422; border-radius:12px; padding:12px 14px;
    box-shadow:0 14px 32px rgba(0,0,0,.68);
  }
  .arp-head{
    display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px;
    border-bottom:2px solid #f06422; padding-bottom:8px; margin-bottom:10px;
  }
  .arp-logo{font-weight:900;font-size:1.15rem;letter-spacing:.12em;color:#f06422;display:flex;align-items:baseline;gap:8px;text-transform:uppercase}
  .arp-logo span{color:#fff;font-size:1.05rem}
  .arp-logo small{font-size:.64rem;color:#c9c4ba;letter-spacing:.1em}
  .arp-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(205px,1fr));gap:9px}
  .arp-sec{background:#121214;border:1px solid #f06422;border-radius:7px;padding:9px 10px}
  .arp-bar{
    text-align:center;font-size:.68rem;font-weight:900;letter-spacing:.14em;
    color:#f06422;text-transform:uppercase;border-bottom:1px solid #3c261b;
    padding-bottom:4px;margin-bottom:7px;
  }
  .arp-box input[type=range]::-webkit-slider-thumb{border-color:#f06422}
  .arp-box .pill.on{background:#f06422;color:#fff;border-color:#ff9461}

  /* --- BANDEAU REBIRTH : BANQUES PATTERNS A-H + SONG MODE --- */
  .song-bar{
    background:linear-gradient(180deg,#201f1d,#141312);
    border:1px solid #443f37; border-left:4px solid var(--tr-org);
    border-radius:10px; padding:8px 10px; margin-bottom:10px;
    display:flex; flex-direction:column; gap:7px;
  }
  .song-top{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:6px}
  .song-lbl{font-size:.72rem;font-weight:900;letter-spacing:.08em;color:var(--gold2);text-transform:uppercase}
  .banks{display:flex;gap:3px;flex-wrap:wrap}
  .bk{
    min-width:34px;padding:3px 5px;border-radius:5px;border:1px solid #4a453d;
    background:#1b1a18;color:#b8b2a6;font-weight:900;font-size:.72rem;cursor:pointer;position:relative;
    display:inline-flex;flex-direction:column;align-items:center;line-height:1.05;
  }
  .bk small{font-size:.5rem;font-weight:700;opacity:.75;margin-top:1px}
  .bk.has::after{content:"";position:absolute;top:2px;right:2px;width:4px;height:4px;border-radius:50%;background:#44c45c}
  .bk.sel{background:var(--tr-org);color:#fff;border-color:#ff9b70}
  .bk.copy-target{border-color:#ffd452;box-shadow:0 0 8px rgba(255,212,82,.55);animation:none}
  .song-chain{display:flex;align-items:center;gap:4px;flex-wrap:wrap;font-size:.72rem}
  .sbar-chip{
    background:#262421;color:var(--cream);border:1px solid #524c42;border-radius:5px;
    padding:2px 4px 2px 7px;font-weight:800;cursor:pointer;font-size:.7rem;
    display:inline-flex;align-items:center;gap:4px;
  }
  .sbar-chip.now{background:var(--gold);color:#14120e;border-color:#fff;box-shadow:0 0 8px rgba(212,175,55,.6)}
  .sbar-del{
    background:rgba(0,0,0,.35);color:inherit;border:none;border-radius:3px;
    font-size:.66rem;font-weight:900;padding:0 4px;cursor:pointer;line-height:1.25;
  }
  .sbar-del:hover{background:#c93b2b;color:#fff}
  .song-hint{font-size:.66rem;color:#ffd452;background:rgba(232,93,36,.16);border:1px solid #e85d24;border-radius:5px;padding:4px 8px;display:none;align-items:center;justify-content:space-between;gap:8px}
  .song-hint.show{display:flex}

  /* --- BANDEAU ARPÉGIATEUR UNIVERSEL (Accords + Sync TR-808/909) --- */
  .arp-bar{
    background:linear-gradient(180deg,#1c212b,#12151c);
    border:1px solid #394459; border-left:4px solid #3d8ee6;
    border-radius:10px; padding:8px 10px; margin-bottom:10px;
    display:flex; flex-direction:column; gap:7px;
  }
  .arp-bar.on{border-color:#539df0;box-shadow:0 0 14px rgba(61,142,230,.22)}
  .arp-row{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
  .arp-bar select{width:auto;min-width:142px;margin:0;padding:4px 7px;font-size:.73rem;font-weight:700;background:#10131a;border-color:#44526b;color:var(--cream)}
  .arp-grp{display:flex;align-items:center;gap:3px;background:rgba(0,0,0,.28);border:1px solid #2e3748;border-radius:5px;padding:2px 5px}
  .arp-grp small{font-size:.6rem;font-weight:800;color:#8ea7cc;text-transform:uppercase;letter-spacing:.05em;margin-right:2px}
  .arp-grp .pill{flex:0 0 auto;min-width:24px;padding:3px 6px;font-size:.64rem}
  .arp-grp .pill.on{background:#3d8ee6;color:#fff;border-color:#7db9ff}
  .kpad.arp-lit{fill:#9ce0ff!important}

  /* --- TABLE DE MIXAGE (MIXER + MASTER FX) --- */
  .mix-desk{
    background:linear-gradient(180deg,#24262b,#16171a);
    border:2px solid #3f434d; border-top:4px solid var(--gold);
    border-radius:12px; padding:12px 14px; box-shadow:0 12px 28px rgba(0,0,0,.6);
  }
  .mix-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:10px}
  .strip{
    background:#131417; border:1px solid #353842; border-radius:8px; padding:10px;
    display:flex; flex-direction:column; gap:8px;
  }
  .strip-hd{
    text-align:center; font-size:.74rem; font-weight:900; letter-spacing:.1em;
    text-transform:uppercase; color:var(--gold2); border-bottom:1px solid #2e313a; padding-bottom:5px;
  }
  .strip-sends{display:grid;grid-template-columns:1fr 1fr;gap:5px}
  .snd-btn{
    padding:6px 4px; border-radius:5px; border:1px solid #3c404b; background:#1e2026;
    color:#9fa6b4; font-weight:900; font-size:.68rem; cursor:pointer; text-align:center;
  }
  .snd-btn.drv.on{background:linear-gradient(180deg,#f05d36,#c93418);color:#fff;border-color:#ff9473;box-shadow:0 0 8px rgba(240,93,54,.45)}
  .snd-btn.rev.on{background:linear-gradient(180deg,#3d8ee6,#2262ad);color:#fff;border-color:#7db9ff;box-shadow:0 0 8px rgba(61,142,230,.45)}
  .snd-btn.mute.on{background:#8a2020;color:#fff;border-color:#e04848}
  .comp-row{display:grid;grid-template-columns:1.45fr 1fr;gap:10px;margin-top:10px}
  @media (max-width:740px){.comp-row{grid-template-columns:1fr}}
  .comp-params{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:6px 10px}
  .gr-wrap{display:flex;align-items:center;gap:8px;background:#0b0c0e;border:1px solid #2b2e37;border-radius:6px;padding:5px 8px}
  .gr-lbl{font-size:.62rem;font-weight:900;letter-spacing:.08em;color:var(--mut);text-transform:uppercase;white-space:nowrap}
  .gr-bar{flex:1;height:9px;background:#1a1c22;border-radius:4px;overflow:hidden;border:1px solid #2c303a}
  .gr-fill{height:100%;width:0%;background:linear-gradient(90deg,#52d46e 0%,#f0b43a 55%,#e84830 100%);border-radius:3px}
  .gr-val{font-size:.66rem;font-weight:900;font-family:ui-monospace,monospace;color:#f0b43a;min-width:52px;text-align:right}
  .sc-led{display:inline-block;width:9px;height:9px;border-radius:50%;background:#2d313b;border:1px solid #484d5b;vertical-align:middle;margin-left:6px}
  .sc-led.pump{background:#52d4ff;border-color:#bfefff;box-shadow:0 0 8px #52d4ff}

  /* --- Clavier Stylophone SVG --- */
  .kbd-box{
    background:linear-gradient(180deg,#201e1c,#11100f);
    border:2px solid #3c372f; border-radius:12px; padding:10px;
    box-shadow:0 10px 24px rgba(0,0,0,.55);
  }
  .kbd-title{font-size:.75rem;color:var(--mut);margin-bottom:6px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px}
  .kbd-svg{width:100%;height:auto;display:block;border-radius:6px;touch-action:none;user-select:none}
  .kpad{cursor:pointer}
  .kpad:hover{fill:#f7e8b2}
  .kpad.hit{fill:#fff5ba!important}
  .klbl{font-family:system-ui,sans-serif;font-weight:800;fill:#e5dfd2;pointer-events:none;user-select:none}

  /* Mode smartphone / tablette étroite en portrait : clavier pur collé en bas de l'écran */
  @media (max-width: 680px){
    body{padding-bottom:calc(35vw + 18px)}
    .kbd-box{
      position:fixed; left:0; right:0; bottom:0; z-index:50;
      border-radius:10px 10px 0 0; border-bottom:none;
      padding:6px 6px calc(6px + env(safe-area-inset-bottom, 0px));
      background:rgba(16,15,14,.96);
      box-shadow:0 -8px 24px rgba(0,0,0,.75);
    }
    .kbd-title{display:none}
  }
</style>
</head>
<body>
<div class="wrap">

  <!-- EN-TÊTE FAÇON DUBREQ STYLOPHONE -->
  <div class="top">
    <div style="display:flex;align-items:center;gap:8px;flex-wrap:wrap">
      <div class="brand-plate">
        <div class="brand">Stylophone <span>ESP32-S3</span></div>
      </div>
      <button class="audio-btn" id="btnFs" onclick="toggleFullscreen()" title="Plein écran ON/OFF">⛶ Plein écran</button>
    </div>
    <div class="top-right">
      <button class="audio-btn" id="btnWebAudio" onclick="toggleWebAudio()">🔇 Son navigateur : OFF</button>
      <button class="status" id="btnWifiTop" onclick="toggleWifiDrawer()" title="Configurer le Wi-Fi"><span class="dot" id="ledDot"></span><span id="stTxt">Wi-Fi</span></button>
    </div>
  </div>

  <!-- TIROIR WI-FI (ouvert/fermé depuis le bouton Wi-Fi en haut à droite) -->
  <div id="wifi" class="pane">
    <div class="panel" style="border-color:var(--gold)">
      <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px">
        <strong style="color:var(--gold2);font-size:.82rem;letter-spacing:.06em;text-transform:uppercase">⚙ Configuration Wi-Fi &amp; mDNS</strong>
        <button class="preset-btn" onclick="toggleWifiDrawer()">✕ Fermer</button>
      </div>
      <div class="row" style="margin-bottom:0">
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

  <!-- ONGLETS (6 MACHINES + MIXER) -->
  <div class="tabs">
    <div class="tab" onclick="showTab('stylo',this)">Stylophone</div>
    <div class="tab active" onclick="showTab('moog',this)">Minimoog</div>
    <div class="tab" onclick="showTab('juno',this)">Juno-106</div>
    <div class="tab" onclick="showTab('odyssey',this)">Odyssey</div>
    <div class="tab" onclick="showTab('tb303',this)">TB-303</div>
    <div class="tab" onclick="showTab('tr808',this)">TR-808/909</div>
    <div class="tab" onclick="showTab('mixer',this)">Mixer</div>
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
      <div class="row" style="margin-bottom:0">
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
              <div class="osc-hdr">
                <span>OSCILLATOR 3</span>
                <div style="display:flex;align-items:center;gap:5px">
                  <span id="m_o3_info">16' · Sqr</span>
                  <button class="rocker blue on" id="sw_o3kb" style="padding:2px 6px" onclick="togMoog('o3KbCtrl',this)" title="ON = suit le clavier · OFF = oscillateur libre (LFO/FM)">KB ON</button>
                </div>
              </div>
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

        <!-- 2. MIXER + CONTROLLERS / MOD BUS (2 cadres distincts superposés, sans double cadre) -->
        <div style="display:flex;flex-direction:column;gap:9px">
          <div class="moog-sec" style="flex:1">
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
              <div class="mix-line">
                <span class="mix-lbl">TYPE</span>
                <div style="font-size:.66rem;color:var(--mut)">White / Pink Noise</div>
                <button class="rocker red on" id="sw_nt" onclick="togNoiseType(this)">WHT</button>
              </div>
              <div class="knob-line"><label><span>Ext In / Overload<span class="ovl-led" id="ovlLed" title="LED Overload (boucle feedback pré-filtre Model D)"></span></span><span id="v_ovl">15%</span></label><input type="range" id="m_ovl" min="0" max="100" value="15" oninput="setMoog('overload',+this.value,'v_ovl','%')"></div>
            </div>
            <div class="moog-sec-foot">Mixer</div>
          </div>

          <div class="moog-sec" style="flex:1">
            <div>
              <div class="rocker-col" style="margin-bottom:8px">
                <div class="rocker-item"><small>Osc Mod</small><button class="rocker blue on" id="sw_omod" onclick="togMoog('oscMod',this)">ON</button></div>
                <div class="rocker-item"><small>LFO Wave</small><button class="rocker blue on" id="sw_lfw" onclick="togLfoWave()">TRI</button></div>
              </div>
              <div class="knob-line"><label><span>Glide</span><span id="v_gld">20 ms</span></label><input type="range" id="m_gld" min="0" max="300" value="20" oninput="setMoog('glide',+this.value,'v_gld',' ms')"></div>
              <div class="knob-line"><label><span>Mod Mix (A ↔ B)</span><span id="v_mmx">100% B</span></label><input type="range" id="m_mmx" min="0" max="100" value="100" oninput="setMoog('modMix',+this.value)"></div>
              <div class="rocker-col" style="margin:6px 0 7px">
                <div class="rocker-item"><small>Mod Src A</small><button class="rocker red on" id="sw_msa" onclick="togModSrcA()">OSC 3</button></div>
                <div class="rocker-item"><small>Mod Src B</small><button class="rocker red on" id="sw_msb" onclick="togModSrcB()">LFO</button></div>
              </div>
              <div class="knob-line"><label><span>Mod Depth</span><span id="v_lfd">15%</span></label><input type="range" id="m_lfd" min="0" max="100" value="15" oninput="setMoog('lfoDepth',+this.value,'v_lfd','%')"></div>
              <div class="knob-line"><label><span>LFO Rate</span><span id="v_lfr">5.5 Hz</span></label><input type="range" id="m_lfr" min="0" max="1000" value="527" oninput="setMoog('lfoRate',lfoPosToHz(+this.value),'v_lfr','')"></div>
            </div>
            <div class="moog-sec-foot">Controllers · Mod Bus</div>
          </div>
        </div>

        <!-- 3. FILTER + LOUDNESS CONTOUR (2 cadres distincts superposés, sans double cadre) -->
        <div style="display:flex;flex-direction:column;gap:9px">
          <div class="moog-sec" style="flex:1">
            <div>
              <div class="rocker-col">
                <div class="rocker-item"><small>Filter Mode</small><button class="rocker blue on" id="sw_fmode" onclick="togFilterMode(this)">LO (LPF)</button></div>
                <div class="rocker-item"><small>Filter Mod</small><button class="rocker blue" id="sw_fmod" onclick="togMoog('filterMod',this)">OFF</button></div>
                <div class="rocker-item"><small>KB Ctrl 1 (33%)</small><button class="rocker blue on" id="sw_kb1" onclick="togMoog('kbCtrl1',this)">ON</button></div>
                <div class="rocker-item"><small>KB Ctrl 2 (67%)</small><button class="rocker blue" id="sw_kb2" onclick="togMoog('kbCtrl2',this)">OFF</button></div>
              </div>
              <div style="text-align:center;font-size:.66rem;color:var(--gold2);margin-bottom:6px">Suivi clavier filtre : <b id="v_kbPct">33%</b></div>

              <div class="knob-line"><label><span>Cutoff Frequency</span><span id="v_cut">1400 Hz</span></label><input type="range" id="m_cut" min="80" max="10000" value="1400" oninput="setMoog('cutoff',+this.value,'v_cut',' Hz')"></div>
              <div class="knob-line"><label><span>Emphasis (Reso)</span><span id="v_res">38%</span></label><input type="range" id="m_res" min="0" max="95" value="38" oninput="setMoog('reso',+this.value,'v_res','%')"></div>
              <div class="knob-line"><label><span>Amount of Contour</span><span id="v_cnt">60%</span></label><input type="range" id="m_cnt" min="0" max="100" value="60" oninput="setMoog('contour',+this.value,'v_cnt','%')"></div>

              <div class="sub-hd" style="display:flex;justify-content:space-between;align-items:center;text-align:left;gap:6px">
                <span>Filter Contour (ADS)</span>
                <span style="display:flex;align-items:center;gap:5px"><small style="font-size:.58rem;color:#c8c4ba">DECAY</small><button class="rocker white on" id="sw_fdec" style="padding:2px 8px" onclick="togMoog('fDecayOn',this)">ON</button></span>
              </div>
              <div class="knob-line"><label><span>F. Attack</span><span id="v_fatk">10 ms</span></label><input type="range" id="m_fatk" min="2" max="800" value="10" oninput="setMoog('fAttack',+this.value,'v_fatk',' ms')"></div>
              <div class="knob-line"><label><span>F. Decay</span><span id="v_fdk">280 ms</span></label><input type="range" id="m_fdk" min="30" max="2000" value="280" oninput="setMoog('fDecay',+this.value,'v_fdk',' ms')"></div>
              <div class="knob-line"><label><span>F. Sustain</span><span id="v_fsus">20%</span></label><input type="range" id="m_fsus" min="0" max="100" value="20" oninput="setMoog('fSustain',+this.value,'v_fsus','%')"></div>
            </div>
            <div class="moog-sec-foot">Filter</div>
          </div>

          <div class="moog-sec">
            <div>
              <div class="sub-hd" style="border-top:none;padding-top:0;margin-top:0;display:flex;justify-content:space-between;align-items:center;text-align:left;gap:6px">
                <span>Loudness Contour (ADS)</span>
                <span style="display:flex;align-items:center;gap:5px"><small style="font-size:.58rem;color:#c8c4ba">DECAY</small><button class="rocker white on" id="sw_ldec" style="padding:2px 8px" onclick="togMoog('lDecayOn',this)">ON</button></span>
              </div>
              <div class="knob-line"><label><span>Attack</span><span id="v_atk">10 ms</span></label><input type="range" id="m_atk" min="2" max="800" value="10" oninput="setMoog('attack',+this.value,'v_atk',' ms')"></div>
              <div class="knob-line"><label><span>Decay</span><span id="v_dec">220 ms</span></label><input type="range" id="m_dec" min="20" max="1500" value="220" oninput="setMoog('decay',+this.value,'v_dec',' ms')"></div>
              <div class="knob-line"><label><span>Sustain</span><span id="v_sus">75%</span></label><input type="range" id="m_sus" min="0" max="100" value="75" oninput="setMoog('sustain',+this.value,'v_sus','%')"></div>
            </div>
            <div class="moog-sec-foot">Loudness Contour</div>
          </div>
        </div>
      </div>
    </div>
  </div>

  <!-- ONGLET 3 : ROLAND JUNO-106 (DCO + Sub + VCF + BBD Chorus I/II) -->
  <div id="juno" class="pane">
    <div class="juno-box">
      <div class="juno-head">
        <div class="juno-logo">JUNO <span class="jnum">106</span> <small>DCO · BBD Stereo Chorus</small></div>
        <div class="preset-bar">
          <button class="preset-btn on" onclick="loadJunoPreset('brass',this)">80s Brass</button>
          <button class="preset-btn" onclick="loadJunoPreset('pad',this)">Dream Pad</button>
          <button class="preset-btn" onclick="loadJunoPreset('bass',this)">Synthwave Bass</button>
          <button class="preset-btn" onclick="loadJunoPreset('strings',this)">Strings II</button>
          <button class="preset-btn" onclick="loadJunoPreset('pluck',this)">Pluck Lead</button>
        </div>
      </div>

      <div class="juno-grid">
        <!-- DCO & LFO (Juno-106 : vrai PWM LFO/MAN + LFO Delay + Sub divisé) -->
        <div class="juno-sec">
          <div class="juno-bar blue">LFO &amp; DCO</div>
          <div class="juno-body">
            <div class="knob-line"><label><span>LFO Rate</span><span id="jv_lfr">4.2 Hz</span></label><input type="range" id="jr_lfr" min="3" max="100" value="42" oninput="setJuno('lfoRate',+this.value/10,'jv_lfr',' Hz')"></div>
            <div class="knob-line"><label><span>LFO Delay Time</span><span id="jv_lfdel">150 ms</span></label><input type="range" id="jr_lfdel" min="0" max="1500" value="150" oninput="setJuno('lfoDelay',+this.value,'jv_lfdel',' ms')"></div>
            <div class="osc-hdr"><span>RANGE</span><span id="j_rng_v">8'</span></div>
            <div class="mini-sel" id="j_rng">
              <button class="pill" data-v="-1" onclick="setJuno('range',-1)">16'</button>
              <button class="pill on" data-v="0" onclick="setJuno('range',0)">8'</button>
              <button class="pill" data-v="1" onclick="setJuno('range',1)">4'</button>
            </div>
            <div class="osc-hdr"><span>DCO WAVEFORMS</span><span>Cumulables</span></div>
            <div class="mini-sel">
              <button class="pill on" id="jw_sqr" onclick="togJuno('sqr')">PULSE</button>
              <button class="pill on" id="jw_saw" onclick="togJuno('saw')">SAW</button>
              <button class="pill on" id="jw_pwmm" onclick="togJunoPwmMode()" title="Source PWM : LFO, MAN (manuel) ou ENV (enveloppe façon Juno-6/60)">PWM: LFO</button>
            </div>
            <div class="knob-line"><label><span>DCO LFO (Pitch)</span><span id="jv_lfd">10%</span></label><input type="range" id="jr_lfd" min="0" max="100" value="10" oninput="setJuno('lfoDepth',+this.value,'jv_lfd','%')"></div>
            <div class="knob-line"><label><span>PWM (Width/Depth)</span><span id="jv_pwm">45%</span></label><input type="range" id="jr_pwm" min="0" max="95" value="45" oninput="setJuno('pwm',+this.value,'jv_pwm','%')"></div>
            <div class="knob-line"><label><span>Sub Osc (-1 Oct)</span><span id="jv_sub">55%</span></label><input type="range" id="jr_sub" min="0" max="100" value="55" oninput="setJuno('sub',+this.value,'jv_sub','%')"></div>
            <div class="knob-line"><label><span>Noise</span><span id="jv_ns">5%</span></label><input type="range" id="jr_ns" min="0" max="100" value="5" oninput="setJuno('noise',+this.value,'jv_ns','%')"></div>
          </div>
        </div>

        <!-- HPF & VCF (Juno-106 : 0=Bass Boost + Polarité ENV +/-) -->
        <div class="juno-sec">
          <div class="juno-bar blue">HPF &amp; VCF (24 dB)</div>
          <div class="juno-body">
            <div class="osc-hdr"><span>HPF FREQ</span><span id="jv_hpf">Flat (1)</span></div>
            <div class="mini-sel" id="j_hpf">
              <button class="pill" data-v="0" onclick="setJuno('hpf',0)">0 (+6dB)</button>
              <button class="pill on" data-v="1" onclick="setJuno('hpf',1)">1</button>
              <button class="pill" data-v="2" onclick="setJuno('hpf',2)">2</button>
              <button class="pill" data-v="3" onclick="setJuno('hpf',3)">3</button>
            </div>
            <div class="knob-line"><label><span>VCF Freq</span><span id="jv_cut">1800 Hz</span></label><input type="range" id="jr_cut" min="100" max="10000" value="1800" oninput="setJuno('cutoff',+this.value,'jv_cut',' Hz')"></div>
            <div class="knob-line"><label><span>Resonance</span><span id="jv_res">25%</span></label><input type="range" id="jr_res" min="0" max="90" value="25" oninput="setJuno('reso',+this.value,'jv_res','%')"></div>
            <div class="osc-hdr" style="margin-top:4px"><span>VCF ENV POLARITY</span><button class="pill on" id="jw_pol" style="flex:0 0 68px" onclick="togJunoEnvPol()">+ NORM</button></div>
            <div class="knob-line"><label><span>ENV Mod</span><span id="jv_env">55%</span></label><input type="range" id="jr_env" min="0" max="100" value="55" oninput="setJuno('envMod',+this.value,'jv_env','%')"></div>
            <div class="knob-line"><label><span>LFO Mod</span><span id="jv_flfo">10%</span></label><input type="range" id="jr_flfo" min="0" max="100" value="10" oninput="setJuno('vcfLfo',+this.value,'jv_flfo','%')"></div>
            <div class="knob-line"><label><span>KYBD Track</span><span id="jv_kyb">70%</span></label><input type="range" id="jr_kyb" min="0" max="100" value="70" oninput="setJuno('kybd',+this.value,'jv_kyb','%')"></div>
          </div>
        </div>

        <!-- VCA, ENV & TRUE STEREO BBD CHORUS (OFF / I / II / I+II) -->
        <div class="juno-sec">
          <div class="juno-bar red">VCA · ENV · CHORUS</div>
          <div class="juno-body">
            <div class="osc-hdr"><span>BBD STEREO CHORUS</span><span id="jv_ch">I</span></div>
            <div class="juno-ch">
              <button class="ch-btn" id="jch_0" onclick="setJunoChorus(0)">OFF</button>
              <button class="ch-btn on1" id="jch_1" onclick="setJunoChorus(1)">I</button>
              <button class="ch-btn" id="jch_2" onclick="setJunoChorus(2)">II</button>
              <button class="ch-btn" id="jch_3" onclick="setJunoChorus(3)">I+II</button>
            </div>
            <div class="osc-hdr"><span>VCA MODE</span><button class="pill on" id="jw_vca" style="flex:0 0 74px" onclick="togJunoVcaMode()">ENV</button></div>
            <div class="knob-line"><label><span>Attack</span><span id="jv_a">35 ms</span></label><input type="range" id="jr_a" min="2" max="1200" value="35" oninput="setJuno('a',+this.value,'jv_a',' ms')"></div>
            <div class="knob-line"><label><span>Decay</span><span id="jv_d">350 ms</span></label><input type="range" id="jr_d" min="20" max="2000" value="350" oninput="setJuno('d',+this.value,'jv_d',' ms')"></div>
            <div class="knob-line"><label><span>Sustain</span><span id="jv_s">70%</span></label><input type="range" id="jr_s" min="0" max="100" value="70" oninput="setJuno('s',+this.value,'jv_s','%')"></div>
            <div class="knob-line"><label><span>Release</span><span id="jv_r">280 ms</span></label><input type="range" id="jr_r" min="15" max="2000" value="280" oninput="setJuno('r',+this.value,'jv_r',' ms')"></div>

            <div class="sub-hd">Key Assign &amp; Portamento</div>
            <div class="mini-sel" id="j_kmode">
              <button class="pill on" data-v="poly1" onclick="setJunoKeyMode('poly1')" title="Polyphonique (accords 4 voix AZERTY, queues libres)">POLY 1</button>
              <button class="pill" data-v="poly2" onclick="setJunoKeyMode('poly2')" title="Polyphonique + Portamento depuis la dernière note">POLY 2</button>
              <button class="pill" data-v="unison" onclick="setJunoKeyMode('unison')" title="Mono Unisson (3 couches DCO désaccordées + Portamento)">UNISON</button>
            </div>
            <div class="knob-line"><label><span>Portamento</span><span id="jv_prt">0 ms</span></label><input type="range" id="jr_prt" min="0" max="500" value="0" oninput="setJuno('porta',+this.value,'jv_prt',' ms')"></div>
          </div>
        </div>
      </div>
    </div>
  </div>

  <!-- ONGLET 4 : ARP ODYSSEY REV 3 (VCO 1/2 + Sync + Ring Mod + S/H Lag + VCF Rev I/II/III -> HPF + ADSR & AR) -->
  <div id="odyssey" class="pane">
    <div class="arp-box">
      <div class="arp-head">
        <div class="arp-logo">ARP <span>ODYSSEY</span> <small>Rev 3 · S/H · Ring Mod · Duophonic</small></div>
        <div class="preset-bar">
          <button class="preset-btn on" onclick="loadArpPreset('herbie',this)">Herbie Funk</button>
          <button class="preset-btn" onclick="loadArpPreset('sync',this)">Sync Scream</button>
          <button class="preset-btn" onclick="loadArpPreset('cars',this)">Cars Sync</button>
          <button class="preset-btn" onclick="loadArpPreset('jarre',this)">Jarre Bass</button>
          <button class="preset-btn" onclick="loadArpPreset('r2d2',this)">R2-D2 S&amp;H</button>
          <button class="preset-btn" onclick="loadArpPreset('ring',this)">Kraftwerk Ring</button>
          <button class="preset-btn" onclick="loadArpPreset('drone',this)">Oxygène Drone</button>
        </div>
      </div>
      <div style="font-size:.66rem;color:#c9c4ba;background:#101012;border:1px solid #3c261b;border-radius:6px;padding:5px 8px;margin-bottom:9px">
        <b style="color:#f06422">Guide rapide Odyssey :</b>
        <b>SYNC</b> + <b>VCO 2 Tune/FM</b> = leads hurlants · <b>AUX RING</b> = cloches/robots (VCO1×VCO2) · <b>S/H + Lag</b> = modulations aléatoires · <b>DUO</b> = 2 notes simultanées en AZERTY
      </div>

      <div class="arp-grid">
        <!-- 1. LFO, SAMPLE & HOLD & GLIDE -->
        <div class="arp-sec">
          <div class="arp-bar">LFO · Sample &amp; Hold</div>
          <div class="knob-line"><label><span>LFO Rate</span><span id="av_lfr">6.0 Hz</span></label><input type="range" id="ar_lfr" min="4" max="180" value="60" oninput="setArp('lfoRate',+this.value/10,'av_lfr',' Hz')"></div>
          <div class="osc-hdr"><span>S/H SOURCE</span><button class="pill on" id="aw_shs" style="flex:0 0 74px" onclick="togArpChoice('shSrc',['noise','vco1'])">NOISE</button></div>
          <div class="osc-hdr"><span>S/H TRIGGER</span><button class="pill on" id="aw_sht" style="flex:0 0 74px" onclick="togArpChoice('shTrig',['lfo','kybd'])">LFO</button></div>
          <div class="knob-line"><label><span>S/H Lag (Slew)</span><span id="av_lag">15 ms</span></label><input type="range" id="ar_lag" min="0" max="400" value="15" oninput="setArp('lag',+this.value,'av_lag',' ms')"></div>
          <div class="knob-line"><label><span>Portamento</span><span id="av_prt">20 ms</span></label><input type="range" id="ar_prt" min="0" max="300" value="20" oninput="setArp('porta',+this.value,'av_prt',' ms')"></div>
          <div class="osc-hdr" style="margin-top:6px"><span>KEYBOARD MODE</span><button class="pill" id="aw_duo" style="flex:0 0 74px" onclick="togArp('duo')">MONO</button></div>
          <div class="osc-hdr" style="margin-top:4px"><span>VCA DRONE</span><button class="pill" id="aw_drn" style="flex:0 0 74px" onclick="toggleArpDrone()">OFF</button></div>
          <div class="knob-line"><label><span>VCA Initial Gain</span><span id="av_vg">0%</span></label><input type="range" id="ar_vg" min="0" max="100" value="0" oninput="setArp('vcaGain',+this.value,'av_vg','%')"></div>
        </div>

        <!-- 2. VCO 1 & VCO 2 (+ SYNC) -->
        <div class="arp-sec">
          <div class="arp-bar">VCO 1 &amp; VCO 2 (+ Sync)</div>
          <div class="osc-row">
            <div class="osc-hdr"><span>VCO 1</span><span id="av_o1i">8' · Saw</span></div>
            <div class="mini-sel" id="a_o1r">
              <button class="pill" data-v="-1" onclick="setArp('v1Rng',-1)">16'</button>
              <button class="pill on" data-v="0" onclick="setArp('v1Rng',0)">8'</button>
              <button class="pill" data-v="1" onclick="setArp('v1Rng',1)">4'</button>
              <button class="pill on" id="aw_v1w" onclick="togArpChoice('v1Wav',['sawtooth','pulse'])">SAW</button>
            </div>
            <div class="osc-hdr"><span>VCO 1 FM</span><button class="pill on" id="aw_v1fms" style="flex:0 0 60px" onclick="togArpChoice('v1FmSrc',['lfo','sh'])">LFO</button></div>
            <div class="knob-line"><label><span>FM Depth</span><span id="av_v1fm">8%</span></label><input type="range" id="ar_v1fm" min="0" max="100" value="8" oninput="setArp('v1Fm',+this.value,'av_v1fm','%')"></div>
          </div>

          <div class="osc-row">
            <div class="osc-hdr">
              <span>VCO 2</span>
              <div style="display:flex;gap:4px;align-items:center">
                <button class="pill" id="aw_sync" style="padding:2px 6px" onclick="togArp('sync')">SYNC</button>
                <button class="pill on" id="aw_v2w" style="padding:2px 6px" onclick="togArpChoice('v2Wav',['sawtooth','pulse'])">SAW</button>
              </div>
            </div>
            <div class="mini-sel" id="a_o2r">
              <button class="pill" data-v="-1" onclick="setArp('v2Rng',-1)">16'</button>
              <button class="pill on" data-v="0" onclick="setArp('v2Rng',0)">8'</button>
              <button class="pill" data-v="1" onclick="setArp('v2Rng',1)">4'</button>
            </div>
            <div class="knob-line"><label><span>VCO 2 Tune</span><span id="av_v2t">+0 st</span></label><input type="range" id="ar_v2t" min="-12" max="12" value="0" oninput="setArp('v2Coarse',+this.value,'av_v2t',' st',true)"></div>
            <div class="mini-sel" style="margin-top:-2px">
              <button class="pill" onclick="setArpV2Interval(-12)">-Oct</button>
              <button class="pill" onclick="setArpV2Interval(0)">0</button>
              <button class="pill" onclick="setArpV2Interval(7)">+5te</button>
              <button class="pill" onclick="setArpV2Interval(12)">+Oct</button>
            </div>
            <div class="knob-line"><label><span>VCO 2 Fine</span><span id="av_v2f">+7 ct</span></label><input type="range" id="ar_v2f" min="-50" max="50" value="7" oninput="setArp('v2Fine',+this.value,'av_v2f',' ct',true)"></div>
            <div class="osc-hdr"><span>VCO 2 FM</span><button class="pill on" id="aw_v2fms" style="flex:0 0 60px" onclick="togArpChoice('v2FmSrc',['adsr','sh','lfo'])">ADSR</button></div>
            <div class="knob-line"><label><span>FM / Sync Sweep</span><span id="av_v2fm">0%</span></label><input type="range" id="ar_v2fm" min="0" max="100" value="0" oninput="setArp('v2Fm',+this.value,'av_v2fm','%')"></div>
          </div>
        </div>

        <!-- 3. MIXER, RING MOD, VCF (Rev I/II/III) & POST-VCF HPF -->
        <div class="arp-sec">
          <div class="arp-bar">Mixer · Ring · VCF → HPF</div>
          <div class="knob-line"><label><span>Mix VCO 1</span><span id="av_m1">85%</span></label><input type="range" id="ar_m1" min="0" max="100" value="85" oninput="setArp('m1',+this.value,'av_m1','%')"></div>
          <div class="knob-line"><label><span>Mix VCO 2</span><span id="av_m2">80%</span></label><input type="range" id="ar_m2" min="0" max="100" value="80" oninput="setArp('m2',+this.value,'av_m2','%')"></div>
          <div class="osc-hdr"><span>NOISE / RING MOD</span><button class="pill on" id="aw_aux" style="flex:0 0 64px" onclick="togArpChoice('auxSrc',['ring','white','pink'])">RING</button></div>
          <div class="knob-line" style="border-bottom:1px solid #302018;padding-bottom:6px;margin-bottom:6px"><label><span>Aux Level</span><span id="av_ma">0%</span></label><input type="range" id="ar_ma" min="0" max="100" value="0" oninput="setArp('mAux',+this.value,'av_ma','%')"></div>

          <div class="mini-sel" id="a_rev">
            <button class="pill" data-v="1" onclick="setArp('rev',1)">REV I (12dB)</button>
            <button class="pill on" data-v="2" onclick="setArp('rev',2)">REV II (24dB)</button>
            <button class="pill" data-v="3" onclick="setArp('rev',3)">REV III</button>
          </div>
          <div class="knob-line"><label><span>VCF Cutoff</span><span id="av_cut">1600 Hz</span></label><input type="range" id="ar_cut" min="80" max="10000" value="1600" oninput="setArp('cut',+this.value,'av_cut',' Hz')"></div>
          <div class="knob-line"><label><span>Resonance</span><span id="av_res">40%</span></label><input type="range" id="ar_res" min="0" max="92" value="40" oninput="setArp('res',+this.value,'av_res','%')"></div>
          <div class="knob-line"><label><span>KYBD CV</span><span id="av_kyb">75%</span></label><input type="range" id="ar_kyb" min="0" max="100" value="75" oninput="setArp('kybd',+this.value,'av_kyb','%')"></div>
          <div class="osc-hdr"><span>VCF MOD 1</span><button class="pill on" id="aw_fm1s" style="flex:0 0 58px" onclick="togArpChoice('vcfM1Src',['sh','lfo'])">S/H</button></div>
          <div class="knob-line"><label><span>Mod 1 Depth</span><span id="av_fm1">0%</span></label><input type="range" id="ar_fm1" min="0" max="100" value="0" oninput="setArp('vcfM1',+this.value,'av_fm1','%')"></div>
          <div class="osc-hdr"><span>VCF MOD 2</span><button class="pill on" id="aw_fm2s" style="flex:0 0 58px" onclick="togArpChoice('vcfM2Src',['adsr','ar'])">ADSR</button></div>
          <div class="knob-line"><label><span>Mod 2 Depth</span><span id="av_fm2">65%</span></label><input type="range" id="ar_fm2" min="0" max="100" value="65" oninput="setArp('vcfM2',+this.value,'av_fm2','%')"></div>
          <div class="knob-line"><label><span>HPF (Post-VCF)</span><span id="av_hpf">30 Hz</span></label><input type="range" id="ar_hpf" min="20" max="2400" value="30" oninput="setArp('hpf',+this.value,'av_hpf',' Hz')"></div>
        </div>

        <!-- 4. ENVELOPES (ADSR + AR) -->
        <div class="arp-sec">
          <div class="arp-bar">VCA · ADSR &amp; AR</div>
          <div class="osc-hdr"><span>VCA ENVELOPE</span><button class="pill on" id="aw_ve" style="flex:0 0 68px" onclick="togArpChoice('vcaEnv',['ar','adsr'])">AR</button></div>
          <div class="sub-hd">AR Generator</div>
          <div class="knob-line"><label><span>AR Attack</span><span id="av_ara">8 ms</span></label><input type="range" id="ar_ara" min="2" max="1000" value="8" oninput="setArp('arA',+this.value,'av_ara',' ms')"></div>
          <div class="knob-line"><label><span>AR Release</span><span id="av_arr">180 ms</span></label><input type="range" id="ar_arr" min="15" max="1800" value="180" oninput="setArp('arR',+this.value,'av_arr',' ms')"></div>

          <div class="sub-hd">ADSR Generator</div>
          <div class="knob-line"><label><span>Attack</span><span id="av_a">10 ms</span></label><input type="range" id="ar_a" min="2" max="1000" value="10" oninput="setArp('a',+this.value,'av_a',' ms')"></div>
          <div class="knob-line"><label><span>Decay</span><span id="av_d">260 ms</span></label><input type="range" id="ar_d" min="20" max="2000" value="260" oninput="setArp('d',+this.value,'av_d',' ms')"></div>
          <div class="knob-line"><label><span>Sustain</span><span id="av_s">45%</span></label><input type="range" id="ar_s" min="0" max="100" value="45" oninput="setArp('s',+this.value,'av_s','%')"></div>
          <div class="knob-line"><label><span>Release</span><span id="av_r">200 ms</span></label><input type="range" id="ar_r" min="15" max="1800" value="200" oninput="setArp('r',+this.value,'av_r',' ms')"></div>
        </div>
      </div>
    </div>
  </div>

  <!-- ONGLET 5 : ROLAND TB-303 BASS LINE (Synchro avec TR-808/909) -->
  <div id="tb303" class="pane">
    <div class="tb-box">
      <div class="tb-head">
        <div class="tb-title">Bass Line <small>TB-303 Computer Controlled · Synchro TR</small></div>
        <div class="preset-bar">
          <button class="preset-btn on" onclick="loadTbPreset('acid1',this)">Acid House</button>
          <button class="preset-btn" onclick="loadTbPreset('dafunk',this)">Da Funk</button>
          <button class="preset-btn" onclick="loadTbPreset('phuture',this)">Phuture 87</button>
          <button class="preset-btn" onclick="loadTbPreset('tekno',this)">Tekno 303</button>
          <button class="preset-btn" onclick="randomizeTb()">🎲 Randomize</button>
          <button class="preset-btn" onclick="clearTb(this)">Clear</button>
        </div>
      </div>

      <div class="tb-knobs">
        <div class="tb-ctl">
          <label><span>Transport 303</span><span id="vTbRun">STOP</span></label>
          <button class="tb-run" id="btnTb" onclick="toggleTb()">RUN / STOP</button>
        </div>
        <div class="tb-ctl">
          <label><span>Key Transpose</span><span id="vTbTr">OFF</span></label>
          <div style="display:flex;gap:4px">
            <button class="tb-run" id="btnTbTr" style="flex:1" onclick="toggleTbTranspose()" title="Transpose la séquence TB-303 en live selon la note jouée sur le clavier (C = 0 st)">TRANSPOSE</button>
            <button class="pill" style="padding:4px 7px;flex:0" onclick="resetTbTranspose()" title="Remettre la transposition à 0 st (C)">0</button>
          </div>
        </div>
        <div class="tb-ctl">
          <label><span>Waveform</span><span id="vTbWav">SAW</span></label>
          <div class="mini-sel" style="margin:0">
            <button class="pill on" id="tbw_saw" onclick="setTbWave('sawtooth')">SAW</button>
            <button class="pill" id="tbw_sqr" onclick="setTbWave('square')">SQR</button>
          </div>
        </div>
        <div class="tb-ctl"><label><span>Tuning</span><span id="vTbTun">0 st</span></label><input type="range" id="rTbTun" min="-12" max="12" value="0" oninput="setTbParam('tune',+this.value,'vTbTun',' st')"></div>
        <div class="tb-ctl"><label><span>Cutoff Freq</span><span id="vTbCut">520 Hz</span></label><input type="range" id="rTbCut" min="120" max="4500" value="520" oninput="setTbParam('cutoff',+this.value,'vTbCut',' Hz')"></div>
        <div class="tb-ctl"><label><span>Resonance</span><span id="vTbRes">76%</span></label><input type="range" id="rTbRes" min="0" max="96" value="76" oninput="setTbParam('reso',+this.value,'vTbRes','%')"></div>
        <div class="tb-ctl"><label><span>Env Mod</span><span id="vTbEnv">78%</span></label><input type="range" id="rTbEnv" min="0" max="100" value="78" oninput="setTbParam('envMod',+this.value,'vTbEnv','%')"></div>
        <div class="tb-ctl"><label><span>Decay</span><span id="vTbDec">240 ms</span></label><input type="range" id="rTbDec" min="60" max="900" value="240" oninput="setTbParam('decay',+this.value,'vTbDec',' ms')"></div>
        <div class="tb-ctl"><label><span>Accent</span><span id="vTbAcc">75%</span></label><input type="range" id="rTbAcc" min="0" max="100" value="75" oninput="setTbParam('accent',+this.value,'vTbAcc','%')"></div>
      </div>

      <div class="tb-seq-wrap">
        <div class="tb-seq" id="tbSeq"></div>
      </div>
    </div>
  </div>

  <!-- ONGLET 4 : TR-808 / TR-909 RHYTHM COMPOSER -->
  <div id="tr808" class="pane">
    <div id="trBox" class="tr-box m808">
      <div class="tr-head">
        <div class="tr-brand" id="trBrand">Rhythm Composer <small>TR-808</small></div>
        <div class="tr-sw">
          <button id="btnM808" class="on808" onclick="setTrModel('808')">TR-808</button>
          <button id="btnM909" onclick="setTrModel('909')">TR-909</button>
        </div>
        <div class="preset-bar">
          <button class="preset-btn on" onclick="loadTrPreset('electro',this)">Electro 808</button>
          <button class="preset-btn" onclick="loadTrPreset('hiphop',this)">Boom Bap</button>
          <button class="preset-btn" onclick="loadTrPreset('house',this)">House 909</button>
          <button class="preset-btn" onclick="loadTrPreset('techno',this)">Techno 909</button>
          <button class="preset-btn" onclick="loadTrPreset('clear',this)">Clear</button>
        </div>
      </div>

      <div class="tr-top">
        <div class="tr-ctl">
          <label><span>Transport</span><span id="vTr">STOP</span></label>
          <button class="tr-start" id="btnTr" onclick="toggleTr()">START / STOP</button>
        </div>
        <div class="tr-ctl">
          <label><span>Tempo</span><span id="vBpm">120 BPM</span></label>
          <input type="range" id="rBpm" min="60" max="180" value="120" oninput="setBpm(+this.value)">
        </div>
        <div class="tr-ctl">
          <label><span>Shuffle (Swing)</span><span id="vShuf">0%</span></label>
          <input type="range" id="rShuf" min="0" max="60" value="0" oninput="setShuffle(+this.value)">
        </div>
        <div class="tr-ctl">
          <label><span>Accent (LED Blanche)</span><span id="vTrAcc">65%</span></label>
          <input type="range" id="rTrAcc" min="0" max="100" value="65" oninput="setTrAccent(+this.value)">
        </div>
      </div>

      <!-- Sélecteur des 10 instruments (tranches façon TR-808 / TR-909) -->
      <div class="tr-insts" id="trInsts"></div>

      <!-- Réglages de l'instrument sélectionné (Level / Tone-Tune / Decay-Snappy) -->
      <div class="tr-params" id="trParams"></div>

      <!-- 16 gros pads TR-808 / TR-909 pour l'instrument sélectionné -->
      <div class="tr-pads-wrap">
        <div class="tr-pads" id="trPads"></div>
      </div>

      <!-- Vue d'ensemble compacte des 7 pistes × 16 pas -->
      <div class="tr-mini-grid" id="trMini"></div>
    </div>
  </div>

  <!-- ONGLET 6 : MIXER & MASTER FX (Volumes + Sends Drive / Réverbe par instrument) -->
  <div id="mixer" class="pane">
    <div class="mix-desk">
      <div class="moog-head" style="border-bottom-color:#3a3e48">
        <div class="moog-logo">MIXER <small>Volumes · Sends · Compresseur &amp; Sidechain</small></div>
      </div>
      <div class="mix-grid">
        <!-- Tranche 1 : Synthé Live -->
        <div class="strip">
          <div class="strip-hd">🎹 Synthé Live<br><small style="color:var(--mut);font-size:.6rem">Stylo / Moog / Juno / ARP</small></div>
          <div class="knob-line"><label><span>Volume</span><span id="mx_v_synth">80%</span></label><input type="range" id="mx_r_synth" min="0" max="100" value="80" oninput="setMixVol('synth',+this.value)"></div>
          <div class="knob-line">
            <label><span>Octave</span><span id="mx_v_oct">0</span></label>
            <div class="mini-sel" style="margin:0">
              <button class="pill" onclick="stepOct(-1)">OCT -</button>
              <button class="pill" onclick="setOct(0)">0</button>
              <button class="pill" onclick="stepOct(1)">OCT +</button>
            </div>
          </div>
          <div class="strip-sends">
            <button class="snd-btn drv" id="mx_d_synth" onclick="togMixSend('synth','drive')">🔥 Drive</button>
            <button class="snd-btn rev on" id="mx_r_s_synth" onclick="togMixSend('synth','reverb')">🌊 Reverb</button>
          </div>
          <button class="snd-btn mute" id="mx_m_synth" onclick="togMixMute('synth')">MUTE</button>
        </div>

        <!-- Tranche 2 : TB-303 -->
        <div class="strip">
          <div class="strip-hd">🎛️ TB-303<br><small style="color:var(--mut);font-size:.6rem">Bass Line Acid</small></div>
          <div class="knob-line"><label><span>Volume</span><span id="mx_v_tb">75%</span></label><input type="range" id="mx_r_tb" min="0" max="100" value="75" oninput="setMixVol('tb',+this.value)"></div>
          <div class="strip-sends">
            <button class="snd-btn drv on" id="mx_d_tb" onclick="togMixSend('tb','drive')">🔥 Drive</button>
            <button class="snd-btn rev" id="mx_r_s_tb" onclick="togMixSend('tb','reverb')">🌊 Reverb</button>
          </div>
          <button class="snd-btn mute" id="mx_m_tb" onclick="togMixMute('tb')">MUTE</button>
        </div>

        <!-- Tranche 3 : TR-808 / 909 -->
        <div class="strip">
          <div class="strip-hd">🥁 TR-808 / 909<br><small style="color:var(--mut);font-size:.6rem">Rhythm Composer</small></div>
          <div class="knob-line"><label><span>Volume</span><span id="mx_v_tr">85%</span></label><input type="range" id="mx_r_tr" min="0" max="100" value="85" oninput="setMixVol('tr',+this.value)"></div>
          <div class="strip-sends">
            <button class="snd-btn drv" id="mx_d_tr" onclick="togMixSend('tr','drive')">🔥 Drive</button>
            <button class="snd-btn rev" id="mx_r_s_tr" onclick="togMixSend('tr','reverb')">🌊 Reverb</button>
          </div>
          <button class="snd-btn mute" id="mx_m_tr" onclick="togMixMute('tr')">MUTE</button>
        </div>

        <!-- Tranche 4 : Master FX -->
        <div class="strip" style="border-color:var(--gold)">
          <div class="strip-hd">⚡ Master &amp; FX 70s</div>
          <div class="osc-hdr" style="margin-bottom:2px"><span>SATURATION</span><span id="mx_drv_lbl">Disto</span></div>
          <div class="mini-sel" id="mx_drv_sel">
            <button class="pill" data-m="off" onclick="setMasterDriveMode('off')">Off</button>
            <button class="pill" data-m="crunch" onclick="setMasterDriveMode('crunch')">Crunch</button>
            <button class="pill on" data-m="disto" onclick="setMasterDriveMode('disto')">Disto</button>
            <button class="pill" data-m="fuzz" onclick="setMasterDriveMode('fuzz')">Fuzz</button>
          </div>
          <div class="knob-line"><label><span>Drive</span><span id="mx_v_drv">55%</span></label><input type="range" id="mx_r_drv" min="0" max="100" value="55" oninput="setMasterFxParam('drive',+this.value,'mx_v_drv','%')"></div>
          <div class="knob-line"><label><span>Reverb Level</span><span id="mx_v_rev">35%</span></label><input type="range" id="mx_r_rev" min="0" max="100" value="35" oninput="setMasterFxParam('reverb',+this.value,'mx_v_rev','%')"></div>
          <div class="knob-line"><label><span>Master Vol</span><span id="mx_v_mst">85%</span></label><input type="range" id="mx_r_mst" min="0" max="100" value="85" oninput="setMasterFxParam('master',+this.value,'mx_v_mst','%')"></div>
        </div>
      </div>

      <!-- Dynamique Master : Bus Compressor + Sidechain Kick (French Touch) -->
      <div class="comp-row">
        <div class="strip" style="border-color:#4b5060">
          <div class="strip-hd" style="display:flex;justify-content:space-between;align-items:center;text-align:left">
            <span>🎚️ Master Bus Compressor</span>
            <span id="mx_cmp_lbl" style="font-size:.64rem;color:#62d478;letter-spacing:.04em">GLUE</span>
          </div>
          <div class="mini-sel" id="mx_cmp_sel" style="margin:0">
            <button class="pill" data-p="off" onclick="setCompPreset('off')" title="Compresseur désactivé (transparent)">Off</button>
            <button class="pill on" data-p="glue" onclick="setCompPreset('glue')" title="Compression douce pour souder le mix ensemble">Glue</button>
            <button class="pill" data-p="punch" onclick="setCompPreset('punch')" title="Laisse passer l'attaque du kick pour un son qui claque">Punch</button>
            <button class="pill" data-p="french" onclick="setCompPreset('french')" title="Compression musclée façon French Touch / Electro">French</button>
            <button class="pill" data-p="limiter" onclick="setCompPreset('limiter')" title="Mur anti-saturation à haut niveau">Limiter</button>
          </div>
          <div class="gr-wrap" title="Gain Reduction : indique en temps réel de combien de dB le compresseur écrase les pics">
            <span class="gr-lbl">GR (Réduction)</span>
            <div class="gr-bar"><div class="gr-fill" id="grFill"></div></div>
            <span class="gr-val" id="grVal">0.0 dB</span>
          </div>
          <div class="comp-params">
            <div class="knob-line" title="Seuil à partir duquel le compresseur se déclenche (plus c'est bas, plus il compresse)">
              <label><span>Threshold</span><span id="mx_v_cth">-14 dB</span></label>
              <input type="range" id="mx_r_cth" min="-36" max="0" step="1" value="-14" oninput="setCompParam('compThresh',+this.value)">
            </div>
            <div class="knob-line" title="Force d'écrasement au-dessus du seuil (2:1 doux, 4:1 punchy, 12+:1 limiteur)">
              <label><span>Ratio</span><span id="mx_v_crat">2.5:1</span></label>
              <input type="range" id="mx_r_crat" min="1" max="20" step="0.5" value="2.5" oninput="setCompParam('compRatio',+this.value)">
            </div>
            <div class="knob-line" title="Vitesse de réaction : lente (20-40 ms) laisse claquer le kick, rapide (1-5 ms) dompte les pics">
              <label><span>Attack</span><span id="mx_v_catk">25 ms</span></label>
              <input type="range" id="mx_r_catk" min="1" max="80" step="1" value="25" oninput="setCompParam('compAtk',+this.value)">
            </div>
            <div class="knob-line" title="Temps de relâchement après un pic : 100-200 ms suit le groove du morceau">
              <label><span>Release</span><span id="mx_v_crel">160 ms</span></label>
              <input type="range" id="mx_r_crel" min="40" max="500" step="5" value="160" oninput="setCompParam('compRel',+this.value)">
            </div>
            <div class="knob-line" title="Remonte le volume global après compression (protégé par un limiteur anti-clip)">
              <label><span>Makeup Gain</span><span id="mx_v_cmk">+2 dB</span></label>
              <input type="range" id="mx_r_cmk" min="0" max="12" step="0.5" value="2" oninput="setCompParam('compMakeup',+this.value)">
            </div>
          </div>
        </div>

        <div class="strip" style="border-color:#355675">
          <div class="strip-hd" style="display:flex;justify-content:space-between;align-items:center;text-align:left">
            <span>💥 Sidechain Kick<span class="sc-led" id="scLed"></span></span>
            <span id="mx_sc_lbl" style="font-size:.64rem;color:#7db9ff;letter-spacing:.04em">OFF</span>
          </div>
          <div class="mini-sel" id="mx_sc_sel" style="margin:0">
            <button class="pill on" data-v="0" onclick="setScPreset(0)">Off</button>
            <button class="pill" data-v="35" onclick="setScPreset(35)">Subtil</button>
            <button class="pill" data-v="70" onclick="setScPreset(70)">French</button>
            <button class="pill" data-v="95" onclick="setScPreset(95)">Max</button>
          </div>
          <div class="strip-sends">
            <button class="snd-btn rev on" id="mx_sc_synth" onclick="togScTarget('scSynth')">🎹 Synthé</button>
            <button class="snd-btn rev on" id="mx_sc_tb" onclick="togScTarget('scTb')">🎛️ TB-303</button>
          </div>
          <div class="knob-line" title="Profondeur du pompage déclenché par chaque coup de grosse caisse (BD) de la TR-808/909">
            <label><span>Pump Depth</span><span id="mx_v_scd">0%</span></label>
            <input type="range" id="mx_r_scd" min="0" max="100" value="0" oninput="setScParam('scDepth',+this.value)">
          </div>
          <div class="knob-line" title="Vitesse à laquelle le synthé / la 303 remonte après le coup de kick">
            <label><span>SC Release</span><span id="mx_v_scr">160 ms</span></label>
            <input type="range" id="mx_r_scr" min="60" max="450" step="5" value="160" oninput="setScParam('scRel',+this.value)">
          </div>
          <div style="font-size:.62rem;color:var(--mut);line-height:1.3">Écoute le <b>Kick (BD)</b> de la TR-808/909 pour faire « pomper » le synthé et/ou la 303 façon French Touch.</div>
        </div>
      </div>
    </div>
  </div>

  <!-- BANDEAU REBIRTH : BANQUES PATTERNS A-H + MODE SONG (TR + TB-303) -->
  <div class="song-bar">
    <div class="song-top">
      <div style="display:flex;align-items:center;gap:6px;flex-wrap:wrap">
        <span class="song-lbl">🎛️ Patterns A–H &amp; Song</span>
        <span id="bankSavedLbl" style="font-size:.62rem;color:#62d478;font-weight:700">✓ Auto-sauvé</span>
      </div>
      <div class="banks" id="bankBtns"></div>
      <div style="display:flex;gap:4px;flex-wrap:wrap">
        <button class="preset-btn" id="btnCopyPaste" onclick="startCopyBank()" title="Copier la banque active dans une autre banque A–H">📋 Dupliquer</button>
        <button class="preset-btn" id="btnAddBar" onclick="addBarToSong()" title="Ajouter la banque active à la fin du morceau">+ Mesure A</button>
        <button class="preset-btn" onclick="doubleSong()" title="Doubler la séquence du morceau">×2</button>
        <button class="preset-btn" onclick="clearSong()" title="Réinitialiser le morceau sur la banque active">🗑 Song</button>
        <button class="preset-btn on" id="btnModePat" onclick="setPlayMode('pattern')" title="Boucle sur la banque sélectionnée">Pattern</button>
        <button class="preset-btn" id="btnModeSong" onclick="setPlayMode('song')" title="Enchaîne les mesures du morceau">Song</button>
        <button class="preset-btn" id="btnMasterPlay" onclick="toggleMasterPlay()">▶ Play All</button>
        <button class="preset-btn" onclick="exportSessionJson()" title="Exporter toute la session (banques, song, synthés, mixer) en JSON">⬇ JSON</button>
        <button class="preset-btn" onclick="document.getElementById('impJsonFile').click()" title="Importer un fichier JSON sauvegardé">⬆</button>
        <input type="file" id="impJsonFile" accept=".json,application/json" style="display:none" onchange="importSessionJson(this)">
      </div>
    </div>
    <div class="song-hint" id="copyBanner">
      <span id="copyBannerTxt">Clique sur la banque cible (A–H) pour coller</span>
      <button class="preset-btn" onclick="cancelCopyBank()">✕ Annuler</button>
    </div>
    <div class="song-chain" id="songChain"></div>
  </div>

  <!-- BANDEAU ARPÉGIATEUR UNIVERSEL (Tous synthés · Accords + Renversements + Sync Horloge TR) -->
  <div class="arp-bar" id="arpBar">
    <div class="arp-row" style="justify-content:space-between">
      <div class="arp-row">
        <span class="song-lbl" style="color:#7db9ff">🎹 Arpeggiator</span>
        <button class="preset-btn" id="btnArpOn" onclick="toggleArpMod()">ARP OFF</button>
        <button class="preset-btn" id="btnArpHold" onclick="toggleArpHold()" title="Maintient l'arpège quand tu soulèves le stylet">HOLD</button>
        <select id="arpChord" onchange="setArpMod('chord',this.value)" title="Type d'accord généré sur la note de base">
          <option value="oct">Octave (Moroder)</option>
          <option value="pow">Power 5th (Kraftwerk)</option>
          <option value="maj">Majeur (80s Pop)</option>
          <option value="min" selected>Mineur (Synthwave)</option>
          <option value="maj7">Maj 7 (Juno Pad)</option>
          <option value="min7">Min 7 (Funk / House)</option>
          <option value="dom7">Dom 7 (Blues / Acid)</option>
          <option value="sus2">Sus 2 (Jarre)</option>
          <option value="sus4">Sus 4 (Tension)</option>
          <option value="min9">Min 9 (Neon 80s)</option>
          <option value="dim7">Dim 7 (Sci-Fi)</option>
          <option value="phryg">Phrygien (Dark Acid)</option>
        </select>
        <div class="arp-grp" id="arpInv">
          <small>Inv</small>
          <button class="pill on" data-v="0" onclick="setArpMod('inv',0)">0</button>
          <button class="pill" data-v="1" onclick="setArpMod('inv',1)">1</button>
          <button class="pill" data-v="2" onclick="setArpMod('inv',2)">2</button>
          <button class="pill" data-v="3" onclick="setArpMod('inv',3)">3</button>
        </div>
        <div class="arp-grp" id="arpOct">
          <small>Oct</small>
          <button class="pill" data-v="1" onclick="setArpMod('octs',1)">1</button>
          <button class="pill on" data-v="2" onclick="setArpMod('octs',2)">2</button>
          <button class="pill" data-v="3" onclick="setArpMod('octs',3)">3</button>
        </div>
      </div>
      <span id="arpSyncLbl" style="font-size:.66rem;color:#8ea7cc;font-weight:700">Sync TR · 120 BPM</span>
    </div>
    <div class="arp-row">
      <div class="arp-grp" id="arpDir">
        <small>Sens</small>
        <button class="pill on" data-v="up" onclick="setArpMod('dir','up')">UP</button>
        <button class="pill" data-v="down" onclick="setArpMod('dir','down')">DOWN</button>
        <button class="pill" data-v="updn_ex" onclick="setArpMod('dir','updn_ex')" title="Up/Down exclusif (sans répéter les extrêmes)">U/D EX</button>
        <button class="pill" data-v="updn_in" onclick="setArpMod('dir','updn_in')" title="Up/Down inclusif (répète les notes extrêmes)">U/D IN</button>
        <button class="pill" data-v="rand" onclick="setArpMod('dir','rand')">RAND</button>
      </div>
      <div class="arp-grp" id="arpDiv">
        <small>Rythme</small>
        <button class="pill" data-v="4" onclick="setArpMod('div','4')">1/4</button>
        <button class="pill" data-v="8" onclick="setArpMod('div','8')">1/8</button>
        <button class="pill" data-v="8t" onclick="setArpMod('div','8t')">1/8T</button>
        <button class="pill on" data-v="16" onclick="setArpMod('div','16')">1/16</button>
        <button class="pill" data-v="32" onclick="setArpMod('div','32')">1/32</button>
      </div>
      <div class="arp-grp" style="flex:1;min-width:130px;max-width:210px">
        <small>Gate</small>
        <input type="range" id="arpGate" min="20" max="100" value="65" style="flex:1" oninput="setArpMod('gate',+this.value)">
        <small id="vArpGate" style="color:var(--cream);margin:0 0 0 3px">65%</small>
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
  o3Range:-2, o3Wave:"square",   o3Vol:65, o3On:true, o3Detune:-6, o3KbCtrl:true,
  noiseVol:10, noiseOn:false, noiseType:"white", overload:15,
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
const _apiPending = {};
let _apiTimer = null, _apiInFlight = false;
function api(q){
  if(IS_STATIC_DEMO) return;
  const eq = q.indexOf('=');
  const k = eq > 0 ? q.slice(0, eq) : q;
  _apiPending[k] = q;
  if(!_apiTimer) _apiTimer = setTimeout(_flushApi, 90);
}
function _flushApi(){
  _apiTimer = null;
  if(_apiInFlight){ _apiTimer = setTimeout(_flushApi, 90); return; }
  const keys = Object.keys(_apiPending);
  if(!keys.length) return;
  const qs = keys.map(k=>_apiPending[k]).join('&');
  for(let i=0;i<keys.length;i++) delete _apiPending[keys[i]];
  _apiInFlight = true;
  fetch("/api/set?"+qs,{method:"POST"})
    .catch(()=>{})
    .then(()=>{
      _apiInFlight = false;
      if(Object.keys(_apiPending).length && !_apiTimer) _apiTimer = setTimeout(_flushApi, 80);
    });
}
function smoothParam(param, val, tau){
  if(!param || !ctx || !isFinite(val)) return;
  const now = ctx.currentTime;
  try{
    param.cancelScheduledValues(now);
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
  if(!b) return;
  b.classList.toggle('on', isFs);
  b.textContent = isFs ? '✕ Quitter plein écran' : '⛶ Plein écran';
}
document.addEventListener('fullscreenchange', syncFsBtn);
document.addEventListener('webkitfullscreenchange', syncFsBtn);
function toggleWifiDrawer(){
  const w = document.getElementById('wifi');
  const open = !w.classList.contains('active');
  w.classList.toggle('active', open);
  document.getElementById('btnWifiTop').classList.toggle('open', open);
}
function showTab(id,el){
  document.querySelectorAll('.pane:not(#wifi)').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  document.getElementById(id).classList.add('active'); el.classList.add('active');
  if(id==='stylo' || id==='moog' || id==='juno' || id==='odyssey'){
    if(st.engine !== id){
      stopNote();
      stopAllJunoPoly();
      if(arpDrone) toggleArpDrone();
      st.engine = id;
      const names = {stylo:'STYLOPHONE', moog:'MINIMOOG', juno:'JUNO-106', odyssey:'ARP ODYSSEY'};
      document.getElementById('engLbl').textContent = names[id];
      api('engine='+id);
    }
  }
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
      const hz = (voice.engine==='odyssey' && x.n===2) ? duoHiHz : duoLoHz;
      x.osc.frequency.cancelScheduledValues(now);
      x.osc.frequency.setTargetAtTime(hz * Math.pow(2, x.range), now, 0.012);
    });
    if(voice.engine==='odyssey'){
      if(voice.ring1) voice.ring1.frequency.setTargetAtTime(duoLoHz * Math.pow(2, arp.v1Rng), now, 0.012);
      if(voice.ring2) voice.ring2.frequency.setTargetAtTime(duoHiHz * Math.pow(2, arp.v2Rng), now, 0.012);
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
  glue:    { on:true,  thresh:-14, ratio:2.5, atk:25, rel:160, makeup:2 },
  punch:   { on:true,  thresh:-18, ratio:4,   atk:20, rel:110, makeup:4 },
  french:  { on:true,  thresh:-24, ratio:6,   atk:8,  rel:180, makeup:6 },
  limiter: { on:true,  thresh:-6,  ratio:18,  atk:2,  rel:90,  makeup:3 }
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
}
function setCompParam(k, v){
  mixer[k] = v;
  mixer.compOn = true;
  mixer.compPreset = 'custom';
  syncMixerUI(); applyMixerAudio();
}
function setScPreset(pct){
  mixer.scDepth = pct;
  syncMixerUI(); applyMixerAudio();
}
function setScParam(k, v){
  mixer[k] = v;
  syncMixerUI(); applyMixerAudio();
}
function togScTarget(k){
  mixer[k] = !mixer[k];
  syncMixerUI(); applyMixerAudio();
}
function syncMixerUI(){
  ['synth','tb','tr'].forEach(ch=>{
    const m = mixer[ch];
    document.getElementById('mx_r_'+ch).value = m.vol;
    document.getElementById('mx_v_'+ch).textContent = m.vol+'%';
    document.getElementById('mx_d_'+ch).classList.toggle('on', m.drive);
    document.getElementById('mx_r_s_'+ch).classList.toggle('on', m.reverb);
    const mb = document.getElementById('mx_m_'+ch);
    mb.classList.toggle('on', m.mute); mb.textContent = m.mute ? 'MUTED' : 'MUTE';
  });
  document.getElementById('mx_drv_lbl').textContent = mixer.driveMode.charAt(0).toUpperCase()+mixer.driveMode.slice(1);
  document.querySelectorAll('#mx_drv_sel .pill').forEach(b=>b.classList.toggle('on', b.dataset.m===mixer.driveMode));
  document.getElementById('mx_r_drv').value = mixer.drive; document.getElementById('mx_v_drv').textContent = mixer.drive+'%';
  document.getElementById('mx_r_rev').value = mixer.reverb; document.getElementById('mx_v_rev').textContent = mixer.reverb+'%';
  document.getElementById('mx_r_mst').value = mixer.master; document.getElementById('mx_v_mst').textContent = mixer.master+'%';
  // Compresseur Master
  const cLbl = document.getElementById('mx_cmp_lbl');
  if(cLbl){
    cLbl.textContent = !mixer.compOn ? 'OFF' : (mixer.compPreset==='custom' ? 'CUSTOM' : mixer.compPreset.toUpperCase());
    cLbl.style.color = mixer.compOn ? '#62d478' : '#8b92a0';
  }
  document.querySelectorAll('#mx_cmp_sel .pill').forEach(b=>b.classList.toggle('on', b.dataset.p===mixer.compPreset));
  document.getElementById('mx_r_cth').value = mixer.compThresh;
  document.getElementById('mx_v_cth').textContent = mixer.compThresh + ' dB';
  document.getElementById('mx_r_crat').value = mixer.compRatio;
  document.getElementById('mx_v_crat').textContent = mixer.compRatio + ':1';
  document.getElementById('mx_r_catk').value = mixer.compAtk;
  document.getElementById('mx_v_catk').textContent = mixer.compAtk + ' ms';
  document.getElementById('mx_r_crel').value = mixer.compRel;
  document.getElementById('mx_v_crel').textContent = mixer.compRel + ' ms';
  document.getElementById('mx_r_cmk').value = mixer.compMakeup;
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
  document.getElementById('mx_r_scd').value = mixer.scDepth;
  document.getElementById('mx_v_scd').textContent = mixer.scDepth + '%';
  document.getElementById('mx_r_scr').value = mixer.scRel;
  document.getElementById('mx_v_scr').textContent = mixer.scRel + ' ms';
}

// --- Construction des sélecteurs d'oscillateurs Minimoog ---
function buildOscUI(n){
  const rBox = document.getElementById(`o${n}_rng`);
  const wBox = document.getElementById(`o${n}_wav`);
  RANGES.forEach(([txt,val])=>{
    const b=document.createElement('button'); b.className='pill'; b.textContent=txt; b.dataset.v=val;
    b.onclick=()=>{
      moog[`o${n}Range`]=val; syncMoogUI();
      if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
        const now = ctx.currentTime;
        voice.oscs.forEach(x=>{
          if(x.n===n){
            x.range = val;
            const refHz = x.kbTrack ? voice.baseHz : 220;
            x.osc.frequency.cancelScheduledValues(now);
            x.osc.frequency.setTargetAtTime(refHz * Math.pow(2, val), now, 0.015);
          }
        });
      }
      api(`o${n}Range=${val}`);
    };
    rBox.appendChild(b);
  });
  WAVES.forEach(([txt,val])=>{
    const b=document.createElement('button'); b.className='pill'; b.textContent=txt; b.dataset.v=val;
    if(val==='pulse') b.title='1er clic : Pulse Large (30%) · 2e clic : Pulse Étroit (12%)';
    b.onclick=()=>{
      let next = val;
      if(val==='pulse'){
        const cur = moog[`o${n}Wave`];
        next = (cur==='pulse') ? 'pulse_n' : 'pulse';
      }
      moog[`o${n}Wave`]=next; syncMoogUI();
      if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
        voice.oscs.forEach(x=>{ if(x.n===n) setOscShape(x.osc, next); });
      }
      api(`o${n}Wave=${next}`);
    };
    wBox.appendChild(b);
  });
}
[1,2,3].forEach(buildOscUI);

function setDetune(n, val){
  const k = `o${n}Detune`, lbl = `v_o${n}d`, inp = `m_o${n}d`;
  document.getElementById(inp).value = val;
  setMoog(k, val, lbl, ' ct', true);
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
  if(lbl){
    const s = (k==='lfoRate') ? fmtLfoHz(v) : ((signed && v>0 ? '+' : '') + v + (suf||''));
    document.getElementById(lbl).textContent=s;
  }
  if(k==='modMix') updateModMixLabel();
  if(st.engine==='moog' && voice && voice.engine==='moog' && ctx){
    if(k==='o2Detune' || k==='o3Detune'){
      voice.oscs.forEach(x=>{
        if(k==='o2Detune' && x.n===2){ x.detune=v; smoothParam(x.osc.detune, v, 0.01); }
        if(k==='o3Detune' && x.n===3){ x.detune=v; smoothParam(x.osc.detune, v, 0.01); }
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
    } else if(k==='lfoRate' && voice.lfo){
      smoothParam(voice.lfo.frequency, v, 0.015);
    } else if(k==='lfoDepth'){
      if(voice.pitchModGain) smoothParam(voice.pitchModGain.gain, moog.oscMod ? (v/100)*120 : 0, 0.015);
      if(voice.filtModGain)  smoothParam(voice.filtModGain.gain, moog.filterMod ? safeVcfModCents(v, voice.baseCut) : 0, 0.015);
    } else if(k==='modMix' && voice.modAGain && voice.modBGain){
      smoothParam(voice.modAGain.gain, 1 - v/100, 0.015);
      smoothParam(voice.modBGain.gain, v/100, 0.015);
    } else if(k==='overload'){
      updateOvlLed(v);
      if(voice.ovlShaper) voice.ovlShaper.curve = makeAsymOverloadCurve(v);
      if(voice.ovlPreGain) smoothParam(voice.ovlPreGain.gain, 1.0 + Math.pow(v/100, 1.35)*2.1, 0.015);
      if(voice.ovlTrim)    smoothParam(voice.ovlTrim.gain, 1.0 - (v/100)*0.40, 0.015);
      if(voice.fbGain)     smoothParam(voice.fbGain.gain, Math.pow(Math.max(0, (v - 15)/85), 1.5) * 0.58, 0.015);
    }
  }
  if(k==='overload') updateOvlLed(v);
  api(k+'='+v);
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
          const refHz = x.kbTrack ? voice.baseHz : 220;
          smoothParam(x.osc.frequency, refHz * Math.pow(2, x.range), 0.015);
        }
      });
    }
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
  const aName = moog.modSrcA==='osc3' ? 'O3' : 'FEG';
  const bName = moog.modSrcB==='lfo'  ? 'LFO' : 'NS';
  document.getElementById('v_mmx').textContent = `${100-moog.modMix}% ${aName} / ${moog.modMix}% ${bName}`;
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
  [1,2,3].forEach(n=>{
    const rv=moog[`o${n}Range`], wv=moog[`o${n}Wave`];
    document.querySelectorAll(`#o${n}_rng .pill`).forEach(b=>b.classList.toggle('on',+b.dataset.v===rv));
    document.querySelectorAll(`#o${n}_wav .pill`).forEach(b=>{
      if(b.dataset.v==='pulse'){
        const isP = (wv==='pulse' || wv==='pulse_n');
        b.classList.toggle('on', isP);
        b.textContent = (wv==='pulse_n') ? 'Pls E' : (wv==='pulse' ? 'Pls L' : 'Pls');
      } else {
        b.classList.toggle('on', b.dataset.v===wv);
      }
    });
    const rTxt=(RANGES.find(x=>x[1]===rv)||["8'"])[0];
    const wTxt = (wv==='pulse_n') ? 'Pls Étroit' : (wv==='pulse' ? 'Pls Large' : (WAVES.find(x=>x[1]===wv)||["Saw"])[0]);
    document.getElementById(`m_o${n}_info`).textContent=rTxt+' · '+wTxt;
  });
  const mapVal = [
    ['m_o2d','o2Detune','v_o2d',' ct',true], ['m_o3d','o3Detune','v_o3d',' ct',true],
    ['m_v1','o1Vol'], ['m_v2','o2Vol'], ['m_v3','o3Vol'], ['m_vn','noiseVol'],
    ['m_ovl','overload','v_ovl','%'], ['m_mmx','modMix'],
    ['m_gld','glide','v_gld',' ms'], ['m_lfd','lfoDepth','v_lfd','%'],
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
  document.getElementById('m_lfr').value = lfoHzToPos(moog.lfoRate);
  document.getElementById('v_lfr').textContent = fmtLfoHz(moog.lfoRate);
  [['sw_o1','o1On'],['sw_o2','o2On'],['sw_o3','o3On'],['sw_ns','noiseOn'],
   ['sw_omod','oscMod'],['sw_fmod','filterMod'],['sw_kb1','kbCtrl1'],['sw_kb2','kbCtrl2'],
   ['sw_fdec','fDecayOn'],['sw_ldec','lDecayOn']].forEach(([id,k])=>{
    const b=document.getElementById(id); b.classList.toggle('on',moog[k]); b.textContent=moog[k]?'ON':'OFF';
  });
  const o3kb=document.getElementById('sw_o3kb');
  o3kb.classList.toggle('on', moog.o3KbCtrl); o3kb.textContent = moog.o3KbCtrl ? 'KB ON' : 'FREE';
  const nt=document.getElementById('sw_nt'); nt.textContent=(moog.noiseType==='white')?'WHT':'PNK';
  const fm=document.getElementById('sw_fmode'); fm.textContent=(moog.filterMode==='lowpass')?'LO (LPF)':'HI (HPF)';
  document.getElementById('sw_lfw').textContent = (moog.lfoWave==='triangle') ? 'TRI' : 'SQR';
  document.getElementById('sw_msa').textContent = (moog.modSrcA==='osc3') ? 'OSC 3' : 'FILT EG';
  document.getElementById('sw_msb').textContent = (moog.modSrcB==='lfo')  ? 'LFO' : 'NOISE';
  updateModMixLabel();
  updateOvlLed(moog.overload);
  document.getElementById('v_kbPct').textContent = Math.round(keyTrackAmount()*100) + '%';
}
function loadPreset(name, btn){
  const p = PRESETS[name];
  Object.assign(moog, p);
  document.querySelectorAll('#moog .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  // Applique aussi le send Drive/Reverb suggéré par le preset dans le Mixer
  if(p.driveMode){
    mixer.synth.drive = (p.driveMode !== 'off');
    if(p.driveMode !== 'off'){ mixer.driveMode = p.driveMode; mixer.drive = p.drive || 50; }
  }
  if(typeof p.reverb === 'number'){ mixer.synth.reverb = (p.reverb > 15); mixer.reverb = p.reverb; }
  syncMoogUI(); syncMixerUI(); applyMixerAudio();
}
syncMoogUI();

// --- ROLAND JUNO-106 (DCO vrai PWM + Sub divisé + HPF Bass Boost + Polarité ENV +/- + VCA ENV/GATE + Stereo Chorus + Poly 1/2 & Unisson + Portamento) ---
let junoPolyVoices = {}, junoLastHz = 0;
let juno = {
  range:0, sqr:true, saw:true, pwmMode:"lfo", pwm:45, sub:55, noise:5,
  lfoRate:4.2, lfoDelay:150, lfoDepth:10,
  hpf:1, cutoff:1800, reso:25, envPol:1, envMod:55, vcfLfo:10, kybd:70,
  vcaMode:"env", chorus:1, a:35, d:350, s:70, r:280, reverb:35,
  keyMode:"poly1", porta:0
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
  const amt = Math.max(0, Math.min(100, juno.pwm)) / 100;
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
  syncJunoUI();
  api('j_km='+m);
}
function setJuno(k, v, lbl, suf){
  juno[k] = v;
  if(lbl) document.getElementById(lbl).textContent = (k==='lfoRate' ? v.toFixed(1) : v) + (suf||'');
  if(k==='range' || k==='hpf') syncJunoUI();
  if(st.engine==='juno' && ctx){
    const list = getActiveJunoVoices();
    if(k==='pwm'){
      updateJunoLivePwm();
    } else if(k==='sub' || k==='noise'){
      updateJunoLiveMix();
    } else {
      list.forEach(jv=>{
        if((k==='cutoff' || k==='kybd') && jv.filters){
          const tc = safeCut(juno.cutoff * Math.pow(jv.baseHz/220, juno.kybd/100));
          jv.baseCut = tc;
          jv.filters.forEach(fl=>smoothParam(fl.frequency, tc, 0.015));
          if(jv.vcfLfoGain) smoothParam(jv.vcfLfoGain.gain, safeVcfModCents(juno.vcfLfo, tc), 0.015);
        } else if(k==='reso' && jv.filters){
          applyVcfQ(jv.filters, v, false);
        } else if(k==='lfoRate' && jv.lfo){
          smoothParam(jv.lfo.frequency, v, 0.015);
        } else if(k==='lfoDepth' && jv.lfoPitch){
          smoothParam(jv.lfoPitch.gain, (v/100)*45, 0.015);
        } else if(k==='vcfLfo' && jv.vcfLfoGain){
          smoothParam(jv.vcfLfoGain.gain, safeVcfModCents(v, jv.baseCut), 0.015);
        } else if(k==='hpf' && jv.hpf){
          applyJunoHpf(jv.hpf, v);
        } else if(k==='range'){
          jv.oscs.forEach(x=>{
            x.range = (x.n===3) ? (v-1) : v;
            smoothParam(x.osc.frequency, jv.baseHz * Math.pow(2, x.range), 0.015);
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
function togJunoPwmMode(){
  const order = ['lfo', 'man', 'env'];
  juno.pwmMode = order[(order.indexOf(juno.pwmMode) + 1) % 3];
  syncJunoUI(); updateJunoLivePwm(); api('j_pwmm='+juno.pwmMode);
}
function togJunoEnvPol(){ juno.envPol = -juno.envPol; syncJunoUI(); api('j_pol='+juno.envPol); }
function togJunoVcaMode(){ juno.vcaMode=(juno.vcaMode==='env')?'gate':'env'; syncJunoUI(); api('j_vca='+juno.vcaMode); }
function setJunoChorus(c){ juno.chorus=c; syncJunoUI(); applyJunoChorusLive(); api('j_chorus='+c); }
function syncJunoUI(){
  document.querySelectorAll('#j_rng .pill').forEach(b=>b.classList.toggle('on',+b.dataset.v===juno.range));
  document.getElementById('j_rng_v').textContent = juno.range<0?"16'":(juno.range>0?"4'":"8'");
  document.getElementById('jw_sqr').classList.toggle('on', juno.sqr);
  document.getElementById('jw_saw').classList.toggle('on', juno.saw);
  const pm = document.getElementById('jw_pwmm');
  pm.textContent = juno.pwmMode==='lfo' ? 'PWM: LFO' : (juno.pwmMode==='env' ? 'PWM: ENV' : 'PWM: MAN');
  pm.classList.toggle('on', juno.pwmMode!=='man');
  const pol = document.getElementById('jw_pol');
  pol.textContent = juno.envPol>0 ? '+ NORM' : '− INV';
  pol.classList.toggle('on', juno.envPol>0);
  const vm = document.getElementById('jw_vca');
  vm.textContent = juno.vcaMode==='env' ? 'ENV' : 'GATE';
  vm.classList.toggle('on', juno.vcaMode==='env');
  document.querySelectorAll('#j_hpf .pill').forEach(b=>b.classList.toggle('on',+b.dataset.v===juno.hpf));
  document.querySelectorAll('#j_kmode .pill').forEach(b=>b.classList.toggle('on',b.dataset.v===juno.keyMode));
  document.getElementById('jv_hpf').textContent = ['Bass +6dB (0)','Flat (1)','240 Hz (2)','700 Hz (3)'][juno.hpf];
  document.getElementById('jv_ch').textContent = ['OFF','I','II','I+II'][juno.chorus];
  [0,1,2,3].forEach(i=>{
    const b=document.getElementById('jch_'+i);
    b.className = 'ch-btn' + (juno.chorus===i ? (' on'+i) : '');
  });
  [['jr_lfdel','lfoDelay','jv_lfdel',' ms'],['jr_pwm','pwm','jv_pwm','%'],
   ['jr_sub','sub','jv_sub','%'],['jr_ns','noise','jv_ns','%'],['jr_lfd','lfoDepth','jv_lfd','%'],
   ['jr_cut','cutoff','jv_cut',' Hz'],['jr_res','reso','jv_res','%'],['jr_env','envMod','jv_env','%'],
   ['jr_flfo','vcfLfo','jv_flfo','%'],['jr_kyb','kybd','jv_kyb','%'],
   ['jr_a','a','jv_a',' ms'],['jr_d','d','jv_d',' ms'],['jr_s','s','jv_s','%'],
   ['jr_r','r','jv_r',' ms'],['jr_prt','porta','jv_prt',' ms']].forEach(([id,k,lb,sf])=>{
    document.getElementById(id).value=juno[k];
    document.getElementById(lb).textContent=juno[k]+sf;
  });
  document.getElementById('jr_lfr').value=Math.round(juno.lfoRate*10);
  document.getElementById('jv_lfr').textContent=juno.lfoRate.toFixed(1)+' Hz';
}
function loadJunoPreset(name, btn){
  Object.assign(juno, JUNO_PRESETS[name]);
  stopNote(); stopAllJunoPoly();
  document.querySelectorAll('#juno .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  mixer.synth.reverb = (juno.reverb > 15);
  syncJunoUI(); syncMixerUI(); applyMixerAudio(); applyJunoChorusLive();
}
syncJunoUI();

// --- ARP ODYSSEY REV 3 (VCO1/2 + Sync + Ring Mod + S/H Lag + VCF Rev I/II/III -> HPF + ADSR & AR + Duophonie) ---
let arpDrone = false;
let arp = {
  lfoRate:6.0, shSrc:'noise', shTrig:'lfo', lag:15, porta:20, duo:false, vcaGain:0,
  v1Rng:0, v1Wav:'sawtooth', v1FmSrc:'lfo', v1Fm:8,
  v2Rng:0, v2Wav:'sawtooth', v2Coarse:0, v2Fine:7, sync:false, v2FmSrc:'adsr', v2Fm:0,
  m1:85, m2:80, auxSrc:'ring', mAux:0,
  rev:2, cut:1600, res:40, kybd:75, vcfM1Src:'sh', vcfM1:0, vcfM2Src:'adsr', vcfM2:65, hpf:30,
  vcaEnv:'ar', arA:8, arR:180, a:10, d:260, s:45, r:200
};
const ARP_PRESETS = {
  herbie: {lfoRate:5.8, shSrc:'noise',shTrig:'lfo', lag:10, porta:28, duo:false,vcaGain:0,  v1Rng:0, v1Wav:'sawtooth',v1FmSrc:'lfo',v1Fm:10, v2Rng:0, v2Wav:'pulse',   v2Coarse:0, v2Fine:9,  sync:true, v2FmSrc:'adsr',v2Fm:22, m1:85,m2:85,auxSrc:'ring', mAux:0,  rev:1,cut:1150,res:52,kybd:80,vcfM1Src:'lfo',vcfM1:8, vcfM2Src:'adsr',vcfM2:78,hpf:120,vcaEnv:'ar',  arA:5, arR:140,a:6,  d:210,s:28,r:160},
  sync:   {lfoRate:6.0, shSrc:'noise',shTrig:'lfo', lag:15, porta:45, duo:false,vcaGain:0,  v1Rng:0, v1Wav:'sawtooth',v1FmSrc:'lfo',v1Fm:6,  v2Rng:0, v2Wav:'sawtooth',v2Coarse:7, v2Fine:0,  sync:true, v2FmSrc:'adsr',v2Fm:85, m1:45,m2:100,auxSrc:'ring',mAux:0,  rev:2,cut:2600,res:44,kybd:85,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:60,hpf:80, vcaEnv:'adsr',arA:8, arR:200,a:12, d:420,s:45,r:240},
  cars:   {lfoRate:5.2, shSrc:'noise',shTrig:'lfo', lag:10, porta:32, duo:false,vcaGain:0,  v1Rng:0, v1Wav:'sawtooth',v1FmSrc:'lfo',v1Fm:8,  v2Rng:0, v2Wav:'sawtooth',v2Coarse:12,v2Fine:4,  sync:true, v2FmSrc:'adsr',v2Fm:95, m1:30,m2:100,auxSrc:'ring',mAux:0,  rev:3,cut:3800,res:34,kybd:85,vcfM1Src:'lfo',vcfM1:0, vcfM2Src:'adsr',vcfM2:42,hpf:110,vcaEnv:'ar',  arA:4, arR:160,a:4,  d:190,s:18,r:170},
  jarre:  {lfoRate:3.4, shSrc:'noise',shTrig:'lfo', lag:65, porta:22, duo:false,vcaGain:0,  v1Rng:-1,v1Wav:'sawtooth',v1FmSrc:'lfo',v1Fm:4,  v2Rng:-1,v2Wav:'pulse',   v2Coarse:0, v2Fine:-11,sync:false,v2FmSrc:'lfo', v2Fm:6,  m1:95,m2:85,auxSrc:'pink', mAux:10, rev:2,cut:680, res:56,kybd:65,vcfM1Src:'sh', vcfM1:14,vcfM2Src:'adsr',vcfM2:74,hpf:28, vcaEnv:'adsr',arA:10,arR:180,a:10, d:280,s:42,r:200},
  r2d2:   {lfoRate:9.5, shSrc:'noise',shTrig:'lfo', lag:12, porta:0,  duo:false,vcaGain:0,  v1Rng:1, v1Wav:'pulse',   v1FmSrc:'sh', v1Fm:65, v2Rng:1, v2Wav:'sawtooth',v2Coarse:5, v2Fine:15, sync:false,v2FmSrc:'sh',  v2Fm:75, m1:40,m2:40,auxSrc:'ring', mAux:90, rev:1,cut:1800,res:72,kybd:40,vcfM1Src:'sh', vcfM1:85,vcfM2Src:'adsr',vcfM2:30,hpf:220,vcaEnv:'ar',  arA:5, arR:180,a:8,  d:200,s:60,r:180},
  ring:   {lfoRate:4.2, shSrc:'vco1', shTrig:'lfo', lag:20, porta:10, duo:true, vcaGain:0,  v1Rng:0, v1Wav:'pulse',   v1FmSrc:'lfo',v1Fm:5,  v2Rng:0, v2Wav:'pulse',   v2Coarse:7, v2Fine:18, sync:false,v2FmSrc:'lfo', v2Fm:10, m1:20,m2:20,auxSrc:'ring', mAux:100,rev:3,cut:3200,res:38,kybd:70,vcfM1Src:'lfo',vcfM1:10,vcfM2Src:'adsr',vcfM2:65,hpf:180,vcaEnv:'adsr',arA:5, arR:250,a:3,  d:320,s:12,r:380},
  drone:  {lfoRate:4.8, shSrc:'noise',shTrig:'lfo', lag:95, porta:60, duo:false,vcaGain:72, v1Rng:-1,v1Wav:'sawtooth',v1FmSrc:'sh', v1Fm:18, v2Rng:0, v2Wav:'pulse',   v2Coarse:7, v2Fine:-8, sync:false,v2FmSrc:'sh',  v2Fm:28, m1:80,m2:70,auxSrc:'pink', mAux:28, rev:2,cut:950, res:68,kybd:60,vcfM1Src:'sh', vcfM1:82,vcfM2Src:'adsr',vcfM2:20,hpf:40, vcaEnv:'ar',  arA:40,arR:500,a:80, d:500,s:70,r:500}
};
function setArpV2Interval(stVal){
  document.getElementById('ar_v2t').value = stVal;
  setArp('v2Coarse', stVal, 'av_v2t', ' st', true);
}
function retriggerArpDroneIfOn(){
  if(arpDrone && st.engine==='odyssey'){
    const idx = (voice && typeof voice.noteIdx==='number') ? voice.noteIdx : 3;
    stopNote();
    playNote(idx);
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
function setArp(k, v, lbl, suf, signed){
  arp[k] = v;
  if(lbl) document.getElementById(lbl).textContent = (signed && v>0 ? '+' : '') + (k==='lfoRate'?v.toFixed(1):v) + (suf||'');
  if(k==='v1Rng' || k==='v2Rng' || k==='rev') syncArpUI();
  if(k==='rev') retriggerArpDroneIfOn();
  if(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx){
    if((k==='cut' || k==='kybd') && voice.filters){
      const tc = safeCut(arp.cut * Math.pow(voice.baseHz/220, arp.kybd/100));
      voice.baseCut = tc;
      voice.filters.forEach(fl=>smoothParam(fl.frequency, tc, 0.015));
      if(voice.vcfM1Gain) smoothParam(voice.vcfM1Gain.gain, safeVcfModCents(arp.vcfM1, tc), 0.015);
    } else if(k==='res' && voice.filters){
      applyVcfQ(voice.filters, v, arp.rev===1);
    } else if(k==='hpf' && voice.hpf){
      smoothParam(voice.hpf.frequency, v, 0.015);
    } else if(k==='lfoRate' && voice.lfo){
      smoothParam(voice.lfo.frequency, v, 0.015);
      if(arp.shTrig === 'lfo' && voice.stepSH && voice.shTimer){
        clearInterval(voice.shTimer);
        voice.shTimer = setInterval(voice.stepSH, Math.max(40, Math.round(1000 / Math.max(0.4, v))));
      }
    } else if(k==='m1' || k==='m2' || k==='mAux'){
      updateArpLiveMix();
    } else if(k==='v1Fm' && voice.v1FmGain){
      smoothParam(voice.v1FmGain.gain, (v/100)*(arp.v1FmSrc==='sh' ? 700 : 85), 0.015);
    } else if(k==='v2Fm' && voice.v2FmGain){
      smoothParam(voice.v2FmGain.gain, (v/100)*(arp.v2FmSrc==='sh' ? 900 : 95), 0.015);
    } else if(k==='vcfM1' && voice.vcfM1Gain){
      smoothParam(voice.vcfM1Gain.gain, safeVcfModCents(v, voice.baseCut), 0.015);
    } else if(k==='v1Rng' || k==='v2Rng'){
      const n = (k==='v1Rng') ? 1 : 2;
      const vx = voice.oscs.find(x=>x.n===n);
      if(vx){
        vx.range = v;
        const hz = (n===2 && arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : voice.baseHz;
        smoothParam(vx.osc.frequency, hz * Math.pow(2, v), 0.015);
        if(n===1 && voice.ring1) smoothParam(voice.ring1.frequency, hz * Math.pow(2, v), 0.015);
        if(n===2 && voice.ring2) smoothParam(voice.ring2.frequency, hz * Math.pow(2, v), 0.015);
      }
    } else if(k==='v2Coarse' || k==='v2Fine'){
      const v2 = voice.oscs.find(x=>x.n===2);
      if(v2){
        const det = arp.v2Coarse*100 + arp.v2Fine;
        v2.detune = det; smoothParam(v2.osc.detune, det, 0.01);
        if(voice.ring2) smoothParam(voice.ring2.detune, det, 0.01);
      }
    } else if(k==='vcaGain' && arpDrone && voice.vca){
      smoothParam(voice.vca.gain, Math.max(0.0001, (v/100)*0.30), 0.03);
    }
  }
  api('a_'+k+'='+v);
}
function togArp(k){ arp[k]=!arp[k]; syncArpUI(); if(k==='sync') retriggerArpDroneIfOn(); api('a_'+k+'='+(arp[k]?1:0)); }
function togArpChoice(k, arr){
  const i = arr.indexOf(arp[k]);
  arp[k] = arr[(i+1) % arr.length];
  syncArpUI();
  if(st.engine==='odyssey' && voice && voice.engine==='odyssey' && ctx){
    if(k==='v1Wav'){ const v1=voice.oscs.find(x=>x.n===1); if(v1) setOscShape(v1.osc, arp.v1Wav); }
    else if(k==='v2Wav'){ const v2=voice.oscs.find(x=>x.n===2); if(v2) setOscShape(v2.osc, arp.v2Wav); }
    else { retriggerArpDroneIfOn(); }
  }
  api('a_'+k+'='+arp[k]);
}
function toggleArpDrone(){
  arpDrone = !arpDrone;
  const b = document.getElementById('aw_drn');
  b.classList.toggle('on', arpDrone); b.textContent = arpDrone ? 'DRONE ON' : 'OFF';
  if(arpDrone){
    if(arp.vcaGain < 20){ arp.vcaGain = 65; syncArpUI(); }
    if(st.engine !== 'odyssey'){ st.engine = 'odyssey'; document.getElementById('engLbl').textContent='ARP ODYSSEY'; }
    playNote(3);
  } else {
    stopNote();
  }
}
function syncArpUI(){
  document.querySelectorAll('#a_o1r .pill[data-v]').forEach(b=>b.classList.toggle('on',+b.dataset.v===arp.v1Rng));
  document.querySelectorAll('#a_o2r .pill[data-v]').forEach(b=>b.classList.toggle('on',+b.dataset.v===arp.v2Rng));
  document.querySelectorAll('#a_rev .pill').forEach(b=>b.classList.toggle('on',+b.dataset.v===arp.rev));
  const rTxt = r => r<0?"16'":(r>0?"4'":"8'");
  document.getElementById('av_o1i').textContent = rTxt(arp.v1Rng)+' · '+(arp.v1Wav==='pulse'?'Pls':'Saw');
  document.getElementById('aw_v1w').textContent = arp.v1Wav==='pulse'?'PLS':'SAW';
  document.getElementById('aw_v2w').textContent = arp.v2Wav==='pulse'?'PLS':'SAW';
  document.getElementById('aw_sync').classList.toggle('on', arp.sync);
  document.getElementById('aw_duo').classList.toggle('on', arp.duo);
  document.getElementById('aw_duo').textContent = arp.duo ? 'DUO (2V)' : 'MONO';
  document.getElementById('aw_shs').textContent = arp.shSrc==='noise' ? 'NOISE' : 'VCO 1';
  document.getElementById('aw_sht').textContent = arp.shTrig==='lfo' ? 'LFO' : 'KYBD';
  document.getElementById('aw_v1fms').textContent = arp.v1FmSrc.toUpperCase();
  document.getElementById('aw_v2fms').textContent = arp.v2FmSrc.toUpperCase();
  document.getElementById('aw_aux').textContent = arp.auxSrc==='ring' ? 'RING' : (arp.auxSrc==='pink'?'PINK':'WHITE');
  document.getElementById('aw_fm1s').textContent = arp.vcfM1Src==='sh' ? 'S/H' : 'LFO';
  document.getElementById('aw_fm2s').textContent = arp.vcfM2Src.toUpperCase();
  document.getElementById('aw_ve').textContent = arp.vcaEnv.toUpperCase();
  const mapA = [
    ['ar_lag','lag','av_lag',' ms'], ['ar_prt','porta','av_prt',' ms'], ['ar_vg','vcaGain','av_vg','%'],
    ['ar_v1fm','v1Fm','av_v1fm','%'], ['ar_v2t','v2Coarse','av_v2t',' st',true], ['ar_v2f','v2Fine','av_v2f',' ct',true],
    ['ar_v2fm','v2Fm','av_v2fm','%'], ['ar_m1','m1','av_m1','%'], ['ar_m2','m2','av_m2','%'], ['ar_ma','mAux','av_ma','%'],
    ['ar_cut','cut','av_cut',' Hz'], ['ar_res','res','av_res','%'], ['ar_kyb','kybd','av_kyb','%'],
    ['ar_fm1','vcfM1','av_fm1','%'], ['ar_fm2','vcfM2','av_fm2','%'], ['ar_hpf','hpf','av_hpf',' Hz'],
    ['ar_ara','arA','av_ara',' ms'], ['ar_arr','arR','av_arr',' ms'],
    ['ar_a','a','av_a',' ms'], ['ar_d','d','av_d',' ms'], ['ar_s','s','av_s','%'], ['ar_r','r','av_r',' ms']
  ];
  mapA.forEach(([id,k,lb,sf,sgn])=>{
    document.getElementById(id).value = arp[k];
    document.getElementById(lb).textContent = (sgn&&arp[k]>0?'+':'')+arp[k]+sf;
  });
  document.getElementById('ar_lfr').value = Math.round(arp.lfoRate*10);
  document.getElementById('av_lfr').textContent = arp.lfoRate.toFixed(1)+' Hz';
}
function loadArpPreset(name, btn){
  Object.assign(arp, ARP_PRESETS[name]);
  document.querySelectorAll('#odyssey .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  syncArpUI();
  if(name==='drone' && !arpDrone) toggleArpDrone();
  else if(name!=='drone' && arpDrone) toggleArpDrone();
}
syncArpUI();

// --- MOTEUR WEBAUDIO CENTRALISÉ (3 tranches Mixer -> Bus Drive + Bus Reverb -> Master Comp) ---
let ctx = null, voice = null, noiseBuf = null, pinkBuf = null, pulseWave25 = null, pulseWaveNarrow = null;
let mixBus = null, junoChorus = null, sharedNoise = null, fxShaper = null, fxCab = null, fxDriveTrim = null, fxRevMaster = null, masterComp = null, compMakeup = null, masterLim = null, masterGain = null;
function makeOverloadCurve(pct){
  // Longueur impaire (513) : l'indice central 256 correspond exactement à x = 0 -> zéro offset DC !
  const n = 513, curve = new Float32Array(n), k = 1 + (pct/100)*5.5, norm = Math.tanh(k);
  for(let i=0;i<n;i++){ const x=(i*2)/(n-1)-1; curve[i]=Math.tanh(x*k)/norm; }
  curve[(n-1)>>1] = 0;
  return curve;
}
function makeAsymOverloadCurve(pct){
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

    // Bus Drive partagé (+ filtre coupe-DC 22 Hz anti-plop pour enceinte JBL)
    const driveIn = ctx.createGain();
    fxShaper = ctx.createWaveShaper(); fxShaper.oversample = 'none';
    const dcBlock = ctx.createBiquadFilter(); dcBlock.type = 'highpass'; dcBlock.frequency.value = 22;
    fxCab = ctx.createBiquadFilter(); fxCab.type = 'lowpass'; fxCab.frequency.value = 4800;
    fxDriveTrim = ctx.createGain(); fxDriveTrim.gain.value = 0.7;
    driveIn.connect(fxShaper); fxShaper.connect(dcBlock); dcBlock.connect(fxCab); fxCab.connect(fxDriveTrim); fxDriveTrim.connect(masterComp);

    // Bus Réverbe / Écho 70s partagé (+ limiteur soft tanh + coupe-DC 30 Hz anti-ronflette)
    const revIn = ctx.createGain();
    const revHp = ctx.createBiquadFilter(); revHp.type = 'highpass'; revHp.frequency.value = 30;
    const revClip = ctx.createWaveShaper(); revClip.oversample = 'none';
    revClip.curve = makeOverloadCurve(18);
    const dly = ctx.createDelay(0.5); dly.delayTime.value = 0.16;
    const fb = ctx.createGain(); fb.gain.value = 0.38;
    fxRevMaster = ctx.createGain(); fxRevMaster.gain.value = 0.25;
    revIn.connect(revHp); revHp.connect(revClip); revClip.connect(dly); dly.connect(fb); fb.connect(revHp); dly.connect(fxRevMaster); fxRevMaster.connect(masterComp);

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
// VU-mètre de réduction de gain (GR) léger : actif uniquement quand l'onglet Mixer est affiché
let _scLedTimer = null;
setInterval(()=>{
  if(document.hidden) return;
  const mx = document.getElementById('mixer');
  if(!mx || !mx.classList.contains('active')) return;
  const fill = document.getElementById('grFill'), val = document.getElementById('grVal');
  if(!fill || !val) return;
  let red = 0;
  if(ctx && masterComp && st.webAudio && mixer.compOn){
    red = Math.max(0, -(masterComp.reduction || 0));
  }
  const pct = Math.min(100, (red / 18) * 100);
  fill.style.width = pct.toFixed(1) + '%';
  val.textContent = (red >= 0.05 ? ('-' + red.toFixed(1)) : '0.0') + ' dB';
}, 85);
function updateMasterFx(){ applyMixerAudio(); }
function toggleWebAudio(){
  st.webAudio = !st.webAudio;
  const b = document.getElementById('btnWebAudio');
  b.classList.toggle('on', st.webAudio);
  b.textContent = st.webAudio ? '🔊 Son navigateur : ON' : '🔇 Son navigateur : OFF';
  if(st.webAudio) ensureAudio();
  else { if(arpDrone) toggleArpDrone(); stopArpNow(true); stopNote(); stopAllJunoPoly(); silenceTb(); }
}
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
function playNote(idx){
  if(!st.webAudio) return;
  ensureAudio();
  const now = ctx.currentTime;
  const baseHz = noteFreq(idx);

  // Si déjà une note active dans le même moteur, glissando fluide (+ suivi clavier du filtre + Duophonie ARP !)
  if(voice && voice.engine === st.engine){
    const g = (st.engine === 'moog') ? (moog.glide / 1000) : (st.engine === 'odyssey' ? (arp.porta / 1000) : (st.engine === 'juno' ? (juno.porta / 1000) : 0.008));
    const tau = Math.max(0.004, g/3);
    voice.noteIdx = idx;
    voice.baseHz = baseHz;
    if(st.engine === 'juno') junoLastHz = baseHz;
    // Duophonie ARP Odyssey : si >=2 touches sur clavier AZERTY, VCO 1 = grave, VCO 2 = aiguë !
    const duoLoHz = (st.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.min(...heldKeys)) : baseHz;
    const duoHiHz = (st.engine==='odyssey' && arp.duo && heldKeys.length>=2) ? noteFreq(Math.max(...heldKeys)) : baseHz;
    voice.oscs.forEach(({n, osc, range, detune, kbTrack})=>{
      if(kbTrack === false) return;
      const hz = (st.engine==='odyssey' && n===2) ? duoHiHz : duoLoHz;
      const f = hz * Math.pow(2, range);
      osc.frequency.cancelScheduledValues(now);
      osc.frequency.setTargetAtTime(f, now, tau);
      osc.detune.setValueAtTime(detune, now);
    });
    if(st.engine === 'odyssey'){
      if(voice.ring1) smoothParam(voice.ring1.frequency, duoLoHz * Math.pow(2, arp.v1Rng), tau);
      if(voice.ring2) smoothParam(voice.ring2.frequency, duoHiHz * Math.pow(2, arp.v2Rng), tau);
      if(arp.shTrig === 'kybd' && voice.stepSH) voice.stepSH();
      if(voice.filters){
        const tc = safeCut(arp.cut * Math.pow(duoLoHz/220, arp.kybd/100));
        voice.baseCut = tc;
        // Single-trigger legato : ne coupe jamais une enveloppe filtre en cours !
        if(arp.kybd > 0 && now >= (voice.fEnvEnd || 0)){
          const fSus = (arp.vcfM2Src === 'adsr') ? safeCut(tc + (arp.vcfM2/100)*(arp.s/100)*7200) : safeCut(tc + (arp.vcfM2/100)*7200);
          voice.filters.forEach(fl=>smoothParam(fl.frequency, fSus, tau));
        }
      }
    }
    if(st.engine === 'juno' && voice.pwmDelay){
      const dcoFreq = baseHz * Math.pow(2, juno.range);
      const p = junoPwmCalc(dcoFreq);
      if(juno.pwmMode !== 'env' || now >= (voice.fEnvEnd || 0)){
        smoothParam(voice.pwmDelay.delayTime, (juno.pwmMode==='env') ? p.sus : p.base, tau);
      }
      if(voice.pwmMod) smoothParam(voice.pwmMod.gain, p.mod, tau);
    }
    if(st.engine === 'moog' && voice.filters){
      const tc = trackedCutoff(baseHz);
      voice.baseCut = tc;
      if(keyTrackAmount() > 0 && now >= (voice.fEnvEnd || 0)){
        const susCut = moogContourCut(tc, moog.contour, moog.fSustain/100);
        voice.filters.forEach(fl=>smoothParam(fl.frequency, susCut, tau));
      }
    } else if(st.engine === 'juno' && voice.filters){
      const tc = safeCut(juno.cutoff * Math.pow(baseHz/220, juno.kybd/100));
      voice.baseCut = tc;
      if(juno.kybd > 0 && now >= (voice.fEnvEnd || 0)){
        const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*tc*0.88);
        const susCut = safeCut(tc + envSpan*(juno.s/100));
        voice.filters.forEach(fl=>smoothParam(fl.frequency, susCut, tau));
      }
    }
    return;
  }
  if(voice) stopNote();

  // --- MOTEUR 1 : STYLOPHONE CLASSIQUE (1 OSC + Vibrato) ---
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

    osc.connect(tone); tone.connect(vca); vca.connect(mixBus.synth.input);

    osc.start(now);
    voice = { engine:'stylo', noteIdx:idx, baseHz, oscs:[{osc, range:0, detune:0, kbTrack:true}], lfo, lfoGain, extraStops:[], extraDisconnects:[tone], vca };
    return;
  }

  // --- MOTEUR 3 : ROLAND JUNO-106 (DCO PWM + Sub + HPF + VCF +/- + VCA ENV/GATE + Chorus + Portamento + Poly 1/2 & Unisson) ---
  if(st.engine === 'juno'){
    voice = createJunoVoice(idx, false);
    return;
  }

  // --- MOTEUR 4 : ARP ODYSSEY REV 3 (Mixer -> VCF Rev I/II/III -> HPF -> VCA, Ring Mod VCO1×VCO2, S/H + Lag, ADSR + AR, Duophonie) ---
  if(st.engine === 'odyssey'){
    const extraStops = [];
    const mixSum = ctx.createGain();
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

    // 2. HPF continu placé APRÈS le VCF (architecture authentique ARP Odyssey !)
    const hpf = ctx.createBiquadFilter(); hpf.type = 'highpass'; hpf.frequency.value = arp.hpf; hpf.Q.value = 0.7;
    const vca = ctx.createGain();
    vcfOut.connect(hpf); hpf.connect(vca); vca.connect(mixBus.synth.input);

    // 3. Enveloppe VCF (Mod 2 = ADSR ou AR)
    const cut = safeCut(arp.cut * Math.pow(duoLoHz/220, arp.kybd/100));
    const fPeak = safeCut(cut + (arp.vcfM2/100) * 7200);
    if(arp.vcfM2Src === 'adsr'){
      const fSus = safeCut(cut + (arp.vcfM2/100) * (arp.s/100) * 7200);
      filters.forEach(fl=>{
        fl.frequency.setValueAtTime(cut, now);
        fl.frequency.linearRampToValueAtTime(fPeak, now + arp.a/1000);
        fl.frequency.exponentialRampToValueAtTime(Math.max(55, fSus), now + (arp.a + arp.d)/1000);
      });
    } else {
      filters.forEach(fl=>{
        fl.frequency.setValueAtTime(cut, now);
        fl.frequency.linearRampToValueAtTime(fPeak, now + arp.arA/1000);
      });
    }

    // 4. VCA (Initial Gain Drone ou Enveloppe AR / ADSR)
    const baseGain = (arp.vcaGain / 100) * 0.30;
    if(arpDrone){
      vca.gain.setValueAtTime(Math.max(0.05, baseGain), now);
    } else if(arp.vcaEnv === 'ar'){
      vca.gain.setValueAtTime(Math.max(0.0001, baseGain), now);
      vca.gain.linearRampToValueAtTime(0.32, now + arp.arA/1000);
    } else {
      vca.gain.setValueAtTime(Math.max(0.0001, baseGain), now);
      vca.gain.linearRampToValueAtTime(0.32, now + arp.a/1000);
      vca.gain.linearRampToValueAtTime(Math.max(0.0001, baseGain, 0.32*(arp.s/100)), now + (arp.a+arp.d)/1000);
    }

    // 5. LFO & Sample-and-Hold (+ Lag Slew Limiter)
    const lfo = ctx.createOscillator(); lfo.type = 'sine'; lfo.frequency.value = arp.lfoRate; lfo.start(now);
    let shNode = null, shTimer = null, shPhase = 0;
    const stepSH = ()=>{
      if(!shNode || !ctx) return;
      shPhase = (shPhase + 0.37) % 1;
      const val = (arp.shSrc === 'noise') ? (Math.random()*2 - 1) : (shPhase*2 - 1);
      const tau = Math.max(0.003, (arp.lag / 1000) / 3);
      shNode.offset.setTargetAtTime(val, ctx.currentTime, tau);
    };
    if(ctx.createConstantSource){
      shNode = ctx.createConstantSource(); shNode.offset.value = 0; shNode.start(now); extraStops.push(shNode);
      stepSH();
      if(arp.shTrig === 'lfo'){
        shTimer = setInterval(stepSH, Math.max(40, Math.round(1000 / Math.max(0.4, arp.lfoRate))));
      }
    }

    // VCF Mod 1 (LFO ou S/H) en cents sur .detune (exponentiel V/Oct -> jamais négatif !)
    const m1Src = (arp.vcfM1Src === 'sh' && shNode) ? shNode : lfo;
    const vcfM1Gain = ctx.createGain();
    vcfM1Gain.gain.value = safeVcfModCents(arp.vcfM1, cut);
    m1Src.connect(vcfM1Gain); filters.forEach(fl=>vcfM1Gain.connect(fl.detune));

    // 6. VCO 1, VCO 2 (+ Sync Sweep) & Vrai Ring Modulator (VCO 1 × VCO 2)
    const sumMix = (arp.m1 + arp.m2 + arp.mAux) / 100;
    const norm = 0.68 / Math.max(0.85, Math.sqrt(sumMix));
    const oscs = [];

    const o1 = ctx.createOscillator(), g1 = ctx.createGain();
    setOscShape(o1, arp.v1Wav);
    o1.frequency.value = duoLoHz * Math.pow(2, arp.v1Rng);
    g1.gain.value = (arp.m1/100) * norm;
    const src1 = (arp.v1FmSrc === 'sh' && shNode) ? shNode : lfo;
    const v1FmGain = ctx.createGain();
    v1FmGain.gain.value = (arp.v1Fm/100) * (arp.v1FmSrc==='sh' ? 700 : 85);
    src1.connect(v1FmGain); v1FmGain.connect(o1.detune);
    o1.connect(g1); g1.connect(mixSum); o1.start(now);
    oscs.push({n:1, osc:o1, range:arp.v1Rng, detune:0, kbTrack:true});

    const o2 = ctx.createOscillator(), g2 = ctx.createGain();
    setOscShape(o2, arp.v2Wav);
    const det2 = arp.v2Coarse*100 + arp.v2Fine;
    o2.frequency.value = duoHiHz * Math.pow(2, arp.v2Rng);
    o2.detune.value = det2;
    g2.gain.value = (arp.m2/100) * norm;
    let v2FmGain = null;
    if(arp.v2FmSrc === 'adsr'){
      if(arp.v2Fm > 0){
        const sweep = (arp.v2Fm/100) * (arp.sync ? 2400 : 1200);
        o2.detune.setValueAtTime(det2, now);
        o2.detune.linearRampToValueAtTime(det2 + sweep, now + arp.a/1000);
        o2.detune.linearRampToValueAtTime(det2 + sweep*(arp.s/100), now + (arp.a + arp.d)/1000);
      }
    } else {
      const src2 = (arp.v2FmSrc === 'sh' && shNode) ? shNode : lfo;
      v2FmGain = ctx.createGain();
      v2FmGain.gain.value = (arp.v2Fm/100) * (arp.v2FmSrc==='sh' ? 900 : 95);
      src2.connect(v2FmGain); v2FmGain.connect(o2.detune);
    }
    if(arp.sync){
      // Saveur Hard Sync ARP : cross-modulation harmonique verrouillée par VCO 1 + saturateur sync
      const syncFm = ctx.createGain(); syncFm.gain.value = o1.frequency.value * 1.4;
      o1.connect(syncFm); syncFm.connect(o2.frequency);
      const syncShp = ctx.createWaveShaper(); syncShp.curve = makeOverloadCurve(55);
      o2.connect(syncShp); syncShp.connect(g2);
    } else {
      o2.connect(g2);
    }
    g2.connect(mixSum); o2.start(now);
    oscs.push({n:2, osc:o2, range:arp.v2Rng, detune:det2, kbTrack:true});

    // Auxiliaire : Vrai Ring Modulator (VCO 1 carré × VCO 2 carré) OU Noise (toujours câblé pour fader Aux live !)
    let ring1 = null, ring2 = null, auxGain = null;
    if(arp.auxSrc === 'ring'){
      ring1 = ctx.createOscillator(); ring1.type='square'; ring1.frequency.value = o1.frequency.value;
      ring2 = ctx.createOscillator(); ring2.type='square'; ring2.frequency.value = o2.frequency.value; ring2.detune.value = det2;
      const rmMult = ctx.createGain(); rmMult.gain.value = 0; // Gain modulé par ring2 => produit exact VCO1 * VCO2 !
      auxGain = ctx.createGain(); auxGain.gain.value = (arp.mAux/100) * norm * 0.85;
      ring1.connect(rmMult); ring2.connect(rmMult.gain);
      rmMult.connect(auxGain); auxGain.connect(mixSum);
      ring1.start(now); ring2.start(now); extraStops.push(ring1, ring2);
    } else {
      const nSrc = ctx.createBufferSource(); nSrc.buffer = (arp.auxSrc==='pink') ? pinkBuf : noiseBuf; nSrc.loop = true;
      auxGain = ctx.createGain(); auxGain.gain.value = (arp.mAux/100) * 0.55 * norm;
      nSrc.connect(auxGain); auxGain.connect(mixSum); nSrc.start(now); extraStops.push(nSrc);
    }

    voice = { engine:'odyssey', noteIdx:idx, baseHz:duoLoHz, fEnvEnd:now+((arp.vcfM2Src==='adsr'?(arp.a+arp.d):arp.arA)/1000), oscs, g1, g2, auxGain, v1FmGain, v2FmGain, vcfM1Gain, ring1, ring2, filters, hpf, baseCut:cut, lfo, shTimer, stepSH, extraStops, vca };
    return;
  }

  // --- MOTEUR 2 : MINIMOOG / BEHRINGER MODEL D (Bus Mod normalisé + Vraie boucle Feedback Ext In/Overload pré-filtre + Ladder 24dB chaleureux) ---
  const mixSum = ctx.createGain();
  const ovlPreGain = ctx.createGain(); ovlPreGain.gain.value = 1.0 + Math.pow(moog.overload/100, 1.35)*2.1;
  const ovlShaper = ctx.createWaveShaper(); ovlShaper.oversample='none';
  ovlShaper.curve = makeAsymOverloadCurve(moog.overload);
  const ovlTrim = ctx.createGain(); ovlTrim.gain.value = 1.0 - (moog.overload/100)*0.40;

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

  // Étage de chaleur analogique post-ladder (adoucit légèrement le haut-médium 2.8 kHz+ comme un vrai étage à transistors Moog)
  const warmShelf = ctx.createBiquadFilter(); warmShelf.type = 'highshelf';
  warmShelf.frequency.value = 2800; warmShelf.gain.value = -3.8;

  // Boucle de feedback authentique Behringer Model D : sortie post-filtre -> EXT IN avec passe-bas chaud 1.4 kHz (évite le côté métallique/peigne du délai 2 ms !)
  const fbDly = ctx.createDelay(0.02); fbDly.delayTime.value = 0.002;
  const fbHp  = ctx.createBiquadFilter(); fbHp.type = 'highpass'; fbHp.frequency.value = 35;
  const fbLp  = ctx.createBiquadFilter(); fbLp.type = 'lowpass';  fbLp.frequency.value = 1400;
  const fbClip = ctx.createWaveShaper(); fbClip.oversample = 'none'; fbClip.curve = makeOverloadCurve(28);
  const fbGain = ctx.createGain(); fbGain.gain.value = Math.pow(Math.max(0, (moog.overload - 15)/85), 1.5) * 0.58;

  const vca = ctx.createGain();
  vca.gain.setValueAtTime(0.0001, now);
  vca.gain.linearRampToValueAtTime(0.27, now + moog.attack/1000);
  vca.gain.linearRampToValueAtTime(Math.max(0.0001, 0.27*(moog.sustain/100)), now + (moog.attack+moog.decay)/1000);

  mixSum.connect(ovlPreGain); ovlPreGain.connect(ovlShaper); ovlShaper.connect(ovlTrim);
  ovlTrim.connect(f1); f1.connect(f2); f2.connect(warmShelf); warmShelf.connect(vca); vca.connect(mixBus.synth.input);
  f2.connect(fbDly); fbDly.connect(fbHp); fbHp.connect(fbLp); fbLp.connect(fbClip); fbClip.connect(fbGain); fbGain.connect(mixSum);
  const extraDisconnects = [warmShelf, fbDly, fbHp, fbLp, fbClip, fbGain];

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
    const refHz = kbTrk ? baseHz : 220;
    o.frequency.value = refHz * Math.pow(2, rng);
    o.detune.value = det;
    if(kbTrk) pitchModGain.connect(o.detune);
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

  voice = { engine:'moog', noteIdx:idx, baseHz, fEnvEnd:now+(moog.fAttack+moog.fDecay)/1000, oscs, oscGains, noiseGain, filters:[f1,f2], baseCut:cut, lfo, modAGain, modBGain, pitchModGain, filtModGain, ovlPreGain, ovlShaper, ovlTrim, fbGain, extraStops, extraDisconnects, vca };
}
function createJunoVoice(idx, isPolyChord){
  ensureAudio();
  const now = ctx.currentTime;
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
  const envSpan = (juno.envPol > 0) ? ((juno.envMod/100)*6800) : -((juno.envMod/100)*cut*0.88);
  const peak = safeCut(cut + envSpan);
  const fSus = safeCut(cut + envSpan*(juno.s/100));
  [f1,f2].forEach(f=>{
    f.frequency.setValueAtTime(cut, now);
    f.frequency.linearRampToValueAtTime(peak, now + juno.a/1000);
    f.frequency.exponentialRampToValueAtTime(Math.max(55, fSus), now + (juno.a + juno.d)/1000);
  });

  // 3. VCA (Mode ENV = ADSR partagé, Mode GATE = orgue instantané ; volume adapté si accord polyphonique)
  const polyAmp = isPolyChord ? 0.21 : 0.32;
  const vca = ctx.createGain();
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

  // 4. LFO avec Delay Time
  const lfo = ctx.createOscillator(), lfoEnv = ctx.createGain(), lfoPitch = ctx.createGain();
  lfo.frequency.value = juno.lfoRate;
  if(juno.lfoDelay > 10){
    lfoEnv.gain.setValueAtTime(0.0001, now);
    lfoEnv.gain.linearRampToValueAtTime(1.0, now + juno.lfoDelay/1000);
  } else {
    lfoEnv.gain.setValueAtTime(1.0, now);
  }
  lfoPitch.gain.value = (juno.lfoDepth/100) * 45;
  lfo.connect(lfoEnv); lfoEnv.connect(lfoPitch);
  const vcfLfoGain = ctx.createGain();
  vcfLfoGain.gain.value = safeVcfModCents(juno.vcfLfo, cut);
  lfoEnv.connect(vcfLfoGain); vcfLfoGain.connect(f1.detune); vcfLfoGain.connect(f2.detune);
  lfo.start(now);

  // 5. DCO cumulable (+ empilement 3 couches désaccordées ±12 ct en mode UNISON !)
  const oscs = [];
  const dcoFreq = baseHz * Math.pow(2, juno.range);
  const startDcoFreq = startBaseHz * Math.pow(2, juno.range);
  const activeCnt = (juno.saw?1:0) + (juno.sqr?1:0) + (juno.sub>0?0.75:0) + (juno.noise>0?0.3:0);
  const norm = 0.60 / Math.max(0.8, Math.sqrt(activeCnt));
  const unisonScale = isUnison ? 0.64 : 1.0;

  const setFreqWithPorta = (osc, mult) => {
    osc.frequency.setValueAtTime(startDcoFreq * mult, now);
    if(usePorta) osc.frequency.setTargetAtTime(dcoFreq * mult, now, portaTau);
  };

  const sawGain = ctx.createGain(); sawGain.gain.value = juno.saw ? norm * unisonScale : 0;
  sawGain.connect(hpf);
  const uniDetunes = isUnison ? [-12, 0, 12] : [0];
  uniDetunes.forEach(det => {
    const o = ctx.createOscillator();
    o.type = 'sawtooth'; o.detune.value = det;
    setFreqWithPorta(o, 1);
    lfoPitch.connect(o.detune); o.connect(sawGain); o.start(now);
    oscs.push({n:1, osc:o, range:juno.range, detune:det, kbTrack:true});
  });

  // Vrai PWM continu (LFO / MAN / ENV façon Juno-6) : sawA (+) + sawB inversée (-) retardée de duty / dcoFreq
  const oA=ctx.createOscillator(), oB=ctx.createOscillator();
  oA.type='sawtooth'; oB.type='sawtooth';
  setFreqWithPorta(oA, 1); setFreqWithPorta(oB, 1);
  const inv=ctx.createGain(); inv.gain.value=-1;
  const pwmDelay = ctx.createDelay(0.05);
  const pCfg = junoPwmCalc(dcoFreq);
  const pwmMod = ctx.createGain();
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
  const pulseGain=ctx.createGain(); pulseGain.gain.value = juno.sqr ? norm * 0.95 * unisonScale : 0;
  lfoPitch.connect(oA.detune); lfoPitch.connect(oB.detune);
  oA.connect(pulseDc); oB.connect(inv); inv.connect(pwmDelay); pwmDelay.connect(pulseDc);
  pulseDc.connect(pulseGain); pulseGain.connect(hpf);
  oA.start(now); oB.start(now);
  oscs.push({n:2, osc:oA, range:juno.range, detune:0, kbTrack:true});
  oscs.push({n:22, osc:oB, range:juno.range, detune:0, kbTrack:true});

  const oSub=ctx.createOscillator(), subGain=ctx.createGain();
  oSub.type='square'; setFreqWithPorta(oSub, 0.5);
  subGain.gain.value=(juno.sub/100)*norm*0.78*unisonScale;
  lfoPitch.connect(oSub.detune);
  oSub.connect(subGain); subGain.connect(hpf); oSub.start(now);
  oscs.push({n:3, osc:oSub, range:juno.range-1, detune:0, kbTrack:true});

  const noiseGain=ctx.createGain(); noiseGain.gain.value=(juno.noise/100)*0.35*norm*unisonScale;
  sharedNoise.connect(noiseGain); noiseGain.connect(hpf);

  return { engine:'juno', noteIdx:idx, baseHz, polyAmp, unisonScale, fEnvEnd:now+(juno.a+juno.d)/1000, oscs, hpf, pwmDelay, pwmMod, sawGain, pulseGain, subGain, noiseGain, filters:[f1,f2], baseCut:cut, lfo, lfoPitch, vcfLfoGain, extraStops, extraDisconnects:[pwmDelay, hpf, f1, f2, noiseGain], onKill:()=>{ try{sharedNoise.disconnect(noiseGain);}catch(e){} }, vca };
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
  if(v.onKill) try{v.onKill();}catch(e){}
  try{v.vca.disconnect();}catch(e){}
  entry.v = null;
}
function releaseVoiceObj(v){
  if(!v || !ctx) return;
  const now = ctx.currentTime;
  const rel = (v.engine === 'stylo') ? 0.045
    : (v.engine === 'juno') ? (juno.vcaMode==='gate' ? 0.025 : Math.max(0.035, juno.r/1000))
    : (v.engine === 'odyssey') ? Math.max(0.035, (arp.vcaEnv==='ar' ? arp.arR : arp.r)/1000)
    : (moog.lDecayOn ? Math.max(0.04, moog.decay/1000) : 0.035);
  if(v.shTimer) clearInterval(v.shTimer);
  if(v.filters){
    if(v.engine === 'moog'){
      const fRel = moog.fDecayOn ? Math.max(0.04, moog.fDecay/1000) : 0.025;
      v.filters.forEach(fl=>{ fl.frequency.cancelScheduledValues(now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
    } else if(v.engine === 'juno'){
      const fRel = Math.max(0.035, juno.r/1000);
      v.filters.forEach(fl=>{ fl.frequency.cancelScheduledValues(now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
      if(juno.pwmMode === 'env' && v.pwmDelay){
        const dcoFreq = Math.max(25, v.baseHz * Math.pow(2, juno.range));
        v.pwmDelay.delayTime.cancelScheduledValues(now);
        v.pwmDelay.delayTime.setTargetAtTime(Math.min(0.045, 0.50 / dcoFreq), now, fRel / 3);
      }
    } else if(v.engine === 'odyssey'){
      const fRel = Math.max(0.035, (arp.vcfM2Src==='adsr' ? arp.r : arp.arR)/1000);
      v.filters.forEach(fl=>{ fl.frequency.cancelScheduledValues(now); fl.frequency.setTargetAtTime(Math.max(55, v.baseCut), now, fRel / 3); });
    }
  }
  const tau = Math.max(0.012, rel / 4);
  v.vca.gain.cancelScheduledValues(now);
  v.vca.gain.setTargetAtTime(0.0, now, tau);
  const stopAt = now + tau * 6 + 0.03;
  v.oscs.forEach(x=>{try{x.osc.stop(stopAt);}catch(e){}});
  try{v.lfo.stop(stopAt);}catch(e){}
  if(v.extraStops) v.extraStops.forEach(n=>{try{n.stop(stopAt);}catch(e){}});
  while(dyingVoices.length >= 2){
    killVoiceNow(dyingVoices.shift());
  }
  const entry = {v, timer:null};
  entry.timer = setTimeout(()=>{
    const idx = dyingVoices.indexOf(entry);
    if(idx !== -1) dyingVoices.splice(idx, 1);
    killVoiceNow(entry);
  }, Math.ceil((stopAt - now)*1000) + 80);
  dyingVoices.push(entry);
}
function stopNote(){
  if(!voice || !ctx) return;
  const v = voice; voice = null;
  releaseVoiceObj(v);
}

// --- TR-808 & TR-909 RHYTHM COMPOSER (10 instruments + Accents par pas LED blanche + Shuffle) ---
let trModel = '808', trSel = 0, trShuffle = 0, trAccent = 65;
// Valeurs de pat[] : 0 = OFF, 1 = ON (LED rouge), 2 = ACCENT (LED blanche)
const TR_TRACKS = [
  {id:"BD", n808:"BassDrum", n909:"BassDrum", level:90, tone:50, decay:55, pat:[2,0,0,0, 0,0,1,0, 2,0,0,0, 0,0,0,0]},
  {id:"SD", n808:"Snare",    n909:"Snare",    level:85, tone:55, decay:45, pat:[0,0,0,0, 2,0,0,0, 0,0,0,0, 2,0,0,0]},
  {id:"LT", n808:"LowTom",   n909:"LowTom",   level:75, tone:35, decay:45, pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1]},
  {id:"MT", n808:"MidTom",   n909:"MidTom",   level:75, tone:55, decay:42, pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0]},
  {id:"HT", n808:"HiTom",    n909:"HiTom",    level:75, tone:75, decay:38, pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,1,0,0]},
  {id:"CP", n808:"HandClap", n909:"Clap",     level:80, tone:60, decay:40, pat:[0,0,0,0, 1,0,0,0, 0,0,0,0, 2,0,0,0]},
  {id:"CB", n808:"Cowbell",  n909:"RimShot",  level:70, tone:55, decay:35, pat:[0,0,1,0, 0,0,0,0, 0,0,1,0, 0,1,0,0]},
  {id:"CY", n808:"Cymbal",   n909:"Crash",    level:65, tone:60, decay:65, pat:[1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0]},
  {id:"OH", n808:"OpenHH",   n909:"OpenHH",   level:65, tone:65, decay:55, pat:[0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0]},
  {id:"CH", n808:"ClsdHH",   n909:"ClsdHH",   level:75, tone:70, decay:25, pat:[2,0,1,0, 2,0,1,0, 2,0,1,0, 2,0,0,1]}
];
const TR_PRESETS = {
  electro: {m:'808',bpm:124,shuf:0,  p:[
    [2,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,1], [0,0,2,0,0,0,0,1,0,0,2,0,0,0,0,0],
    [1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [2,1,1,0,2,0,1,1,2,0,1,0,2,1,0,1]
  ]},
  hiphop:  {m:'808',bpm:92, shuf:28, p:[
    [2,0,0,0,0,0,0,1,0,0,2,0,0,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0], [2,0,1,0,2,0,0,0,2,0,1,0,2,0,0,1]
  ]},
  house:   {m:'909',bpm:124,shuf:18, p:[
    [2,0,0,0,2,0,0,0,2,0,0,0,2,0,0,0], [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,1,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0],
    [1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,2,0,0,0,2,0,0,0,2,0,0,0,2,0], [1,0,0,0,1,0,0,1,1,0,0,0,1,0,0,1]
  ]},
  techno:  {m:'909',bpm:136,shuf:0,  p:[
    [2,0,0,0,2,0,0,0,2,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,1,0,0,1,0,0,0,0,1,0,0,1,0], [0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1], [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],
    [0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0], [0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2],
    [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], [0,0,2,0,0,0,2,0,0,0,2,0,0,0,2,0], [1,1,0,1,1,1,0,1,1,1,0,1,1,1,0,1]
  ]},
  clear:   {m:null, bpm:null,shuf:null,p:Array.from({length:10},()=>Array(16).fill(0))}
};

function setTrModel(m){
  trModel = m;
  const box = document.getElementById('trBox');
  box.className = 'tr-box ' + (m==='808' ? 'm808' : 'm909');
  document.getElementById('trBrand').innerHTML = (m==='808')
    ? 'Rhythm Composer <small>TR-808</small>'
    : 'TR-909 <small>RHYTHM COMPOSER</small>';
  document.getElementById('btnM808').className = (m==='808' ? 'on808' : '');
  document.getElementById('btnM909').className = (m==='909' ? 'on909' : '');
  renderTrUI();
  api('trModel='+m);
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
  scheduleAutoSaveBank();
}
function setShuffle(v){ trShuffle=v; document.getElementById('vShuf').textContent=v+'%'; api('trShuffle='+v); }
function setTrAccent(v){ trAccent=v; document.getElementById('vTrAcc').textContent=v+'%'; api('trAccent='+v); }

function renderTrUI(){
  // 1. Tranches d'instruments
  const iBox = document.getElementById('trInsts'); iBox.innerHTML='';
  TR_TRACKS.forEach((tr,ti)=>{
    const b = document.createElement('button');
    b.className = 'inst-btn' + (ti===trSel ? ' sel' : '');
    const nm = (trModel==='808') ? tr.n808 : tr.n909;
    b.innerHTML = `<span class="inst-led" id="iled_${ti}"></span><span>${tr.id}</span><small style="font-size:.58rem;opacity:.8">${nm}</small>`;
    b.onclick = ()=>{ trSel=ti; renderTrUI(); trigDrum(tr); };
    iBox.appendChild(b);
  });
  // 2. Réglages de l'instrument sélectionné
  const cur = TR_TRACKS[trSel];
  const pBox = document.getElementById('trParams');
  const lbl2 = (cur.id==='BD'&&trModel==='909') ? 'Tune/Atk' : (cur.id==='SD' ? 'Tone' : 'Tune');
  const lbl3 = (cur.id==='SD') ? 'Snappy' : 'Decay';
  pBox.innerHTML = `
    <div class="tr-ctl"><label><span>${cur.id} · Level</span><span id="tp_lv">${cur.level}%</span></label><input type="range" min="0" max="100" value="${cur.level}" oninput="TR_TRACKS[${trSel}].level=+this.value;document.getElementById('tp_lv').textContent=this.value+'%'"></div>
    <div class="tr-ctl"><label><span>${cur.id} · ${lbl2}</span><span id="tp_tn">${cur.tone}%</span></label><input type="range" min="0" max="100" value="${cur.tone}" oninput="TR_TRACKS[${trSel}].tone=+this.value;document.getElementById('tp_tn').textContent=this.value+'%'"></div>
    <div class="tr-ctl"><label><span>${cur.id} · ${lbl3}</span><span id="tp_dc">${cur.decay}%</span></label><input type="range" min="0" max="100" value="${cur.decay}" oninput="TR_TRACKS[${trSel}].decay=+this.value;document.getElementById('tp_dc').textContent=this.value+'%'"></div>
    <div class="tr-ctl"><label><span>Pré-écoute</span><span>${trModel}</span></label><button class="btn on" style="width:100%" onclick="trigDrum(TR_TRACKS[${trSel}])">🥁 Test ${cur.id}</button></div>
  `;
  // 3. Les 16 gros pads TR-808/909 (3 états : 0=OFF -> 1=ON LED rouge -> 2=ACCENT LED blanche)
  const pads = document.getElementById('trPads'); pads.innerHTML='';
  for(let s=0;s<16;s++){
    const d = document.createElement('div');
    const grp = 'g'+(Math.floor(s/4)+1);
    const stVal = cur.pat[s] || 0;
    d.className = `tpad ${grp}` + (stVal===1 ? ' on' : (stVal===2 ? ' acc' : ''));
    d.id = `tpad_${s}`;
    d.innerHTML = `<span class="pled"></span><span class="num">${s+1}</span>`;
    d.onclick = ()=>{
      cur.pat[s] = ((cur.pat[s] || 0) + 1) % 3;
      const v = cur.pat[s];
      d.classList.toggle('on', v===1);
      d.classList.toggle('acc', v===2);
      const md = document.getElementById(`md_${trSel}_${s}`);
      if(md){ md.classList.toggle('on', v===1); md.classList.toggle('acc', v===2); }
      scheduleAutoSaveBank();
    };
    pads.appendChild(d);
  }
  // 4. Mini vue globale 10×16
  const mini = document.getElementById('trMini'); mini.innerHTML='';
  TR_TRACKS.forEach((tr,ti)=>{
    const r = document.createElement('div'); r.className='tr-mini-row';
    const lb = document.createElement('div'); lb.className='tr-mini-lbl'; lb.textContent=tr.id;
    lb.onclick=()=>{ trSel=ti; renderTrUI(); };
    r.appendChild(lb);
    for(let s=0;s<16;s++){
      const c = document.createElement('div');
      const v = tr.pat[s] || 0;
      c.className = 'tr-mini-dot' + (v===1 ? ' on' : (v===2 ? ' acc' : ''));
      c.id = `md_${ti}_${s}`;
      c.onclick = ()=>{
        tr.pat[s] = ((tr.pat[s] || 0) + 1) % 3;
        const nv = tr.pat[s];
        c.classList.toggle('on', nv===1); c.classList.toggle('acc', nv===2);
        if(ti===trSel){
          const tp=document.getElementById(`tpad_${s}`);
          if(tp){ tp.classList.toggle('on',nv===1); tp.classList.toggle('acc',nv===2); }
        }
        scheduleAutoSaveBank();
      };
      r.appendChild(c);
    }
    mini.appendChild(r);
  });
}
renderTrUI();

let trTimer=null, trStep=0;
function freeOnEnd(src, outNode){
  src.onended = ()=>{ try{ outNode.disconnect(); }catch(e){} try{ src.disconnect(); }catch(e){} };
}
function trigDrum(tr, when, isAcc){
  if(!st.webAudio) return;
  ensureAudio();
  const now = (when !== undefined) ? when : ctx.currentTime;
  const out = mixBus.tr.input;
  const accMult = isAcc ? (1.0 + (trAccent / 100) * 0.72) : 0.85;
  const vol = (tr.level/100) * 1.25 * accMult;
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
        sg.setTargetAtTime(floor, now, 0.004);
        sg.setTargetAtTime(1.0, now + 0.028, relSec / 3);
      }
      if(mixer.scTb && mixBus.tb && mixBus.tb.duck){
        const tg = mixBus.tb.duck.gain;
        tg.cancelScheduledValues(now);
        tg.setTargetAtTime(floor, now, 0.004);
        tg.setTargetAtTime(1.0, now + 0.028, relSec / 3);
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
    const fStart = is909 ? (170 + t*110) : (125 + t*65);
    const fEnd   = is909 ? (46 + t*16)   : (38 + t*18);
    const dur    = is909 ? (0.16 + d*0.32) : (0.25 + d*0.65);
    o.frequency.setValueAtTime(fStart, now);
    o.frequency.exponentialRampToValueAtTime(fEnd, now + (is909 ? 0.055 : 0.095));
    g.gain.setValueAtTime(vol * 0.95, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + dur);
    o.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now + dur + 0.02);
    if(is909){
      const n = ctx.createBufferSource(); n.buffer = noiseBuf;
      const bp = ctx.createBiquadFilter(); bp.type='bandpass'; bp.frequency.value=2200;
      const ng = ctx.createGain(); ng.gain.setValueAtTime(vol*0.50, now); ng.gain.exponentialRampToValueAtTime(0.001, now+0.018);
      n.connect(bp); bp.connect(ng); ng.connect(out); freeOnEnd(n, ng); n.start(now); n.stop(now+0.025);
    }
  } else if(tr.id === "SD"){
    const o = ctx.createOscillator(), og = ctx.createGain();
    o.type = 'triangle';
    o.frequency.setValueAtTime((is909?210:180) + t*90, now);
    o.frequency.exponentialRampToValueAtTime((is909?135:115), now+0.07);
    og.gain.setValueAtTime(vol*0.65, now); og.gain.exponentialRampToValueAtTime(0.001, now+0.13);
    o.connect(og); og.connect(out); freeOnEnd(o, og); o.start(now); o.stop(now+0.14);

    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = is909 ? 1600 : 1000;
    const ng = ctx.createGain();
    const sDur = 0.09 + d*0.20;
    ng.gain.setValueAtTime(vol*(0.35 + d*0.65), now); ng.gain.exponentialRampToValueAtTime(0.001, now+sDur);
    n.connect(hp); hp.connect(ng); ng.connect(out); freeOnEnd(n, ng); n.start(now); n.stop(now+sDur+0.01);
  } else if(tr.id === "LT" || tr.id === "MT" || tr.id === "HT"){
    const o = ctx.createOscillator(), g = ctx.createGain();
    const base = (tr.id==="LT") ? (is909?115:95) : (tr.id==="MT" ? (is909?165:145) : (is909?235:210));
    const f0 = base + t * 80;
    const dur = 0.14 + d * 0.30;
    o.frequency.setValueAtTime(f0, now); o.frequency.exponentialRampToValueAtTime(f0*0.56, now+dur);
    g.gain.setValueAtTime(vol*0.78, now); g.gain.exponentialRampToValueAtTime(0.001, now+dur);
    o.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now+dur+0.02);
  } else if(tr.id === "CP"){
    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    const bp = ctx.createBiquadFilter(); bp.type='bandpass'; bp.frequency.value = is909 ? 1500 : 1150; bp.Q.value = 1.6;
    const g = ctx.createGain();
    const dur = 0.12 + d*0.22;
    g.gain.setValueAtTime(0.001, now);
    [0, 0.012, 0.024].forEach(off=>{ g.gain.setValueAtTime(vol*0.72, now+off); g.gain.exponentialRampToValueAtTime(0.12*vol, now+off+0.01); });
    g.gain.setValueAtTime(vol*0.78, now+0.032);
    g.gain.exponentialRampToValueAtTime(0.001, now+0.032+dur);
    n.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now+0.05+dur);
  } else if(tr.id === "CB"){
    if(!is909){
      const o1=ctx.createOscillator(), o2=ctx.createOscillator(), bp=ctx.createBiquadFilter(), g=ctx.createGain();
      o1.type='square'; o2.type='square';
      const mult = 0.85 + t*0.3;
      o1.frequency.value = 540*mult; o2.frequency.value = 800*mult;
      bp.type='bandpass'; bp.frequency.value=900; bp.Q.value=2.5;
      const dur = 0.14 + d*0.35;
      g.gain.setValueAtTime(vol*0.55, now); g.gain.exponentialRampToValueAtTime(0.001, now+dur);
      o1.connect(bp); o2.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(o1, g);
      o1.start(now); o2.start(now); o1.stop(now+dur+0.02); o2.stop(now+dur+0.02);
    } else {
      const o=ctx.createOscillator(), bp=ctx.createBiquadFilter(), g=ctx.createGain();
      o.type='triangle'; o.frequency.setValueAtTime(480+t*220, now); o.frequency.exponentialRampToValueAtTime(220, now+0.025);
      bp.type='bandpass'; bp.frequency.value=1650; bp.Q.value=2.0;
      g.gain.setValueAtTime(vol*0.90, now); g.gain.exponentialRampToValueAtTime(0.001, now+0.045);
      o.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(o, g); o.start(now); o.stop(now+0.05);
    }
  } else if(tr.id === "CY"){
    // Cymbale 808 / Crash 909 : bruit filtré passe-haut + résonance métallique
    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = (is909 ? 4600 : 5400) + t*1800;
    const bp = ctx.createBiquadFilter(); bp.type='peaking'; bp.frequency.value = 7200; bp.gain.value = 6;
    const g = ctx.createGain();
    const dur = 0.45 + d * 1.15;
    g.gain.setValueAtTime(vol * 0.42, now);
    g.gain.exponentialRampToValueAtTime(0.001, now + dur);
    n.connect(hp); hp.connect(bp); bp.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now + dur + 0.02);
  } else if(tr.id === "OH" || tr.id === "CH"){
    const n = ctx.createBufferSource(); n.buffer = noiseBuf;
    const hp = ctx.createBiquadFilter(); hp.type='highpass'; hp.frequency.value = (is909 ? 8200 : 6800) + t*1800;
    const g = ctx.createGain();
    const dur = (tr.id==="OH") ? (0.18 + d*0.42) : (0.025 + d*0.055);
    g.gain.setValueAtTime(vol*(is909?0.48:0.42), now); g.gain.exponentialRampToValueAtTime(0.001, now+dur);
    n.connect(hp); hp.connect(g); g.connect(out); freeOnEnd(n, g); n.start(now); n.stop(now+dur+0.01);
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

function syncTbKnobs(){
  setTbWave(tb.wave);
  [['rTbTun','tune','vTbTun',' st'],['rTbCut','cutoff','vTbCut',' Hz'],
   ['rTbRes','reso','vTbRes','%'],['rTbEnv','envMod','vTbEnv','%'],
   ['rTbDec','decay','vTbDec',' ms'],['rTbAcc','accent','vTbAcc','%']].forEach(([id,k,lb,sf])=>{
    document.getElementById(id).value=tb[k]; document.getElementById(lb).textContent=tb[k]+sf;
  });
}
function setTbWave(w){
  tb.wave = w;
  document.getElementById('vTbWav').textContent = (w==='sawtooth'?'SAW':'SQR');
  document.getElementById('tbw_saw').classList.toggle('on', w==='sawtooth');
  document.getElementById('tbw_sqr').classList.toggle('on', w==='square');
  if(tbVoice && tbVoice.osc) tbVoice.osc.type = w;
  api('tbWave='+w);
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
}
function loadTbPreset(name, btn){
  const p = TB_PRESETS[name];
  tbSteps = p.st.map(x=>Object.assign({},x));
  tb.wave=p.w; tb.cutoff=p.cut; tb.reso=p.res; tb.envMod=p.env; tb.decay=p.dec; tb.accent=p.acc;
  if(p.drv){ mixer.tb.drive = true; mixer.driveMode = 'disto'; mixer.drive = p.drv; syncMixerUI(); applyMixerAudio(); }
  if(p.bpm){ document.getElementById('rBpm').value=p.bpm; setBpm(p.bpm); }
  syncTbKnobs();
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
  scheduleAutoSaveBank();
}
function clearTb(btn){
  tbSteps = Array.from({length:16}, ()=>({n:0, o:0, a:0, s:0}));
  document.querySelectorAll('#tb303 .preset-btn').forEach(b=>b.classList.remove('on'));
  if(btn) btn.classList.add('on');
  silenceTb();
  renderTbSeq();
  scheduleAutoSaveBank();
}
function renderTbSeq(){
  const box = document.getElementById('tbSeq'); box.innerHTML='';
  tbSteps.forEach((s,i)=>{
    const d = document.createElement('div');
    d.className = 'tb-step' + (s.n===0 ? ' rest' : '');
    d.id = `tb_st_${i}`;
    const octCls = s.o>0 ? 'up' : (s.o<0 ? 'dn' : '');
    const octTxt = s.o>0 ? '+1' : (s.o<0 ? '-1' : '0');
    d.innerHTML = `
      <span class="tb-snum">${i+1}</span>
      <select class="tb-note" onchange="tbSteps[${i}].n=+this.value;document.getElementById('tb_st_${i}').classList.toggle('rest',this.value==0);scheduleAutoSaveBank()">
        ${TB_NOTES.map((nm,ni)=>`<option value="${ni}" ${ni===s.n?'selected':''}>${nm}</option>`).join('')}
      </select>
      <div class="tb-flags">
        <button class="tb-flg acc ${s.a?'on':''}" onclick="tbSteps[${i}].a^=1;renderTbSeq();scheduleAutoSaveBank()" title="Accent">A</button>
        <button class="tb-flg sld ${s.s?'on':''}" onclick="tbSteps[${i}].s^=1;renderTbSeq();scheduleAutoSaveBank()" title="Slide">S</button>
        <button class="tb-flg oct ${octCls}" onclick="tbSteps[${i}].o=(tbSteps[${i}].o+2)%3-1;renderTbSeq();scheduleAutoSaveBank()" title="Octave">${octTxt}</button>
      </div>`;
    box.appendChild(d);
  });
}
renderTbSeq();

// Moteur WebAudio TB-303 persistant -> routé vers la tranche TB-303 du Mixer
let tbVoice = null;
function ensureTbVoice(){
  if(!st.webAudio) return null;
  ensureAudio();
  if(!tbVoice){
    const osc = ctx.createOscillator(); osc.type = tb.wave; osc.frequency.value = 65.41;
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
    return;
  }
  // C2 = 65.41 Hz (base 303), décalé par octave + tuning + Key Transpose live
  const trOff = tbTransposeOn ? tbTransposeSt : 0;
  const midi = 36 + (stepObj.n - 1) + stepObj.o * 12 + tb.tune + trOff;
  const freq = 440 * Math.pow(2, (midi - 69) / 12);
  v.osc.type = tb.wave;
  v.osc.frequency.cancelScheduledValues(now);
  if(v.prevSlide){
    v.osc.frequency.setTargetAtTime(freq, now, 0.022); // Vrai slide 303 (~60 ms)
  } else {
    v.osc.frequency.setValueAtTime(freq, now);
  }

  const accBoost = stepObj.a ? (tb.accent / 100) : 0;
  const Q = 1.0 + (tb.reso / 100) * (13 + accBoost * 5);
  v.f1.Q.setValueAtTime(Q * 0.65, now); v.f2.Q.setValueAtTime(Q * 0.65, now);

  const baseCut = tb.cutoff;
  const envPeak = Math.min(14000, baseCut + (tb.envMod/100) * (4200 + accBoost * 4800));
  const decSec  = (tb.decay / 1000) * (stepObj.a ? 0.65 : 1.0); // Accent = decay plus nerveux
  if(!v.prevSlide){
    [v.f1, v.f2].forEach(fl=>{
      fl.frequency.cancelScheduledValues(now);
      fl.frequency.setValueAtTime(envPeak, now);
      fl.frequency.exponentialRampToValueAtTime(Math.max(80, baseCut), now + decSec);
    });
  }

  const amp = 0.44 + accBoost * 0.26; // Volume TB-303 propre anti-clipping
  const gateSec = stepObj.s ? (stepMs/1000) * 1.15 : (stepMs/1000) * 0.55;
  v.vca.gain.cancelScheduledValues(now);
  v.vca.gain.setTargetAtTime(amp, now, 0.004);
  if(!stepObj.s){
    v.vca.gain.setTargetAtTime(0, now + gateSec, 0.022);
    v.vca.gain.setValueAtTime(0, now + gateSec + 0.14);
  }
  v.prevSlide = !!stepObj.s;
}
function silenceTb(){
  if(tbVoice && ctx){
    const now = ctx.currentTime;
    tbVoice.vca.gain.cancelScheduledValues(now);
    tbVoice.vca.gain.setTargetAtTime(0, now, 0.012);
    tbVoice.vca.gain.setValueAtTime(0, now + 0.10);
    tbVoice.prevSlide = false;
  }
}

// --- BANQUES DE PATTERNS A–H + MODE SONG (Auto-save, Dupliquer 1 clic, Timeline interactive, Export/Import JSON) ---
const BANK_IDS = ['A','B','C','D','E','F','G','H'];
let activeBank = 'A', playMode = 'pattern', songBars = ['A','A','B','B'], songPos = 0, bankClipboard = null, bankClipSrc = '';
let banks = {}, _autoSaveTimer = null;
function snapshotCurrent(){
  return {
    trModel,
    trPats: TR_TRACKS.map(t=>t.pat.slice()),
    tbSteps: tbSteps.map(s=>Object.assign({},s)),
    tb: Object.assign({}, tb)
  };
}
function showSavedBadge(txt){
  const el = document.getElementById('bankSavedLbl');
  if(el) el.textContent = txt || ('✓ Banque ' + activeBank + ' sauvée');
}
function scheduleAutoSaveBank(){
  if(playMode === 'song' && (st.trPlay || tbPlay)) return;
  if(_autoSaveTimer) clearTimeout(_autoSaveTimer);
  _autoSaveTimer = setTimeout(()=>{
    _autoSaveTimer = null;
    banks[activeBank] = snapshotCurrent();
    persistRebirth();
    showSavedBadge('✓ ' + activeBank + ' auto-sauvé');
    renderSongBar();
  }, 250);
}
function applyBank(id, keepLiveKnobs){
  // En mode copie : cliquer sur une banque cible colle directement la copie dedans !
  if(bankClipboard && !keepLiveKnobs){
    banks[id] = JSON.parse(JSON.stringify(bankClipboard));
    const src = bankClipSrc;
    bankClipboard = null; bankClipSrc = '';
    persistRebirth();
    activeBank = id;
    const b = banks[id];
    if(b.trModel && b.trModel !== trModel) setTrModel(b.trModel);
    if(b.trPats) TR_TRACKS.forEach((t,i)=>{ if(b.trPats[i]) t.pat = b.trPats[i].slice(); });
    if(b.tbSteps) tbSteps = b.tbSteps.map(s=>Object.assign({},s));
    if(b.tb){ Object.assign(tb, b.tb); syncTbKnobs(); }
    renderTrUI(); renderTbSeq();
    showSavedBadge('✓ ' + src + ' → ' + id + ' copié !');
    renderSongBar();
    return;
  }
  // Auto-sauvegarde de la banque courante avant d'en changer (uniquement sur clic manuel)
  if(!keepLiveKnobs && activeBank !== id){
    banks[activeBank] = snapshotCurrent();
    persistRebirth();
  }
  activeBank = id;
  if(banks[id]){
    const b = banks[id];
    if(b.trModel && b.trModel !== trModel) setTrModel(b.trModel);
    if(b.trPats) TR_TRACKS.forEach((t,i)=>{ if(b.trPats[i]) t.pat = b.trPats[i].slice(); });
    if(b.tbSteps) tbSteps = b.tbSteps.map(s=>Object.assign({},s));
    if(b.tb && !keepLiveKnobs){ Object.assign(tb, b.tb); syncTbKnobs(); }
    renderTrUI(); renderTbSeq();
  } else if(!keepLiveKnobs){
    // Nouvelle banque vide : initialise proprement avec un snapshot de l'état courant
    banks[id] = snapshotCurrent();
    persistRebirth();
  }
  if(!keepLiveKnobs) showSavedBadge('✓ Banque ' + id);
  renderSongBar();
}
function persistRebirth(){
  try{ localStorage.setItem('stylo_rebirth_v1', JSON.stringify({banks, songBars})); }catch(e){}
}
function initRebirthBanks(){
  try{
    const saved = JSON.parse(localStorage.getItem('stylo_rebirth_v1') || 'null');
    if(saved && saved.banks){ banks = saved.banks; if(saved.songBars && saved.songBars.length) songBars = saved.songBars; }
  }catch(e){}
  // Pré-remplit A (Acid House) et B (Da Funk + House 909) si vide pour tester le mode Song tout de suite !
  if(!banks.A){
    banks.A = snapshotCurrent();
  }
  if(!banks.B){
    banks.B = {
      trModel: '909',
      trPats: TR_PRESETS.house.p.map(r=>r.slice()),
      tbSteps: TB_PRESETS.dafunk.st.map(s=>Object.assign({},s)),
      tb: Object.assign({}, tb, {wave:'sawtooth',cutoff:680,reso:72,envMod:84,decay:280,accent:85,drive:82})
    };
  }
  renderSongBar();
}
function saveCurrentBank(){
  banks[activeBank] = snapshotCurrent();
  persistRebirth();
  showSavedBadge('✓ ' + activeBank + ' sauvé');
  renderSongBar();
}
function startCopyBank(){
  if(bankClipboard){ cancelCopyBank(); return; }
  banks[activeBank] = snapshotCurrent();
  bankClipboard = JSON.parse(JSON.stringify(banks[activeBank]));
  bankClipSrc = activeBank;
  renderSongBar();
}
function cancelCopyBank(){
  bankClipboard = null; bankClipSrc = '';
  renderSongBar();
}
function addBarToSong(){
  banks[activeBank] = snapshotCurrent();
  songBars.push(activeBank);
  persistRebirth();
  renderSongBar();
}
function doubleSong(){
  if(songBars.length >= 32) return;
  songBars = songBars.concat(songBars.slice()).slice(0, 32);
  persistRebirth();
  renderSongBar();
}
function clearSong(){
  songBars = [activeBank];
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
function jumpSongBar(idx){
  songPos = idx;
  applyBank(songBars[idx], playMode==='song');
  renderSongBar();
}
function exportSessionJson(){
  banks[activeBank] = snapshotCurrent();
  const fullSession = {
    version: 2,
    bpm: st.bpm,
    trShuffle, trAccent,
    banks, songBars,
    stylo: { engine: st.engine, octave: st.octave, wave: st.wave, vibrato: st.vibrato },
    trKit: TR_TRACKS.map(t=>({ id:t.id, level:t.level, tone:t.tone, decay:t.decay })),
    moog: Object.assign({}, moog),
    juno: Object.assign({}, juno),
    odyssey: Object.assign({}, arp),
    arpMod: { on:arpMod.on, hold:arpMod.hold, chord:arpMod.chord, inv:arpMod.inv, octs:arpMod.octs, dir:arpMod.dir, div:arpMod.div, gate:arpMod.gate },
    mixer: JSON.parse(JSON.stringify(mixer)),
    tbTranspose: { on: tbTransposeOn, st: tbTransposeSt }
  };
  const payload = JSON.stringify(fullSession, null, 2);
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
      if(d && d.banks){
        banks = d.banks;
        if(d.songBars && d.songBars.length) songBars = d.songBars;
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
            }
          });
        }
        if(d.stylo){
          if(typeof d.stylo.octave === 'number') setOct(d.stylo.octave);
          if(typeof d.stylo.wave === 'number'){
            const wNames = ['Saw (Classique)','Square (Rétro)','Triangle (Doux)'];
            setWave(d.stylo.wave, wNames[d.stylo.wave] || 'Saw');
          }
          if(typeof d.stylo.vibrato === 'number'){
            const rv = document.getElementById('rVib'); if(rv) rv.value = d.stylo.vibrato;
            setParam('vibrato', d.stylo.vibrato, 'vVib', '%');
          }
        }
        if(d.moog){ Object.assign(moog, d.moog); syncMoogUI(); }
        if(d.juno){ Object.assign(juno, d.juno); syncJunoUI(); applyJunoChorusLive(); }
        if(d.odyssey){ Object.assign(arp, d.odyssey); syncArpUI(); }
        if(d.arpMod){ Object.assign(arpMod, d.arpMod); syncArpModUI(); }
        if(d.mixer){
          ['synth','tb','tr'].forEach(ch=>{ if(d.mixer[ch]) Object.assign(mixer[ch], d.mixer[ch]); });
          ['driveMode','drive','reverb','master','compOn','compPreset','compThresh','compRatio','compAtk','compRel','compMakeup','scDepth','scRel','scSynth','scTb'].forEach(k=>{
            if(d.mixer[k] !== undefined) mixer[k] = d.mixer[k];
          });
          syncMixerUI(); applyMixerAudio();
        }
        if(d.tbTranspose){
          tbTransposeOn = !!d.tbTranspose.on;
          tbTransposeSt = typeof d.tbTranspose.st === 'number' ? d.tbTranspose.st : 0;
          syncTbTransposeUI();
        }
        persistRebirth();
        applyBank(songBars[0] || 'A');
        showSavedBadge(d.version >= 2 ? '✓ Studio complet importé' : '✓ Session importée');
      }
    }catch(e){ alert('Fichier JSON invalide'); }
    inp.value = '';
  };
  r.readAsText(f);
}
function setPlayMode(m){
  if(playMode==='pattern') { banks[activeBank] = snapshotCurrent(); persistRebirth(); }
  playMode = m;
  document.getElementById('btnModePat').classList.toggle('on', m==='pattern');
  document.getElementById('btnModeSong').classList.toggle('on', m==='song');
  if(m==='song'){ songPos = 0; applyBank(songBars[0], true); }
  renderSongBar();
}
function toggleMasterPlay(){
  const running = (st.trPlay || tbPlay);
  if(running){
    if(st.trPlay) toggleTr();
    if(tbPlay) toggleTb();
  } else {
    if(playMode==='song'){ songPos = 0; applyBank(songBars[0], true); }
    if(!st.trPlay) toggleTr();
    if(!tbPlay) toggleTb();
  }
  renderSongBar();
}
function renderSongBar(){
  const bb = document.getElementById('bankBtns'); bb.innerHTML='';
  BANK_IDS.forEach(id=>{
    const b = document.createElement('button');
    const has = !!banks[id];
    const kit = has ? (banks[id].trModel || '808') : '·';
    b.className = 'bk' + (has?' has':'') + (activeBank===id?' sel':'') + (bankClipboard && id!==bankClipSrc ? ' copy-target' : '');
    b.innerHTML = '<span>'+id+'</span><small>'+kit+'</small>';
    b.title = bankClipboard ? ('Coller '+bankClipSrc+' dans '+id) : ('Charger / éditer la banque '+id+(has?' (TR-'+kit+')':''));
    b.onclick = ()=>applyBank(id);
    bb.appendChild(b);
  });
  const cpBtn = document.getElementById('btnCopyPaste');
  if(cpBtn){
    cpBtn.classList.toggle('on', !!bankClipboard);
    cpBtn.textContent = bankClipboard ? ('📋 Copie ' + bankClipSrc + '…') : ('📋 Dupliquer ' + activeBank);
  }
  const addBtn = document.getElementById('btnAddBar');
  if(addBtn) addBtn.textContent = '+ Mesure ' + activeBank;
  const ban = document.getElementById('copyBanner');
  if(ban){
    ban.classList.toggle('show', !!bankClipboard);
    const bt = document.getElementById('copyBannerTxt');
    if(bt && bankClipboard) bt.textContent = 'Copie de la banque ' + bankClipSrc + ' prête — clique sur la banque cible (A–H) pour coller dedans !';
  }
  const sc = document.getElementById('songChain');
  sc.innerHTML = '<span style="color:var(--mut);font-weight:700">Morceau (' + songBars.length + ' mes.) :</span>';
  songBars.forEach((id,i)=>{
    const c = document.createElement('span');
    c.className = 'sbar-chip' + (playMode==='song' && i===songPos ? ' now' : '');
    const lbl = document.createElement('span');
    lbl.textContent = (i+1) + ':' + id;
    lbl.title = 'Cliquer pour charger / sauter à cette mesure';
    lbl.onclick = ()=>jumpSongBar(i);
    c.appendChild(lbl);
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

function buildArpOffsets(){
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
  if(arpMod.dir === 'down') return notes.slice().reverse();
  if(arpMod.dir === 'updn_ex'){
    return (notes.length <= 2) ? notes : notes.concat(notes.slice(1, -1).reverse());
  }
  if(arpMod.dir === 'updn_in'){
    return notes.concat(notes.slice().reverse());
  }
  return notes;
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
  stopNote();
  syncArpModUI();
  ensureMasterClock();
}
function fireArpNote(gateMs){
  if(!arpMod.on || !arpMod.active) return;
  const noteIdx = nextArpNoteIdx();
  if(arpGateTimer){ clearTimeout(arpGateTimer); arpGateTimer = null; }
  const isLegato = (arpMod.gate >= 100);
  // À 100 % : vrai Legato Single-Trigger (glissando/portamento sans relancer la Gate !) ; < 100 % : Gate retrigger franc
  if(!isLegato) stopNote();
  playNote(noteIdx);
  if(!document.hidden){
    const nextPad = (noteIdx >= 0 && noteIdx <= 19) ? padByIdx(noteIdx) : null;
    if(arpLitPad && arpLitPad !== nextPad){ arpLitPad.classList.remove('arp-lit'); arpLitPad = null; }
    if(nextPad && nextPad !== arpLitPad){ nextPad.classList.add('arp-lit'); arpLitPad = nextPad; }
  }
  if(!isLegato){
    arpGateTimer = setTimeout(()=>{
      arpGateTimer = null;
      if(arpLitPad){ arpLitPad.classList.remove('arp-lit'); arpLitPad = null; }
      if(!arpDrone) stopNote();
    }, Math.max(20, Math.round(gateMs)));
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
  const gateFrac = arpMod.gate / 100;
  for(let i=0; i<hits.length; i++){
    const h = hits[i];
    const delayMs = ctx && h.t !== undefined ? Math.max(0, (h.t - ctx.currentTime) * 1000) : 0;
    const gateMs = h.dur * 1000 * gateFrac;
    const tid = setTimeout(()=>{
      const ix = arpTimers.indexOf(tid);
      if(ix !== -1) arpTimers.splice(ix, 1);
      fireArpNote(gateMs);
    }, delayMs);
    arpTimers.push(tid);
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
function syncArpModUI(){
  const bar = document.getElementById('arpBar');
  if(bar) bar.classList.toggle('on', arpMod.on);
  const bOn = document.getElementById('btnArpOn');
  if(bOn){ bOn.classList.toggle('on', arpMod.on); bOn.textContent = arpMod.on ? 'ARP ON' : 'ARP OFF'; }
  const bH = document.getElementById('btnArpHold');
  if(bH){ bH.classList.toggle('on', arpMod.hold); bH.textContent = arpMod.hold ? 'HOLD ON' : 'HOLD'; }
  document.querySelectorAll('#arpInv .pill').forEach(b=>b.classList.toggle('on', +b.dataset.v===arpMod.inv));
  document.querySelectorAll('#arpOct .pill').forEach(b=>b.classList.toggle('on', +b.dataset.v===arpMod.octs));
  document.querySelectorAll('#arpDir .pill').forEach(b=>b.classList.toggle('on', b.dataset.v===arpMod.dir));
  document.querySelectorAll('#arpDiv .pill').forEach(b=>b.classList.toggle('on', b.dataset.v===arpMod.div));
  const sl = document.getElementById('arpSyncLbl');
  if(sl) sl.textContent = 'Sync TR · ' + st.bpm + ' BPM';
}
syncArpModUI();

// --- HORLOGE MASTER AUDIO-CLOCK (Lookahead 120 ms : TR-808/909 + TB-303 + Arpeggiator 100% synchronisés) ---
let nextNoteTime = 0;
function highlightStepUI(stepIdx, hitDrums){
  const trVis = document.getElementById('tr808').classList.contains('active');
  const tbVis = document.getElementById('tb303').classList.contains('active');
  if(trVis){
    document.querySelectorAll('.tpad.now,.tr-mini-dot.now').forEach(el=>el.classList.remove('now'));
    const tp = document.getElementById(`tpad_${stepIdx}`); if(tp) tp.classList.add('now');
    for(let ti=0; ti<TR_TRACKS.length; ti++){
      const md = document.getElementById(`md_${ti}_${stepIdx}`); if(md) md.classList.add('now');
    }
    hitDrums.forEach(ti=>{
      const led = document.getElementById(`iled_${ti}`);
      if(led){ led.classList.add('lit'); setTimeout(()=>led.classList.remove('lit'), 90); }
    });
  }
  if(tbVis){
    document.querySelectorAll('.tb-step.now').forEach(el=>el.classList.remove('now'));
    const ts = document.getElementById(`tb_st_${stepIdx}`); if(ts) ts.classList.add('now');
  }
}
function runOneStep(stepTime){
  if(trStep === 0 && playMode === 'song' && songBars.length > 0){
    const target = songBars[songPos];
    if(target && banks[target] && activeBank !== target){
      applyBank(target, true); // Mode Song : ne touche pas aux potards 303 en live !
    } else {
      renderSongBar();
    }
  }
  const baseStepSec = (60.0 / st.bpm) / 4.0;
  const swingSec = (trShuffle / 100.0) * 0.45 * baseStepSec;
  const stepSec = (trStep % 2 === 0) ? (baseStepSec + swingSec) : Math.max(0.025, baseStepSec - swingSec);

  const curStep = trStep;
  const hitDrums = [];
  if(st.trPlay){
    TR_TRACKS.forEach((tr,ti)=>{
      const v = tr.pat[curStep] || 0;
      if(v > 0){
        trigDrum(tr, stepTime, v === 2);
        hitDrums.push(ti);
      }
    });
  }
  if(tbPlay){
    trigTbStep(tbSteps[curStep], stepSec * 1000, stepTime);
  }
  if(arpMod.on && arpMod.active){
    scheduleArpForStep(curStep, stepTime, stepSec);
  }

  const uiDelay = ctx ? Math.max(0, (stepTime - ctx.currentTime) * 1000) : 0;
  setTimeout(()=>highlightStepUI(curStep, hitDrums), uiDelay);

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
    while(nextNoteTime < ctx.currentTime + 0.12){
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
    document.querySelectorAll('.tpad.now,.tr-mini-dot.now,.tb-step.now').forEach(el=>el.classList.remove('now'));
  }
  renderSongBar();
}
function setBpm(v){ st.bpm=v; document.getElementById('vBpm').textContent=v+' BPM'; syncArpModUI(); api('bpm='+v); }
function toggleTr(){
  if(IS_STATIC_DEMO && !st.webAudio) toggleWebAudio();
  st.trPlay = st.trPlay ? 0 : 1;
  document.getElementById('btnTr').classList.toggle('playing', !!st.trPlay);
  document.getElementById('vTr').textContent = st.trPlay ? 'PLAY' : 'STOP';
  api('trPlay='+(st.trPlay || tbPlay ? 1 : 0));
  ensureMasterClock();
}
function toggleTb(){
  if(IS_STATIC_DEMO && !st.webAudio) toggleWebAudio();
  tbPlay = tbPlay ? 0 : 1;
  document.getElementById('btnTb').classList.toggle('on', !!tbPlay);
  document.getElementById('vTbRun').textContent = tbPlay ? 'RUN' : 'STOP';
  if(!tbPlay) silenceTb();
  api('trPlay='+(st.trPlay || tbPlay ? 1 : 0));
  ensureMasterClock();
}
initRebirthBanks();
syncMixerUI();

// --- Clavier Stylophone SVG (clic + glissando continu + pilotage Arpégiateur) ---
let pointerDown = false, activePad = null;
function hitPad(pad){
  if(!pad) return;
  if(IS_STATIC_DEMO && !st.webAudio) toggleWebAudio();
  if(pad === activePad && !(arpMod.on && !arpMod.active)) return;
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
  api('note='+idx);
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
  if(arpMod.on){
    if(!arpMod.hold) stopArpNow(true);
    return;
  }
  if(!arpDrone) stopNote();
}
function onPointerRelease(){
  if(!pointerDown) return;
  pointerDown = false;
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
    if(IS_STATIC_DEMO && !st.webAudio) toggleWebAudio();
    if(tbTransposeOn) applyTbTransposeFromKey(heldKeys.length ? Math.min(...heldKeys) : idx);
    if(p){
      p.classList.add('hit');
      document.getElementById('lastNote').textContent = 'Accord · '+p.getAttribute('data-n')+' · oct '+st.octave;
    }
    api('note='+idx);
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
  if(!arpMod.on && st.engine==='juno' && (juno.keyMode==='poly1' || juno.keyMode==='poly2')){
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

// --- Wi-Fi & État ESP32 ---
function refreshState(){
  if(IS_STATIC_DEMO){
    const stEl=document.getElementById('stTxt'), ws=document.getElementById('wStat'), wi=document.getElementById('wInfo');
    if(stEl) stEl.textContent='Démo · GitHub Pages';
    if(ws) ws.textContent='Démo autonome';
    if(wi) wi.innerHTML='Mode démo WebAudio hébergé sur <b>GitHub Pages</b>.<br>Les réglages Wi-Fi &amp; mDNS sont actifs sur le boîtier <b>ESP32-S3</b>.<br><a href="./">← Retour à la documentation du projet</a>';
    return;
  }
  fetch('/api/state').then(r=>r.json()).then(d=>{
    if(d.ledMode) setLed(d.ledMode);
    if(typeof d.octave==='number') setOct(d.octave);
    const stEl=document.getElementById('stTxt'), ws=document.getElementById('wStat'), wi=document.getElementById('wInfo');
    if(d.wifiConnected){
      stEl.textContent='Wi-Fi · '+d.wifiIp;
      ws.textContent='Connecté';
      wi.innerHTML='Réseau : <b>'+d.wifiSsid+'</b><br>IP : <b>'+d.wifiIp+'</b><br>Adresse : <a href="'+d.mdns+'">'+d.mdns+'</a>';
    } else {
      stEl.textContent='Wi-Fi AP (192.168.4.1)';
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

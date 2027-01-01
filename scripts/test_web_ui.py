#!/usr/bin/env python3
"""
Suite de tests automatisés end-to-end pour web/index.html via Chromium headless.
Vérifie :
  1. Syntaxe JS complète (new Function) + 0 erreur runtime au chargement.
  2. Ouverture des 8 onglets (Stylo-S3, Mini-D, Jun-106, Odyssey Mk3, Pro-1, Acid-303, Beat-808/909, Mixer).
  3. Console Mixer 4000-G : 4 faders verticaux, 9 potards rotatifs .mxk, aiguille VU #grNeedle.
  4. Patterns TR & 303 indépendants (9 boutons chacun : A-H + break), ajout & édition Song, migration legacy v1.

Usage :
  python3 scripts/test_web_ui.py
"""

import html as html_lib
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from sync_web_ui import assemble_html

TEST_HARNESS_JS = r"""
<script>
(function(){
  var errs = [];
  window.__TEST_ERRS = errs;
  window.onerror = function(m, u, l, c){ errs.push(m + ' @' + l + ':' + c); };
  window.addEventListener('unhandledrejection', function(ev){
    errs.push('PromiseRejection: ' + String(ev && ev.reason || 'unknown'));
  });
  window.addEventListener('DOMContentLoaded', function(){
    setTimeout(function(){
      var results = {};
      function check(name, cond, detail){
        results[name] = { ok: !!cond, detail: detail || '' };
      }
      try {
        check('no_runtime_errors', errs.length === 0, errs.join(' | '));

        // 0. Onglet & moteur par défaut = Stylo-S3 (invité et première connexion contrôleur)
        var defPane = document.getElementById('stylo');
        var defLbl = document.getElementById('engLbl');
        check('default_starts_on_stylo',
              st.engine === 'stylo' && activeTab === 'stylo' && defPane && defPane.classList.contains('active') &&
              defLbl && defLbl.textContent === 'STYLO-S3',
              'engine=' + st.engine + ' tab=' + activeTab + ' lbl=' + (defLbl ? defLbl.textContent : ''));

        // 1. Test des 8 onglets
        var tabs = ['stylo','moog','juno','odyssey','proone','tb303','tr808','mixer'];
        var tabOk = true, tabBad = [];
        for(var i = 0; i < tabs.length; i++){
          var id = tabs[i];
          var tabEl = document.querySelector('.tab[onclick*="showTab(\'' + id + '\'"]');
          if(!tabEl){ tabOk = false; tabBad.push(id + ':missing_tab'); continue; }
          tabEl.click();
          var pane = document.getElementById(id);
          if(!pane || !pane.classList.contains('active')){ tabOk = false; tabBad.push(id + ':not_active'); }
        }
        check('all_8_tabs_clickable', tabOk, tabBad.join(','));

        // 2. Test Console Mixer 4000-G
        var faders = document.querySelectorAll('.mx-vfader').length;
        var mxKnobs = document.querySelectorAll('.mxk').length;
        var needle = !!document.getElementById('grNeedle');
        check('mixer_console_dom', faders === 4 && mxKnobs === 9 && needle,
              'faders=' + faders + ' knobs=' + mxKnobs + ' needle=' + needle);

        // 3. Test Patterns TR & 303 découplés + Song
        var trBtns = document.querySelectorAll('#trBankBtns .bk').length;
        var tbBtns = document.querySelectorAll('#tbBankBtns .bk').length;
        check('decoupled_banks_dom', trBtns === 9 && tbBtns === 9,
              'tr=' + trBtns + ' tb=' + tbBtns);

        var prevBars = songBars.length;
        applyTrBank('B');
        applyTbBank('A');
        addBarToSong();
        var added = songBars[songBars.length - 1];
        check('song_add_independent_pair',
              songBars.length === prevBars + 1 && added.tr === 'B' && added.tb === 'A',
              JSON.stringify(added));

        // 4. Test silence/break + cycle sur la timeline
        var beforeTr = songBars[0].tr;
        cycleSongBarPart(0, 'tr');
        check('song_cycle_tr', songBars[0].tr !== beforeTr, beforeTr + '->' + songBars[0].tr);

        // 5. Test rétrocompatibilité migration v1 -> v3
        var mig = migrateLegacyBanks({
          banks: { A: { trModel:'808', trPats:[], tbSteps:[], tb:{} } },
          songBars: ['A', 'A']
        });
        check('legacy_v1_migration',
              !!mig.trBanks.A && !!mig.tbBanks.A && mig.songBars.length === 2 && mig.songBars[0].tr === 'A' && mig.songBars[0].tb === 'A',
              JSON.stringify(mig.songBars));

        // 6. Test coalescing glissando aller-retour apiNote (note=3&rel=0 puis note=0&rel=3 -> note=0 sans &rel=0)
        var savedCan = canControlEsp;
        var savedFlush = _flushNoteApi;
        canControlEsp = function(){ return true; };
        _flushNoteApi = function(){};
        _noteQueue.length = 0;
        apiNote('note=3&rel=0');
        apiNote('note=0&rel=3');
        var qRes = _noteQueue.slice();
        _noteQueue.length = 0;
        canControlEsp = savedCan;
        _flushNoteApi = savedFlush;
        check('api_note_glissando_coalesce', qRes.length === 1 && qRes[0] === 'note=0', JSON.stringify(qRes));

        // 7. Test TR-909 extra (BD Attack / SD Tone) + stopPropagation sur clic potard .trk
        setTrModel('909');
        trSel = 2;
        var bdExtraKnob = document.querySelector('#trStrips .trk[data-p="extra"]');
        if(bdExtraKnob) bdExtraKnob.click();
        check('tr909_extra_and_knob_click',
              typeof TR_TRACKS[0].extra === 'number' && !!bdExtraKnob && trSel === 2,
              'extra=' + TR_TRACKS[0].extra + ' trSel=' + trSel);

        // 8. Test aller-retour buildFullSession -> applyFullSession (engine, trKit.extra/alt/muted, arpMod, mixer)
        TR_TRACKS[0].extra = 77;
        TR_TRACKS[2].alt = true;
        TR_TRACKS[5].muted = true;
        arpMod.chord = 'min7'; arpMod.gate = 80;
        var snap = buildFullSession();
        TR_TRACKS[0].extra = 10; TR_TRACKS[2].alt = false; TR_TRACKS[5].muted = false;
        arpMod.chord = 'oct'; arpMod.gate = 30;
        var loadedOk = applyFullSession(snap, 'test');
        var chSelEl = document.getElementById('arpChord');
        check('full_session_roundtrip',
              loadedOk && TR_TRACKS[0].extra === 77 && TR_TRACKS[2].alt === true && TR_TRACKS[5].muted === true &&
              arpMod.chord === 'min7' && arpMod.gate === 80 && chSelEl && chSelEl.value === 'min7',
              'extra=' + TR_TRACKS[0].extra + ' chord=' + arpMod.chord);
        // 9. Test restauration automatique de la session précédente contrôleur (OWNER_SESSION_KEY)
        var proTab = document.querySelector('.tab[onclick*="showTab(\'proone\'"]');
        var mixTab = document.querySelector('.tab[onclick*="showTab(\'mixer\'"]');
        if(proTab) showTab('proone', proTab);
        setLed('rainbow');
        if(mixTab) showTab('mixer', mixTab);
        localStorage.setItem(OWNER_SESSION_KEY, JSON.stringify(buildFullSession()));
        var styTab = document.querySelector('.tab[onclick*="showTab(\'stylo\'"]');
        if(styTab) showTab('stylo', styTab);
        setLed('blink');
        var restOk = restoreOwnerSessionIfAvailable();
        var mixPane = document.getElementById('mixer');
        check('owner_session_restore',
              restOk && st.engine === 'proone' && activeTab === 'mixer' && st.ledMode === 'rainbow' &&
              mixPane && mixPane.classList.contains('active'),
              'engine=' + st.engine + ' tab=' + activeTab + ' led=' + st.ledMode);
      } catch(e) {
        results.exception = { ok: false, detail: String(e && e.message || e) };
      }
      var el = document.createElement('pre');
      el.id = '__TEST_REPORT__';
      el.textContent = JSON.stringify(results);
      document.body.appendChild(el);
    }, 150);
  });
})();
</script>
"""


def find_chromium():
    for name in ("chromium", "chromium-browser", "google-chrome"):
        p = shutil.which(name)
        if p:
            return p
    return None


def main():
    chromium = find_chromium()
    if not chromium:
        print("[test_web_ui] Chromium introuvable.", file=sys.stderr)
        sys.exit(1)

    html = assemble_html()
    js = html.split("<script>")[1].split("</script>")[0]

    with tempfile.TemporaryDirectory(prefix="stylo_test_") as tmp:
        tmp_dir = Path(tmp)
        profile_dir = tmp_dir / "profile"

        # Étape 1 : Vérification syntaxe pure (new Function)
        syn_html = (
            "<!doctype html><title>INIT</title><script>var s="
            + json.dumps(js)
            + ';try{new Function(s);document.title="SYNTAX_OK";}catch(e){document.title="ERR:"+e.message;}</script>'
        )
        syn_file = tmp_dir / "syn.html"
        syn_file.write_text(syn_html, encoding="utf-8")
        syn_res = subprocess.run(
            [
                chromium, "--headless", "--no-sandbox", "--disable-gpu",
                f"--user-data-dir={profile_dir}",
                "--virtual-time-budget=2000", "--dump-dom",
                f"file://{syn_file}",
            ],
            capture_output=True,
            text=True,
            timeout=30,
        )
        if syn_res.returncode != 0:
            print(f"[FAIL] syntax_check (chromium rc={syn_res.returncode}): {syn_res.stderr[-400:]}", file=sys.stderr)
            sys.exit(1)
        m = re.search(r"<title>([^<]*)</title>", syn_res.stdout)
        title = html_lib.unescape(m.group(1)) if m else "NO_TITLE"
        if title != "SYNTAX_OK":
            print(f"[FAIL] syntax_check : {title}", file=sys.stderr)
            sys.exit(1)
        print("[PASS] syntax_check (new Function)")

        # Étape 2 : Tests fonctionnels dans le vrai DOM
        e2e_html = html.replace("<head>", "<head>" + TEST_HARNESS_JS, 1)
        e2e_file = tmp_dir / "e2e.html"
        e2e_file.write_text(e2e_html, encoding="utf-8")
        dom_res = subprocess.run(
            [
                chromium, "--headless", "--no-sandbox", "--disable-gpu",
                f"--user-data-dir={profile_dir}_2",
                "--virtual-time-budget=3000", "--dump-dom",
                f"file://{e2e_file}",
            ],
            capture_output=True,
            text=True,
            timeout=30,
        )
        if dom_res.returncode != 0:
            print(f"[FAIL] e2e_run (chromium rc={dom_res.returncode}): {dom_res.stderr[-400:]}", file=sys.stderr)
            sys.exit(1)
        rm = re.search(r'<pre id="__TEST_REPORT__">([^<]*)</pre>', dom_res.stdout)
        if not rm:
            print("[FAIL] e2e_report : __TEST_REPORT__ absent (crash avant DOMContentLoaded ?)", file=sys.stderr)
            sys.exit(1)

        report = json.loads(html_lib.unescape(rm.group(1)))
        failed = 0
        for name, info in report.items():
            status = "PASS" if info.get("ok") else "FAIL"
            detail = f" ({info['detail']})" if info.get("detail") else ""
            print(f"[{status}] {name}{detail}")
            if not info.get("ok"):
                failed += 1

        if failed:
            print(f"\n[test_web_ui] {failed} test(s) en échec !", file=sys.stderr)
            sys.exit(1)
        print(f"\n[test_web_ui] Tous les {len(report) + 1} tests sont PASS !")


if __name__ == "__main__":
    main()

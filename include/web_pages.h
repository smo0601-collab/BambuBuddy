// =============================================================================
//  web_pages.h - PROGMEM string literals for the BambuBuddy web UI.
//
//  *** This header is included by EXACTLY ONE translation unit ***
//  (src/web_template.cpp). The `static const char[] PROGMEM` storage class
//  means each including TU gets its own copy, so multiple includes would
//  bloat flash. Keep it that way.
//
//  Two literals are defined here:
//    PAGE_AP_HTML  - small WiFi-setup page served in AP mode (no %TOKEN%
//                    substitution, sent verbatim by serveApPage()).
//    PAGE_HTML_1/_ERRORS/_2 - the full configuration page (shell + sidebar +
//                    one section block per nav entry), streamed back to back by
//                    serveMainPage() and run through resolvePlaceholder() by
//                    streamTemplate() in chunks of 2 KB. The middle piece is
//                    the Printer Errors section and only exists where the
//                    feature is compiled in - the esp32c3 has ~5 KB of app slot
//                    left and cannot carry markup it can never show.
//
//  Section blocks live as hidden <div id="sec-..."> elements inside the main
//  panel. Sidebar clicks toggle the `hidden` attribute - every section lives
//  in the DOM at all times, so user-edited input values persist across nav.
// =============================================================================
#pragma once

// Two gates live in here. HAS_HMS_UI keeps the Printer Errors section in its
// own literal, so boards without the feature carry none of its markup;
// HAS_CLOUD_LOGIN does the same for the on-device sign-in block.
#include "config.h"

#include <Arduino.h>

// -----------------------------------------------------------------------------
//  AP-mode page (minimal WiFi setup only)
// -----------------------------------------------------------------------------
static const char PAGE_AP_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="de"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>BambuBuddy einrichten</title>
<style>
*{box-sizing:border-box}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:#0e1116;color:#e6edf3;margin:0 auto;padding:24px 16px;max-width:420px;font-size:15px;line-height:1.5}
.top{display:flex;align-items:center;gap:10px;margin-bottom:16px;font-weight:600;font-size:18px}
.logo{width:32px;height:32px;border-radius:8px;background:#3fb950;color:#fff;display:grid;place-items:center;font-weight:700}
.card{background:#161b22;border:1px solid #2a313c;border-radius:12px;padding:16px;margin-bottom:14px}
.card[hidden]{display:none}
h2{font-size:16px;margin:0 0 4px}
p{margin:0 0 12px;color:#9aa5b1;font-size:13px}
label{display:block;font-size:14px;margin:12px 0 4px}
input[type=text],input[type=password]{width:100%;background:#1c222b;color:#e6edf3;border:1px solid #2a313c;border-radius:8px;padding:10px;font-size:16px}
input:focus,button:focus-visible{outline:2px solid #3fb950;outline-offset:-1px}
.net{display:flex;width:100%;align-items:center;gap:10px;background:none;border:0;border-top:1px solid #2a313c;color:#e6edf3;padding:11px 2px;font:inherit;text-align:left;cursor:pointer}
.net:first-child{border-top:0}
.net span:first-child{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.net small{color:#9aa5b1}
.net[aria-pressed=true]{color:#3fb950;font-weight:600}
.btn{width:100%;background:#2e8b3d;color:#fff;border:0;border-radius:8px;padding:12px;font:inherit;font-weight:600;margin-top:16px;cursor:pointer}
.lnk{background:none;border:0;color:#58a6ff;font:inherit;font-size:14px;padding:8px 0 0;cursor:pointer}
.chk{display:flex;align-items:center;gap:8px;font-size:13px;color:#9aa5b1;margin-top:8px}
#msg{margin-top:10px;font-size:14px;text-align:center}
</style></head><body>
<div class="top"><div class="logo">B</div>BambuBuddy einrichten</div>
<div class="card" id="fail" hidden style="border-color:#f85149"><h2 style="color:#f85149" id="failT"></h2><p id="failM" style="color:#e6edf3"></p><p id="failD" style="margin:0"></p></div>
<div class="card">
<h2>1. WLAN w&auml;hlen</h2><p>Das Ger&auml;t kann nur 2,4-GHz-Netze nutzen.</p>
<div id="nets"><p>Suche Netze&hellip;</p></div>
<button class="lnk" id="again" type="button">Erneut suchen</button>
</div>
<form class="card" id="f">
<h2>2. Verbinden</h2>
<label for="ssid">WLAN-Name</label><input type="text" id="ssid" autocapitalize="none" autocorrect="off" spellcheck="false">
<label for="pass">Passwort</label><input type="password" id="pass" autocomplete="off">
<label class="chk"><input type="checkbox" id="sp">Passwort anzeigen</label>
<button class="btn">Speichern und verbinden</button>
<div id="msg" role="status" aria-live="polite"></div>
</form>
<script>
function $(i){return document.getElementById(i)}
$('sp').onchange=function(){$('pass').type=this.checked?'text':'password'};
$('f').onsubmit=function(e){
  e.preventDefault();var s=$('ssid').value;
  if(!s){$('msg').textContent='Bitte ein WLAN w\u00e4hlen oder eingeben.';return}
  $('msg').textContent='Speichert\u2026';
  var d=new URLSearchParams();d.append('ssid',s);d.append('pass',$('pass').value);
  fetch('/save/wifi',{method:'POST',body:d}).then(function(r){
    if(!r.ok)throw 0;
    document.body.innerHTML='<div class="top"><div class="logo">B</div>Gespeichert</div><div class="card"><h2>Das Ger\u00e4t startet neu</h2><p style="margin:0">Verbinde dich wieder mit deinem normalen WLAN. Die IP-Adresse steht gleich auf dem Display, gib sie im Browser ein.</p></div>';
  }).catch(function(){$('msg').textContent='Verbindung zum Ger\u00e4t verloren. Bitte noch einmal versuchen.'});
};
function bars(r){return r>-60?'sehr gut':r>-70?'gut':r>-80?'schwach':'sehr schwach'}
function show(l){
  var b=$('nets');b.textContent='';
  if(!l||!l.length){var p=document.createElement('p');p.textContent='Keine Netze gefunden. Trage den Namen unten von Hand ein.';b.appendChild(p);return}
  l.forEach(function(n){
    var e=document.createElement('button');e.type='button';e.className='net';
    var a=document.createElement('span');a.textContent=n.n;var c=document.createElement('small');c.textContent=bars(n.r)+(n.l?'':' \u00b7 offen');
    e.appendChild(a);e.appendChild(c);
    e.onclick=function(){[].forEach.call(b.children,function(x){x.setAttribute('aria-pressed','false')});e.setAttribute('aria-pressed','true');$('ssid').value=n.n;$('pass').focus()};
    b.appendChild(e);
  });
}
var tries=0;
function poll(){
  fetch('/wifi/scan').then(function(r){return r.json()}).then(function(d){
    if(d.status==='running'&&tries++<20)setTimeout(poll,1000);else show(d.nets);
  }).catch(function(){if(tries++<20)setTimeout(poll,1500);else show()});
}
function scan(){tries=0;$('nets').innerHTML='<p>Suche Netze\u2026</p>';fetch('/wifi/scan',{method:'POST'}).then(function(){setTimeout(poll,1500)}).catch(function(){setTimeout(poll,1500)})}
$('again').onclick=scan;scan();
fetch('/wifi/diag').then(function(r){return r.json()}).then(function(d){
  if(!d||d.kind==='none')return;
  var q='\u201e'+d.ssid+'\u201c',db=d.rssi?' ('+d.rssi+' dBm)':'';
  var H={
    not_found:['Netz nicht gefunden',q+' ist nicht in Reichweite. Reine 5-GHz-Netze sieht das Ger\u00e4t nicht; bei iPhone-Hotspots \u201eKompatibilit\u00e4t maximieren\u201c einschalten.'],
    name_mismatch:['WLAN-Name passt nicht',q+' gibt es nicht, aber \u201e'+d.near+'\u201c ist in der N\u00e4he. Der gefundene Name steht jetzt unten.'],
    weak:['Signal zu schwach',q+db+' ist zu schwach. Stell das Ger\u00e4t n\u00e4her an den Router.'],
    pass_short:['Passwort zu kurz','Ein WLAN-Passwort hat mindestens 8 Zeichen. Bitte neu eingeben.'],
    bad_pass:['Falsches Passwort?',q+' hat die Verbindung abgelehnt. Bitte das Passwort neu eingeben.'],
    enterprise:['Netz nicht unterst\u00fctzt',q+' verlangt Benutzername und Passwort (WPA2-Enterprise). Das kann das Ger\u00e4t nicht.'],
    no_ip:['Keine IP-Adresse',q+' hat keine IP-Adresse vergeben. Pr\u00fcfe DHCP und MAC-Filter im Router.'],
    other:['Verbindung fehlgeschlagen','Keine Verbindung zu '+q+db+'.']
  }[d.kind];
  if(!H)return;
  $('failT').textContent=H[0];$('failM').textContent=H[1];$('failD').textContent='Code '+d.reason+(d.ch?', Kanal '+d.ch:'');$('fail').hidden=false;
  if(!$('ssid').value)$('ssid').value=d.kind==='name_mismatch'?d.near:d.ssid;
}).catch(function(){});
</script>
</body></html>
)rawliteral";

// -----------------------------------------------------------------------------
//  Main page - shell + sidebar + one hidden section <div> block per nav entry.
//
//  Field IDs (audited against web_server.cpp, NOT the design handoff README):
//    Printer:  pname, ip, serial, code, connmode, region, cl_token, cl_serial,
//              cl_pname, dualp, gs0..gs5, lx0..lx1, px0..px2, is0..is1, amsv
//    Display:  bright, nighten, nstart, nend, nbright, ssbright, keepon, afterprint,
//              fmins, afterfin, dack, fintm, kps, pong, abar, slbl, timem, fanmp, hidelp, amsg, invcol,
//              cydcls, cyd32e, rskin, rbig, card, cleft, cbot, cready, rotation, tz, use24h, datefmt, clk_time, clk_date,
//              clk_size, clk_dsize, clk_hidedate, noz_max, bed_max, cht_max, pwr_max,
//              gsmooth, warn_thr, warn_clr,
//              clr_bg, clr_track, clr_pbar, clr_eta, clr_fin, clr_stok,
//              clr_pname, clr_txt, clr_txtd, clr_dorc, clr_doro, bulk_a/l/v,
//              prg/noz/bed/pfn/afn/afr/cfn/exh/cht/hbk/pwr/lyr + _a/_l/_v,
//              prg/noz/bed/pfn/afn/afr/cfn/exh/cht/hbk/pwr/lyr/clk/ams/nzr/nzl/dor + _lbl
//    Errors:   hmsen, hmssev, hmsauto, hmsonl, hmsm0..hmsm3 (composed into the
//              hmsmask arg)
//    Hardware: rotmode, rotinterval (card shown under Printer), btntype, btnpin, buzzen (DOUBLE Z!),
//              buzpin, buzqs, buzqe, buzclick, buzbeden, buzbedtemp, leden,
//              leddrv, ledpin, ledping, ledpinb, ledanode, ledbr, ledfxmd,
//              ledfxsec, ledfxbr, ledauto, ledpause, lederr, lednight,
//              lederrsec, ledcidl, ledcprn, ledcpau, ledcfin, ledcerr, batshow
//    WiFi:     ssid, pass, showpass2, netmode, net_ip, net_gw, net_sn,
//              net_dns, showip, importFile, otaFile
//    Power:    tsm_cur, tsm_tar, tsm_en, tsm_pt, tsm_po, tsm_pe0..tsm_pe3, tsm_ip,
//              tsm_dm (radio), tsm_pi,
//              tsm_ao, tsm_ad, tsm_aod, tsm_slot
//    Diag:     dbglog
// -----------------------------------------------------------------------------
static const char PAGE_HTML_1[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="de" data-theme="dark">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>BambuBuddy</title>
<link rel="stylesheet" href="/app.css?v=%CSSVER%">
<script>
/* Apply theme before first paint to avoid dark-flash:
   localStorage override wins; otherwise follow OS prefers-color-scheme;
   default stays dark (the <html data-theme="dark"> fallback). */
(function(){try{var t=localStorage.getItem('bh-theme');if(t!=='light'&&t!=='dark'){t=(window.matchMedia&&window.matchMedia('(prefers-color-scheme: light)').matches)?'light':'dark';}document.documentElement.setAttribute('data-theme',t);}catch(e){}})();
</script>
</head>
<body>

<!-- ============ Top bar ============ -->
<div class="topbar">
  <button class="hamburger" id="hamburger" aria-label="Menü" type="button">
    <svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M3 6h18M3 12h18M3 18h18"/></svg>
  </button>
  <div class="brand">
    <div class="mark">B</div>
    <span>BambuBuddy</span>
    <span class="version-pill">%FW_VER%</span>
  </div>
  <div class="section-title" id="sectionTitle">Drucker &amp; Verbindung</div>
  <div class="topbar-actions">
    <span class="status-dot" id="topStatusDot" title="Verbindung Drucker 1"><span id="topStatusText">-</span></span>
    %TOPBAR_DOTS%
    <button class="icon-btn" id="themeToggle" aria-label="Hell/Dunkel" type="button">
      <svg id="iconSun" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" style="display:none"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M4.93 19.07l1.41-1.41M17.66 6.34l1.41-1.41"/></svg>
      <svg id="iconMoon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg>
    </button>
  </div>
</div>

<div class="app">
<!-- ============ Sidebar ============ -->
<aside class="sidebar" id="sidebar">
  <h4>Drucker</h4>
  <button class="nav-item" type="button" data-section="printer" aria-current="true"><span>Drucker &amp; Verbindung</span></button>
%HMS_NAV%
  <h4>Anzeige</h4>
  <button class="nav-item" type="button" data-section="printscreen"><span>Druckansicht</span></button>
  <button class="nav-item" type="button" data-section="display"><span>Bildschirm</span></button>
  <button class="nav-item" type="button" data-section="afterprint"><span>Ruhezustand &amp; Uhr</span></button>
  <h4>Zubeh&ouml;r</h4>
  <button class="nav-item" type="button" data-section="hardware"><span>Hardware</span></button>
  <button class="nav-item" type="button" data-section="power"><span>Smarte Steckdose</span></button>
  <h4>System</h4>
  <button class="nav-item" type="button" data-section="wifi"><span>WLAN, Update &amp; Sicherung</span></button>
  <button class="nav-item" type="button" data-section="diag"><span>Diagnose</span></button>
  <div class="sidebar-footer">
    <div>BambuBuddy</div>
    <div style="margin-top:2px">%BOARD% &middot; %FW_VER%</div>
  </div>
</aside>

<!-- ============ Main panel ============ -->
<main class="main" id="mainPanel">

<!-- ===== Section 1: Printer ===== -->
<div class="section" id="sec-printer">
  <div class="section-intro">
    <h2>Drucker &amp; Verbindung</h2>
    <p>Bis zu %MAXP% Drucker einrichten. Jeder Platz ist unabhängig – wähle pro Platz LAN oder Bambu Cloud.</p>
  </div>

  <div class="card">
    <div class="card-head card-head-tabs">
      <h3>Drucker-Platz</h3>
      <div class="slot-tabs" id="printerTabs">
        <button class="tab-btn active" id="tab0" type="button" onclick="selectPrinterTab(0)">Drucker 1</button>
        %PRINTER_TABS%
      </div>
    </div>
    <p class="card-desc">Wähle den Platz, den du bearbeitest. Die Einstellungen unten gelten nur für diesen Platz.</p>
    <div id="printerStatus" class="%STATUS_CLASS%" role="status" aria-live="polite">%STATUS_TEXT%</div>
    <div id="liveStats"></div>
  </div>

  <div class="card">
    <div class="card-head">
      <div>
        <h3>Verbindung</h3>
        <p>LAN ist am schnellsten und bleibt in deinem Netzwerk. Bambu Cloud funktioniert mit Druckern überall im Internet.</p>
      </div>
    </div>

    <label class="field-label" for="connmode">Verbindungsart</label>
    <select id="connmode" onchange="toggleConnMode()">
      <option value="local" %MODE_LOCAL%>LAN</option>
      <option value="cloud_all" %MODE_CLOUD_ALL%>Bambu Cloud (alle Drucker)</option>
    </select>

    <div id="localFields" style="margin-top:var(--sp-3)">
      <div class="row">
        <div class="field">
          <label for="pname">Druckername</label>
          <input type="text" id="pname" value="%PNAME%" placeholder="My P1S" maxlength="23">
          <div class="hint">Wird auf dem Display angezeigt. Bis zu 23 Zeichen.</div>
        </div>
        <div class="field">
          <label for="ip">IP-Adresse des Druckers</label>
          <input type="text" id="ip" class="mono" value="%IP%" placeholder="192.168.1.xxx">
          <div class="hint">Bambu-Drucker erlauben nur etwa 3 LAN-Verbindungen gleichzeitig (andere Anzeigen, Panda Touch, Home Assistant, Bambu Studio). Sind alle belegt, antwortet der Drucker nicht mehr und wirkt offline – gib eine Verbindung frei oder nutze die Cloud.</div>
        </div>
      </div>
      <div class="row">
        <div class="field">
          <label for="serial">Seriennummer</label>
          <input type="text" id="serial" class="mono" value="%SERIAL%" placeholder="01P00A000000000" maxlength="19" style="text-transform:uppercase">
          <div class="hint">Pflichtfeld – wird für das MQTT-Topic gebraucht.</div>
        </div>
        <div class="field">
          <label for="code">LAN-Zugangscode</label>
          <input type="text" id="code" class="mono" placeholder="Leer lassen, um beizubehalten" maxlength="8">
          <div class="hint">Am Drucker unter: Einstellungen -&gt; Netzwerk -&gt; LAN-Modus.</div>
        </div>
      </div>
      <div class="field" style="margin-top:var(--sp-2)">
        <button type="button" class="btn btn-ghost btn-sm" id="lan_scanBtn" onclick="scanLan('lan')">Netzwerk durchsuchen</button>
        <select id="lan_devsel" onchange="pickLanDevice('lan')" style="display:none;margin-top:var(--sp-2);width:100%"></select>
        <div class="hint">Findet Drucker im selben WLAN und trägt Seriennummer und IP ein. Nur im selben Subnetz.</div>
      </div>
    </div>

    <div id="cloudFields" style="display:none;margin-top:var(--sp-3)">
      <div class="row">
        <div class="field">
          <label for="region">Server-Region</label>
          <!-- US and EU reach the same broker and the same API, so they are one
               choice here; either stored value keeps this option selected. -->
          <select id="region">
            <option value="us" %REGION_US%%REGION_EU%>Europa / Amerika</option>
            <option value="cn" %REGION_CN%>China (CN)</option>
          </select>
        </div>
        <div class="field">
          <label>Cloud-Status</label>
          <div class="hstack" style="height:36px;gap:var(--sp-3)">
            <span id="cloudStatus" style="font-size:13px;color:var(--text-mid)">%CLOUD_STATUS%</span>
            <button type="button" class="btn btn-danger btn-sm" id="cloudLogoutBtn" onclick="cloudLogout()" title="Entfernt Token, Konto-E-Mail und gespeichertes Passwort">Abmelden</button>
          </div>
        </div>
      </div>

)rawliteral"
#if HAS_CLOUD_LOGIN
R"rawliteral(
      <div class="field" style="margin-top:var(--sp-3)">
        <label for="cl_method">Konto-Zugang</label>
        <select id="cl_method" onchange="clSetAuthMethod(this.value)">
          <option value="signin">Mit Bambu-Konto anmelden</option>
          <option value="token">Zugangs-Token einfügen</option>
        </select>
      </div>

      <div id="cl_signinWrap" style="margin-top:var(--sp-3)">
        <p class="small text-dim" style="margin:0 0 var(--sp-3);line-height:1.6">Das Gerät meldet sich selbst an und holt den Token. Diese Seite läuft über unverschlüsseltes HTTP – was du hier eingibst, geht unverschlüsselt durchs Netzwerk. Nur in einem vertrauenswürdigen Netz nutzen.</p>

        <div class="seg" style="margin-bottom:var(--sp-3)">
          <button type="button" id="cl-mode-pass-btn" aria-pressed="true" onclick="clSetLoginMode('password')">Passwort</button>
          <button type="button" id="cl-mode-code-btn" aria-pressed="false" onclick="clSetLoginMode('code')">Code per E-Mail</button>
        </div>

        <div class="field">
          <label for="cl_email">E-Mail des Bambu-Kontos</label>
          <input type="email" id="cl_email" data-nodirty placeholder="du@beispiel.de" autocomplete="username">
        </div>

        <div id="cl_passWrap">
          <div class="field" style="margin-top:var(--sp-3)">
            <label for="cl_pass">Passwort</label>
            <input type="password" id="cl_pass" data-nodirty autocomplete="current-password">
          </div>
          <label class="hstack" style="gap:var(--sp-2);margin-top:var(--sp-2);font-size:12.5px;color:var(--text-mid)">
            <input type="checkbox" id="cl_savePass" data-nodirty>
            <span>Passwort merken, damit das Gerät den Token selbst erneuern kann. Klappt nur ohne Zwei-Faktor-Anmeldung – mit 2FA wird das Passwort verworfen und du meldest dich neu an, wenn der Token abläuft.</span>
          </label>
        </div>

        <div class="hstack" style="gap:var(--sp-3);margin-top:var(--sp-3);flex-wrap:wrap">
          <button type="button" class="btn btn-primary btn-sm" id="cl_signinBtn" onclick="cloudSignIn()">Anmelden</button>
          <span id="cl_loginMsg" class="small text-dim" role="status" aria-live="polite"></span>
        </div>

        <div id="cl_codeWrap" style="display:none;margin-top:var(--sp-3);padding:var(--sp-3);background:var(--bg-sub);border:1px solid var(--line-soft);border-radius:var(--radius-s)">
          <label for="cl_code" id="cl_codeLabel">Bestätigungscode</label>
          <div class="hstack" style="gap:var(--sp-3);margin-top:var(--sp-2);flex-wrap:wrap">
            <input type="text" id="cl_code" data-nodirty class="mono" inputmode="numeric" maxlength="8" style="max-width:140px" placeholder="000000">
            <button type="button" class="btn btn-primary btn-sm" onclick="cloudSubmitCode()">Bestätigen</button>
          </div>
        </div>
      </div>
)rawliteral"
#endif
R"rawliteral(
      <div id="cl_tokenWrap" style="margin-top:var(--sp-3)">
        <div class="banner">
          <span class="dot" style="background:var(--info)"></span>
          <div>
            <strong>Zugang per Token.</strong>
            <div class="small text-dim" style="margin-top:4px">Ein Token läuft nach etwa 90 Tagen ab, früher bei „überall abmelden“ oder Passwortänderung. Dann einfach einen neuen einfügen.</div>
          </div>
        </div>

        <details>
          <summary>So bekommst du den Zugangs-Token</summary>
          <div>
            <ol style="margin:0;padding-left:20px;font-size:12.5px;color:var(--text-mid);line-height:1.7">
              <li>Öffne <a href="https://bambulab.com" target="_blank" style="color:var(--accent)">bambulab.com</a> und melde dich an.</li>
              <li>Drücke <span class="mono" style="border:1px solid var(--line);border-radius:4px;padding:1px 5px;font-size:11px;background:var(--bg-sub)">F12</span>, um die Entwicklertools zu öffnen.</li>
              <li>Gehe zu <strong>Application</strong> (Chrome/Edge) bzw. <strong>Storage</strong> (Firefox).</li>
              <li>Klappe <strong>Cookies</strong> auf -&gt; klicke <strong>bambulab.com</strong>.</li>
              <li>Suche das Cookie <span class="mono">token</span> und kopiere seinen Wert.</li>
              <li>Unten einfügen und speichern.</li>
            </ol>
            <p style="margin:var(--sp-3) 0 0;font-size:12.5px;color:var(--text-mid);line-height:1.6">Das geht auch ohne Handarbeit: oben anmelden oder das <strong>Companion Tool</strong> einen Token vom PC senden lassen. <a href="https://keralots.github.io/BambuHelper/cloud-token.html" target="_blank" style="color:var(--accent)">Alle drei Wege Schritt für Schritt</a></p>
          </div>
        </details>

        <div class="field" style="margin-top:var(--sp-3)">
          <label for="cl_token">Zugangs-Token</label>
          <textarea id="cl_token" rows="3" placeholder="Bambu-Cloud-Token hier einfügen…"></textarea>
        </div>
      </div>

      <!-- The pickers come before the serial field on purpose: put them after it
           and people start typing a serial by hand without seeing them. -->
      <div class="field" style="margin-top:var(--sp-4)">
        <label>Drucker auswählen</label>
        <div class="hstack" style="gap:var(--sp-2);flex-wrap:wrap">
          <button type="button" class="btn btn-ghost btn-sm" id="cl_acctBtn" onclick="loadAccountPrinters()">Meine Drucker</button>
          <button type="button" class="btn btn-ghost btn-sm" id="cl_scanBtn" onclick="scanLan('cloud')">Netzwerk durchsuchen</button>
        </div>
        <select id="cl_acctsel" onchange="pickAccountPrinter()" style="display:none;margin-top:var(--sp-2);width:100%"></select>
        <select id="cl_devsel" onchange="pickLanDevice('cloud')" style="display:none;margin-top:var(--sp-2);width:100%"></select>
        <div class="hint"><strong>Meine Drucker</strong> listet alle Drucker deines Kontos – braucht einen gültigen Token oder eine Anmeldung. <strong>Netzwerk durchsuchen</strong> findet Drucker im selben WLAN. Eine Auswahl füllt die Felder unten aus.</div>
      </div>

      <div class="row" style="margin-top:var(--sp-3)">
        <div class="field">
          <label for="cl_serial">Seriennummer des Druckers</label>
          <input type="text" id="cl_serial" class="mono" value="%SERIAL%" placeholder="01P00A000000000" maxlength="19">
          <div class="hint">Muss exakt stimmen (GROSSBUCHSTABEN). Mit falscher Nummer verbindet es sich, zeigt aber keine Daten.</div>
        </div>
        <div class="field">
          <label for="cl_pname">Druckername</label>
          <input type="text" id="cl_pname" value="%PNAME%" placeholder="Mein Drucker" maxlength="23">
        </div>
      </div>
    </div>

    <div class="action-bar">
      <button type="button" class="btn btn-primary" onclick="savePrinter()">Drucker speichern</button>
      <button type="button" class="btn btn-danger" onclick="clearPrinter()">Drucker entfernen</button>
    </div>
  </div>

  <div class="card" data-gauges-only="fold">
    <div class="card-head">
      <div>
        <h3>Anzeigen-Raster</h3>
        <p id="glDesc">Anzeigen pro Drucker für den Stil „Anzeigen“. Beim Drucken erscheint immer das 2×3-Raster. Auf 240×320- und 320×480-Boards erscheinen die Zusatzreihen nur, wenn der passende Rastermodus (<em>Quer 8 Plätze</em> / <em>Hoch 9 Plätze</em>) aktiv ist unter <strong>Druckansicht</strong>. Das letzte Paar sind die zwei Anzeigen auf den Bildschirmen „Bereit“ und „Druck fertig“ – praktisch, um die Kammertemperatur beim Abkühlen zu sehen. Es wird nicht genutzt, wenn <em>Druckansicht nach Druckende behalten</em> aktiv ist, weil dann das Druckraster stehen bleibt. Setze einen Platz auf <em>Leer</em> , um ihn auszublenden.</p>
      </div>
      <button type="button" class="btn btn-ghost btn-sm" style="white-space:nowrap" onclick="resetGaugeLayout()">Auf Standard zurücksetzen</button>
    </div>
%AMSV_ROW%
    <div class="row-divider" style="margin-top:var(--sp-3)" id="topRowDivider">&#9650; Druckansicht – obere Reihe</div>
    <div class="gauge-grid">
      <div class="cell"><label>Oben links</label><select id="gs0" class="gauge-slot-sel"></select></div>
      <div class="cell"><label>Oben Mitte</label><select id="gs1" class="gauge-slot-sel"></select></div>
      <div class="cell"><label>Oben rechts</label><select id="gs2" class="gauge-slot-sel"></select></div>
    </div>
    <div id="bottomRowGroup">
      <div class="row-divider">&#9660; Druckansicht – untere Reihe</div>
      <div class="gauge-grid">
        <div class="cell"><label>Unten links</label><select id="gs3" class="gauge-slot-sel"></select></div>
        <div class="cell"><label>Unten Mitte</label><select id="gs4" class="gauge-slot-sel"></select></div>
        <div class="cell"><label>Unten rechts</label><select id="gs5" class="gauge-slot-sel"></select></div>
      </div>
    </div>
%EXTRAS_SECTIONS%
    <div class="row-divider" id="idlePairDivider">&#9670; Bereit / Druck fertig</div>
    <div class="gauge-grid">
      <div class="cell"><label>Linke Anzeige</label><select id="is0" class="gauge-slot-sel"></select></div>
      <div class="cell"><label>Rechte Anzeige</label><select id="is1" class="gauge-slot-sel"></select></div>
    </div>
    <div class="action-bar">
      <button type="button" class="btn btn-primary" onclick="saveGaugeLayout()">Raster speichern</button>
    </div>
  </div>

  <div class="card">
    <div class="card-head">
      <div>
        <h3>Kammerlicht</h3>
        <p>Kammerlicht dieses Druckers steuern. Die Automatik gilt pro Drucker, die Knöpfe schalten sofort. Klappt per LAN und Cloud (X1, P-Serie, H2). Bei zwei Lichtleisten (H2C/H2D) schalten beide gemeinsam.</p>
      </div>
      <span id="lightStateLbl" class="status-pill status-na">Licht: -</span>
    </div>
    <label class="check-row">
      <input type="checkbox" id="loff_fin" value="1">
      <label for="loff_fin">Nach erfolgreichem Druck ausschalten</label>
    </label>
    <label class="check-row">
      <input type="checkbox" id="loff_fail" value="1">
      <label for="loff_fail">Nach fehlgeschlagenem oder abgebrochenem Druck ausschalten</label>
    </label>
    <label class="check-row">
      <input type="checkbox" id="lon_start" value="1">
      <label for="lon_start">Bei Druckstart einschalten</label>
    </label>
    <div class="field"><label for="ldelay">Ausschaltverzögerung (für beide Aus-Regeln)</label>
      <div class="hstack"><input type="number" id="ldelay" min="0" max="60" value="5">
      <span class="text-dim small">Min. &middot; 0 = sofort</span></div>
    </div>
    <div class="action-bar">
      <button type="button" class="btn btn-ghost btn-sm" onclick="setLight('on')">Licht an</button>
      <button type="button" class="btn btn-ghost btn-sm" onclick="setLight('off')">Licht aus</button>
      <button type="button" class="btn btn-primary" onclick="saveLightConfig()">Licht speichern</button>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Druckerwechsel</h3><p>Wie das Gerät zwischen mehreren Druckern wechselt. Gilt für alle Plätze.</p></div></div>
    <div class="field">
      <label for="rotmode">Wechselmodus</label>
      <select id="rotmode">
        <option value="0" %RMODE_OFF%>Aus (nur gewählten Drucker zeigen)</option>
        <option value="1" %RMODE_AUTO%>Automatisch (alle verbundenen durchwechseln)</option>
        <option value="2" %RMODE_SMART%>Smart (druckende / trocknende bevorzugen)</option>
      </select>
      <div class="hint">Smart zeigt den Drucker, der gerade druckt oder trocknet. Gewechselt wird nur, wenn beide aktiv sind.</div>
    </div>
    <div class="field">
      <label for="rotinterval">Wechselintervall</label>
      <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="rotinterval" min="10" max="600" value="%ROT_INTERVAL%" style="max-width:120px"><span class="text-dim small">Sekunden</span></div>
    </div>
    <label class="check-row">
      <input type="checkbox" id="rotsplit" value="1" %ROT_SPLIT_CHK% onchange="toggleSetting('rotsplit',this.checked)">
      <label for="rotsplit">Geteilter Bildschirm, wenn zwei Drucker drucken</label>
    </label>
    <div class="help-text" style="padding-left:28px">Zeigt beide aktiven Drucker gleichzeitig (oben/unten) und ersetzt den Wechsel, solange zwei drucken oder trocknen.</div>
    <label class="check-row">
      <input type="checkbox" id="rotsplitf" value="1" %ROT_SPLITF_CHK% onchange="toggleSetting('rotsplitf',this.checked)">
      <label for="rotsplitf">Geteilten Bildschirm immer zeigen (Test)</label>
    </label>
    <div class="help-text" style="padding-left:28px">Erzwingt die geteilte Ansicht der ersten beiden Drucker, damit du das Layout ohne zwei laufende Drucke testen kannst.</div>
    <div class="action-bar">
      <button type="button" class="btn btn-primary" onclick="saveRotation()">Wechsel speichern</button>
    </div>
  </div>
</div>

<!-- ===== Section 2: Display ===== -->
<div class="section" id="sec-display" hidden>
  <div class="section-intro">
    <h2>Bildschirm</h2>
    <p>Ausrichtung, Helligkeit und was Taster oder Touchscreen tun.</p>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Ausrichtung</h3></div></div>
    <div class="field">
      <label for="rotation">Bildschirmdrehung</label>
      <select id="rotation">
        <option value="0" %ROT0%>0&deg; (Standard)</option>
        <option value="1" %ROT1%>90&deg;</option>
        <option value="2" %ROT2%>180&deg;</option>
        <option value="3" %ROT3%>270&deg;</option>
      </select>
    </div>
  </div>

  <div class="card" style="%BL_DISP%">
    <div class="card-head"><div><h3>Helligkeit</h3></div></div>
    <div class="field">
      <label class="hstack" style="justify-content:space-between" for="bright"><span>Helligkeit tagsüber</span><span class="mono text-dim" id="brightVal">%BRIGHT%</span></label>
      <input type="range" id="bright" min="10" max="255" step="5" value="%BRIGHT%"
             oninput="document.getElementById('brightVal').textContent=this.value;sendBrightness(this.value)">
    </div>
    <label class="check-row">
      <input type="checkbox" id="nighten" value="1" %NIGHTEN% onchange="document.getElementById('nightFields').style.display=this.checked?'block':'none';toggleSetting('nighten',this.checked)">
      <label for="nighten">Nachtmodus (zeitgesteuert dimmen)</label>
    </label>
    <div id="nightFields" style="display:%NIGHTDISP%;padding:var(--sp-3);background:var(--bg-sub);border:1px solid var(--line-soft);border-radius:var(--radius-s);margin-top:var(--sp-3)">
      <div class="row">
        <div class="field"><label for="nstart">Dimmen ab</label><select id="nstart">%NIGHT_START_OPTS%</select></div>
        <div class="field"><label for="nend">Dimmen bis</label><select id="nend">%NIGHT_END_OPTS%</select></div>
      </div>
      <div class="field" style="margin-bottom:0">
        <label class="hstack" style="justify-content:space-between" for="nbright"><span>Helligkeit nachts</span><span class="mono text-dim" id="nbrightVal">%NBRIGHT%</span></label>
        <input type="range" id="nbright" min="0" max="255" step="5" value="%NBRIGHT%"
               oninput="document.getElementById('nbrightVal').textContent=this.value">
        <div class="hint">Empfohlen: 20–50 für nachts. Braucht Zeitsynchronisierung (NTP).</div>
      </div>
    </div>
    <div class="field" style="margin-top:var(--sp-4)">
      <label class="hstack" style="justify-content:space-between" for="ssbright"><span>Helligkeit Bildschirmschoner</span><span class="mono text-dim" id="ssbrightVal">%SSBRIGHT%</span></label>
      <input type="range" id="ssbright" min="0" max="255" step="5" value="%SSBRIGHT%"
             oninput="document.getElementById('ssbrightVal').textContent=this.value">
      <div class="hint">Helligkeit bei Uhr/Bildschirmschoner. 0 schaltet die Beleuchtung aus.</div>
    </div>
  </div>

  <div class="card" id="gestCard">
    <div class="card-head"><div><h3>Taster- &amp; Touch-Gesten</h3><p>Was Tippen, Doppeltippen und Halten am Taster oder Touchscreen bewirken. Immer fest: Ist Doppeltippen auf „Steckdose schalten“ gesetzt, schaltet Halten bei „Drucker aus“ den Drucker ein, und der Bestätigungsbildschirm der Steckdose nimmt jeden Druck an.</p></div></div>
%GESTURE_ROWS%
  </div>
  <div class="card" id="gestOff" style="display:none">
    <div class="card-head"><div><h3>Taster- &amp; Touch-Gesten</h3><p>Braucht einen Taster oder Touchscreen. Wähle zuerst einen <strong>Taster-Typ</strong> unter <a href="#" onclick="loadSection('hardware');return false">Hardware</a>.</p></div></div>
  </div>

  <div class="action-bar" style="border:none;padding:0;margin:0">
    <button type="button" class="btn btn-primary" onclick="applyDisplay()">Anzeige-Einstellungen übernehmen</button>
  </div>
</div>

<div class="section" id="sec-printscreen" hidden>
  <div class="section-intro">
    <h2>Druckansicht</h2>
    <p>So sieht das Display beim Drucken aus: Stil, Inhalte und Farben.</p>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Stil</h3><p>Welche Ringanzeigen im Stil „Anzeigen“ erscheinen, stellst du pro Drucker ein unter <a href="#" onclick="loadSection('printer');return false">Drucker &rarr; Anzeigen-Raster</a>.</p></div></div>
%ROUND_SKIN_ROW%
%CARD_SKIN_ROW%
    <label class="check-row">
      <input type="checkbox" id="abar" value="1" %ABAR% onchange="toggleSetting('abar',this.checked)">
      <label for="abar">Animierter Fortschrittsbalken (Schimmer)</label>
    </label>
    <div class="field" data-gauges-only>
      <label for="timem">Zeitanzeige</label>
      <select id="timem" onchange="toggleSetting('timem',this.value)">
        <option value="0" %TIMEM0%>Fertig um (Standard) – „Fertig: 17:45“</option>
        <option value="1" %TIMEM1%>Restzeit – „Rest: 2h 05m“</option>
        <option value="2" %TIMEM2%>Beides – „17:45 &middot; 2h05m“</option>
      </select>
    </div>
    <label class="check-row" data-gauges-only>
      <input type="checkbox" id="fanmp" value="1" %FMP% onchange="toggleSetting('fanmp',this.checked)">
      <label for="fanmp">Lüfter-% wie am Drucker (10-%-Schritte)</label>
    </label>
    <label class="check-row" data-gauges-only>
      <input type="checkbox" id="hidelp" value="1" %HIDELP% onchange="toggleSetting('hidelp',this.checked);applyHideReadoutToPowerDM()">
      <label for="hidelp">Schicht-/Leistungszeile in der Statusleiste ausblenden</label>
    </label>
    <div class="help-text" style="padding-left:28px" data-gauges-only>Schafft Platz für den Filamentnamen. Sinnvoll, wenn Schicht oder Leistung schon als Anzeige zu sehen sind. Gilt nur für die Druckansicht.</div>
%AMSG_ROW%
%AMST_ROW%
  </div>

%EXTENDED_MODES_CARD%

  <div class="card">
    <div class="card-head"><div><h3>Skalen der Ringanzeigen</h3><p>Höchstwert jedes Rings. Kleinere Werte füllen den Ring im normalen Bereich weiter. Die Standards passen für jeden Bambu-Drucker.</p></div></div>
    <div class="field"><label for="noz_max">Düse Skalenende</label><div class="hstack" style="gap:var(--sp-2)"><input type="number" id="noz_max" min="100" max="400" value="%NOZ_MAX%" style="max-width:120px"><span class="text-dim small">&deg;C &middot; Standard 300</span></div></div>
    <div class="field"><label for="bed_max">Bett Skalenende</label><div class="hstack" style="gap:var(--sp-2)"><input type="number" id="bed_max" min="40" max="150" value="%BED_MAX%" style="max-width:120px"><span class="text-dim small">&deg;C &middot; Standard 120</span></div></div>
    <div class="field"><label for="cht_max">Kammer-/AMS-Temperatur Skalenende</label><div class="hstack" style="gap:var(--sp-2)"><input type="number" id="cht_max" min="30" max="120" value="%CHT_MAX%" style="max-width:120px"><span class="text-dim small">&deg;C &middot; Standard 60</span></div></div>
    <div class="field"><label for="pwr_max">Leistung Skalenende</label><div class="hstack" style="gap:var(--sp-2)"><input type="number" id="pwr_max" min="100" max="5000" step="50" value="%PWR_MAX%" style="max-width:120px"><span class="text-dim small">W &middot; Standard 1000</span></div></div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Verhalten der Anzeigen</h3><p>Wie die Temperaturringe animieren, plus optionale Warnfarbe, wenn es heiß wird.</p></div></div>
    <div class="field" data-gauges-only><label for="gsmooth">Glättung</label>
      <select id="gsmooth">
        <option value="0" %GSMOOTH_OFF%>Aus (sofort springen)</option>
        <option value="1" %GSMOOTH_SLOW%>Langsam (~2 s)</option>
        <option value="2" %GSMOOTH_NORM%>Normal (~1 s)</option>
        <option value="3" %GSMOOTH_FAST%>Schnell (~0,4 s)</option>
      </select>
      <span class="text-dim small">Standard Normal</span>
    </div>
    <div class="field"><label for="warn_thr">Warnschwelle</label>
      <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="warn_thr" min="0" max="100" step="5" value="%WARN_THR%" style="max-width:120px"><span class="text-dim small">% der Skala &middot; Standard 0 (aus)</span></div>
    </div>
    <div class="field"><label for="warn_clr">Warnfarbe</label>
      <div class="hstack"><input type="color" id="warn_clr" value="%WARN_CLR%"><span class="mono small text-dim">%WARN_CLR%</span><span class="text-dim small">&middot; Standard Rot</span></div>
    </div>
    <p class="hint">Düse, Bett und Kammer (samt Zahl) wechseln zur Warnfarbe, sobald der Wert diesen Anteil der Skala erreicht. Der Stil „Karten“ färbt seine Temperaturen genauso.</p>
  </div>


  <div class="card">
    <div class="card-head"><div><h3>Farben</h3><p>Wähle eine Vorlage oder färbe einzelne Anzeigen. Die Sammelwähler füllen nur das Formular – erst „Übernehmen“ speichert. Der Stil „Karten“ nutzt Hintergrund, Spur, Fortschrittsbalken, Fertig-Zeit, die Akzente unten, Tür und die Wertfarbe jeder Anzeige.</p></div></div>
      <div class="swatch-row">
        <button type="button" class="swatch" onclick="applyTheme('default')"><span class="blob" style="background:#00FF00"></span> Standard</button>
        <button type="button" class="swatch" onclick="applyTheme('mono_green')"><span class="blob" style="background:#7AC74F"></span> Mono Grün</button>
        <button type="button" class="swatch" onclick="applyTheme('neon')"><span class="blob" style="background:#FF36E5"></span> Neon</button>
        <button type="button" class="swatch" onclick="applyTheme('warm')"><span class="blob" style="background:#E0623A"></span> Warm</button>
        <button type="button" class="swatch" onclick="applyTheme('ocean')"><span class="blob" style="background:#2DB8C4"></span> Ozean</button>
        <button type="button" class="swatch" onclick="applyTheme('paper')"><span class="blob" style="background:#E8E8E8"></span> Papier</button>
        <button type="button" class="swatch" onclick="applyTheme('warmpaper')"><span class="blob" style="background:#E4E1DA"></span> Warmes Papier</button>
      </div>

      <div class="bulk-color-row">
        <label for="bulk_a"><span>Alle Ringe</span><input type="color" id="bulk_a" value="#00FF00" oninput="bulkSet('a',this.value)"></label>
        <label for="bulk_l"><span>Alle Beschriftungen</span><input type="color" id="bulk_l" value="#00FF00" oninput="bulkSet('l',this.value)"></label>
        <label for="bulk_v"><span>Alle Werte</span><input type="color" id="bulk_v" value="#FFFFFF" oninput="bulkSet('v',this.value)"></label>
      </div>

      <div class="bulk-color-row">
        <label for="clr_bg"><span>Hintergrund</span><input type="color" id="clr_bg" value="%CLR_BG%"></label>
        <label for="clr_track"><span>Spur</span><input type="color" id="clr_track" value="%CLR_TRACK%"></label>
        <label for="clr_pbar"><span>Fortschrittsbalken</span><input type="color" id="clr_pbar" value="%CLR_PBAR%"></label>
      </div>

      <label class="check-row">
        <input type="checkbox" id="slbl" value="1" %SLBL% onchange="toggleSetting('slbl',this.checked);applyLabelMaxlen()">
        <label for="slbl">Kleinere Beschriftungen (erlaubt längere Namen)</label>
      </label>
      <div class="help-text" style="padding-left:28px">Kleinere Schrift für alle Beschriftungen; Namen bis 12 statt 8 Zeichen. Lange Namen passen nur auf größere Displays – sonst wird gekürzt.</div>

      <div class="gauge-color-list">
        <div class="subhead">Feineinstellung pro Anzeige</div>
        <div class="gauge-color-row"><span class="name">Fortschritt</span><div class="alv"><span>Ring</span><input type="color" id="prg_a" value="%PRG_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="prg_l" value="%PRG_L%"></div><div class="alv"><span>Wert</span><input type="color" id="prg_v" value="%PRG_V%"></div><input type="text" class="lbl" id="prg_lbl" maxlength="12" value="%PRG_LBL%" placeholder="Fortschritt"></div>
        <div class="gauge-color-row"><span class="name">Düse</span><div class="alv"><span>Ring</span><input type="color" id="noz_a" value="%NOZ_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="noz_l" value="%NOZ_L%"></div><div class="alv"><span>Wert</span><input type="color" id="noz_v" value="%NOZ_V%"></div><input type="text" class="lbl" id="noz_lbl" maxlength="12" value="%NOZ_LBL%" placeholder="Düse"></div>
        <div class="gauge-color-row"><span class="name">Bett</span><div class="alv"><span>Ring</span><input type="color" id="bed_a" value="%BED_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="bed_l" value="%BED_L%"></div><div class="alv"><span>Wert</span><input type="color" id="bed_v" value="%BED_V%"></div><input type="text" class="lbl" id="bed_lbl" maxlength="12" value="%BED_LBL%" placeholder="Bett"></div>
        <div class="gauge-color-row"><span class="name">Bauteillüfter</span><div class="alv"><span>Ring</span><input type="color" id="pfn_a" value="%PFN_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="pfn_l" value="%PFN_L%"></div><div class="alv"><span>Wert</span><input type="color" id="pfn_v" value="%PFN_V%"></div><input type="text" class="lbl" id="pfn_lbl" maxlength="12" value="%PFN_LBL%" placeholder="Bauteil"></div>
        <div class="gauge-color-row"><span class="name">Zusatzlüfter</span><div class="alv"><span>Ring</span><input type="color" id="afn_a" value="%AFN_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="afn_l" value="%AFN_L%"></div><div class="alv"><span>Wert</span><input type="color" id="afn_v" value="%AFN_V%"></div><input type="text" class="lbl" id="afn_lbl" maxlength="12" value="%AFN_LBL%" placeholder="Zusatz"></div>
        <div class="gauge-color-row gauge-x2d"><span class="name">Zusatzlüfter rechts</span><div class="alv"><span>Ring</span><input type="color" id="afr_a" value="%AFR_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="afr_l" value="%AFR_L%"></div><div class="alv"><span>Wert</span><input type="color" id="afr_v" value="%AFR_V%"></div><input type="text" class="lbl" id="afr_lbl" maxlength="12" value="%AFR_LBL%" placeholder="R.Zus"></div>
        <div class="gauge-color-row"><span class="name">Kammerlüfter</span><div class="alv"><span>Ring</span><input type="color" id="cfn_a" value="%CFN_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="cfn_l" value="%CFN_L%"></div><div class="alv"><span>Wert</span><input type="color" id="cfn_v" value="%CFN_V%"></div><input type="text" class="lbl" id="cfn_lbl" maxlength="12" value="%CFN_LBL%" placeholder="Kammer"></div>
        <div class="gauge-color-row"><span class="name">Abluftlüfter</span><div class="alv"><span>Ring</span><input type="color" id="exh_a" value="%EXH_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="exh_l" value="%EXH_L%"></div><div class="alv"><span>Wert</span><input type="color" id="exh_v" value="%EXH_V%"></div><input type="text" class="lbl" id="exh_lbl" maxlength="12" value="%EXH_LBL%" placeholder="Abluft"></div>
        <div class="gauge-color-row"><span class="name">Kammertemperatur</span><div class="alv"><span>Ring</span><input type="color" id="cht_a" value="%CHT_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="cht_l" value="%CHT_L%"></div><div class="alv"><span>Wert</span><input type="color" id="cht_v" value="%CHT_V%"></div><input type="text" class="lbl" id="cht_lbl" maxlength="12" value="%CHT_LBL%" placeholder="Kammer"></div>
        <div class="gauge-color-row"><span class="name">Hotend-Lüfter</span><div class="alv"><span>Ring</span><input type="color" id="hbk_a" value="%HBK_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="hbk_l" value="%HBK_L%"></div><div class="alv"><span>Wert</span><input type="color" id="hbk_v" value="%HBK_V%"></div><input type="text" class="lbl" id="hbk_lbl" maxlength="12" value="%HBK_LBL%" placeholder="Hotend"></div>
        <div class="gauge-color-row"><span class="name">Leistung</span><div class="alv"><span>Ring</span><input type="color" id="pwr_a" value="%PWR_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="pwr_l" value="%PWR_L%"></div><div class="alv"><span>Wert</span><input type="color" id="pwr_v" value="%PWR_V%"></div><input type="text" class="lbl" id="pwr_lbl" maxlength="12" value="%PWR_LBL%" placeholder="Leistung"></div>
        <div class="gauge-color-row"><span class="name">Schicht</span><div class="alv"><span>Ring</span><input type="color" id="lyr_a" value="%LYR_A%"></div><div class="alv"><span>Beschriftung</span><input type="color" id="lyr_l" value="%LYR_L%"></div><div class="alv"><span>Wert</span><input type="color" id="lyr_v" value="%LYR_V%"></div><input type="text" class="lbl" id="lyr_lbl" maxlength="12" value="%LYR_LBL%" placeholder="Schicht"></div>
        <div class="gauge-label-row"><span class="name">Uhr</span><input type="text" class="lbl" id="clk_lbl" maxlength="12" value="%CLK_LBL%" placeholder="Uhr"></div>
        <div class="gauge-label-row"><span class="name">AMS</span><input type="text" class="lbl" id="ams_lbl" maxlength="12" value="%AMS_LBL%" placeholder="AMS" title="Erscheint als 'Name 1'..'Name 4'"></div>
        <div class="gauge-label-row"><span class="name">Düse R</span><input type="text" class="lbl" id="nzr_lbl" maxlength="12" value="%NZR_LBL%" placeholder="Düse R" title="Doppeldüse rechts; leer = Düsenname + R"></div>
        <div class="gauge-label-row"><span class="name">Düse L</span><input type="text" class="lbl" id="nzl_lbl" maxlength="12" value="%NZL_LBL%" placeholder="Düse L" title="Doppeldüse links; leer = Düsenname + L"></div>
        <div class="gauge-color-row door-color-row"><span class="name">Tür</span><div class="alv"><span>Geschlossen</span><input type="color" id="clr_dorc" value="%CLR_DORC%"></div><div class="alv"><span>Öffne</span><input type="color" id="clr_doro" value="%CLR_DORO%"></div><input type="text" class="lbl" id="dor_lbl" maxlength="12" value="%DOR_LBL%" placeholder="leer = nur Symbol" title="Tür-Text in der Statusleiste. Leer = nur Schloss-Symbol."></div>
      </div>

      <!-- Screen text that belongs to no gauge. Kept as its own list so the
           label rows above keep their :last-child border rule. Warning, pause
           and error colors are deliberately absent - an alert must not be
           paintable in a reassuring color. -->
      <div class="gauge-color-list">
        <div class="subhead">Akzentfarben</div>
        <div class="accent-color-row"><span class="name">Fertig-Zeit</span><span class="hint">Zeile „Fertig um / Rest“ auf allen Bildschirmen</span><input type="color" id="clr_eta" value="%CLR_ETA%"></div>
        <div class="accent-color-row"><span class="name">Druck fertig</span><span class="hint">Überschrift und Haken auf dem Fertig-Bildschirm</span><input type="color" id="clr_fin" value="%CLR_FIN%"></div>
        <div class="accent-color-row"><span class="name">Status OK</span><span class="hint">Status-Plakette (Druckt/Bereit/Fertig) und Verbindungspunkt</span><input type="color" id="clr_stok" value="%CLR_STOK%"></div>
        <div class="accent-color-row"><span class="name">Druckername</span><span class="hint">Überschrift „Bereit“ und jede Kopfzeile</span><input type="color" id="clr_pname" value="%CLR_PNAME%"></div>
        <div class="accent-color-row"><span class="name">Text</span><span class="hint">Werte, Dateiname, Schichtzahl</span><input type="color" id="clr_txt" value="%CLR_TXT%"></div>
        <div class="accent-color-row"><span class="name">Gedämpfter Text</span><span class="hint">Nebenzeilen und Platzhalter ohne Wert</span><input type="color" id="clr_txtd" value="%CLR_TXTD%"></div>
      </div>

      <div class="action-bar">
        <button type="button" class="btn btn-ghost btn-sm" onclick="randomGaugeColors()">Zufällig</button>
        <button type="button" class="btn btn-ghost btn-sm" onclick="resetGaugeColors()">Standard wiederherstellen</button>
        <button type="button" class="btn btn-ghost btn-sm" onclick="clearGaugeLabels()">Beschriftungen leeren</button>
      </div>
  </div>

  <div class="action-bar" style="border:none;padding:0;margin:0">
    <button type="button" class="btn btn-primary" onclick="applyDisplay()">Anzeige-Einstellungen übernehmen</button>
  </div>
</div>

<div class="section" id="sec-afterprint" hidden>
  <div class="section-intro">
    <h2>Ruhezustand &amp; Uhr</h2>
    <p>Was nach dem Druck passiert: Fertig-Bildschirm, Randleuchten, Uhr und Ruhezustand.</p>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Fertig-Bildschirm &amp; Ruhezustand</h3><p>Wann das Display zur Uhr wechselt oder sich ausschaltet. Gilt nach dem Druck und immer, wenn nichts passiert.</p></div></div>
    <label class="check-row">
      <input type="checkbox" id="keepon" value="1" %KEEPON% onchange="toggleSetting('keepon',this.checked);toggleAfterPrint()">
      <label for="keepon">Bildschirmschoner aus (Display immer an)</label>
    </label>
    <div class="help-text" style="padding-left:28px">Keine Uhr, kein Ruhezustand – die Druckeranzeige bleibt. Für Boards ohne Taster oder Touchscreen zum Aufwecken.</div>
    <div id="afterPrintWrap" style="display:%AP_WRAP_DISP%">
    <div class="field">
      <label for="afterprint">Wenn der Druck fertig ist</label>
      <select id="afterprint" onchange="toggleAfterPrint()">
        <option value="0" %AP_CLOCK0%>Sofort zur Uhr wechseln</option>
        <option value="1" %AP_F1%>Fertig-Bildschirm 1 Minute zeigen</option>
        <option value="3" %AP_F3%>Fertig-Bildschirm 3 Minuten zeigen</option>
        <option value="5" %AP_F5%>Fertig-Bildschirm 5 Minuten zeigen</option>
        <option value="10" %AP_F10%>Fertig-Bildschirm 10 Minuten zeigen</option>
        <option value="custom" %AP_CUSTOM%>Eigene Dauer</option>
      </select>
    </div>
    <div id="customMinsWrap" class="field" style="display:%CUSTOM_DISP%">
      <label for="fmins">Minuten</label>
      <input type="number" id="fmins" min="1" max="999" value="%FMINS%" style="max-width:120px">
    </div>
    <div id="afterFinWrap" class="field">
      <label for="afterfin">Nach dem Fertig-Bildschirm</label>
      <select id="afterfin" onchange="toggleAfterPrint()">
        <option value="clock" %AF_CLOCK%>Uhr anzeigen</option>
        <option value="off" %AF_OFF%>Display und LED ausschalten</option>
      </select>
      <div class="hint">Zum Aufwecken braucht es einen Taster oder Touchscreen. Ein neuer Druck weckt es automatisch.</div>
    </div>
    </div>
    <label class="check-row">
      <input type="checkbox" id="dack" value="1" %DACK% onchange="toggleSetting('dack',this.checked)">
      <label for="dack">Erst nach Türöffnung herunterzählen</label>
    </label>
    <label class="check-row">
      <input type="checkbox" id="fintm" value="1" %FINTM% onchange="toggleSetting('fintm',this.checked)">
      <label for="fintm">Uhrzeit des Druckendes auf dem Fertig-Bildschirm zeigen</label>
    </label>
    <div class="help-text" style="padding-left:28px">Ergänzt die Uhrzeit des Druckendes, z. B. <span class="mono">Druck fertig! @ 14:32</span>. Auf 240 px breiten Displays wird die längere Zeile kleiner – ausschalten, um die Überschrift groß zu halten.</div>
    <label class="check-row">
      <input type="checkbox" id="kps" value="1" %KPS% onchange="toggleSetting('kps',this.checked)">
      <label for="kps">Druckansicht nach Druckende behalten</label>
    </label>
    <div class="help-text" style="padding-left:28px">Statistik des letzten Drucks statt Fertig-Bildschirm zeigen. Der Trocknungsbildschirm hat Vorrang.</div>
  </div>

  <div class="card" style="%GLOW_DISP%">
    <div class="card-head"><div><h3>Randleuchten</h3></div></div>
      <div class="field">
        <label for="glowm">Leuchteffekt am Rand</label>
        <select id="glowm" onchange="toggleGlowFields();toggleSetting('glowm',this.value)">
          <option value="0" %GLOWM0%>Aus</option>
          <option value="1" %GLOWM1%>Eine Farbe</option>
          <option value="2" %GLOWM2%>Regenbogen</option>
        </select>
        <div class="hint">Animiertes Licht am Bildschirmrand, wenn ein Druck fertig ist. Ein fehlgeschlagener Druck leuchtet immer rot.</div>
      </div>
      <div id="glowFields" style="display:%GLOWF_DISP%">
        <div class="field" id="glowClrWrap" style="display:%GLOWC_DISP%">
          <label for="glow_clr">Leuchtfarbe</label>
          <input type="color" id="glow_clr" value="%GLOW_CLR%">
        </div>
        <div class="field">
          <label for="glows">Animation</label>
          <select id="glows" onchange="toggleSetting('glows',this.value)">
            <option value="0" %GLOWS0%>Lauflicht (wandert um den Rand)</option>
            <option value="1" %GLOWS1%>Pulsieren (ganzer Rand atmet)</option>
            <option value="2" %GLOWS2%>Sturm (flackernde Splitter)</option>
          </select>
        </div>
        <div class="field">
          <label for="glowd">Dauer</label>
          <select id="glowd" onchange="toggleSetting('glowd',this.value)">
            <option value="0" %GLOWD0%>Eine Minute</option>
            <option value="1" %GLOWD1%>Bis bestätigt (Taster, Touch oder Tür)</option>
            <option value="2" %GLOWD2%>Eine Minute + kurze Erinnerung alle 5 Minuten</option>
          </select>
        </div>
        <button type="button" class="btn btn-ghost btn-sm" onclick="glowTestNow()">Effekt am Gerät testen (5 s)</button>
      </div>
  </div>


  <div class="card">
    <div class="card-head"><div><h3>Uhr</h3><p>Zeitzone, Format und Farbe der Uhr.</p></div></div>
      <div class="field">
        <label for="tz">Zeitzone (Sommerzeit automatisch)</label>
        <select id="tz"></select>
      </div>
      <label class="check-row">
        <input type="checkbox" id="use24h" value="1" %USE24H% onchange="toggleSetting('use24h',this.checked)">
        <label for="use24h">24-Stunden-Format</label>
      </label>
      <div class="field" style="margin-top:var(--sp-3)">
        <label for="datefmt">Datumsformat</label>
        <select id="datefmt">
          <option value="0" %DATEFMT0%>DD.MM.YYYY (31.12.2025)</option>
          <option value="1" %DATEFMT1%>DD-MM-YYYY (31-12-2025)</option>
          <option value="2" %DATEFMT2%>MM/DD/YYYY (12/31/2025)</option>
          <option value="3" %DATEFMT3%>YYYY-MM-DD (2025-12-31)</option>
          <option value="4" %DATEFMT4%>TT MMM JJJJ (31 Dez 2025)</option>
          <option value="5" %DATEFMT5%>MMM TT, JJJJ (Dez 31, 2025)</option>
        </select>
      </div>
      <div class="row">
        <div class="field">
          <label for="clk_time">Farbe Uhrzeit</label>
          <div class="hstack"><input type="color" id="clk_time" value="%CLK_TIME%"><span class="mono small text-dim">%CLK_TIME%</span></div>
        </div>
        <div class="field">
          <label for="clk_date">Farbe Datum</label>
          <div class="hstack"><input type="color" id="clk_date" value="%CLK_DATE%"><span class="mono small text-dim">%CLK_DATE%</span></div>
        </div>
      </div>
      <div class="field">
        <label for="clk_size">Größe Uhrzeit</label>
        <select id="clk_size">
          <option value="0" %CLKSZ0%>Automatisch (Standard)</option>
          <option value="1" %CLKSZ1%>Normal</option>
          <option value="2" %CLKSZ2%>Mittel</option>
          <option value="3" %CLKSZ3%>Groß (kleiner, wenn zu schmal)</option>
        </select>
      </div>
      <div class="field">
        <label for="clk_dsize">Größe Datum</label>
        <select id="clk_dsize">
          <option value="0" %CLKDS0%>Automatisch (wie Uhrzeit)</option>
          <option value="1" %CLKDS1%>Normal</option>
          <option value="2" %CLKDS2%>Mittel</option>
          <option value="3" %CLKDS3%>Groß (kleiner, wenn zu breit)</option>
        </select>
      </div>
      <label class="check-row">
        <input type="checkbox" id="clk_hidedate" value="1" %CLK_HIDEDATE% onchange="toggleSetting('clkhd',this.checked)">
        <label for="clk_hidedate">Datum ausblenden (nur Uhrzeit)</label>
      </label>
    <label class="check-row" id="pong-row" style="%PONG_DISP%">
      <input type="checkbox" id="pong" value="1" %PONG% onchange="toggleSetting('pong',this.checked)">
      <label for="pong">Breakout-Uhr (Spiel als Bildschirmschoner)</label>
    </label>
    <div class="help-text" style="padding-left:28px">Ohne Taster wird immer die Uhr gezeigt statt das Display auszuschalten.</div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Infos auf der Uhr</h3><p>Zeigt Name und LAN-IP jedes Druckers klein unten auf der Uhr. Praktisch bei mehreren Geräten nebeneinander.</p></div></div>
    <label class="check-row">
      <input type="checkbox" id="clkinfo" value="1" %CLK_INFO% onchange="toggleSetting('clkinfo',this.checked)">
      <label for="clkinfo">Druckername &amp; IP auf der Uhr zeigen</label>
    </label>
  </div>

  <div class="action-bar" style="border:none;padding:0;margin:0">
    <button type="button" class="btn btn-primary" onclick="applyDisplay()">Anzeige-Einstellungen übernehmen</button>
  </div>
</div>


)rawliteral";

#if HAS_HMS_WEB_UI
static const char PAGE_HTML_ERRORS[] PROGMEM = R"rawliteral(
<!-- ===== Section 3: Printer Errors ===== -->
<div class="section" id="sec-errors" hidden>
  <div class="section-intro">
    <h2>Druckerfehler</h2>
    <p>Was das Gerät tut, wenn der Drucker einen HMS-Code oder Druckfehler meldet. Gilt für alle Drucker.</p>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Aktuell gemeldet</h3><p>Alles, was die Drucker gerade melden, auch Dauer-Codes ohne Alarm. Codes ohne Bambu-Beschreibung fehlen, wie am Drucker und in Bambu Studio.</p></div></div>
    <div class="card-body"><div id="hmsLive"><span class="text-dim">Lädt…</span></div></div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Meldung</h3><p>Ein aktiver Fehler ersetzt die Status-Plakette durch ein rotes ERR. Tippen zeigt die Details.</p></div></div>
    <div class="card-body">
      <label class="check-row">
        <input type="checkbox" id="hmsen" value="1" %HMS_EN% onchange="toggleSetting('hmsen',this.checked);toggleHmsFields()">
        <label for="hmsen">Druckerfehler melden</label>
      </label>
      <div class="help-text" style="padding-left:28px">Aus blendet Plakette, Fehlerbildschirm und alle Alarme unten aus.</div>

      <div id="hmsFields" style="display:%HMS_DISP%">
        <label class="check-row" style="margin-top:var(--sp-3)">
          <input type="checkbox" id="hmssev" value="1" %HMS_SEV% onchange="toggleSetting('hmssev',this.checked)">
          <label for="hmssev">Auch unwichtige Codes</label>
        </label>
        <div class="help-text" style="padding-left:28px">Aus zeigt nur schwere Fehler. An ergänzt die üblichen Hinweise. Codes, die beim Verbinden schon aktiv sind, lösen nie Alarm aus.</div>

        <div class="field" style="margin-top:var(--sp-4)">
          <label for="hmsauto">Fehlerbildschirm automatisch zeigen</label>
          <select id="hmsauto" onchange="toggleSetting('hmsauto',this.value)">
            <option value="0" %HMSA0%>Nie – nur Plakette</option>
            <option value="1" %HMSA1%>Kurz, dann zurück</option>
            <option value="2" %HMSA2%>Bis bestätigt (Taster oder Touch)</option>
          </select>
        </div>

        <!-- The check-rows are siblings of the caption, not children of the
             .field: ".field > label" forces display:block and would break the
             check-row flex layout, dropping each caption under its box. -->
        <div class="field" style="margin:var(--sp-4) 0 0"><label>Alarm bei neuem Fehler</label></div>
        <label class="check-row">
          <input type="checkbox" id="hmsm0" value="1" %HMSM0% onchange="applyHmsMask()">
          <label for="hmsm0">Randleuchten</label>
        </label>
        <label class="check-row">
          <input type="checkbox" id="hmsm1" value="1" %HMSM1% onchange="applyHmsMask()">
          <label for="hmsm1">Summer</label>
        </label>
        <label class="check-row">
          <input type="checkbox" id="hmsm2" value="1" %HMSM2% onchange="applyHmsMask()">
          <label for="hmsm2">Status-LED</label>
        </label>
        <label class="check-row">
          <input type="checkbox" id="hmsm3" value="1" %HMSM3% onchange="applyHmsMask()">
          <label for="hmsm3">Schlafendes Display wecken</label>
        </label>
        <div class="hint" style="padding-left:28px">Ohne „Wecken“ erscheint der Fehlerbildschirm nicht von selbst, solange das Display schläft – die Plakette siehst du, wenn du es weckst.</div>

        <!-- Hidden on boards that carry the sentence table: there is nothing to
             look up, so the switch would do nothing. -->
        <div id="hmsOnlRow" style="display:%HMS_ONL_DISP%">
          <div class="field" style="margin:var(--sp-4) 0 0"><label>Fehlertext</label></div>
          <label class="check-row">
            <input type="checkbox" id="hmsonl" value="1" %HMS_ONL% onchange="toggleSetting('hmsonl',this.checked);hmsLookupChanged()">
            <label for="hmsonl">Fehlertext auf dieser Seite nachschlagen</label>
          </label>
          <div class="help-text" style="padding-left:28px">Dieses Board hat keinen Platz für HMS-Fehlertexte. Wenn aktiv, holt <strong>dein Browser</strong> (nie das Gerät) sie einmal pro Besuch von keralots.github.io. Aus zeigt weiterhin Code, Schwere, Modul und Wiki-Link.</div>
        </div>
      </div>
    </div>
  </div>
</div>

)rawliteral";
#endif  // HAS_HMS_WEB_UI

static const char PAGE_HTML_2[] PROGMEM = R"rawliteral(
<!-- ===== Section 4: Hardware ===== -->
<div class="section" id="sec-hardware" hidden>
  <div class="section-intro">
    <h2>Hardware</h2>
    <p>Einstellungen fürs Board: Display, Taster, Summer und LED. Was angeboten wird, hängt vom Gerät ab.</p>
  </div>

  <div class="card" style="%PANEL_CARD_DISP%">
    <div class="card-head"><div><h3>Display-Panel</h3><p>Korrekturen für Panel-Varianten. Nur ändern, wenn das Bild falsch aussieht.</p></div></div>
%INVCOL_ROW%
%CYD_PANEL_ROW%
%BLPIN_ROW%
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Externer Taster</h3><p>Optionaler Taster. Wechselt zwischen Druckern und weckt das Display.</p></div></div>
    <div class="field">
      <label for="btntype">Taster-Typ</label>
      <select id="btntype" onchange="toggleBtnPin()">
        <option value="0" %BTN_OFF%>Aus</option>
        <option value="1" %BTN_PUSH%>Drucktaster (aktiv LOW)</option>
        <option value="2" %BTN_TOUCH%>TTP223 Touch (aktiv HIGH)</option>
        <option value="3" %BTN_SCREEN%>Touchscreen</option>
      </select>
    </div>
    <div class="field" id="btnPinRow">
      <label for="btnpin">GPIO-Pin Taster</label>
      <input type="number" id="btnpin" class="mono" min="1" max="48" value="%BTN_PIN%" style="max-width:120px">
    </div>
%TOUCH_TEST_ROW%
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Summer</h3><p>Passiver Summer. Piept bei Druckende und Fehlern.</p></div></div>
    <div class="field">
      <label for="buzzen">Summer</label>
      <select id="buzzen" onchange="toggleBuzPin()">
        <option value="0" %BUZ_OFF%>Aus</option>
        <option value="1" %BUZ_ON%>An</option>
      </select>
    </div>
    <div id="buzFields" style="display:none">
      <div class="field" id="buzPinRow">
        <label for="buzpin">GPIO-Pin Summer</label>
        <input type="number" id="buzpin" class="mono" min="1" max="48" value="%BUZ_PIN%" style="max-width:120px">
      </div>
      <div id="buzFixedAudioInfo" class="help-text" style="display:none">Eingebauter Lautsprecher. Kein GPIO nötig.</div>
      <div class="field">
        <label>Ruhezeit (optional)</label>
        <div class="hstack" style="gap:var(--sp-2)">
          <input type="number" id="buzqs" class="mono" min="0" max="23" value="%BUZ_QS%" style="max-width:70px" placeholder="22">
          <span class="text-dim small">bis</span>
          <input type="number" id="buzqe" class="mono" min="0" max="23" value="%BUZ_QE%" style="max-width:70px" placeholder="7">
          <span class="text-dim small">(0–0 = aus)</span>
        </div>
      </div>
      <label class="check-row" id="buzClickRow" style="display:none">
        <input type="checkbox" id="buzclick" %BUZ_CLICK%>
        <label for="buzclick">Klickton beim Tastendruck</label>
      </label>
      <label class="check-row">
        <input type="checkbox" id="buzbeden" %BUZ_BED_ALERT%>
        <label for="buzbeden">Ton, wenn das Bett nach dem Druck abgekühlt ist</label>
      </label>
      <div class="field" id="buzBedTempRow">
        <label for="buzbedtemp">Abkühl-Schwelle</label>
        <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="buzbedtemp" class="mono" min="20" max="80" value="%BUZ_BED_TEMP%" style="max-width:90px"><span class="text-dim small">&deg;C</span></div>
      </div>
      <button type="button" id="buzTestBtn" class="btn btn-ghost btn-sm" onclick="testBuzzer()">Fertig-Ton testen</button>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Status-LED</h3><p>Eine per PWM gedimmte LED über NPN-Transistor oder MOSFET, eine RGB-LED mit drei Pins oder ein WS2812-Pixel. CYD: GPIO 22 am Stecker P3.</p></div></div>
    <div class="field">
      <label for="leden">Status-LED</label>
      <select id="leden" onchange="toggleLed();ledPreviewSend()">
        <option value="0" %LED_OFF%>Aus</option>
        <option value="1" %LED_ON%>An</option>
      </select>
    </div>
    <div id="ledFields" style="display:none">
      <div class="field">
        <label for="leddrv">Anschluss</label>
        <select id="leddrv" onchange="toggleLed();ledPreviewSend()">
          <option value="0" %LED_DRV_S%>Einfarbig (ein Pin)</option>
          <option value="1" %LED_DRV_R%>RGB-LED (drei Pins)</option>
          %LED_DRV_PIXEL_OPT%
        </select>
      </div>
      <div class="row">
        <div class="field">
          <label for="ledpin"><span id="ledpinLbl">GPIO-Pin LED</span></label>
          <input type="number" id="ledpin" class="mono" min="1" max="48" value="%LED_PIN%" onchange="ledPreviewSend()" style="max-width:120px">
        </div>
        <div class="field">
          <label class="hstack" style="justify-content:space-between" for="ledbr"><span>Helligkeit</span><span class="mono text-dim" id="ledbrVal">%LED_BR%</span></label>
          <input type="range" id="ledbr" min="0" max="255" step="5" value="%LED_BR%"
                 oninput="document.getElementById('ledbrVal').textContent=this.value;ledPreviewSend()">
        </div>
      </div>
      <div class="row" id="ledRgbPins" style="display:none">
        <div class="field">
          <label for="ledping">GPIO-Pin Grün</label>
          <input type="number" id="ledping" class="mono" min="1" max="48" value="%LED_PIN_G%" onchange="ledPreviewSend()" style="max-width:120px">
        </div>
        <div class="field">
          <label for="ledpinb">GPIO-Pin Blau</label>
          <input type="number" id="ledpinb" class="mono" min="1" max="48" value="%LED_PIN_B%" onchange="ledPreviewSend()" style="max-width:120px">
        </div>
      </div>
      <label class="check-row" id="ledAnodeRow" style="display:none">
        <input type="checkbox" id="ledanode" %LED_ANODE% onchange="ledPreviewSend()">
        <label for="ledanode">Gemeinsame Anode (an 3V3 – anhaken, wenn die Farben vertauscht sind)</label>
      </label>
%LED_ONBOARD_ROW%
      <div id="ledColors" style="display:none">
        <details open>
          <summary>Farbe je Druckerstatus</summary>
          <div class="row">
            <div class="field"><label for="ledcidl">Leerlauf</label><input type="color" id="ledcidl" value="%LED_C_IDLE%" oninput="ledPreviewSend(this.value)"></div>
            <div class="field"><label for="ledcprn">Druckt</label><input type="color" id="ledcprn" value="%LED_C_PRINT%" oninput="ledPreviewSend(this.value)"></div>
          </div>
          <div class="row">
            <div class="field"><label for="ledcpau">Pausiert</label><input type="color" id="ledcpau" value="%LED_C_PAUSE%" oninput="ledPreviewSend(this.value)"></div>
            <div class="field"><label for="ledcfin">Fertig</label><input type="color" id="ledcfin" value="%LED_C_FIN%" oninput="ledPreviewSend(this.value)"></div>
          </div>
          <div class="field"><label for="ledcerr">Fehler</label><input type="color" id="ledcerr" value="%LED_C_ERR%" oninput="ledPreviewSend(this.value)"></div>
        </details>
      </div>
      <details open>
        <summary>Effekt bei Druckende</summary>
        <div>
          <div class="row">
            <div class="field">
              <label for="ledfxmd">Effekt</label>
              <select id="ledfxmd" onchange="toggleLedFx()">
                <option value="0" %LED_FX_OFF%>Aus</option>
                <option value="1" %LED_FX_BREATH%>Atmen</option>
                <option value="2" %LED_FX_HB%>Herzschlag</option>
              </select>
            </div>
            <div class="field" id="ledFxParams">
              <label for="ledfxsec">Dauer (5–600 Sekunden)</label>
              <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="ledfxsec" min="5" max="600" value="%LED_FX_SEC%" style="max-width:120px"><span class="text-dim small">Sekunden</span></div>
            </div>
          </div>
          <div class="field">
            <label class="hstack" style="justify-content:space-between" for="ledfxbr"><span>Maximale Helligkeit</span><span class="mono text-dim" id="ledfxbrVal">%LED_FX_BR%</span></label>
            <input type="range" id="ledfxbr" min="0" max="255" step="5" value="%LED_FX_BR%"
                   oninput="document.getElementById('ledfxbrVal').textContent=this.value">
          </div>
          <button type="button" class="btn btn-ghost btn-sm" onclick="ledTestEffect()">Effekt testen</button>
        </div>
      </details>
      <label class="check-row" style="margin-top:var(--sp-3)">
        <input type="checkbox" id="ledauto" %LED_AUTO%>
        <label for="ledauto">LED nur beim Drucken an</label>
      </label>
      <label class="check-row">
        <input type="checkbox" id="ledpause" %LED_PAUSE%>
        <label for="ledpause">Langsam pulsieren bei Pause</label>
      </label>
      <label class="check-row">
        <input type="checkbox" id="lederr" %LED_ERR% onchange="toggleLedErr()">
        <label for="lederr">Schnell blitzen bei Fehler</label>
      </label>
      <div class="field" id="ledErrParams" style="margin-top:var(--sp-2)">
        <label for="lederrsec">Blitzen automatisch aus (0 = nie, sonst 5–600 Sekunden)</label>
        <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="lederrsec" min="0" max="600" value="%LED_ERR_SEC%" style="max-width:120px"><span class="text-dim small">Sekunden</span></div>
      </div>
      <label class="check-row">
        <input type="checkbox" id="lednight" %LED_NIGHT%>
        <label for="lednight">LED im Nachtmodus aus</label>
      </label>
    </div>
  </div>

%BAT_TOGGLE_ROW%

  <div class="card">
    <div class="card-head">
      <div><h3>Erkannte Hardware</h3></div>
      <span class="mono small text-dim">%BOARD%</span>
    </div>
    <dl class="kv" id="hwInfo">
      <dt>Board</dt><dd>%BOARD_NAME%</dd>
      <dt>Display</dt><dd>%BOARD_PANEL%</dd>
      <dt>Freier RAM</dt><dd id="hwHeap">-</dd>
      <dt>Flash</dt><dd id="hwFlash">-</dd>
      <dt>PSRAM</dt><dd id="hwPsram">-</dd>
      <dt>MAC</dt><dd id="hwMac">-</dd>
      <dt>Firmware</dt><dd class="mono">%FW_VER%</dd>
    </dl>
  </div>

  <div class="action-bar" style="border:none;padding:0;margin:0">
    <button type="button" class="btn btn-primary" onclick="saveHardware()">Hardware speichern</button>
  </div>
</div>

<!-- ===== Section 6: WiFi & System ===== -->
<div class="section" id="sec-wifi" hidden>
  <div class="section-intro">
    <h2>WLAN, Update &amp; Sicherung</h2>
    <p>WLAN, Sicherung der Einstellungen, Firmware-Update, Zugriffsschutz und Zurücksetzen.</p>
  </div>

  <div class="card">
    <div class="card-head">
      <div><h3>WLAN</h3></div>
      <span class="status-dot" id="wifiTopStat"><span id="wifiTopText">-</span></span>
    </div>
    <div class="field">
      <label for="ssid">WLAN-Name (SSID)</label>
      <input type="text" id="ssid" value="%SSID%" placeholder="Dein WLAN-Name">
    </div>
    <div class="field">
      <label for="pass">Passwort</label>
      <input type="password" id="pass" placeholder="Leer lassen, um beizubehalten">
    </div>
    <label class="check-row">
      <input type="checkbox" id="showpass2" onchange="document.getElementById('pass').type=this.checked?'text':'password'">
      <label for="showpass2">Passwort anzeigen</label>
    </label>
    <div class="field" style="margin-top:var(--sp-3)">
      <label for="netmode">IP-Vergabe</label>
      <select id="netmode" onchange="toggleStatic()">
        <option value="dhcp" %NET_DHCP%>DHCP (automatisch)</option>
        <option value="static" %NET_STATIC%>Feste IP</option>
      </select>
    </div>
    <div id="staticFields" style="display:none;padding:var(--sp-3);background:var(--bg-sub);border:1px solid var(--line-soft);border-radius:var(--radius-s);margin-top:var(--sp-3)">
      <div class="row">
        <div class="field"><label for="net_ip">IP-Adresse</label><input type="text" id="net_ip" class="mono" value="%NET_IP%" placeholder="192.168.1.100"></div>
        <div class="field"><label for="net_gw">Gateway</label><input type="text" id="net_gw" class="mono" value="%NET_GW%" placeholder="192.168.1.1"></div>
      </div>
      <div class="row">
        <div class="field"><label for="net_sn">Subnetzmaske</label><input type="text" id="net_sn" class="mono" value="%NET_SN%" placeholder="255.255.255.0"></div>
        <div class="field"><label for="net_dns">DNS-Server</label><input type="text" id="net_dns" class="mono" value="%NET_DNS%" placeholder="8.8.8.8"></div>
      </div>
    </div>
    <label class="check-row">
      <input type="hidden" name="has_showip" value="1">
      <input type="checkbox" id="showip" value="1" %SHOWIP% onchange="toggleSetting('showip',this.checked)">
      <label for="showip">IP beim Start zeigen (1,5 s)</label>
    </label>
    <label class="check-row">
      <input type="checkbox" id="mdns_en" value="1" %MDNS_EN%>
      <label for="mdns_en">.local-Name aktivieren (mDNS)</label>
    </label>
    <div class="field">
      <label for="mdns_host">Gerätename</label>
      <input type="text" id="mdns_host" class="mono" value="%MDNS_HOST%" placeholder="bambubuddy" maxlength="31">
      <div class="hint">Erscheint in der Geräteliste des Routers. Mit mDNS auch erreichbar unter <span class="mono">name.local</span>.</div>
    </div>
    <dl class="kv" id="wifiInfo" style="margin-top:var(--sp-3)">
      <dt>Signal</dt><dd id="wifiRssi">-</dd>
      <dt>Laufzeit</dt><dd id="wifiUptime">-</dd>
    </dl>
    <div class="action-bar">
      <button type="button" class="btn btn-primary" onclick="saveWifi()">WLAN speichern &amp; neu starten</button>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Sicherung der Einstellungen</h3><p>Alle Einstellungen als JSON sichern oder laden. Praktisch vor dem Neuflashen. WLAN-Zugangsdaten sind nicht enthalten.</p></div></div>
    <div class="banner banner-warn"><span class="dot"></span><div><strong>Der Cloud-Token ist nicht enthalten.</strong><div class="small text-dim" style="margin-top:2px">Nach dem Import musst du einen neuen Token einfügen.</div></div></div>
    <button type="button" class="btn btn-ghost" onclick="exportSettings()">Sicherung herunterladen</button>
    <div class="field" style="margin-top:var(--sp-3)">
      <label for="importFile">Sicherung laden</label>
      <input type="file" id="importFile" accept=".json">
    </div>
    <div class="action-bar">
      <button type="button" class="btn btn-primary" onclick="importSettings()">Laden &amp; neu starten</button>
    </div>
    <div id="importStatus" role="status" aria-live="polite" style="margin-top:var(--sp-2);font-size:13px"></div>
  </div>

  <div class="card">
    <div class="card-head">
      <div><h3>Firmware-Update</h3></div>
      <div class="hstack" style="gap:var(--sp-3);align-items:center">
        <a href="/licenses" target="_blank" class="small" style="color:var(--accent)">Lizenzen</a>
        <span class="mono small text-dim">aktuell: %FW_VER%</span>
      </div>
    </div>
)rawliteral"
#ifdef ENABLE_OTA_AUTO
R"rawliteral(
    <div class="seg" style="margin-bottom:var(--sp-4)">
      <button type="button" id="tab-auto-btn" aria-pressed="true" onclick="switchFwTab('auto')">Online-Update</button>
      <button type="button" id="tab-manual-btn" aria-pressed="false" onclick="switchFwTab('manual')">Manuelles Update</button>
    </div>
    <div id="fw-tab-auto">
      <p class="small text-dim" style="margin-bottom:var(--sp-3)">Updates direkt von GitHub suchen und installieren.</p>
      <div class="hstack" style="margin-bottom:var(--sp-3);gap:var(--sp-3);flex-wrap:wrap">
        <button type="button" class="btn btn-ghost" onclick="checkForUpdates()">Nach Updates suchen</button>
        <span id="updateResult" class="small text-dim" role="status" aria-live="polite"></span>
      </div>
      <div id="updateInfo" style="display:none;padding:var(--sp-3);background:var(--bg-sub);border:1px solid var(--line-soft);border-radius:var(--radius-s)">
        <div class="hstack" style="justify-content:space-between;flex-wrap:wrap;gap:var(--sp-2)">
          <div>
            <strong id="updateVer" style="color:var(--success);font-size:14px"></strong>
            <span id="updateDate" class="text-dim small" style="margin-left:8px"></span>
          </div>
          <div class="hstack" style="gap:var(--sp-2);flex-wrap:wrap">
            <button id="installBtn" type="button" class="btn btn-primary btn-sm" onclick="installUpdate()">Update installieren</button>
            <a id="updateLink" href="#" target="_blank" class="btn btn-ghost btn-sm">Manuell herunterladen</a>
          </div>
        </div>
        <div id="autoOtaWrap" style="display:none;margin-top:var(--sp-3)">
          <div style="background:var(--line);border-radius:4px;height:16px;overflow:hidden">
            <div id="autoOtaBar" style="background:var(--accent);height:100%;width:0%;transition:width 0.4s"></div>
          </div>
          <div id="autoOtaStatus" role="status" aria-live="polite" class="small text-dim" style="text-align:center;margin-top:4px">Startet…</div>
          <div class="hint" style="text-align:center;color:var(--warn)">&#9888; Nicht ausschalten und Seite nicht schließen</div>
        </div>
      </div>
    </div>
    <div id="fw-tab-manual" style="display:none">
      <p class="small text-dim" style="margin-bottom:var(--sp-3)">Lade eine .bin-Datei hoch, um die Firmware zu aktualisieren. Einstellungen bleiben erhalten, das Gerät startet danach neu.</p>
)rawliteral"
#else
R"rawliteral(
    <p class="small text-dim" style="margin-bottom:var(--sp-3)">Lade eine .bin-Datei hoch, um die Firmware zu aktualisieren. Einstellungen bleiben erhalten, das Gerät startet danach neu.</p>
)rawliteral"
#endif
R"rawliteral(
      <div class="field">
        <input type="file" id="otaFile" accept=".bin">
        <div class="hint" style="color:var(--warn)">&#9888; Während des Hochladens nicht ausschalten und Seite nicht schließen.</div>
      </div>
      <div id="otaProgress" style="display:none;margin-top:var(--sp-3)">
        <div style="background:var(--line);border-radius:4px;height:20px;overflow:hidden">
          <div id="otaBar" style="background:var(--accent);height:100%;width:0%;transition:width 0.3s"></div>
        </div>
        <div id="otaPct" class="text-mid small" style="text-align:center;margin-top:4px">0%</div>
      </div>
      <div id="otaStatus" role="status" aria-live="polite" class="small" style="margin-top:var(--sp-2)"></div>
      <div class="action-bar">
        <button type="button" class="btn btn-primary" onclick="startOta()">Firmware hochladen</button>
      </div>
)rawliteral"
#ifdef ENABLE_OTA_AUTO
R"rawliteral(
    </div>
)rawliteral"
#endif
R"rawliteral(
    <div id="rollbackWrap" style="display:none;margin-top:var(--sp-4);padding-top:var(--sp-3);border-top:1px solid var(--line-soft)">
      <div class="hstack" style="justify-content:space-between;flex-wrap:wrap;gap:var(--sp-2);align-items:center">
        <div>
          <strong style="font-size:13px">Vorherige Firmware</strong>
          <div id="rollbackInfo" class="small text-dim"></div>
        </div>
        <button type="button" class="btn btn-ghost btn-sm" onclick="otaRollback()">Andere Firmware starten</button>
      </div>
      <div id="rollbackStatus" role="status" aria-live="polite" class="small" style="margin-top:var(--sp-2)"></div>
    </div>
  </div>

  <div class="card" id="secCard">
    <div class="card-head"><div><h3>Zugriffsschutz</h3><p>PIN abfragen, bevor jemand im Netzwerk diese Seite öffnen kann. <code>/status</code> bleibt für Integrationen offen.</p></div></div>
    <div class="field"><label for="secMode">Zugriff auf diese Seite</label>
      <select id="secMode" data-nodirty onchange="secModeChanged()">
        <option value="0">Offen, ohne PIN</option>
        <option value="1">Eigene PIN</option>
        <option value="2">PIN wird am Gerät angezeigt</option>
      </select></div>
    <div class="field" id="secPinRow" style="display:none"><label for="secPin">PIN, 4–8 Ziffern</label>
      <input type="password" id="secPin" data-nodirty inputmode="numeric" maxlength="8" autocomplete="new-password"></div>
    <div class="help-text" id="secHelp"></div>
    <div class="action-bar" style="gap:var(--sp-2);flex-wrap:wrap">
      <button type="button" class="btn btn-primary" onclick="saveSecurity()">Zugriffsschutz speichern</button>
      <button type="button" class="btn btn-ghost" id="secLogout" style="display:none" onclick="secLogout()">Diesen Browser abmelden</button>
    </div>
    <div id="secStatus" role="status" aria-live="polite" class="small" style="margin-top:var(--sp-2)"></div>
  </div>

  <div class="card" style="border-color:rgba(220, 69, 56, 0.30)">
    <div class="card-head"><div><h3 style="color:var(--danger)">Gefahrenbereich</h3><p>Neustart, Zurücksetzen und experimentelle Einstellungen. Zum Anzeigen entsperren.</p></div></div>
    <label class="check-row">
      <input type="checkbox" id="dangerUnlock" onchange="toggleDangerUnlock(this.checked)">
      <label for="dangerUnlock">Erweiterte Aktionen zeigen</label>
    </label>
    <div id="dangerOps" style="display:none;margin-top:var(--sp-3)">
%DUALP_ADVANCED%
      <div class="hstack" style="gap:var(--sp-2);flex-wrap:wrap;margin-top:var(--sp-3)">
        <button type="button" class="btn btn-ghost" onclick="rebootDevice()">Neu starten</button>
        <button type="button" class="btn btn-danger" onclick="factoryReset()">Auf Werkseinstellungen…</button>
      </div>
      <p class="hint" style="margin-top:var(--sp-2)">Neustart ändert nichts. Werkseinstellungen löschen WLAN, Drucker und alles andere.</p>
    </div>
  </div>
</div>

<!-- ===== Section 7: Power Monitoring ===== -->
<div class="section" id="sec-power" hidden>
  <div class="section-intro">
    <h2>Smarte Steckdose</h2>
    <p>Zeigt den Stromverbrauch von Tasmota-, Shelly- oder TP-Link-Kasa-Steckdosen. Automatisches Ausschalten und Strompreis pro Steckdose.</p>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Strompreis &amp; Währung</h3><p>Gilt für beide Steckdosen. Für die Anzeige „Kosten bisher“.</p></div></div>
    <div class="row">
      <div class="field"><label for="tsm_cur">Währungssymbol</label><input type="text" id="tsm_cur" placeholder="&euro;" maxlength="6" style="max-width:120px"></div>
      <div class="field"><label for="tsm_tar">Preis pro kWh</label>
        <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="tsm_tar" min="0" max="10" step="0.001" value="0" style="max-width:140px"><span class="text-dim small">Währung / kWh</span></div>
      </div>
    </div>
  </div>

  <div class="card">
    <div class="card-head card-head-tabs">
      <h3>Steckdose</h3>
      <div class="slot-tabs" id="powerTabBar">
        <button type="button" class="power-tab-btn active" id="ptab0" onclick="selectPowerTab(0)">Steckdose 1</button>
        %POWER_TAB_2%
      </div>
    </div>
    <p class="card-desc">Jede Steckdose gehört zu einem Drucker. Die Einstellungen unten gelten für die gewählte Steckdose.</p>
    <label class="check-row">
      <input type="checkbox" id="tsm_en" value="1" onchange="applyPowerEnableState()">
      <label for="tsm_en">Diese Steckdose verwenden</label>
    </label>
    <div id="plugDeps1">
    <div class="row" id="tsm_pt_row" style="margin-top:var(--sp-3)">
      <div class="field">
        <label for="tsm_pt">Steckdosen-Typ</label>
        <select id="tsm_pt" onchange="onPlugTypeChange()"><option value="0">Tasmota</option><option value="1">Shelly (Gen2/Gen3)</option><option value="2">TP-Link Kasa (KP115/legacy)</option><option value="3">Shelly Power Strip Gen4</option></select>
      </div>
      <div class="field" id="tsm_outlet_field" style="display:none">
        <label for="tsm_po">Ausgang der Steckdosenleiste</label>
        <select id="tsm_po" onchange="onPrimaryOutletChange()"><option value="0">Ausgang 0</option><option value="1">Ausgang 1</option><option value="2">Ausgang 2</option><option value="3">Ausgang 3</option></select>
      </div>
    </div>
    <div class="field" id="tsm_extra_field" style="display:none;margin-top:var(--sp-3)">
      <label>Diese Ausgänge mitzählen</label>
      <div class="hstack" style="gap:16px;margin-top:4px;flex-wrap:wrap">
        <label class="hstack" style="gap:6px;cursor:pointer"><input type="checkbox" id="tsm_pe0"><span>Ausgang 0</span></label>
        <label class="hstack" style="gap:6px;cursor:pointer"><input type="checkbox" id="tsm_pe1"><span>Ausgang 1</span></label>
        <label class="hstack" style="gap:6px;cursor:pointer"><input type="checkbox" id="tsm_pe2"><span>Ausgang 2</span></label>
        <label class="hstack" style="gap:6px;cursor:pointer"><input type="checkbox" id="tsm_pe3"><span>Ausgang 3</span></label>
      </div>
      <div class="help-text">Rechnet Leistung und Energie dieser Ausgänge mit ein, z. B. wenn ein externes AMS an derselben Leiste hängt. Ein/Aus und automatisches Ausschalten betreffen weiter nur den oben gewählten Ausgang.</div>
    </div>
    <div class="help-text" id="tsm_shelly_hint" style="display:none">Shelly Gen2/Gen3 ohne Passwort (Digest-Anmeldung wird nicht unterstützt). Liefert aktuelle Watt und eine Gesamtsumme, aber nicht Heute/Gestern.</div>
    <div class="help-text" id="tsm_kasa_hint" style="display:none">TP-Link-Kasa-Steckdosen mit dem alten lokalen Protokoll (TCP 9999), z. B. KP115 und HS110 – ohne Konto oder Cloud. Neuere KLAP-/Matter-Modelle gehen nicht. Liefert aktuelle Watt und eine Gesamtsumme, nicht Heute.</div>
    <div class="help-text" id="tsm_shellystrip_hint" style="display:none">Shelly Power Strip Gen4: mehrere Ausgänge unter einer IP – wähle oben den Ausgang dieses Druckers. Ohne Passwort (Digest-Anmeldung wird nicht unterstützt). Liefert aktuelle Watt und eine Gesamtsumme, nicht Heute/Gestern.</div>
    <div class="row" style="margin-top:var(--sp-3)">
      <div class="field"><label for="tsm_ip">IP-Adresse der Steckdose</label><input type="text" id="tsm_ip" class="mono" placeholder="192.168.1.x" maxlength="15"></div>
      <div class="field"><label for="tsm_pi">Abfrageintervall</label><select id="tsm_pi">%TSM_PI_OPTIONS%</select></div>
    </div>
    %POWER_SLOT_BLOCK%
    <div class="field">
      <label>Anzeige</label>
      <div class="vstack" style="gap:8px;margin-top:4px">
        <label class="hstack" style="gap:8px;cursor:pointer"><input type="radio" name="tsm_dm" value="0"><span>Abwechselnd Schicht / Watt (alle 4 s)</span></label>
        <label class="hstack" style="gap:8px;cursor:pointer"><input type="radio" name="tsm_dm" value="1"><span>Immer Watt</span></label>
        <label class="hstack" style="gap:8px;cursor:pointer"><input type="radio" name="tsm_dm" value="2"><span>Immer Schicht</span></label>
      </div>
      <div class="help-text" style="margin-top:6px">Behält die Schichtzahl in der Statusleiste – sinnvoll, wenn die Leistung schon eine eigene Anzeige hat.</div>
      <div id="dmHiddenNote" class="help-text" style="margin-top:6px;display:none">Deaktiviert, weil <b>Schicht-/Leistungszeile in der Statusleiste ausblenden</b> aktiv ist (Druckansicht). Die Statuszeile ist ausgeblendet, daher wirkt das nicht.</div>
    </div>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Automatisch ausschalten</h3></div></div>
    <div id="plugDeps2">
    <label class="check-row">
      <input type="checkbox" id="tsm_ao" value="1">
      <label for="tsm_ao">Nach dem Druck automatisch ausschalten</label>
    </label>
    <div class="help-text" style="padding-left:28px">Schaltet die Steckdose aus, wenn der Druck fertig ist <strong>und</strong> die Düse unter 50 &deg;C ist. Ein neuer Druck setzt den Timer zurück.</div>
    <div class="field" style="margin-top:var(--sp-3)">
      <label for="tsm_ad">Verzögerung</label>
      <div class="hstack" style="gap:var(--sp-2)"><input type="number" id="tsm_ad" min="1" max="240" value="10" style="max-width:100px"><span class="text-dim small">Minuten</span></div>
    </div>
    <label class="check-row">
      <input type="checkbox" id="tsm_aod" value="1">
      <label for="tsm_aod">Nicht ausschalten, wenn die Tür geöffnet wird</label>
    </label>
    <div class="help-text" style="padding-left:28px">Öffnet sich die Tür während der Verzögerung, entfällt das Ausschalten für diesen Druck (du bist ja am Drucker). Ein neuer Druck aktiviert es wieder. Ohne Türsensor (P1/A1) ohne Wirkung.</div>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Steckdose per Taster</h3><p>Um die Steckdose am Gerät zu schalten, setze <strong>Doppeltippen</strong> bis <em>Steckdose schalten</em> unter <a href="#" onclick="loadSection('display');return false">Bildschirm &rarr; Gesten</a>.</p></div></div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Live-Werte</h3></div><span class="mono small text-dim">alle 5 s</span></div>
    <dl class="kv">
      <dt>Status</dt><dd><span id="ptStatusDot" class="text-dim">(offline)</span></dd>
      <dt>Dieser Druck</dt><dd id="ptThis">-</dd>
      <dt id="ptTodayLabel">Heute</dt><dd id="ptToday">-</dd>
      <dt>Gesamt</dt><dd id="ptTotal">-</dd>
      <dt>Jetzt</dt><dd id="ptWatts">-</dd>
    </dl>
    <div class="action-bar">
      <button type="button" class="btn btn-success-solid" id="btnPowerOn" onclick="powerControl(1)" style="display:none;min-width:140px">Einschalten</button>
      <button type="button" class="btn btn-danger-solid" id="btnPowerOff" onclick="powerControl(0)" style="display:none;min-width:140px">Ausschalten</button>
    </div>
  </div>

  <div class="action-bar" style="border:none;padding:0;margin:0">
    <button type="button" class="btn btn-primary" onclick="savePower()">Steckdose speichern</button>
  </div>
  <div id="powerStatus" role="status" aria-live="polite" style="margin-top:var(--sp-2);font-size:13px"></div>
</div>

<!-- ===== Section 8: Diagnostics ===== -->
<div class="section" id="sec-diag" hidden>
  <div class="section-intro">
    <h2>Diagnose</h2>
    <p>Live-Zustand des Geräts und ausführliches Protokoll. Hilfreich, wenn etwas nicht stimmt.</p>
  </div>

  <div class="card">
    <div class="card-head">
      <div><h3>Live-Zustand</h3></div>
      <span class="mono small text-dim">alle 5 s</span>
    </div>
    <div id="diagInfo">Lädt…</div>
  </div>

  <div class="card">
    <div class="card-head"><div><h3>Ausführliches Protokoll (USB)</h3><p>Sendet MQTT- und Druckerereignisse über USB. Nur zur Fehlersuche einschalten – kostet Leistung.</p></div></div>
    <label class="check-row">
      <input type="checkbox" id="dbglog" onchange="toggleDebug(this.checked)" %DBGLOG%>
      <label for="dbglog">Ausführliches Protokoll aktivieren</label>
    </label>
    <div class="help-text" style="padding-left:28px">Live-Protokoll mit seriellem Monitor (115200 Baud) ansehen.</div>
  </div>
</div>

</main>
</div>

<div class="scrim" id="scrim"></div>
<div class="toast" id="toast" role="status" aria-live="polite">Gespeichert!</div>

<script>var DEV={board:'%BOARD%',fw:'%FW_VER%',flashMb:'%FLASHMB%',otaSlot:'%OTASLOT%',round:'%ISROUND%',fixedAudio:'%FIXED_AUDIO%',hmsFull:'%HMSFULL%',boardBtn:'%BOARDBTN%'};</script>
<script src="/app.js?v=%JSVER%"></script>
</body>
</html>
)rawliteral";

/* BambuBuddy - Web-Oberfläche für das CYD. Lizenzhinweise: /licenses
   Alle Seiten werden aus /api/config aufgebaut; jede Änderung wird sofort gespeichert. */
'use strict';
var lastSt = null, histOpen = false, HMS = null, hmsReq = false, fails = 0;
var S = null, TZ = null, curPage = 'home', curSlot = 0, pollT = null, applyT = null;

/* ---------- kleine Helfer ---------- */
function $(id){ return document.getElementById(id); }
function h(tag, attrs, kids){
  var e = document.createElement(tag);
  if (attrs) for (var k in attrs){
    var v = attrs[k];
    if (v == null || v === false) continue;
    if (k === 'class') e.className = v;
    else if (k === 'text') e.textContent = v;
    else if (k === 'html') e.innerHTML = v;
    else if (k.slice(0,2) === 'on') e.addEventListener(k.slice(2), v);
    else if (v === true) e.setAttribute(k, '');
    else e.setAttribute(k, v);
  }
  (kids || []).forEach(function(c){ if (c != null && c !== false) e.appendChild(typeof c === 'string' ? document.createTextNode(c) : c); });
  return e;
}
function toast(t){ var e = $('toast'); e.textContent = t; e.classList.add('show'); clearTimeout(toast.t); toast.t = setTimeout(function(){ e.classList.remove('show'); }, 2600); }
function form(o){ var p = new URLSearchParams(); for (var k in o) if (o[k] != null) p.append(k, o[k]); return p; }
/* Sitzung: Schlüssel aus der Anmeldung, bei jeder Anfrage mitgeschickt (kein Cookie nötig). */
function tokGet(){ try { return localStorage.getItem('bh-sess') || sessionStorage.getItem('bh-sess') || ''; } catch(e){ return ''; } }
function tokSet(t, keep){ try { localStorage.removeItem('bh-sess'); sessionStorage.removeItem('bh-sess'); if (t) (keep ? localStorage : sessionStorage).setItem('bh-sess', t); } catch(e){} }
function tokFrom(body, keep){ var m = /^OK:([0-9a-f]{32})/.exec(body || ''); if (m) tokSet(m[1], keep); }
var loginShown = false;
function api(url, opts){
  opts = opts || {}; opts.headers = opts.headers || {};
  var t = tokGet(); if (t) opts.headers['X-BH-Session'] = t;
  opts.credentials = 'same-origin';
  return fetch(url, opts).then(function(r){
    if (r.status === 401 && !/^\/auth\/login/.test(url)){ showLogin(+(r.headers.get('X-BH-Mode') || 1)); throw 'auth'; }
    return r;
  });
}
function post(url, o){
  return api(url, {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body: form(o || {}).toString()})
    .then(function(r){ return r.text().then(function(t){ var j; try { j = JSON.parse(t); } catch(e){ j = {status: r.ok ? 'ok' : 'error', message: t}; } if (!r.ok && !j.message) j.message = 'HTTP ' + r.status; j._ok = r.ok; return j; }); });
}
function getJ(url){ return api(url, {cache:'no-store'}).then(function(r){ if (!r.ok) throw r.status; return r.json(); }); }
function saved(){ toast('Gespeichert'); }
function failed(m){ toast('Fehler: ' + (m || 'keine Verbindung')); }
function hex6(n){ return '#' + ('000000' + (n >>> 0).toString(16)).slice(-6); }
function c565(v){ if (v < 0) return null; var r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31; return 'rgb(' + (r << 3 | r >> 2) + ',' + (g << 2 | g >> 4) + ',' + (b << 3 | b >> 2) + ')'; }
function esc(s){ return String(s == null ? '' : s).replace(/[&<>"]/g, function(c){ return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]; }); }

/* ---------- Bausteine ---------- */
function card(title, desc, rows, extra){
  var c = h('div', {class:'card'}, [title ? h('h3', {text:title}) : null, desc ? h('p', {class:'desc', text:desc}) : null]);
  rows.forEach(function(r){ if (r) c.appendChild(r); });
  if (extra) c.appendChild(extra);
  return c;
}
function row(label, hint, ctl, stack){
  return h('div', {class:'row' + (stack ? ' stack' : '')}, [h('div', {class:'lbl'}, [h('b', {text:label}), hint ? h('small', {text:hint}) : null]), h('div', {class:'ctl'}, [].concat(ctl))]);
}
function sw(on, cb){
  var i = h('input', {type:'checkbox'}); i.checked = !!on;
  i.addEventListener('change', function(){ cb(i.checked, i); });
  return h('label', {class:'sw'}, [i, h('span')]);
}
function sel(opts, val, cb){
  var s = h('select');
  opts.forEach(function(o){ var e = h('option', {value:o[0], text:o[1]}); if (String(o[0]) === String(val)) e.selected = true; s.appendChild(e); });
  s.addEventListener('change', function(){ cb(s.value, s); });
  return s;
}
function num(val, min, max, cb, step){
  var i = h('input', {type:'number', min:min, max:max, step:step || 1, value:val});
  i.addEventListener('change', function(){ var v = Math.max(min, Math.min(max, parseInt(i.value, 10) || 0)); i.value = v; cb(v); });
  return i;
}
function txt(val, ph, type){ return h('input', {type:type || 'text', value:val || '', placeholder:ph || '', autocomplete:'off'}); }
function color(val, cb){ var i = h('input', {type:'color', value:val || '#000000'}); i.addEventListener('change', function(){ cb(i.value); }); return i; }
function slider(val, min, max, cb, live){
  var out = h('span', {text:val, style:'min-width:32px;text-align:right;color:var(--mid);font-size:13px'});
  var i = h('input', {type:'range', min:min, max:max, value:val});
  i.addEventListener('input', function(){ out.textContent = i.value; if (live) live(+i.value); });
  i.addEventListener('change', function(){ cb(+i.value); });
  return [i, out];
}
function btn(label, cb, cls){ return h('button', {class:'btn' + (cls ? ' ' + cls : ''), type:'button', text:label, onclick:cb}); }
function seg(opts, val, cb){
  var s = h('div', {class:'seg', role:'group'});
  opts.forEach(function(o){
    var b = h('button', {type:'button', text:o[1], 'aria-pressed': String(String(o[0]) === String(val))});
    b.addEventListener('click', function(){ [].forEach.call(s.children, function(x){ x.setAttribute('aria-pressed', 'false'); }); b.setAttribute('aria-pressed', 'true'); cb(o[0]); });
    s.appendChild(b);
  });
  return s;
}
function hours(){ var a = []; for (var i = 0; i < 24; i++) a.push([i, (i < 10 ? '0' : '') + i + ':00']); return a; }

/* ---------- Speichern ---------- */
function tog(key, val){
  return post('/save/toggle', {key:key, val: val === true ? 1 : val === false ? 0 : val}).then(function(d){ if (d._ok === false || d.status === 'error') failed(d.message); else saved(); return d; }).catch(function(){ failed(); });
}
/* /apply liest Schalter als "fehlt = aus" - deshalb immer den vollständigen Satz senden. */
function applyNow(){
  var d = S.display, p = S.displayPower, n = S.network, g = d.gauges;
  var o = {
    bright:d.brightness, nstart:p.nightStartHour, nend:p.nightEndHour, nbright:p.nightBrightness, ssbright:p.screensaverBrightness,
    rotation:d.rotation, fmins:p.finishDisplayMins, timem:d.timeDisplayMode, tz:n.timezoneIndex, datefmt:n.dateFormat,
    clr_bg:d.bgColor, clr_track:d.trackColor, clr_pbar:d.progressBarColor, clr_eta:d.etaColor, clr_fin:d.finishColor,
    clr_stok:d.statusOkColor, clr_pname:d.printerNameColor, clr_txt:d.textColor, clr_txtd:d.textDimColor,
    clk_time:d.clockTimeColor, clk_date:d.clockDateColor, clk_size:d.clockTimeSize, clk_dsize:d.clockDateSize,
    prg_a:g.progress.arc, prg_v:g.progress.value, noz_v:g.nozzle.value, bed_v:g.bed.value,
    glowm:d.glowMode, glow_clr:d.glowColor, glows:d.glowStyle, glowd:d.glowDuration
  };
  if (p.nightModeEnabled) o.nighten = 1;
  if (p.keepDisplayOn) o.keepon = 1;
  if (p.showClockAfterFinish) o.clock = 1;
  if (p.doorAckEnabled) o.dack = 1;
  if (p.keepPrintScreen) o.kps = 1;
  if (p.finishShowTime) o.fintm = 1;
  if (d.animatedBar) o.abar = 1;
  if (d.pongClock) o.pong = 1;
  if (d.smallLabels) o.slbl = 1;
  if (d.fanMatchPrinter) o.fanmp = 1;
  if (d.hideClockDate) o.clk_hidedate = 1;
  if (n.use24h) o.use24h = 1;
  if (d.hmsEnabled !== undefined){
    o.hmsauto = d.hmsAutoPresent; o.hmsmask = d.hmsAlertMask;
    if (d.hmsEnabled) o.hmsen = 1;
    if (d.hmsSeverityAll) o.hmssev = 1;
    if (d.hmsLookupOnline) o.hmsonl = 1;
  }
  return post('/apply', o).then(function(r){ if (r._ok === false) failed(r.message); else saved(); }).catch(function(){ failed(); });
}
function apply(){ clearTimeout(applyT); applyT = setTimeout(applyNow, 350); }
function setD(k, v){ S.display[k] = v; apply(); }
function setP(k, v){ S.displayPower[k] = v; apply(); }
function hw(o){
  o.btntype = S.button.type; o.btnpin = S.button.pin;
  return post('/save/rotation', o).then(function(d){ if (d._ok === false || d.status === 'error') failed(d.message); else saved(); }).catch(function(){ failed(); });
}

/* ---------- Gerüst ---------- */
var PAGES = [['home','Übersicht'],['printer','Drucker'],['display','Anzeige'],['sleep','Ruhezustand & Uhr'],['device','Gerät'],['system','System']];
function shell(){
  var app = $('app'); app.innerHTML = '';
  var nav = h('nav', {'aria-label':'Bereiche'});
  PAGES.forEach(function(p){ nav.appendChild(h('button', {type:'button', 'data-p':p[0], text:p[1], onclick:function(){ go(p[0]); }})); });
  var theme = h('button', {class:'icon-btn', type:'button', title:'Hell/Dunkel', 'aria-label':'Hell/Dunkel umschalten', html:'<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="9"/><path d="M12 3a9 9 0 0 0 0 18z" fill="currentColor"/></svg>', onclick:function(){
    var t = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
    document.documentElement.dataset.theme = t; try { localStorage.setItem('bh-theme', t); } catch(e){}
  }});
  app.appendChild(h('header', null, [
    h('div', {class:'top'}, [h('div', {class:'logo', text:'B'}), h('div', null, [h('span', {class:'brand', text:'BambuBuddy'}), h('span', {class:'ver', text:' ' + S.device.fw + ' · CYD 2,8"'})]), h('div', {class:'sp'}), h('span', {class:'dot', id:'hdrDot', title:'Verbindung'}), theme]),
    nav]));
  app.appendChild(h('main', {id:'main'}));
}
function go(p){
  curPage = p; clearTimeout(pollT);
  [].forEach.call(document.querySelectorAll('nav button'), function(b){ b.setAttribute('aria-current', String(b.dataset.p === p)); });
  if (location.hash !== '#' + p) try { history.replaceState(null, '', '#' + p); } catch(e){}
  var m = $('main'); m.innerHTML = '';
  ({home:pgHome, printer:pgPrinter, display:pgDisplay, sleep:pgSleep, device:pgDevice, system:pgSystem}[p] || pgHome)(m);
  window.scrollTo(0, 0);
}
function head(m, t, l){ m.appendChild(h('h2', {text:t})); if (l) m.appendChild(h('p', {class:'lead', text:l})); }
function configured(i){ var p = S.printers[i]; return p && p.serial && p.serial.length > 0; }
function slotCount(){ return S.device.maxPrinters > 1 && S.device.dualPrinter ? S.device.maxPrinters : 1; }

/* ---------- Übersicht ---------- */
var STATE_DE = {0:['–',''],1:['Bereit','ok'],2:['Druckt','ok'],3:['Pause','warn'],4:['Startet','ok'],5:['Fertig','ok'],6:['Fehler','err'],7:['Aktiv','']};
function ring(pct){
  var r = 42, c = 2 * Math.PI * r, p = Math.max(0, Math.min(100, pct || 0));
  return '<svg width="110" height="110" viewBox="0 0 110 110" aria-hidden="true"><circle cx="55" cy="55" r="' + r + '" fill="none" stroke="var(--line)" stroke-width="10"/>' +
    '<circle cx="55" cy="55" r="' + r + '" fill="none" stroke="var(--acc)" stroke-width="10" stroke-linecap="round" stroke-dasharray="' + (c * p / 100).toFixed(1) + ' ' + c.toFixed(1) + '" transform="rotate(-90 55 55)"/>' +
    '<text x="55" y="61" text-anchor="middle" font-size="22" font-weight="700" fill="var(--text)">' + p + '%</text></svg>';
}
function remTxt(m){ if (!m) return '–'; var hh = Math.floor(m / 60), mm = m % 60; return hh ? hh + ' h ' + (mm < 10 ? '0' : '') + mm + ' min' : mm + ' min'; }
var SPEED = {1:'Leise', 2:'Standard', 3:'Sport', 4:'Ludicrous'};
function etaTxt(m){ var e = new Date(Date.now() + m * 60000), n = new Date(), o = {hour:'2-digit', minute:'2-digit'}; if (e.toDateString() !== n.toDateString()) o.weekday = 'short'; return e.toLocaleString('de-DE', o) + ' Uhr'; }
function pgHome(m){
  head(m, 'Übersicht', 'Live-Zustand deiner Drucker und des Displays.');
  var any = false, boxes = [];
  for (var i = 0; i < slotCount(); i++){
    if (!configured(i)) continue;
    any = true;
    var b = h('div', {class:'card', id:'pc' + i}, [h('p', {class:'desc', text:'Lädt…'})]);
    boxes.push(i); m.appendChild(b);
  }
  if (!any) m.appendChild(card('Noch kein Drucker eingerichtet', 'Trage unter „Drucker“ deinen Bambu-Drucker ein. Danach erscheint hier sein Status.', [], h('div', {class:'btns'}, [btn('Drucker einrichten', function(){ go('printer'); }, 'pri')])));
  var dev = h('div', {class:'stats', id:'devStats'});
  m.appendChild(card('Gerät', null, [], dev));
  updateHint();
  var hist = h('div', {id:'hist'}); m.appendChild(hist); loadHistory();
  var wasBusy = null;
  function poll(){
    clearTimeout(pollT);
    if (curPage !== 'home') return;
    if (!document.hidden){
      (boxes.length ? boxes : [0]).forEach(function(i){
        getJ('/status?slot=' + i).then(function(d){
          offline(false);
          if (i === 0){
            lastSt = d; renderDev(d);
            var busy = d.stateId === 2 || d.stateId === 3 || d.stateId === 4;
            document.title = busy ? d.progress + ' % · ' + (S.printers[0].name || 'Drucker') : 'BambuBuddy';
            if (wasBusy && !busy) setTimeout(loadHistory, 5000);
            wasBusy = busy;
          }
          if (boxes.length) renderPrinter(i, d);
        }).catch(function(e){ if (e !== 'auth' && i === 0) offline(true); });
      });
    }
    pollT = setTimeout(poll, document.hidden ? 15000 : 3000);
  }
  poll();
}
function offline(bad){
  fails = bad ? fails + 1 : 0;
  var e = $('offl');
  if (fails < 2){ if (e) e.remove(); return; }
  if (!e && $('main')) $('main').prepend(h('div', {id:'offl', class:'offl', role:'alert', text:'Das Display antwortet nicht. Ist es eingeschaltet und im WLAN? Ich versuche es weiter.'}));
}
function dur(mn){ if (!mn) return '–'; var hh = Math.floor(mn / 60); return hh ? hh + ' h ' + (mn % 60) + ' min' : mn + ' min'; }
function loadHistory(){
  getJ('/api/history').then(function(d){
    var box = $('hist'); if (!box) return;
    box.innerHTML = '';
    var all = d.ok + d.failed + d.canceled;
    if (!all) return box.appendChild(card('Druckverlauf', 'Noch leer. Ab jetzt merkt sich das Gerät jeden beendeten Druck.', []));
    var st = h('div', {class:'stats'});
    [['Drucke', all], ['Erfolgreich', Math.round(d.ok / all * 100) + ' %'], ['Druckzeit', Math.round(d.minutes / 60) + ' h'], ['Abgebrochen / Fehler', d.canceled + ' / ' + d.failed]].forEach(function(x){ st.appendChild(h('div', {class:'stat'}, [h('small', {text:x[0]}), h('b', {text:String(x[1])})])); });
    var list = h('div', {class:'hist'});
    d.prints.slice(0, histOpen ? 99 : 4).forEach(function(p){
      var when = p.e ? new Date(p.e * 1000).toLocaleString('de-DE', {day:'2-digit', month:'2-digit', hour:'2-digit', minute:'2-digit'}) : 'Zeit unbekannt';
      var r = [['Fertig','ok'],['Fehler','err'],['Abbruch','warn']][p.r] || ['?',''];
      list.appendChild(h('div', {class:'hrow'}, [h('div', {class:'lbl'}, [h('b', {text:p.n || 'Ohne Namen'}), h('small', {text:when + ' · ' + (p.m ? dur(p.m) : 'Dauer unbekannt') + (slotCount() > 1 ? ' · ' + (S.printers[p.s].name || 'Drucker ' + (p.s + 1)) : '')})]), h('span', {class:'pill ' + r[1], text:r[0]})]));
    });
    box.appendChild(card('Druckverlauf', null, [st, list], h('div', {class:'btns'}, [
      d.prints.length > 4 ? btn(histOpen ? 'Weniger zeigen' : 'Alle ' + d.prints.length + ' zeigen', function(){ histOpen = !histOpen; loadHistory(); }) : null,
      btn('Verlauf löschen', function(){ if (confirm('Verlauf und Statistik löschen?')) post('/history/clear').then(function(){ toast('Verlauf gelöscht'); loadHistory(); }).catch(function(){ failed(); }); })])));
  }).catch(function(){});
}
/* Fehlertexte: vom Gerät oder, wenn erlaubt, einmalig aus der veröffentlichten Liste. */
function bare(c){ return String(c).replace(/^HMS[_-]/i, '').replace(/[_-]/g, '').toUpperCase(); }
function hmsText(kind, code, dev, model){
  if (!HMS || !HMS[kind]) return dev || '';
  var k = bare(code), alt = model && HMS.alt && HMS.alt[kind] && HMS.alt[kind][k];
  for (var t in alt || {}) if (alt[t].split(',').indexOf(model) >= 0) return t;
  return HMS[kind][k] || dev || '';
}
function errorBox(d){
  var rows = [], need = false;
  function add(code, sev, mod, text, base, cls){
    if (!text) need = true;
    var w = HMS && HMS.wiki && HMS.wiki[bare(code)];
    rows.push(h('div', {class:'erow'}, [h('span', {class:'pill ' + cls, text:sev}), h('div', {class:'lbl'}, [
      h('b', {text: text || 'Code ' + code}), h('small', {text: (text ? code : '') + (mod ? ' · ' + mod : '') + (base ? ' · besteht schon länger' : '')}),
      h('a', {href: w ? 'https://wiki.bambulab.com/en/' + w : 'https://wiki.bambulab.com/en/hms/home', target:'_blank', rel:'noopener', text:'Hilfe im Bambu-Wiki'})])]));
  }
  if (d.printError) add(d.printError, d.printErrorCancel ? 'Abbruch' : 'Fehler', '', hmsText('err', d.printError, d.printErrorText, d.errModel), false, d.printErrorCancel ? 'warn' : 'err');
  (d.hms || []).forEach(function(e){ add(e.code, ['Info','Schwer','Ernst','Hinweis'][e.sev] || 'Info', e.module, hmsText('hms', e.code, e.text, d.errModel), e.baseline, e.sev === 1 ? 'err' : 'warn'); });
  if (need && !hmsReq && S.display.hmsLookupOnline){
    hmsReq = true;
    fetch('https://keralots.github.io/BambuHelper/errors/hms_en.json').then(function(r){ return r.ok ? r.json() : null; }).then(function(j){ HMS = j; }).catch(function(){});
  }
  return rows.length ? h('div', {class:'errs'}, rows) : null;
}
function renderDev(d){
  var e = $('devStats'); if (!e) return;
  var up = d.uptime || 0, uh = Math.floor(up / 3600), um = Math.floor(up % 3600 / 60);
  e.innerHTML = '';
  [['IP-Adresse', d.ip || '–'], ['WLAN-Signal', d.rssi != null ? d.rssi + ' dBm' : '–'], ['Freier RAM', d.heap_kb != null ? d.heap_kb + ' KB' : '–'], ['Laufzeit', uh + ' h ' + um + ' min']].forEach(function(s){
    e.appendChild(h('div', {class:'stat'}, [h('small', {text:s[0]}), h('b', {text:s[1]})]));
  });
}
function renderPrinter(i, d){
  var c = $('pc' + i); if (!c) return;
  var st = STATE_DE[d.stateId] || [d.state || '–', ''];
  var dot = $('hdrDot'); if (dot && i === 0) dot.className = 'dot ' + (d.connected ? 'on' : 'off');
  var printing = d.stateId === 2 || d.stateId === 3 || d.stateId === 4;
  c.innerHTML = '';
  var info = h('div', {class:'pinfo'}, [
    h('div', {class:'nm'}, [document.createTextNode(S.printers[i].name || ('Drucker ' + (i + 1))), h('span', {class:'pill ' + (d.connected ? st[1] : 'err'), text: d.connected ? st[0].toUpperCase() : 'OFFLINE'})]),
    h('div', {class:'job', text: d.stage ? d.stage : (d.job || (d.connected ? 'Kein aktiver Druck' : 'Keine Verbindung zum Drucker'))}),
    h('div', {class:'kv'}, [
      h('span', {text:'Restzeit'}), h('span', {text: printing ? remTxt(d.rem) : '–'}),
      h('span', {text:'Fertig um'}), h('span', {text: printing && d.rem ? etaTxt(d.rem) : '–'}),
      h('span', {text:'Schicht'}), h('span', {text: d.layers ? d.layer + ' / ' + d.layers : '–'}),
      h('span', {text:'Düse'}), h('span', {text: Math.round(d.nozzle || 0) + ' / ' + Math.round(d.nozzle_t || 0) + ' °C'}),
      h('span', {text:'Bett'}), h('span', {text: Math.round(d.bed || 0) + ' / ' + Math.round(d.bed_t || 0) + ' °C'})
    ].concat(d.chamber > 0 ? [h('span', {text:'Kammer'}), h('span', {text:Math.round(d.chamber) + ' °C'})] : [],
      printing && SPEED[d.speed] ? [h('span', {text:'Tempo'}), h('span', {text:SPEED[d.speed]})] : []))
  ]);
  if (d.ams && d.ams.length){
    var t = h('div', {class:'trays', title:'AMS-Fächer'});
    d.ams.forEach(function(x){ var e = h('i', {class: x.a ? 'a' : ''}); var cc = c565(x.c); e.style.background = cc || 'transparent'; t.appendChild(e); });
    info.appendChild(t);
  }
  var eb = errorBox(d); if (eb) info.appendChild(eb);
  if (d.no_data) info.appendChild(h('p', {class:'msg err', text:'Verbunden, aber keine Daten. Seriennummer prüfen (Großbuchstaben) und ob der Drucker an ist.'}));
  var lights = h('div', {class:'btns'}, [
    btn('Licht an', function(){ light(i, 'on'); }), btn('Licht aus', function(){ light(i, 'off'); })
  ]);
  info.appendChild(lights);
  var r = h('div'); r.innerHTML = ring(printing || d.stateId === 5 ? d.progress : 0);
  c.appendChild(h('div', {class:'pcard'}, [r.firstChild, info]));
}
function light(slot, mode){ post('/light/set', {slot:slot, mode:mode}).then(function(d){ toast(d.status === 'ok' ? (mode === 'on' ? 'Licht an gesendet' : 'Licht aus gesendet') : 'Befehl fehlgeschlagen'); }).catch(function(){ failed(); }); }

/* ---------- Drucker ---------- */
function pgPrinter(m){
  head(m, 'Drucker', 'Verbindung, Kammerlicht und Fehlermeldungen.');
  var n = S.device.maxPrinters;
  if (n > 1){
    var tabs = [[0, 'Drucker 1']];
    if (S.device.dualPrinter) tabs.push([1, 'Drucker 2']);
    if (tabs.length > 1) m.appendChild(h('div', {class:'subtabs'}, [seg(tabs, curSlot, function(v){ curSlot = +v; go('printer'); })]));
  }
  if (curSlot >= slotCount()) curSlot = 0;
  m.appendChild(printerForm(curSlot));
  m.appendChild(lightCard(curSlot));
  if (slotCount() > 1 && configured(0) && configured(1)) m.appendChild(rotationCard());
  if (S.display.hmsEnabled !== undefined) m.appendChild(hmsCard());
  if (n > 1) m.appendChild(card('Zweiter Drucker', 'Das CYD hat wenig Arbeitsspeicher. Zwei gleichzeitige Verbindungen sind möglich, aber experimentell.', [
    row('2-Drucker-Modus', 'Schaltet den zweiten Drucker-Platz frei. Bei Abstürzen wieder ausschalten.', sw(S.device.dualPrinter, function(v){ tog('dualp', v).then(function(){ S.device.dualPrinter = v; curSlot = 0; go('printer'); }); }))
  ]));
}
function printerForm(slot){
  var p = S.printers[slot], cloud = p.mode !== 0;
  var mode = cloud ? 'cloud' : 'lan';
  var f = {name: txt(p.name, 'Mein Drucker'), ip: txt(p.ip, '192.168.1.50'), serial: txt(p.serial, '01P00A000000000'), code: txt('', S.hasCode[slot] ? 'gespeichert – leer lassen zum Behalten' : '8 Zeichen', 'password'), token: txt('', 'Token einfügen (optional)', 'password')};
  f.name.maxLength = 23;
  var region = sel([[1,'Europa'],[0,'Amerika / Rest der Welt'],[2,'China']], p.region, function(v){ p.region = +v; });
  var lanBox = h('div', null, [
    row('IP-Adresse', 'Am Drucker unter Einstellungen → Netzwerk.', f.ip),
    row('LAN-Zugangscode', 'Am Drucker unter Einstellungen → Netzwerk → LAN-Modus.', f.code)
  ]);
  var cloudBox = h('div', null, [row('Server-Region', null, region), cloudLogin(slot, f)]);
  var scanSel = h('select', {class:'hide'});
  scanSel.addEventListener('change', function(){ var o = scanSel.options[scanSel.selectedIndex]; if (!o || !o.value) return; f.serial.value = o.value; if (o.dataset.ip) f.ip.value = o.dataset.ip; if (!f.name.value && o.dataset.name) f.name.value = o.dataset.name.slice(0, 23); });
  var scanBtn = btn('Netzwerk durchsuchen', function(){ lanScan(scanBtn, scanSel, f); });
  var acctBtn = btn('Meine Drucker (Cloud)', function(){ acctPrinters(acctBtn, scanSel, p.region); });
  function show(){ lanBox.classList.toggle('hide', mode !== 'lan'); cloudBox.classList.toggle('hide', mode !== 'cloud'); acctBtn.classList.toggle('hide', mode !== 'cloud'); }
  var c = card('Verbindung' + (slotCount() > 1 ? ' – Drucker ' + (slot + 1) : ''), 'LAN ist am schnellsten und bleibt im Heimnetz. Die Cloud funktioniert auch, wenn der Drucker woanders steht.', [
    row('Verbindungsart', null, seg([['lan','LAN'],['cloud','Bambu Cloud']], mode, function(v){ mode = v; show(); })),
    row('Name', 'Steht oben auf dem Display. Bis 23 Zeichen.', f.name),
    row('Seriennummer', 'Exakt und in Großbuchstaben.', f.serial),
    lanBox, cloudBox,
    row('Drucker suchen', 'Findet Drucker im selben WLAN oder in deinem Konto und füllt die Felder aus.', [scanBtn, acctBtn], false),
    h('div', {class:'row first'}, [scanSel])
  ], h('div', {class:'btns'}, [
    btn('Speichern & verbinden', function(){ savePrinter(slot, mode, f); }, 'pri'),
    configured(slot) ? btn('Drucker entfernen', function(){ clearPrinter(slot); }, 'dng') : null
  ]));
  show();
  return c;
}
function validIp(v){ return /^(\d{1,3})(\.\d{1,3}){3}$/.test(v) && v.split('.').every(function(x){ return +x <= 255; }); }
function savePrinter(slot, mode, f){
  var o = {slot:slot, connmode: mode === 'cloud' ? 'cloud_all' : 'local', pname:f.name.value.trim(), serial:f.serial.value.trim().toUpperCase()};
  if (!o.pname) return toast('Bitte einen Namen eingeben');
  if (!o.serial) return toast('Die Seriennummer fehlt');
  if (mode === 'lan'){
    o.ip = f.ip.value.trim(); o.code = f.code.value.trim();
    if (!validIp(o.ip)) return toast('Die IP-Adresse ist ungültig');
    if (!o.code && !S.hasCode[slot]) return toast('Der LAN-Zugangscode fehlt');
    if (o.code && o.code.length !== 8) return toast('Der LAN-Zugangscode hat 8 Zeichen');
    if (!o.code) delete o.code;
  } else {
    o.region = ['us','eu','cn'][S.printers[slot].region] || 'eu';
    var tk = f.token.value.trim(); if (tk) o.token = tk;
    if (!tk && !S.cloud.token) return toast('Bitte zuerst bei Bambu anmelden oder einen Token einfügen');
  }
  post('/save/printer', o).then(function(d){
    if (d.status !== 'ok') return failed(d.message);
    toast(d.warning ? 'Gespeichert, Hinweis: ' + d.warning : 'Gespeichert – verbinde…');
    reload('printer');
  }).catch(function(){ failed(); });
}
function clearPrinter(slot){
  if (!confirm('Drucker ' + (slot + 1) + ' wirklich entfernen? Die Verbindungsdaten werden gelöscht.')) return;
  post('/printer/clear', {slot:slot}).then(function(d){ if (d.status === 'ok'){ toast('Drucker entfernt'); reload('printer'); } else failed(d.message); });
}
function cloudLogin(slot, f){
  var wrap = h('div');
  var status = h('div', {class:'msg' + (S.cloud.token ? ' ok' : ''), text: S.cloud.token ? 'Angemeldet' + (S.cloud.email ? ' als ' + S.cloud.email : '') : 'Nicht angemeldet'});
  var email = txt(S.cloud.email || '', 'du@beispiel.de', 'email'), pass = txt('', 'Passwort', 'password'), code = txt('', 'Code');
  var keep = sw(false, function(){});
  var codeRow = row('Bestätigungscode', 'Aus der E-Mail oder der Authenticator-App.', [code, btn('Bestätigen', function(){
    msg('Code wird geprüft…'); post('/cloud/login/code', {code:code.value.trim()}).then(state).catch(function(){ msg('Prüfung fehlgeschlagen.', 1); });
  })]);
  codeRow.classList.add('hide');
  var out = h('div', {class:'msg'});
  function msg(t, bad){ out.textContent = t; out.className = 'msg' + (bad ? ' err' : ''); }
  function state(d){
    msg(d.message || '', d.failed || d.state === 'failed');
    codeRow.classList.toggle('hide', !(d.state === 'need_tfa' || d.state === 'need_email_code'));
    if (d.state === 'ok'){ S.cloud.token = true; if (d.email) S.cloud.email = d.email; status.textContent = 'Angemeldet' + (d.email ? ' als ' + d.email : ''); status.className = 'msg ok'; toast('Bei Bambu angemeldet'); }
  }
  function signIn(m){
    var o = {email: email.value.trim(), mode: m};
    if (!o.email) return msg('Bitte die E-Mail-Adresse eingeben.', 1);
    if (m === 'password'){ o.password = pass.value; o.save = keep.firstChild.checked ? '1' : '0'; }
    msg('Verbinde mit Bambu…');
    post('/cloud/login', o).then(state).catch(function(){ msg('Anmeldung fehlgeschlagen.', 1); });
  }
  getJ('/cloud/login/status').then(function(d){ if (d.email && !email.value) email.value = d.email; if (d.saved_password) keep.firstChild.checked = true; if (d.state === 'need_tfa' || d.state === 'need_email_code' || d.failed) state(d); }).catch(function(){});
  [row('Status', null, status),
   row('E-Mail', null, email),
   row('Passwort', 'Läuft unverschlüsselt durchs Heimnetz – nur in vertrauenswürdigen Netzen nutzen.', pass),
   row('Passwort merken', 'Damit das Gerät den Zugang selbst erneuern kann (nur ohne Zwei-Faktor-Anmeldung).', keep),
   h('div', {class:'btns'}, [btn('Anmelden', function(){ signIn('password'); }, 'pri'), btn('Code per E-Mail', function(){ signIn('code'); }), S.cloud.token ? btn('Abmelden', function(){ post('/cloud/logout').then(function(){ S.cloud.token = false; status.textContent = 'Abgemeldet'; status.className = 'msg'; }); }) : null]),
   codeRow, out,
   row('Token statt Anmeldung', 'Für Fortgeschrittene: Cookie „token“ von bambulab.com.', f.token)
  ].forEach(function(e){ if (e) wrap.appendChild(e); });
  return wrap;
}
function lanScan(b, s, f){
  b.disabled = true; b.textContent = 'Suche…'; s.classList.add('hide');
  var done = function(){ b.disabled = false; b.textContent = 'Netzwerk durchsuchen'; };
  post('/lan/scan').then(function(d){
    if (d.status === 'error'){ toast(d.msg || 'Suche fehlgeschlagen'); return done(); }
    var end = Date.now() + 13000;
    (function poll(){
      getJ('/lan/scan').then(function(d){
        if (d.status === 'done' || Date.now() > end){
          done(); var devs = d.devices || [];
          if (!devs.length) return toast('Kein Drucker gefunden – gleiches WLAN nötig.');
          fillPick(s, devs.map(function(x){ return {serial:(x.serial || '').toUpperCase(), ip:x.ip, name:x.name, label:(x.name || x.serial) + (x.model ? ' (' + x.model + ')' : '') + (x.ip ? ' – ' + x.ip : '')}; }), f);
        } else setTimeout(poll, 1000);
      }).catch(function(){ done(); failed(); });
    })();
  }).catch(function(){ done(); failed(); });
}
function acctPrinters(b, s, region){
  b.disabled = true;
  getJ('/cloud/printers?region=' + (['us','eu','cn'][region] || 'eu')).then(function(d){
    b.disabled = false;
    if (!d.printers || !d.printers.length) return toast(d.message || 'Keine Drucker im Konto gefunden');
    fillPick(s, d.printers.map(function(x){ return {serial:x.serial, name:x.name, label:(x.name || x.serial) + ' – ' + (x.model || '?') + (x.online ? '' : ' (offline)')}; }));
  }).catch(function(){ b.disabled = false; toast('Bambu-Konto nicht erreichbar – erst anmelden'); });
}
function fillPick(s, list, f){
  s.innerHTML = '';
  if (list.length === 1 && f){ f.serial.value = list[0].serial; if (list[0].ip) f.ip.value = list[0].ip; if (!f.name.value && list[0].name) f.name.value = list[0].name.slice(0, 23); toast('Gefunden: ' + list[0].label); return; }
  s.appendChild(h('option', {value:'', text:'Drucker wählen (' + list.length + ')…'}));
  list.forEach(function(x){ var o = h('option', {value:x.serial, text:x.label}); if (x.ip) o.dataset.ip = x.ip; if (x.name) o.dataset.name = x.name; s.appendChild(o); });
  s.classList.remove('hide'); s.style.width = '100%';
}
function lightCard(slot){
  var p = S.printers[slot], fl = p.lightFlags || 0;
  function saveL(){ var o = {slot:slot, ldelay:p.lightDelay}; if (fl & 1) o.loff_fin = 1; if (fl & 2) o.loff_fail = 1; if (fl & 4) o.lon_start = 1;
    post('/light/config', o).then(function(d){ if (d.status === 'ok'){ p.lightFlags = fl; saved(); } else failed(d.message); }).catch(function(){ failed(); }); }
  function bit(b){ return function(v){ fl = v ? (fl | b) : (fl & ~b); saveL(); }; }
  return card('Kammerlicht', 'Automatik für das Licht im Drucker. Während eines Drucks wird es nie automatisch ausgeschaltet.', [
    row('Bei Druckstart einschalten', null, sw(fl & 4, bit(4))),
    row('Nach erfolgreichem Druck ausschalten', null, sw(fl & 1, bit(1))),
    row('Nach Fehler oder Abbruch ausschalten', null, sw(fl & 2, bit(2))),
    row('Verzögerung beim Ausschalten', 'Minuten, 0 = sofort.', num(p.lightDelay || 0, 0, 120, function(v){ p.lightDelay = v; saveL(); }))
  ], h('div', {class:'btns'}, [btn('Licht an', function(){ light(slot, 'on'); }), btn('Licht aus', function(){ light(slot, 'off'); })]));
}
function rotationCard(){
  var r = S.rotation;
  function save(){ post('/save/rotation', {rotmode:r.mode, rotinterval:Math.round(r.intervalMs / 1000), rotsplit:r.split ? 1 : 0, rotsplitf:r.splitForce ? 1 : 0}).then(saved).catch(function(){ failed(); }); }
  return card('Zwischen Druckern wechseln', null, [
    row('Wechsel', null, sel([[0,'Aus – nur gewählten zeigen'],[1,'Automatisch durchwechseln'],[2,'Smart – druckenden bevorzugen']], r.mode, function(v){ r.mode = +v; save(); })),
    row('Intervall', 'Sekunden', num(Math.round(r.intervalMs / 1000), 10, 600, function(v){ r.intervalMs = v * 1000; save(); })),
    row('Geteilter Bildschirm', 'Beide Drucker gleichzeitig, wenn beide drucken.', sw(r.split, function(v){ r.split = v; save(); }))
  ]);
}
function hmsCard(){
  var d = S.display;
  function mask(b){ return function(v){ d.hmsAlertMask = v ? (d.hmsAlertMask | b) : (d.hmsAlertMask & ~b); tog('hmsmask', d.hmsAlertMask); }; }
  return card('Fehlermeldungen', 'Was das Display tut, wenn der Drucker einen Fehler (HMS-Code) meldet. Die Fehlertexte selbst kommen von Bambu und sind englisch.', [
    row('Fehler anzeigen', 'Ein aktiver Fehler ersetzt den Status durch ein rotes ERR.', sw(d.hmsEnabled, function(v){ d.hmsEnabled = v; tog('hmsen', v); })),
    row('Auch Hinweise', 'Aus = nur schwere Fehler.', sw(d.hmsSeverityAll, function(v){ d.hmsSeverityAll = v; tog('hmssev', v); })),
    row('Erklärungen aus dem Internet', 'Dein Browser lädt die Fehlertexte einmal pro Besuch von keralots.github.io. Aus = nur Code und Wiki-Link.', sw(d.hmsLookupOnline, function(v){ d.hmsLookupOnline = v; HMS = null; hmsReq = false; tog('hmsonl', v); })),
    row('Fehlerbildschirm', null, sel([[0,'Nie – nur Markierung'],[1,'Kurz, dann zurück'],[2,'Bis bestätigt']], d.hmsAutoPresent, function(v){ d.hmsAutoPresent = +v; tog('hmsauto', v); })),
    row('Alarm: Lautsprecher', null, sw(d.hmsAlertMask & 2, mask(2))),
    row('Alarm: LED', null, sw(d.hmsAlertMask & 4, mask(4))),
    row('Alarm: Randleuchten', null, sw(d.hmsAlertMask & 1, mask(1))),
    row('Schlafendes Display wecken', null, sw(d.hmsAlertMask & 8, mask(8)))
  ]);
}

/* ---------- Anzeige ---------- */
var THUMB = {
  2:'<svg viewBox="0 0 72 96"><rect width="72" height="96" rx="6" fill="#0d1117"/><circle cx="36" cy="40" r="20" fill="none" stroke="#30363d" stroke-width="6"/><path d="M36 20 A20 20 0 1 1 18 50" fill="none" stroke="#3fb950" stroke-width="6" stroke-linecap="round"/><text x="36" y="44" font-size="11" font-weight="700" fill="#e6edf3" text-anchor="middle">64%</text><rect x="16" y="68" width="9" height="5" rx="1" fill="#e6edf3"/><rect x="27" y="68" width="9" height="5" rx="1" fill="#f0883e"/><rect x="38" y="68" width="9" height="5" rx="1" fill="#1f6feb"/><rect x="49" y="68" width="9" height="5" rx="1" fill="#30363d"/><rect x="12" y="82" width="20" height="4" rx="2" fill="#6b7683"/><rect x="40" y="82" width="20" height="4" rx="2" fill="#6b7683"/></svg>',
  1:'<svg viewBox="0 0 72 96"><rect width="72" height="96" rx="6" fill="#0d1117"/><rect x="8" y="8" width="30" height="5" rx="2" fill="#58a6ff"/><text x="10" y="44" font-size="20" font-weight="700" fill="#e6edf3">64</text><rect x="44" y="26" width="8" height="8" rx="1" fill="#f0883e"/><rect x="54" y="26" width="8" height="8" rx="1" fill="#1f6feb"/><rect x="8" y="52" width="56" height="4" rx="2" fill="#30363d"/><rect x="8" y="52" width="36" height="4" rx="2" fill="#3fb950"/><rect x="8" y="62" width="40" height="4" rx="2" fill="#6b7683"/><rect x="8" y="78" width="16" height="8" rx="2" fill="#1c222b"/><rect x="28" y="78" width="16" height="8" rx="2" fill="#1c222b"/><rect x="48" y="78" width="16" height="8" rx="2" fill="#1c222b"/></svg>',
  0:'<svg viewBox="0 0 72 96"><rect width="72" height="96" rx="6" fill="#0d1117"/><g fill="none" stroke-width="4"><circle cx="16" cy="28" r="9" stroke="#3fb950"/><circle cx="36" cy="28" r="9" stroke="#f0883e"/><circle cx="56" cy="28" r="9" stroke="#58a6ff"/><circle cx="16" cy="54" r="9" stroke="#a371f7"/><circle cx="36" cy="54" r="9" stroke="#3fb950"/><circle cx="56" cy="54" r="9" stroke="#d29922"/></g><rect x="8" y="76" width="56" height="4" rx="2" fill="#3fb950"/><rect x="8" y="84" width="34" height="3" rx="1.5" fill="#6b7683"/></svg>'
};
var GAUGES = [[0,'– leer –'],[1,'Fortschritt'],[14,'Schichtfortschritt'],[2,'Düsentemperatur'],[3,'Betttemperatur'],[7,'Kammertemperatur'],[4,'Bauteillüfter'],[5,'Zusatzlüfter'],[6,'Kammerlüfter'],[8,'Hotend-Lüfter'],[9,'Uhr'],[10,'AMS 1 Feuchte'],[15,'AMS 1 Temperatur'],[19,'AMS 1 Filament (4er)'],[25,'AMS 1 Balken'],[11,'AMS 2 Feuchte'],[20,'AMS 2 Filament (4er)'],[26,'AMS 2 Balken']];
function pgDisplay(m){
  var d = S.display;
  head(m, 'Anzeige', 'Wie das Display beim Drucken aussieht.');
  var tiles = h('div', {class:'tiles'});
  [[2,'Ring','Groß und klar'],[1,'Karten','Kompakt, viele Infos'],[0,'Anzeigen','Sechs Skalen']].forEach(function(t){
    var b = h('button', {class:'tile', type:'button', 'aria-pressed': String(d.cardStyle === t[0])});
    b.innerHTML = THUMB[t[0]] + '<b>' + t[1] + '</b><small>' + t[2] + '</small>';
    b.addEventListener('click', function(){ d.cardStyle = t[0]; tog('card', t[0]).then(function(){ go('display'); }); });
    tiles.appendChild(b);
  });
  m.appendChild(card('Druckansicht', 'Gilt auch für „Bereit“ und „Fertig“. Im Querformat steht der Ring links, die Werte rechts.', [], tiles));

  if (d.cardStyle === 2) m.appendChild(card('Vorschau', 'So sieht der Ring mit deinen Farben aus.', [], h('div', {id:'pv', class:'pv'})));
  preview();

  var opts = [];
  if (d.cardStyle >= 1) opts.push(row('Bereit-Bildschirm', 'Was zwischen den Drucken zu sehen ist.', sel([[0,'Status'],[1,'AMS-Restfilament'],[2,'Status / AMS abwechselnd']], d.cardReady, function(v){ d.cardReady = +v; tog('cready', v); })));
  if (d.cardStyle === 1){
    opts.push(row('Neben dem Fortschritt', null, sel([[0,'AMS-Fächer'],[1,'Nichts']], d.cardLeft === 2 ? 0 : d.cardLeft, function(v){ d.cardLeft = +v; tog('cleft', v); })));
    opts.push(row('Untere Zeile', null, sel([[0,'Temperaturen'],[1,'Filamente dieses Drucks']], d.cardBottom, function(v){ d.cardBottom = +v; tog('cbot', v); })));
  }
  if (d.cardStyle === 0){
    opts.push(row('Zeitanzeige', null, sel([[0,'Fertig um'],[1,'Restzeit'],[2,'Beides']], d.timeDisplayMode, function(v){ d.timeDisplayMode = +v; tog('timem', v); })));
    opts.push(row('Animierter Fortschrittsbalken', null, sw(d.animatedBar, function(v){ setD('animatedBar', v); })));
    opts.push(row('Lüfter-% wie am Drucker', '10-%-Schritte', sw(d.fanMatchPrinter, function(v){ setD('fanMatchPrinter', v); })));
  }
  opts.push(row('Filamenttyp unter den AMS-Farben', d.cardStyle === 2 ? 'Auf der AMS-Seite.' : null, sw(d.amsTrayTypes, function(v){ d.amsTrayTypes = v; tog('amst', v); })));
  opts.push(row('Restfilament in Gramm', (d.cardStyle === 2 ? 'Auf der AMS-Seite. ' : '') + 'Statt Prozent, wenn die Spule das meldet.', sw(d.amsGrams, function(v){ d.amsGrams = v; tog('amsg', v); })));
  m.appendChild(card('Inhalte', null, opts));
  if (d.cardStyle === 0) m.appendChild(gaugeLayoutCard());

  var nightBox = h('div', {class: S.displayPower.nightModeEnabled ? '' : 'hide'}, [
    row('Von', null, sel(hours(), S.displayPower.nightStartHour, function(v){ setP('nightStartHour', +v); })),
    row('Bis', null, sel(hours(), S.displayPower.nightEndHour, function(v){ setP('nightEndHour', +v); })),
    row('Helligkeit nachts', '0 = Display aus', slider(S.displayPower.nightBrightness, 0, 255, function(v){ setP('nightBrightness', v); }))
  ]);
  m.appendChild(card('Bildschirm', null, [
    row('Ausrichtung', null, sel([[0,'Hochformat'],[1,'Querformat'],[2,'Hochformat, gedreht'],[3,'Querformat, gedreht']], d.rotation, function(v){ setD('rotation', +v); preview(); })),
    row('Helligkeit', null, slider(d.brightness, 10, 255, function(v){ setD('brightness', v); }, function(v){ clearTimeout(slider.t); slider.t = setTimeout(function(){ api('/brightness?val=' + v).catch(function(){}); }, 120); })),
    row('Nachtmodus', 'Zu festen Zeiten dimmen.', sw(S.displayPower.nightModeEnabled, function(v){ nightBox.classList.toggle('hide', !v); setP('nightModeEnabled', v); })),
    nightBox
  ]));
  m.appendChild(card('Touch', 'Was Tippen, Doppeltippen und Halten auf dem Display bewirken.', [
    row('Tippen', null, sel([[0,'Smart (Fehler, AMS, nächster Drucker)'],[1,'Nächster Drucker'],[2,'Status / AMS wechseln'],[3,'Nur Display wecken']], d.gestTap, function(v){ d.gestTap = +v; tog('gtap', v); })),
    row('Doppeltippen', null, sel([[0,'Nichts'],[2,'Status / AMS wechseln'],[3,'Nächster Drucker']], d.gestDouble === 1 ? 0 : d.gestDouble, function(v){ d.gestDouble = +v; tog('gdbl', v); })),
    row('Halten', null, sel([[0,'LED-Helligkeit'],[1,'Status / AMS wechseln'],[2,'Nichts']], d.gestHold, function(v){ d.gestHold = +v; tog('ghold', v); }))
  ]));
  m.appendChild(colorCard());
}
function preview(){
  var e = $('pv'); if (!e) return;
  var d = S.display, g = d.gauges, land = d.rotation % 2 === 1, L = lastSt || {};
  var live = L.stateId === 2 && L.progress != null, pct = live ? L.progress : 64, rem = live ? L.rem : 125;
  var cx = land ? 94 : 120, cy = land ? 135 : 122, r = 75, c = 2 * Math.PI * r, W = land ? 320 : 240, H = land ? 240 : 320;
  var job = esc((live && L.job ? L.job : 'Benchy_PLA').slice(0, land ? 12 : 26)), nz = live ? Math.round(L.nozzle) : 220, bd = live ? Math.round(L.bed) : 60;
  function t(x, y, s, f, v, a, w){ return '<text x="' + x + '" y="' + y + '" font-size="' + s + '" fill="' + f + '" text-anchor="' + (a || 'middle') + '"' + (w ? ' font-weight="700"' : '') + '>' + v + '</text>'; }
  var trays = (live && L.ams && L.ams.length ? L.ams.map(function(x){ return [c565(x.c), x.a]; }) : [['#fff',0],['#f0883e',1],['#1f6feb',0],[null,0]]);
  var bw = land ? 20 : 30, gp = land ? 9 : 10, x0 = (land ? 256 : 120) - (trays.length * bw + (trays.length - 1) * gp) / 2, ay = land ? 98 : 252, bars = '';
  trays.forEach(function(q, i){ var x = x0 + i * (bw + gp);
    if (q[1]) bars += '<rect x="' + (x - 3) + '" y="' + (ay - 11) + '" width="' + (bw + 6) + '" height="22" rx="5" fill="none" stroke="' + d.textColor + '" stroke-width="2"/>';
    bars += '<rect x="' + x + '" y="' + (ay - 8) + '" width="' + bw + '" height="16" rx="4" fill="' + (q[0] || 'none') + '" stroke="' + d.trackColor + '"/>'; });
  function cell(x, y, l, v, col){ return t(x - 50, y + 4, 10, d.textDimColor, l, 'start', 1) + t(x - 16, y + 7, 21, col, v + '°', 'start', 1); }
  var eta = new Date(Date.now() + rem * 60000), et = ('0' + eta.getHours()).slice(-2) + ':' + ('0' + eta.getMinutes()).slice(-2);
  e.innerHTML = '<svg viewBox="0 0 ' + W + ' ' + H + '" role="img" aria-label="Vorschau der Druckansicht"><rect width="' + W + '" height="' + H + '" fill="' + d.bgColor + '"/>' +
    t(8, 20, 14, d.printerNameColor, esc((S.printers[0].name || 'Drucker').slice(0, 18)), 'start') +
    '<rect x="' + (W - 66) + '" y="6" width="58" height="18" rx="9" fill="' + d.statusOkColor + '"/>' + t(W - 37, 19, 10, d.bgColor, 'DRUCKT', 'middle', 1) +
    '<circle cx="' + cx + '" cy="' + cy + '" r="' + r + '" fill="none" stroke="' + d.trackColor + '" stroke-width="14"/>' +
    '<circle cx="' + cx + '" cy="' + cy + '" r="' + r + '" fill="none" stroke="' + g.progress.arc + '" stroke-width="14" stroke-linecap="round" stroke-dasharray="' + (c * pct / 100) + ' ' + c + '" transform="rotate(-90 ' + cx + ' ' + cy + ')"/>' +
    t(cx, cy + 2, 40, g.progress.value, pct + '%', 'middle', 1) + t(cx, cy + 27, 15, d.textDimColor, 'noch ' + (rem >= 60 ? Math.floor(rem / 60) + 'h ' + ('0' + rem % 60).slice(-2) + 'm' : rem + 'm')) + t(cx, cy + 46, 15, d.etaColor, et) +
    t(land ? 256 : 120, land ? 67 : 226, 15, d.textDimColor, job) + bars +
    (land ? cell(256, 152, 'DÜSE', nz, g.nozzle.value) + cell(256, 196, 'BETT', bd, g.bed.value) : cell(60, 300, 'DÜSE', nz, g.nozzle.value) + cell(180, 300, 'BETT', bd, g.bed.value)) + '</svg>';
  e.style.maxWidth = land ? '320px' : '220px';
}
function gaugeLayoutCard(){
  var slot = 0, p = S.printers[0];
  var slots = (p.gaugeSlots || [1,2,3,4,5,9]).slice(), idle = (p.idleSlots || [7,9]).slice();
  function save(){ var o = {slot:slot}; slots.forEach(function(v, i){ o['gs' + i] = v; }); idle.forEach(function(v, i){ o['is' + i] = v; }); if (p.amsView) o.amsv = 1;
    post('/save/gaugelayout', o).then(function(d){ if (d.status === 'ok'){ p.gaugeSlots = slots; p.idleSlots = idle; saved(); } else failed(d.message); }); }
  var names = ['Oben links','Oben Mitte','Oben rechts','Unten links','Unten Mitte','Unten rechts'];
  var rows = names.map(function(nm, i){ return row(nm, null, sel(GAUGES, slots[i], function(v){ slots[i] = +v; save(); })); });
  rows.push(row('Bereit/Fertig links', null, sel(GAUGES, idle[0], function(v){ idle[0] = +v; save(); })));
  rows.push(row('Bereit/Fertig rechts', null, sel(GAUGES, idle[1], function(v){ idle[1] = +v; save(); })));
  return card('Rundinstrumente', 'Welche sechs Anzeigen beim Drucken erscheinen.', rows);
}
var PRESETS = [
  ['Standard',   {bg:'#000000', track:'#1E2938', pbar:'#00D364', arc:'#00D364', txt:'#FFFFFF', txtd:'#8B949E', pname:'#58A6FF', stok:'#00D364', eta:'#58A6FF', fin:'#00D364'}],
  ['Ozean',      {bg:'#05121F', track:'#13304A', pbar:'#2EC4F0', arc:'#2EC4F0', txt:'#E8F4FF', txtd:'#7F9BB3', pname:'#7FD1FF', stok:'#2EC4F0', eta:'#7FD1FF', fin:'#2EC4F0'}],
  ['Warm',       {bg:'#140C06', track:'#3A2414', pbar:'#FF9A3C', arc:'#FF9A3C', txt:'#FFF2E5', txtd:'#B39278', pname:'#FFC36B', stok:'#FF9A3C', eta:'#FFC36B', fin:'#FF9A3C'}],
  ['Mono Grün',  {bg:'#000000', track:'#0B2A12', pbar:'#3CFF6E', arc:'#3CFF6E', txt:'#B8FFC9', txtd:'#4D8A5C', pname:'#3CFF6E', stok:'#3CFF6E', eta:'#3CFF6E', fin:'#3CFF6E'}],
  ['Hell',       {bg:'#F2F2F2', track:'#D0D4DA', pbar:'#1F883D', arc:'#1F883D', txt:'#111111', txtd:'#5A6370', pname:'#0969DA', stok:'#1F883D', eta:'#0969DA', fin:'#1F883D'}]
];
function colorCard(){
  var d = S.display, g = d.gauges;
  var map = [['VAL','Zahlen'],['bgColor','Hintergrund'],['trackColor','Ring-Hintergrund / Spur'],['ARC','Fortschrittsring'],['progressBarColor','Fortschrittsbalken'],['textColor','Text'],['textDimColor','Nebentext'],['printerNameColor','Druckername'],['statusOkColor','Status-Plakette'],['etaColor','Fertig-Zeit'],['finishColor','Druck fertig']];
  var grid = h('div', {class:'colors'});
  function draw(){
    preview();
    grid.innerHTML = '';
    map.forEach(function(x){
      var val = x[0] === 'ARC' ? g.progress.arc : x[0] === 'VAL' ? g.progress.value : d[x[0]];
      grid.appendChild(h('label', null, [color(val, function(v){ if (x[0] === 'ARC') g.progress.arc = v; else if (x[0] === 'VAL') g.progress.value = g.nozzle.value = g.bed.value = v; else d[x[0]] = v; preview(); apply(); }), document.createTextNode(x[1])]));
    });
  }
  var pre = h('div', {class:'presets'});
  PRESETS.forEach(function(p){
    var b = h('button', {class:'btn', type:'button'}, [h('i', {style:'background:' + p[1].arc}), document.createTextNode(p[0])]);
    b.addEventListener('click', function(){ var c = p[1]; d.bgColor = c.bg; d.trackColor = c.track; d.progressBarColor = c.pbar; g.progress.arc = c.arc; d.textColor = c.txt; d.textDimColor = c.txtd; d.printerNameColor = c.pname; d.statusOkColor = c.stok; d.etaColor = c.eta; d.finishColor = c.fin;
      /* Zahlen folgen der Textfarbe, sonst steht Weiß auf hellem Grund. */
      g.progress.value = g.nozzle.value = g.bed.value = c.txt; d.clockTimeColor = c.txt; d.clockDateColor = c.txtd;
      draw(); apply(); });
    pre.appendChild(b);
  });
  draw();
  return card('Farben', 'Vorlage wählen oder einzelne Farben anpassen. Änderungen erscheinen sofort auf dem Display.', [pre], grid);
}

/* ---------- Ruhezustand & Uhr ---------- */
function pgSleep(m){
  var p = S.displayPower, d = S.display, n = S.network;
  head(m, 'Ruhezustand & Uhr', 'Was nach dem Druck und im Leerlauf passiert.');
  var fm = [0,1,3,5,10].indexOf(p.finishDisplayMins) >= 0 ? p.finishDisplayMins : 'custom';
  var custom = num(p.finishDisplayMins, 1, 240, function(v){ setP('finishDisplayMins', v); });
  var customRow = row('Eigene Dauer', 'Minuten', custom); if (fm !== 'custom') customRow.classList.add('hide');
  var inner = h('div', {class: p.keepDisplayOn ? 'hide' : ''}, [
    row('Nach Druckende', 'Im Leerlauf geht das Display nach derselben Zeit (mindestens 1 Minute) in den Ruhezustand.', sel([[0,'Sofort Ruhezustand'],[1,'Fertig-Bild 1 Minute'],[3,'Fertig-Bild 3 Minuten'],[5,'Fertig-Bild 5 Minuten'],[10,'Fertig-Bild 10 Minuten'],['custom','Eigene Dauer']], fm, function(v){
      customRow.classList.toggle('hide', v !== 'custom'); if (v !== 'custom') setP('finishDisplayMins', +v); else setP('finishDisplayMins', +custom.value || 15); })),
    customRow,
    row('Ruhezustand zeigt', null, sel([['clock','Uhr (Bildschirmschoner)'],['off','Display aus']], p.showClockAfterFinish ? 'clock' : 'off', function(v){ setP('showClockAfterFinish', v === 'clock'); })),
    row('Helligkeit im Ruhezustand', '0 = Beleuchtung aus', slider(p.screensaverBrightness, 0, 255, function(v){ setP('screensaverBrightness', v); })),
    row('Erst nach Türöffnung herunterzählen', 'Bei Druckern mit Türsensor.', sw(p.doorAckEnabled, function(v){ setP('doorAckEnabled', v); })),
    row('Uhrzeit des Druckendes zeigen', 'z. B. „Druck fertig @ 14:32“', sw(p.finishShowTime, function(v){ setP('finishShowTime', v); }))
  ]);
  m.appendChild(card('Ruhezustand', null, [
    row('Display immer an', 'Kein Bildschirmschoner, kein Ausschalten.', sw(p.keepDisplayOn, function(v){ inner.classList.toggle('hide', v); setP('keepDisplayOn', v); })),
    inner
  ]));
  var tzSel = h('select'); tzSel.appendChild(h('option', {text:'Lädt…'}));
  function fillTz(){ tzSel.innerHTML = ''; TZ.zones.forEach(function(z, i){ var o = h('option', {value:i, text:z}); if (i === n.timezoneIndex) o.selected = true; tzSel.appendChild(o); }); }
  if (TZ) fillTz(); else getJ('/api/timezones').then(function(t){ TZ = t; fillTz(); });
  tzSel.addEventListener('change', function(){ n.timezoneIndex = +tzSel.value; apply(); });
  m.appendChild(card('Uhr', 'Erscheint als Bildschirmschoner.', [
    row('Zeitzone', 'Sommerzeit wird automatisch umgestellt.', tzSel, true),
    row('24-Stunden-Format', null, sw(n.use24h, function(v){ n.use24h = v; apply(); })),
    row('Datumsformat', null, sel([[0,'31.12.2025'],[1,'31-12-2025'],[2,'12/31/2025'],[3,'2025-12-31'],[4,'31 Dez 2025'],[5,'Dez 31, 2025']], n.dateFormat, function(v){ n.dateFormat = +v; apply(); })),
    row('Datum ausblenden', null, sw(d.hideClockDate, function(v){ setD('hideClockDate', v); })),
    row('Größe Uhrzeit', null, sel([[0,'Automatisch'],[1,'Normal'],[2,'Mittel'],[3,'Groß']], d.clockTimeSize, function(v){ setD('clockTimeSize', +v); })),
    row('Farben', 'Uhrzeit und Datum', [color(d.clockTimeColor, function(v){ setD('clockTimeColor', v); }), color(d.clockDateColor, function(v){ setD('clockDateColor', v); })]),
    row('Breakout-Spiel als Uhr', 'Animierte Uhr statt Ziffern.', sw(d.pongClock, function(v){ setD('pongClock', v); })),
    row('Druckername & IP auf der Uhr', null, sw(d.showClockInfo, function(v){ d.showClockInfo = v; tog('clkinfo', v); }))
  ]));
  var glowBox = h('div', {class: d.glowMode ? '' : 'hide'}, [
    row('Farbe', 'Bei „Eine Farbe“. Fehlgeschlagene Drucke leuchten immer rot.', color(d.glowColor, function(v){ setD('glowColor', v); })),
    row('Animation', null, sel([[0,'Lauflicht'],[1,'Pulsieren'],[2,'Sturm']], d.glowStyle, function(v){ setD('glowStyle', +v); })),
    row('Dauer', null, sel([[0,'Eine Minute'],[1,'Bis bestätigt'],[2,'Eine Minute + Erinnerung alle 5 Min.']], d.glowDuration, function(v){ setD('glowDuration', +v); }))
  ]);
  m.appendChild(card('Randleuchten', 'Leuchteffekt am Bildschirmrand, wenn ein Druck fertig ist.', [
    row('Effekt', null, sel([[0,'Aus'],[1,'Eine Farbe'],[2,'Regenbogen']], d.glowMode, function(v){ glowBox.classList.toggle('hide', v === '0'); setD('glowMode', +v); })),
    glowBox
  ], h('div', {class:'btns'}, [btn('Am Display testen (5 s)', function(){ post('/glow/test', {clr:d.glowColor}); toast('Test läuft am Display'); })])));
}

/* ---------- Gerät ---------- */
function pgDevice(m){
  var b = S.buzzer, l = S.led, dv = S.device;
  head(m, 'Gerät', 'Display, Lautsprecher und RGB-LED deines CYD 2,8" (ESP32-2432S028).');
  m.appendChild(card('Display-Panel', 'Nur ändern, wenn das Bild falsch aussieht.', [
    row('Farben umkehren', 'Bei weißem Hintergrund oder Negativbild.', sw(dv.invertColors, function(v){ dv.invertColors = v; tog('invcol', v); })),
    row('Klassisches CYD-Panel', 'Nur ältere Geräte. Startet neu.', sw(dv.cydClassic, function(v){ dv.cydClassic = v; tog('cydcls', v); })),
    row('ESP32-32E-Nachbau', 'Behebt stummen Lautsprecher und dauerhaft rote LED. Startet neu.', sw(dv.cyd32e, function(v){ dv.cyd32e = v; tog('cyd32e', v); }))
  ], h('div', {class:'btns'}, [btn('Touch-Test am Display', function(){ post('/touch/test', {on:1}); toast('Touch-Test läuft am Display'); })])));

  var spk = h('div', {class: b.enabled ? '' : 'hide'}, [
    row('Ruhezeit', 'In dieser Zeit bleibt es still. 0–0 = aus.', [sel(hours(), b.quietStart, function(v){ b.quietStart = +v; hw({buzqs:v}); }), document.createTextNode('bis'), sel(hours(), b.quietEnd, function(v){ b.quietEnd = +v; hw({buzqe:v}); })]),
    row('Klickton beim Tippen', null, sw(b.buttonClick, function(v){ b.buttonClick = v; hw({buzclick: v ? 1 : 0}); })),
    row('Ton, wenn das Bett abgekühlt ist', 'Praktisch zum Abnehmen des Drucks.', sw(b.bedCooldownAlert, function(v){ b.bedCooldownAlert = v; hw({buzbeden: v ? 1 : 0}); })),
    row('Abkühl-Schwelle', '°C', num(b.bedCooldownThresholdC, 20, 60, function(v){ b.bedCooldownThresholdC = v; hw({buzbedtemp:v}); }))
  ]);
  m.appendChild(card('Lautsprecher', 'Eingebauter Lautsprecher (GPIO 26). Piept bei Druckende und Fehlern.', [
    row('Lautsprecher an', null, sw(b.enabled, function(v){ b.enabled = v; spk.classList.toggle('hide', !v); var o = {buzzen: v ? 1 : 0}; if (v && !b.pin){ o.buzpin = 26; b.pin = 26; } hw(o); })),
    spk
  ], h('div', {class:'btns'}, [btn('Fertig-Ton', function(){ post('/buzzer/test', {sound:0}); }), btn('Fehler-Ton', function(){ post('/buzzer/test', {sound:1}); }), btn('Abkühl-Ton', function(){ post('/buzzer/test', {sound:4}); })])));

  var rPin = dv.cyd32e ? 22 : 4;
  function ledOn(v){ var o = {leden: v ? 1 : 0}; if (v){ o.leddrv = 1; o.ledpin = rPin; o.ledping = 16; o.ledpinb = 17; o.ledanode = 1; } return o; }
  var lb = h('div', {class: l.enabled ? '' : 'hide'}, [
    row('Helligkeit', null, slider(l.brightness, 5, 255, function(v){ l.brightness = v; hw({ledbr:v}); })),
    row('Farben je Status', 'Leerlauf · Druckt · Pause · Fertig · Fehler', [['ledcidl','idle'],['ledcprn','printing'],['ledcpau','paused'],['ledcfin','finished'],['ledcerr','error']].map(function(x){
      return color(hex6(l.colors[x[1]]), function(v){ l.colors[x[1]] = parseInt(v.slice(1), 16); var o = {}; o[x[0]] = v; hw(o); post('/led/preview', {en:1, drv:1, pin:rPin, ping:16, pinb:17, anode:1, br:l.brightness, col:v}); }); })),
    row('Effekt bei Druckende', null, sel([[0,'Aus'],[1,'Atmen'],[2,'Herzschlag']], l.finish.mode, function(v){ l.finish.mode = +v; hw({ledfxmd:v}); })),
    row('Effekt-Dauer', 'Sekunden', num(l.finish.seconds, 5, 600, function(v){ l.finish.seconds = v; hw({ledfxsec:v}); })),
    row('Nur beim Drucken an', null, sw(l.autoOnWhilePrinting, function(v){ l.autoOnWhilePrinting = v; hw({ledauto: v ? 1 : 0}); })),
    row('Langsam pulsieren bei Pause', null, sw(l.pauseBreathing, function(v){ l.pauseBreathing = v; hw({ledpause: v ? 1 : 0}); })),
    row('Schnell blitzen bei Fehler', null, sw(l.errorStrobe, function(v){ l.errorStrobe = v; hw({lederr: v ? 1 : 0}); })),
    row('Im Nachtmodus aus', null, sw(l.nightOff, function(v){ l.nightOff = v; hw({lednight: v ? 1 : 0}); }))
  ]);
  m.appendChild(card('RGB-LED', 'Die LED auf der Rückseite zeigt den Druckerstatus farbig an.', [
    row('LED an', null, sw(l.enabled, function(v){ l.enabled = v; lb.classList.toggle('hide', !v); hw(ledOn(v)); })),
    lb
  ], h('div', {class:'btns'}, [btn('Effekt testen', function(){ post('/led/test', {md: l.finish.mode || 1, sec:5, br: l.finish.brightness || 255, col: hex6(l.colors.finished)}).then(function(d){ if (d.status !== 'ok') toast(d.error || 'LED zuerst einschalten'); }); })])));
}

/* ---------- System ---------- */
function pgSystem(m){
  var n = S.network, dv = S.device;
  head(m, 'System', 'WLAN, Update, Sicherung und Zugriffsschutz.');
  var f = {ssid: txt(dv.ssid, 'WLAN-Name'), pass: txt('', 'leer lassen zum Behalten', 'password'), ip: txt(n.staticIP), gw: txt(n.gateway), sn: txt(n.subnet || '255.255.255.0'), dns: txt(n.dns), host: txt(n.hostname, 'bambubuddy')};
  var dhcp = n.useDHCP !== false;
  var st = h('div', {class: dhcp ? 'hide' : ''}, [row('IP-Adresse', null, f.ip), row('Gateway', null, f.gw), row('Subnetzmaske', null, f.sn), row('DNS-Server', null, f.dns)]);
  var nets = h('select', {'aria-label':'Gefundene WLANs'}), scanRow = h('div', {class:'row stack hide'}, [nets]);
  nets.addEventListener('change', function(){ if (nets.value) f.ssid.value = nets.value; });
  var scanB = btn('Suchen', function(){
    scanB.disabled = true; scanB.textContent = 'Suche…';
    function end(t){ scanB.disabled = false; scanB.textContent = 'Suchen'; if (t) toast(t); }
    var n = 0;
    post('/wifi/scan').then(function(){ (function poll(){ setTimeout(function(){ getJ('/wifi/scan').then(function(d){
      if (d.status === 'running' && n++ < 15) return poll();
      if (!d.nets || !d.nets.length) return end('Keine Netze gefunden');
      nets.innerHTML = ''; nets.appendChild(h('option', {value:'', text:'WLAN wählen (' + d.nets.length + ')…'}));
      d.nets.forEach(function(x){ nets.appendChild(h('option', {value:x.n, text:x.n + ' (' + x.r + ' dBm)'})); });
      scanRow.classList.remove('hide'); end();
    }).catch(function(){ end('Suche fehlgeschlagen'); }); }, 1200); })(); }).catch(function(){ end('Suche fehlgeschlagen'); });
  });
  var showip = sw(dv.showIP, function(){}), mdns = sw(n.mdnsEnabled, function(){});
  m.appendChild(card('WLAN', 'Nur 2,4-GHz-Netze. Speichern startet das Gerät neu.', [
    row('WLAN-Name', null, [f.ssid, scanB]), scanRow, row('Passwort', null, f.pass),
    row('IP-Vergabe', null, seg([['dhcp','Automatisch'],['static','Fest']], dhcp ? 'dhcp' : 'static', function(v){ dhcp = v === 'dhcp'; st.classList.toggle('hide', dhcp); })),
    st,
    row('Gerätename', mdns.firstChild.checked ? 'Erreichbar unter http://' + (n.hostname || 'bambubuddy') + '.local' : null, f.host),
    row('.local-Name (mDNS)', null, mdns),
    row('IP beim Start zeigen', null, showip)
  ], h('div', {class:'btns'}, [btn('Speichern & neu starten', function(){
    if (!f.ssid.value.trim()) return toast('Der WLAN-Name fehlt');
    if (!dhcp && (!validIp(f.ip.value) || !validIp(f.gw.value) || !validIp(f.sn.value))) return toast('Feste IP: IP, Gateway und Maske prüfen');
    if (!confirm('WLAN speichern und neu starten?')) return;
    post('/save/wifi', {ssid:f.ssid.value.trim(), pass:f.pass.value, netmode: dhcp ? 'dhcp' : 'static', net_ip:f.ip.value, net_gw:f.gw.value, net_sn:f.sn.value, net_dns:f.dns.value,
      has_showip:1, showip: showip.firstChild.checked ? 1 : null, has_mdns:1, mdns_host:f.host.value.trim(), mdns_en: mdns.firstChild.checked ? 1 : null})
      .then(function(){ waitReboot(); }).catch(function(){ waitReboot(); });
  }, 'pri')])));

  var file = h('input', {type:'file', accept:'.bin'});
  var bar = h('div'), prog = h('div', {class:'prog hide'}, [bar]), om = h('div', {class:'msg'});
  m.appendChild(onlineCard());
  m.appendChild(card('Update aus Datei', 'Falls das Online-Update nicht geht.', [row('Datei (.bin)', 'Die „ota.bin“ für das CYD 2,8" wählen.', file, true)],
    h('div', null, [h('div', {class:'btns'}, [btn('Hochladen & installieren', function(){ ota(file, bar, prog, om); }, 'pri')]), prog, om])));

  var imp = h('input', {type:'file', accept:'.json'});
  m.appendChild(card('Sicherung', 'Alle Einstellungen als Datei. WLAN-Passwort und Cloud-Token sind nicht enthalten.', [row('Sicherung laden', null, imp, true)],
    h('div', {class:'btns'}, [btn('Sicherung herunterladen', function(){ api('/settings/export').then(function(r){ return r.blob(); }).then(function(b){ var a = h('a', {href:URL.createObjectURL(b), download:'bambubuddy_settings.json'}); document.body.appendChild(a); a.click(); a.remove(); }).catch(function(e){ if (e !== 'auth') failed(); }); }), btn('Laden & neu starten', function(){
      var fl = imp.files[0]; if (!fl) return toast('Bitte zuerst eine Datei wählen');
      if (!confirm('Einstellungen überschreiben und neu starten?')) return;
      var fd = new FormData(); fd.append('settings', fl);
      api('/settings/import', {method:'POST', body:fd}).then(function(r){ return r.json(); }).then(function(d){ if (d.status === 'ok'){ toast('Geladen – startet neu'); waitReboot(); } else failed(d.message); }).catch(function(){ failed(); });
    })])));

  m.appendChild(securityCard());
  var dbgOut = h('pre', {class:'hide'});
  m.appendChild(card('Wartung', null, [
    row('Ausführliches Protokoll (USB)', 'Nur zur Fehlersuche, kostet Leistung.', sw(false, function(v){ post('/debug/toggle', {on: v ? 1 : 0}); })),
  ], h('div', null, [h('div', {class:'btns'}, [
    btn('Diagnose anzeigen', function(){ getJ('/debug').then(function(d){ dbgOut.textContent = JSON.stringify(d, null, 2); dbgOut.classList.remove('hide'); }); }),
    btn('Neu starten', function(){ if (confirm('Gerät neu starten?')) post('/reboot').then(waitReboot).catch(waitReboot); }),
    btn('Werkseinstellungen', function(){ if (confirm('ALLE Einstellungen löschen (WLAN, Drucker, alles)?') && confirm('Wirklich? Das lässt sich nicht rückgängig machen.')) api('/reset').then(function(){ document.body.innerHTML = '<p class="boot">Zurückgesetzt. Verbinde dich mit dem WLAN „BambuBuddy“ des Geräts.</p>'; }); }, 'dng')
  ]), dbgOut])));
  m.appendChild(h('p', {class:'foot'}, [document.createTextNode('BambuBuddy ' + dv.fw + ' · '), h('a', {href:'/licenses', target:'_blank', text:'Open-Source-Lizenzen'})]));
}
function pwOk(p){ var n = Array.from(p).length; return n >= 8 && n <= 64; }
function securityCard(){
  function pwIn(ph){ var i = txt('', ph, 'password'); i.setAttribute('autocomplete', 'new-password'); i.setAttribute('maxlength', 64); return i; }
  var mode = h('select'), pw = pwIn('mindestens 8 Zeichen'), pw2 = pwIn('noch einmal eingeben'), msg = h('div', {class:'msg'}), out = h('div', {class:'btns'});
  [[0,'Offen, ohne Passwort'],[1,'Mit Passwort'],[2,'Einmal-PIN am Display']].forEach(function(o){ mode.appendChild(h('option', {value:o[0], text:o[1]})); });
  var see = sw(false, function(v){ pw.type = pw2.type = v ? 'text' : 'password'; });
  var rows = [row('Passwort', '8 bis 64 Zeichen, auch Buchstaben und Sonderzeichen.', pw), row('Passwort wiederholen', null, pw2), row('Passwort anzeigen', null, see)];
  var hasPw = false;
  function vis(){ rows.forEach(function(r){ r.classList.toggle('hide', mode.value !== '1'); }); }
  function err(t){ msg.className = 'msg err'; msg.textContent = t; }
  function keepHint(){ pw.placeholder = hasPw ? 'leer lassen zum Behalten' : 'mindestens 8 Zeichen'; }
  vis(); mode.addEventListener('change', vis);
  getJ('/auth/config').then(function(j){ hasPw = !!j.hasPw; mode.value = String(j.mode); vis(); keepHint(); if (j.signedIn) out.appendChild(btn('Diesen Browser abmelden', function(){ post('/auth/logout').then(function(){ tokSet(''); location.reload(); }); })); }).catch(function(){});
  return card('Zugriffsschutz', 'Passwort für diese Weboberfläche. Das Display bleibt ohne Passwort bedienbar.', [row('Zugriff', null, mode)].concat(rows), h('div', null, [h('div', {class:'btns'}, [btn('Speichern', function(){
    var m = mode.value, p = m === '1' ? pw.value.normalize('NFC') : '', p2 = pw2.value.normalize('NFC');
    if (m === '1' && !p && (!hasPw || p2)) return err('Bitte ein Passwort eingeben.');
    if (p && !pwOk(p)) return err('Das Passwort muss 8 bis 64 Zeichen haben.');
    if (p && p !== p2) return err('Die beiden Passwörter sind nicht gleich.');
    post('/auth/config', {mode:m, pw: p || null}).then(function(d){ if (d._ok === false) return err(d.message); tokFrom(d.message, true); if (p) hasPw = true; pw.value = pw2.value = ''; keepHint(); msg.className = 'msg ok'; msg.textContent = m === '0' ? 'Zugriffsschutz aus.' : 'Gespeichert. Dieser Browser bleibt angemeldet.' + (p ? ' Alle anderen wurden abgemeldet.' : ''); saved(); }).catch(function(e){ if (e !== 'auth') err('Gerät nicht erreichbar.'); });
  }, 'pri')]), out, msg]));
}
/* ---------- Online-Update: Version bei GitHub erfragen, das Gerät lädt selbst ---------- */
var REL = null;
function verNum(v){ var m = /^v?(\d+)\.(\d+)(?:\.(\d+))?/.exec(v || ''); return m ? m[1] * 1e6 + m[2] * 1e3 + (+m[3] || 0) : 0; }
function autoUpd(){ try { return localStorage.getItem('bb-upd') !== '0'; } catch(e){ return true; } }
function checkUpdate(){
  return fetch('https://api.github.com/repos/' + S.device.repo + '/releases/latest', {credentials:'omit'}).then(function(r){
    if (r.status === 404) return null;
    if (r.status === 403 || r.status === 429) throw 'GitHub erlaubt gerade keine weiteren Abfragen, bitte in einer Stunde erneut versuchen';
    if (!r.ok) throw 'GitHub meldet Fehler ' + r.status;
    return r.json();
  }).then(function(d){
    REL = null;
    if (!d || verNum(d.tag_name) <= verNum(S.device.fw)) return null;
    var a = (d.assets || []).filter(function(x){ return /^BambuBuddy-/.test(x.name) && x.name.indexOf('BambuBuddy-' + S.device.board + '-') === 0 && /-ota\.bin$/.test(x.name); })[0];
    if (!a) return null;
    if (S.device.otaSlot && a.size > S.device.otaSlot) throw 'Version ' + d.tag_name + ' ist zu groß für dieses Gerät';
    REL = {ver:d.tag_name, url:a.browser_download_url, notes:d.body || ''};
    return REL;
  });
}
function onlineCard(){
  var msg = h('div', {class:'msg'}), notes = h('div', {class:'notes hide'}), bar = h('div'), prog = h('div', {class:'prog hide'}, [bar]);
  var inst = btn('Jetzt installieren', install, 'pri'), chk = btn('Nach Updates suchen', check); inst.classList.add('hide');
  function say(t, c){ msg.className = 'msg' + (c ? ' ' + c : ''); msg.textContent = t; }
  function show(r){ inst.classList.toggle('hide', !r); notes.classList.toggle('hide', !r || !r.notes); if (r){ notes.textContent = r.notes; say('Version ' + r.ver + ' ist verfügbar.', 'ok'); } }
  function check(){ chk.disabled = true; say('Suche…'); checkUpdate().then(function(r){ show(r); if (!r) say('Du hast die neueste Version (' + S.device.fw + ').', 'ok'); })
    .catch(function(e){ say(typeof e === 'string' ? e : 'GitHub ist nicht erreichbar. Hat dein Browser Internet?', 'err'); }).then(function(){ chk.disabled = false; }); }
  function install(){
    if (!REL || !confirm('Version ' + REL.ver + ' installieren? Das dauert etwa ein bis zwei Minuten. Das Display dabei nicht ausschalten.')) return;
    inst.disabled = chk.disabled = true; prog.classList.remove('hide'); bar.style.width = '0'; say('Startet…');
    var ver = REL.ver;
    function fail(t){ inst.disabled = chk.disabled = false; say('Update fehlgeschlagen: ' + t + '. Deine bisherige Version läuft weiter.', 'err'); }
    post('/ota/auto', {url:REL.url}).then(function(d){
      if (d._ok === false || d.error) return fail(d.error || d.message || 'unbekannter Fehler');
      var lost = 0, last = 0;
      (function poll(){ setTimeout(function(){
        getJ('/ota/status').then(function(s){
          lost = 0; last = s.progress || 0; bar.style.width = last + '%';
          if (s.status === 'done'){ say('Fertig, das Gerät startet neu…', 'ok'); return waitReboot(); }
          if (/^failed/.test(s.status)) return fail(s.status.replace(/^failed:? ?/, ''));
          if (s.status === 'already_current') return fail('der Server hat keine neue Datei geliefert');
          say('Lädt ' + ver + '… ' + last + ' %'); poll();
        }).catch(function(e){ if (e === 'auth') return; if (++lost > 8){ if (last >= 90) return waitReboot(); return fail('Verbindung zum Gerät verloren'); } poll(); });
      }, 1000); })();
    }).catch(function(e){ if (e !== 'auth') fail('Gerät nicht erreichbar'); });
  }
  if (REL) show(REL);
  return card('Online-Update', 'Installiert: ' + S.device.fw + '. Einstellungen bleiben erhalten.', [
    row('Automatisch suchen', 'Dein Browser fragt einmal am Tag bei GitHub nach einer neuen Version. Installiert wird nur, wenn du es startest.', sw(autoUpd(), function(v){ try { localStorage.setItem('bb-upd', v ? '1' : '0'); } catch(e){} }))
  ], h('div', null, [h('div', {class:'btns'}, [inst, chk]), msg, notes, prog]));
}
function updateHint(){
  function banner(){ var m = $('main'); if (REL && curPage === 'home' && m && !$('updb')) m.prepend(h('div', {id:'updb', class:'updb'}, [h('span', {text:'Neue Version ' + REL.ver + ' verfügbar'}), btn('Ansehen', function(){ go('system'); }, 'pri')])); }
  if (REL) return banner();
  if (!autoUpd()) return;
  try { if (Date.now() - (+localStorage.getItem('bb-chk') || 0) < 864e5) return; } catch(e){}
  checkUpdate().then(function(r){ if (r) banner(); else try { localStorage.setItem('bb-chk', Date.now()); } catch(e){} }).catch(function(){});
}

function ota(file, bar, prog, msg){
  var f = file.files[0];
  if (!f) return toast('Bitte zuerst eine .bin-Datei wählen');
  if (!/\.bin$/i.test(f.name)) return toast('Die Datei muss auf .bin enden');
  if (/full\.bin$/i.test(f.name)) return toast('Die „Full.bin“ ist nur für den USB-Flasher – bitte die „ota.bin“ nehmen');
  if (f.size < 32768) return toast('Datei zu klein');
  if (S.device.otaSlot && f.size > S.device.otaSlot) return toast('Datei zu groß für den Update-Speicher');
  if (/^Bambu(Buddy|Helper)-/i.test(f.name) && !/-cyd-/i.test(f.name)) return toast('Diese Datei ist für ein anderes Board');
  if (!confirm('Firmware „' + f.name + '“ installieren und neu starten?')) return;
  prog.classList.remove('hide'); bar.style.width = '0'; msg.className = 'msg'; msg.textContent = 'Lädt hoch…';
  var fd = new FormData(); fd.append('firmware', f);
  var x = new XMLHttpRequest(); x.open('POST', '/ota/upload', true);
  if (tokGet()) x.setRequestHeader('X-BH-Session', tokGet());
  x.upload.onprogress = function(e){ if (e.lengthComputable){ var p = Math.round(e.loaded / e.total * 100); bar.style.width = p + '%'; msg.textContent = p < 100 ? 'Lädt hoch… ' + p + '%' : 'Wird installiert…'; } };
  x.onload = function(){ var d = {}; try { d = JSON.parse(x.responseText); } catch(e){}
    if (d.status === 'ok'){ msg.className = 'msg ok'; msg.textContent = 'Erfolgreich – startet neu…'; waitReboot(); }
    else { msg.className = 'msg err'; msg.textContent = 'Update fehlgeschlagen: ' + (d.message === 'Invalid firmware file' ? 'ungültige Datei oder falsches Board' : (d.message || 'unbekannter Fehler')); } };
  x.onerror = function(){ msg.className = 'msg err'; msg.textContent = 'Upload abgebrochen – Verbindung verloren.'; };
  x.send(fd);
}
function waitReboot(){
  clearTimeout(pollT); toast('Gerät startet neu…');
  var t0 = Date.now(), last = null, off = false;
  (function poll(){
    if (Date.now() - t0 > 120000) return toast('Dauert zu lange – Seite bitte neu laden');
    var c = new AbortController(), to = setTimeout(function(){ c.abort(); }, 3000);
    fetch('/status?_=' + Date.now(), {cache:'no-store', signal:c.signal}).then(function(r){ return r.json(); }).then(function(d){
      clearTimeout(to);
      /* Ein schneller Neustart fällt zwischen zwei Abfragen: dann verrät ihn die Laufzeit. */
      if (off || (last != null && d.uptime < last)) return location.reload();
      last = d.uptime; setTimeout(poll, 1500);
    }).catch(function(){ clearTimeout(to); off = true; setTimeout(poll, 1500); });
  })();
}

/* ---------- Anmeldung ---------- */
function showLogin(mode){
  if (loginShown) return; loginShown = true; clearTimeout(pollT);
  var app = $('app'); app.innerHTML = '';
  var byPin = mode === 2;
  var pin = h('input', byPin ? {type:'text', inputmode:'numeric', maxlength:6, autocomplete:'one-time-code', placeholder:'PIN', style:'width:100%;font-size:20px;letter-spacing:4px;text-align:center'}
                             : {type:'password', maxlength:64, autocomplete:'current-password', autocapitalize:'none', spellcheck:'false', placeholder:'Passwort', style:'width:100%;font-size:16px'});
  var keep = sel([[30,'30 Tage merken'],[7,'7 Tage merken'],[0,'Nur bis der Browser schließt']], 30, function(){});
  keep.style.maxWidth = '100%'; keep.style.width = '100%';
  var msg = h('div', {class:'msg'});
  function signIn(){
    var p = pin.value.normalize('NFC'); if (!p){ msg.className = 'msg err'; msg.textContent = byPin ? 'Bitte PIN eingeben.' : 'Bitte Passwort eingeben.'; return; }
    msg.className = 'msg'; msg.textContent = 'Prüfe…';
    fetch('/auth/login', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body:'pw=' + encodeURIComponent(p) + '&remember=' + keep.value, credentials:'same-origin'})
      .then(function(r){ return r.text().then(function(t){ return {ok:r.ok, t:t}; }); })
      .then(function(r){
        if (!r.ok){ msg.className = 'msg err'; msg.textContent = r.t || 'Anmeldung fehlgeschlagen.'; pin.select(); return; }
        tokFrom(r.t, keep.value !== '0'); loginShown = false; start();
      }).catch(function(){ msg.className = 'msg err'; msg.textContent = 'Gerät nicht erreichbar.'; });
  }
  pin.addEventListener('keydown', function(e){ if (e.key === 'Enter') signIn(); });
  var showBtn = btn(byPin ? 'PIN am Display zeigen' : 'Passwort vergessen?', function(){
    fetch('/auth/showpin', {method:'POST'}).then(function(r){ return r.text().then(function(t){ msg.className = r.ok ? 'msg ok' : 'msg err'; msg.textContent = r.ok ? (byPin ? 'Die PIN steht jetzt 2 Minuten auf dem Display.' : 'Auf dem Display steht jetzt 2 Minuten lang eine Einmal-PIN. Gib sie oben statt des Passworts ein.') : t; if (r.ok) pin.value = ''; pin.focus(); }); }).catch(function(){ msg.className = 'msg err'; msg.textContent = 'Gerät nicht erreichbar.'; });
  });
  app.appendChild(h('main', {style:'max-width:380px;margin-top:10vh'}, [
    h('div', {style:'display:flex;align-items:center;gap:10px;margin-bottom:16px'}, [h('div', {class:'logo', text:'B'}), h('span', {class:'brand', text:'BambuBuddy'})]),
    card('Anmelden', byPin ? 'Tippe auf „PIN am Display zeigen“ und gib dann die PIN vom Display ein.' : 'Gib das Passwort für die Weboberfläche ein.', [
      h('div', {class:'row stack first'}, [pin]), byPin ? null : row('Passwort anzeigen', null, sw(false, function(v){ pin.type = v ? 'text' : 'password'; })), h('div', {class:'row stack'}, [keep])
    ], h('div', null, [h('div', {class:'btns'}, [btn('Anmelden', signIn, 'pri'), showBtn]), msg]))
  ]));
  pin.focus();
}

/* ---------- Start ---------- */
function reload(page){ return getJ('/api/config').then(function(c){ S = c; go(page || curPage); }); }
var hashBound = false;
function start(){ getJ('/api/config').then(function(c){
  S = c; shell();
  var p = (location.hash || '').slice(1);
  go(PAGES.some(function(x){ return x[0] === p; }) ? p : 'home');
  if (!hashBound){ hashBound = true; window.addEventListener('hashchange', function(){ var q = (location.hash || '').slice(1); if (S && q !== curPage && PAGES.some(function(x){ return x[0] === q; })) go(q); }); }
}).catch(function(e){
  if (e === 'auth') return;
  $('app').innerHTML = '<p class="boot">Einstellungen konnten nicht geladen werden (' + esc(e) + '). <a href="/">Neu laden</a></p>';
}); }
start();

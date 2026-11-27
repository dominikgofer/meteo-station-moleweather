#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"WEATHER(
<!doctype html>
<html lang="pl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Stacja Meteo — MoleWeather</title>
<style>
  * { box-sizing: border-box; }
  body {
    margin: 0;
    background: #eef2f6;
    color: #1e293b;
    font: 15px/1.45 system-ui, -apple-system, sans-serif;
  }
  main {
    max-width: 1120px;
    margin: 0 auto;
    padding: 18px;
  }
  header {
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    align-items: center;
    gap: 12px;
    margin-bottom: 14px;
  }
  h1 { font-size: 24px; margin: 0; }
  h2 { font-size: 17px; margin: 0 0 12px; }
  .toolbar { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; }
  .badge {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    padding: 6px 12px;
    border-radius: 999px;
    background: #dcfce7;
    color: #166534;
    font-weight: 600;
    font-size: 13px;
  }
  .badge.warn { background: #fef3c7; color: #92400e; }
  .badge.err { background: #fee2e2; color: #991b1b; }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: currentColor; }
  button, select {
    font: inherit;
    padding: 7px 12px;
    border: 1px solid #cbd5e1;
    border-radius: 8px;
    background: #fff;
    color: #1e293b;
    cursor: pointer;
  }
  button:hover { background: #f8fafc; border-color: #94a3b8; }
  .muted { color: #64748b; font-size: 13px; margin: 4px 0 0; }
  #cards {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
    gap: 12px;
    margin: 16px 0;
  }
  article, section, details {
    background: #fff;
    border: 1px solid #dce3ec;
    border-radius: 12px;
    padding: 15px;
    box-shadow: 0 1px 2px rgba(15, 23, 42, 0.04);
  }
  article {
    cursor: pointer;
    transition: border-color .15s, transform .1s;
  }
  article:hover { border-color: #60a5fa; transform: translateY(-1px); }
  article.active { border-color: #2563eb; box-shadow: 0 0 0 2px rgba(37, 99, 235, 0.15); }
  article span { display: block; min-height: 36px; color: #475569; font-size: 13px; }
  article strong { display: block; margin: 6px 0 2px; font-size: 27px; letter-spacing: -0.02em; }
  article small { color: #64748b; font-size: 12px; }
  section, details { margin-bottom: 16px; }
  .chart-head {
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    align-items: center;
    gap: 10px;
  }
  #chart { display: block; width: 100%; height: 270px; margin-top: 12px; }
  summary { cursor: pointer; font-weight: 650; user-select: none; }
  .log-bar {
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    align-items: center;
    gap: 8px;
    margin: 10px 0 8px;
  }
  #console {
    background: #0f172a;
    color: #e2e8f0;
    padding: 12px;
    border-radius: 8px;
    max-height: 300px;
    overflow: auto;
    font: 12px/1.5 ui-monospace, SFMono-Regular, Consolas, monospace;
    margin: 0;
  }
  .log-line { white-space: pre-wrap; word-break: break-word; }
  .log-err { color: #fca5a5; }
  .log-ok { color: #86efac; }
  .log-net { color: #93c5fd; }
</style>
</head>
<body>
<main>
  <header>
    <div>
      <h1>Stacja Meteo — MoleWeather</h1>
      <p id="sample" class="muted">Oczekiwanie na pierwszy pomiar...</p>
    </div>
    <div class="toolbar">
      <span id="battery" class="badge" style="background:#e0f2fe;color:#0369a1;">Bateria: --</span>
      <span id="status" class="badge warn" role="status"><span class="dot"></span>Łączenie ze stacją...</span>
      <button id="refreshBtn" type="button">Odśwież teraz</button>
    </div>
  </header>

  <div id="cards"></div>

  <section>
    <div class="chart-head">
      <h2>Historia pomiarów</h2>
      <div>
        <label for="metric" class="muted" style="margin-right:6px;">Parametr:</label>
        <select id="metric"></select>
      </div>
    </div>
    <canvas id="chart" aria-label="Wykres pomiarów"></canvas>
    <p id="chartNote" class="muted">Kliknij dowolną kartę powyżej, aby zmienić wykres.</p>
  </section>

  <section>
    <h2>Lokalizacja stacji (GPS)</h2>
    <p id="gps" style="margin:0;">Oczekiwanie na sygnał GPS...</p>
  </section>

  <section>
    <h2>Zarządzanie stacją</h2>
    <div class="toolbar" style="gap:10px;margin-bottom:12px;">
      <label class="muted">
        Interwał bez Wi-Fi (min):
        <input id="sleepMinInput" type="number" min="1" max="1440" step="1" style="width:95px;padding:6px 8px;border:1px solid #cbd5e1;border-radius:8px;margin-left:4px;">
      </label>
      <button id="saveSettingsBtn" type="button">Zapisz interwał</button>
    </div>
    <div class="toolbar" style="gap:10px;">
      <a href="/api/csv" download="dane.csv" style="text-decoration:none;">
        <button type="button">Pobierz CSV</button>
      </a>
      <button id="clearDataBtn" type="button" style="border-color:#fca5a5;color:#991b1b;">Wyczyść dane</button>
      <button id="powerOffBtn" type="button" style="background:#1e293b;color:#fff;border-color:#1e293b;">Wyłącz stację</button>
    </div>
    <p id="settingsMsg" class="muted">np. 5 min, 15 min, 60 min (1 godz.). Wyłączona stacja budzi się tylko przyciskiem.</p>
  </section>

  <details id="debug" hidden>
    <summary>Konsola logów (Debug)</summary>
    <div class="log-bar">
      <span id="debugStats" class="muted"></span>
      <div class="toolbar">
        <label class="muted" style="display:flex;align-items:center;gap:5px;cursor:pointer;">
          <input id="autoScroll" type="checkbox" checked> Auto-przewijanie
        </label>
        <button id="copyLogs" type="button">Kopiuj logi</button>
      </div>
    </div>
    <div id="console">Oczekiwanie na logi...</div>
  </details>
</main>

<script>
'use strict';
const $ = id => document.getElementById(id);

const metrics = [
  { idx: 0, name: 'Temperatura pow.', unit: '°C', digits: 1 },
  { idx: 1, name: 'Wilgotność', unit: '%', digits: 1 },
  { idx: 2, name: 'Ciśnienie', unit: 'hPa', digits: 1 },
  { idx: 4, name: 'PM1.0', unit: 'µg/m³', digits: 1 },
  { idx: 5, name: 'PM2.5', unit: 'µg/m³', digits: 1 },
  { idx: 6, name: 'PM10', unit: 'µg/m³', digits: 1 },
  { idx: 7, name: 'Ozon O3', unit: 'ppm', digits: 2 },
  { idx: 8, name: 'Dwutlenek azotu NO2', unit: 'ppm', digits: 3 }
];

metrics.forEach((m, i) => {
  const card = document.createElement('article');
  card.id = 'card' + i;
  card.innerHTML = '<span>' + m.name + '</span><strong id="v' + i + '">--</strong><small>' + m.unit + '</small>';
  card.addEventListener('click', () => {
    $('metric').value = String(i);
    highlightCard();
    drawChart();
  });
  $('cards').appendChild(card);
  $('metric').add(new Option(m.name + ' (' + m.unit + ')', i));
});

let readings = [], boot = '', lastId = 0, info = null;
let receivedAt = 0, online = false, rawLogs = '';
let refreshTimer = null, inFlight = false, settingsLoaded = false;

const latest = () => readings[readings.length - 1];
const fmt = (v, d) => Number.isFinite(v) ? v.toFixed(d) : '--';

function highlightCard() {
  const sel = Number($('metric').value);
  metrics.forEach((_, i) => $('card' + i).classList.toggle('active', i === sel));
}

function uptime(ms) {
  const s = Math.floor(ms / 1000);
  return Math.floor(s / 3600) + ':' + String(Math.floor(s / 60) % 60).padStart(2, '0') + ':' + String(s % 60).padStart(2, '0');
}

function formatAxisTime(tVal, spanSec, useUtc) {
  if (useUtc) {
    const iso = new Date(tVal * 1000).toISOString();
    if (spanSec >= 86400) {
      return iso.slice(8, 10) + '.' + iso.slice(5, 7) + ' ' + iso.slice(11, 16);
    }
    if (spanSec >= 3600) {
      return iso.slice(11, 16);
    }
    return iso.slice(11, 19);
  }
  return uptime(Math.max(0, tVal) * 1000);
}

function setStatus(cls, text) {
  const el = $('status');
  el.className = 'badge ' + cls;
  el.innerHTML = '<span class="dot"></span>' + text;
}

function paintStatus() {
  if (!info || !latest()) return;
  const age = Math.max(0, info.uptimeMs - latest().ms + performance.now() - receivedAt);
  const stale = !online || age > Math.max(12000, 3 * info.sampleMs);
  if (!online) {
    setStatus('err', 'Rozłączono — ponawianie...');
  } else if (stale) {
    setStatus('warn', 'Nieaktualne (' + (age / 1000).toFixed(0) + ' s)');
  } else {
    setStatus('', 'Połączono | wiek: ' + (age / 1000).toFixed(1) + ' s');
  }
}

async function request(path, asText = false) {
  const ctrl = new AbortController();
  const t = setTimeout(() => ctrl.abort(), 7000);
  try {
    const res = await fetch(path, { cache: 'no-store', signal: ctrl.signal });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    return await (asText ? res.text() : res.json());
  } finally {
    clearTimeout(t);
  }
}

function renderLogs(text) {
  rawLogs = text;
  const box = $('console');
  const lines = text.split('\n').filter(Boolean);
  if (!lines.length) {
    box.textContent = 'Brak logów.';
    return;
  }
  box.innerHTML = '';
  const frag = document.createDocumentFragment();
  lines.forEach(line => {
    const div = document.createElement('div');
    div.className = 'log-line';
    if (/ERROR|failed|unavailable|CRITICAL/i.test(line)) div.classList.add('log-err');
    else if (/Sample #|ready|successfully|acquired/i.test(line)) div.classList.add('log-ok');
    else if (/Wi-Fi|Button|AP|GPS/i.test(line)) div.classList.add('log-net');
    div.textContent = line;
    frag.appendChild(div);
  });
  box.appendChild(frag);
  if ($('autoScroll').checked) box.scrollTop = box.scrollHeight;
}

async function fetchLogs() {
  try {
    const text = await request('/api/logs', true);
    renderLogs(text);
  } catch (e) {
    $('console').textContent = 'Błąd pobierania logów: ' + e.message;
  }
}

function lastValidValue(dataIdx) {
  for (let i = readings.length - 1; i >= 0; i--) {
    const r = readings[i];
    if (Array.isArray(r.v) && Number.isFinite(r.v[dataIdx])) {
      return r.v[dataIdx];
    }
  }
  return NaN;
}

async function refresh() {
  if (inFlight) return;
  inFlight = true;
  clearTimeout(refreshTimer);
  try {
    const d = await request('/api/data?boot=' + encodeURIComponent(boot) + '&after=' + lastId);
    if (boot !== d.boot) {
      readings = [];
      lastId = 0;
      boot = d.boot;
    }
    if (Array.isArray(d.rows)) {
      d.rows.forEach(r => {
        if (r.id > lastId) {
          readings.push(r);
          lastId = r.id;
        }
      });
    }
    readings = readings.slice(-(d.capacity || 120));
    info = d;
    receivedAt = performance.now();
    online = true;

    if (Number.isFinite(d.batPct) && Number.isFinite(d.batV)) {
      $('battery').textContent = 'Bateria: ' + d.batPct + '% (' + d.batV.toFixed(2) + ' V)';
    }
    if (!settingsLoaded && Number.isFinite(d.sleepSec)) {
      $('sleepMinInput').value = d.sleepSec > 0 ? Math.max(1, Math.round(d.sleepSec / 60)) : 15;
      if (d.sleepSec === 0) {
        $('settingsMsg').textContent = 'Stacja jest obecnie WYŁĄCZONA. Kliknij "Zapisz interwał", aby ją włączyć.';
      }
      settingsLoaded = true;
    }

    paintStatus();
    const r = latest();
    if (r) {
      metrics.forEach((m, i) => {
        $('v' + i).textContent = fmt(lastValidValue(m.idx), m.digits);
      });
      const timeStr = r.utc
        ? new Date(r.utc * 1000).toISOString().replace('T', ' ').replace('.000Z', ' UTC')
        : 'brak RTC';
      $('sample').textContent = 'Pomiar #' + r.id + ' | czas pracy: ' + uptime(r.ms) + ' | ' + timeStr;
      $('gps').textContent = r.fix
        ? 'Współrzędne: ' + fmt(r.lat, 6) + ', ' + fmt(r.lon, 6) + ' | wysokość: ' + fmt(r.alt, 1) + ' m | satelity: ' + r.sats
        : 'Brak fixa GPS | widoczne satelity: ' + r.sats;
    }

    $('debug').hidden = !d.debug;
    $('debugStats').textContent = 'Wolny RAM: ' + d.freeHeap + ' B | Klienci Wi-Fi: ' + d.clients;
    drawChart();

    if (d.debug && $('debug').open) {
      await fetchLogs();
    }
  } catch (e) {
    online = false;
    setStatus('err', 'Błąd: ' + e.message);
  } finally {
    inFlight = false;
    refreshTimer = setTimeout(refresh, 2000);
  }
}

function drawChart() {
  const canvas = $('chart');
  const w = canvas.clientWidth;
  const h = canvas.clientHeight;
  if (w < 10 || h < 10) return;

  const ratio = Math.min(window.devicePixelRatio || 1, 2);
  canvas.width = Math.round(w * ratio);
  canvas.height = Math.round(h * ratio);
  const ctx = canvas.getContext('2d');
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
  ctx.clearRect(0, 0, w, h);
  ctx.font = '12px system-ui, sans-serif';

  const m = metrics[Number($('metric').value)];
  const good = readings.filter(r => Array.isArray(r.v) && Number.isFinite(r.v[m.idx]));

  if (!good.length) {
    ctx.fillStyle = '#64748b';
    ctx.fillText('Brak poprawnych pomiarów dla tego parametru.', 16, 36);
    $('chartNote').textContent = 'Oczekiwanie na dane z czujnika.';
    return;
  }

  const vals = good.map(r => r.v[m.idx]);
  const minV = Math.min(...vals);
  const maxV = Math.max(...vals);
  const avgV = vals.reduce((a, b) => a + b, 0) / vals.length;

  const span = maxV - minV;
  const pad = Math.max(span * 0.15, Math.abs(maxV) * 0.01, 0.1);
  const lo = minV - pad;
  const hi = maxV + pad;

  const left = 58, right = 18, top = 16, bottom = 34;
  const pw = Math.max(1, w - left - right);
  const ph = Math.max(1, h - top - bottom);

  // Proporcjonalna oś czasu (preferujemy RTC UTC, przy braku RTC używamy r.ms)
  const useUtc = good.every(r => Number.isFinite(r.utc) && r.utc > 1000000000);
  const times = good.map((r, idx) => useUtc ? r.utc : (Number.isFinite(r.ms) ? r.ms / 1000 : idx));
  const tMin = Math.min(...times);
  const tMax = Math.max(...times);
  const tSpan = tMax - tMin;

  const x = idx => (good.length === 1 || tSpan <= 0)
    ? left + pw / 2
    : left + ((times[idx] - tMin) / tSpan) * pw;
  const y = r => top + ((hi - r.v[m.idx]) / (hi - lo)) * ph;

  // Siatka pozioma i etykiety osi Y
  for (let i = 0; i <= 4; i++) {
    const yy = top + (i * ph) / 4;
    ctx.strokeStyle = '#e2e8f0';
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(left, yy);
    ctx.lineTo(left + pw, yy);
    ctx.stroke();

    ctx.fillStyle = '#475569';
    ctx.textAlign = 'right';
    ctx.fillText((hi - (i * (hi - lo)) / 4).toFixed(m.digits), left - 8, yy + 4);
  }

  // Siatka pionowa i etykiety osi czasu X
  ctx.fillStyle = '#64748b';
  if (good.length === 1 || tSpan <= 0) {
    ctx.textAlign = 'center';
    ctx.fillText(formatAxisTime(tMin, 0, useUtc), left + pw / 2, h - 10);
  } else {
    const tickCount = w < 460 ? 2 : 4;
    for (let i = 0; i <= tickCount; i++) {
      const frac = i / tickCount;
      const xx = left + frac * pw;
      const tVal = tMin + frac * tSpan;

      if (i > 0 && i < tickCount) {
        ctx.strokeStyle = '#f1f5f9';
        ctx.lineWidth = 1;
        ctx.beginPath();
        ctx.moveTo(xx, top);
        ctx.lineTo(xx, top + ph);
        ctx.stroke();
      }

      ctx.textAlign = i === 0 ? 'left' : (i === tickCount ? 'right' : 'center');
      ctx.fillText(formatAxisTime(tVal, tSpan, useUtc), xx, h - 10);
    }
  }

  // Wypełnienie pod wykresem
  if (good.length > 1) {
    ctx.fillStyle = 'rgba(37, 99, 235, 0.10)';
    ctx.beginPath();
    ctx.moveTo(x(0), top + ph);
    good.forEach((r, idx) => ctx.lineTo(x(idx), y(r)));
    ctx.lineTo(x(good.length - 1), top + ph);
    ctx.closePath();
    ctx.fill();
  }

  // Linia wykresu
  ctx.strokeStyle = '#2563eb';
  ctx.lineWidth = 2.2;
  ctx.beginPath();
  good.forEach((r, idx) => {
    if (idx === 0) ctx.moveTo(x(idx), y(r));
    else ctx.lineTo(x(idx), y(r));
  });
  ctx.stroke();

  // Punkty
  ctx.fillStyle = '#1d4ed8';
  good.forEach((r, idx) => {
    ctx.beginPath();
    ctx.arc(x(idx), y(r), good.length === 1 ? 4.5 : 2.8, 0, Math.PI * 2);
    ctx.fill();
  });

  $('chartNote').textContent =
    'Próbek: ' + good.length +
    ' | Min: ' + minV.toFixed(m.digits) + ' ' + m.unit +
    ' | Śr: ' + avgV.toFixed(m.digits) + ' ' + m.unit +
    ' | Max: ' + maxV.toFixed(m.digits) + ' ' + m.unit;
}

$('metric').addEventListener('change', () => { highlightCard(); drawChart(); });
$('refreshBtn').addEventListener('click', refresh);
$('debug').addEventListener('toggle', () => { if ($('debug').open) fetchLogs(); });
$('copyLogs').addEventListener('click', () => {
  if (navigator.clipboard && rawLogs) navigator.clipboard.writeText(rawLogs);
});

$('saveSettingsBtn').addEventListener('click', async () => {
  const m = Math.round(Number($('sleepMinInput').value));
  if (!Number.isFinite(m) || m < 1 || m > 1440) {
    $('settingsMsg').textContent = 'Podaj liczbę minut od 1 do 1440.';
    return;
  }
  $('settingsMsg').textContent = 'Zapisywanie...';
  try {
    const res = await fetch('/api/settings?sleepMin=' + encodeURIComponent(m), { method: 'POST', cache: 'no-store' });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();
    const savedMin = Number.isFinite(data.sleepMin) ? data.sleepMin : Math.round(data.sleepSec / 60);
    $('sleepMinInput').value = savedMin;
    $('settingsMsg').textContent = 'Zapisano! Stacja będzie budzić się co ' + savedMin + ' min.';
  } catch (e) {
    $('settingsMsg').textContent = 'Błąd zapisu: ' + e.message;
  }
});

$('clearDataBtn').addEventListener('click', async () => {
  if (!confirm('Na pewno usunąć wszystkie zapisane pomiary z karty SD?')) return;
  try {
    const res = await fetch('/api/clear', { method: 'POST', cache: 'no-store' });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    readings = [];
    lastId = 0;
    metrics.forEach((_, i) => $('v' + i).textContent = '--');
    drawChart();
    $('settingsMsg').textContent = 'Dane zostały wyczyszczone.';
    refresh();
  } catch (e) {
    $('settingsMsg').textContent = 'Błąd czyszczenia: ' + e.message;
  }
});

$('powerOffBtn').addEventListener('click', async () => {
  if (!confirm('Wyłączyć stację? Aby ją włączyć ponownie, naciśnij przycisk Wi-Fi i zapisz interwał.')) return;
  try {
    await fetch('/api/poweroff', { method: 'POST', cache: 'no-store' });
    setStatus('warn', 'Stacja wyłączona (uśpiona)');
    $('settingsMsg').textContent = 'Stacja została wyłączona. Połączenie Wi-Fi zaraz zniknie.';
  } catch (e) {
    $('settingsMsg').textContent = 'Błąd wyłączania: ' + e.message;
  }
});

window.addEventListener('resize', drawChart);
setInterval(paintStatus, 1000);
highlightCard();
drawChart();
refresh();
</script>
</body>
</html>
)WEATHER";
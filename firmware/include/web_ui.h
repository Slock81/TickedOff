#pragma once

#include <pgmspace.h>

namespace tickedoff {

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>TickedOff Clock</title>
<style>
:root{--bg:#0f1218;--card:#181d27;--border:#293244;--fg:#e8edf5;--muted:#93a0b8;--accent:#3b82f6;--ok:#22c55e;--warn:#f59e0b;--err:#ef4444}
*{box-sizing:border-box}
body{margin:0;padding:16px;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg);line-height:1.4}
.wrap{max-width:680px;margin:0 auto}
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:16px;padding-bottom:12px;border-bottom:1px solid var(--border)}
h1{margin:0;font-size:1.35rem;letter-spacing:.3px}
.badge{padding:3px 10px;border-radius:999px;font-size:.78rem;font-weight:600;background:#243047;color:var(--fg)}
.badge.ok{background:rgba(34,197,94,.18);color:#4ade80}
.badge.warn{background:rgba(245,158,11,.18);color:#fbbf24}
.card{background:var(--card);border:1px solid var(--border);border-radius:12px;padding:16px;margin-bottom:14px}
.card h2{margin:0 0 12px;font-size:1rem;color:#c7d2e5}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.stat{background:#121620;border:1px solid var(--border);border-radius:8px;padding:10px}
.stat .k{font-size:.74rem;color:var(--muted);text-transform:uppercase;letter-spacing:.4px}
.stat .v{font-size:1rem;font-weight:600;margin-top:3px;word-break:break-word}
label{display:block;font-size:.86rem;color:#c7d2e5;margin:10px 0 4px}
input[type=text],input[type=password],input[type=number],input[type=time],select{width:100%;padding:9px 10px;border-radius:8px;border:1px solid var(--border);background:#10141d;color:var(--fg);font-size:.92rem}
.row{display:flex;gap:10px;flex-wrap:wrap}
.row>div{flex:1;min-width:140px}
.chk{display:flex;align-items:center;gap:8px;margin:10px 0;font-size:.9rem;cursor:pointer}
.chk input{width:18px;height:18px;accent-color:var(--accent)}
button{background:var(--accent);color:#fff;border:0;border-radius:8px;padding:10px 16px;font-size:.92rem;font-weight:600;cursor:pointer}
button.sec{background:#273247;color:var(--fg)}
button.danger{background:#991b1b}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}
.msg{margin-top:10px;padding:10px;border-radius:8px;font-size:.88rem;display:none}
.msg.ok{display:block;background:rgba(34,197,94,.16);color:#86efac}
.msg.err{display:block;background:rgba(239,68,68,.18);color:#fca5a5}
.hint{font-size:.78rem;color:var(--muted);margin-top:4px}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <h1>TickedOff Clock</h1>
    <span id="syncBadge" class="badge">Loading...</span>
  </header>

  <div class="card">
    <h2>Live Status (LAN-Only)</h2>
    <div class="grid">
      <div class="stat"><div class="k">Local Time</div><div class="v" id="stLocal">--</div></div>
      <div class="stat"><div class="k">UTC Time</div><div class="v" id="stUtc">--</div></div>
      <div class="stat"><div class="k">Timezone</div><div class="v" id="stTz">--</div></div>
      <div class="stat"><div class="k">Last NTP Sync</div><div class="v" id="stSync">--</div></div>
      <div class="stat"><div class="k">Indoor Sensor</div><div class="v" id="stIndoor">--</div></div>
      <div class="stat"><div class="k">Outdoor Weather</div><div class="v" id="stOutdoor">--</div></div>
      <div class="stat"><div class="k">Birthday</div><div class="v" id="stBday">--</div></div>
      <div class="stat"><div class="k">Network</div><div class="v" id="stNet">--</div></div>
    </div>
  </div>

  <div class="card">
    <h2>Time &amp; Timezone</h2>
    <label for="tzSelect">IANA Timezone (Automatic DST)</label>
    <div class="row">
      <div style="flex:2"><select id="tzSelect"></select></div>
      <div style="flex:0 0 auto;display:flex;align-items:flex-end"><button type="button" class="sec" onclick="detectTz()">Use Browser TZ</button></div>
    </div>
    <div class="hint">POSIX rule: <code id="tzPosixPreview">UTC0</code></div>
    <div class="row">
      <div>
        <label for="time24h">Clock Format</label>
        <select id="time24h">
          <option value="0">12-hour (AM/PM)</option>
          <option value="1">24-hour</option>
        </select>
      </div>
      <div>
        <label for="dateMd">Date Format</label>
        <select id="dateMd">
          <option value="1">MM/DD</option>
          <option value="0">DD/MM</option>
        </select>
      </div>
    </div>
    <label class="chk"><input type="checkbox" id="leadingZero"> Show leading zero on hours (e.g. 09:30)</label>
    <label class="chk"><input type="checkbox" id="showWeekdayBar"> Show bottom weekday bar</label>
    <label class="chk"><input type="checkbox" id="sundayFirst"> Week starts on Sunday</label>
    <label for="ntpServer">NTP Server</label>
    <input type="text" id="ntpServer" maxlength="63" placeholder="pool.ntp.org">
  </div>

  <div class="card">
    <h2>Display, Units &amp; Night Schedule</h2>
    <div class="row">
      <div>
        <label for="tempF">Temperature Unit</label>
        <select id="tempF">
          <option value="1">Fahrenheit (&deg;F)</option>
          <option value="0">Celsius (&deg;C)</option>
        </select>
      </div>
      <div>
        <label for="tempOff">Indoor Temp Offset (&deg;C)</label>
        <input type="number" id="tempOff" step="0.5" min="-15" max="15">
      </div>
    </div>
    <div class="row">
      <div>
        <label for="brightness">Manual Brightness (1-120)</label>
        <input type="number" id="brightness" min="1" max="120">
      </div>
      <div>
        <label for="timeSec">Time Page Duration (sec, 0=manual)</label>
        <input type="number" id="timeSec" min="0" max="300">
      </div>
      <div>
        <label for="pageSec">Other Pages Duration (sec, 0=manual)</label>
        <input type="number" id="pageSec" min="0" max="120">
      </div>
    </div>
    <label class="chk"><input type="checkbox" id="autoBr"> Auto-brightness (LDR light sensor)</label>
    <div style="margin-top:10px;font-size:.86rem;color:#c7d2e5">Daytime Visible Pages</div>
    <div class="row">
      <label class="chk"><input type="checkbox" id="pgTime"> Time</label>
      <label class="chk"><input type="checkbox" id="pgDate"> Date</label>
      <label class="chk"><input type="checkbox" id="pgWx"> Outdoor Weather</label>
      <label class="chk"><input type="checkbox" id="pgIn"> Indoor Temp/RH</label>
      <label class="chk"><input type="checkbox" id="pgBday"> Birthday Countdown</label>
    </div>
    <label class="chk"><input type="checkbox" id="nightEn"> Enable Nighttime Mode (dimming &amp; night-only pages)</label>
    <div class="row">
      <div><label for="nightStart">Night Start</label><input type="time" id="nightStart"></div>
      <div><label for="nightEnd">Night End</label><input type="time" id="nightEnd"></div>
      <div><label for="nightBr">Night Brightness (1-60)</label><input type="number" id="nightBr" min="1" max="60"></div>
    </div>
    <div style="margin-top:10px;font-size:.86rem;color:#c7d2e5">Nighttime Visible Pages (during Night Mode)</div>
    <div class="row">
      <label class="chk"><input type="checkbox" id="nSheep"> Sheep Time (amber, no AM/PM)</label>
      <label class="chk"><input type="checkbox" id="nTime"> Standard Time</label>
      <label class="chk"><input type="checkbox" id="nWx"> Outdoor Weather</label>
      <label class="chk"><input type="checkbox" id="nDate"> Date</label>
      <label class="chk"><input type="checkbox" id="nIn"> Indoor Temp/RH</label>
      <label class="chk"><input type="checkbox" id="nBday"> Birthday</label>
    </div>
    <div class="actions">
      <button type="button" onclick="saveSettings()">Save Settings</button>
      <button type="button" class="sec" onclick="previewNight()">Preview Night Mode (30s)</button>
    </div>
    <div id="cfgMsg" class="msg"></div>
  </div>

  <div class="card">
    <h2>Birthday Countdown Easter Egg</h2>
    <div class="hint">Displays a flickering 8&times;8 birthday cake and days remaining (and celebrates with &ldquo;HBD!&rdquo; on the big day!). Enable &ldquo;Birthday Countdown&rdquo; in Visible Pages above.</div>
    <div class="row">
      <div><label for="bdayMonth">Birthday Month (1-12)</label><input type="number" id="bdayMonth" min="0" max="12" placeholder="0 = off"></div>
      <div><label for="bdayDay">Birthday Day (1-31)</label><input type="number" id="bdayDay" min="0" max="31" placeholder="0 = off"></div>
    </div>
    <div class="actions">
      <button type="button" onclick="saveSettings()">Save Birthday</button>
    </div>
  </div>

  <div class="card">
    <h2>Outdoor Weather (Open-Meteo &mdash; No API Key)</h2>
    <div class="hint">Search by city name (uses Open-Meteo geocoding from your browser) or enter latitude/longitude directly.</div>
    <div class="row" style="margin-top:8px">
      <div style="flex:2"><input type="text" id="cityQuery" placeholder="City name (e.g. Boston, MA)"></div>
      <div style="flex:0 0 auto"><button type="button" class="sec" onclick="lookupCity()">Look Up City</button></div>
    </div>
    <select id="cityResults" style="display:none;margin-top:8px" onchange="pickCity(this.value)"></select>
    <label for="wxLabel">Location Label</label>
    <input type="text" id="wxLabel" maxlength="48" placeholder="Boston, US">
    <div class="row">
      <div><label for="wxLat">Latitude</label><input type="number" id="wxLat" step="0.0001" min="-90" max="90"></div>
      <div><label for="wxLon">Longitude</label><input type="number" id="wxLon" step="0.0001" min="-180" max="180"></div>
    </div>
    <div class="actions">
      <button type="button" onclick="saveSettings()">Save Weather Location</button>
      <button type="button" class="sec" onclick="refreshWeather()">Refresh Weather Now</button>
    </div>
    <div id="wxMsg" class="msg"></div>
  </div>

  <div class="card">
    <h2>Wi-Fi Settings</h2>
    <div class="hint">Setup hotspot turns off automatically once connected to your home Wi-Fi. Saved passwords are never sent back to the browser.</div>
    <div id="wifiErrBanner" class="msg err" style="display:none"></div>
    <div class="actions" style="margin-top:8px">
      <button type="button" class="sec" onclick="scanWifi()">Scan 2.4 GHz Networks</button>
    </div>
    <select id="wifiList" style="display:none;margin-top:8px" onchange="if(this.value)document.getElementById('wifiSsid').value=this.value"></select>
    <label for="wifiSsid">Wi-Fi SSID</label>
    <input type="text" id="wifiSsid" maxlength="32" autocomplete="off">
    <label for="wifiPass">Wi-Fi Password (leave blank to keep existing)</label>
    <input type="password" id="wifiPass" maxlength="64" autocomplete="new-password">
    <label class="chk"><input type="checkbox" id="showPass" onchange="document.getElementById('wifiPass').type=this.checked?'text':'password'"> Show password</label>
    <div class="actions">
      <button type="button" onclick="saveWifi()">Save &amp; Connect Wi-Fi</button>
    </div>
    <div id="wifiMsg" class="msg"></div>
  </div>

  <div class="card">
    <h2>Local Firmware Update (LAN OTA)</h2>
    <div class="hint">Upload a compiled <code>firmware.bin</code> over your local network.</div>
    <input type="file" id="otaFile" accept=".bin" style="margin-top:8px">
    <div class="actions">
      <button type="button" class="danger" onclick="uploadOta()">Upload Firmware</button>
    </div>
    <div id="otaMsg" class="msg"></div>
  </div>
</div>

<script>
const TZ_LIST = [
  ["UTC","UTC0"],
  ["America/New_York","EST5EDT,M3.2.0,M11.1.0"],
  ["America/Chicago","CST6CDT,M3.2.0,M11.1.0"],
  ["America/Denver","MST7MDT,M3.2.0,M11.1.0"],
  ["America/Phoenix","MST7"],
  ["America/Los_Angeles","PST8PDT,M3.2.0,M11.1.0"],
  ["America/Anchorage","AKST9AKDT,M3.2.0,M11.1.0"],
  ["Pacific/Honolulu","HST10"],
  ["America/Toronto","EST5EDT,M3.2.0,M11.1.0"],
  ["America/Vancouver","PST8PDT,M3.2.0,M11.1.0"],
  ["America/Halifax","AST4ADT,M3.2.0,M11.1.0"],
  ["America/Mexico_City","CST6"],
  ["America/Sao_Paulo","<-03>3"],
  ["Europe/London","GMT0BST,M3.5.0/1,M10.5.0"],
  ["Europe/Dublin","IST-1GMT0,M10.5.0,M3.5.0/1"],
  ["Europe/Paris","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Berlin","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Amsterdam","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Madrid","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Rome","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Zurich","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Stockholm","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Warsaw","CET-1CEST,M3.5.0,M10.5.0/3"],
  ["Europe/Athens","EET-2EEST,M3.5.0/3,M10.5.0/4"],
  ["Europe/Helsinki","EET-2EEST,M3.5.0/3,M10.5.0/4"],
  ["Asia/Dubai","<+04>-4"],
  ["Asia/Kolkata","IST-5:30"],
  ["Asia/Singapore","<+08>-8"],
  ["Asia/Tokyo","JST-9"],
  ["Asia/Seoul","KST-9"],
  ["Australia/Perth","AWST-8"],
  ["Australia/Sydney","AEST-10AEDT,M10.1.0,M4.1.0/3"],
  ["Pacific/Auckland","NZST-12NZDT,M9.5.0,M4.1.0/3"]
];
const TZ_MAP = Object.fromEntries(TZ_LIST);
const sel = document.getElementById('tzSelect');
for (const [iana] of TZ_LIST) {
  const o = document.createElement('option');
  o.value = iana; o.textContent = iana;
  sel.appendChild(o);
}
sel.addEventListener('change', () => {
  document.getElementById('tzPosixPreview').textContent = TZ_MAP[sel.value] || 'UTC0';
});
function minToHHMM(m){
  const h = String(Math.floor(m/60)).padStart(2,'0');
  const mn = String(m%60).padStart(2,'0');
  return h+':'+mn;
}
function hhmmToMin(s){
  const [h,m] = (s||'00:00').split(':').map(Number);
  return (h||0)*60 + (m||0);
}
function showMsg(id, ok, text){
  const el = document.getElementById(id);
  el.className = 'msg ' + (ok ? 'ok' : 'err');
  el.textContent = text;
}
function detectTz(){
  const z = Intl.DateTimeFormat().resolvedOptions().timeZone;
  if (TZ_MAP[z]) {
    sel.value = z;
    document.getElementById('tzPosixPreview').textContent = TZ_MAP[z];
    showMsg('cfgMsg', true, 'Detected browser timezone: ' + z + '. Click Save Settings to apply.');
  } else {
    showMsg('cfgMsg', false, 'Browser timezone "' + z + '" not in built-in list; please pick the closest matching zone.');
  }
}
async function refreshStatus(populateForm){
  try{
    const r = await fetch('/api/status');
    const d = await r.json();
    const b = document.getElementById('syncBadge');
    b.textContent = d.syncState;
    b.className = 'badge ' + (d.syncState === 'NTP Synced' ? 'ok' : 'warn');
    document.getElementById('stLocal').textContent = d.localTime;
    document.getElementById('stUtc').textContent = d.utcTime;
    document.getElementById('stTz').textContent = d.tzIana;
    document.getElementById('stSync').textContent = d.lastSync;
    document.getElementById('stIndoor').textContent = d.indoor;
    document.getElementById('stOutdoor').textContent = d.outdoor;
    document.getElementById('stBday').textContent = d.birthdayStatus || 'Not set';
    document.getElementById('stNet').textContent = d.wifiMode + ' (' + d.ip + ')';
    const eb = document.getElementById('wifiErrBanner');
    if (d.wifiError) { eb.style.display = 'block'; eb.textContent = 'Last Wi-Fi error: ' + d.wifiError; }
    else { eb.style.display = 'none'; }
    if (populateForm) {
      if (TZ_MAP[d.tzIana]) sel.value = d.tzIana;
      document.getElementById('tzPosixPreview').textContent = d.tzPosix;
      document.getElementById('time24h').value = d.time24h ? '1' : '0';
      document.getElementById('dateMd').value = d.dateMonthFirst ? '1' : '0';
      document.getElementById('leadingZero').checked = !!d.leadingZero;
      document.getElementById('showWeekdayBar').checked = !!d.showWeekdayBar;
      document.getElementById('sundayFirst').checked = !!d.sundayFirstDay;
      document.getElementById('ntpServer').value = d.ntpServer || 'pool.ntp.org';
      document.getElementById('tempF').value = d.tempFahrenheit ? '1' : '0';
      document.getElementById('tempOff').value = d.tempOffsetC;
      document.getElementById('brightness').value = d.brightness;
      document.getElementById('timeSec').value = d.timePageDurationSec;
      document.getElementById('pageSec').value = d.pageDurationSec;
      document.getElementById('autoBr').checked = !!d.autoBrightness;
      document.getElementById('pgTime').checked = !!d.showTimePage;
      document.getElementById('pgDate').checked = !!d.showDatePage;
      document.getElementById('pgWx').checked = !!d.showWeatherPage;
      document.getElementById('pgIn').checked = !!d.showIndoorPage;
      document.getElementById('pgBday').checked = !!d.showBirthdayPage;
      document.getElementById('nightEn').checked = !!d.nightModeEnabled;
      document.getElementById('nightStart').value = minToHHMM(d.nightStartMin);
      document.getElementById('nightEnd').value = minToHHMM(d.nightEndMin);
      document.getElementById('nightBr').value = d.nightBrightness;
      document.getElementById('nSheep').checked = !!d.nightShowSheep;
      document.getElementById('nTime').checked = !!d.nightShowTime;
      document.getElementById('nWx').checked = !!d.nightShowWeather;
      document.getElementById('nDate').checked = !!d.nightShowDate;
      document.getElementById('nIn').checked = !!d.nightShowIndoor;
      document.getElementById('nBday').checked = !!d.nightShowBirthday;
      document.getElementById('bdayMonth').value = d.birthdayMonth || 0;
      document.getElementById('bdayDay').value = d.birthdayDay || 0;
      document.getElementById('wxLabel').value = d.weatherLabel || '';
      document.getElementById('wxLat').value = d.weatherLat || 0;
      document.getElementById('wxLon').value = d.weatherLon || 0;
      document.getElementById('wifiSsid').value = d.wifiSsid || '';
    }
  }catch(e){}
}
async function saveSettings(){
  const p = new URLSearchParams();
  const iana = sel.value;
  p.set('tzIana', iana);
  p.set('tzPosix', TZ_MAP[iana] || 'UTC0');
  p.set('time24h', document.getElementById('time24h').value);
  p.set('dateMonthFirst', document.getElementById('dateMd').value);
  p.set('leadingZero', document.getElementById('leadingZero').checked ? '1' : '0');
  p.set('showWeekdayBar', document.getElementById('showWeekdayBar').checked ? '1' : '0');
  p.set('sundayFirstDay', document.getElementById('sundayFirst').checked ? '1' : '0');
  p.set('ntpServer', document.getElementById('ntpServer').value.trim());
  p.set('tempFahrenheit', document.getElementById('tempF').value);
  p.set('tempOffsetC', document.getElementById('tempOff').value);
  p.set('brightness', document.getElementById('brightness').value);
  p.set('timePageDurationSec', document.getElementById('timeSec').value);
  p.set('pageDurationSec', document.getElementById('pageSec').value);
  p.set('autoBrightness', document.getElementById('autoBr').checked ? '1' : '0');
  p.set('showTimePage', document.getElementById('pgTime').checked ? '1' : '0');
  p.set('showDatePage', document.getElementById('pgDate').checked ? '1' : '0');
  p.set('showWeatherPage', document.getElementById('pgWx').checked ? '1' : '0');
  p.set('showIndoorPage', document.getElementById('pgIn').checked ? '1' : '0');
  p.set('showBirthdayPage', document.getElementById('pgBday').checked ? '1' : '0');
  p.set('nightModeEnabled', document.getElementById('nightEn').checked ? '1' : '0');
  p.set('nightStartMin', String(hhmmToMin(document.getElementById('nightStart').value)));
  p.set('nightEndMin', String(hhmmToMin(document.getElementById('nightEnd').value)));
  p.set('nightBrightness', document.getElementById('nightBr').value);
  p.set('nightShowSheep', document.getElementById('nSheep').checked ? '1' : '0');
  p.set('nightShowTime', document.getElementById('nTime').checked ? '1' : '0');
  p.set('nightShowWeather', document.getElementById('nWx').checked ? '1' : '0');
  p.set('nightShowDate', document.getElementById('nDate').checked ? '1' : '0');
  p.set('nightShowIndoor', document.getElementById('nIn').checked ? '1' : '0');
  p.set('nightShowBirthday', document.getElementById('nBday').checked ? '1' : '0');
  p.set('birthdayMonth', document.getElementById('bdayMonth').value || '0');
  p.set('birthdayDay', document.getElementById('bdayDay').value || '0');
  p.set('weatherLabel', document.getElementById('wxLabel').value.trim());
  p.set('weatherLat', document.getElementById('wxLat').value || '0');
  p.set('weatherLon', document.getElementById('wxLon').value || '0');
  const r = await fetch('/api/config', {method:'POST', body:p});
  const t = await r.text();
  showMsg('cfgMsg', r.ok, t);
  showMsg('wxMsg', r.ok, t);
  if (r.ok) refreshStatus(false);
}
let CITY_CACHE = [];
async function lookupCity(){
  const q = document.getElementById('cityQuery').value.trim();
  if (!q) { showMsg('wxMsg', false, 'Enter a city name first.'); return; }
  showMsg('wxMsg', true, 'Searching Open-Meteo geocoding...');
  try{
    const r = await fetch('https://geocoding-api.open-meteo.com/v1/search?name=' + encodeURIComponent(q) + '&count=5&language=en&format=json');
    const d = await r.json();
    CITY_CACHE = d.results || [];
    const s = document.getElementById('cityResults');
    if (!CITY_CACHE.length) { s.style.display='none'; showMsg('wxMsg', false, 'No matching cities found.'); return; }
    s.innerHTML = '<option value="">-- Pick a city --</option>';
    CITY_CACHE.forEach((c, i) => {
      const o = document.createElement('option');
      o.value = String(i);
      o.textContent = c.name + (c.admin1 ? ', ' + c.admin1 : '') + ', ' + (c.country_code || '');
      s.appendChild(o);
    });
    s.style.display = 'block';
    showMsg('wxMsg', true, 'Select your city from the dropdown, then click Save Weather Location.');
  }catch(e){ showMsg('wxMsg', false, 'City lookup failed (requires internet in browser). You can enter Lat/Lon manually.'); }
}
function pickCity(idx){
  if (idx === '') return;
  const c = CITY_CACHE[Number(idx)];
  if (!c) return;
  document.getElementById('wxLabel').value = c.name + (c.admin1 ? ', ' + c.admin1 : '');
  document.getElementById('wxLat').value = Number(c.latitude).toFixed(4);
  document.getElementById('wxLon').value = Number(c.longitude).toFixed(4);
}
async function previewNight(){
  const r = await fetch('/api/night/preview', {method:'POST'});
  const t = await r.text();
  showMsg('cfgMsg', r.ok, t);
}
async function refreshWeather(){
  showMsg('wxMsg', true, 'Fetching outdoor weather...');
  const r = await fetch('/api/weather/refresh', {method:'POST'});
  const t = await r.text();
  showMsg('wxMsg', r.ok, t);
  if (r.ok) refreshStatus(false);
}
async function scanWifi(){
  showMsg('wifiMsg', true, 'Scanning 2.4 GHz Wi-Fi networks...');
  try{
    const r = await fetch('/api/scan');
    const list = await r.json();
    const s = document.getElementById('wifiList');
    s.innerHTML = '<option value="">-- Pick a detected network (' + list.length + ') --</option>';
    const seen = new Set();
    for (const n of list) {
      if (!n.ssid || seen.has(n.ssid)) continue;
      seen.add(n.ssid);
      const o = document.createElement('option');
      o.value = n.ssid;
      o.textContent = n.ssid + ' (' + n.rssi + ' dBm)';
      s.appendChild(o);
    }
    s.style.display = 'block';
    showMsg('wifiMsg', true, 'Found ' + seen.size + ' 2.4 GHz network(s). Pick one from the dropdown above.');
  }catch(e){ showMsg('wifiMsg', false, 'Scan failed.'); }
}
async function saveWifi(){
  const p = new URLSearchParams();
  p.set('ssid', document.getElementById('wifiSsid').value.trim());
  p.set('pass', document.getElementById('wifiPass').value);
  const r = await fetch('/api/wifi', {method:'POST', body:p});
  const t = await r.text();
  showMsg('wifiMsg', r.ok, t);
}
async function uploadOta(){
  const f = document.getElementById('otaFile').files[0];
  if (!f) { showMsg('otaMsg', false, 'Select a .bin file first.'); return; }
  showMsg('otaMsg', true, 'Uploading firmware...');
  const fd = new FormData();
  fd.append('firmware', f);
  const r = await fetch('/api/ota', {method:'POST', body:fd});
  const t = await r.text();
  showMsg('otaMsg', r.ok, t);
}
refreshStatus(true);
setInterval(() => refreshStatus(false), 5000);
</script>
</body>
</html>)rawliteral";

} // namespace tickedoff

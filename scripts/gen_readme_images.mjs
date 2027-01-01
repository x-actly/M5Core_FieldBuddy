// Renders all README images into docs/img/ (screens, animated eyes, Web UI).
//
//   node scripts/gen_readme_images.mjs [hero] [screens] [eyes] [web]
//
// Needs Node 22+, Google Chrome (or CHROME=<path>) and ffmpeg in PATH.
// Sources are the display tour in docs/index.html and the device's own Web UI in
// src/web_ui_html.h, fed with the demo data below. No device or internet needed.
import { spawn, spawnSync } from 'node:child_process';
import { createServer } from 'node:http';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync, existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const OUT = join(ROOT, 'docs', 'img');
const want = process.argv.slice(2);
const run = name => !want.length || want.includes(name);
const CHROME = process.env.CHROME || [
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
  '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
  '/usr/bin/google-chrome', '/usr/bin/chromium',
].find(existsSync);
if (!CHROME) throw new Error('Chrome not found, set CHROME=<path>');

/* ---------------- demo data for the device Web UI ---------------- */
const version = readFileSync(join(ROOT, 'include/config.h'), 'utf8').match(/FW_VERSION\s*=?\s*"([^"]+)"/)[1];
const MB = 1048576;
const STATUS = {
  fw: version, wifiMode: 2, wifiConnected: true, wifiIp: '192.168.1.42', wifiSsid: 'Workshop', savedSsid: 'Workshop', apSsid: 'FieldBuddy',
  bleConnected: false, bleMtu: 23, fcConnected: true, fcName: 'BETAFPVG473', fcVidPid: '0483:5740', fcVer: 'BF 4.5.1',
  fcTarget: 'BETAFPVG473', fcMcu: 'STM32G474', fcTempValid: true, fcTempC: 41, vbatValid: true, vbat: 15.84, cells: 4,
  cpuValid: true, cpu: 14, vtxValid: true, vtx: 'R1 200mW', rxBytes: 1482211, txBytes: 214022, battery: 86, charging: false,
  otgPower: false, rxBindState: 0, rxBindSec: 0, rxSignal: true, sdMounted: true, sdFreeMb: 29081, bblCount: 12, sdError: '',
  flashSupported: true, flashTotal: 16 * MB, flashUsed: 6.4 * MB, bblBusy: false, bblState: 0, bblPct: 0, bblKbps: 0, bblMsg: 'Bereit',
  gpsActive: true, gpsFix: 2, gpsSats: 14, gpsMaxSat: 15, gpsAlt: 182, gpsHdop: 92, gpsPkt: 1420, gpsSec: 84,
  telem: { showFcTemp: true, showVbat: true, showCpuLoad: true, showVtxInfo: true, showTraffic: true },
  sys: { lang: 1, idle: 30, eyeStyle: 0, eyeColor: 0, eyeSpeed: 1, emoteDur: 6, idleBat: 0, showWifi: true, weatherEyes: true, batMood: true,
    bootAnim: true, flip: false, otgAutoOff: true, pauseWifiOnBle: true, gpsTarget: 12, sleep: 3, bright: 160, sdLog: true,
    soundVol: 2, soundSig: true, soundBud: true, soundTch: true },
  emote: 0, wxValid: true, wxTemp: 18.4, wxRating: 1, wxEffect: 0,
  dev: { cpu: 18, mhz: 240, maxLoop: 9, loopHz: 312, heapTot: 327680, heapFree: 168000, heapMin: 141000, heapBlk: 110000,
    psramTot: 8 * MB, psramFree: 7.3 * MB, flashUsed: 2477104, flashTot: 6.25 * MB, chipTemp: 44.5, uptime: 2712, rssi: -54, apClients: 0, vbatMv: 4060, vbusMv: 0 },
};
const API = {
  '/api/status': STATUS,
  '/api/weather': { hasInternet: true, hasLoc: true, locName: 'North Field', lat: 50, lon: 10, valid: true, fetching: false, hasError: false, err: '',
    tempC: 18.4, hum: 52, precip: 0, wmo: 1, wind: 9, gust: 16, dir: 225, compass: 'SW', isDay: true, rainProb: 5, rating: 1, effect: 1, ageSec: 130,
    hourly: [['14:00', 18.9, 5, 1, 9], ['15:00', 19.2, 10, 2, 11], ['16:00', 18.4, 15, 2, 12], ['17:00', 17.6, 20, 3, 10]]
      .map(([t, temp, rain, wmo, wind]) => ({ t, temp, rain, wmo, wind })) },
  '/api/gps/sats': { fc: true, valid: true, fix: 2, sats: 14, maxSat: 15, lat: 50, lon: 10, alt: 182, speed: 0.1, course: 0, hdop: 92, pkt: 1420, err: 0, to: 0, dt: 100, svValid: true,
    list: [[0, 5, 31, 46], [0, 13, 31, 44], [2, 11, 31, 43], [2, 25, 31, 41], [0, 15, 31, 39], [6, 74, 31, 38], [3, 23, 31, 36], [2, 4, 31, 34], [0, 24, 31, 33], [6, 68, 31, 30], [3, 37, 20, 24], [0, 29, 20, 19]]
      .map(([g, id, q, c]) => ({ g, id, q, c })) },
  '/api/sd/files': { mounted: true, freeMb: 29081, totalMb: 30436, files: [['BF_0012_2026-12-30_Pavo20.BBL', 6.1], ['BF_0011_2026-12-30_Pavo20.BBL', 9.8], ['BF_0010_2026-12-28_Meteor75.BBL', 4.7]]
    .map(([name, mb]) => ({ name, path: '/blackbox/' + name, size: Math.round(mb * MB) })) },
  '/api/diag': { fc: true, bleBusy: false, bblBusy: false, fcTarget: 'BETAFPVG473', fcVer: 'BF 4.5.1', fcMcu: 'STM32G474', statusValid: true, armFlags: 0,
    sensors: 32 | 1 | 2 | 8, cycleUs: 250, i2cErr: 0, cpu: 14, tempValid: true, tempC: 41, pidProf: 0, rateProf: 0, vbatValid: true, vbat: 15.84, cells: 4,
    amps: 0.42, mah: 12, rssi: 1010, vtxValid: true, vtx: 'R1 200mW', vtxPit: false, flashSup: true, flashTotal: 16 * MB, flashUsed: 6.4 * MB,
    imuValid: true, attValid: true, roll: 4.2, pitch: -2.1, yaw: 87, advValid: true, motorProto: 7, pidDenom: 2, gyroDenom: 1, rxCfgValid: true, rxProto: 9,
    rcValid: true, serialValid: true, acc: [3, -2, 512], gyro: [0, 1, 0], rc: [1500, 1508, 1496, 1000, 1000, 2000, 1500, 1000], activeModes: [1, 28],
    ports: [[20, 1], [0, 1 << 17], [1, 1 << 6], [3, 1 << 1], [5, 1 << 11]].map(([id, m]) => ({ id, m })) },
};

/* ---------------- tiny page server ---------------- */
const tour = readFileSync(join(ROOT, 'docs/index.html'), 'utf8')
  .replace(/<script type="module"[^>]*><\/script>/, '');
const webui = readFileSync(join(ROOT, 'src/web_ui_html.h'), 'utf8').match(/R"rawliteral\(([\s\S]*)\)rawliteral"/)[1];
const server = createServer((req, res) => {
  const path = req.url.split('?')[0];
  if (API[path]) { res.setHeader('Content-Type', 'application/json'); return res.end(JSON.stringify(API[path])); }
  res.setHeader('Content-Type', 'text/html; charset=utf-8');
  if (path === '/tour') return res.end(tour);
  if (path === '/web') return res.end(webui);
  if (path === '/blank') return res.end('<!DOCTYPE html><body></body>');
  res.statusCode = 404; res.end('');
});
await new Promise(r => server.listen(0, '127.0.0.1', r));
const BASE = `http://127.0.0.1:${server.address().port}`;

/* ---------------- Chrome via DevTools protocol ---------------- */
const profile = mkdtempSync(join(tmpdir(), 'fb-readme-'));
const chrome = spawn(CHROME, ['--headless=new', '--remote-debugging-port=0', '--hide-scrollbars', '--no-first-run', `--user-data-dir=${profile}`, 'about:blank']);
const wsUrl = await new Promise((ok, no) => {
  let log = '';
  chrome.stderr.on('data', d => { log += d; const m = log.match(/ws:\/\/\S+/); if (m) ok(m[0]); });
  chrome.on('exit', () => no(new Error('Chrome exited: ' + log)));
});
const ws = new WebSocket(wsUrl);
await new Promise(r => { ws.onopen = r; });
let msgId = 0; const waiting = new Map(), events = [];
ws.onmessage = ({ data }) => {
  const m = JSON.parse(data);
  if (m.id) { const w = waiting.get(m.id); waiting.delete(m.id); m.error ? w.no(new Error(JSON.stringify(m.error))) : w.ok(m.result); }
  else for (const e of [...events]) if (e.name === m.method && e.sid === m.sessionId) { events.splice(events.indexOf(e), 1); e.ok(m.params); }
};
const send = (method, params = {}, sessionId) => new Promise((ok, no) => {
  waiting.set(++msgId, { ok, no }); ws.send(JSON.stringify({ id: msgId, method, params, sessionId }));
});

// Animations run on a clock we step by hand, with seeded randomness: same images every run
const CLOCK = `(() => {
  let now = 1000, q = [], seed = 7;
  performance.now = () => now;
  window.requestAnimationFrame = f => q.push(f);
  Math.random = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
  window.__step = ms => { now += ms; const c = q; q = []; c.forEach(f => f(now)); };
})();`;

async function openPage(path, { width, height, scale = 2, mobile = false, clock = false }) {
  const { targetId } = await send('Target.createTarget', { url: 'about:blank' });
  const { sessionId: sid } = await send('Target.attachToTarget', { targetId, flatten: true });
  const s = (m, p) => send(m, p, sid);
  await s('Page.enable');
  await s('Emulation.setDeviceMetricsOverride', { width, height, deviceScaleFactor: scale, mobile });
  await s('Emulation.setDefaultBackgroundColorOverride', { color: { r: 0, g: 0, b: 0, a: 0 } });
  await s('Page.addScriptToEvaluateOnNewDocument', { source: `localStorage.setItem('m5bf_lang','en');` + (clock ? CLOCK : '') });
  const loaded = new Promise(ok => events.push({ name: 'Page.loadEventFired', sid, ok }));
  await s('Page.navigate', { url: BASE + path });
  await loaded;
  const js = async expression => {
    const r = await s('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true });
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
    return r.result.value;
  };
  if (path === '/tour') await js('pickLook({ style: 0, color: 0 })'); // stop the page's automatic eye design change
  return {
    js,
    async shot(selector) {
      let clip;
      if (selector) clip = { ...await js(`(() => { const r = document.querySelector(${JSON.stringify(selector)}).getBoundingClientRect(); return { x: r.x + scrollX, y: r.y + scrollY, width: r.width, height: r.height }; })()`), scale: 1 };
      const { data } = await s('Page.captureScreenshot', { format: 'png', clip, captureBeyondViewport: !!clip });
      return Buffer.from(data, 'base64');
    },
    close: () => send('Target.closeTarget', { targetId }),
  };
}
const sleep = ms => new Promise(r => setTimeout(r, ms));
const save = (name, buf) => { writeFileSync(join(OUT, name), buf); console.log(name.padEnd(28), Math.round(buf.length / 1024) + ' KB'); };

function saveGif(name, frames, frameMs, colors = 128) {
  const dir = mkdtempSync(join(tmpdir(), 'fb-gif-'));
  frames.forEach((f, i) => writeFileSync(join(dir, String(i).padStart(4, '0') + '.png'), f));
  const r = spawnSync('ffmpeg', ['-y', '-v', 'error', '-framerate', String(1000 / frameMs), '-i', join(dir, '%04d.png'), '-filter_complex',
    `split[a][b];[a]palettegen=max_colors=${colors}:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle`, '-loop', '0', join(OUT, name)], { encoding: 'utf8' });
  rmSync(dir, { recursive: true, force: true });
  if (r.status !== 0) throw new Error('ffmpeg: ' + (r.error || r.stderr));
  console.log(name.padEnd(28), Math.round(readFileSync(join(OUT, name)).length / 1024) + ' KB');
}

// Draws recorded canvas frames into a still background. Much faster than one screenshot per frame.
// boxes: [{ x, y, width, height, r, frames }] in CSS pixels
async function composite(background, scale, boxes) {
  const p = await openPage('/blank', { width: 400, height: 300, scale: 1 });
  await p.js(`window.B = []; window.load = async u => { const i = new Image(); i.src = u; await i.decode(); return i; };
    (async () => { window.bg = await load('data:image/png;base64,${background.toString('base64')}'); })()`);
  for (const b of boxes) await p.js(`B.push(${JSON.stringify(b)})`);
  const urls = await p.js(`(async () => {
    const c = document.createElement('canvas'); c.width = bg.width; c.height = bg.height;
    const g = c.getContext('2d'), out = [];
    for (let i = 0; i < B[0].frames.length; i++) {
      g.clearRect(0, 0, c.width, c.height); g.drawImage(bg, 0, 0);
      for (const b of B) {
        g.save(); g.beginPath(); g.roundRect(b.x * ${scale}, b.y * ${scale}, b.width * ${scale}, b.height * ${scale}, b.r * ${scale}); g.clip();
        g.drawImage(await load(b.frames[i]), b.x * ${scale}, b.y * ${scale}, b.width * ${scale}, b.height * ${scale}); g.restore();
      }
      out.push(c.toDataURL());
    }
    return out; })()`);
  await p.close();
  return urls.map(u => Buffer.from(u.split(',')[1], 'base64'));
}
const BOX = sel => `[...document.querySelectorAll('${sel}')].map(e => { const { x, y, width, height } = e.getBoundingClientRect(); return { x, y, width, height }; })`;

mkdirSync(OUT, { recursive: true });
const FRAME = 80; // ms per GIF frame

/* ---------------- 1. animated hero banner ---------------- */
async function hero() {
  const p = await openPage('/tour', { width: 1000, height: 390, scale: 1.5, clock: true });
  await p.js(`document.head.insertAdjacentHTML('beforeend', \`<style>
    body { background:#070B12; overflow:hidden; }
    .hb { position:fixed; inset:0; z-index:99; border-radius:22px; border:1px solid #334155; overflow:hidden; display:flex; align-items:center; gap:44px; padding:0 48px;
      background:#0B111B; }
    .hb .l { flex:1; } .hb .r { width:400px; }
    .hb .n { font-size:58px; font-weight:900; letter-spacing:-.02em; line-height:1; } .hb .n span { color:#38BDF8; }
    .hb .s { font-size:23px; font-weight:700; line-height:1.35; margin:18px 0 20px; color:#F8FAFC; }
    .hb .p { display:flex; flex-wrap:wrap; gap:8px; } .hb .p b { font-size:14px; padding:5px 13px; border-radius:99px; border:1px solid; }
  </style>\`);
  document.body.insertAdjacentHTML('beforeend', \`<div class="hb"><div class="l"><div class="n">Field<span>Buddy</span></div>
    <div class="s">Leave the laptop at home.<br>Your CoreS3 handles the field work.</div>
    <div class="p">\${[['Wireless Betaflight','38BDF8','0C2D48'],['ELRS Bind','A78BFA','241B4B'],['GPS Warm-Up','8CE8FF','0B2B38'],['Blackbox to SD','22C55E','0A331B'],['Flight Weather','F59E0B','3D2605'],['Quad Diagnostics','22C55E','0A331B']]
      .map(([t,c,b]) => '<b style="color:#'+c+';border-color:#'+c+';background:#'+b+'">'+t+'</b>').join('')}</div></div><div class="r"></div></div>\`);
  const fr = document.getElementById('heroFaceBox'); fr.style.boxShadow = 'none'; document.querySelector('.hb .r').append(fr);`);
  const look = (x, y) => p.js(`(() => { const r = document.getElementById('heroEyes').getBoundingClientRect();
    window.dispatchEvent(new PointerEvent('pointermove', { clientX: r.x + r.width/2 + ${x}, clientY: r.y + r.height/2 + ${y} })); })()`);
  const [box] = await p.js(BOX('#heroEyes'));
  const background = await p.shot();
  const frames = [];
  // [mood, gaze x, gaze y, frames]; ends like it starts so the loop has no visible jump
  for (const [mood, x, y, n] of [[0, 0, 0, 8], [0, -170, 30, 11], [0, 170, -30, 11], [0, 0, 0, 5], [2, 0, 0, 8], [2, 110, -30, 9], [2, 0, 0, 6], [5, 0, 0, 12], [5, -120, 0, 12], [5, 0, 0, 7], [3, 0, 0, 26], [0, 0, 0, 9]]) {
    await p.js(`if (heroEyes.getIndex() !== ${mood}) heroEyes.setMode(${mood})`);
    await look(x, y);
    frames.push(...await p.js(`(() => { const o = []; for (let i = 0; i < ${n}; i++) { __step(${FRAME}); o.push(document.getElementById('heroEyes').toDataURL()); } return o; })()`));
  }
  await p.close();
  saveGif('hero.gif', await composite(background, 1.5, [{ ...box, r: 9, frames }]), FRAME, 200);
}

/* ---------------- 2. touchscreen menus ---------------- */
async function screens() {
  const p = await openPage('/tour', { width: 1100, height: 900 });
  await p.js(`document.head.insertAdjacentHTML('beforeend', \`<style>
    body, html, .section, .tour { background:transparent !important; border-color:transparent !important; box-shadow:none !important; }
    .tut-device { width:372px !important; } .tut-device .device-frame { box-shadow:none; } .mood-hint { display:none; } .topbar { display:none; }
    .sim-root button { transition:none !important; }
  </style>\`)`);
  const title = { 'diag-preflight': 'Pre-Flight Check', 'diag-rc': 'RC & Modes', 'diag-gyro': 'Crash Check', 'diag-profiles': 'Profiles', 'diag-uart': 'UART & Setup', wifi: 'Wi-Fi' };
  const list = [
    ['menu', 0], ['bridge', 1], ['gps', 3], ['weather', 4], ['wifi', 6],
    ['blackbox', 5, `simState.bblDownloading = true; simState.bblPct = 62; renderSim()`],
    ['diag', 2], ['diag-preflight', 2, `simState.diagWarn = true; simSetDiag('preflight')`], ['diag-rc', 2, `simState.diagWarn = false; simSetDiag('rc')`],
    ['diag-gyro', 2, `simSetDiag('imu')`], ['diag-profiles', 2, `simSetDiag('prof')`], ['diag-uart', 2, `simSetDiag('uart')`],
  ];
  for (const [name, step, extra] of list) {
    await p.js(`simState.gpsSec = 84; setStep(${step}); ${extra || ''}`);
    // The hint only makes sense in the clickable tour
    await p.js(`document.querySelectorAll('#simScreen .sim-sub-txt').forEach(e => { if (e.textContent === I18N.en.sim.diagTapSim) e.remove(); })`);
    if (title[name]) await p.js(`document.getElementById('simScreenName').textContent = '${title[name]}'`);
    save(`screen-${name}.png`, await p.shot('.tut-device .device-frame'));
  }
  await p.close();
}

/* ---------------- 3. animated eye designs and moods ---------------- */
async function eyes() {
  const N = 70;
  const record = async (path, setup, canvas) => {
    const p = await openPage(path, { width: 1300, height: 900, scale: 1, clock: true });
    const r = await p.js(`(async () => { ${setup}; for (let i = 0; i < 12; i++) __step(${FRAME});
      const out = []; for (let i = 0; i < ${N}; i++) { __step(${FRAME}); out.push(document.getElementById('${canvas}').toDataURL()); } return out; })()`);
    await p.close(); return r;
  };
  const web = (o = {}, ota = '') => record('/web', `
    const base = ${JSON.stringify(STATUS)}, o = ${JSON.stringify(o)};
    openEyesModal(); await new Promise(r => setTimeout(r, 300)); window.fetch = () => new Promise(() => {});
    FieldBuddyEyes.setState(o.bat ?? 86, !!o.chg, !!o.fc, '', 0, false, { ...base.sys, eyeStyle: o.style || 0, eyeColor: o.color || 0 }, 0, o.wx || 0); ${ota}`, 'eyesFull');
  const tile = async (name, items) => {
    const recs = await Promise.all(items.map(i => i[2]));
    const p = await openPage('/blank', { width: 1000, height: 456, scale: 1.5 });
    await p.js(`document.body.innerHTML = \`<style>
      body { margin:0; background:#0B111B; font-family:system-ui,"Segoe UI",sans-serif; } .g { display:grid; grid-template-columns:repeat(4,1fr); gap:14px; padding:18px; }
      .c { background:#121820; border:1px solid #334155; border-radius:14px; padding:8px 8px 9px; text-align:center; } .v { aspect-ratio:4/3; border-radius:8px; background:#000; }
      .c b { display:block; color:#F8FAFC; font-size:15px; margin-top:7px; line-height:18px; }</style><div class="g">\` +
      ${JSON.stringify(items.map(i => i[0]))}.map(t => '<div class="c"><div class="v"></div><b>' + t + '</b></div>').join('') + '</div>'`);
    const boxes = await p.js(BOX('.v')), background = await p.shot();
    await p.close();
    saveGif(name, await composite(background, 1.5, boxes.map((b, i) => ({ ...b, r: 8, frames: recs[i] }))), FRAME);
  };
  await tile('eyes-moods.gif', [
    ['Ready', 0, web()], ['Charging', 0, web({ chg: 1 })], ['Quad connected', 0, web({ fc: 1 })], ['Sunny', 0, web({ wx: 1 })],
    ['Rain', 0, web({ wx: 2 })], ['Snow', 0, web({ wx: 4 })], ['Snooze', 0, record('/tour', 'heroEyes.setMode(3)', 'heroEyes')], ['Battery at 4%', 0, web({ bat: 4 })],
  ]);
  await tile('eyes-designs.gif', [
    ['Smooth', 0, web()], ['LED Matrix', 0, web({ style: 1, color: 1 })], ['Analog FPV', 0, web({ style: 2, color: 5 })], ['Neon Outline', 0, web({ style: 3, color: 4 })],
    ['Camera HUD', 0, web({ style: 4, color: 0 })], ['Expressive Pupils', 0, web({ style: 5, color: 3 })], ['Dot Matrix', 0, web({ style: 6, color: 2 })],
    ['Firmware Update', 0, record('/tour', `heroEyes.setFlashState('flashing', 64)`, 'heroEyes')],
  ]);
}

/* ---------------- 4. device Web UI, desktop and phone ---------------- */
async function web() {
  const shoot = async (tab, name, opts) => {
    const p = await openPage('/web', { ...opts, clock: true }); // stepped clock: never caught mid-blink
    await sleep(500);
    await p.js(`goTab('${tab}')`);
    await sleep(1400);
    await p.js(`for (let i = 0; i < 15; i++) __step(${FRAME})`);
    save(name, await p.shot());
    await p.close();
  };
  const desk = { width: 1280, height: 900, scale: 1.5 }, phone = { width: 390, height: 780, mobile: true };
  await Promise.all([
    shoot('bridge', 'web-dashboard.png', desk), shoot('diag', 'web-diagnostics.png', desk), shoot('gps', 'web-gps.png', desk), shoot('settings', 'web-settings.png', desk),
    shoot('bridge', 'phone-dashboard.png', phone), shoot('weather', 'phone-weather.png', phone), shoot('blackbox', 'phone-blackbox.png', phone), shoot('gps', 'phone-gps.png', phone),
  ]);
}

try {
  if (run('screens')) await screens();
  if (run('web')) await web();
  if (run('hero')) await hero();
  if (run('eyes')) await eyes();
} finally {
  await send('Browser.close').catch(() => {});
  server.close(); server.closeAllConnections();
  await sleep(500);
  try { rmSync(profile, { recursive: true, force: true }); } catch {}
}
process.exit(0);

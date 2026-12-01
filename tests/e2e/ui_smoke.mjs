// Automatski test prihvatanja kroz pravi Chrome (puppeteer-core): tastatura → Web UI → middleware → head-end.
// Pokriva demo scenario iz test_specification.md Sek. 4 (prijava, zap, banner, lista, EPG, zvuk, snimanje,
// reprodukcija, nedostajući ključ, pogrešan ključ, prekid mreže, podešavanja).
//
// Preduslov: pokrenuti head-end (8080) i middleware (8090/8091) — scripts/run_demo.sh --no-browser
// Pokretanje:  cd tests/e2e && npm install && node ui_smoke.mjs
// Rezultat: tabela PASS/FAIL u konzoli, screenshotovi u tests/evidence/e2e/.
import puppeteer from 'puppeteer-core';
import { execFileSync } from 'node:child_process';
import { mkdirSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const REPO = path.resolve(HERE, '..', '..');
const EVIDENCE = path.join(REPO, 'tests', 'evidence', 'e2e');
const UI = 'http://127.0.0.1:8090/';
const HEADEND = 'http://127.0.0.1:8080';
mkdirSync(EVIDENCE, { recursive: true });

const results = [];
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function record(id, name, ok, note = '') {
  results.push({ id, name, ok, note });
  console.log(`${ok ? 'PASS' : 'FAIL'}  ${id.padEnd(6)} ${name}${note ? '  — ' + note : ''}`);
}

async function admin(pathName, body) {
  await fetch(HEADEND + pathName, { method: 'POST', body: JSON.stringify(body), headers: { 'Content-Type': 'application/json' } });
}

const browser = await puppeteer.launch({
  executablePath: '/usr/bin/google-chrome',
  headless: true,
  args: ['--no-sandbox', '--autoplay-policy=no-user-gesture-required', '--window-size=1920,1080'],
  defaultViewport: { width: 1920, height: 1080 },
});
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('  [stranica] greška:', e.message));

const shot = (name) => page.screenshot({ path: path.join(EVIDENCE, `${name}.png`) });
const key = async (code, times = 1, gap = 120) => {
  for (let i = 0; i < times; i++) { await page.keyboard.press(code); await sleep(gap); }
};
const state = () => page.evaluate(() => {
  const v = document.getElementById('video');
  const visible = (id) => { const n = document.getElementById(id); return !!n && !n.classList.contains('hidden'); };
  return {
    time: v.currentTime, paused: v.paused, width: v.videoWidth,
    channel: window.o03 && window.o03.currentChannel() ? window.o03.currentChannel().channel_id : null,
    noSignal: visible('no-signal'), rec: document.getElementById('rec-indicator').textContent,
    recVisible: visible('rec-indicator'), toast: visible('toast') ? document.getElementById('toast').textContent : '',
    screens: window.o03 ? window.o03.router.stack.map((s) => s.constructor.name) : [],
    text: document.getElementById('screens').innerText,
  };
});
async function playing(ms = 6000) {
  const t0 = (await state()).time;
  await sleep(ms);
  const s = await state();
  return { ok: s.time > t0 + 1 && s.width > 0, s };
}

try {
  // ---------------------------------------------------------------- priprema: odjava
  await fetch('http://127.0.0.1:8090/api/auth/logout', { method: 'POST', body: '{}' });
  await admin('/admin/outage', { enabled: false });
  await admin('/admin/corrupt-key', { enabled: false });

  await page.goto(UI, { waitUntil: 'networkidle2' });
  await sleep(800);
  let s = await state();
  record('TC-01', 'Login ekran pri prvom pokretanju', s.screens[0] === 'LoginScreen');
  await shot('01_login');

  // pogrešni podaci
  await page.keyboard.type('user_a'); await key('Tab'); await page.keyboard.type('pogresno'); await key('Enter');
  await sleep(800);
  s = await state();
  record('TC-01', 'Pogrešni podaci → poruka', s.text.includes('Pogrešni podaci'));
  // ispravni
  await page.keyboard.type('pass_a'); await key('Enter');
  await sleep(1000);
  let p = await playing(7000);
  record('TC-03', 'Prijava i Live TV (poslednji gledani kanal) — slika teče', p.ok,
    `${p.s.channel}, t=${p.s.time.toFixed(1)} s, ${p.s.width}px`);
  // Ostatak scenarija polazi od CH1 (kriptovan) bez obzira na to koji je kanal poslednji gledan.
  if (p.s.channel !== 'ch1') { await key('Digit1'); await sleep(2600); await playing(4000); }
  await shot('02_live_ch1');

  // ---------------------------------------------------------------- banner, zap, numerički unos
  await key('KeyI'); await sleep(900);
  s = await state();
  record('TC-13', 'Info Banner (I)', s.text.includes('Kaltura 1') && /\d\d:\d\d/.test(s.text));
  await shot('03_banner');
  await key('Escape');

  await key('ArrowUp', 2, 150); await sleep(700);
  s = await state();
  record('TC-09', 'Brzi zap ↑↑ (debounce) → jedan prelazak na CH3', s.channel === 'ch3', `kanal=${s.channel}`);
  await sleep(3000);                                       // Shaka menja izvor; meri se tek posle učitavanja
  p = await playing(5000);
  record('TC-08', 'Live posle zap-a (CH3)', p.ok, `t=${p.s.time.toFixed(1)}`);

  await key('Digit4'); await sleep(2600);
  p = await playing(5000);
  record('TC-10', 'Numerički unos 4 → CH4 (nekriptovan) igra', p.ok && p.s.channel === 'ch4', `kanal=${p.s.channel}`);
  await shot('04_live_ch4');
  await key('Digit9'); await sleep(2600);
  s = await state();
  record('TC-10', 'Nepostojeći broj → "Kanal ne postoji"', s.toast.includes('Kanal ne postoji'));

  // ---------------------------------------------------------------- lista, EPG, zvuk
  await key('KeyL'); await sleep(500);
  s = await state();
  record('TC-11', 'Lista kanala (L)', s.screens.includes('ChannelListScreen') && s.text.includes('Vodobox'));
  await shot('05_channel_list');
  await key('Escape'); await sleep(300);

  await key('KeyG'); await sleep(1500);
  s = await state();
  record('TC-17', 'EPG mreža (G)', s.screens.includes('EpgScreen') && s.text.includes('Programski vodič'));
  await shot('06_epg');
  await key('Escape'); await sleep(300);

  await key('NumpadAdd'); await sleep(400);
  s = await state();
  record('TC-15', 'Jačina zvuka (numpad +)', s.text.includes('55%'), s.text.match(/\d+%/) ? s.text.match(/\d+%/)[0] : '');
  await shot('07_volume');
  await key('NumpadSubtract'); await sleep(300);

  // ---------------------------------------------------------------- snimanje: CH1 → pauza → CH2 → stop → čuvanje
  await key('Digit1'); await sleep(2600);
  await playing(4000);
  await key('KeyR'); await sleep(800);
  s = await state();
  record('TC-20', 'R → snimanje odmah počinje (● REC)', s.recVisible && s.rec.includes('REC'));
  await shot('08_recording');
  await sleep(6000);
  await key('Space'); await sleep(800);
  s = await state();
  record('TC-25', 'SPACE → pauza (⏸ PAUZA)', s.rec.includes('PAUZA'));
  await sleep(2500);
  await key('Space'); await sleep(500);
  await key('ArrowUp'); await sleep(7000);                 // promena kanala tokom snimanja
  s = await state();
  record('TC-23', 'Promena kanala tokom snimanja — snimanje se nastavlja', s.rec.includes('REC') && s.channel === 'ch2');
  await key('KeyR'); await sleep(1200);
  s = await state();
  record('TC-26', 'R → stop i dijalog za čuvanje', s.screens.includes('SaveDialog'));
  await shot('09_save_dialog');
  await key('Enter'); await sleep(800);

  // ---------------------------------------------------------------- lista snimaka i reprodukcija
  await key('KeyP'); await sleep(1200);
  s = await state();
  record('TC-28', 'Lista snimaka (P)', s.screens.includes('RecordingsScreen') && s.text.includes('Enkriptovano'));
  await shot('10_recordings');
  await key('Enter'); await sleep(400);
  await shot('11_dropdown');
  await key('Enter'); await sleep(1500);                   // Play
  p = await playing(5000);
  record('TC-30', 'Reprodukcija snimka (sistemska funkcija za dekriptovanje)', p.ok && p.s.screens.includes('PlaybackScreen'),
    `t=${p.s.time.toFixed(1)}`);
  await shot('12_playback');
  const before = (await state()).time;
  await key('ArrowRight'); await sleep(1500);
  s = await state();
  record('TC-33', 'Premotavanje → +5 s', s.time >= before + 4, `${before.toFixed(1)} → ${s.time.toFixed(1)}`);
  await key('Escape'); await sleep(1500);

  // ---------------------------------------------------------------- nedostajući ključ (demo_keys.sh missing)
  const recId = await page.evaluate(async () => (await (await fetch('/api/recordings')).json()).recordings[0].recording_id);
  execFileSync(path.join(REPO, 'scripts', 'demo_keys.sh'), ['missing', recId]);
  await key('Enter'); await sleep(400); await key('Enter'); await sleep(3000);
  s = await state();
  record('TC-31', 'Nedostajući ključ → poruka o grešci', s.text.includes('Ključ nedostaje ili je neispravan'));
  await shot('13_missing_key');
  execFileSync(path.join(REPO, 'scripts', 'demo_keys.sh'), ['restore', recId]);
  await key('Escape'); await sleep(800);
  await key('Escape'); await sleep(1500);                  // nazad na Live

  // ---------------------------------------------------------------- pogrešan ključ sa head-end-a (CH1)
  await key('Digit1'); await sleep(3000);
  await admin('/admin/corrupt-key', { enabled: true, channel_id: 'ch1' });
  let lost = false;
  for (let i = 0; i < 30 && !lost; i++) { await sleep(1000); lost = (await state()).noSignal; }
  record('TC-49', 'Pogrešan ključ → "No Signal"', lost);
  await shot('14_wrong_key_no_signal');
  await admin('/admin/corrupt-key', { enabled: false, channel_id: 'ch1' });
  let back = false;
  for (let i = 0; i < 20 && !back; i++) { await sleep(1000); back = !(await state()).noSignal; }
  p = await playing(5000);
  record('TC-49', 'Posle isključivanja opcije → Live se sam vraća', back && p.ok);

  // ---------------------------------------------------------------- prekid mreže
  await admin('/admin/outage', { enabled: true });
  lost = false;
  for (let i = 0; i < 15 && !lost; i++) { await sleep(1000); lost = (await state()).noSignal; }
  record('TC-06', 'Prekid mreže → "No Signal" (posle ~5 s)', lost);
  await shot('15_outage_no_signal');
  await admin('/admin/outage', { enabled: false });
  back = false;
  for (let i = 0; i < 15 && !back; i++) { await sleep(1000); back = !(await state()).noSignal; }
  p = await playing(5000);
  record('TC-06', 'Povratak mreže → Live nastavlja', back && p.ok);

  // ---------------------------------------------------------------- podešavanja
  await key('KeyS'); await sleep(800);
  s = await state();
  record('TC-39', 'Settings (S) — 4 kategorije', ['Video', 'Audio', 'Recordings', 'Log Out'].every((c) => s.text.includes(c)));
  await key('ArrowDown', 2); await key('Enter'); await sleep(1200);
  await shot('16_settings_recordings');
  await key('Escape'); await key('Escape'); await sleep(400);
} catch (e) {
  console.log('Test je prekinut:', e);
  await shot('99_error').catch(() => {});
} finally {
  await admin('/admin/outage', { enabled: false }).catch(() => {});
  await admin('/admin/corrupt-key', { enabled: false }).catch(() => {});
  await browser.close();
}

const failed = results.filter((r) => !r.ok);
console.log(`\nUkupno: ${results.length}, prošlo: ${results.length - failed.length}, palo: ${failed.length}`);
console.log(`Screenshotovi: ${EVIDENCE}`);
process.exit(failed.length ? 1 : 0);

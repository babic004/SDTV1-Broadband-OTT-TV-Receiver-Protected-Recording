// Podešavanja (S): Video, Audio, Recordings, Log Out (UC-08; REQ-35, REQ-39..REQ-44).
import { Screen } from '../router.js';
import { el, toast } from '../ui.js';
import { ConfirmDialog, ExtendDialog, FormDialog } from './dialogs.js';
import { RecordingsScreen } from './recordings.js';

const CATEGORIES = ['Video', 'Audio', 'Recordings', 'Log Out'];

export class SettingsScreen extends Screen {
  constructor(app) {
    super(app);
    this.cat = 0;
    this.item = -1;          // -1 = fokus je na kategorijama
    this.storage = null;
  }

  render() {
    this.root.className = 'panel settings';
    this.draw();
    this.app.model.storage().then((s) => { this.storage = s; if (this.root) this.draw(); }).catch(() => {});
  }

  items() {
    const s = this.app.state.settings;
    const v = s.video || {};
    switch (CATEGORIES[this.cat]) {
      case 'Video': return [
        { label: 'Osvetljenje', value: `${v.brightness}%`, adjust: (d) => this.setVideo('brightness', clamp(v.brightness + 10 * d, 50, 150)) },
        { label: 'Kontrast', value: `${v.contrast}%`, adjust: (d) => this.setVideo('contrast', clamp(v.contrast + 10 * d, 50, 150)) },
        { label: 'Veličina fonta', value: v.font_size, adjust: (d) => this.setVideo('font_size', cycle(['mali', 'srednji', 'veliki'], v.font_size, d)) },
        // Kvalitet slike (Q-132): Auto ili ručni izbor koji je gornja granica — na slabijoj mreži kvalitet i dalje pada.
        { label: 'Kvalitet slike', value: qualityName(v.quality), adjust: (d) => this.setVideo('quality', cycle(QUALITIES, v.quality || 'auto', d)) },
      ];
      case 'Audio': return [
        { label: 'Audio profil', value: (s.audio || {}).profile === 'mono' ? 'Mono' : 'Stereo',
          adjust: () => this.app.saveSettings({ audio: { profile: (s.audio || {}).profile === 'mono' ? 'stereo' : 'mono' } }).then(() => this.draw()) },
        { label: 'Jačina zvuka', value: `${s.volume}%${s.muted ? ' · Mute' : ''}`, adjust: (d) => this.app.saveSettings({ volume: clamp(s.volume + 5 * d, 0, 100), muted: false }).then(() => this.draw()) },
        { label: 'Izlaz zvuka', value: 'Speaker' },
      ];
      case 'Recordings': {
        const st = this.storage;
        return [
          { label: 'Počni snimanje', action: () => this.startRecording() },
          { label: 'Zakaži snimanje', action: () => this.app.router.push(scheduleDialog(this.app)) },
          { label: 'Zakazana snimanja', action: () => this.app.router.push(new ScheduledList(this.app)) },
          { label: 'Prikaži listu snimljenih videa', action: () => { this.app.router.pop(this); this.app.router.push(new RecordingsScreen(this.app)); } },
          { label: 'Slobodna memorija', value: st ? `${st.free_mb} MB (~${st.free_minutes} min)` : '…' },
          { label: 'Zauzeta memorija', value: st ? `${st.used_total_mb} MB (moji ${st.used_own_mb} MB, ostali ${st.used_others_mb} MB)` : '…' },
          { label: 'Podrazumevana lokacija', value: s.default_location, action: () => this.app.router.push(locationDialog(this.app, this)) },
        ];
      }
      case 'Log Out': return [{ label: 'Odjava korisnika', action: () => this.logout() }];
      default: return [];
    }
  }

  setVideo(key, value) {
    this.app.saveSettings({ video: { [key]: value } }).then(() => this.draw());
  }

  draw() {
    if (!this.root) return;
    this.root.innerHTML = '';
    const left = el('div');
    left.appendChild(el('h2', null, 'Podešavanja'));
    CATEGORIES.forEach((c, i) => left.appendChild(el('div', 'cat' + (i === this.cat && this.item < 0 ? ' focus' : ''), c)));
    const right = el('div');
    right.appendChild(el('h2', null, CATEGORIES[this.cat]));
    this.items().forEach((it, i) => {
      const row = el('div', 'item' + (i === this.item ? ' focus' : ''));
      row.append(el('span', null, it.label), el('span', 'value', it.value !== undefined ? String(it.value) : (it.action ? '›' : '')));
      right.appendChild(row);
    });
    right.appendChild(el('div', 'hint', this.item < 0 ? '↑ ↓ — kategorija · ENTER / → — otvori · ESC — zatvori'
      : '↑ ↓ — stavka · ← → — promena vrednosti · ENTER — izaberi · ESC — nazad'));
    this.root.append(left, right);
  }

  onKey(key) {
    const items = this.items();
    if (key === 'm') {                       // Mute radi i dok su Podešavanja otvorena
      this.app.toggleMute().then(() => this.draw());
      this.draw();
      return true;
    }
    if (this.item < 0) {
      if (key === 'up' || key === 'down') { this.cat = (this.cat + (key === 'down' ? 1 : -1) + 4) % 4; this.draw(); return true; }
      if (key === 'enter' || key === 'right') { this.item = 0; this.draw(); return true; }
      if (key === 's') { this.app.router.pop(this); return true; }
      return false;
    }
    const it = items[this.item];
    if (key === 'esc') { this.item = -1; this.draw(); return true; }        // korak nazad: na kategorije
    if (key === 'up' || key === 'down') { this.item = (this.item + (key === 'down' ? 1 : -1) + items.length) % items.length; this.draw(); return true; }
    if ((key === 'left' || key === 'right') && it.adjust) { it.adjust(key === 'right' ? 1 : -1); return true; }
    if (key === 'enter') {
      if (it.action) it.action();
      else if (it.adjust) it.adjust(1);
      return true;
    }
    return false;
  }

  async startRecording() {
    try {
      await this.app.model.recordStart();
      this.app.router.pop(this);
    } catch (e) {
      toast(e.message, true);
    }
  }

  logout() {
    const recording = this.app.state.rec.state !== 'idle';
    const text = recording ? 'Snimanje je u toku — biće sačuvano pod podrazumevanim nazivom. Odjaviti se?' : 'Odjaviti korisnika sa sistema?';
    this.app.router.push(new ConfirmDialog(this.app, 'Log Out', text, async () => {
      try {
        await this.app.model.logout();
      } catch (e) { /* lokalno se svakako odjavljujemo */ }
      this.app.showLogin();
    }));
  }
}

// ---------------------------------------------------------------- zakazivanje (REQ-43, REQ-44)
function pad(n) { return String(n).padStart(2, '0'); }

// Datum iz forme za zakazivanje: "03.12.2026", "03.12.2026.", "3.12.", "3.12" (tekuća godina; ako je taj dan
// već prošao — sledeća) ili "danas" / "sutra". Vraća ponoć tog dana ili null (REQ-43, Q-134).
export function parseDateInput(text, now = new Date()) {
  const t = text.trim().toLowerCase();
  const today = new Date(now.getFullYear(), now.getMonth(), now.getDate());
  if (t === 'danas') return today;
  if (t === 'sutra') return new Date(today.getFullYear(), today.getMonth(), today.getDate() + 1);
  const m = t.match(/^(\d{1,2})\.(\d{1,2})(?:\.(\d{4}))?\.?$/);
  if (!m) return null;
  const day = Number(m[1]), month = Number(m[2]);
  let d = new Date(m[3] ? Number(m[3]) : now.getFullYear(), month - 1, day);
  if (d.getMonth() !== month - 1 || d.getDate() !== day) return null;      // npr. 31.02.
  if (!m[3] && d < today) d = new Date(d.getFullYear() + 1, month - 1, day); // "5.1." u decembru = sledeće godine
  return d;
}

// "HH:MM" → [h, m] ili null.
function parseTimeInput(text) {
  const m = text.trim().match(/^(\d{1,2}):(\d{2})$/);
  if (!m || Number(m[1]) > 23 || Number(m[2]) > 59) return null;
  return [Number(m[1]), Number(m[2])];
}

// Termin iz forme: kraj koji je na satu pre početka je SLEDEĆEG dana (npr. 23:00–01:00 = 2 h preko ponoći).
export function scheduleRange(dateText, startText, endText, now = new Date()) {
  const day = parseDateInput(dateText, now), s = parseTimeInput(startText), e = parseTimeInput(endText);
  if (!day || !s || !e) throw new Error('Neispravan format datuma ili vremena');
  const start = new Date(day.getFullYear(), day.getMonth(), day.getDate(), s[0], s[1]);
  const end = new Date(day.getFullYear(), day.getMonth(), day.getDate(), e[0], e[1]);
  if (end.getTime() === start.getTime()) throw new Error('Kraj mora biti posle početka');
  if (end < start) end.setDate(end.getDate() + 1);
  return { start, end };
}

function isoLocal(d) { return `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}T${pad(d.getHours())}:${pad(d.getMinutes())}`; }
function shortDate(d) { return `${pad(d.getDate())}.${pad(d.getMonth() + 1)}.`; }
function hm(d) { return `${pad(d.getHours())}:${pad(d.getMinutes())}`; }

// „03.12. 20:00 – 21:00”, a preko ponoći „03.12. 23:00 – 04.12. 01:00”.
export function rangeText(start, end) {
  const sameDay = start.toDateString() === end.toDateString();
  return `${shortDate(start)} ${hm(start)} – ${sameDay ? '' : shortDate(end) + ' '}${hm(end)}`;
}

function fromIso(iso) {
  const [d, t] = iso.split('T');
  const [y, mo, da] = d.split('-').map(Number);
  const [h, mi] = t.split(':').map(Number);
  return new Date(y, mo - 1, da, h, mi);
}

function scheduleDialog(app) {
  const now = new Date(Date.now() + 5 * 60 * 1000);
  const end = new Date(now.getTime() + 15 * 60 * 1000);
  const date = `${pad(now.getDate())}.${pad(now.getMonth() + 1)}.${now.getFullYear()}`;
  const channel = app.currentChannel();
  return new FormDialog(app, 'Zakaži snimanje', [
    { key: 'channel', label: `Broj kanala (${app.state.channels.map((c) => `${c.number} ${c.name}`).join(', ')})`, value: channel ? String(channel.number) : '1' },
    { key: 'date', label: 'Datum (DD.MM.YYYY, „danas” ili „sutra”)', value: date },
    { key: 'start', label: 'Početak (HH:MM)', value: hm(now) },
    { key: 'end', label: 'Kraj (HH:MM — ako je pre početka, sledećeg dana)', value: hm(end) },
    { key: 'name', label: 'Naziv snimka (prazno = podrazumevani)', value: '' },
    { key: 'location', label: 'Interna lokacija', value: app.state.settings.default_location || 'recordings' },
  ], async (v) => {
    const ch = app.state.channels.find((c) => String(c.number) === v.channel);
    if (!ch) throw new Error('Kanal ne postoji');
    const range = scheduleRange(v.date, v.start, v.end);
    await app.model.scheduleAdd({ channel_id: ch.channel_id, start: isoLocal(range.start), end: isoLocal(range.end),
      name: v.name, location: v.location });
    toast(`Snimanje je zakazano: ${rangeText(range.start, range.end)}`, false, 3000);
  });
}

function locationDialog(app, settingsScreen) {
  return new FormDialog(app, 'Podrazumevana lokacija čuvanja', [
    { key: 'location', label: 'Interna lokacija (u odnosu na skladište uređaja)', value: app.state.settings.default_location },
  ], async (v) => {
    const result = await app.model.saveSettings({ default_location: v.location });
    app.state.settings = result;
    settingsScreen.draw();
    toast('Lokacija je sačuvana');
  });
}

class ScheduledList extends Screen {
  constructor(app) {
    super(app);
    this.items = [];
    this.focus = 0;
  }
  render() {
    this.root.className = 'panel list dialog';
    this.reload();
  }
  async reload() {
    this.items = (await this.app.model.schedule()).schedule || [];
    if (!this.root) return;
    this.root.innerHTML = '';
    this.root.appendChild(el('h2', null, 'Zakazana snimanja'));
    if (!this.items.length) this.root.appendChild(el('div', null, 'Nema zakazanih snimanja'));
    this.items.forEach((s, i) => {
      const row = el('div', 'row' + (i === this.focus ? ' focus' : ''));
      row.style.gridTemplateColumns = '1fr 2fr';
      const recording = s.state === 'recording';
      row.append(el('span', null, (recording ? '● snima se · ' : '') + s.channel_name),
        el('span', null, `${rangeText(fromIso(s.start), fromIso(s.end))} ${s.name || ''}`));
      this.root.appendChild(row);
    });
    this.root.appendChild(el('div', 'hint', '↑ ↓ — izbor · ENTER — otkaži termin (za snimanje u toku: produži) · ESC — nazad'));
  }
  onKey(key) {
    if (!this.items.length) return false;
    if (key === 'up' || key === 'down') { this.focus = (this.focus + (key === 'down' ? 1 : -1) + this.items.length) % this.items.length; this.reload(); return true; }
    if (key === 'enter') {
      const item = this.items[this.focus];
      if (item.state === 'recording') {        // REQ-50: produženje bilo kada tokom zakazanog snimanja
        this.app.router.push(new ExtendDialog(this.app, item, { manual: true, onDone: () => this.reload() }));
        return true;
      }
      this.app.router.push(new ConfirmDialog(this.app, 'Otkazivanje', `Otkazati zakazano snimanje (${item.channel_name}, ${item.start.replace('T', ' ')})?`,
        async () => { await this.app.model.scheduleCancel(item.schedule_id); this.reload(); }));
      return true;
    }
    return false;
  }
}

const QUALITIES = ['auto', '1080', '720', '540', '360'];
function qualityName(q) { return !q || q === 'auto' ? 'Auto' : `${q}p`; }
function clamp(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }
function cycle(list, current, d) { const i = list.indexOf(current); return list[(i + d + list.length) % list.length]; }

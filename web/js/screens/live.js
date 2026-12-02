// Live TV (osnovni ekran posle prijave): zapper, numerički unos, Info Banner, zvuk, snimanje
// (UC-02, UC-03, UC-04; REQ-08..REQ-16, REQ-20, REQ-25; tajmeri: TR-SW-26).
import { Screen } from '../router.js';
import { el, hhmm, toast } from '../ui.js';
import { ChannelListScreen } from './channel_list.js';
import { EpgScreen } from './epg.js';
import { RecordingsScreen } from './recordings.js';
import { SettingsScreen } from './settings.js';

const ZAP_DEBOUNCE_MS = 500;
const NUMERIC_TIMEOUT_MS = 2000;
const BANNER_MS = 5000;
const VOLUME_OSD_MS = 2000;

export class LiveScreen extends Screen {
  constructor(app) {
    super(app);
    this.pendingIndex = null;   // kanal izabran tokom debounce-a
    this.zapTimer = null;
    this.digits = '';
    this.digitTimer = null;
    this.bannerTimer = null;
    this.volumeTimer = null;
    this.blocked = false;
  }

  render() {
    this.root.style.inset = '0';
    this.channelOsd = el('div', 'channel-osd hidden');
    this.numericOsd = el('div', 'numeric-osd hidden');
    this.banner = el('div', 'panel banner hidden');
    this.volumeOsd = el('div', 'panel volume-osd hidden');
    this.muteOsd = el('div', 'panel mute-osd hidden', '🔇 Mute');
    this.blockedMsg = el('div', 'panel center hidden');
    this.root.append(this.channelOsd, this.numericOsd, this.banner, this.volumeOsd, this.muteOsd, this.blockedMsg);
    this.updateMuteOsd();
  }

  onUnmount() {
    [this.zapTimer, this.digitTimer, this.bannerTimer, this.volumeTimer].forEach(clearTimeout);
  }

  showBlockingMessage(text) {
    this.blocked = true;
    this.blockedMsg.textContent = `${text} — odjava: S → Log Out`;
    this.blockedMsg.classList.remove('hidden');
  }

  // ---------------------------------------------------------------- tasteri
  onKey(key) {
    const app = this.app;
    if (key === 's') return this.open(new SettingsScreen(app));
    if (key === 'vol+' || key === 'vol-') return this.changeVolume(key === 'vol+' ? 5 : -5);
    if (key === 'm') return this.toggleMute();
    if (key === 'p') return this.open(new RecordingsScreen(app));
    if (this.blocked) return key === 'esc';
    if (!app.state.channels.length) return key === 'esc';

    if (key === 'up' || key === 'down') return this.stepChannel(key === 'up' ? 1 : -1);
    if (key.startsWith('digit:')) return this.addDigit(key.slice(6));
    if (key === 'enter' && this.digits) return this.commitDigits();
    if (key === 'i') return this.toggleBanner();
    if (key === 'l') return this.open(new ChannelListScreen(app));
    if (key === 'g') return this.open(new EpgScreen(app));
    if (key === 'r') return this.toggleRecording();
    if (key === 'space') return this.togglePause();
    if (key === 'esc') {
      this.hideBanner();
      return true;
    }
    return false;
  }

  open(screen) {
    this.hideBanner();
    this.app.router.push(screen);
    return true;
  }

  // ---------------------------------------------------------------- zapper (REQ-08, REQ-09)
  stepChannel(delta) {
    const count = this.app.state.channels.length;
    if (count === 1) {                       // samo jedan kanal: bez ponovnog učitavanja, samo banner
      this.showBanner(this.app.currentChannel());
      return true;
    }
    const base = this.pendingIndex ?? this.app.state.currentIndex;
    this.pendingIndex = (base + delta + count) % count;
    this.showChannelOsd(this.app.state.channels[this.pendingIndex]);   // OSD odmah
    clearTimeout(this.zapTimer);
    this.zapTimer = setTimeout(() => {                                 // učitavanje tek posle 500 ms tišine
      const index = this.pendingIndex;
      this.pendingIndex = null;
      this.app.zapTo(index);
    }, ZAP_DEBOUNCE_MS);
    return true;
  }

  onChannelChanged(channel) {
    this.showChannelOsd(channel);
    this.showBanner(channel);
  }

  showChannelOsd(channel) {
    this.channelOsd.innerHTML = '';
    this.channelOsd.append(String(channel.number), el('span', 'name', channel.name));
    this.channelOsd.classList.remove('hidden');
    clearTimeout(this.channelOsdTimer);
    this.channelOsdTimer = setTimeout(() => this.channelOsd.classList.add('hidden'), BANNER_MS);
  }

  // ---------------------------------------------------------------- numerički unos (REQ-10)
  addDigit(digit) {
    if (this.digits.length >= 3) this.digits = '';
    this.digits += digit;
    this.numericOsd.textContent = this.digits;
    this.numericOsd.classList.remove('hidden');
    this.channelOsd.classList.add('hidden');
    clearTimeout(this.digitTimer);
    this.digitTimer = setTimeout(() => this.commitDigits(), NUMERIC_TIMEOUT_MS);
    return true;
  }

  commitDigits() {
    clearTimeout(this.digitTimer);
    const number = Number(this.digits);
    this.digits = '';
    this.numericOsd.classList.add('hidden');
    const index = this.app.state.channels.findIndex((c) => c.number === number);
    if (index < 0) toast('Kanal ne postoji', true);
    else this.app.zapTo(index);
    return true;
  }

  // ---------------------------------------------------------------- Info Banner (REQ-13, REQ-14)
  // I: prikazuje banner trajno; drugi I ga gasi. Ako je banner već vidljiv posle zap-a (sam se gasi za 5 s),
  // I ga samo zadržava na ekranu.
  toggleBanner() {
    const visible = !this.banner.classList.contains('hidden');
    if (visible && this.bannerManual) this.hideBanner();
    else this.showBanner(this.app.currentChannel(), true);
    return true;
  }

  // Kvalitet Live-a u Info Banner-u (npr. „720p”, uz „Auto” kada nije ručno izabran; REQ-14, REQ-49).
  updateQuality() {
    if (!this.qualityBadge) return;
    const q = this.app.state.quality;
    this.qualityBadge.textContent = q && q.label ? (q.auto ? `${q.label} · Auto` : q.label) : '';
    this.qualityBadge.classList.toggle('hidden', !(q && q.label));
  }

  hideBanner() {
    clearTimeout(this.bannerTimer);
    if (this.banner) this.banner.classList.add('hidden');
  }

  async showBanner(channel, manual = false) {
    if (!channel || !this.root) return;
    clearTimeout(this.bannerTimer);
    this.bannerManual = manual;
    this.banner.innerHTML = '';
    const info = el('div');
    const title = el('div', 'channel', channel.name);
    this.qualityBadge = el('span', 'quality');
    title.appendChild(this.qualityBadge);
    info.appendChild(title);
    this.updateQuality();
    this.banner.append(el('div', 'number', String(channel.number)), info);
    this.banner.classList.remove('hidden');
    if (!manual) this.bannerTimer = setTimeout(() => this.hideBanner(), BANNER_MS);

    let epg = null;
    try { epg = await this.app.model.epg(channel.channel_id); } catch (e) { /* bez EPG-a */ }
    if (!this.root || this.app.currentChannel() !== channel) return;
    if (!epg || !epg.available || !epg.now) {
      info.appendChild(el('div', 'now', 'Programske informacije nisu dostupne'));
      return;
    }
    const now = epg.now;
    const start = new Date(now.start).getTime(), end = new Date(now.end).getTime();
    const progress = Math.min(100, Math.max(0, ((Date.now() - start) / (end - start)) * 100));
    info.appendChild(el('div', 'now', `${now.title}`));
    info.appendChild(el('div', 'time', `${hhmm(now.start)} – ${hhmm(now.end)}`));
    const bar = el('div', 'progress');
    const fill = el('div');
    fill.style.width = `${progress.toFixed(0)}%`;
    bar.appendChild(fill);
    info.appendChild(bar);
    if (epg.next) info.appendChild(el('div', 'next', `Sledi: ${epg.next.title} (${hhmm(epg.next.start)})`));
  }

  // ---------------------------------------------------------------- zvuk (REQ-15, REQ-16)
  changeVolume(delta) {
    const s = this.app.state.settings;
    const volume = Math.max(0, Math.min(100, (s.volume ?? 50) + delta));
    this.app.saveSettings({ volume, muted: false });   // +/- tokom Mute-a isključuje Mute
    s.volume = volume;
    s.muted = false;
    this.volumeOsd.innerHTML = '';
    const bar = el('div', 'bar');
    const fill = el('div');
    fill.style.width = `${volume}%`;
    bar.appendChild(fill);
    this.volumeOsd.append(el('span', null, '🔊'), bar, el('span', null, `${volume}%`));
    this.volumeOsd.classList.remove('hidden');
    this.updateMuteOsd();
    clearTimeout(this.volumeTimer);
    this.volumeTimer = setTimeout(() => this.volumeOsd.classList.add('hidden'), VOLUME_OSD_MS);
    return true;
  }

  toggleMute() {
    this.app.toggleMute();
    return true;
  }

  updateMuteOsd() {
    if (this.muteOsd) this.muteOsd.classList.toggle('hidden', !this.app.state.settings.muted);
  }

  // ---------------------------------------------------------------- snimanje (REQ-20, REQ-25, REQ-26)
  async toggleRecording() {
    const state = this.app.state.rec.state;
    try {
      if (state === 'idle') await this.app.model.recordStart();
      else await this.app.model.recordStop();         // dijalog za čuvanje otvara REC_STATUS "stopped"
    } catch (e) {
      toast(e.message, true);
    }
    return true;
  }

  async togglePause() {
    const state = this.app.state.rec.state;
    try {
      if (state === 'recording' || state === 'no_signal') await this.app.model.recordPause();
      else if (state === 'paused') await this.app.model.recordResume();
    } catch (e) {
      toast(e.message, true);
    }
    return true;
  }
}

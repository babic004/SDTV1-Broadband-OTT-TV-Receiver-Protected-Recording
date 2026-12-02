// Ulazna tačka Web UI-ja: povezuje Model (REST+SSE), Player (Shaka) i Router (tastatura) — ST-1.
import { Model } from './model.js';
import { Player } from './player.js';
import { Router } from './router.js';
import { notice, toast } from './ui.js';
import { LoginScreen } from './screens/login.js';
import { LiveScreen } from './screens/live.js';
import { ChannelListScreen } from './screens/channel_list.js';
import { PlaybackScreen } from './screens/playback.js';
import { SaveDialog, ReminderDialog, ExtendDialog } from './screens/dialogs.js';
import { RecordingsScreen } from './screens/recordings.js';

class App {
  constructor() {
    this.model = new Model();
    this.player = new Player(document.getElementById('video'));
    this.router = new Router(document.getElementById('screens'));
    this.state = {
      user: null,
      channels: [],
      currentIndex: 0,
      liveManifest: null,
      lastZapRequest: -1,
      noSignal: false,
      sessionInvalid: false,
      settings: {},
      rec: { state: 'idle' },
      quality: null,     // kvalitet Live-a koji je izabrao middleware (ZAP_READY / QUALITY_CHANGED)
    };
    this.live = null;   // LiveScreen (osnovni ekran posle prijave)
  }

  async start() {
    this.registerEvents();
    this.model.connectEvents();
    try {
      const session = await this.model.session();
      if (session.logged_in) await this.enterLive(session);
      else this.showLogin();
    } catch (e) {
      toast('Middleware nije dostupan', true, 5000);
    }
  }

  // ---------------------------------------------------------------- prijava i Live
  showLogin(message) {
    this.player.unload();
    this.setNoSignal(false);
    this.live = null;
    this.state.user = null;
    this.state.quality = null;
    this.router.setBase(new LoginScreen(this, message));
  }

  async enterLive(session) {
    this.state.user = session.user;
    this.state.sessionInvalid = !!session.session_invalid;
    this.state.settings = await this.model.settings();
    this.applySettings(this.state.settings);
    const list = await this.model.channels();
    this.state.channels = list.channels || [];
    this.live = new LiveScreen(this);
    this.router.setBase(this.live);
    this.refreshRecordingStatus();
    for (const missed of session.missed_schedules || []) toast(missed.message, true, 6000);

    if (this.state.sessionInvalid) {           // REQ-02: odbijen sačuvan token
      this.live.showBlockingMessage('Neispravni login podaci');
      return;
    }
    if (!this.state.channels.length || !session.online) {
      this.setNoSignal(true);                  // nema mreže: Live "No Signal", snimci rade offline
      if (!this.state.channels.length) return;
    }
    const last = this.state.settings.last_channel;
    const index = Math.max(0, this.state.channels.findIndex((c) => c.channel_id === last));
    this.zapTo(index);
  }

  // Zap (posle debounce-a koji radi LiveScreen). Stariji odgovori se odbacuju preko request_id (Q-46).
  zapTo(index) {
    if (!this.state.channels.length) return;
    const count = this.state.channels.length;
    this.state.currentIndex = ((index % count) + count) % count;
    const channel = this.state.channels[this.state.currentIndex];
    const requestId = this.model.nextRequestId();
    this.state.lastZapRequest = requestId;
    this.model.zap(channel.channel_id, requestId).catch((e) => toast(e.message, true));
    this.state.quality = null;           // kvalitet prethodnog kanala ne važi; novi stiže u ZAP_READY
    if (this.live) this.live.onChannelChanged(channel);
  }

  currentChannel() { return this.state.channels[this.state.currentIndex]; }

  setNoSignal(on) {
    this.state.noSignal = on;
    const inPlayback = this.router.contains(PlaybackScreen);
    document.getElementById('no-signal').classList.toggle('hidden', !on || inPlayback || !this.live);
  }

  // Vraća Live sliku posle reprodukcije snimka.
  liveHeight() { return this.state.quality ? this.state.quality.height : undefined; }

  resumeLive() {
    if (this.state.liveManifest && !this.state.noSignal) this.player.load(this.state.liveManifest, undefined, this.liveHeight());
    this.setNoSignal(this.state.noSignal);
  }

  // ---------------------------------------------------------------- podešavanja (Settings → Video/Audio)
  applySettings(s) {
    const video = s.video || {};
    document.getElementById('video').style.filter =
      `brightness(${(video.brightness || 100) / 100}) contrast(${(video.contrast || 100) / 100})`;
    const scale = { mali: 0.85, srednji: 1, veliki: 1.25 }[video.font_size] || 1;
    document.documentElement.style.setProperty('--font-scale', scale);
    this.player.setVolume(s.volume ?? 50, !!s.muted);
    if ((s.audio || {}).profile === 'mono' || this.player.audioCtx) this.player.setMono((s.audio || {}).profile === 'mono');
    if (this.live) this.live.updateMuteOsd();
  }

  // Mute (REQ-16) — taster M radi sa Live ekrana i iz Podešavanja. Zvuk se gasi odmah, pa se čuva na MW.
  toggleMute() {
    const s = this.state.settings;
    s.muted = !s.muted;
    this.player.setVolume(s.volume ?? 50, s.muted);
    if (this.live) this.live.updateMuteOsd();
    return this.saveSettings({ muted: s.muted });
  }

  async saveSettings(changes) {
    try {
      this.state.settings = await this.model.saveSettings(changes);
      this.applySettings(this.state.settings);
    } catch (e) {
      toast(e.message, true);
    }
  }

  // ---------------------------------------------------------------- snimanje
  async refreshRecordingStatus() {
    try {
      const status = await this.model.status();
      this.setRecIndicator(status.recording.state);
    } catch (e) { /* ignoriši */ }
  }

  setRecIndicator(state) {
    // REC_STATUS "stopped" je događaj, ne stanje: MW posle njega prelazi u Idle. Bez ovoga bi UI ostao u
    // "stopped", pa bi sledeći R slao stop umesto start ("Snimanje nije u toku").
    if (state === 'stopped') state = 'idle';
    this.state.rec.state = state;
    const node = document.getElementById('rec-indicator');
    node.className = '';
    if (state === 'recording' || state === 'no_signal') {
      node.textContent = '● REC';
      node.classList.add('recording');
    } else if (state === 'paused') {
      node.textContent = '⏸ PAUZA';
      node.classList.add('paused');
    } else {
      node.classList.add('hidden');
    }
  }

  // ---------------------------------------------------------------- SSE događaji
  registerEvents() {
    const m = this.model;
    m.on('ZAP_READY', (d) => {
      if (d.request_id !== 0 && d.request_id !== this.state.lastZapRequest) return;   // zastareo odgovor
      if (d.request_id === 0) {                                                       // sistemski zap (zakazano)
        const i = this.state.channels.findIndex((c) => c.channel_id === d.channel_id);
        if (i >= 0) this.state.currentIndex = i;
        if (this.live) this.live.onChannelChanged(this.currentChannel());
      }
      this.state.liveManifest = d.manifest;
      this.state.quality = d.quality || null;
      if (this.live) this.live.updateQuality();
      this.setNoSignal(false);
      if (!this.router.contains(PlaybackScreen)) this.player.load(d.manifest, undefined, this.liveHeight());
    });
    m.on('SIGNAL_LOST', () => this.setNoSignal(true));
    // Adaptive streaming (REQ-49, TR-SW-30): middleware je promenio kvalitet — Shaka prelazi na isti; pri padu
    // zbog mreže kratko obaveštenje odozdo (3 s).
    m.on('QUALITY_CHANGED', (d) => {
      const channel = this.currentChannel();
      if (!channel || d.channel_id !== channel.channel_id) return;
      const before = this.liveHeight() || 0;
      this.state.quality = d;
      const onLive = !this.router.contains(PlaybackScreen);
      if (onLive) this.player.setVideoHeight(d.height);
      if (this.live) this.live.updateQuality();
      if (onLive && d.reason === 'network' && before && d.height < before) {
        notice('Loša internet konekcija, kvalitet prikaza smanjen', 3000);
      }
    });
    m.on('SIGNAL_RESTORED', (d) => {
      this.state.liveManifest = d.manifest || this.state.liveManifest;
      if (d.quality) {                   // npr. kanal pokrenut tokom prekida: ZAP_READY nije ni stigao
        this.state.quality = d.quality;
        if (this.live) this.live.updateQuality();
      }
      this.setNoSignal(false);
      if (!this.router.contains(PlaybackScreen)) this.player.load(this.state.liveManifest, undefined, this.liveHeight());   // uvek live (Q-108)
    });
    m.on('REC_STATUS', (d) => {
      this.setRecIndicator(d.state);
      if (d.state === 'stopped') {
        if (d.reason === 'user') this.router.push(new SaveDialog(this, d));
        else if (d.reason === 'disk_low') toast('Nema dovoljno prostora — snimanje je zaustavljeno', true, 4000);
        else if (d.reason === 'schedule_end') toast(`Zakazano snimanje završeno: ${d.name}`);
      }
    });
    m.on('REC_DISK_LOW', () => toast('Slobodan prostor je ispod 500 MB', true, 4000));
    m.on('REC_SPACE_LOW', (d) => toast(`Malo prostora za snimanje: ostalo još oko ${d.free_minutes} min`, true, 6000));   // Q-135
    m.on('KEY_ERROR', (d) => {
      const playback = this.router.stack.find((s) => s instanceof PlaybackScreen);
      if (playback) playback.showKeyError(d);
    });
    m.on('OP_DONE', (d) => {
      if (d.op === 'cut') toast(`Snimak je skraćen — novo trajanje ${d.new_duration_s} s`);
      else toast('Kopiranje je završeno');
      this.router.stack.forEach((s) => s instanceof RecordingsScreen && s.reload());
    });
    m.on('OP_FAILED', (d) => toast(d.message || 'Operacija nije uspela', true, 4000));
    m.on('SCHEDULE_REMINDER', (d) => this.router.push(new ReminderDialog(this, d)));
    m.on('SCHEDULE_END_REMINDER', (d) => this.router.push(new ExtendDialog(this, d)));   // REQ-50
    m.on('CHANNELS_UPDATED', (d) => {
      if (!Array.isArray(d.channels)) return;
      const currentId = this.currentChannel() ? this.currentChannel().channel_id : null;
      this.state.channels = d.channels;
      if (currentId) {
        const idx = this.state.channels.findIndex((c) => c.channel_id === currentId);
        if (idx >= 0) this.state.currentIndex = idx;
      }
      this.router.stack.forEach((s) => {
        if (s instanceof ChannelListScreen) {
          s.focus = Math.min(s.focus, Math.max(0, this.state.channels.length - 1));
          s.draw();
        }
      });
    });
  }
}

const app = new App();
window.o03 = app;          // za debug iz DevTools konzole
app.start();

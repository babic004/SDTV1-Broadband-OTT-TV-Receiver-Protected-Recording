// Reprodukcija snimka (UC-06; REQ-30..REQ-33): SPACE pauza, ← → ±5 s (ponavljanje na 250 ms pri držanju),
// ESC povratak na listu. Greška ključa → poruka (REQ-31).
import { Screen } from '../router.js';
import { el, duration, toast } from '../ui.js';

const SEEK_SECONDS = 5;
const SEEK_REPEAT_MS = 250;

export class PlaybackScreen extends Screen {
  constructor(app, recording, manifest, durationSeconds) {
    super(app);
    this.recording = recording;
    this.manifest = manifest;
    this.total = durationSeconds || recording.duration_s;
    this.lastSeek = 0;
    this.keyError = false;
  }

  render() {
    this.root.className = 'panel playback-osd';
    this.title = el('div', 'top');
    this.title.append(el('span', null, `▶ ${this.recording.name}`), el('span', null, this.recording.channel));
    this.time = el('div', 'time');
    this.bar = el('div', 'progress');
    this.fill = el('div');
    this.bar.appendChild(this.fill);
    this.message = el('div', 'error-text');
    this.root.append(this.title, this.bar, this.time, this.message,
      el('div', 'hint', 'SPACE — pauza · ← → — ±5 s · ESC — nazad na listu'));

    document.getElementById('no-signal').classList.add('hidden');
    // Ekrani ispod (Live, lista snimaka) se ne vide tokom reprodukcije; ESC vraća na listu.
    this.covered = this.app.router.stack.filter((s) => s !== this && s.root);
    this.covered.forEach((s) => s.root.classList.add('hidden'));
    this.showOsd();
    const video = this.app.player.video;
    this.onTime = () => this.updateTime();
    this.onEnded = () => this.close();
    video.addEventListener('timeupdate', this.onTime);
    video.addEventListener('ended', this.onEnded);
    this.app.player.load(this.manifest, 0);
  }

  onUnmount() {
    clearTimeout(this.osdTimer);
    (this.covered || []).forEach((s) => s.root && s.root.classList.remove('hidden'));
    const video = this.app.player.video;
    video.removeEventListener('timeupdate', this.onTime);
    video.removeEventListener('ended', this.onEnded);
    this.app.player.unload().then(() => this.app.resumeLive());   // pozicija se ne pamti (REQ-32)
  }

  updateTime() {
    const t = this.app.player.video.currentTime || 0;
    this.fill.style.width = `${Math.min(100, (t / this.total) * 100)}%`;
    this.time.textContent = `${duration(t)} / ${duration(this.total)}${this.app.player.video.paused ? '  ⏸' : ''}`;
  }

  showKeyError() {
    this.keyError = true;
    this.app.player.unload();
    this.message.textContent = 'Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.';
    toast('Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.', true, 4000);
  }

  close() { this.app.router.pop(this); }

  // OSD reprodukcije se sam sakriva posle 4 s; svaki taster ga ponovo prikazuje.
  showOsd() {
    if (!this.root) return;
    this.root.classList.remove('hidden');
    clearTimeout(this.osdTimer);
    this.osdTimer = setTimeout(() => {
      if (this.root && !this.keyError && !this.app.player.video.paused) this.root.classList.add('hidden');
    }, 4000);
  }

  onKey(key) {
    const video = this.app.player.video;
    this.showOsd();
    if (this.keyError) return false;                       // samo ESC radi
    if (key === 'space') {
      if (video.paused) video.play(); else video.pause();
      this.updateTime();
      return true;
    }
    if (key === 'left' || key === 'right') {
      const now = performance.now();
      if (now - this.lastSeek < SEEK_REPEAT_MS) return true;   // pri držanju: jedan skok na 250 ms
      this.lastSeek = now;
      const target = video.currentTime + (key === 'right' ? SEEK_SECONDS : -SEEK_SECONDS);
      video.currentTime = Math.max(0, Math.min(this.total - 0.5, target));
      this.updateTime();
      return true;
    }
    if (key === 'vol+' || key === 'vol-' || key === 'm') {
      const s = this.app.state.settings;
      if (key === 'm') s.muted = !s.muted;
      else { s.volume = Math.max(0, Math.min(100, (s.volume ?? 50) + (key === 'vol+' ? 5 : -5))); s.muted = false; }
      this.app.saveSettings({ volume: s.volume, muted: s.muted });
      return true;
    }
    return key !== 'esc';    // ostali tasteri se ignorišu (Q-89); ESC zatvara ekran
  }
}

// Lista snimaka (P) i operacije iz padajućeg menija: Play, Copy, Cut, Delete (UC-06, UC-07; REQ-28..REQ-38).
import { Screen } from '../router.js';
import { el, dateTime, duration, parseSeconds, toast } from '../ui.js';
import { ConfirmDialog, FormDialog } from './dialogs.js';
import { PlaybackScreen } from './playback.js';

export class RecordingsScreen extends Screen {
  constructor(app) {
    super(app);
    this.items = [];
    this.focus = 0;
  }

  render() {
    this.root.className = 'panel list recordings';
    this.root.appendChild(el('h2', null, 'Snimci'));
    this.body = el('div');
    this.root.appendChild(this.body);
    this.reload();
  }

  async reload() {
    try {
      this.items = (await this.app.model.recordings()).recordings || [];
    } catch (e) {
      this.items = [];
      toast(e.message, true);
    }
    if (!this.root) return;
    this.focus = Math.min(this.focus, Math.max(0, this.items.length - 1));
    this.draw();
  }

  draw() {
    this.body.innerHTML = '';
    if (!this.items.length) {
      this.body.appendChild(el('div', null, 'Nema snimljenih sadržaja'));
      return;
    }
    const header = el('div', 'row header');
    ['Naziv', 'Kanal', 'Emisija', 'Datum i vreme', 'Trajanje', 'Status'].forEach((t) => header.appendChild(el('span', null, t)));
    this.body.appendChild(header);
    this.items.forEach((r, i) => {
      const row = el('div', 'row' + (i === this.focus ? ' focus' : ''));
      [r.name, r.channel, r.program || 'Nepoznato', dateTime(r.start), duration(r.duration_s), r.status]
        .forEach((t) => row.appendChild(el('span', null, t)));
      this.body.appendChild(row);
    });
    this.body.appendChild(el('div', 'hint', '↑ ↓ — izbor · ENTER — meni · ESC — zatvori'));
  }

  current() { return this.items[this.focus]; }

  onKey(key) {
    if (key === 'p') { this.app.router.pop(this); return true; }
    if (!this.items.length) return false;
    if (key === 'up' || key === 'down') {
      this.focus = (this.focus + (key === 'down' ? 1 : -1) + this.items.length) % this.items.length;
      this.draw();
      return true;
    }
    if (key === 'enter') {
      this.app.router.push(new RecordingMenu(this.app, this, this.current()));
      return true;
    }
    return false;
  }
}

// Padajući meni sa tačno 4 opcije (REQ-29).
class RecordingMenu extends Screen {
  constructor(app, list, recording) {
    super(app);
    this.list = list;
    this.recording = recording;
    this.options = ['Play', 'Copy', 'Cut', 'Delete'];
    this.focus = 0;
  }
  render() {
    this.root.className = 'panel list dropdown center';
    this.draw();
  }
  draw() {
    this.root.innerHTML = '';
    this.root.appendChild(el('h2', null, this.recording.name));
    this.options.forEach((o, i) => this.root.appendChild(el('div', 'item' + (i === this.focus ? ' focus' : ''), o)));
  }
  onKey(key) {
    if (key === 'up' || key === 'down') {
      this.focus = (this.focus + (key === 'down' ? 1 : -1) + 4) % 4;
      this.draw();
      return true;
    }
    if (key !== 'enter') return false;
    const app = this.app, rec = this.recording, list = this.list;
    app.router.pop(this);
    switch (this.options[this.focus]) {
      case 'Play':
        app.model.play(rec.recording_id)
          .then((r) => app.router.push(new PlaybackScreen(app, rec, r.manifest, r.duration_s)))
          .catch((e) => toast(e.message, true));
        break;
      case 'Copy':
        app.router.push(new FormDialog(app, `Kopiranje: ${rec.name}`, [
          { key: 'location', label: 'Nova interna lokacija', value: rec.location },
          { key: 'name', label: 'Naziv kopije (prazno = <naziv>_kopija)', value: '' },
        ], async (v) => {
          await app.model.copy(rec.recording_id, v.name, v.location);
          toast('Kopiranje je pokrenuto…');
        }));
        break;
      case 'Cut':
        app.router.push(new CutDialog(app, rec));
        break;
      case 'Delete':
        app.router.push(new ConfirmDialog(app, 'Brisanje', `Obrisati snimak ${rec.name}?`, async () => {
          try {
            await app.model.remove(rec.recording_id);
            toast('Snimak je obrisan');
            list.reload();
          } catch (e) {
            toast(e.message, true);
          }
        }));
        break;
      default: break;
    }
    return true;
  }
}

// Cut: strana (Početak/Kraj, ← →) i trajanje u sekundama ili MM:SS (REQ-37).
class CutDialog extends FormDialog {
  constructor(app, rec) {
    super(app, `Skraćivanje: ${rec.name} (${duration(rec.duration_s)})`, [
      { key: 'seconds', label: 'Trajanje za uklanjanje (sekunde ili MM:SS)', value: '' },
    ], async (v) => {
      const seconds = parseSeconds(v.seconds);
      if (!(seconds > 0) || seconds >= rec.duration_s) throw new Error('Neispravno trajanje: mora biti veće od 0 i manje od trajanja snimka');
      await app.model.cut(rec.recording_id, this.side, seconds);
      toast('Skraćivanje je pokrenuto…');
    }, '← → — strana (Početak / Kraj) · ENTER — potvrdi · ESC — otkaži');
    this.side = 'start';
    this.textInputKeys = ['left', 'right'];
  }
  render() {
    super.render();
    this.sideRow = el('div', 'choice-row');
    this.root.insertBefore(this.sideRow, this.error);
    this.drawSide();
  }
  drawSide() {
    this.sideRow.innerHTML = '';
    [['start', 'Početak'], ['end', 'Kraj']].forEach(([value, label]) =>
      this.sideRow.appendChild(el('div', 'choice' + (this.side === value ? ' focus' : ''), label)));
  }
  onKey(key, event) {
    if (key === 'left' || key === 'right') {
      this.side = this.side === 'start' ? 'end' : 'start';
      this.drawSide();
      return true;
    }
    return super.onKey(key, event);
  }
}

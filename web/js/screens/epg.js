// EPG mreža (G): kanali u redovima, emisije po vremenu (narednih 2 h); ↑↓ kanal, ←→ emisija,
// ENTER prelazak na kanal, ESC/G zatvaranje (REQ-17, REQ-18, Q-84).
import { Screen } from '../router.js';
import { el, hhmm } from '../ui.js';

const COLUMNS = 8;   // 8 × 15 min = 2 h

export class EpgScreen extends Screen {
  constructor(app) {
    super(app);
    this.row = app.state.currentIndex;
    this.col = 0;
    this.offset = 0;       // pomeranje vremenskog prozora (u blokovima)
    this.data = {};        // channel_id → events
  }

  render() {
    this.root.className = 'panel epg';
    this.root.appendChild(el('h2', null, 'Programski vodič'));
    this.body = el('div');
    this.root.appendChild(this.body);
    this.load();
  }

  async load() {
    const results = await Promise.all(this.app.state.channels.map((c) =>
      this.app.model.epg(c.channel_id).catch(() => null)));
    if (!this.root) return;
    let any = false;
    this.app.state.channels.forEach((c, i) => {
      const r = results[i];
      this.data[c.channel_id] = r && r.events && r.events.length ? r.events : [];
      any = any || this.data[c.channel_id].length > 0;
    });
    if (!any) {
      this.body.innerHTML = '';
      this.body.appendChild(el('div', 'error-text', 'Programska šema nije dostupna'));
      return;
    }
    this.draw();
  }

  // Prvi blok koji još traje (sada) + offset.
  windowStart(events) {
    const now = Date.now();
    const first = events.findIndex((e) => new Date(e.end).getTime() > now);
    return Math.max(0, first) + this.offset;
  }

  draw() {
    this.body.innerHTML = '';
    const channels = this.app.state.channels;
    const sample = this.data[channels[0].channel_id] || [];
    const start = this.windowStart(sample);

    const timeline = el('div', 'timeline');
    timeline.appendChild(el('div'));
    for (let k = 0; k < COLUMNS; k++) timeline.appendChild(el('div', null, sample[start + k] ? hhmm(sample[start + k].start) : ''));
    this.body.appendChild(timeline);

    const grid = el('div', 'grid');
    channels.forEach((c, r) => {
      const line = el('div', 'line');
      line.appendChild(el('div', 'chan' + (r === this.app.state.currentIndex ? ' active-channel' : ''), `${c.number}  ${c.name}`));
      const events = el('div', 'events');
      const list = this.data[c.channel_id] || [];
      for (let k = 0; k < COLUMNS; k++) {
        const e = list[this.windowStart(list) + k];
        const cell = el('div', 'event' + (r === this.row && k === this.col ? ' focus' : ''));
        if (e) {
          cell.appendChild(el('div', null, e.title));
          cell.appendChild(el('div', 't', `${hhmm(e.start)} – ${hhmm(e.end)}`));
        }
        events.appendChild(cell);
      }
      line.appendChild(events);
      grid.appendChild(line);
    });
    this.body.appendChild(grid);
    this.body.appendChild(el('div', 'hint', '↑ ↓ — kanal · ← → — emisija · ENTER — prelazak na kanal · ESC / G — zatvori'));
  }

  onKey(key) {
    const rows = this.app.state.channels.length;
    if (key === 'up' || key === 'down') {
      this.row = (this.row + (key === 'down' ? 1 : -1) + rows) % rows;
    } else if (key === 'right') {
      if (this.col < COLUMNS - 1) this.col++;
      else if (this.offset < 96 - COLUMNS) this.offset++;
    } else if (key === 'left') {
      if (this.col > 0) this.col--;
      else if (this.offset > 0) this.offset--;
    } else if (key === 'enter') {
      this.app.router.pop(this);
      if (this.row !== this.app.state.currentIndex) this.app.zapTo(this.row);
      return true;
    } else if (key === 'g') {
      this.app.router.pop(this);
      return true;
    } else {
      return false;
    }
    if (Object.keys(this.data).length) this.draw();
    return true;
  }
}

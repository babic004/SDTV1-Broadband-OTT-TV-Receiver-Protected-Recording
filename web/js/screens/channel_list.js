// Lista kanala (L): 7 vidljivih stavki, fokus uvek u sredini, ciklično kretanje (REQ-11, REQ-12).
import { Screen } from '../router.js';
import { el } from '../ui.js';

const VISIBLE = 7;

export class ChannelListScreen extends Screen {
  constructor(app) {
    super(app);
    this.focus = app.state.currentIndex;
  }

  render() {
    this.root.className = 'panel list channel-list';
    this.draw();
  }

  draw() {
    const channels = this.app.state.channels;
    const count = channels.length;
    this.root.innerHTML = '';
    this.root.appendChild(el('h2', null, 'Kanali'));
    // Manje od 7 kanala: svi, bez centriranja; inače 3 iznad + fokus + 3 ispod (sa omotavanjem).
    const indices = count < VISIBLE
      ? channels.map((_, i) => i)
      : Array.from({ length: VISIBLE }, (_, k) => (this.focus + k - 3 + count) % count);
    for (const i of indices) {
      const row = el('div', 'row' + (i === this.focus ? ' focus' : ''));
      row.append(el('span', 'num', String(channels[i].number)), el('span', null, channels[i].name));
      this.root.appendChild(row);
    }
    this.root.appendChild(el('div', 'hint', '↑ ↓ — izbor · ENTER — prelazak · ESC / L — zatvori'));
  }

  onKey(key) {
    const count = this.app.state.channels.length;
    if (key === 'up' || key === 'down') {
      this.focus = (this.focus + (key === 'down' ? 1 : -1) + count) % count;
      this.draw();
      return true;
    }
    if (key === 'enter') {
      this.app.router.pop(this);
      if (this.focus !== this.app.state.currentIndex) this.app.zapTo(this.focus);
      return true;
    }
    if (key === 'l') {
      this.app.router.pop(this);
      return true;
    }
    return false;
  }
}

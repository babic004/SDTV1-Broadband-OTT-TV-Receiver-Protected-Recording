// KeyRouter (TR-SW-26, ST-1): jedini 'keydown' slušalac. Taster ide ekranu na vrhu steka;
// ako ga ekran ne obradi, ESC zatvara ekran (korak nazad za tačno jedan nivo, REQ-19).

// Normalizovani nazivi tastera: 'up' 'down' 'left' 'right' 'enter' 'esc' 'space' 'tab'
// 'digit:0'..'digit:9' 'vol+' 'vol-' i mala slova 'l' 'i' 'g' 'r' 'p' 's' 'm'.
export function normalizeKey(event) {
  switch (event.code) {
    case 'ArrowUp': return 'up';
    case 'ArrowDown': return 'down';
    case 'ArrowLeft': return 'left';
    case 'ArrowRight': return 'right';
    case 'Enter': case 'NumpadEnter': return 'enter';
    case 'Escape': return 'esc';
    case 'Space': return 'space';
    case 'Tab': return 'tab';
    case 'NumpadAdd': return 'vol+';          // Q-82: jačina zvuka numpad tasterima
    case 'NumpadSubtract': return 'vol-';
    default: break;
  }
  if (/^(Digit|Numpad)[0-9]$/.test(event.code)) return 'digit:' + event.code.slice(-1);
  if (event.key && event.key.length === 1) return event.key.toLowerCase();
  return event.key || '';
}

export class Router {
  constructor(container) {
    this.container = container;
    this.stack = [];
    document.addEventListener('keydown', (e) => this.onKeyDown(e));
  }

  get top() { return this.stack[this.stack.length - 1]; }

  // Postavlja osnovni ekran (Login ili Live) i briše sve iznad njega.
  setBase(screen) {
    while (this.stack.length) this.stack.pop().unmount();
    this.push(screen);
  }

  push(screen) {
    this.stack.push(screen);
    screen.mount(this.container);
  }

  pop(screen) {
    const target = screen || this.top;
    const index = this.stack.indexOf(target);
    if (index <= 0) return;                    // osnovni ekran se ne skida sa ESC
    this.stack.splice(index, 1);
    target.unmount();
  }

  // Zatvara sve iznad osnovnog ekrana.
  popToBase() {
    while (this.stack.length > 1) this.stack.pop().unmount();
  }

  contains(ScreenClass) { return this.stack.some((s) => s instanceof ScreenClass); }

  onKeyDown(event) {
    const screen = this.top;
    if (!screen) return;
    const key = normalizeKey(event);
    // U tekstualnom polju slova i cifre idu u polje (dijalozi sa tekstualnim fokusom).
    const typing = document.activeElement && document.activeElement.tagName === 'INPUT';
    if (typing && !['enter', 'esc', 'tab', 'up', 'down'].includes(key)) {
      if (!(screen.textInputKeys && screen.textInputKeys.includes(key))) return;
    }
    const handled = screen.onKey(key, event);
    if (!handled && key === 'esc') this.pop(screen);
    if (handled || ['up', 'down', 'left', 'right', 'space', 'tab', 'enter'].includes(key)) event.preventDefault();
  }
}

// Osnovna klasa ekrana (Presenter + View u jednom objektu, sa jasno odvojenim metodama render*()).
export class Screen {
  constructor(app) {
    this.app = app;
    this.root = null;
  }
  mount(container) {
    this.root = document.createElement('div');
    container.appendChild(this.root);
    this.render();
  }
  unmount() {
    this.onUnmount();
    if (this.root) this.root.remove();
    this.root = null;
  }
  onUnmount() {}
  render() {}
  onKey() { return false; }
}

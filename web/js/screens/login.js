// Ekran za prijavu (UC-01, REQ-01): korisničko ime + lozinka, Tab/↑/↓ između polja, ENTER prijava.
import { Screen } from '../router.js';
import { el, field } from '../ui.js';

export class LoginScreen extends Screen {
  constructor(app, message) {
    super(app);
    this.message = message || '';
    this.busy = false;
  }

  render() {
    this.root.className = 'panel login center';
    this.root.appendChild(el('div', 'brand', 'O03 · Broadband OTT TV prijemnik'));
    this.root.appendChild(el('h2', null, 'Prijava'));
    this.user = field('Korisničko ime');
    this.pass = field('Lozinka', '', 'password');
    this.root.append(this.user.wrap, this.pass.wrap);
    this.error = el('div', 'error-text', this.message);
    this.root.appendChild(this.error);
    this.root.appendChild(el('div', 'hint', 'Tab / ↑ ↓ — prelazak između polja · ENTER — prijava'));
    setTimeout(() => this.user.input.focus(), 0);
  }

  onKey(key) {
    if (key === 'tab' || key === 'up' || key === 'down') {
      (document.activeElement === this.user.input ? this.pass.input : this.user.input).focus();
      return true;
    }
    if (key === 'enter') {
      if (document.activeElement === this.user.input && !this.pass.input.value) {
        this.pass.input.focus();
        return true;
      }
      this.submit();
      return true;
    }
    return key === 'esc';     // osnovni ekran — ESC ne radi ništa
  }

  async submit() {
    const username = this.user.input.value.trim();
    const password = this.pass.input.value;
    if (!username || !password) {
      this.error.textContent = 'Unesite korisničko ime i lozinku';
      return;
    }
    if (this.busy) return;
    this.busy = true;
    this.error.textContent = '';
    try {
      await this.app.model.login(username, password);
      const session = await this.app.model.session();
      await this.app.enterLive(session);
    } catch (e) {
      this.error.textContent = e.code === 'NO_SIGNAL' ? 'No Signal' : e.message;
      this.pass.input.value = '';
      this.pass.input.focus();
    } finally {
      this.busy = false;
    }
  }
}

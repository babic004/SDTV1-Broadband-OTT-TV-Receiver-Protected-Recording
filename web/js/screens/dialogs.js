// Zajednički dijalozi: potvrda (DA/NE), forma sa poljima, čuvanje snimka i upozorenje za zakazano snimanje.
import { Screen } from '../router.js';
import { el, field, toast } from '../ui.js';

// Potvrda: "[ENTER - Da / ESC - Ne]".
export class ConfirmDialog extends Screen {
  constructor(app, title, text, onConfirm) {
    super(app);
    this.title = title;
    this.text = text;
    this.onConfirm = onConfirm;
  }
  render() {
    this.root.className = 'panel dialog';
    this.root.append(el('h2', null, this.title), el('div', null, this.text),
      el('div', 'hint', '[ENTER - Da / ESC - Ne]'));
  }
  onKey(key) {
    if (key === 'enter') {
      this.app.router.pop(this);
      this.onConfirm();
      return true;
    }
    return false;
  }
}

// Forma sa tekstualnim poljima. onSubmit(values) vraća Promise; greška ostavlja dijalog otvoren.
export class FormDialog extends Screen {
  constructor(app, title, fields, onSubmit, hint) {
    super(app);
    this.title = title;
    this.fields = fields;          // [{ key, label, value }]
    this.onSubmit = onSubmit;
    this.hint = hint || 'Tab / ↑ ↓ — polja · ENTER — potvrdi · ESC — otkaži';
    this.inputs = [];
  }
  render() {
    this.root.className = 'panel dialog';
    this.root.appendChild(el('h2', null, this.title));
    for (const f of this.fields) {
      const { wrap, input } = field(f.label, f.value ?? '');
      this.inputs.push({ key: f.key, input });
      this.root.appendChild(wrap);
    }
    this.error = el('div', 'error-text');
    this.root.append(this.error, el('div', 'hint', this.hint));
    setTimeout(() => this.inputs[0] && this.inputs[0].input.focus(), 0);
  }
  values() {
    return Object.fromEntries(this.inputs.filter((i) => i.key).map((i) => [i.key, i.input.value.trim()]));
  }
  moveFocus(delta) {
    const index = this.inputs.findIndex((i) => i.input === document.activeElement);
    const next = (index + delta + this.inputs.length) % this.inputs.length;
    this.inputs[next].input.focus();
  }
  onKey(key) {
    if (key === 'tab' || key === 'down') { this.moveFocus(1); return true; }
    if (key === 'up') { this.moveFocus(-1); return true; }
    if (key === 'enter') {
      this.error.textContent = '';
      Promise.resolve(this.onSubmit(this.values()))
        .then((ok) => { if (ok !== false) this.app.router.pop(this); })
        .catch((e) => { this.error.textContent = e.message; });
      return true;
    }
    return false;
  }
}

// Dijalog posle zaustavljanja snimanja: naziv i interna lokacija (REQ-26).
// ESC: snimak ostaje pod podrazumevanim nazivom i lokacijom.
// Dugmad ispod polja (Tab / ↓ do njih, ← → između njih):
//   "Sačuvaj"  — čuva pod unetim nazivom i lokacijom (isto kao ENTER u polju);
//   "Odustani" — snimak se ne čuva, briše se posle potvrde.
export class SaveDialog extends FormDialog {
  constructor(app, info) {
    super(app, 'Sačuvaj snimak', [
      { key: 'name', label: 'Naziv snimka', value: info.name },
      { key: 'location', label: 'Interna lokacija (u odnosu na skladište uređaja)', value: info.location || 'recordings' },
    ], async (v) => {
      await app.model.recordSave(info.recording_id, v.name, v.location);
      toast(`Snimak je sačuvan: ${v.name}`);
    }, 'Tab / ↑ ↓ — polja i dugmad · ← → — Sačuvaj / Odustani · ENTER — potvrdi · ESC — zadrži podrazumevani naziv');
    this.info = info;
  }

  render() {
    super.render();
    this.save = el('button', 'choice save', 'Sačuvaj');
    this.discard = el('button', 'choice discard', 'Odustani (obriši snimak)');
    const row = el('div', 'choice-row spread');
    for (const button of [this.save, this.discard]) {
      button.type = 'button';
      row.appendChild(button);
      this.inputs.push({ key: null, input: button });      // ulaze u Tab / ↑ ↓ redosled, ne u values()
    }
    this.error.before(row);
  }

  onKey(key) {
    const active = document.activeElement;
    const onButton = active === this.save || active === this.discard;
    if (onButton && (key === 'left' || key === 'right')) {
      (active === this.save ? this.discard : this.save).focus();
      return true;
    }
    if (key === 'enter' && active === this.discard) {
      this.confirmDiscard();
      return true;
    }
    return super.onKey(key);                                 // ENTER u polju ili na "Sačuvaj" → čuvanje
  }

  confirmDiscard() {
    const { recording_id: id, name } = this.info;
    this.app.router.push(new ConfirmDialog(this.app, 'Odustani od snimka',
      `Snimak „${name}” neće biti sačuvan i biće trajno obrisan. Nastaviti?`, async () => {
        try {
          await this.app.model.remove(id);
          this.app.router.pop(this);
          toast('Snimak je odbačen');
        } catch (e) {
          toast(e.message, true);
          this.discard.focus();
        }
      }));
  }
}

// Upozorenje 60 s pre KRAJA zakazanog snimanja sa mogućnošću produženja (REQ-50): npr. utakmica ode u produžetke.
// Brzi izbori +15 / +30 / +60 min (← →) ili tačno vreme kraja u polju (↓). ENTER = produži, ESC ili isteklo
// odbrojavanje = snimanje se završava u zakazano vreme. Posle produženja upozorenje stiže ponovo pred novi kraj.
// Isti dijalog se otvara i bilo kada tokom snimanja iz liste „Zakazana snimanja” (opts.manual: bez odbrojavanja).
const EXTEND_STEPS = [15, 30, 60];

function parseIsoLocal(iso) {                          // "2026-12-03T21:45" → Date (lokalno vreme)
  const [d, t] = iso.split('T');
  const [y, mo, day] = d.split('-').map(Number);
  const [h, mi] = t.split(':').map(Number);
  return new Date(y, mo - 1, day, h, mi);
}

function isoLocal(date) {
  const p = (n) => String(n).padStart(2, '0');
  return `${date.getFullYear()}-${p(date.getMonth() + 1)}-${p(date.getDate())}T${p(date.getHours())}:${p(date.getMinutes())}`;
}

function hhmmOf(date) { return isoLocal(date).slice(11); }

export class ExtendDialog extends Screen {
  constructor(app, info, opts = {}) {
    super(app);
    this.info = info;
    this.manual = !!opts.manual;             // otvoreno iz liste: bez odbrojavanja, ESC = nazad
    this.onDone = opts.onDone || (() => {});
    this.end = parseIsoLocal(info.end);
    this.seconds = info.seconds_left ?? 60;
  }

  render() {
    this.root.className = 'panel dialog';
    const title = `${this.info.channel_name}${this.info.name ? ' — ' + this.info.name : ''}`;
    this.countdown = el('div', 'countdown');
    this.root.append(el('h2', null, this.manual ? 'Produži zakazano snimanje' : 'Zakazano snimanje ističe za minut'),
      el('div', null, title), el('div', null, `Kraj snimanja: ${hhmmOf(this.end)}`));
    if (!this.manual) this.root.appendChild(this.countdown);
    const row = el('div', 'choice-row');
    this.buttons = EXTEND_STEPS.map((m) => {
      const b = el('button', 'choice extend', `+${m} min`);
      b.type = 'button';
      b.dataset.minutes = String(m);
      row.appendChild(b);
      return b;
    });
    const { wrap, input } = field('Ili tačno vreme kraja (HH:MM)', hhmmOf(new Date(this.end.getTime() + 15 * 60000)));
    this.input = input;
    this.error = el('div', 'error-text');
    this.root.append(row, wrap, this.error,
      el('div', 'hint', `← → — +15 / +30 / +60 min · ↓ — tačno vreme · ENTER — produži · ESC — ${this.manual ? 'nazad' : 'završi u zakazano vreme'}`));
    if (!this.manual) {
      this.tick();
      this.timer = setInterval(() => this.tick(), 1000);
    }
    setTimeout(() => this.buttons[0].focus(), 0);
  }

  onUnmount() { clearInterval(this.timer); }

  tick() {
    if (this.seconds <= 0) {                 // bez izbora → middleware završava snimanje u zakazano vreme
      this.app.router.pop(this);
      return;
    }
    this.countdown.textContent = `${this.seconds} s`;
    this.seconds -= 1;
  }

  // Novo vreme kraja iz polja: HH:MM posle sadašnjeg kraja (ako je „ranije” na satu — sledeći dan, npr. preko ponoći).
  fromField() {
    const m = this.input.value.trim().match(/^(\d{1,2}):(\d{2})$/);
    if (!m || Number(m[1]) > 23 || Number(m[2]) > 59) return null;
    const d = new Date(this.end);
    d.setHours(Number(m[1]), Number(m[2]), 0, 0);
    if (d <= this.end) d.setDate(d.getDate() + 1);
    return d;
  }

  async extendTo(date) {
    this.error.textContent = '';
    try {
      const r = await this.app.model.scheduleExtend(this.info.schedule_id, isoLocal(date));
      this.app.router.pop(this);
      toast(`Snimanje je produženo do ${(r.end || isoLocal(date)).slice(11)}`);
      this.onDone();
    } catch (e) {
      this.error.textContent = e.message;     // npr. preklapanje sa sledećim zakazanim snimanjem
    }
  }

  onKey(key) {
    const active = document.activeElement;
    const index = this.buttons.indexOf(active);
    if (index >= 0 && (key === 'left' || key === 'right')) {
      this.buttons[(index + (key === 'right' ? 1 : -1) + this.buttons.length) % this.buttons.length].focus();
      return true;
    }
    if (key === 'down' || key === 'tab') { (active === this.input ? this.buttons[0] : this.input).focus(); return true; }
    if (key === 'up') { this.buttons[0].focus(); return true; }
    if (key === 'enter') {
      if (index >= 0) this.extendTo(new Date(this.end.getTime() + Number(active.dataset.minutes) * 60000));
      else if (active === this.input) {
        const d = this.fromField();
        if (d) this.extendTo(d);
        else this.error.textContent = 'Unesite vreme u obliku HH:MM';
      }
      return true;
    }
    return false;                             // ESC: router zatvara dijalog — snimanje se završava u zakazano vreme
  }
}

// Upozorenje 60 s pre zakazanog snimanja (REQ-45): Pređi / Otkaži, ESC = Otkaži.
export class ReminderDialog extends Screen {
  constructor(app, info) {
    super(app);
    this.info = info;
    this.seconds = info.seconds_left ?? 60;
    this.choice = 0;      // 0 = Pređi, 1 = Otkaži
  }
  render() {
    this.root.className = 'panel dialog';
    this.draw();
    this.timer = setInterval(() => {
      this.seconds -= 1;
      if (this.seconds <= 0) {           // bez izbora → middleware sam prelazi i snima
        this.app.router.pop(this);
        return;
      }
      this.draw();
    }, 1000);
  }
  onUnmount() { clearInterval(this.timer); }
  draw() {
    this.root.innerHTML = '';
    this.root.append(el('h2', null, 'Zakazano snimanje'),
      el('div', null, `${this.info.channel_name}${this.info.name ? ' — ' + this.info.name : ''} počinje za`),
      el('div', 'countdown', `${this.seconds} s`));
    const row = el('div', 'choice-row');
    ['Pređi', 'Otkaži'].forEach((label, i) => row.appendChild(el('div', 'choice' + (i === this.choice ? ' focus' : ''), label)));
    this.root.append(row, el('div', 'hint', '← → — izbor · ENTER — potvrdi · ESC — otkaži'));
  }
  onKey(key) {
    if (key === 'left' || key === 'right') { this.choice = 1 - this.choice; this.draw(); return true; }
    if (key === 'enter' || key === 'esc') {
      const action = key === 'esc' || this.choice === 1 ? 'cancel' : 'switch';
      this.app.model.scheduleDecide(this.info.schedule_id, action).catch((e) => toast(e.message, true));
      if (action === 'cancel') toast('Zakazano snimanje je otkazano');
      this.app.router.pop(this);
      return true;
    }
    return false;
  }
}

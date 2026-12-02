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

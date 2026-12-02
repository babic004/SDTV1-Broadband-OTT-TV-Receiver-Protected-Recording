// Pomoćne funkcije za View: pravljenje DOM elemenata, poruke i formatiranje vremena.

export function el(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined && text !== null) node.textContent = text;
  return node;
}

let toastTimer = null;
// Kratka poruka na ekranu (2 s, NFR-03).
export function toast(message, isError = false, ms = 2000) {
  const node = document.getElementById('toast');
  node.textContent = message;
  node.classList.toggle('error', isError);
  node.classList.remove('hidden');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => node.classList.add('hidden'), ms);
}

let noticeTimer = null;
// Diskretno obaveštenje pri dnu ekrana (npr. pad kvaliteta zbog mreže, REQ-49): ne prekida gledanje ni rad sa tasterima.
export function notice(message, ms = 3000) {
  const node = document.getElementById('notice');
  if (!node) return;
  if (!node.classList.contains('hidden') && node.textContent === message) return;   // ista poruka je već tu: ne produžava se
  node.textContent = message;
  node.classList.remove('hidden');
  clearTimeout(noticeTimer);
  noticeTimer = setTimeout(() => node.classList.add('hidden'), ms);
}

export function hhmm(iso) {
  if (!iso) return '';
  const d = new Date(iso);
  return d.toLocaleTimeString('sr-Latn-RS', { hour: '2-digit', minute: '2-digit', hour12: false });
}

export function duration(seconds) {
  const s = Math.max(0, Math.round(seconds));
  const h = String(Math.floor(s / 3600)).padStart(2, '0');
  const m = String(Math.floor((s % 3600) / 60)).padStart(2, '0');
  const sec = String(s % 60).padStart(2, '0');
  return `${h}:${m}:${sec}`;
}

export function dateTime(iso) {
  if (!iso) return '';
  const d = new Date(iso);
  return `${d.toLocaleDateString('sr-Latn-RS')} ${hhmm(iso)}`;
}

// "MM:SS" ili broj sekundi → sekunde (Cut dijalog, REQ-37). NaN ako nije ispravno.
export function parseSeconds(text) {
  const t = String(text).trim();
  if (/^\d+$/.test(t)) return Number(t);
  const m = t.match(/^(\d+):([0-5]\d)$/);
  return m ? Number(m[1]) * 60 + Number(m[2]) : NaN;
}

// Polje za unos (label + input) za dijaloge.
export function field(labelText, value = '', type = 'text') {
  const wrap = el('div', 'field');
  wrap.appendChild(el('label', null, labelText));
  const input = el('input');
  input.type = type;
  input.value = value;
  input.spellcheck = false;
  input.autocomplete = 'off';
  wrap.appendChild(input);
  return { wrap, input };
}

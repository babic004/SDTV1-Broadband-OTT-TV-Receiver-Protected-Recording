#!/usr/bin/env bash
# Pokretanje celog demo sistema O03: head-end (8080) → middleware (8090/8091) → Chrome u kiosk režimu.
#
# Upotreba:
#   scripts/run_demo.sh               — pokreni sve i otvori prijemnik u Chrome-u (preko celog ekrana)
#   scripts/run_demo.sh --no-browser  — samo servisi (za automatske testove ili ručni pregledač)
#   scripts/run_demo.sh --window      — Chrome u prozoru 1920×1080 umesto kiosk režima
# Zaustavljanje: scripts/stop_demo.sh
#
# Pri prvom pokretanju skripta sama: priprema medije (prepare_media.py, ~5–10 min), pravi SIGNAL LOST segment
# i prevodi middleware (cmake). Logovi: ~/.local/share/o03-receiver/logs/{headend,middleware}.log
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOG_DIR="$HOME/.local/share/o03-receiver/logs"
RUN_DIR="$HOME/.local/share/o03-receiver/run"
BROWSER=kiosk
for arg in "$@"; do
  case "$arg" in
    --no-browser) BROWSER=none ;;
    --window)     BROWSER=window ;;
    *) echo "Nepoznata opcija: $arg"; exit 2 ;;
  esac
done
mkdir -p "$LOG_DIR" "$RUN_DIR"
cd "$REPO"

wait_for() {  # naziv URL
  for _ in $(seq 1 50); do
    if curl -s -o /dev/null "$2"; then echo "  $1 je spreman"; return 0; fi
    sleep 0.2
  done
  echo "  $1 se nije pokrenuo — pogledaj $LOG_DIR"; exit 1
}

# ---------------------------------------------------------------- 1. priprema (samo prvi put)
if [ ! -f headend/media/ch1/info.json ]; then
  echo "== Priprema medija (preuzimanje HLS izvora i transkodiranje u DASH)…"
  python3 scripts/prepare_media.py
fi
if [ ! -f assets/signal_lost/video.m4s ]; then
  echo "== Pravljenje SIGNAL LOST segmenta…"
  scripts/make_signal_lost.sh
fi
if [ ! -x build/o03_receiver ] || [ -n "$(find middleware -newer build/o03_receiver -name '*.[ch]*' | head -1)" ]; then
  echo "== Prevođenje middleware-a…"
  cmake -S middleware -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build -j"$(nproc)"
fi

# ---------------------------------------------------------------- 2. servisi
"$REPO/scripts/stop_demo.sh" --quiet || true

echo "== Head-end (http://127.0.0.1:8080)"
nohup python3 -I headend/headend.py >"$LOG_DIR/headend.log" 2>&1 &
echo $! >"$RUN_DIR/headend.pid"
wait_for "head-end" "http://127.0.0.1:8080/admin/status"

echo "== Middleware (UI http://127.0.0.1:8090, mediji http://127.0.0.1:8091)"
nohup build/o03_receiver config/receiver.json >"$LOG_DIR/middleware.log" 2>&1 &
echo $! >"$RUN_DIR/middleware.pid"
wait_for "middleware" "http://127.0.0.1:8090/api/session"

# ---------------------------------------------------------------- 3. Web UI
CHROME="$(command -v google-chrome || command -v chromium || command -v chromium-browser || true)"
PROFILE="$RUN_DIR/chrome-profile"        # odvojen profil: ne dira lični Chrome korisnika
FLAGS=(--user-data-dir="$PROFILE" --no-first-run --autoplay-policy=no-user-gesture-required --app=http://127.0.0.1:8090/)
case "$BROWSER" in
  none)   echo "== Bez pregledača. Otvori http://127.0.0.1:8090/ ručno." ;;
  kiosk)  [ -n "$CHROME" ] || { echo "Chrome nije pronađen"; exit 1; }
          nohup "$CHROME" "${FLAGS[@]}" --kiosk >/dev/null 2>&1 & echo $! >"$RUN_DIR/chrome.pid" ;;
  window) [ -n "$CHROME" ] || { echo "Chrome nije pronađen"; exit 1; }
          nohup "$CHROME" "${FLAGS[@]}" --window-size=1920,1080 >/dev/null 2>&1 & echo $! >"$RUN_DIR/chrome.pid" ;;
esac

cat <<INFO

Demo je pokrenut. Korisnici: user_a / pass_a, user_b / pass_b
Simulacije na head-end-u:
  curl -X POST localhost:8080/admin/corrupt-key -d '{"enabled":true,"channel_id":"ch1"}'   # pogrešan ključ
  curl -X POST localhost:8080/admin/outage      -d '{"enabled":true}'                      # prekid mreže
  scripts/demo_keys.sh missing|corrupt|restore <recording_id>                               # ključ snimka
Zaustavljanje: scripts/stop_demo.sh
INFO

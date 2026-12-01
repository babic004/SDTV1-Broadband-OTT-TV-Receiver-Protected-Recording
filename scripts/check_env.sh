#!/usr/bin/env bash
# Provera razvojnog/izvršnog okruženja za O03 (Grupa 7).
# Upotreba: scripts/check_env.sh      — izlazni kod 0 ako je sve obavezno prisutno.
set -u
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO"
MISSING=0

ok()   { printf '  %-30s OK    %s\n' "$1" "$2"; }
bad()  { printf '  %-30s NEMA  %s\n' "$1" "$2"; MISSING=1; }
warn() { printf '  %-30s --    %s\n' "$1" "$2"; }

tool() {  # naziv komanda "verzija-komanda" "kako instalirati"
  if command -v "$2" >/dev/null 2>&1; then ok "$1" "$($3 2>&1 | head -1)"; else bad "$1" "$4"; fi
}
pkg() {   # dev paket
  if dpkg-query -W -f='${Status}' "$1" 2>/dev/null | grep -q 'install ok installed'; then
    ok "$1" "$(dpkg-query -W -f='${Version}' "$1")"
  else bad "$1" "sudo apt install $1"; fi
}

echo "== Sistem: $(lsb_release -ds 2>/dev/null) ($(uname -m))"

echo "== Build i alati"
tool "git"        git     "git --version"     "sudo apt install git"
tool "g++"        g++     "g++ --version"     "sudo apt install g++"
tool "cmake"      cmake   "cmake --version"   "sudo apt install cmake"
tool "ctest"      ctest   "ctest --version"   "sudo apt install cmake"
tool "pkg-config" pkg-config "pkg-config --version" "sudo apt install pkg-config"
tool "python3 (head-end)" python3 "python3 --version" "sudo apt install python3"
tool "curl"       curl    "curl --version"    "sudo apt install curl"

echo "== Mediji"
tool "ffmpeg"     ffmpeg  "ffmpeg -version"   "sudo apt install ffmpeg"
tool "ffprobe"    ffprobe "ffprobe -version"  "sudo apt install ffmpeg"
YT_DLP_BIN=""
for cand in "$REPO/.venv/bin/yt-dlp" "$REPO/yt-downloader/venv/bin/yt-dlp" "$(command -v yt-dlp 2>/dev/null || true)"; do
  if [ -n "$cand" ] && [ -x "$cand" ]; then YT_DLP_BIN="$cand"; break; fi
done
if [ -n "$YT_DLP_BIN" ]; then
  ok "yt-dlp" "$("$YT_DLP_BIN" --version 2>&1 | head -1) ($YT_DLP_BIN)"
else
  bad "yt-dlp" "pip install -r requirements.txt (ili scripts/install_deps.sh)"
fi
if command -v ffmpeg >/dev/null 2>&1; then
  for f in "encoders: libx264" "encoders: aac" "filters: drawtext" "muxers: dash" "demuxers: hls" "protocols: https"; do
    kind=${f%%:*}; name=${f#*: }
    if ffmpeg -hide_banner -"$kind" 2>/dev/null | grep -qw "$name"; then ok "ffmpeg $kind/$name" ""; else bad "ffmpeg $kind/$name" "ffmpeg build bez ove podrške"; fi
  done
fi

echo "== C++ biblioteke (dev)"
for p in libcpp-httplib-dev libcurl4-openssl-dev nlohmann-json3-dev libgtest-dev libssl-dev zlib1g-dev libbrotli-dev fonts-dejavu-core; do pkg "$p"; done

echo "== Pregledač za Web UI (kiosk, MSE + H.264/AAC)"
BROWSER=""
for b in google-chrome chromium chromium-browser; do
  if command -v "$b" >/dev/null 2>&1; then BROWSER=$b; ok "$b" "$($b --version 2>/dev/null | head -1)"; fi
done
if [ -z "$BROWSER" ]; then
  bad "chrome/chromium" "Google Chrome (.deb) ili: sudo snap install chromium"
  command -v firefox >/dev/null 2>&1 && warn "firefox (rezerva)" "$(firefox --version 2>/dev/null)"
fi

echo "== Web biblioteke (ne instaliraju se sistemski)"
if [ -f web/vendor/shaka-player.compiled.js ]; then ok "Shaka Player" "web/vendor/shaka-player.compiled.js"
else warn "Shaka Player" "još nije u repou: npm install shaka-player → dist/shaka-player.compiled.js u web/vendor/"; fi

echo
if [ $MISSING -eq 0 ]; then echo "Sve obavezno je instalirano."; else echo "Nedostaju stavke označene sa NEMA."; fi
exit $MISSING

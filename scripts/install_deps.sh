#!/usr/bin/env bash
# Instalira sistemske i E2E zavisnosti za O03 na Debian/Ubuntu sistemima.
# Putanje se računaju iz lokacije skripte, pa poziv ne zavisi od trenutnog direktorijuma.
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ ! -r /etc/os-release ]]; then
  echo "Ne mogu da prepoznam Linux distribuciju (/etc/os-release nedostaje)." >&2
  exit 1
fi
# shellcheck disable=SC1091
. /etc/os-release
case "${ID:-}" in
  debian|ubuntu) ;;
  *)
    echo "Ovaj instalater podržava Debian i Ubuntu; pronađen je: ${PRETTY_NAME:-${ID:-nepoznat}}." >&2
    exit 1
    ;;
esac

if [[ "$(id -u)" -eq 0 ]]; then
  SUDO=()
elif command -v sudo >/dev/null 2>&1; then
  SUDO=(sudo)
else
  echo "Instalacija sistemskih paketa zahteva root ili sudo." >&2
  exit 1
fi

echo "== Osvežavanje APT indeksa"
"${SUDO[@]}" apt-get update

echo "== Instalacija build, runtime, medijskih i test paketa"
"${SUDO[@]}" apt-get install -y \
  build-essential \
  ca-certificates \
  cmake \
  curl \
  ffmpeg \
  fonts-dejavu-core \
  git \
  iproute2 \
  libbrotli-dev \
  libcpp-httplib-dev \
  libcurl4-openssl-dev \
  libgtest-dev \
  libssl-dev \
  nlohmann-json3-dev \
  nodejs \
  npm \
  pkg-config \
  python3 \
  python3-pip \
  python3-venv \
  zlib1g-dev

version_at_least() {
  dpkg --compare-versions "$1" ge "$2"
}

cmake_version="$(cmake --version | awk 'NR == 1 {print $3}')"
if ! version_at_least "$cmake_version" 3.22; then
  echo "Potreban je CMake 3.22 ili noviji; instalirana verzija je $cmake_version." >&2
  exit 1
fi

node_version="$(node --version | sed 's/^v//')"
if ! version_at_least "$node_version" 18.0; then
  echo "Potreban je Node.js 18 ili noviji za E2E testove; instalirana verzija je $node_version." >&2
  echo "Instaliraj noviju LTS verziju Node.js-a, pa ponovo pokreni ovu skriptu." >&2
  exit 1
fi

echo "== Instalacija Chrome/Chromium pregledača"
if command -v google-chrome >/dev/null 2>&1 || \
   command -v chromium >/dev/null 2>&1 || \
   command -v chromium-browser >/dev/null 2>&1; then
  echo "Pregledač je već instaliran."
else
  chromium_candidate="$(apt-cache policy chromium 2>/dev/null | awk '/Candidate:/ {print $2}')"
  if [[ -n "$chromium_candidate" && "$chromium_candidate" != "(none)" ]]; then
    "${SUDO[@]}" apt-get install -y chromium
  elif command -v snap >/dev/null 2>&1; then
    "${SUDO[@]}" snap install chromium
  elif [[ "$(dpkg --print-architecture)" == amd64 ]]; then
    chrome_deb="$(mktemp --suffix=.deb)"
    trap 'rm -f "$chrome_deb"' EXIT
    curl -fsSL \
      https://dl.google.com/linux/direct/google-chrome-stable_current_amd64.deb \
      -o "$chrome_deb"
    "${SUDO[@]}" apt-get install -y "$chrome_deb"
  else
    echo "Nije pronađen Chromium paket niti Snap; instaliraj Chrome/Chromium ručno." >&2
    exit 1
  fi
fi

echo "== Instalacija E2E Node.js paketa"
npm --prefix "$REPO/tests/e2e" ci

echo "== Instalacija Python zavisnosti (requirements.txt)"
if [[ ! -d "$REPO/.venv" ]]; then
  python3 -m venv "$REPO/.venv"
fi
"$REPO/.venv/bin/pip" install --upgrade pip
"$REPO/.venv/bin/pip" install -r "$REPO/requirements.txt"

echo "== Provera zavisnosti"
"$REPO/scripts/check_env.sh"

echo "Instalacija je završena."
printf 'Pokreni demo: %q\n' "$REPO/scripts/run_demo.sh"
printf 'Pokreni samo servise: %q --no-browser\n' "$REPO/scripts/run_demo.sh"
printf 'E2E test: npm --prefix %q test\n' "$REPO/tests/e2e"

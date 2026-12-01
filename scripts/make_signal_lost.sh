#!/usr/bin/env bash
# Generiše „SIGNAL LOST” segment (Q-125, specification/interfaces.md Sek. 5.1):
# 2 s videa 1920x1080, 25 fps, H.264 Main, zatvoreni GOP + 2 s AAC tišine 48 kHz stereo,
# kao fMP4/DASH: init-video.mp4, init-audio.mp4, video.m4s, audio.m4s.
#
# Upotreba: scripts/make_signal_lost.sh [izlazni_direktorijum]   (podrazumevano: assets/signal_lost)
# Zahteva: ffmpeg sa libx264 i drawtext (sudo apt install ffmpeg)
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${1:-$REPO/assets/signal_lost}"
FONT="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

command -v ffmpeg >/dev/null || { echo "ffmpeg nije instaliran (sudo apt install ffmpeg)" >&2; exit 1; }
[ -f "$FONT" ] || { echo "Font nije pronađen: $FONT (sudo apt install fonts-dejavu-core)" >&2; exit 1; }

ffmpeg -hide_banner -loglevel error -y \
  -f lavfi -i "color=c=black:s=1920x1080:r=25:d=2" \
  -f lavfi -i "anullsrc=r=48000:cl=stereo" \
  -vf "drawtext=fontfile=${FONT}:text='SIGNAL LOST':fontcolor=white:fontsize=120:x=(w-text_w)/2:y=(h-text_h)/2" \
  -c:v libx264 -profile:v main -pix_fmt yuv420p -r 25 -g 50 -keyint_min 50 -sc_threshold 0 \
  -c:a aac -b:a 128k -ar 48000 -ac 2 \
  -t 2 \
  -f dash -seg_duration 2 -use_template 1 -use_timeline 0 \
  -init_seg_name 'init-$RepresentationID$.mp4' \
  -media_seg_name 'seg-$RepresentationID$-$Number$.m4s' \
  -adaptation_sets "id=0,streams=v id=1,streams=a" \
  "$TMP/manifest.mpd"

mkdir -p "$OUT"
cp "$TMP/init-0.mp4"   "$OUT/init-video.mp4"
cp "$TMP/init-1.mp4"   "$OUT/init-audio.mp4"
cp "$TMP/seg-0-1.m4s"  "$OUT/video.m4s"
cp "$TMP/seg-1-1.m4s"  "$OUT/audio.m4s"

echo "SIGNAL LOST segment je u: $OUT"
ls -l "$OUT"

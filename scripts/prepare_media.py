#!/usr/bin/env python3
"""
Priprema medija za head-end (jednokratno, offline) — Q-110, Q-113.

Za svaki kanal iz headend/channels.json:
  1. pročita HLS izvor (master ili media playlistu) i izabere najbolju varijantu do 1080p,
  2. FFmpeg-om (jedan prolaz) transkoduje u ABR lestvicu (adaptive streaming, Q-130):
       v1080 1920x1080 4500k, v720 1280x720 2500k, v540 960x540 1400k, v360 640x360 600k
       (lestvica se menja ključem "abr_ladder" u headend/headend_config.json),
       svi kvaliteti: 25 fps, H.264 Main, zatvoreni GOP 2 s (poravnati segmenti); AAC-LC 48 kHz stereo,
  3. upiše MPEG-DASH segmente sa ODVOJENIM video i audio trakama (AD-08):
       headend/media/<channel_id>/init-<kvalitet>.mp4, <kvalitet>/00000.m4s ...   (za svaki kvalitet)
       headend/media/<channel_id>/init-audio.mp4, audio/00000.m4s ...
       headend/media/<channel_id>/info.json   (broj segmenata, timescale, kodeci, lista "representations")
     Iz svakog segmenta se uklanja 'sidx' kutija, pa head-end u live petlji menja samo 'tfdt'.

Upotreba:
    python3 scripts/prepare_media.py              # svi kanali
    python3 scripts/prepare_media.py ch2 ch3      # samo navedeni
    python3 scripts/prepare_media.py --force      # ponovo, i ako već postoji
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.parse
import urllib.request
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from media_utils import (
    build_abr_dash_cmd,
    check_ffmpeg_tools,
    collect_dash_segments,
    load_abr_ladder,
    load_headend_config,
    probe_media,
)

CFG = load_headend_config()
ROOT = str(CFG["repo_root"])
CHANNELS_FILE = str(CFG["channels_file"])
MEDIA_ROOT = str(CFG["media_dir"])

SEGMENT_SECONDS = CFG["segment_seconds"]
MAX_SECONDS = 180          # najviše 3 min po kanalu (izvori su 1–3 min)
FPS = 25
LADDER = load_abr_ladder(CFG["config"])
TARGET_W, TARGET_H = LADDER[0]["width"], LADDER[0]["height"]     # vrh lestvice


# ---------------------------------------------------------------- HLS izvor
def http_get(url):
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(req, timeout=30) as resp:
        return resp.geturl(), resp.read().decode("utf-8", "replace")


def pick_variant(url):
    """Vraća URL media playliste: najveći BANDWIDTH čija je visina <= 1080 (ili najveći ako nema RESOLUTION)."""
    base, text = http_get(url)
    if "#EXT-X-STREAM-INF" not in text:
        return base
    lines = text.splitlines()
    candidates = []
    for i, line in enumerate(lines):
        if line.startswith("#EXT-X-STREAM-INF"):
            bandwidth = int(re.search(r"BANDWIDTH=(\d+)", line).group(1))
            res = re.search(r"RESOLUTION=(\d+)x(\d+)", line)
            height = int(res.group(2)) if res else 0
            candidates.append((height <= TARGET_H, bandwidth, urllib.parse.urljoin(base, lines[i + 1].strip())))
    candidates.sort(reverse=True)
    return candidates[0][2]


def probe(url):
    info = probe_media(url)
    return info["has_audio"], info["duration"]


# ---------------------------------------------------------------- transkodiranje
def transcode(channel, force):
    out_dir = Path(MEDIA_ROOT) / channel["channel_id"]
    info_path = out_dir / "info.json"
    if info_path.exists() and not force:
        with open(info_path, encoding="utf-8") as f:
            reps = json.load(f).get("representations")
        note = f"{len(reps)} kvaliteta" if reps else "jedan kvalitet, bez ABR — --force za ABR lestvicu"
        print(f"[{channel['channel_id']}] već pripremljeno ({note}) — preskačem (--force za ponovo)")
        return
    print(f"[{channel['channel_id']}] izvor: {channel['source']}")
    variant = pick_variant(channel["source"])
    has_audio, duration = probe(variant)
    seconds = int(min(duration or MAX_SECONDS, MAX_SECONDS)) // SEGMENT_SECONDS * SEGMENT_SECONDS
    print(f"[{channel['channel_id']}] varijanta: {variant}\n"
          f"[{channel['channel_id']}] trajanje {duration:.1f} s → koristi se {seconds} s, audio: {has_audio}")

    tmp = Path(tempfile.mkdtemp(prefix="o03_prep_"))
    staging = Path(MEDIA_ROOT) / f".staging_{channel['channel_id']}_{os.getpid()}"
    try:
        inputs = ["-i", variant]
        if not has_audio:                                   # tišina, da svaki kanal ima istu strukturu
            inputs += ["-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo"]
        cmd = build_abr_dash_cmd(
            inputs, "0:v:0", "0:a:0" if has_audio else "1:a:0", tmp, LADDER, FPS, SEGMENT_SECONDS,
            duration=seconds,
            pre_filter=f"scale={TARGET_W}:{TARGET_H}:force_original_aspect_ratio=decrease,"
                       f"pad={TARGET_W}:{TARGET_H}:(ow-iw)/2:(oh-ih)/2,fps={FPS},setsar=1",
        )
        print(f"[{channel['channel_id']}] ABR lestvica: " +
              ", ".join(f"{r['id']} {r['width']}x{r['height']} {r['bitrate_k']}k" for r in LADDER))
        subprocess.run(cmd, check=True)

        info = collect_dash_segments(
            tmp,
            staging,
            channel["channel_id"],
            SEGMENT_SECONDS,
            LADDER,
            FPS,
            extra_info={"source": channel["source"], "variant": variant},
        )
        out_dir.parent.mkdir(parents=True, exist_ok=True)
        if out_dir.exists():
            shutil.rmtree(out_dir)
        os.replace(staging, out_dir)
        reps = ", ".join(f"{r['id']}≈{r['avg_bandwidth'] // 1000}k" for r in info["representations"])
        print(f"[{channel['channel_id']}] gotovo: {info['segments']} segmenata "
              f"({info['segments'] * SEGMENT_SECONDS} s), kvaliteti: {reps} → {out_dir}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
        shutil.rmtree(staging, ignore_errors=True)


def main():
    check_ffmpeg_tools()
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    force = "--force" in sys.argv
    with open(CHANNELS_FILE, encoding="utf-8") as f:
        channels = json.load(f)["channels"]
    for channel in channels:
        if channel.get("type", "prepared") != "prepared":
            continue
        if args and channel["channel_id"] not in args:
            continue
        transcode(channel, force)


if __name__ == "__main__":
    main()

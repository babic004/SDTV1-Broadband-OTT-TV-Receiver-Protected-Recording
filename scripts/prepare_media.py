#!/usr/bin/env python3
"""
Priprema medija za head-end (jednokratno, offline) — Q-110, Q-113.

Za svaki kanal iz headend/channels.json:
  1. pročita HLS izvor (master ili media playlistu) i izabere najbolju varijantu do 1080p,
  2. FFmpeg-om transkoduje u zajednički profil:
       1920x1080, 25 fps, H.264 Main, zatvoreni GOP 2 s, AAC-LC 48 kHz stereo, segmenti 2 s,
  3. upiše MPEG-DASH segmente sa ODVOJENIM video i audio trakama (AD-08):
       headend/media/<channel_id>/init-video.mp4, init-audio.mp4,
       headend/media/<channel_id>/video/00000.m4s ..., audio/00000.m4s ...,
       headend/media/<channel_id>/info.json   (broj segmenata, timescale, kodeci)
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
import struct
import subprocess
import sys
import tempfile
import urllib.parse
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CHANNELS_FILE = os.path.join(ROOT, "headend", "channels.json")
MEDIA_ROOT = os.path.join(ROOT, "headend", "media")

SEGMENT_SECONDS = 2
MAX_SECONDS = 180          # najviše 3 min po kanalu (izvori su 1–3 min)
TARGET_W, TARGET_H, FPS = 1920, 1080, 25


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
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-show_entries", "stream=codec_type:format=duration", "-of", "json", url],
        capture_output=True, text=True, timeout=120)
    info = json.loads(out.stdout or "{}")
    kinds = {s.get("codec_type") for s in info.get("streams", [])}
    duration = float(info.get("format", {}).get("duration") or 0)
    return ("audio" in kinds), duration


# ---------------------------------------------------------------- MP4 pomoćne funkcije
def iter_boxes(data, start=0, end=None):
    end = len(data) if end is None else end
    offset = start
    while offset + 8 <= end:
        size, kind = struct.unpack(">I4s", data[offset:offset + 8])
        header = 8
        if size == 1:
            size = struct.unpack(">Q", data[offset + 8:offset + 16])[0]
            header = 16
        elif size == 0:
            size = end - offset
        yield kind.decode("latin1"), offset, size, header
        offset += size


def strip_sidx(data):
    return b"".join(data[off:off + size] for kind, off, size, _ in iter_boxes(data) if kind != "sidx")


def read_timescale(init_data):
    """timescale iz 'mdhd' kutije (moov/trak/mdia/mdhd)."""
    i = init_data.find(b"mdhd")
    version = init_data[i + 4]
    pos = i + 4 + 4 + (16 if version == 1 else 8)
    return struct.unpack(">I", init_data[pos:pos + 4])[0]


# ---------------------------------------------------------------- transkodiranje
def transcode(channel, force):
    out_dir = os.path.join(MEDIA_ROOT, channel["channel_id"])
    if os.path.exists(os.path.join(out_dir, "info.json")) and not force:
        print(f"[{channel['channel_id']}] već pripremljeno — preskačem (--force za ponovo)")
        return
    print(f"[{channel['channel_id']}] izvor: {channel['source']}")
    variant = pick_variant(channel["source"])
    has_audio, duration = probe(variant)
    seconds = int(min(duration or MAX_SECONDS, MAX_SECONDS)) // SEGMENT_SECONDS * SEGMENT_SECONDS
    print(f"[{channel['channel_id']}] varijanta: {variant}\n"
          f"[{channel['channel_id']}] trajanje {duration:.1f} s → koristi se {seconds} s, audio: {has_audio}")

    tmp = tempfile.mkdtemp(prefix="o03_prep_")
    cmd = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", variant]
    if not has_audio:                                   # tišina, da svaki kanal ima istu strukturu
        cmd += ["-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo"]
    cmd += ["-t", str(seconds), "-map", "0:v:0", "-map", "0:a:0" if has_audio else "1:a:0",
            "-vf", f"scale={TARGET_W}:{TARGET_H}:force_original_aspect_ratio=decrease,"
                   f"pad={TARGET_W}:{TARGET_H}:(ow-iw)/2:(oh-ih)/2,fps={FPS},setsar=1",
            "-c:v", "libx264", "-profile:v", "main", "-preset", "veryfast", "-pix_fmt", "yuv420p",
            "-b:v", "4500k", "-maxrate", "5000k", "-bufsize", "9000k",
            "-g", str(FPS * SEGMENT_SECONDS), "-keyint_min", str(FPS * SEGMENT_SECONDS), "-sc_threshold", "0",
            "-c:a", "aac", "-b:a", "128k", "-ar", "48000", "-ac", "2",
            "-f", "dash", "-seg_duration", str(SEGMENT_SECONDS), "-use_template", "1", "-use_timeline", "0",
            "-init_seg_name", "init-$RepresentationID$.mp4",
            "-media_seg_name", "$RepresentationID$-$Number%05d$.m4s",
            "-adaptation_sets", "id=0,streams=v id=1,streams=a",
            os.path.join(tmp, "manifest.mpd")]
    subprocess.run(cmd, check=True)

    mpd = open(os.path.join(tmp, "manifest.mpd")).read()
    codecs = re.findall(r'codecs="([^"]+)"', mpd)
    if os.path.exists(out_dir):
        shutil.rmtree(out_dir)
    for track in ("video", "audio"):
        os.makedirs(os.path.join(out_dir, track))

    shutil.copy(os.path.join(tmp, "init-0.mp4"), os.path.join(out_dir, "init-video.mp4"))
    shutil.copy(os.path.join(tmp, "init-1.mp4"), os.path.join(out_dir, "init-audio.mp4"))
    counts = {}
    for rep_id, track in (("0", "video"), ("1", "audio")):
        names = sorted(f for f in os.listdir(tmp) if f.startswith(rep_id + "-") and f.endswith(".m4s"))
        for index, name in enumerate(names):
            data = strip_sidx(open(os.path.join(tmp, name), "rb").read())
            open(os.path.join(out_dir, track, f"{index:05d}.m4s"), "wb").write(data)
        counts[track] = len(names)
    shutil.rmtree(tmp)

    segments = min(counts.values())                      # video i audio moraju imati isti broj
    info = {
        "channel_id": channel["channel_id"],
        "segments": segments,
        "segment_seconds": SEGMENT_SECONDS,
        "video_timescale": read_timescale(open(os.path.join(out_dir, "init-video.mp4"), "rb").read()),
        "audio_timescale": read_timescale(open(os.path.join(out_dir, "init-audio.mp4"), "rb").read()),
        "video_codec": codecs[0] if codecs else "avc1.4d4028",
        "audio_codec": codecs[1] if len(codecs) > 1 else "mp4a.40.2",
        "width": TARGET_W, "height": TARGET_H, "fps": FPS,
        "source": channel["source"], "variant": variant,
    }
    json.dump(info, open(os.path.join(out_dir, "info.json"), "w"), indent=2)
    print(f"[{channel['channel_id']}] gotovo: {segments} segmenata ({segments * SEGMENT_SECONDS} s) → {out_dir}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    force = "--force" in sys.argv
    channels = json.load(open(CHANNELS_FILE))["channels"]
    for channel in channels:
        if channel.get("type", "prepared") != "prepared":
            continue
        if args and channel["channel_id"] not in args:
            continue
        transcode(channel, force)


if __name__ == "__main__":
    main()

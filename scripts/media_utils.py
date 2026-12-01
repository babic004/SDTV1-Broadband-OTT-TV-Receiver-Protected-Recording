#!/usr/bin/env python3
"""Deljene pomoćne funkcije za pripremu medija, MP4/DASH obradu i atomični upis."""
import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent


def _resolve_path(raw: str | None, default: str, base_dir: Path) -> Path:
    val = raw or default
    p = Path(val).expanduser()
    return p if p.is_absolute() else (base_dir / p).resolve()


def load_headend_config(repo_root: Path = REPO_ROOT) -> dict:
    """Učitava headend/headend_config.json i config/receiver.json i vraća razrešene putanje i URL-ove."""
    headend_dir = (repo_root / "headend").resolve()
    cfg_path = headend_dir / "headend_config.json"
    config = {}
    if cfg_path.exists():
        with open(cfg_path, encoding="utf-8") as f:
            config = json.load(f)

    env_media = os.environ.get("O03_HEADEND_MEDIA_DIR") or os.environ.get("HEADEND_MEDIA_DIR")
    if env_media:
        media_dir = Path(env_media).expanduser().resolve()
    else:
        media_dir = _resolve_path(config.get("media_dir"), "media", headend_dir)

    channels_file = _resolve_path(config.get("channels_file"), "channels.json", headend_dir)
    segment_seconds = int(config.get("segment_seconds", 2))

    bind = config.get("bind", "127.0.0.1")
    port = int(config.get("port", 8080))
    default_headend_url = f"http://{bind}:{port}"
    middleware_url = "http://127.0.0.1:8090"

    receiver_cfg_path = repo_root / "config" / "receiver.json"
    if receiver_cfg_path.exists():
        try:
            with open(receiver_cfg_path, encoding="utf-8") as f:
                rcfg = json.load(f)
            default_headend_url = rcfg.get("headend_url", default_headend_url)
            listen = rcfg.get("listen", {})
            mw_bind = listen.get("bind", "127.0.0.1")
            mw_port = int(listen.get("api_port", 8090))
            middleware_url = f"http://{mw_bind}:{mw_port}"
        except (OSError, ValueError, TypeError):
            pass

    headend_url = (
        os.environ.get("O03_HEADEND_URL")
        or os.environ.get("HEADEND_URL")
        or default_headend_url
    ).rstrip("/")

    return {
        "repo_root": repo_root,
        "headend_dir": headend_dir,
        "config": config,
        "media_dir": media_dir,
        "channels_file": channels_file,
        "segment_seconds": segment_seconds,
        "headend_url": headend_url,
        "middleware_url": middleware_url.rstrip("/"),
    }


def check_ffmpeg_tools() -> tuple[str, str]:
    """Proverava dostupnost ffmpeg i ffprobe binarnih fajlova u PATH-u."""
    ffmpeg = shutil.which("ffmpeg")
    ffprobe = shutil.which("ffprobe")
    missing = [name for name, path in (("ffmpeg", ffmpeg), ("ffprobe", ffprobe)) if not path]
    if missing:
        raise FileNotFoundError(
            f"Nedostaju obavezni alati: {', '.join(missing)}. "
            "Instaliraj ih putem: sudo apt install ffmpeg"
        )
    return ffmpeg, ffprobe


def iter_boxes(data: bytes, start: int = 0, end: int | None = None):
    """Obilazi top-level ili ugnježdene MP4 kutije."""
    end = len(data) if end is None else end
    offset = start
    while offset + 8 <= end:
        size, kind = struct.unpack(">I4s", data[offset:offset + 8])
        header = 8
        if size == 1:
            if offset + 16 > end:
                return
            size = struct.unpack(">Q", data[offset + 8:offset + 16])[0]
            header = 16
        elif size == 0:
            size = end - offset
        if size < header or offset + size > end:
            return
        yield kind.decode("latin1"), offset, size, header
        offset += size


def strip_sidx(data: bytes) -> bytes:
    """Uklanja 'sidx' kutiju iz fMP4 segmenta kako bi head-end menjao samo 'tfdt'."""
    return b"".join(data[off:off + size] for kind, off, size, _ in iter_boxes(data) if kind != "sidx")


def read_timescale(init_data: bytes) -> int:
    """Čita timescale iz 'mdhd' kutije u init segmentu."""
    i = init_data.find(b"mdhd")
    if i < 0:
        raise ValueError("Init segment nema 'mdhd' kutiju")
    version = init_data[i + 4]
    pos = i + 4 + 4 + (16 if version == 1 else 8)
    return struct.unpack(">I", init_data[pos:pos + 4])[0]


def probe_media(path: str | Path, timeout: int = 120) -> dict:
    """Ispituje video/audio strimove i trajanje pomoću ffprobe."""
    proc = subprocess.run(
        [
            "ffprobe", "-v", "error",
            "-show_entries", "stream=index,codec_type,codec_name,width,height,r_frame_rate",
            "-show_entries", "format=duration",
            "-of", "json",
            str(path),
        ],
        capture_output=True,
        text=True,
        timeout=timeout,
        check=True,
    )
    info = json.loads(proc.stdout or "{}")
    streams = info.get("streams", [])
    v_stream = next((s for s in streams if s.get("codec_type") == "video"), None)
    a_stream = next((s for s in streams if s.get("codec_type") == "audio"), None)
    duration = float(info.get("format", {}).get("duration") or 0.0)
    return {
        "has_video": v_stream is not None,
        "has_audio": a_stream is not None,
        "vcodec": (v_stream or {}).get("codec_name", ""),
        "acodec": (a_stream or {}).get("codec_name", ""),
        "width": int((v_stream or {}).get("width") or 0),
        "height": int((v_stream or {}).get("height") or 0),
        "duration": duration,
    }


def atomic_write_bytes(path: Path, data: bytes) -> None:
    """Atomični upis bajtova u fajl na istom fajl-sistemu (temp + fsync + replace)."""
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=str(path.parent))
    tmp_path = Path(tmp_name)
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        os.replace(tmp_path, path)
    except Exception:
        tmp_path.unlink(missing_ok=True)
        raise


def atomic_write_json(path: Path, data: dict) -> None:
    """Atomični upis JSON objekta sa UTF-8 formatiranjem."""
    payload = (json.dumps(data, indent=2, ensure_ascii=False) + "\n").encode("utf-8")
    atomic_write_bytes(path, payload)


def atomic_copy_file(src: Path, dst: Path) -> None:
    """Kopira fajl na odredišni fajl-sistem preko privremenog fajla pa atomično preimenuje."""
    dst.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=f".{dst.name}.", suffix=".tmp", dir=str(dst.parent))
    tmp_path = Path(tmp_name)
    try:
        with os.fdopen(fd, "wb") as out_f, open(src, "rb") as in_f:
            shutil.copyfileobj(in_f, out_f, length=1024 * 1024)
            out_f.flush()
            os.fsync(out_f.fileno())
        os.replace(tmp_path, dst)
    except Exception:
        tmp_path.unlink(missing_ok=True)
        raise


def collect_dash_segments(
    dash_dir: Path,
    out_dir: Path,
    channel_id: str,
    segment_seconds: int,
    width: int,
    height: int,
    fps: int,
    extra_info: dict | None = None,
) -> dict:
    """Pakuje FFmpeg DASH izlaz u strukturu head-end-a (init-*.mp4, video/*.m4s, audio/*.m4s, info.json)."""
    mpd_path = dash_dir / "manifest.mpd"
    mpd = mpd_path.read_text(encoding="utf-8")
    codecs = re.findall(r'codecs="([^"]+)"', mpd)

    init_v_src = dash_dir / "init-0.mp4"
    init_a_src = dash_dir / "init-1.mp4"
    if not init_v_src.exists() or not init_a_src.exists():
        raise RuntimeError("DASH pakovanje nije generisalo init-0.mp4 i init-1.mp4")

    v_names = sorted(f for f in os.listdir(dash_dir) if f.startswith("0-") and f.endswith(".m4s"))
    a_names = sorted(f for f in os.listdir(dash_dir) if f.startswith("1-") and f.endswith(".m4s"))
    segments = min(len(v_names), len(a_names))
    if segments <= 0:
        raise RuntimeError("DASH pakovanje nije generisalo nijedan video/audio segment")

    for track in ("video", "audio"):
        (out_dir / track).mkdir(parents=True, exist_ok=True)

    init_v_data = init_v_src.read_bytes()
    init_a_data = init_a_src.read_bytes()
    (out_dir / "init-video.mp4").write_bytes(init_v_data)
    (out_dir / "init-audio.mp4").write_bytes(init_a_data)

    for track, names in (("video", v_names[:segments]), ("audio", a_names[:segments])):
        for index, name in enumerate(names):
            cleaned = strip_sidx((dash_dir / name).read_bytes())
            if not cleaned:
                raise RuntimeError(f"Prazan {track} segment {name}")
            (out_dir / track / f"{index:05d}.m4s").write_bytes(cleaned)

    info = {
        "channel_id": channel_id,
        "segments": segments,
        "segment_seconds": segment_seconds,
        "video_timescale": read_timescale(init_v_data),
        "audio_timescale": read_timescale(init_a_data),
        "video_codec": codecs[0] if codecs else "avc1.4d4028",
        "audio_codec": codecs[1] if len(codecs) > 1 else "mp4a.40.2",
        "width": width,
        "height": height,
        "fps": fps,
    }
    if extra_info:
        info.update(extra_info)

    atomic_write_json(out_dir / "info.json", info)
    return info

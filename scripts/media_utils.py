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


# ---------------------------------------------------------------- ABR lestvica (adaptive streaming, Q-130)
# Podrazumevana lestvica kvaliteta; može se pregaziti ključem "abr_ladder" u headend/headend_config.json.
# Svi kvaliteti imaju isti fps, isti fiksni GOP (= trajanje segmenta) i isti audio, pa su segmenti
# poravnati: segment n pokriva isto vreme u svakom kvalitetu i prelazak je moguć na svakoj granici segmenta.
DEFAULT_ABR_LADDER = [
    {"id": "v1080", "width": 1920, "height": 1080, "bitrate_k": 4500},
    {"id": "v720", "width": 1280, "height": 720, "bitrate_k": 2500},
    {"id": "v540", "width": 960, "height": 540, "bitrate_k": 1400},
    {"id": "v360", "width": 640, "height": 360, "bitrate_k": 600},
]
RESERVED_TRACK_IDS = {"audio", "manifest"}


def load_abr_ladder(config: dict | None = None) -> list[dict]:
    """Vraća ABR lestvicu (od najvišeg ka najnižem kvalitetu) iz konfiguracije head-end-a ili podrazumevanu."""
    raw = (config or {}).get("abr_ladder") or DEFAULT_ABR_LADDER
    ladder = []
    seen = set()
    for item in raw:
        rep_id = str(item["id"])
        width, height, bitrate_k = int(item["width"]), int(item["height"]), int(item["bitrate_k"])
        if not re.fullmatch(r"[A-Za-z0-9_]+", rep_id) or rep_id in RESERVED_TRACK_IDS or rep_id in seen:
            raise ValueError(f"Neispravan ili ponovljen id kvaliteta u abr_ladder: {rep_id!r}")
        if width <= 0 or height <= 0 or width % 2 or height % 2 or bitrate_k <= 0:
            raise ValueError(f"Neispravne dimenzije/bitrate za kvalitet {rep_id!r} (dimenzije moraju biti parne)")
        seen.add(rep_id)
        ladder.append({"id": rep_id, "width": width, "height": height, "bitrate_k": bitrate_k})
    if not ladder:
        raise ValueError("abr_ladder je prazan")
    # DASH (i FFmpeg) traže isti odnos stranica za sve kvalitete jednog AdaptationSet-a (npr. 854x480 nije 16:9).
    w0, h0 = ladder[0]["width"], ladder[0]["height"]
    for rep in ladder:
        if rep["width"] * h0 != w0 * rep["height"]:
            raise ValueError(f"Kvalitet {rep['id']!r} ({rep['width']}x{rep['height']}) nema isti odnos stranica "
                             f"kao {ladder[0]['id']!r} ({w0}x{h0})")
    return sorted(ladder, key=lambda r: (r["height"], r["bitrate_k"]), reverse=True)


def build_abr_dash_cmd(
    inputs: list[str],
    video_input: str,
    audio_input: str,
    dash_dir: Path,
    ladder: list[dict],
    fps: int,
    segment_seconds: int,
    *,
    duration: int | None = None,
    pre_filter: str = "",
    copy_top: bool = False,
    preset: str = "veryfast",
) -> list[str]:
    """
    Sastavlja jednu FFmpeg komandu koja pravi MPEG-DASH sa svim kvalitetima iz lestvice i jednim audiom.

    inputs       — argumenti ulaza (npr. ["-i", src] ili ["-i", src, "-f", "lavfi", "-i", "anullsrc=..."])
    video_input  — oznaka video toka (npr. "0:v:0"), audio_input — oznaka audio toka (npr. "1:a:0")
    pre_filter   — filter pre grananja (npr. scale/pad/fps na vrh lestvice); prazan = ulaz je već u profilu
    copy_top     — najviši kvalitet se kopira bez ponovnog enkodiranja (ulaz je već u tom profilu, yt_dl.py)

    Izlazni tokovi: video 0..N-1 redom iz lestvice, audio N (ffmpeg ih imenuje init-<i>.mp4, <i>-NNNNN.m4s).
    """
    gop = fps * segment_seconds
    encoded = ladder[1:] if copy_top else ladder
    split_n = len(encoded)
    chains = []
    if split_n:
        head = f"[{video_input}]" + (f"{pre_filter}," if pre_filter else "") + f"split={split_n}"
        head += "".join(f"[s{i}]" for i in range(split_n))
        chains.append(head)
        for i, rep in enumerate(encoded):
            chains.append(f"[s{i}]scale={rep['width']}:{rep['height']}:flags=bicubic,setsar=1[o{i}]")

    cmd = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", *inputs]
    if duration:
        cmd += ["-t", str(duration)]
    if chains:
        cmd += ["-filter_complex", ";".join(chains)]

    out_index = 0
    if copy_top:
        cmd += ["-map", video_input, f"-c:v:{out_index}", "copy"]
        out_index += 1
    for i, rep in enumerate(encoded):
        k, s = rep["bitrate_k"], f"v:{out_index}"
        cmd += [
            "-map", f"[o{i}]",
            f"-c:{s}", "libx264", f"-profile:{s}", "main", f"-preset:{s}", preset, f"-pix_fmt:{s}", "yuv420p",
            f"-b:{s}", f"{k}k", f"-maxrate:{s}", f"{int(k * 1.1)}k", f"-bufsize:{s}", f"{k * 2}k",
            f"-g:{s}", str(gop), f"-keyint_min:{s}", str(gop), f"-sc_threshold:{s}", "0",
        ]
        out_index += 1
    cmd += ["-map", audio_input]
    cmd += [
        "-c:a", "aac", "-b:a", "128k", "-ar", "48000", "-ac", "2",
        "-f", "dash", "-seg_duration", str(segment_seconds), "-use_template", "1", "-use_timeline", "0",
        "-init_seg_name", "init-$RepresentationID$.mp4",
        "-media_seg_name", "$RepresentationID$-$Number%05d$.m4s",
        "-adaptation_sets", "id=0,streams=v id=1,streams=a",
        str(dash_dir / "manifest.mpd"),
    ]
    return cmd


def _mpd_representations(mpd: str) -> dict[str, dict]:
    """Vraća {id: atributi} za svaki <Representation> iz FFmpeg MPD-a."""
    reps = {}
    for m in re.finditer(r"<Representation\b([^>]*)>", mpd):
        attrs = dict(re.findall(r'([\w:]+)="([^"]*)"', m.group(1)))
        if "id" in attrs:
            reps[attrs["id"]] = attrs
    return reps


def collect_dash_segments(
    dash_dir: Path,
    out_dir: Path,
    channel_id: str,
    segment_seconds: int,
    ladder: list[dict],
    fps: int,
    extra_info: dict | None = None,
) -> dict:
    """
    Pakuje FFmpeg DASH izlaz (build_abr_dash_cmd) u strukturu head-end-a:
        init-<rep>.mp4, <rep>/NNNNN.m4s     za svaki kvalitet iz lestvice
        init-audio.mp4, audio/NNNNN.m4s
        info.json                            (lista "representations" sa stvarnim bitrate-om)
    """
    mpd = (dash_dir / "manifest.mpd").read_text(encoding="utf-8")
    mpd_reps = _mpd_representations(mpd)
    audio_src = str(len(ladder))
    tracks = [(str(i), rep["id"]) for i, rep in enumerate(ladder)] + [(audio_src, "audio")]

    names = {}
    for src_id, _ in tracks:
        if not (dash_dir / f"init-{src_id}.mp4").exists():
            raise RuntimeError(f"DASH pakovanje nije generisalo init-{src_id}.mp4")
        names[src_id] = sorted(f for f in os.listdir(dash_dir) if f.startswith(f"{src_id}-") and f.endswith(".m4s"))
    segments = min(len(v) for v in names.values())
    if segments <= 0:
        raise RuntimeError("DASH pakovanje nije generisalo nijedan video/audio segment")

    timescales = {}
    sizes = {}
    for src_id, track in tracks:
        init_data = (dash_dir / f"init-{src_id}.mp4").read_bytes()
        (out_dir / track).mkdir(parents=True, exist_ok=True)
        (out_dir / f"init-{track}.mp4").write_bytes(init_data)
        timescales[track] = read_timescale(init_data)
        sizes[track] = []
        for index, name in enumerate(names[src_id][:segments]):
            cleaned = strip_sidx((dash_dir / name).read_bytes())
            if not cleaned:
                raise RuntimeError(f"Prazan {track} segment {name}")
            (out_dir / track / f"{index:05d}.m4s").write_bytes(cleaned)
            sizes[track].append(len(cleaned))

    video_timescales = {timescales[rep["id"]] for rep in ladder}
    if len(video_timescales) != 1:
        raise RuntimeError(f"Kvaliteti imaju različit video timescale: {sorted(video_timescales)}")

    def peak_bps(track):
        # DASH @bandwidth uz minBufferTime = trajanje segmenta: najveći segment / trajanje segmenta.
        return max(1000, -(-max(sizes[track]) * 8 // segment_seconds // 1000) * 1000)

    def avg_bps(track):
        return int(sum(sizes[track]) * 8 / (len(sizes[track]) * segment_seconds))

    representations = []
    for i, rep in enumerate(ladder):
        attrs = mpd_reps.get(str(i), {})
        representations.append({
            "id": rep["id"],
            "width": rep["width"],
            "height": rep["height"],
            "bandwidth": peak_bps(rep["id"]),
            "avg_bandwidth": avg_bps(rep["id"]),
            "codec": attrs.get("codecs", "avc1.4d4028"),
            "timescale": timescales[rep["id"]],
        })
    top = representations[0]
    audio_codec = mpd_reps.get(audio_src, {}).get("codecs", "mp4a.40.2")

    info = {
        "channel_id": channel_id,
        "segments": segments,
        "segment_seconds": segment_seconds,
        # Polja najvišeg kvaliteta (kompatibilnost sa alatima koji znaju samo za jedan kvalitet).
        "video_timescale": top["timescale"],
        "audio_timescale": timescales["audio"],
        "video_codec": top["codec"],
        "audio_codec": audio_codec,
        "audio_bandwidth": peak_bps("audio"),
        "width": top["width"],
        "height": top["height"],
        "fps": fps,
        "representations": representations,
    }
    if extra_info:
        info.update(extra_info)

    atomic_write_json(out_dir / "info.json", info)
    return info

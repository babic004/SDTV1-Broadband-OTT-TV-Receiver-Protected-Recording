#!/usr/bin/env python3
"""
Preuzima video putem yt-dlp, konvertuje ga u DASH-kompatibilan H.264/AAC MP4,
pakuje MPEG-DASH segmente i automatski registruje i osvežava kanal u head-end-u.

Primeri upotrebe:
  python3 scripts/yt_dl.py --url "https://www.youtube.com/watch?v=..." --name "Novi Kanal"
  python3 scripts/yt_dl.py --url "..." --no-encrypted --json

Svi kanali se prave u istoj ABR lestvici (adaptive streaming, Q-130): najviši kvalitet je MP4 profil
1920x1080 (kopira se bez ponovnog enkodiranja), a niži kvaliteti (v720, v540, v360) se enkodiraju iz njega.
Lestvica se menja ključem "abr_ladder" u headend/headend_config.json (isto kao prepare_media.py).
"""
import argparse
import fcntl
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unicodedata
import urllib.error
import urllib.request
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parent


def _maybe_reexec_in_venv() -> None:
    """Ako je skripta pozvana sistemskim Python-om, koristi projektni .venv (noviji yt-dlp)."""
    if os.environ.get("O03_NO_VENV_REEXEC") == "1":
        return
    if sys.prefix != sys.base_prefix:
        return
    candidates = [
        REPO_ROOT / ".venv" / "bin" / "python3",
        REPO_ROOT / "yt-downloader" / "venv" / "bin" / "python3",
    ]
    for candidate in candidates:
        if candidate.exists() and os.access(candidate, os.X_OK):
            os.execv(str(candidate), [str(candidate), *sys.argv])


_maybe_reexec_in_venv()

if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from media_utils import (
    atomic_copy_file,
    atomic_write_json,
    check_ffmpeg_tools,
    build_abr_dash_cmd,
    collect_dash_segments,
    load_abr_ladder,
    load_headend_config,
    probe_media,
)

FPS = 25
LADDER = load_abr_ladder(load_headend_config(REPO_ROOT)["config"])
TARGET_W, TARGET_H = LADDER[0]["width"], LADDER[0]["height"]   # vrh ABR lestvice = profil MP4 fajla
CHANNEL_ID_RE = re.compile(r"^[A-Za-z0-9_-]+$")
SERBIAN_MAP = str.maketrans({
    "č": "c", "ć": "c", "ž": "z", "š": "s", "đ": "dj",
    "Č": "C", "Ć": "C", "Ž": "Z", "Š": "S", "Đ": "Dj",
})


class YtDlError(Exception):
    """Kontrolisana greška sa izlaznim kodom."""

    def __init__(self, message: str, exit_code: int = 1, code: str = "ERROR"):
        super().__init__(message)
        self.message = message
        self.exit_code = exit_code
        self.code = code


class YtDlpLogger:
    """Prosleđuje yt-dlp logove isključivo na stderr da bi stdout ostao čist JSON."""

    def __init__(self, quiet: bool = False):
        self.quiet = quiet

    def debug(self, msg: str) -> None:
        if not self.quiet and msg.startswith("[debug] "):
            return
        if not self.quiet and msg.strip():
            sys.stderr.write(f"[yt-dlp] {msg}\n")

    def info(self, msg: str) -> None:
        if not self.quiet and msg.strip():
            sys.stderr.write(f"[yt-dlp] {msg}\n")

    def warning(self, msg: str) -> None:
        if not self.quiet and msg.strip():
            sys.stderr.write(f"[yt-dlp UPOZORENJE] {msg}\n")

    def error(self, msg: str) -> None:
        if msg.strip():
            sys.stderr.write(f"[yt-dlp GREŠKA] {msg}\n")


def log(msg: str, quiet: bool = False) -> None:
    if not quiet:
        sys.stderr.write(f"[yt-dl] {msg}\n")
        sys.stderr.flush()


def slugify_ascii(text: str, max_len: int = 48) -> str:
    """Pretvara proizvoljan tekst u bezbedan ASCII slug [a-z0-9_-] bez razmaka."""
    mapped = (text or "").translate(SERBIAN_MAP)
    ascii_text = unicodedata.normalize("NFKD", mapped).encode("ascii", "ignore").decode("ascii")
    slug = re.sub(r"[^A-Za-z0-9_-]+", "_", ascii_text).strip("_-").lower()
    slug = re.sub(r"_+", "_", slug)
    if max_len > 0 and len(slug) > max_len:
        slug = slug[:max_len].rstrip("_-")
    return slug


def build_safe_stem(name_or_title: str, video_id: str, fallback: str) -> str:
    slug = slugify_ascii(name_or_title, max_len=48)
    safe_id = re.sub(r"[^A-Za-z0-9_-]+", "_", video_id or "").strip("_-")
    if slug and safe_id:
        stem = f"{slug}_{safe_id}"
    else:
        stem = slug or safe_id or slugify_ascii(fallback, max_len=48) or "channel_video"
    return stem[:80].rstrip("_-") or "channel_video"


def format_channel_path(path: Path, repo_root: Path) -> str:
    try:
        return str(path.resolve().relative_to(repo_root.resolve()))
    except ValueError:
        return str(path.resolve())


def load_channels_doc(channels_file: Path) -> dict:
    if not channels_file.exists():
        return {"channels": []}
    with open(channels_file, encoding="utf-8") as f:
        doc = json.load(f)
    if not isinstance(doc, dict) or not isinstance(doc.get("channels"), list):
        raise YtDlError(f"Neispravan format fajla kanala: {channels_file}", exit_code=1, code="INVALID_CHANNELS_FILE")
    return doc


def next_channel_id(channels: list[dict], media_dir: Path) -> str:
    max_num = 0
    existing_ids = {str(c.get("channel_id", "")) for c in channels}
    if media_dir.exists():
        for entry in media_dir.iterdir():
            if entry.is_dir() and not entry.name.startswith("."):
                existing_ids.add(entry.name)
    for cid in existing_ids:
        m = re.fullmatch(r"ch(\d+)", cid)
        if m:
            max_num = max(max_num, int(m.group(1)))
    candidate_num = max_num + 1
    while f"ch{candidate_num}" in existing_ids:
        candidate_num += 1
    return f"ch{candidate_num}"


def next_channel_number(channels: list[dict]) -> int:
    max_num = 0
    for c in channels:
        try:
            max_num = max(max_num, int(c.get("number", 0)))
        except (TypeError, ValueError):
            pass
    return max_num + 1


def validate_target_slot(
    channels_doc: dict,
    media_dir: Path,
    channel_id: str | None,
    number: int | None,
    force: bool,
) -> tuple[str, int]:
    channels = channels_doc["channels"]
    if channel_id is not None:
        if not CHANNEL_ID_RE.fullmatch(channel_id):
            raise YtDlError(
                f"Neispravan --channel-id '{channel_id}': dozvoljeni su samo znakovi [A-Za-z0-9_-].",
                exit_code=2,
                code="INVALID_CHANNEL_ID",
            )
        exists_in_cfg = any(c.get("channel_id") == channel_id for c in channels)
        exists_on_disk = (media_dir / channel_id).exists()
        if (exists_in_cfg or exists_on_disk) and not force:
            raise YtDlError(
                f"Kanal '{channel_id}' već postoji (koristi --force za zamenu).",
                exit_code=2,
                code="CHANNEL_EXISTS",
            )
        resolved_id = channel_id
    else:
        resolved_id = next_channel_id(channels, media_dir)

    if number is not None:
        if number < 1:
            raise YtDlError("Broj kanala (--number) mora biti >= 1.", exit_code=2, code="INVALID_NUMBER")
        clash = next(
            (c for c in channels if c.get("number") == number and c.get("channel_id") != resolved_id),
            None,
        )
        if clash is not None:
            raise YtDlError(
                f"Broj kanala {number} je već dodeljen kanalu '{clash.get('channel_id')}'.",
                exit_code=2,
                code="NUMBER_IN_USE",
            )
        resolved_number = number
    else:
        existing_entry = next((c for c in channels if c.get("channel_id") == resolved_id), None)
        if existing_entry and isinstance(existing_entry.get("number"), int) and existing_entry["number"] >= 1:
            resolved_number = existing_entry["number"]
        else:
            resolved_number = next_channel_number(channels)

    return resolved_id, resolved_number


def download_source(yt_dlp_mod, url: str, max_height: int, tmp_dir: Path, quiet: bool) -> tuple[Path, dict]:
    """Preuzima video u izolovani privremeni folder i vraća putanju do fajla i metapodatke."""
    ydl_opts = {
        "format": (
            f"bestvideo[height<={max_height}][vcodec^=avc1]+bestaudio[acodec^=mp4a]/"
            f"bestvideo[height<={max_height}][vcodec^=avc1]+bestaudio/"
            f"bestvideo[height<={max_height}]+bestaudio/"
            f"best[height<={max_height}]/best"
        ),
        "merge_output_format": "mp4",
        "outtmpl": str(tmp_dir / "dl_%(id)s.%(ext)s"),
        "noplaylist": True,
        "noprogress": True,
        "quiet": True,
        "no_warnings": quiet,
        "logger": YtDlpLogger(quiet=quiet),
    }

    with yt_dlp_mod.YoutubeDL(ydl_opts) as ydl:
        info = ydl.extract_info(url, download=True)
        if not info or info.get("_type") == "playlist":
            raise YtDlError("Prosleđeni URL je plejlista ili nije validan video.", exit_code=1, code="INVALID_VIDEO")
        if info.get("is_live"):
            raise YtDlError("Live YouTube strimovi nisu podržani.", exit_code=1, code="LIVE_STREAM_UNSUPPORTED")

        candidates = []
        requested = info.get("requested_downloads") or []
        if requested and requested[0].get("filepath"):
            candidates.append(Path(requested[0]["filepath"]))
        prepared = Path(ydl.prepare_filename(info))
        candidates.extend([prepared.with_suffix(".mp4"), prepared])

        filepath = next((p for p in candidates if p.exists() and p.is_file() and p.stat().st_size > 0), None)
        if filepath is None:
            fallback_files = [
                p for p in tmp_dir.iterdir()
                if p.is_file() and p.name.startswith("dl_") and not p.name.endswith((".part", ".ytdl"))
                and p.stat().st_size > 0
            ]
            if fallback_files:
                filepath = fallback_files[0]

    if filepath is None:
        raise YtDlError("Preuzeti fajl nije pronađen nakon yt-dlp preuzimanja.", exit_code=1, code="DOWNLOAD_MISSING")
    return filepath, info


def transcode_dash_mp4(
    src_file: Path,
    dst_mp4: Path,
    probe: dict,
    width: int,
    height: int,
    segment_seconds: int,
    usable_seconds: int,
) -> None:
    """Enkodira video u DASH-kompatibilan H.264/AAC MP4 (fiksni GOP, yuv420p, faststart)."""
    gop = FPS * segment_seconds
    top_k = LADDER[0]["bitrate_k"]
    cmd = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(src_file)]
    if not probe["has_audio"]:
        cmd += ["-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo"]
    cmd += [
        "-t", str(usable_seconds),
        "-map", "0:v:0",
        "-map", "0:a:0" if probe["has_audio"] else "1:a:0",
        "-vf", f"scale={width}:{height}:force_original_aspect_ratio=decrease,"
               f"pad={width}:{height}:(ow-iw)/2:(oh-ih)/2,fps={FPS},setsar=1",
        "-c:v", "libx264", "-profile:v", "main", "-preset", "fast",
        # Isti režim kao ostatak ABR lestvice (ciljni bitrate), da bi najviši kvalitet uvek imao najveći bitrate.
        "-b:v", f"{top_k}k", "-maxrate", f"{int(top_k * 1.1)}k", "-bufsize", f"{top_k * 2}k",
        "-pix_fmt", "yuv420p",
        "-g", str(gop), "-keyint_min", str(gop), "-sc_threshold", "0",
        "-c:a", "aac", "-b:a", "128k", "-ar", "48000", "-ac", "2",
        "-movflags", "+faststart",
        str(dst_mp4),
    ]
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if proc.returncode != 0:
        detail = proc.stderr.strip() or f"ffmpeg exit {proc.returncode}"
        raise YtDlError(f"FFmpeg konverzija nije uspela: {detail}", exit_code=1, code="FFMPEG_ENCODE_FAILED")


def segment_mp4_to_dash(mp4_file: Path, dash_dir: Path, segment_seconds: int) -> None:
    """
    Pakuje DASH-kompatibilan MP4 u ABR lestvicu fMP4 segmenata: najviši kvalitet se kopira bez ponovnog
    enkodiranja, niži kvaliteti se enkodiraju iz njega (isti fiksni GOP → poravnati segmenti).
    """
    dash_dir.mkdir(parents=True, exist_ok=True)
    cmd = build_abr_dash_cmd(
        ["-i", str(mp4_file)], "0:v:0", "0:a:0", dash_dir, LADDER, FPS, segment_seconds,
        copy_top=True, preset="fast",
    )
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if proc.returncode != 0:
        detail = proc.stderr.strip() or f"ffmpeg exit {proc.returncode}"
        raise YtDlError(f"MPEG-DASH segmentacija nije uspela: {detail}", exit_code=1, code="FFMPEG_DASH_FAILED")


def validate_staging_dir(staging_dir: Path, mp4_name: str) -> dict:
    """Proverava integritet pripremljenog kanala pre atomičnog premeštanja."""
    info_path = staging_dir / "info.json"
    mp4_path = staging_dir / mp4_name
    for p in (info_path, mp4_path):
        if not p.exists() or p.stat().st_size == 0:
            raise YtDlError(f"Nedostaje ili je prazan obavezni fajl: {p.name}", exit_code=1, code="STAGING_INVALID")

    info = json.loads(info_path.read_text(encoding="utf-8"))
    segments = int(info.get("segments", 0))
    if segments <= 0:
        raise YtDlError("Kanal nema nijedan validan DASH segment.", exit_code=1, code="NO_SEGMENTS")
    tracks = [r["id"] for r in info.get("representations", [])] + ["audio"]
    for track in tracks:
        init = staging_dir / f"init-{track}.mp4"
        if not init.exists() or init.stat().st_size == 0:
            raise YtDlError(f"Nedostaje ili je prazan obavezni fajl: {init.name}", exit_code=1, code="STAGING_INVALID")

    for idx in (0, segments - 1):
        for track in tracks:
            seg = staging_dir / track / f"{idx:05d}.m4s"
            if not seg.exists() or seg.stat().st_size == 0:
                raise YtDlError(f"Nedostaje segment {track}/{idx:05d}.m4s", exit_code=1, code="MISSING_SEGMENT")
    return info


def promote_staging_and_register(
    staging_dir: Path,
    final_dir: Path,
    channels_file: Path,
    channel_entry: dict,
    force: bool,
    skip_register: bool,
    requested_explicit_id: bool,
    requested_explicit_number: bool,
) -> tuple[Path, dict]:
    """Atomično premešta pripremljeni kanal i upisuje ga u channels.json pod lock-om."""
    final_dir.parent.mkdir(parents=True, exist_ok=True)
    lock_digest = hashlib.sha256(str(channels_file.resolve()).encode("utf-8")).hexdigest()[:12]
    lock_path = Path(tempfile.gettempdir()) / f"o03_channels_{lock_digest}.lock"

    with open(lock_path, "w", encoding="utf-8") as lock_f:
        fcntl.flock(lock_f.fileno(), fcntl.LOCK_EX)

        if not skip_register:
            doc = load_channels_doc(channels_file)
            channels = doc["channels"]
            cid = channel_entry["channel_id"]
            if not requested_explicit_id and (any(c.get("channel_id") == cid for c in channels) or final_dir.exists()):
                raise YtDlError(
                    f"Kanal '{cid}' je u međuvremenu zauzet; pokušaj ponovo.",
                    exit_code=1,
                    code="CHANNEL_RACE",
                )
            if not force and final_dir.exists():
                raise YtDlError(
                    f"Odredišni direktorijum '{final_dir}' već postoji.",
                    exit_code=2,
                    code="CHANNEL_EXISTS",
                )
            if not requested_explicit_number:
                taken = {c.get("number") for c in channels if c.get("channel_id") != cid}
                if channel_entry["number"] in taken:
                    channel_entry["number"] = next_channel_number(channels)
            else:
                clash = next(
                    (c for c in channels if c.get("number") == channel_entry["number"] and c.get("channel_id") != cid),
                    None,
                )
                if clash is not None:
                    raise YtDlError(
                        f"Broj kanala {channel_entry['number']} je već zauzet.",
                        exit_code=2,
                        code="NUMBER_IN_USE",
                    )

        backup_dir = None
        if final_dir.exists():
            if not force:
                raise YtDlError(f"Direktorijum '{final_dir}' već postoji.", exit_code=2, code="CHANNEL_EXISTS")
            backup_dir = final_dir.parent / f".backup_{final_dir.name}_{os.getpid()}"
            shutil.rmtree(backup_dir, ignore_errors=True)
            os.replace(final_dir, backup_dir)

        try:
            os.replace(staging_dir, final_dir)
            if not skip_register:
                updated = [c for c in doc["channels"] if c.get("channel_id") != channel_entry["channel_id"]]
                updated.append(channel_entry)
                updated.sort(key=lambda c: (int(c.get("number", 0)), str(c.get("channel_id", ""))))
                doc["channels"] = updated
                atomic_write_json(channels_file, doc)
        except Exception:
            if final_dir.exists() and backup_dir is not None and backup_dir.exists():
                shutil.rmtree(final_dir, ignore_errors=True)
                os.replace(backup_dir, final_dir)
            elif final_dir.exists() and backup_dir is None:
                shutil.rmtree(final_dir, ignore_errors=True)
            raise
        else:
            if backup_dir is not None and backup_dir.exists():
                shutil.rmtree(backup_dir, ignore_errors=True)

    return final_dir, channel_entry


def post_json(url: str, payload: dict, timeout: float = 5.0) -> tuple[bool, int, dict | None]:
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(
        url,
        data=data,
        method="POST",
        headers={"Content-Type": "application/json"},
    )
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            raw = resp.read()
            return True, resp.status, json.loads(raw.decode("utf-8")) if raw else {}
    except urllib.error.HTTPError as exc:
        raw = exc.read()
        try:
            body = json.loads(raw.decode("utf-8")) if raw else None
        except Exception:
            body = None
        return False, exc.code, body
    except urllib.error.URLError:
        return False, 0, None


def reload_services(headend_url: str, middleware_url: str, quiet: bool) -> tuple[bool, bool]:
    ok_he, status_he, body_he = post_json(f"{headend_url}/admin/reload", {}, timeout=5.0)
    if status_he >= 500:
        msg = (body_he or {}).get("error", {}).get("message", f"HTTP {status_he}")
        raise YtDlError(f"Reload head-end-a nije uspeo: {msg}", exit_code=1, code="HEADEND_RELOAD_FAILED")
    if ok_he:
        log(f"Head-end osvežen ({headend_url}/admin/reload)", quiet=quiet)
    elif status_he == 0:
        log("Head-end trenutno nije pokrenut — kanal je upisan i biće aktivan pri pokretanju.", quiet=quiet)
    else:
        log(f"Head-end reload vratio status {status_he}", quiet=quiet)

    ok_mw, status_mw, _ = post_json(f"{middleware_url}/api/channels/refresh", {}, timeout=3.0)
    if ok_mw:
        log(f"Middleware lista kanala osvežena ({middleware_url})", quiet=quiet)
    elif status_mw == 401:
        log("Middleware radi (korisnik nije prijavljen; lista će se učitati pri prijavi).", quiet=quiet)
    return ok_he, ok_mw


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Skida YouTube video, konvertuje u DASH H.264/AAC i registruje novi kanal u head-end-u.",
    )
    parser.add_argument("positional_url", nargs="?", help="YouTube URL (alternativa za --url)")
    parser.add_argument("--url", dest="url", help="YouTube video URL")
    parser.add_argument("--name", help="Naziv kanala u head-end-u (podrazumevano iz naslova videa)")
    parser.add_argument("--channel-id", help="Eksplicitni ID kanala (npr. ch5; dozvoljeno [A-Za-z0-9_-])")
    parser.add_argument("--number", type=int, help="Broj kanala za izbor na daljinskom (>= 1)")
    parser.add_argument("--output-dir", help="Ciljni media direktorijum (podrazumevano iz headend_config.json / env)")
    parser.add_argument("--channels-file", help="Putanja do headend/channels.json")
    parser.add_argument("--headend-url", help="URL head-end servera (podrazumevano iz konfiguracije)")
    parser.add_argument("--max-duration", type=int, help="Maksimalno trajanje kanala u sekundama (opciono)")
    parser.add_argument("--no-encrypted", action="store_true", help="Označi kanal kao nekriptovan")
    parser.add_argument("--no-reload", action="store_true", help="Ne pozivaj reload pokrenutog head-end-a")
    parser.add_argument("--skip-register", action="store_true", help="Ne upisuj kanal u channels.json")
    parser.add_argument("--force", action="store_true", help="Dozvoli zamenu postojećeg kanala za zadati --channel-id")
    parser.add_argument("--json", action="store_true", help="Potisni informativne logove i vrati čist JSON")
    parser.add_argument("--quiet", "-q", action="store_true", help="Potisni informativne poruke na stderr")
    return parser.parse_args(argv)


def emit_json(payload: dict) -> None:
    sys.stdout.write(json.dumps(payload, indent=2, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def run(argv: list[str]) -> dict:
    args = parse_args(argv)
    quiet = bool(args.quiet or args.json)

    if args.url and args.positional_url and args.url != args.positional_url:
        raise YtDlError("Prosleđeni su i --url i različit pozicioni URL.", exit_code=2, code="CONFLICTING_URL")
    url = (args.url or args.positional_url or "").strip()

    if not url:
        if sys.stdin.isatty() and not args.json:
            url = input("Unesi YouTube URL: ").strip()
            if not url:
                raise YtDlError("Nisi uneo URL.", exit_code=2, code="MISSING_URL")
            if args.name is None:
                entered_name = input("Naziv kanala [iz naslova videa]: ").strip()
                if entered_name:
                    args.name = entered_name
        else:
            raise YtDlError("Nedostaje obavezni argument --url.", exit_code=2, code="MISSING_URL")

    target_w, target_h = TARGET_W, TARGET_H

    try:
        import yt_dlp  # noqa: PLC0415
    except ImportError as exc:
        raise YtDlError(
            "Biblioteka 'yt-dlp' nije instalirana. Pokreni: pip install -r requirements.txt "
            "(ili scripts/install_deps.sh).",
            exit_code=2,
            code="MISSING_YT_DLP",
        ) from exc

    try:
        check_ffmpeg_tools()
    except FileNotFoundError as exc:
        raise YtDlError(str(exc), exit_code=2, code="MISSING_FFMPEG") from exc

    cfg = load_headend_config(REPO_ROOT)
    media_dir = Path(args.output_dir).expanduser().resolve() if args.output_dir else cfg["media_dir"]
    channels_file = Path(args.channels_file).expanduser().resolve() if args.channels_file else cfg["channels_file"]
    headend_url = (args.headend_url or cfg["headend_url"]).rstrip("/")
    middleware_url = cfg["middleware_url"]
    segment_seconds = cfg["segment_seconds"]

    if args.max_duration is not None and args.max_duration < segment_seconds:
        raise YtDlError(
            f"--max-duration mora biti najmanje {segment_seconds} s.",
            exit_code=2,
            code="INVALID_MAX_DURATION",
        )

    channels_doc = load_channels_doc(channels_file) if not args.skip_register else {"channels": []}
    channel_id, channel_number = validate_target_slot(
        channels_doc,
        media_dir,
        args.channel_id,
        args.number,
        args.force,
    )

    tmp_dir = Path(tempfile.mkdtemp(prefix="o03_yt_"))
    staging_dir: Path | None = None
    try:
        log(f"Preuzimam video ({target_h}p max) u privremeni folder...", quiet=quiet)
        raw_file, yt_info = download_source(yt_dlp, url, target_h, tmp_dir, quiet=quiet)

        video_id = str(yt_info.get("id") or "")
        raw_title = str(yt_info.get("title") or channel_id)
        channel_name = (args.name or re.sub(r"\s+", " ", raw_title)).strip()[:60] or channel_id
        safe_stem = build_safe_stem(args.name or raw_title, video_id, channel_id)
        mp4_filename = f"{safe_stem}.mp4"

        src_probe = probe_media(raw_file)
        if not src_probe["has_video"]:
            raise YtDlError("Preuzeti fajl ne sadrži video strim.", exit_code=1, code="NO_VIDEO_STREAM")
        duration = src_probe["duration"]
        if args.max_duration:
            duration = min(duration, float(args.max_duration))
        usable_seconds = (int(duration) // segment_seconds) * segment_seconds
        if usable_seconds < segment_seconds:
            raise YtDlError(
                f"Video je prekratak ({src_probe['duration']:.1f} s); potrebno je najmanje {segment_seconds} s.",
                exit_code=1,
                code="VIDEO_TOO_SHORT",
            )

        log(
            f"Konvertujem u DASH profil ({target_w}x{target_h}, {FPS} fps, H.264/AAC, "
            f"GOP={FPS * segment_seconds}, trajanje={usable_seconds} s)...",
            quiet=quiet,
        )
        tmp_mp4 = tmp_dir / f"{safe_stem}_h264_tmp.mp4"
        transcode_dash_mp4(raw_file, tmp_mp4, src_probe, target_w, target_h, segment_seconds, usable_seconds)

        out_probe = probe_media(tmp_mp4)
        if out_probe["vcodec"] != "h264" or out_probe["acodec"] != "aac":
            raise YtDlError(
                f"Neočekivani kodeci nakon konverzije: {out_probe['vcodec']}/{out_probe['acodec']}",
                exit_code=1,
                code="INVALID_TRANSCODE",
            )

        log("Pakujem MPEG-DASH segmente (ABR: " + ", ".join(r["id"] for r in LADDER) + ")...", quiet=quiet)
        dash_raw_dir = tmp_dir / "dash_raw"
        segment_mp4_to_dash(tmp_mp4, dash_raw_dir, segment_seconds)

        media_dir.mkdir(parents=True, exist_ok=True)
        staging_dir = media_dir / f".staging_{channel_id}_{os.getpid()}"
        shutil.rmtree(staging_dir, ignore_errors=True)
        staging_dir.mkdir(parents=True, exist_ok=True)

        atomic_copy_file(tmp_mp4, staging_dir / mp4_filename)
        dash_info = collect_dash_segments(
            dash_raw_dir,
            staging_dir,
            channel_id=channel_id,
            segment_seconds=segment_seconds,
            ladder=LADDER,
            fps=FPS,
            extra_info={
                "source": url,
                "variant": f"youtube:{video_id}" if video_id else url,
                "mp4_file": mp4_filename,
                "title": raw_title,
            },
        )
        validate_staging_dir(staging_dir, mp4_filename)

        final_dir = media_dir / channel_id
        final_mp4 = final_dir / mp4_filename
        manifest_path = f"/live/{channel_id}/manifest.mpd"
        encrypted = not args.no_encrypted

        channel_entry = {
            "channel_id": channel_id,
            "number": channel_number,
            "name": channel_name,
            "type": "youtube",
            "encrypted": encrypted,
            "source": url,
            "mp4_file": format_channel_path(final_mp4, REPO_ROOT),
            "media_dir": format_channel_path(final_dir, REPO_ROOT),
            "manifest": manifest_path,
        }

        promote_staging_and_register(
            staging_dir=staging_dir,
            final_dir=final_dir,
            channels_file=channels_file,
            channel_entry=channel_entry,
            force=args.force,
            skip_register=args.skip_register,
            requested_explicit_id=args.channel_id is not None,
            requested_explicit_number=args.number is not None,
        )
        staging_dir = None

        headend_reloaded = False
        middleware_refreshed = False
        if not args.no_reload and not args.skip_register:
            headend_reloaded, middleware_refreshed = reload_services(headend_url, middleware_url, quiet=quiet)

        actual_duration = int(dash_info["segments"]) * int(dash_info["segment_seconds"])
        log(
            f"Kanal '{channel_id}' (#{channel_number} '{channel_name}') spreman: "
            f"{dash_info['segments']} segmenata ({actual_duration} s).",
            quiet=quiet,
        )

        return {
            "ok": True,
            "channel_id": channel_id,
            "number": channel_number,
            "name": channel_name,
            "url": url,
            "youtube_id": video_id,
            "file_path": str(final_mp4),
            "media_dir": str(final_dir),
            "manifest": manifest_path,
            "resolution": f"{target_w}x{target_h}",
            "width": target_w,
            "height": target_h,
            "fps": FPS,
            "duration": actual_duration,
            "segments": int(dash_info["segments"]),
            "segment_seconds": int(dash_info["segment_seconds"]),
            "representations": [
                {k: r[k] for k in ("id", "width", "height", "bandwidth")} for r in dash_info["representations"]
            ],
            "encrypted": encrypted,
            "registered": not args.skip_register,
            "headend_reloaded": headend_reloaded,
            "middleware_refreshed": middleware_refreshed,
        }
    except YtDlError:
        raise
    except subprocess.CalledProcessError as exc:
        detail = exc.stderr.strip() if isinstance(exc.stderr, str) and exc.stderr.strip() else str(exc)
        raise YtDlError(f"Greška pri ffmpeg/ffprobe obradi: {detail}", exit_code=1, code="FFMPEG_ERROR") from exc
    except Exception as exc:
        if type(exc).__name__ == "DownloadError":
            raise YtDlError(f"Greška pri skidanju videa: {exc}", exit_code=1, code="DOWNLOAD_ERROR") from exc
        raise YtDlError(f"Neočekivana greška: {exc}", exit_code=1, code="UNEXPECTED_ERROR") from exc
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)
        if staging_dir is not None:
            shutil.rmtree(staging_dir, ignore_errors=True)


def main(argv: list[str] | None = None) -> int:
    try:
        result = run(sys.argv[1:] if argv is None else argv)
        emit_json(result)
        return 0
    except YtDlError as exc:
        sys.stderr.write(f"[yt-dl GREŠKA] {exc.message}\n")
        emit_json({
            "ok": False,
            "error": exc.message,
            "code": exc.code,
            "exit_code": exc.exit_code,
        })
        return exc.exit_code
    except KeyboardInterrupt:
        sys.stderr.write("[yt-dl] Prekinuto od strane korisnika.\n")
        emit_json({
            "ok": False,
            "error": "Prekinuto od strane korisnika.",
            "code": "INTERRUPTED",
            "exit_code": 130,
        })
        return 130


if __name__ == "__main__":
    sys.exit(main())

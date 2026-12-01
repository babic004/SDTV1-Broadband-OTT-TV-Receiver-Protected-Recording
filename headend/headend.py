#!/usr/bin/env python3
"""
Simulirani head-end: OTT MW REST server + MPEG-DASH live server (specification/interfaces.md, Sek. 2–3).

Šta radi:
  * REST API (/api/v1/...): prijava (deterministički HMAC token), lista kanala, EPG (24 h), ključevi kanala.
  * Live mediji (/live/...): pripremljene VOD segmente (scripts/prepare_media.py) emituje kao "live" kanal
    u petlji — dinamički MPD, rastući broj segmenta n, izvorni segment = n mod N, 'tfdt' se pomera po petlji.
  * Šifrovanje u letu: XOR-128 nad svim bajtovima segmenta, ključ se menja na svakih 8 segmenata (16 s).
  * Admin (/admin/...): "pogrešan ključ" i simulacija prekida mreže.

Pokretanje:  python3 headend/headend.py            (port 8080, konfiguracija headend/headend_config.json)
Samo standardna biblioteka Python-a.
"""
import hashlib
import hmac
import json
import os
import re
import signal
import struct
import sys
import threading
import time
from datetime import datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))


def load_json(path_or_name):
    path = path_or_name if os.path.isabs(path_or_name) else os.path.join(HERE, path_or_name)
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def resolve_headend_path(value, default):
    raw = value or default
    return raw if os.path.isabs(raw) else os.path.join(HERE, raw)


CONFIG = load_json("headend_config.json")
SEGMENT_SECONDS = int(CONFIG.get("segment_seconds", 2))
CHANNELS_FILE = resolve_headend_path(CONFIG.get("channels_file"), "channels.json")
MEDIA_ROOT = resolve_headend_path(CONFIG.get("media_dir"), "media")


def compute_token(username, password):
    """token = hex(HMAC-SHA256(SERVER_SECRET, "username:password")) — interfaces.md Sek. 3."""
    message = f"{username}:{password}".encode()
    return hmac.new(CONFIG["server_secret"].encode(), message, hashlib.sha256).hexdigest()


# ====================================================================== MP4 pomoćne funkcije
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
        if size < header:
            return
        yield kind, offset, size, header
        offset += size


def shift_segment_time(segment, time_offset, sequence_number):
    """Vraća kopiju segmenta sa tfdt += time_offset i mfhd.sequence_number = sequence_number."""
    data = bytearray(segment)
    for kind, off, size, hdr in iter_boxes(data):
        if kind != b"moof":
            continue
        for k2, off2, size2, hdr2 in iter_boxes(data, off + hdr, off + size):
            if k2 == b"mfhd":
                struct.pack_into(">I", data, off2 + hdr2 + 4, sequence_number & 0xFFFFFFFF)
            elif k2 == b"traf":
                for k3, off3, size3, hdr3 in iter_boxes(data, off2 + hdr2, off2 + size2):
                    if k3 == b"tfdt":
                        version = data[off3 + hdr3]
                        pos = off3 + hdr3 + 4
                        if version == 1:
                            value = struct.unpack_from(">Q", data, pos)[0]
                            struct.pack_into(">Q", data, pos, value + time_offset)
                        else:
                            value = struct.unpack_from(">I", data, pos)[0]
                            struct.pack_into(">I", data, pos, (value + time_offset) & 0xFFFFFFFF)
    return bytes(data)


def xor128(data, key):
    """out[i] = in[i] XOR key[i mod 16] — brza varijanta preko velikih celih brojeva."""
    if not data:
        return data
    repeated = (key * (len(data) // 16 + 1))[:len(data)]
    value = int.from_bytes(data, "big") ^ int.from_bytes(repeated, "big")
    return value.to_bytes(len(data), "big")


# ====================================================================== stanje head-end-a
class Channel:
    def __init__(self, cfg):
        self.channel_id = cfg["channel_id"]
        self.number = cfg["number"]
        self.name = cfg["name"]
        self.encrypted = bool(cfg.get("encrypted", True))
        media_cfg = cfg.get("media_dir")
        if media_cfg:
            if os.path.isabs(media_cfg):
                self.media_dir = media_cfg
            elif os.path.exists(os.path.join(ROOT, media_cfg)):
                self.media_dir = os.path.join(ROOT, media_cfg)
            else:
                self.media_dir = os.path.join(HERE, media_cfg)
        else:
            self.media_dir = os.path.join(MEDIA_ROOT, self.channel_id)
        info_path = os.path.join(self.media_dir, "info.json")
        self.ready = os.path.exists(info_path)
        if self.ready:
            with open(info_path, encoding="utf-8") as f:
                self.info = json.load(f)
        else:
            self.info = {}
        self.segments = int(self.info.get("segments", 0))


class HeadEnd:
    def __init__(self):
        self.lock = threading.Lock()
        self.channels_mtime = self._channels_mtime()
        self.channels = self._load_channels_map()
        self.users = load_json("users.json")["users"]          # username -> token
        # Početak "live" emisije: zaokružen na granicu segmenta.
        now = int(time.time())
        self.availability_start = now - now % SEGMENT_SECONDS
        self.keys = {}                                          # (channel_id, key_id) -> 16 B
        self.corrupt_all = False
        self.corrupt_channels = set()
        self.outage = False

    def _channels_mtime(self):
        try:
            return os.stat(CHANNELS_FILE).st_mtime_ns
        except OSError:
            return 0

    def _load_channels_map(self):
        cfg = load_json(CHANNELS_FILE)["channels"]
        return {c["channel_id"]: Channel(c) for c in cfg}

    def reload_channels(self):
        """Bezbedno učitava channels.json bez prekidanja postojećih strimova i ključeva."""
        mtime = self._channels_mtime()
        new_channels = self._load_channels_map()
        with self.lock:
            self.channels = new_channels
            self.channels_mtime = mtime
        ready = [c.channel_id for c in sorted(new_channels.values(), key=lambda c: c.number) if c.ready]
        missing = [c.channel_id for c in sorted(new_channels.values(), key=lambda c: c.number) if not c.ready]
        return ready, missing

    def reload_if_changed(self):
        mtime = self._channels_mtime()
        with self.lock:
            unchanged = (mtime == self.channels_mtime)
        if unchanged:
            return
        try:
            self.reload_channels()
        except Exception as exc:
            print(f"[head-end] UPOZORENJE: automatski reload channels.json nije uspeo: {exc}", flush=True)

    def get_channel(self, channel_id):
        with self.lock:
            return self.channels.get(channel_id)

    def list_channels(self, ready_only=True):
        with self.lock:
            items = list(self.channels.values())
        if ready_only:
            items = [c for c in items if c.ready]
        return sorted(items, key=lambda c: c.number)

    # ---- vreme i ključevi
    def live_edge(self):
        """Poslednji segment koji je ceo dostupan."""
        return int((time.time() - self.availability_start) // SEGMENT_SECONDS) - 1

    def key_id_for_segment(self, n):
        return n // CONFIG["rotation_segments"] + 1

    def key_bytes(self, channel_id, key_id):
        with self.lock:
            key = self.keys.get((channel_id, key_id))
            if key is None:
                key = os.urandom(16)
                self.keys[(channel_id, key_id)] = key
            return key

    def current_key_id(self):
        """'Trenutni' ključ = ključ segmenata koje klijent upravo preuzima (live ivica - kašnjenje)."""
        return max(1, self.key_id_for_segment(max(0, self.live_edge() - CONFIG["client_delay_segments"])))

    def is_corrupted(self, channel_id):
        with self.lock:
            return self.corrupt_all or channel_id in self.corrupt_channels

    # ---- EPG (blokovi od 15 min, 24 h unapred)
    def epg(self):
        titles = CONFIG["epg_titles"]
        local_tz = datetime.now().astimezone().tzinfo
        now = datetime.now(local_tz)
        start = now.replace(minute=now.minute - now.minute % 15, second=0, microsecond=0)
        result = []
        for index, ch in enumerate(self.list_channels(ready_only=False)):
            events = []
            for block in range(24 * 4):
                begin = start + timedelta(minutes=15 * block)
                slot = int(begin.timestamp() // 900)
                title = titles[(slot + index * 3) % len(titles)]
                events.append({"title": f"{title}", "start": begin.isoformat(timespec="seconds"),
                               "end": (begin + timedelta(minutes=15)).isoformat(timespec="seconds")})
            result.append({"channel_id": ch.channel_id, "events": events})
        return {"generated_at": now.isoformat(timespec="seconds"), "channels": result}

    # ---- MPD
    def manifest(self, ch):
        info = ch.info
        ast = datetime.fromtimestamp(self.availability_start, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        published = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        vts, ats = info["video_timescale"], info["audio_timescale"]
        audio_rate = info.get("audio_sample_rate", 48000)
        audio_channels = info.get("audio_channels", 2)
        return f"""<?xml version="1.0" encoding="utf-8"?>
<MPD xmlns="urn:mpeg:dash:schema:mpd:2011" profiles="urn:mpeg:dash:profile:isoff-live:2011" type="dynamic"
     availabilityStartTime="{ast}" publishTime="{published}" minimumUpdatePeriod="PT30S" minBufferTime="PT2S"
     timeShiftBufferDepth="PT30S" suggestedPresentationDelay="PT6S">
  <Period id="0" start="PT0S">
    <AdaptationSet id="0" contentType="video" mimeType="video/mp4" segmentAlignment="true" startWithSAP="1">
      <SegmentTemplate timescale="{vts}" duration="{vts * SEGMENT_SECONDS}" startNumber="0"
                       initialization="init-video.mp4" media="video/$Number$.m4s"/>
      <Representation id="video" codecs="{info['video_codec']}" width="{info['width']}" height="{info['height']}"
                      frameRate="{info['fps']}" bandwidth="4500000"/>
    </AdaptationSet>
    <AdaptationSet id="1" contentType="audio" mimeType="audio/mp4" lang="und" segmentAlignment="true" startWithSAP="1">
      <SegmentTemplate timescale="{ats}" duration="{ats * SEGMENT_SECONDS}" startNumber="0"
                       initialization="init-audio.mp4" media="audio/$Number$.m4s"/>
      <Representation id="audio" codecs="{info['audio_codec']}" audioSamplingRate="{audio_rate}" bandwidth="128000">
        <AudioChannelConfiguration schemeIdUri="urn:mpeg:dash:23003:3:audio_channel_configuration:2011" value="{audio_channels}"/>
      </Representation>
    </AdaptationSet>
  </Period>
</MPD>
"""

    # ---- segment n kanala (live petlja + šifrovanje)
    def segment(self, ch, track, n):
        source_index = n % ch.segments
        loop = n // ch.segments
        path = os.path.join(ch.media_dir, track, f"{source_index:05d}.m4s")
        with open(path, "rb") as f:
            data = f.read()
        timescale = ch.info["video_timescale" if track == "video" else "audio_timescale"]
        offset = loop * ch.segments * SEGMENT_SECONDS * timescale
        data = shift_segment_time(data, offset, n + 1)
        if not ch.encrypted:
            return data, 0
        key_id = self.key_id_for_segment(n)
        return xor128(data, self.key_bytes(ch.channel_id, key_id)), key_id


STATE = None   # HeadEnd, kreira se u main()


# ====================================================================== HTTP
class Handler(BaseHTTPRequestHandler):
    server_version = "O03-HeadEnd/1.0"
    protocol_version = "HTTP/1.1"

    # ---- pomoćne
    def send_json(self, status, body):
        payload = json.dumps(body).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def send_error_json(self, status, code, message):
        self.send_json(status, {"error": {"code": code, "message": message}})

    def send_bytes(self, data, content_type, extra_headers=None):
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Access-Control-Allow-Origin", "*")
        for k, v in (extra_headers or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    def read_json(self):
        length = int(self.headers.get("Content-Length") or 0)
        raw = self.rfile.read(length) if length else b"{}"
        try:
            return json.loads(raw or b"{}")
        except json.JSONDecodeError:
            return {}

    def authorized(self):
        auth = self.headers.get("Authorization", "")
        token = auth[7:] if auth.startswith("Bearer ") else ""
        if token and token in STATE.users.values():
            return True
        self.send_error_json(401, "INVALID_TOKEN", "Neispravni login podaci")
        return False

    def log_message(self, fmt, *args):
        if CONFIG.get("log_requests"):
            sys.stderr.write("[head-end] " + (fmt % args) + "\n")

    # ---- rute
    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/admin/status":
            with STATE.lock:
                corrupt_all = STATE.corrupt_all
                corrupt_channels = sorted(STATE.corrupt_channels)
            return self.send_json(200, {"outage": STATE.outage, "corrupt_all": corrupt_all,
                                        "corrupt_channels": corrupt_channels,
                                        "channels": [c.channel_id for c in STATE.list_channels(ready_only=True)],
                                        "live_edge": STATE.live_edge(), "current_key_id": STATE.current_key_id()})
        if STATE.outage:
            return self.send_error_json(503, "OUTAGE", "Simulirani prekid mreže")

        if path == "/api/v1/services":
            if not self.authorized():
                return
            STATE.reload_if_changed()
            channels = [{"channel_id": c.channel_id, "number": c.number, "name": c.name,
                         "manifest": f"/live/{c.channel_id}/manifest.mpd", "encrypted": c.encrypted}
                        for c in STATE.list_channels(ready_only=True)]
            return self.send_json(200, {"channels": channels})

        if path == "/api/v1/epg":
            if not self.authorized():
                return
            STATE.reload_if_changed()
            return self.send_json(200, STATE.epg())

        m = re.fullmatch(r"/api/v1/channels/([\w-]+)/key", path)
        if m:
            if not self.authorized():
                return
            ch = STATE.get_channel(m.group(1))
            if not ch:
                STATE.reload_if_changed()
                ch = STATE.get_channel(m.group(1))
            if not ch:
                return self.send_error_json(404, "UNKNOWN_CHANNEL", "Nepoznat kanal")
            if not ch.encrypted:
                return self.send_error_json(409, "NOT_ENCRYPTED", "Kanal nije kriptovan")
            current = STATE.current_key_id()
            body = {"channel_id": ch.channel_id}
            for label, key_id in (("current", current), ("next", current + 1)):
                key = STATE.key_bytes(ch.channel_id, key_id)
                if STATE.is_corrupted(ch.channel_id):
                    key = bytes(b ^ 0xFF for b in key)          # demo: pogrešan ključ
                body[label] = {"key_id": key_id, "key_hex": key.hex()}
            return self.send_json(200, body)

        m = re.fullmatch(r"/live/([\w-]+)/(manifest\.mpd|init-(video|audio)\.mp4|(video|audio)/(\d+)\.m4s)", path)
        if m:
            ch = STATE.get_channel(m.group(1))
            if not ch or not ch.ready:
                STATE.reload_if_changed()
                ch = STATE.get_channel(m.group(1))
            if not ch or not ch.ready:
                return self.send_error_json(404, "UNKNOWN_CHANNEL", "Nepoznat kanal")
            if m.group(2) == "manifest.mpd":
                return self.send_bytes(STATE.manifest(ch).encode(), "application/dash+xml",
                                       {"Cache-Control": "no-cache", "X-Live-Edge": str(STATE.live_edge())})
            if m.group(3):
                with open(os.path.join(ch.media_dir, f"init-{m.group(3)}.mp4"), "rb") as f:
                    data = f.read()
                return self.send_bytes(data, "video/mp4" if m.group(3) == "video" else "audio/mp4")
            n = int(m.group(5))
            edge = STATE.live_edge()
            if n > edge or n < edge - CONFIG["window_segments"] or n < 0:
                return self.send_error_json(404, "SEGMENT_NOT_AVAILABLE", f"Segment {n} nije dostupan (ivica {edge})")
            data, key_id = STATE.segment(ch, m.group(4), n)
            return self.send_bytes(data, "video/iso.segment", {"X-Key-Id": str(key_id)})

        return self.send_error_json(404, "NOT_FOUND", "Nepoznata putanja")

    def do_POST(self):
        path = urlparse(self.path).path
        body = self.read_json()
        if path == "/admin/reload":
            try:
                ready, missing = STATE.reload_channels()
                print(f"[head-end] reload: aktivni={ready}, nepripremljeni={missing}", flush=True)
                return self.send_json(200, {"reloaded": True, "channels": ready, "missing": missing})
            except Exception as exc:
                return self.send_error_json(500, "RELOAD_FAILED", str(exc))
        if path == "/admin/corrupt-key":
            enabled = bool(body.get("enabled"))
            channel = body.get("channel_id")
            with STATE.lock:
                if channel:
                    (STATE.corrupt_channels.add if enabled else STATE.corrupt_channels.discard)(channel)
                else:
                    STATE.corrupt_all = enabled
                    if not enabled:
                        STATE.corrupt_channels.clear()
                corrupt_all = STATE.corrupt_all
                corrupt_channels = sorted(STATE.corrupt_channels)
            print(f"[head-end] corrupt-key: enabled={enabled} channel={channel or 'svi'}", flush=True)
            return self.send_json(200, {"corrupt_all": corrupt_all, "corrupt_channels": corrupt_channels})
        if path == "/admin/outage":
            STATE.outage = bool(body.get("enabled"))
            print(f"[head-end] outage: {STATE.outage}", flush=True)
            return self.send_json(200, {"outage": STATE.outage})
        if STATE.outage:
            return self.send_error_json(503, "OUTAGE", "Simulirani prekid mreže")

        if path == "/api/v1/auth/login":
            username, password = body.get("username", ""), body.get("password", "")
            token = compute_token(username, password)
            if STATE.users.get(username) == token:
                return self.send_json(200, {"token": token})
            return self.send_error_json(401, "INVALID_CREDENTIALS", "Pogrešni podaci, pokušajte ponovo")
        if path == "/api/v1/auth/logout":
            if self.authorized():
                return self.send_json(200, {})
            return
        return self.send_error_json(404, "NOT_FOUND", "Nepoznata putanja")


def _on_sighup(_signum, _frame):
    def _reload():
        if STATE is None:
            return
        try:
            ready, missing = STATE.reload_channels()
            print(f"[head-end] SIGHUP reload: aktivni={ready}, nepripremljeni={missing}", flush=True)
        except Exception as exc:
            print(f"[head-end] SIGHUP reload neuspešan: {exc}", flush=True)
    threading.Thread(target=_reload, daemon=True).start()


def main():
    global STATE
    STATE = HeadEnd()
    if hasattr(signal, "SIGHUP"):
        signal.signal(signal.SIGHUP, _on_sighup)
    all_channels = STATE.list_channels(ready_only=False)
    missing = [c.channel_id for c in all_channels if not c.ready]
    if missing:
        print(f"[head-end] UPOZORENJE: nisu pripremljeni kanali {missing} — pokrenuti scripts/prepare_media.py", flush=True)
    port = int(CONFIG.get("port", 8080))
    server = ThreadingHTTPServer((CONFIG.get("bind", "127.0.0.1"), port), Handler)
    server.daemon_threads = True
    print(f"[head-end] sluša na http://{CONFIG.get('bind', '127.0.0.1')}:{port} "
          f"(kanali: {', '.join(c.channel_id for c in all_channels if c.ready)})", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()

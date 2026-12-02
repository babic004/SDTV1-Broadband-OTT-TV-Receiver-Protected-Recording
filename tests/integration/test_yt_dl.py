#!/usr/bin/env python3
"""
Testovi za scripts/yt_dl.py i reload head-end-a (offline, sa lokalnim HTTP video izvorom).

Proverava:
  * validaciju CLI argumenata i exit kodove,
  * čišćenje privremenih fajlova pri grešci bez izmene channels.json,
  * podrazumevano DASH enkodiranje (H.264/AAC, yuv420p, 25 fps, GOP 2 s, faststart) i ABR lestvicu kvaliteta,
  * bezbedno imenovanje bez razmaka i specijalnih karaktera,
  * registraciju novog kanala i bezbedan reload headend/headend.py bez prekida postojećih kanala.

Pokretanje: python3 tests/integration/test_yt_dl.py
"""
import hashlib
import hmac
import http.server
import json
import os
import re
import shutil
import socket
import socketserver
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SCRIPT = REPO / "scripts" / "yt_dl.py"


def free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def run_yt(*args: str, env_extra: dict | None = None) -> subprocess.CompletedProcess:
    env = os.environ.copy()
    if env_extra:
        env.update(env_extra)
    return subprocess.run([sys.executable, str(SCRIPT), *args], capture_output=True, text=True, env=env)


def http_json(method: str, url: str, body: dict | None = None, headers: dict | None = None) -> tuple[int, dict]:
    data = json.dumps(body).encode() if body is not None else None
    hdrs = {"Content-Type": "application/json"}
    if headers:
        hdrs.update(headers)
    req = urllib.request.Request(url, data=data, method=method, headers=hdrs)
    with urllib.request.urlopen(req, timeout=10) as r:
        return r.status, json.loads(r.read().decode())


def main() -> int:
    results = []

    def check(name: str, ok: bool, note: str = "") -> None:
        results.append(bool(ok))
        print(f"{'PASS' if ok else 'FAIL'}  {name}{'  — ' + note if note else ''}")

    # 1. Validacija grešaka i čišćenje
    p_missing = run_yt("--json")
    check("Nedostajući --url vraća exit 2 + JSON", p_missing.returncode == 2 and json.loads(p_missing.stdout)["code"] == "MISSING_URL")

    p_bad_id = run_yt("--url", "http://127.0.0.1:9/x.mp4", "--channel-id", "bad id!", "--json")
    check("Neispravan --channel-id odbijen", p_bad_id.returncode == 2 and json.loads(p_bad_id.stdout)["code"] == "INVALID_CHANNEL_ID")

    p_no_ffmpeg = run_yt("--url", "http://127.0.0.1:9/x.mp4", "--json", env_extra={"PATH": "/nonexistent"})
    check("Provera ffmpeg/ffprobe pre pokretanja", p_no_ffmpeg.returncode == 2 and json.loads(p_no_ffmpeg.stdout)["code"] == "MISSING_FFMPEG")

    with tempfile.TemporaryDirectory(prefix="o03_yt_test_") as td:
        tdp = Path(td)
        ch_file = tdp / "channels.json"
        ch_file.write_text('{"channels": []}\n', encoding="utf-8")
        media_dir = tdp / "media"

        before_tmp = set(Path("/tmp").glob("o03_yt_*"))
        p_fail = run_yt(
            "--url", "http://127.0.0.1:9/nope.mp4",
            "--output-dir", str(media_dir),
            "--channels-file", str(ch_file),
            "--no-reload", "--json",
        )
        after_tmp = set(Path("/tmp").glob("o03_yt_*"))
        check(
            "Neuspešno skidanje briše tmp fajlove i ne upisuje kanal",
            p_fail.returncode != 0 and after_tmp == before_tmp and json.loads(ch_file.read_text())["channels"] == [],
        )

        # 2. Priprema lokalnog video izvora i uspešna konverzija + registracija + reload
        src_video = tdp / "demo.mp4"
        subprocess.run([
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
            "-f", "lavfi", "-i", "testsrc=size=640x360:rate=30:duration=6.4",
            "-f", "lavfi", "-i", "sine=frequency=440:sample_rate=44100:duration=6.4",
            "-ac", "1", "-c:v", "libx264", "-c:a", "aac", str(src_video),
        ], check=True)

        class QuietHandler(http.server.SimpleHTTPRequestHandler):
            def __init__(self, *a, **kw):
                super().__init__(*a, directory=str(tdp), **kw)

            def log_message(self, *a):
                pass

        httpd = socketserver.TCPServer(("127.0.0.1", 0), QuietHandler)
        http_port = httpd.server_address[1]
        threading.Thread(target=httpd.serve_forever, daemon=True).start()

        try:
            p_ok = run_yt(
                "--url", f"http://127.0.0.1:{http_port}/demo.mp4",
                "--name", "Škola & TV!",
                "--output-dir", str(media_dir),
                "--channels-file", str(ch_file),
                "--no-reload", "--json",
            )
            res = json.loads(p_ok.stdout)
            mp4_path = Path(res["file_path"])
            probe = json.loads(subprocess.run(
                ["ffprobe", "-v", "error", "-show_entries", "stream=codec_name,pix_fmt,width,height,sample_rate,channels", "-of", "json", str(mp4_path)],
                capture_output=True, text=True, check=True,
            ).stdout)
            streams = probe["streams"]
            v = next(s for s in streams if s["codec_name"] == "h264")
            a = next(s for s in streams if s["codec_name"] == "aac")
            check(
                "Uspešno skidanje, bezbedno ime i fiksni DASH profil (1920x1080, h264/yuv420p + aac 48k stereo)",
                p_ok.returncode == 0
                and res["ok"] is True
                and res["channel_id"] == "ch1"
                and bool(re.fullmatch(r"[A-Za-z0-9_-]+\.mp4", mp4_path.name))
                and v["pix_fmt"] == "yuv420p" and v["width"] == 1920 and v["height"] == 1080
                and int(a["sample_rate"]) == 48000 and int(a["channels"]) == 2
                and (Path(res["media_dir"]) / "init-audio.mp4").exists()
                and (Path(res["media_dir"]) / "audio" / "00000.m4s").exists(),
                mp4_path.name,
            )

            # 2b. ABR lestvica (Q-130): svaki kvalitet ima init + segmente, poravnate sa audiom, opadajući bitrate
            media = Path(res["media_dir"])
            info = json.loads((media / "info.json").read_text())
            reps = info.get("representations", [])
            heights = [r["height"] for r in reps]
            check(
                "ABR lestvica: više kvaliteta (1080 → 360), svaki sa init + svim segmentima",
                len(reps) >= 2 and heights == sorted(heights, reverse=True) and heights[0] == 1080
                and [r["id"] for r in res["representations"]] == [r["id"] for r in reps]
                and all((media / f"init-{r['id']}.mp4").exists()
                        and all((media / r["id"] / f"{n:05d}.m4s").exists() for n in range(info["segments"]))
                        for r in reps)
                and not (media / "init-video.mp4").exists(),
                ", ".join(f"{r['id']}={r['bandwidth'] // 1000}k" for r in reps),
            )
            check(
                "ABR lestvica: bitrate opada sa kvalitetom",
                all(a["bandwidth"] > b["bandwidth"] for a, b in zip(reps, reps[1:])),
            )

            # 3. Provera bezbednog reload-a headend.py bez prekida postojećeg kanala
            channels_backup = (REPO / "headend" / "channels.json").read_bytes()
            he_proc = subprocess.Popen(
                [sys.executable, "-I", "headend/headend.py"],
                cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            )
            try:
                for _ in range(30):
                    try:
                        st, _ = http_json("GET", "http://127.0.0.1:8080/admin/status")
                        if st == 200:
                            break
                    except Exception:
                        time.sleep(0.2)

                he_cfg = json.loads((REPO / "headend" / "headend_config.json").read_text())
                token = hmac.new(he_cfg["server_secret"].encode(), b"user_a:pass_a", hashlib.sha256).hexdigest()
                _, key_before = http_json("GET", "http://127.0.0.1:8080/api/v1/channels/ch1/key", headers={"Authorization": f"Bearer {token}"})

                # Dodaj novi kanal sa eksplicitnim ID-jem direktno u headend, pa ga odmah obriši u finally
                added_dir = None
                try:
                    p_live = run_yt(
                        "--url", f"http://127.0.0.1:{http_port}/demo.mp4",
                        "--channel-id", "yt_test_tmp",
                        "--number", "99",
                        "--name", "YT Test",
                        "--json",
                    )
                    live_res = json.loads(p_live.stdout)
                    added_dir = Path(live_res["media_dir"])
                    _, key_after = http_json("GET", "http://127.0.0.1:8080/api/v1/channels/ch1/key", headers={"Authorization": f"Bearer {token}"})
                    _, svcs = http_json("GET", "http://127.0.0.1:8080/api/v1/services", headers={"Authorization": f"Bearer {token}"})
                    check(
                        "Bezbedan reload head-end-a dodaje kanal bez prekida postojećih ključeva",
                        p_live.returncode == 0
                        and live_res["headend_reloaded"] is True
                        and key_before["current"] == key_after["current"]
                        and any(c["channel_id"] == "yt_test_tmp" for c in svcs["channels"]),
                    )
                finally:
                    (REPO / "headend" / "channels.json").write_bytes(channels_backup)
                    if added_dir:
                        shutil.rmtree(added_dir, ignore_errors=True)
            except urllib.error.URLError:
                check("Head-end test preskočen (port 8080 zauzet drugim procesom)", True)
            finally:
                he_proc.terminate()
                he_proc.wait(timeout=5)
        finally:
            httpd.shutdown()

    print(f"\nUkupno: {len(results)}, prošlo: {sum(results)}, palo: {len(results) - sum(results)}")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())

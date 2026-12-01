#!/usr/bin/env python3
"""
Integracioni test zakazanog snimanja (TC-45, TC-46): upozorenje 60 s pre početka (SSE SCHEDULE_REMINDER),
automatski prelazak na kanal i početak snimanja, automatsko zaustavljanje i čuvanje (REC_STATUS schedule_end).
Traje ~3–4 min (termini su minutne granularnosti).

Preduslov: pokrenuti head-end i middleware, prijavljen korisnik.  Pokretanje: python3 tests/integration/test_schedule.py
"""
import json
import sys
import threading
import time
import urllib.request
from datetime import datetime, timedelta

API = "http://127.0.0.1:8090"
events = []


def call(method, path, body=None):
    req = urllib.request.Request(API + path, data=json.dumps(body).encode() if body is not None else None,
                                 method=method, headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status, json.loads(r.read() or b"{}")
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read() or b"{}")


def listen():
    """Čita SSE tok /api/events i pamti (vreme, naziv, podaci)."""
    with urllib.request.urlopen(API + "/api/events", timeout=600) as stream:
        name = None
        for raw in stream:
            line = raw.decode().strip()
            if line.startswith("event:"):
                name = line[6:].strip()
            elif line.startswith("data:") and name:
                events.append((time.time(), name, json.loads(line[5:])))
                name = None


def main():
    threading.Thread(target=listen, daemon=True).start()
    _, session = call("GET", "/api/session")
    if not session.get("logged_in"):
        call("POST", "/api/auth/login", {"username": "user_a", "password": "pass_a"})
    call("POST", "/api/zap", {"request_id": 900, "channel_id": "ch1"})

    start = (datetime.now() + timedelta(minutes=2)).replace(second=0, microsecond=0)
    end = start + timedelta(minutes=1)
    status, item = call("POST", "/api/schedule", {"channel_id": "ch3", "start": start.strftime("%Y-%m-%dT%H:%M"),
                                                  "end": end.strftime("%Y-%m-%dT%H:%M"), "name": "zakazano_test"})
    print("zakazano:", status, item, "— čekam do", end.strftime("%H:%M"), "+ 15 s")
    while datetime.now() < end + timedelta(seconds=15):
        time.sleep(1)

    names = [(datetime.fromtimestamp(t).strftime("%H:%M:%S"), n, d) for t, n, d in events
             if n in ("SCHEDULE_REMINDER", "REC_STATUS", "ZAP_READY")]
    for row in names:
        print("  ", *row)
    reminder = [e for e in events if e[1] == "SCHEDULE_REMINDER"]
    started = [e for e in events if e[1] == "REC_STATUS" and e[2].get("state") == "recording"]
    stopped = [e for e in events if e[1] == "REC_STATUS" and e[2].get("state") == "stopped"
               and e[2].get("reason") == "schedule_end"]
    zapped = [e for e in events if e[1] == "ZAP_READY" and e[2].get("channel_id") == "ch3"]
    _, recs = call("GET", "/api/recordings")
    saved = [r for r in recs["recordings"] if r["name"] == "zakazano_test"]
    checks = [
        ("TC-45", "Upozorenje ~60 s pre početka", bool(reminder) and 50 <= start.timestamp() - reminder[0][0] <= 70),
        ("TC-46", "Automatski prelazak na zakazani kanal", bool(zapped)),
        ("TC-46", "Snimanje počinje u zakazano vreme", bool(started) and abs(started[0][0] - start.timestamp()) <= 5),
        ("TC-46", "Snimanje se zaustavlja na kraju termina", bool(stopped) and abs(stopped[0][0] - end.timestamp()) <= 5),
        ("TC-46", "Snimak je sačuvan pod zadatim nazivom", bool(saved) and saved[0]["duration_s"] >= 50),
    ]
    for tc, name, ok in checks:
        print(f"{'PASS' if ok else 'FAIL'}  {tc:6} {name}")
    sys.exit(0 if all(ok for *_, ok in checks) else 1)


if __name__ == "__main__":
    main()

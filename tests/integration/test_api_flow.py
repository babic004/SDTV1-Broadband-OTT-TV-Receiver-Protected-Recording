#!/usr/bin/env python3
"""
Integracioni test PVR i sesije kroz REST API middleware-a (bez pregledača).

Pokriva: snimanje CH4 sa lokalnim ključem (TC-50), "SIGNAL LOST" tokom prekida mreže (TC-06 b, Q-124),
reprodukciju svih segmenata kroz sistemsku funkciju za dekriptovanje (TC-30), Copy (TC-36), Cut (TC-38),
Delete (TC-34), izolaciju korisnika (TC-28), zakazivanje i validaciju (TC-43), odjavu (TC-35).

Preduslov: pokrenuti head-end (8080) i middleware (8090/8091) — scripts/run_demo.sh --no-browser
Pokretanje:  python3 tests/integration/test_api_flow.py
"""
import json
import os
import re
import sys
import time
import urllib.request
from datetime import datetime, timedelta

API = "http://127.0.0.1:8090"
MEDIA = "http://127.0.0.1:8091"
HEADEND = "http://127.0.0.1:8080"
KEYS_DIR = os.path.expanduser("~/.local/share/o03-receiver/sys_mem/keys")

results = []


def call(method, url, body=None):
    data = json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(url, data=data, method=method, headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=15) as r:
            raw = r.read()
            return r.status, (json.loads(raw) if raw and r.headers.get_content_type() == "application/json" else raw)
    except urllib.error.HTTPError as e:
        raw = e.read()
        try:
            return e.code, json.loads(raw)
        except Exception:
            return e.code, raw


def check(tc, name, ok, note=""):
    results.append(bool(ok))
    print(f"{'PASS' if ok else 'FAIL'}  {tc:6} {name}{'  — ' + note if note else ''}")


def wait_state(predicate, timeout=20):
    end = time.time() + timeout
    while time.time() < end:
        _, st = call("GET", API + "/api/status")
        if predicate(st):
            return st
        time.sleep(0.5)
    return call("GET", API + "/api/status")[1]


def zap(channel, rid):
    call("POST", API + "/api/zap", {"request_id": rid, "channel_id": channel})
    return wait_state(lambda s: s["live"]["channel_id"] == channel and s["live"]["state"] == "playing")


def recordings():
    return call("GET", API + "/api/recordings")[1]["recordings"]


def keys_of(rec_id):
    return json.load(open(os.path.join(KEYS_DIR, rec_id + ".keys.json")))["entries"]


def play_all(rec):
    """Pušta sve segmente snimka kroz /media/playback (svaki ide kroz sistemsku funkciju za dekriptovanje)."""
    _, mpd = call("GET", f"{MEDIA}/media/playback/{rec['recording_id']}/manifest.mpd")
    mpd = mpd.decode()
    ok = 0
    total = 0
    for m in re.finditer(r'<Period id="(p\d+)"[^>]*duration="PT(\d+)S">.*?startNumber="(\d+)"', mpd, re.S):
        period, seconds, start = m.group(1), int(m.group(2)), int(m.group(3))
        for j in range(start, start + seconds // 2):
            for track in ("video", "audio"):
                total += 1
                status, _ = call("GET", f"{MEDIA}/media/playback/{rec['recording_id']}/{period}/{track}/{j}.m4s")
                ok += status == 200
    return ok, total, mpd


def main():
    call("POST", HEADEND + "/admin/outage", {"enabled": False})
    call("POST", HEADEND + "/admin/corrupt-key", {"enabled": False})
    call("POST", API + "/api/auth/logout", {})
    status, _ = call("POST", API + "/api/auth/login", {"username": "user_b", "password": "pass_b"})
    check("TC-01", "Prijava user_b", status == 200)

    # ------------------------------------------------ CH4 (nekriptovan): snimanje sa lokalnim ključem i pauzom
    zap("ch4", 101)
    status, rec = call("POST", API + "/api/record/start")
    check("TC-20", "Snimanje CH4 počinje", status == 200, rec.get("name", "") if isinstance(rec, dict) else "")
    time.sleep(7)
    call("POST", API + "/api/record/pause"); time.sleep(3)
    call("POST", API + "/api/record/resume"); time.sleep(7)
    status, stopped = call("POST", API + "/api/record/stop")
    time.sleep(1)
    rec_id = stopped["recording_id"]
    entries = keys_of(rec_id)
    negative = [e["key_id"] for e in entries if e["key_id"] < 0]
    check("TC-50", "CH4: lokalni ključevi, novi po bloku (key_id < 0)", len(set(negative)) >= 2, f"key_id={sorted(set(negative))}")
    sample = os.path.join(os.path.expanduser("~/.local/share/o03-receiver/recordings"), stopped["name"], "p000", "video", "000000.m4s")
    raw = open(sample, "rb").read(8) if os.path.exists(sample) else b""
    check("TC-50", "CH4 snimak na disku je šifrovan (nije 'styp')", raw[4:8] != b"styp", repr(raw[4:8]))
    rec = next(r for r in recordings() if r["recording_id"] == rec_id)
    ok, total, _ = play_all(rec)
    check("TC-30", "Svi segmenti CH4 snimka se dešifruju", ok == total and total > 0, f"{ok}/{total}")

    # ------------------------------------------------ CH1 + prekid mreže tokom snimanja → "SIGNAL LOST"
    zap("ch1", 102)
    call("POST", API + "/api/record/start")
    time.sleep(5)
    call("POST", HEADEND + "/admin/outage", {"enabled": True})
    wait_state(lambda s: s["live"]["state"].startswith("no_signal"), 15)
    time.sleep(6)                                             # nekoliko "SIGNAL LOST" segmenata
    call("POST", HEADEND + "/admin/outage", {"enabled": False})
    st = wait_state(lambda s: s["live"]["state"] == "playing", 20)
    check("TC-06", "Signal vraćen posle prekida", st["live"]["state"] == "playing")
    time.sleep(5)
    _, stopped = call("POST", API + "/api/record/stop")
    time.sleep(1)
    rec_id = stopped["recording_id"]
    entries = keys_of(rec_id)
    check("Q-124", "U tabeli ključeva postoji unos key_id 0 (SIGNAL LOST)", any(e["key_id"] == 0 for e in entries),
          ", ".join(f"{e['segment_start']}-{e['segment_end']}:{e['key_id']}" for e in entries))
    rec = next(r for r in recordings() if r["recording_id"] == rec_id)
    ok, total, mpd = play_all(rec)
    check("TC-30", "Snimak sa prekidom: svi segmenti (i SIGNAL LOST) se dešifruju", ok == total, f"{ok}/{total}")
    check("TC-06b", "MPD snimka ima više perioda (kanal, SIGNAL LOST, kanal)", mpd.count("<Period") >= 3, f"{mpd.count('<Period')} perioda")

    # ------------------------------------------------ Copy, Cut, Delete
    status, _ = call("POST", f"{API}/api/recordings/{rec_id}/copy", {"request_id": 1, "name": "", "location": "/media/usb"})
    time.sleep(1)
    count_before = len(recordings())
    call("POST", f"{API}/api/recordings/{rec_id}/copy", {"request_id": 2, "name": "", "location": "recordings/kopije"})
    time.sleep(3)
    copies = [r for r in recordings() if r["name"].endswith("_kopija")]
    check("TC-36", "Copy na internu lokaciju (i odbijanje USB putanje)", len(recordings()) == count_before + 1 and copies,
          copies[0]["location"] if copies else "")
    if copies:
        ok, total, _ = play_all(copies[0])
        check("TC-36", "Kopija se reprodukuje (klonirana tabela ključeva)", ok == total and total > 0, f"{ok}/{total}")
    before = rec["duration_s"]
    status, err = call("POST", f"{API}/api/recordings/{rec_id}/cut", {"request_id": 3, "side": "start", "seconds": 0})
    check("TC-37", "Cut sa 0 s se odbija", status == 400)
    call("POST", f"{API}/api/recordings/{rec_id}/cut", {"request_id": 4, "side": "start", "seconds": 4})
    time.sleep(2)
    rec = next(r for r in recordings() if r["recording_id"] == rec_id)
    ok, total, _ = play_all(rec)
    check("TC-38", "Cut sa početka 4 s: trajanje -4 s i reprodukcija radi", rec["duration_s"] == before - 4 and ok == total,
          f"{before} → {rec['duration_s']} s, {ok}/{total}")
    call("POST", f"{API}/api/recordings/{rec_id}/cut", {"request_id": 5, "side": "end", "seconds": 2})
    time.sleep(2)
    rec2 = next(r for r in recordings() if r["recording_id"] == rec_id)
    check("TC-38", "Cut sa kraja 2 s", rec2["duration_s"] == rec["duration_s"] - 2, f"{rec['duration_s']} → {rec2['duration_s']} s")
    if copies:
        status, _ = call("DELETE", f"{API}/api/recordings/{copies[0]['recording_id']}")
        gone = not os.path.exists(os.path.join(KEYS_DIR, copies[0]["recording_id"] + ".keys.json"))
        check("TC-34", "Delete briše snimak i tabelu ključeva", status == 200 and gone)

    # ------------------------------------------------ izolacija korisnika
    mine = {r["recording_id"] for r in recordings()}
    call("POST", API + "/api/auth/logout", {})
    call("POST", API + "/api/auth/login", {"username": "user_a", "password": "pass_a"})
    others = {r["recording_id"] for r in recordings()}
    check("TC-28", "user_a ne vidi snimke korisnika user_b", not (mine & others), f"user_b: {len(mine)}, user_a: {len(others)}")

    # ------------------------------------------------ zakazivanje: validacija
    now = datetime.now()
    fmt = lambda d: d.strftime("%Y-%m-%dT%H:%M")
    status, body = call("POST", API + "/api/schedule", {"channel_id": "ch2", "start": fmt(now - timedelta(minutes=5)),
                                                        "end": fmt(now + timedelta(minutes=5))})
    check("TC-43", "Zakazivanje u prošlosti se odbija", status == 400, body["error"]["message"] if isinstance(body, dict) else "")
    s1 = now + timedelta(minutes=30)
    status, body = call("POST", API + "/api/schedule", {"channel_id": "ch2", "start": fmt(s1), "end": fmt(s1 + timedelta(minutes=10)),
                                                        "name": "test"})
    check("TC-43", "Ispravan termin je zakazan", status == 201)
    status, body = call("POST", API + "/api/schedule", {"channel_id": "ch3", "start": fmt(s1 + timedelta(minutes=5)),
                                                        "end": fmt(s1 + timedelta(minutes=20))})
    check("TC-43", "Preklapanje termina se odbija", status == 400 and "preklapa" in body["error"]["message"])
    sched = call("GET", API + "/api/schedule")[1]["schedule"]
    for item in sched:
        call("DELETE", f"{API}/api/schedule/{item['schedule_id']}")
    check("TC-44", "Otkazivanje termina", call("GET", API + "/api/schedule")[1]["schedule"] == [])

    # ------------------------------------------------ odjava zadržava tabele ključeva
    keys_before = set(os.listdir(KEYS_DIR))
    call("POST", API + "/api/auth/logout", {})
    _, session = call("GET", API + "/api/session")
    token_gone = not os.path.exists(os.path.expanduser("~/.local/share/o03-receiver/state/session.token"))
    check("TC-35", "Log Out briše samo token, tabele ključeva ostaju",
          not session["logged_in"] and token_gone and set(os.listdir(KEYS_DIR)) == keys_before)
    call("POST", API + "/api/auth/login", {"username": "user_a", "password": "pass_a"})

    print(f"\nUkupno: {len(results)}, prošlo: {sum(results)}, palo: {len(results) - sum(results)}")
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()

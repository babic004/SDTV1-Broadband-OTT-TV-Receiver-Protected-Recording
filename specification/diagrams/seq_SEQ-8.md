# SEQ-8 — Adaptive streaming (ABR): pad, oporavak kvaliteta i ručna granica

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI (LiveScreen + Player abr=off)
  participant M as UI Model
  participant API as MW API (:8090 / :8091)
  participant RX as MW LiveReceiver + AbrController
  participant PVR as MW PvrControl
  participant HE as Head-end (LinkShaper)

  RX->>HE: GET /live/ch/v1080/n.m4s
  HE-->>RX: 200 segment (EWMA merenje bajtovi/vreme)
  Note over HE: Mreža slabi (demo POST /admin/bandwidth)
  RX->>HE: GET /live/ch/v1080/n+1.m4s (timeout 2,5 s)
  HE--xRX: istek 2,5 s (delimično preuzeti bajtovi = uzorak)
  Note over RX: AbrController::choose() → hitan pad na v360
  RX-)API: EventBus QUALITY_CHANGED {height 360, auto true, reason "network"}
  API-)M: SSE QUALITY_CHANGED
  M-->>UI: Player.setVideoHeight(360) → selectVariantTrack(false)
  Note over UI: Banner "360p · Auto" + donje obaveštenje 3000 ms
  RX->>HE: GET /live/ch/v360/n+1.m4s
  HE-->>RX: 200 segment v360
  UI->>API: GET :8091 /media/live/ch/v1080/n+1.m4s (preostali zahtev)
  API-->>UI: 404 → plejer odmah preuzima v360/n+1.m4s (200)
  opt Snimanje u toku
    RX-)PVR: onLiveSegment(v360)
    Note over PVR: Otvara nov Period p00x (init-video 360p, rep/w/h/bitrate)
  end
  Note over HE: Mreža se oporavlja
  loop 3 uzastopna brza segmenta (procena ≥ 1,3× sledećeg nivoa)
    RX->>HE: GET /live/ch/v360/k.m4s
    HE-->>RX: 200 brz segment
  end
  RX-)API: SSE QUALITY_CHANGED {v540, reason "recovered"} (bez obaveštenja)
  K->>UI: Settings → Video → Kvalitet slike → 720p
  UI->>API: PUT /api/settings {"video":{"quality":"720"}}
  API->>RX: Receiver::applyQualitySetting → AbrController::setCapHeight(720)
  RX-)API: SSE QUALITY_CHANGED {label, reason "manual"} (uklj. Auto/ručno na istom nivou)
```

# SEQ-2 — Promena kanala: debounce, otkazivanje, ključ i pokretanje Live-a

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant LIVE as UI LiveScreen
  participant M as UI Model
  participant PL as UI Player (Shaka abr=off)
  participant API as MW WebControlApi
  participant REC as MW Receiver
  participant RX as MW LiveReceiver + ABR
  participant OC as MW OttClient
  participant CRY as PAL SystemCryptoPal
  participant LMS as MW LocalMediaStream
  participant HE as Head-end

  K->>LIVE: ↑ (kanal 2)
  LIVE->>LIVE: prikaži channelOsd, start 500 ms tajmer
  K->>LIVE: ↑ (kanal 3) pre isteka 500 ms
  LIVE->>LIVE: ažuriraj channelOsd, resetuj tajmer 500 ms
  Note over LIVE: istekao debounce 500 ms
  LIVE->>M: zap(ch3, request_id=3)
  M->>API: POST /api/zap {request_id=3, channel_id=ch3}
  API->>REC: zap(3, ch3)
  REC->>RX: zap(ch3, 3) (stara Session.running=false, brišu se stari ključevi)
  REC->>REC: Setup::updateSettings(last_channel=ch3)
  API-->>M: 202 {request_id=3, channel_id=ch3}

  RX->>OC: fetch(/live/ch3/manifest.mpd + init-{rep}.mp4 + init-audio.mp4)
  HE-->>RX: multi-rep MPD (v1080–v360) + init segmenti
  alt encrypted == true (CH1–CH3)
    RX->>OC: channelKeys(ch3)
    OC->>HE: GET /api/v1/channels/ch3/key (Bearer)
    HE-->>OC: 200 {current, next}
  else encrypted == false (CH4)
    Note over RX: bez poziva za ključ (key_id = 0)
  end

  loop od liveEdge - 3 (segmenti po 2 s, izabrani {rep})
    RX->>OC: GET /live/ch3/{rep}/n.m4s i audio/n.m4s
    HE-->>RX: enkriptovan segment + X-Key-Id
    RX->>CRY: decryptLive(segment, key)
    CRY-->>RX: plain fMP4 (moof/mdat OK)
    RX->>RX: upis u RAM keš ((n, rep), limit 40) + segmentReady.notify_all()
  end

  RX-)API: EventBus ZAP_READY {request_id=3, manifest, quality}
  API-)M: SSE ZAP_READY
  M->>M: request_id == lastZapRequest (zastareli se odbacuju)
  M->>PL: load(http://127.0.0.1:8091/media/live/ch3/manifest.mpd, quality)
  PL->>LMS: GET manifest.mpd · init-{rep}.mp4 · {rep}/n.m4s · audio/n.m4s
  LMS->>RX: manifest() / initSegment() / mediaSegment() (čeka do 1,5 s ili edge-25)
  LMS-->>PL: 200 dešifrovani fMP4
  PL-->>K: slika i zvuk
  LIVE->>API: GET /api/epg?channel_id=ch3 (samo keš)
  API-->>LIVE: 200 {available, now, next}
  LIVE-->>K: Info Banner (kanal, kvalitet, EPG, 5 s auto-hide)
```

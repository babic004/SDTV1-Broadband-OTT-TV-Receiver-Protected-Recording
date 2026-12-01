# SEQ-2 — Promena kanala: debounce, otkazivanje, ključ i pokretanje Live-a

UI odmah ažurira OSD, a `POST /api/zap` šalje tek posle 500 ms tišine. `request_id` otkazuje starije zahteve. Ključ se uvek ponovo traži (nema keširanja između kanala). `Stream RX` je *Producer*, dekripcija je *Consumer*; Shaka Player dobija samo lokalni MPD.  
Sledljivost: `UC-02`; `REQ-03`, `REQ-08`, `REQ-09`, `REQ-13`; `TR-SW-05`–`TR-SW-08`, `TR-SW-25`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI ZapperPresenter
  participant M as UI Model
  participant SH as Shaka Player MSE
  participant API as MW I_WebControlAPI
  participant SC as MW Service Control
  participant PRM as MW Player and Route Mgr
  participant OC as MW I_OttMiddlewareClient
  participant RX as MW Stream RX
  participant CRY as PAL I_SystemCryptoPAL
  participant LMS as MW I_LocalMediaStream
  participant HE as Head-end

  K->>P: ↑ (kanal 2)
  P->>P: OSD broj i naziv, start tajmer 500 ms
  K->>P: ↑ (kanal 3) pre isteka 500 ms
  P->>P: OSD ažuriran, tajmer ponovo 500 ms
  Note over P: istekao debounce 500 ms
  P->>M: zap(ch3)
  M->>M: request_id = 3
  M->>API: POST /api/zap {request_id 3, channel_id ch3}
  API->>SC: changeChannel(ch3, 3)
  SC->>SC: otkaži zahteve sa request_id manjim od 3
  API-->>M: 202 {request_id 3}
  SC->>PRM: startLive(ch3)
  PRM->>RX: stop()
  PRM->>CRY: clearLiveKeys()
  alt kriptovan kanal (CH1–CH3)
    PRM->>OC: getChannelKey(ch3)
    OC->>HE: GET /api/v1/channels/ch3/key
    HE-->>OC: {current, next}
    OC-->>PRM: ključevi (hex)
    PRM->>CRY: setLiveKeys(current, next)
  else CH4 nekriptovan
    PRM->>PRM: pass-through, bez ključa
  end
  PRM->>RX: start(/live/ch3/manifest.mpd)
  RX->>HE: GET manifest.mpd
  HE-->>RX: dinamički MPD
  RX->>LMS: publishMpd(ch3, BaseURL = 127.0.0.1:8091)
  loop svaki segment (2 s, 3 unapred)
    RX->>HE: GET /live/ch3/video/n.m4s i audio/n.m4s
    HE-->>RX: segment + X-Key-Id
    RX->>CRY: decryptLive(segment, key_id)
    CRY-->>RX: dešifrovan fMP4, moof/mdat OK
    RX->>LMS: put(ch3, n, segment)
  end
  PRM-)API: event ZAP_READY {request_id 3, manifest}
  API-)M: SSE ZAP_READY
  M->>M: request_id 3 je najnoviji
  M->>SH: load(http://127.0.0.1:8091/media/live/ch3/manifest.mpd)
  SH->>LMS: GET manifest i segmenti
  LMS-->>SH: dešifrovani segmenti
  SH-->>K: slika i zvuk
  M->>API: GET /api/epg?channel_id=ch3
  API-->>M: {now, next}
  M-->>P: Info Banner 5 s
```

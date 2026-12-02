# SEQ-7 — Dodavanje kanala tokom rada (proširenje)

Operater dodaje kanal alatom `yt_dl.py`; head-end ga učitava bez prekida postojećih kanala i ključeva, a prijemnik dobija novu listu kanala bez ponovnog pokretanja (SSE `CHANNELS_UPDATED`). Ako obaveštenje ne stigne, kanal se pojavljuje pri sledećem `GET /api/channels`.
Sledljivost: `UC-09`; `REQ-48`; `TR-SW-24`, `TR-SW-29`; `TC-51`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
sequenceDiagram
  autonumber
  actor O as Operater head-end-a
  participant YT as Alat yt_dl.py
  participant HE as Head-end OTT MW i DASH
  participant API as MW I_WebControlAPI
  participant SVC as MW Service Control i EPG Control
  participant M as UI Model
  participant P as UI Presenter

  O->>YT: yt_dl.py --url IZVOR --name NAZIV
  YT->>YT: yt-dlp preuzimanje (najviše 1080p)
  YT->>YT: FFmpeg 1920x1080, 25 fps, GOP 2 s, AAC 48 kHz, DASH segmenti 2 s (staging)
  YT->>HE: atomično: media/channel_id + unos u channels.json
  YT->>HE: POST /admin/reload
  HE-->>YT: 200 {channels, missing} — postojeći kanali i ključevi rade dalje
  YT->>API: POST /api/channels/refresh
  API->>SVC: refreshChannels()
  SVC->>HE: GET /api/v1/services (token)
  HE-->>SVC: lista sa novim kanalom
  SVC->>HE: GET /api/v1/epg
  SVC-)API: CHANNELS_UPDATED
  API-)M: SSE CHANNELS_UPDATED {channels, from_cache}
  M-->>P: zameni listu, zadrži tekući kanal, osveži otvorenu listu kanala
  API-->>YT: 200 {channels}
  opt prijemnik nije pokrenut ili niko nije prijavljen (401)
    Note over YT,API: kanal ostaje na head-end-u, a prijemnik ga dobija pri sledećem GET /api/channels
  end
  Note over HE,P: zap na novi kanal i snimanje dalje idu kao SEQ-2 i SEQ-4
```

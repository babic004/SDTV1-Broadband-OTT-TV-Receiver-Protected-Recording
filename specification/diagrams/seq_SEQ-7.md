# SEQ-7 — Osvežavanje liste kanala tokom rada (yt_dl.py + CHANNELS_UPDATED)

```mermaid
sequenceDiagram
  autonumber
  actor O as Operater head-end-a
  participant YT as Alat yt_dl.py
  participant HE as Head-end (headend.py)
  participant API as MW WebControlApi
  participant REC as MW Receiver
  participant MODS as ServiceControl / EpgControl / Setup
  participant M as UI Model
  participant UI as UI App / Screens

  O->>YT: yt_dl.py --url IZVOR --name NAZIV
  YT->>YT: yt-dlp + FFmpeg ABR lestvica v1080–v360 (GOP 2 s) + AAC 48 kHz
  YT->>HE: atomično upiši headend/media/chN + channels.json
  YT->>HE: POST /admin/reload
  HE-->>YT: 200 {reloaded=true, channels, missing} (postojeći ključevi nepromenjeni)
  YT->>API: POST /api/channels/refresh
  API->>REC: refreshChannels()
  REC->>HE: GET /api/v1/services (Bearer token)
  HE-->>REC: 200 {channels (sa novim kanalom)}
  REC->>MODS: setChannels() + saveChannelCache() + epg_.refreshNow()
  REC-)API: EventBus CHANNELS_UPDATED {channels, from_cache=false}
  API-)M: SSE CHANNELS_UPDATED
  M-->>UI: ažuriraj state.channels, zadrži aktivni kanal i snimanje
  API-->>YT: 200 {channels, from_cache}
  opt prijemnik ugašen ili niko nije prijavljen (401)
    Note over YT,API: kanal ostaje na head-end-u i pojavljuje se pri sledećem GET /api/channels
  end
  Note over HE,UI: zap na novi kanal i snimanje nastavljaju kao SEQ-2 i SEQ-4
```

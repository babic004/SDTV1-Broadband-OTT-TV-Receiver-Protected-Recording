# DF-5 — Komande i metapodaci (C&C / Metadata)

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 34, "padding": 10, "wrappingWidth": 220, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph APP["APLIKACIJA — Chromium (web/js/)"]
    KB["<b>Tastatura</b><br/>USB HID → KeyboardEvent"]
    RTR["<b>Router + Screens</b><br/>normalizeKey() · ESC korak nazad<br/>500 ms zap · 2 s unos/vol"]
    MOD["<b>Model (model.js)</b><br/>fetch REST · EventSource<br/>dodeljuje request_id"]
    OSD["<b>View / OSD</b><br/>DOM · --font-scale · CSS filter<br/>● REC / ⏸ PAUZA · 3 s ABR notice"]
  end

  subgraph MW["MIDDLEWARE — o03_receiver (C++17)"]
    API["<b>WebControlApi (:8090)</b><br/>REST /api/* · SSE /api/events<br/>200/201 ili 202 + request_id"]
    REC["<b>Receiver</b><br/>session · login · logout · quality<br/>channels · zap · record · schedule"]
    MODS["<b>ServiceControl · Setup · AbrCtrl</b><br/><b>EpgControl · Reminder · PvrControl</b><br/>poslovna logika i stanja"]
    OTTC["<b>OttClient + HttpClient</b><br/>libcurl · Bearer · 5 s / 2,5 s ABR"]
    BUS["<b>EventBus</b><br/>11 SSE tipova događaja"]
  end

  subgraph MEM["SHARED MEMORY — Disk (data_root/state/)"]
    TOK[("<b>session.token</b><br/>chmod 0600")]
    SET[("<b>settings.json</b><br/>last_channel · volume · video.quality<br/>audio · default_location")]
    CHC[("<b>channels_cache.json</b><br/>TTL 30 min")]
    SCH[("<b>schedule.json</b><br/>zakazani i propušteni termini")]
  end

  subgraph EXT["Izvan uređaja (simulirano · :8080)"]
    SRV["<b>OTT MW REST server</b><br/>/api/v1/{auth/login, services,<br/>epg, channels/{ch}/key} · /admin/*"]
  end

  KB -->|"1 · KeyboardEvent"| RTR
  RTR -->|"2 · akcija ekrana"| MOD
  MOD -->|"3 · HTTP REST (JSON)"| API
  API -->|"4 · prosleđivanje"| REC
  REC -->|"5 · obrada po domenu"| MODS
  MODS -->|"6 · HTTP/JSON + Bearer"| OTTC
  OTTC -->|"7 · REST zahtev (5 s)"| SRV
  SRV -->|"8 · HTTP 200 / 401 / 503"| OTTC
  MODS -->|"9a · 0600 token"| TOK
  MODS -->|"9b · merge_patch"| SET
  MODS -->|"9c · saved_at"| CHC
  MODS -->|"9d · atomicWrite"| SCH
  MODS -->|"10 · publish(događaj)"| BUS
  REC -->|"10' · QUALITY / CHANNELS / OP"| BUS
  BUS -->|"11 · event: &lt;IME&gt; + data JSON"| API
  API -->|"12 · SSE push"| MOD
  MOD -->|"13 · provera request_id"| RTR
  RTR -->|"14 · DOM ažuriranje"| OSD

  class RTR,MOD,OSD,API,REC,MODS,OTTC,BUS impl
  class SRV sim
  class KB hw
  class TOK,SET,CHC,SCH buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style MW fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style APP fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

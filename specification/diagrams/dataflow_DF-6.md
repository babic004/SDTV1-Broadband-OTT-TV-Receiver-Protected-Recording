# DF-6 — EPG: od OTT MW REST servera do ekrana

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 26, "padding": 10, "wrappingWidth": 175, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph EXT["Izvan uređaja (:8080)"]
    SRV["<b>OTT MW REST server</b><br/>GET /api/v1/epg (24 h)<br/>blokovi od 15 min<br/>(ISO 8601 + zona)"]
  end

  subgraph PROC["MIDDLEWARE — o03_receiver (C++17)"]
    EPGM["<b>Receiver + EpgControl::run()</b><br/>start/login/refreshChannels<br/>tajmer 30 min (60 s retry)"]
    OTTC["<b>OttClient::epg()</b><br/>libcurl (5 s) · nlohmann/json"]
    CACHE[("<b>EpgControl RAM keš</b><br/>po channel_id:<br/>now · next · events[]")]
    ERR["<b>Neuspeh / zastareo</b><br/>čuva prethodni keš;<br/>bez now → available: false"]
    API["<b>WebControlApi (:8090)</b><br/>GET /api/epg?channel_id=id"]
  end

  subgraph PRES["APLIKACIJA — Chromium (web/js/)"]
    SCREENS["<b>LiveScreen + EpgScreen</b><br/>Banner: zap (5 s) · I (trajno)<br/>EPG (G): 8 kolona · ENTER zap"]
    OSD["<b>View / OSD</b><br/>now + satnica + progress + next<br/>ili poruka nedostupnosti"]
  end

  EPGM -->|"1 · epg()"| OTTC
  OTTC -->|"2 · HTTP GET /epg"| SRV
  SRV -->|"3 · 24 h JSON"| OTTC
  OTTC -->|"4 · epg_ + haveEpg_"| CACHE
  OTTC -.->|"B · greška (60 s retry)"| ERR
  ERR -.->|"C · status"| CACHE
  SCREENS -->|"5 · GET /api/epg"| API
  API -->|"6 · query() (bez mreže)"| CACHE
  CACHE -->|"7 · {available, now, next}"| API
  API -->|"8 · JSON odgovor"| SCREENS
  SCREENS -->|"9 · DOM render"| OSD

  class EPGM,OTTC,API,SCREENS,OSD impl
  class SRV sim
  class CACHE buf
  class ERR err
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
```

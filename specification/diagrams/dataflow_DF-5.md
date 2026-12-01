# DF-5 — Komande i metapodaci (C&C / Metadata)

Debela strelica sa brojem = Data · isprekidana strelica sa slovom = Metadata / C&C.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 7.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph PRES["APLIKACIJA — proces pregledača"]
    KB["<b>Tastatura</b><br/>USB HID → KeyboardEvent"]
    PR["<b>KeyRouter → Presenter</b><br/>debounce 500 ms · request_id"]
    MOD["<b>Model</b><br/>fetch + SSE"]
    OSD["<b>View / OSD</b>"]
  end

  subgraph PROC["MIDDLEWARE — C/C++17 servis"]
    API["<b>I_WebControlAPI</b><br/>REST /api · SSE /api/events"]
    SVC["<b>Service Control</b><br/>Service List"]
    EPG["<b>EPG Control</b><br/>Event Info Cache"]
    SET["<b>Setup</b>"]
    OTTC["<b>I_OttMiddlewareClient</b><br/>Metadata Parser JSON/MPD"]
    BUS["<b>Event Bus</b>"]
  end

  subgraph MEM["SHARED MEMORY — Flash / Disk"]
    TOK[("<b>session.token</b><br/>chmod 600")]
    CFG[("<b>config.json</b><br/>poslednji kanal")]
  end

  subgraph EXT["Izvan uređaja (simulirano)"]
    SRV["<b>OTT MW REST server</b><br/>LOG IN · GET SERVICES<br/>GET EPG · GET CHANNEL KEY"]
  end

  KB -->|"1 · taster"| PR
  PR -->|"2 · namera korisnika"| MOD
  MOD -->|"3 · POST /api/… (JSON)<br/>202 + request_id"| API
  API -->|"4"| SVC
  API -->|"4"| SET
  SVC -->|"5"| EPG
  SVC -->|"6 · GET SERVICES"| OTTC
  EPG -->|"6 · GET EPG"| OTTC
  SET -->|"6 · LOG IN"| OTTC
  OTTC -->|"7 · HTTP/JSON · timeout 5 s"| SRV
  SRV -->|"8 · JSON odgovor"| OTTC
  SET -->|"9 · token / poslednji kanal"| TOK
  SET --> CFG
  OTTC -->|"10 · parsirani podaci"| BUS
  BUS -->|"11 · ZAP_READY · SIGNAL_LOST<br/>KEY_ERROR · REC_STATUS …"| API
  API -->|"12 · SSE push"| MOD
  MOD -->|"13 · stanje"| PR
  PR -->|"14 · render"| OSD

  class PR,MOD,OSD,API,SVC,EPG,SET,OTTC,BUS impl
  class SRV sim
  class KB hw
  class TOK,CFG buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

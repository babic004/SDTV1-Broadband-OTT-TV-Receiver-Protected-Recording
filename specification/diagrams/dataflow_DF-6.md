# DF-6 — EPG: od OTT MW REST servera do Info Banner-a i EPG ekrana

Pune strelice sa brojem = tok metapodataka · isprekidane strelice = greška / nespecificirano.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 8.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph EXT["Izvan uređaja (simulirano)"]
    SRV["<b>OTT MW REST server</b><br/>GET SERVICES · GET EPG<br/>simulirani EPG: blokovi od 15 min<br/>vezani za sistemsko vreme"]
  end

  subgraph PROC["MIDDLEWARE — C/C++17 servis"]
    TRG["<b>Setup / Service Control</b><br/>start · uspešna prijava<br/>(REQ-02)"]
    EPGC["<b>EPG Control</b>"]
    OTTC["<b>I_OttMiddlewareClient</b><br/>Metadata Parser JSON<br/>timeout 5 s"]
    CACHE[("<b>Event Info Cache</b><br/>RAM · po channel_id:<br/>naziv · početak · kraj")]
    API["<b>I_WebControlAPI</b><br/>REST /api · SSE /api/events"]
    ERR["<b>Neuspelo preuzimanje</b><br/>keš se NE briše · ostaje poslednji EPG<br/>nijednom preuzet → available: false"]
    TMR["<b>Periodični tajmer</b><br/>svakih 30 min"]
  end

  subgraph PRES["APLIKACIJA — proces pregledača"]
    BP["<b>InfoBanner Presenter</b><br/>zap · taster I · 5 s"]
    GP["<b>EPG Presenter</b><br/>taster G · ↑↓ ←→ · ENTER"]
    OSD["<b>View / OSD</b><br/>banner: trenutna + progress + sledeća<br/>EPG: hronološki raspored"]
  end

  TRG -->|"1 · zahtev za EPG"| EPGC
  EPGC -->|"2 · GET EPG (token)"| OTTC
  OTTC -->|"3 · HTTP/JSON"| SRV
  SRV -->|"4 · JSON raspored"| OTTC
  OTTC -->|"5 · parsirani događaji"| CACHE
  TMR -->|"1' · osvežavanje"| EPGC
  BP -->|"6 · GET /api/epg?channel_id<br/>(now / next)"| API
  GP -->|"6' · GET /api/epg?channel_id<br/>(events)"| API
  API -->|"7 · čitanje iz keša<br/>(bez mreže)"| CACHE
  CACHE -->|"8 · JSON odgovor"| API
  API -->|"9"| BP
  API -->|"9'"| GP
  BP -->|"10 · render"| OSD
  GP -->|"10' · render"| OSD
  OTTC -.->|"B · greška / timeout"| ERR
  ERR -.->|"C · status u odgovoru 8"| API

  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  class TRG,TMR,EPGC,OTTC,API,BP,GP,OSD impl
  class SRV sim
  class CACHE buf
  class ERR err
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
```

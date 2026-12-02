# DF-1 — Live TV na zaštićenom kanalu, ABR, rotacija ključa i pogrešan ključ

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 26, "padding": 10, "wrappingWidth": 185, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph EXT["Izvan uređaja (headend.py · :8080)"]
    HE["<b>DASH + LinkShaper + yt_dl</b><br/>ABR v1080–v360 (2 s) · klizni MPD<br/>CH1–3 XOR-128 (X-Key-Id) · CH4 otvoren"]
    SRV["<b>OTT MW REST (:8080)</b><br/>GET /api/v1/channels/{ch}/key<br/>(rotacija na 16 s)"]
  end

  subgraph REC["RECEPTION — CPU"]
    RX["<b>NIC + LiveReceiver + AbrController</b><br/>EWMA 0.5/0.15 · libcurl (5 s / 2,5 s ABR)<br/>start liveEdge-3 · skok &gt;10"]
  end

  subgraph PROC["PROCESSING (o03_receiver + Chromium)"]
    SVC["<b>Receiver / ServiceControl</b><br/>zap (500 ms) · cap_height · OttClient"]
    KEY[("<b>RAM ključevi sesije</b><br/>current + next<br/>(bez keša po kanalu)")]
    CRY["<b>SystemCryptoPal</b><br/>decryptLive() XOR-128<br/>provera moof/mdat"]
    NS["<b>NoSignal / ABR događaji</b><br/>SIGNAL_LOST/RESTORED · QUALITY_CHANGED"]
    LMS["<b>RAM keš (40 (n, rep)) + :8091</b><br/>segmentReady (1,5 s / edge-25)<br/>HTTP :8091 /media/live/{ch}/{rep}/"]
    PL["<b>Shaka 5.3.6 (abr=off) + Browser MSE</b><br/>selectVariantTrack · tol=0<br/>fMP4 raspakivanje → H.264 / AAC"]
    VDEC["<b>VDEC</b><br/>H.264"]
    ADEC["<b>ADEC + Web Audio</b><br/>AAC · Mono/Stereo"]
  end

  subgraph PRES["PRESENTATION"]
    OSD["<b>Web OSD</b><br/>Banner (kvalitet) · No Signal<br/>donje obaveštenje 3 s (ABR pad)"]
    OUT["<b>GPU (DRM/KMS) → HDMI TX</b><br/>YUV 4:2:0 + RGBA"]
    SPK["<b>ALSA / PipeWire</b><br/>zvučnici"]
  end

  HE ==>|"1 · HTTP/1.1 GET {rep}/{n}.m4s"| RX
  RX ==>|"2 · encrypted .m4s + key"| CRY
  CRY ==>|"3 · plain fMP4 (n, rep)"| LMS
  LMS ==>|"4 · HTTP :8091 MPD/init/.m4s"| PL
  PL ==>|"5 · H.264 AU"| VDEC
  PL ==>|"6 · AAC okviri"| ADEC
  VDEC ==>|"7 · YUV + PTS"| OUT
  OSD ==>|"8 · RGBA sloj"| OUT
  ADEC ==>|"9 · PCM + PTS (≤150 ms)"| SPK

  SVC -.->|"A1 · zap() / setCapHeight()"| RX
  SVC -.->|"B · GET KEY (Bearer)"| SRV
  RX -.->|"A2 · next promote / retry"| SRV
  SRV -.->|"C · {current, next}"| KEY
  KEY -.->|"D · 128 B ključ"| CRY
  CRY -.->|"E · moof/mdat greška / ABR"| NS
  NS -.->|"F · SSE stanje / QUALITY_CHANGED"| OSD

  class RX,CRY,LMS,SVC,OSD impl
  class PL lib
  class HE,SRV sim
  class VDEC,ADEC,OUT,SPK hw
  class KEY buf
  class NS err
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style REC fill:#f0f9ff,stroke:#0369a1,stroke-width:1.5px,color:#0c4a6e
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
```

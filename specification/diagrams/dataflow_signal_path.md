# Objedinjeni Dataflow / Signal Path dijagram (v2.1)

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 18, "rankSpacing": 24, "padding": 18, "subGraphTitleMargin": {"top": 14, "bottom": 22}, "wrappingWidth": 190, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "13px"}}}%%
flowchart LR

  subgraph EXT["1. Head-end (P3 · headend.py)"]
    SRV["<b>OTT MW REST (:8080)</b><br/>login · services · epg<br/>channels/{ch}/key · /admin/*"]
    HE["<b>DASH + LinkShaper</b><br/>ABR v1080–v360 · 2 s<br/>CH1–CH3 XOR-128 · CH4 · yt_dl"]
  end

  subgraph MW["2. Middleware / AL + PAL (P2 o03_receiver)"]
    MWC["<b>MW Kontrolni moduli</b><br/>Receiver · ServiceControl<br/>EpgControl · Reminder · Setup"]
    RX["<b>LiveReceiver + AbrController</b><br/>EWMA 0.5/0.15 · 2,5 s timeout<br/>NoSignalNet 5 s / Key 2 s"]
    CR["<b>SystemCryptoPal (CA)</b><br/>XOR-128 · moof/mdat provera<br/>sys_mem/keys/*.keys.json (0600)"]
  end

  subgraph BUF["3. Baferi i Disk (RAM / ext4)"]
    STATE[("<b>Stanje & EPG keš</b><br/>session.token · settings.json<br/>EPG 24 h (30 min/60 s) · schedule")]
    RAM[("<b>Live RAM keš</b><br/>40 segmenata (n, rep)<br/>segmentReady CV")]
    DISK[("<b>PvrControl + Disk ext4</b><br/>pvrQueue 16 · writer_/slate_ 2 s<br/>p00x/ · recording.json · Copy/Cut")]
  end

  subgraph APP["4. Apps + Media Player (P1 Chromium --kiosk)"]
    UI["<b>Live TV Web App (MVP)</b><br/>Router · Ekrani · Banner · OSD<br/>3 s ABR notice · Dijalozi"]
    SH["<b>:8091 + Shaka 5.3.6 + MSE</b><br/>abr.enabled=false · selectVariantTrack<br/>fMP4 → H.264/AAC · Web Audio"]
  end

  subgraph PRES["5. Drivers / HAL Izlaz"]
    OUT["<b>VDEC / ADEC → Izlaz</b><br/>GPU (DRM/KMS) → HDMI<br/>ALSA/PipeWire (Mono/Stereo)"]
  end

  %% C&C / Metadata (isprekidane strelice)
  SRV -. "A: HTTP/JSON<br/>+ Bearer" .-> MWC
  MWC <-. "čita/piše" .-> STATE
  MWC <-. "B: :8090 REST<br/>/ 11 SSE" .-> UI
  SRV -. "C: GET key<br/>(zap/rot./2 s)" .-> RX
  MWC -. "D: zap / cap<br/>/ rec" .-> RX
  UI -. "load /<br/>selectVariantTrack" .-> SH

  %% Data path — Live + ABR (debele strelice 1-5)
  HE == "1: .mpd · init-{rep}<br/>{rep}/{n}.m4s" ==> RX
  RX <-. "2: decryptLive" .-> CR
  RX == "3: dešifrovano" ==> RAM
  RAM == "4: :8091<br/>/media/live/*" ==> SH
  SH == "5: YUV / PCM" ==> OUT

  %% Data path — PVR snimanje, ključevi i offline reprodukcija (6-8)
  RX == "6: enkript. /<br/>slate 2 s" ==> DISK
  CR <-. "7: .keys.json /<br/>offline / ERR_KEY" .-> DISK
  DISK == "8: :8091<br/>/media/playback/*" ==> SH

  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef mw fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef pal fill:#e0e7ff,stroke:#4338ca,stroke-width:1.5px,color:#1e1b4b
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.8px,color:#422006
  classDef out fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c

  class SRV,HE sim
  class MWC,RX,UI mw
  class CR pal
  class STATE,RAM,DISK buf
  class SH,OUT out

  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:5 4,color:#7c2d12
  style MW fill:#f0f9ff,stroke:#0369a1,stroke-width:1.5px,color:#0c4a6e
  style BUF fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#713f12
  style APP fill:#eef2ff,stroke:#4338ca,stroke-width:1.5px,color:#1e1b4b
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
```

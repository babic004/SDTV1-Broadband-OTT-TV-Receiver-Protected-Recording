# DF-1 — Live TV na zaštićenom kanalu i rotacija ključa

Debela strelica sa brojem = Data · isprekidana strelica sa slovom = Metadata / C&C.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 3.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph EXT["Izvan uređaja (simulirano)"]
    SRC[("<b>Mediji CH1–CH4</b><br/>na disku head-end-a<br/>(pripremljeni iz 4 HLS izvora,<br/>FFmpeg 1080p · 2 s segmenti)")]
    HE["<b>DASH head-end</b><br/>channels.json · petlja (klizni MPD)<br/>CH1–CH3 XOR-128 · X-Key-Id<br/>CH4 bez enkripcije"]
    SRV["<b>OTT MW REST</b><br/>GET CHANNEL KEY"]
  end

  subgraph REC["RECEPTION — CPU"]
    NIC["<b>NIC</b><br/>TCP/IP"]
    RX["<b>Stream RX</b><br/>Producer · libcurl"]
    Q1[("<b>liveQueue</b><br/>bounded buffer · RAM")]
  end

  subgraph PROC["PROCESSING"]
    CRY["<b>I_SystemCryptoPAL</b><br/>XOR-128 dekripcija<br/>Consumer"]
    KEY[("<b>Ključevi aktivnog kanala</b><br/>RAM · trenutni + sledeći<br/>(brišu se pri promeni kanala)")]
    NS["<b>No Signal</b><br/>pogrešan ključ: provera<br/>moof/mdat ne prolazi"]
    LMS["<b>I_LocalMediaStream</b><br/>/media/live/…"]
    DJS["<b>Shaka Player</b><br/>bira video / audio<br/>AdaptationSet"]
    DMX["<b>SW Demux</b><br/>MSE SourceBuffer<br/>fMP4 parser pregledača"]
    VDEC["<b>VDEC</b><br/>H.264"]
    ADEC["<b>ADEC</b><br/>AAC"]
    SVC["<b>Service Control</b><br/>start kanala · zap<br/>(posle debounce-a 500 ms)"]
    PRM["<b>Player & Route Manager</b>"]
    OTTC["<b>I_OttMiddlewareClient</b><br/>+ token"]
  end

  subgraph PRES["PRESENTATION"]
    OSD["<b>Web OSD</b><br/>Banner · Volume · REC"]
    GPU["<b>GPU</b><br/>kompozicija<br/>video + OSD"]
    HDMI["<b>HDMI TX</b><br/>ekran"]
    SPK["<b>Zvučnici</b>"]
  end

  SRC ==>|"0 · čitanje sa diska<br/>(indeks mod broj segmenata)"| HE
  HE ==>|"1 · HTTP GET .m4s<br/>(enkriptovano)"| NIC
  NIC ==>|"2 · TCP soket"| RX
  RX ==>|"3 · segment + key_id"| Q1
  Q1 ==>|"4 · pop"| CRY
  CRY ==>|"5 · dešifrovan fMP4"| LMS
  CRY -.->|"F · pogrešan ključ"| NS
  NS -.->|"G · poruka"| OSD
  LMS ==>|"6 · HTTP localhost<br/>.mpd · init.mp4 · .m4s"| DJS
  DJS ==>|"7 · appendBuffer"| DMX
  DMX ==>|"8 · H.264 AU"| VDEC
  DMX ==>|"9 · AAC okviri"| ADEC
  VDEC ==>|"10 · YUV 4:2:0 + PTS"| GPU
  OSD ==>|"11 · RGBA sloj"| GPU
  GPU ==>|"12"| HDMI
  ADEC ==>|"13 · PCM + PTS<br/>lipsync ≤ 150 ms"| SPK

  SVC -.->|"A1 · start Live TV / promena kanala"| PRM
  RX -.->|"A2 · rotacija (prelaz na keširani<br/>sledeći) ili oporavak mreže"| PRM
  PRM -.->|"B"| OTTC
  OTTC -.->|"C · GET CHANNEL KEY<br/>(token, key_id)"| SRV
  SRV -.->|"D · trenutni + sledeći ključ"| KEY
  KEY -.->|"E"| CRY

  class RX,CRY,LMS,SVC,PRM,OTTC,OSD impl
  class DJS,DMX lib
  class HE,SRV sim
  class SRC buf
  class NIC,VDEC,ADEC,GPU,HDMI,SPK hw
  class Q1,KEY buf
  class NS err
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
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

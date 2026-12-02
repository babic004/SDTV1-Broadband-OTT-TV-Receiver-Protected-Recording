# DF-2 — Live TV, paralelno zaštićeno snimanje i SIGNAL LOST

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 42, "padding": 10, "wrappingWidth": 195, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph EXT["Izvan uređaja (simulirano)"]
    HE["<b>DASH head-end (:8080)</b><br/>Kanal A → Kanal B · ABR<br/>XOR-128 · X-Key-Id"]
  end

  subgraph REC["RECEPTION — CPU"]
    RX["<b>NIC + LiveReceiver::run()</b><br/>validira moof/mdat,<br/>grana Live i Sink"]
  end

  subgraph PROC["PROCESSING (o03_receiver)"]
    CACHE[("<b>RAM keš (40)</b><br/>dešifrovano (n, rep)")]
    LIVE["<b>Live putanja</b><br/>:8091 → Shaka → MSE<br/>→ GPU/Audio (DF-1)"]
    Q2[("<b>pvrQueue (kQueueLimit = 16)</b><br/>RAM · RecState::Recording")]
    PVRW["<b>PvrControl::writer_</b><br/>CH1–3 bez dekripcije · ABR p00x<br/>CH4 → xorInPlace (key_id &lt; 0)<br/>SPACE pauza → odbacuje"]
    SLATE["<b>PvrControl::slate_ (2 s)</b><br/>NoSignal: uklanja sidx,<br/>tfdt/mfhd → SIGNAL LOST"]
    CRY["<b>SystemCryptoPal</b><br/>recordSegmentKey()"]
    FIL["<b>StoragePal + util/files</b><br/>statvfs ≥500 MB / 60 min · fsync"]
    BUS["<b>EventBus → SSE</b><br/>REC_STATUS · REC_DISK_LOW · REC_SPACE_LOW"]
  end

  subgraph MEM["SHARED MEMORY — Disk (data_root)"]
    SEG[("<b>recordings/naziv/p00x/</b><br/>init-*.mp4 · NNNNNN.m4s<br/>ENKRIPTOVANO")]
    META[("<b>recording.json</b><br/>recording_id · owner<br/>periods[] (PTO, rep, w/h, bitrate)")]
    KT[("<b>sys_mem/keys/id.keys.json</b><br/>(0700/0600) opsezi ključeva")]
  end

  HE ==>|"1 · HTTP/1.1 GET .m4s"| RX
  RX ==>|"2a · plain fMP4"| CACHE
  CACHE ==>|"3a · :8091"| LIVE
  RX ==>|"2b · onLiveSegment()<br/>(encrypted .m4s + rep + key)"| Q2
  Q2 ==>|"3b · pop"| PVRW
  PVRW ==>|"4 · writeDurable"| FIL
  SLATE ==>|"4' · 2 s slate"| FIL
  FIL ==>|"5 · POSIX fsync"| SEG

  RX -.->|"A · NoSignal / zap / ABR / key"| PVRW
  PVRW -.->|"B · key opseg"| CRY
  SLATE -.->|"B' · key_id = 0"| CRY
  CRY -.->|"C · atomicWrite"| KT
  PVRW -.->|"D · p00x u recording.json"| META
  FIL -.->|"E · &lt;60 min / &lt;500 MB"| BUS

  class RX,PVRW,SLATE,CRY,FIL,BUS impl
  class LIVE lib
  class HE sim
  class CACHE,Q2,SEG,META,KT buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style REC fill:#f0f9ff,stroke:#0369a1,stroke-width:1.5px,color:#0c4a6e
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

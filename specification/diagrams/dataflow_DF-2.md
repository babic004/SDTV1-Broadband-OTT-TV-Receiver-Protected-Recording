# DF-2 — Live TV i paralelno zaštićeno snimanje

Debela strelica sa brojem = Data · isprekidana strelica sa slovom = Metadata / C&C.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 4.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph EXT["Izvan uređaja (simulirano)"]
    HE["<b>DASH head-end</b><br/>kanal A → kanal B<br/>XOR-128 · X-Key-Id"]
  end

  subgraph REC["RECEPTION — CPU"]
    NIC["<b>NIC</b><br/>TCP/IP"]
    RX["<b>Stream RX</b><br/>Producer · grana segmente"]
  end

  subgraph PROC["PROCESSING"]
    Q1[("<b>liveQueue</b><br/>RAM")]
    Q2[("<b>pvrQueue</b><br/>RAM · samo dok traje snimanje")]
    LIVE["<b>Live putanja</b><br/>dekripcija → Shaka Player → SW demux<br/>→ dekoderi → GPU (DF-1)"]
    PVRW["<b>PVR Writer</b><br/>Consumer · bez dešifrovanja<br/>CH4 → lokalni XOR slučajnim ključem<br/>(novi ključ po bloku, key_id &lt; 0)<br/>SPACE = pauza → segment se odbacuje"]
    PVRC["<b>PVR Control</b><br/>indeks snimka · periodi"]
    CRY["<b>I_SystemCryptoPAL</b><br/>appendKeyEntry / closeKeyEntry"]
    STG["<b>I_StoragePAL</b><br/>statvfs ≥ 500 MB · fsync"]
    SVC["<b>Service Control</b><br/>zap kanal A → B"]
    PRM["<b>Player & Route Manager</b>"]
  end

  subgraph MEM["SHARED MEMORY — Flash / Disk"]
    SEG[("<b>recordings/&lt;naziv&gt;/</b><br/>init_n.mp4 · seg_xxxxx.m4s<br/>ENKRIPTOVANO")]
    META[("<b>recording.json</b><br/>vlasnik · kanal · periodi")]
    KT[("<b>sys_mem/keys/&lt;id&gt;.keys.json</b><br/>segment_start/end · channel_id<br/>key_id · key_hex")]
  end

  HE ==>|"1 · HTTP GET .m4s"| NIC
  NIC ==>|"2"| RX
  RX ==>|"3a · kopija ka Live"| Q1
  Q1 ==>|"4a"| LIVE
  RX ==>|"3b · ista enkriptovana kopija"| Q2
  Q2 ==>|"4b"| PVRW
  PVRW ==>|"5 · write + fsync"| STG
  STG ==>|"6"| SEG
  PVRW -.->|"A · (channel_id, key_id)"| PVRC
  PVRC -.->|"B · novi unos pri<br/>rotaciji / promeni kanala"| CRY
  CRY -.->|"C · atomičan upis"| KT
  PVRC -.->|"D · indeks segmenata"| META
  SVC -.->|"E · zap"| PRM
  PRM -.->|"F · novi URL kanala B"| RX
  PRM -.->|"G · nastavi u isti snimak<br/>(novi period)"| PVRC
  STG -.->|"H · &lt; 500 MB → stop"| PVRC

  class RX,PVRW,PVRC,CRY,STG,SVC,PRM impl
  class LIVE lib
  class HE sim
  class NIC hw
  class Q1,Q2,SEG,META,KT buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style REC fill:#f0f9ff,stroke:#0369a1,stroke-width:1.5px,color:#0c4a6e
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

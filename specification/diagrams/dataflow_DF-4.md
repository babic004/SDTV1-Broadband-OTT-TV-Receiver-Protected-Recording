# DF-4 — Skraćivanje snimka (Cut)

Debela strelica sa brojem = Data · isprekidana strelica sa slovom = Metadata / C&C.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 6.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph MEM["SHARED MEMORY — Flash / Disk"]
    SEG[("<b>recordings/&lt;naziv&gt;/</b><br/>seg_00001 … seg_N")]
    SEG2[("<b>recordings/&lt;naziv&gt;/</b><br/>seg_k … seg_N<br/>(početak odsečen)")]
    KT[("<b>keys.json</b> pre")]
    KT2[("<b>keys.json</b> posle<br/>reindeksiran opseg")]
    META[("<b>recording.json</b><br/>novo trajanje")]
  end

  subgraph PROC["PROCESSING — bez dešifrovanja na disk"]
    PVRC["<b>PVR Control.cut</b><br/>trajanje → indeks k<br/>(granica segmenta / I-frejm)"]
    CRY["<b>I_SystemCryptoPAL</b><br/>reindexKeyTable"]
    STG["<b>I_StoragePAL</b><br/>atomicWrite · fsync"]
  end

  subgraph EXT["Provera (samo test, van izvršne putanje)"]
    FFP["<b>ffprobe</b><br/>nad dešifrovanim izlazom"]
  end

  SEG ==>|"1 · zadržani enkriptovani<br/>segmenti k…N"| PVRC
  PVRC ==>|"2 · kopija/preimenovanje"| STG
  STG ==>|"3"| SEG2
  PVRC -.->|"A · opseg k…N"| CRY
  KT -.->|"B"| CRY
  CRY -.->|"C · tmp → fsync → rename"| KT2
  PVRC -.->|"D"| META
  SEG2 -.->|"E · TC: decrypt + ffprobe"| FFP

  class PVRC,CRY,STG impl
  class FFP lib
  class SEG,SEG2,KT,KT2,META buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

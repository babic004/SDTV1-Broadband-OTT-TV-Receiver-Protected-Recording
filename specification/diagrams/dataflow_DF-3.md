# DF-3 — Reprodukcija snimka (online i offline)

Debela strelica sa brojem = Data · isprekidana strelica sa slovom = Metadata / C&C.  
Opis koraka: [dataflow_signal_path.md](../dataflow_signal_path.md), Sekcija 5.

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph MEM["SHARED MEMORY — Flash / Disk (bez mreže → radi offline)"]
    SEG[("<b>recordings/&lt;naziv&gt;/</b><br/>enkriptovani seg_xxxxx.m4s")]
    KT[("<b>sys_mem/keys/&lt;id&gt;.keys.json</b>")]
  end

  subgraph PROC["PROCESSING"]
    PVRR["<b>PVR Reader</b><br/>Producer na zahtev<br/>seek → granica segmenta"]
    CRY["<b>Sistemska funkcija za dekriptovanje</b><br/>I_SystemCryptoPAL.decryptRecordingSegment<br/>provera: fajl · JSON · moof/mdat"]
    LMS["<b>I_LocalMediaStream</b><br/>/media/playback/… · multi-Period MPD"]
    DJS["<b>Shaka Player</b>"]
    DMX["<b>SW Demux</b><br/>MSE SourceBuffer"]
    VDEC["<b>VDEC</b>"]
    ADEC["<b>ADEC</b>"]
    ERR["<b>ERR_KEY_MISSING / ERR_KEY_INVALID</b><br/>isporuka se prekida"]
    BUS["<b>Event Bus</b> → SSE"]
  end

  subgraph PRES["PRESENTATION"]
    OSD["<b>Web OSD</b>"]
    GPU["<b>GPU</b>"]
    HDMI["<b>HDMI TX</b>"]
    SPK["<b>Zvučnici</b>"]
  end

  DJS ==>|"1 · GET seg_k (± 5 s → k)"| LMS
  LMS ==>|"2"| PVRR
  PVRR ==>|"3 · čita enkriptovan seg_k"| SEG
  PVRR ==>|"4 · bajtovi + indeks k"| CRY
  KT -.->|"A · ključ za opseg sa k<br/>(čita SAMO ova funkcija)"| CRY
  CRY ==>|"5 · OK: dešifrovan fMP4"| LMS
  LMS ==>|"6 · HTTP odgovor"| DJS
  DJS ==>|"7 · appendBuffer"| DMX
  DMX ==>|"8 · H.264"| VDEC
  DMX ==>|"9 · AAC"| ADEC
  VDEC ==>|"10"| GPU
  OSD ==>|"11"| GPU
  GPU ==>|"12"| HDMI
  ADEC ==>|"13 · lipsync ≤ 150 ms"| SPK
  CRY -.->|"B · greška ključa"| ERR
  ERR -.->|"C"| BUS
  BUS -.->|"D · KEY_ERROR → poruka"| OSD

  class PVRR,CRY,LMS,BUS,OSD impl
  class DJS,DMX lib
  class VDEC,ADEC,GPU,HDMI,SPK hw
  class SEG,KT buf
  class ERR err
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

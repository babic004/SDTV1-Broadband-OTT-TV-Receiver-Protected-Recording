# DF-3 — Reprodukcija snimka (online i offline) i obrada greške ključa

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 26, "padding": 10, "wrappingWidth": 175, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph MEM["SHARED MEMORY — Disk (data_root, radi offline)"]
    SEG[("<b>recordings/naziv/p00x/</b><br/>init-*.mp4 · NNNNNN.m4s<br/>ENKRIPTOVANO")]
    META[("<b>recording.json</b><br/>vlasnik · periods[] (rep, w/h)")]
    KT[("<b>sys_mem/keys/id.keys.json</b><br/>(0600 · opsezi ključeva)")]
  end

  subgraph PROC["PROCESSING (o03_receiver + Chromium, bez mreže)"]
    PVRC["<b>PvrControl</b><br/>openPlayback(owner) → 200/404/409<br/>playbackManifest() / playbackSegment()"]
    CRY["<b>SystemCryptoPal</b><br/>decryptRecordingSegment(id, globalIdx)<br/>XOR-128 u RAM-u · moof/mdat"]
    ERR["<b>ERR_KEY_MISSING / INVALID</b><br/>HTTP 403 · 1× SSE KEY_ERROR"]
    LMS["<b>LocalMediaStream (:8091)</b><br/>/media/playback/{id}/...<br/>HTTP 200 fMP4 ili 403"]
    PL["<b>Shaka 5.3.6 + Browser MSE</b><br/>Multi-Period MPD · seek ±5 s<br/>fMP4 raspakivanje → H.264 / AAC"]
    VDEC["<b>VDEC</b><br/>H.264"]
    ADEC["<b>ADEC + Web Audio</b><br/>AAC · Mono/Stereo"]
  end

  subgraph PRES["PRESENTATION"]
    OSD["<b>PlaybackScreen (Web OSD)</b><br/>4 s auto-hide · poruka greške"]
    OUT["<b>GPU (DRM/KMS) → HDMI TX</b>"]
    SPK["<b>ALSA / PipeWire</b>"]
  end

  SEG ==>|"1 · readFile .m4s"| PVRC
  PVRC ==>|"2 · bajtovi + globalIdx"| CRY
  CRY ==>|"3 · plain fMP4 (RAM)"| LMS
  LMS ==>|"4 · HTTP 200 :8091"| PL
  PL ==>|"5 · H.264 AU"| VDEC
  PL ==>|"6 · AAC okviri"| ADEC
  VDEC ==>|"7 · YUV + PTS"| OUT
  OSD ==>|"8 · RGBA sloj"| OUT
  ADEC ==>|"9 · PCM + PTS (≤150 ms)"| SPK

  META -.->|"A · periods za MPD"| PVRC
  KT -.->|"B · jedini čitač .keys.json"| CRY
  PL -.->|"C · HTTP GET MPD / .m4s"| LMS
  CRY -.->|"D · greška ključa"| ERR
  ERR -.->|"E · HTTP 403 + SSE"| OSD

  class PVRC,CRY,LMS,OSD impl
  class PL lib
  class VDEC,ADEC,OUT,SPK hw
  class SEG,META,KT buf
  class ERR err
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

# DF-4 — Bez-dekripcijsko skraćivanje snimka (Cut)

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 30, "padding": 10, "wrappingWidth": 190, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph MEM_PRE["DISK PRE REZA (data_root)"]
    SEG[("<b>recordings/naziv/p00x/</b><br/>segmenti 0 … N-1<br/>(ENKRIPTOVANO)")]
    META[("<b>recording.json</b><br/>periods[] (firstLocal, count, PTO)")]
    KT[("<b>id.keys.json</b><br/>entries[]")]
  end

  subgraph PROC["PROCESSING (odvojena nit · bez dekripcije na disk)"]
    API["<b>WebControlApi + Receiver::cutAsync</b><br/>POST /api/recordings/{id}/cut<br/>seconds ≤ 0 → 400 · inače 202 {request_id}"]
    CUT["<b>PvrControl::cut()</b><br/>std::llround(seconds/2.0) · min 1 seg<br/>provera vlasnika (404) i aktivnog (409)<br/>fs::remove() odsečenih .m4s"]
    CRY["<b>SystemCryptoPal</b><br/>loadKeyTable() / saveKeyTable()<br/>koriguje opsege i start_index"]
    FIL["<b>util/files::atomicWrite</b><br/>*.tmp → fsync → chmod → rename"]
    BUS["<b>EventBus → SSE</b><br/>OP_DONE {new_duration_s} / OP_FAILED"]
  end

  subgraph MEM_POST["DISK POSLE REZA (in-place)"]
    SEG2[("<b>p00x/ segmenti k … N-1</b><br/>(ostaju ENKRIPTOVANI)")]
    META2[("<b>recording.json</b><br/>novi firstLocal, count, PTO, duration_s")]
    KT2[("<b>&lt;id&gt;.keys.json (0600)</b><br/>prilagođeni segment_start/end")]
  end

  subgraph EXT["TEST VERIFIKACIJA (van runtime putanje)"]
    FFP["<b>ffprobe</b><br/>nad RAM-dekriptovanim<br/>tokom preko :8091 (NFR-15)"]
  end

  API ==>|"1 · detached nit"| CUT
  SEG ==>|"2 · in-place brisanje<br/>odsečenih .m4s (start/end)"| CUT
  CUT ==>|"3 · zadržani enkriptovani<br/>.m4s fajlovi"| SEG2

  META -.->|"A · čitanje perioda"| CUT
  CUT -.->|"B · ažurirani periodi"| FIL
  FIL -.->|"C · atomicWrite"| META2
  KT -.->|"D · loadKeyTable"| CRY
  CUT -.->|"E · preostali opsezi"| CRY
  CRY -.->|"F · atomicWrite (0600)"| KT2
  CUT -.->|"G · rezultat operacije"| BUS
  SEG2 -.->|"H · CTest/ffprobe"| FFP

  class API,CUT,CRY,FIL,BUS impl
  class FFP lib
  class SEG,META,KT,SEG2,META2,KT2 buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  style MEM_PRE fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style MEM_POST fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
```

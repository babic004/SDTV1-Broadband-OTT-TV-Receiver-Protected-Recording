# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Dataflow / signal path dijagrami (*Specifikacija dizajna, Faza 5*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 1.0

---

## 1. Svrha i konvencije

Dokument prikazuje putanje signala (*signal path / route*) na strani potrošnje (*Consumption: Reception → Processing → Presentation*), kako to traži Predavanje 2 („Practice Project: Dataflow and Sequence Diagrams”) i Sekcija 1 instrukcija („pokažite kuda prolaze medijski podaci a kuda metapodaci, ko ih proizvodi i troši i ko upravlja baferima”). Blokovi su isti kao u [architecture_design.md](./architecture_design.md) (Sekcija 3).

| Oznaka u dijagramu | Značenje |
| :--- | :--- |
| **Debela strelica sa brojem** (`1`, `2`, …) | **Data** — medijski sadržaj (segmenti, elementarni tokovi, frejmovi), redosled operacija |
| **Isprekidana strelica sa slovom** (`A`, `B`, …) | **Metadata / C&C** — ključevi, indeksi, komande, događaji |
| Cilindar (žuto) | Bafer ili skladište: *Shared memory* (RAM / Flash / Disk) |
| Plavo / zeleno / narandžasto / sivo | Implementira tim / biblioteka / simulirano / hardver i OS drajver |

Izvori dijagrama su u folderu [`diagrams/`](./diagrams/) (`dataflow_DF-n.md`, svaki sa jednim `mermaid` blokom), sa izvozom u `.png` i `.svg` za slajdove.

| ID | Scenario | Zahtevi |
| :--- | :--- | :--- |
| DF-1 | Live TV na zaštićenom kanalu + periodična rotacija ključa | `REQ-03`, `REQ-04`, `REQ-06`; `TR-SW-05`–`08`; `NFR-10`, `NFR-11` |
| DF-2 | Live TV + paralelno zaštićeno snimanje, promena kanala, pauza, prag diska | `REQ-20`–`REQ-25`; `TR-SW-10`–`14`; `NFR-06`, `NFR-09`, `NFR-13` |
| DF-3 | Reprodukcija snimka (online i offline) + nedostajući / neispravan ključ | `REQ-30`–`REQ-33`; `TR-SW-16`–`18`; `NFR-07`, `NFR-12` |
| DF-4 | Skraćivanje snimka (`Cut`) | `REQ-37`, `REQ-38`; `TR-SW-22`; `NFR-06`, `NFR-15` |
| DF-5 | Komande i metapodaci (C&C / Metadata): prijava, lista kanala, EPG, događaji | `REQ-01`, `REQ-02`, `REQ-08`–`REQ-18`; `TR-SW-01`, `02`, `09`, `24`, `25` |
| DF-6 | EPG: dobavljanje sa OTT MW REST servera, keš i prikaz (Info Banner, EPG ekran) | `REQ-02`, `REQ-13`, `REQ-14`, `REQ-17`, `REQ-18`; `UC-02` A2; `TR-SW-09` |

---

## 2. Gde je demux u OTT prijemniku

U broadcast prijemniku **hardverski demux** filtrira TS pakete po PID-u (Predavanje 2). U OTT prijemniku to ne postoji, ali Predavanje 2 naglašava: *„A demux still exists conceptually, but it is often implemented as a software demux… the software demux splits the received streams and sends audio and video data toward the corresponding decoders.”* U O03 razdvajanje se odvija u dva koraka:

1. **Razdvajanje na nivou traka — head-end i Shaka Player:** OTT ne multipleksira sve u jedan tok (*„OTT commonly stores separate tracks”*). Video i audio su odvojeni *AdaptationSet*-ovi sa sopstvenim `.m4s` segmentima (odluka AD-08). Shaka Player svaki tip dodaje u poseban MSE `SourceBuffer`.
2. **Demux kontejnera — A/V SDK pregledača:** MSE parsira fMP4/CMAF (`moof`/`mdat`), izdvaja H.264 i AAC jedinice sa PTS/DTS i predaje ih dekoderima.

**Naš middleware ne demultipleksira.** XOR-128 radi nad celim segmentom, pa su segmenti za `Stream RX`, `PVR Writer`/`Reader` i kripto modul neprozirni blokovi. Jedina provera sadržaja je ISO BMFF potpis posle dešifrovanja (`TR-SW-17`). To je u skladu sa instrukcijama: biblioteka sme da preuzme demux i dekodiranje, jer zadatak O03 traži zaštitu i snimanje, a ne sopstveni parser kontejnera.

**Titlovi** nisu deo zahteva (nema ih ni u jednom US/REQ), pa ih nema ni u dijagramima. Ako ih tim doda, bili bi još jedna traka (WebVTT *AdaptationSet*) koju Shaka Player prikazuje kao tekstualnu traku.

---

## 3. DF-1 — Live TV na zaštićenom kanalu i rotacija ključa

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

Slika za slajd: [`diagrams/dataflow_DF-1.png`](./diagrams/dataflow_DF-1.png)

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 0 | Disk head-end-a → head-end | lokalni MPEG-DASH segmenti CH1–CH4 (jednokratno pripremljeni iz 4 HLS izvora, `FFmpeg` 1920×1080, 2 s); petlja preko kliznog live MPD-a | Demo ne zavisi od interneta (Q-110); CH1–CH3 se šifruju XOR-128, CH4 ostaje nekriptovan (Q-111) |
| 1–2 | Head-end → NIC → `Stream RX` | HTTP GET preko TCP/IP; enkriptovani video i audio `.m4s` + zaglavlje `X-Key-Id` | `Stream RX` je **Producer**; preuzima 2–4 segmenta unapred |
| 3–4 | `Stream RX` → `liveQueue` → kripto modul | enkriptovani segment + `key_id` | `liveQueue` je ograničen red (mutex + condvar) u vlasništvu `Player & Route Manager`-a; dekripcija je **Consumer** |
| 5–6 | kripto → `I_LocalMediaStream` → Shaka Player | dešifrovan fMP4; HTTP `localhost` | Ključ ne napušta MW/PAL (AD-02) |
| 7–9 | Shaka Player → SW demux → VDEC / ADEC | `appendBuffer`; H.264 AU i AAC okviri sa PTS/DTS | MSE baferi pripadaju pregledaču |
| 10–13 | Dekoderi → GPU / zvučnici; OSD → GPU | YUV 4:2:0 + PTS; RGBA OSD; PCM | Kompozicija video + OSD → HDMI; lipsync ≤ 150 ms (`NFR-11`) |
| A1, B–E | Prvi ključ kanala | start Live TV ili promena kanala → `GET CHANNEL KEY` (token, `channel_id`, `key_id`) → ključ u RAM | Pre dešifrovanja prvog segmenta novog kanala (`REQ-03`, `REQ-08`, `UC-02` korak 2). Pri brzom listanju ključ se traži samo za kanal na kome se korisnik zaustavio (debounce 500 ms, `REQ-09`) |
| A2, B–E | Rotacija ključa / oporavak mreže | novi `X-Key-Id` → odmah se koristi **keširani sledeći** ključ → `GET CHANNEL KEY` vraća novi par (trenutni + sledeći) | Nema čekanja na REST pri rotaciji, pa slika ne puca (`REQ-04`, `TR-SW-07`). Posle prekida mreže isti tok se pokreće po oporavku (`UC-01` A3) |
| F–G | Pogrešan ključ | dešifrovani segment ne prolazi proveru `moof`/`mdat` | Prosleđivanje se prekida, na ekranu **"No Signal"** (`REQ-04`, `TR-SW-07`, `TC-49`; demo opcija head-end-a) |

---

## 4. DF-2 — Live TV i paralelno zaštićeno snimanje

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

Slika za slajd: [`diagrams/dataflow_DF-2.png`](./diagrams/dataflow_DF-2.png)

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 3a–4a | `Stream RX` → `liveQueue` → Live putanja | kao DF-1 | Gledanje se ne prekida (`REQ-20`) |
| 3b–4b | `Stream RX` → `pvrQueue` → `PVR Writer` | **ista enkriptovana kopija** segmenta | `pvrQueue` postoji samo dok traje snimanje; `PVR Writer` je Consumer i **nikad ne dešifruje** (`NFR-06`). Segment **neenkriptovanog** kanala šifruje lokalno XOR-128 slučajnim ključem, koji se upisuje u `keys.json` kao i ostali (`TR-SW-10`, `TR-SW-13`, `TC-50`) |
| 5–6 | `PVR Writer` → `I_StoragePAL` → disk | `seg_xxxxx.m4s` + `fsync` | Segment se upisuje pre unosa u indeks (AD-05), pa nestanak struje ostavlja čitljiv snimak (`NFR-09`) |
| A–D | `PVR Control` → kripto modul → `keys.json`; indeks → `recording.json` | `(channel_id, key_id, key_hex, segment_start/end)` | Novi unos pri rotaciji ključa, promeni kanala i nastavku posle pauze (`TR-SW-13`) |
| E–G | Promena kanala A → B | `zap` → novi URL za `Stream RX` → isti snimak, novi period | Snimanje se ne prekida (`REQ-23`); novi period u MPD-u (AD-04) |
| — | „No Signal” tokom snimanja (bilo koji uzrok) | „SIGNAL LOST” segment, `key_id = 0` | Upisuje se umesto programa; OSD se ne snima (Q-35, Q-124, Q-125) |
| H | `I_StoragePAL` → `PVR Control` | slobodno < 500 MB | Automatski stop, dotadašnji snimak ostaje (`REQ-24`) |
| — | `SPACE` (pauza) | — | `PVR Writer` odbacuje segmente bez upisa (`REQ-25`) |

---

## 5. DF-3 — Reprodukcija snimka (online i offline)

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

Slika za slajd: [`diagrams/dataflow_DF-3.png`](./diagrams/dataflow_DF-3.png)

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 1–2 | Shaka Player → `I_LocalMediaStream` → `PVR Reader` | HTTP GET `seg_k`; generisani multi-Period MPD | Pull model: plejer traži, `PVR Reader` proizvodi na zahtev. Seek ±5 s se mapira na indeks `k` (`TR-SW-18`) |
| 3–4 | Disk → `PVR Reader` → sistemska funkcija za dekriptovanje | enkriptovani `seg_k` + indeks | **Nema mreže u putanji**, pa reprodukcija radi offline (`NFR-12`) |
| A | `keys.json` → sistemska funkcija | ključ za opseg koji sadrži `k` | Tabelu čita **samo** ova funkcija (`NFR-07`) |
| 5–13 | kripto → Shaka Player → SW demux → dekoderi → GPU / zvučnici | kao DF-1 | — |
| B–D | Greška ključa | `ERR_KEY_MISSING` / `ERR_KEY_INVALID` → `KEY_ERROR` (SSE) | Isporuka se prekida; OSD: *„Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.”* (`REQ-31`) |

**Tri demo scenarija ključa (O03):** *ispravan* = tok 1–13; *nedostajući/neispravan* (snimak) = grana B–D; *pogrešan stari ključ* (Live) = DF-1, grana A–E posle prekida mreže.

---

## 6. DF-4 — Skraćivanje snimka (`Cut`)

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

Slika za slajd: [`diagrams/dataflow_DF-4.png`](./diagrams/dataflow_DF-4.png)

| # | Producent → potrošač | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–3 | Disk → `PVR Control` → `I_StoragePAL` → disk | zadržani **enkriptovani** segmenti `k…N` | Rez je poravnat na granicu segmenta / I-frejm zatvorenog GOP-a; dešifrovani video se nikad ne upisuje (`TR-SW-22`) |
| A–C | `PVR Control` → kripto modul → `keys.json` | reindeksiran opseg; `tmp → fsync → rename` | Uklanjaju se unosi koji više ne pokrivaju nijedan segment |
| D | `PVR Control` → `recording.json` | novo trajanje | — |
| E | Snimak → `ffprobe` | dešifrovan izlaz (samo u testu) | Nezavisna provera (`NFR-15`); `ffprobe` nije u izvršnoj putanji |

---

## 7. DF-5 — Komande i metapodaci (C&C / Metadata)

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 26, "rankSpacing": 40, "padding": 10, "wrappingWidth": 240, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB
  subgraph PRES["APLIKACIJA — proces pregledača"]
    KB["<b>Tastatura</b><br/>USB HID → KeyboardEvent"]
    PR["<b>KeyRouter → Presenter</b><br/>debounce 500 ms · request_id"]
    MOD["<b>Model</b><br/>fetch + SSE"]
    OSD["<b>View / OSD</b>"]
  end

  subgraph PROC["MIDDLEWARE — C/C++17 servis"]
    API["<b>I_WebControlAPI</b><br/>REST /api · SSE /api/events"]
    SVC["<b>Service Control</b><br/>Service List"]
    EPG["<b>EPG Control</b><br/>Event Info Cache"]
    SET["<b>Setup</b>"]
    OTTC["<b>I_OttMiddlewareClient</b><br/>Metadata Parser JSON/MPD"]
    BUS["<b>Event Bus</b>"]
  end

  subgraph MEM["SHARED MEMORY — Flash / Disk"]
    TOK[("<b>session.token</b><br/>chmod 600")]
    CFG[("<b>config.json</b><br/>poslednji kanal")]
  end

  subgraph EXT["Izvan uređaja (simulirano)"]
    SRV["<b>OTT MW REST server</b><br/>LOG IN · GET SERVICES<br/>GET EPG · GET CHANNEL KEY"]
  end

  KB -->|"1 · taster"| PR
  PR -->|"2 · namera korisnika"| MOD
  MOD -->|"3 · POST /api/… (JSON)<br/>202 + request_id"| API
  API -->|"4"| SVC
  API -->|"4"| SET
  SVC -->|"5"| EPG
  SVC -->|"6 · GET SERVICES"| OTTC
  EPG -->|"6 · GET EPG"| OTTC
  SET -->|"6 · LOG IN"| OTTC
  OTTC -->|"7 · HTTP/JSON · timeout 5 s"| SRV
  SRV -->|"8 · JSON odgovor"| OTTC
  SET -->|"9 · token / poslednji kanal"| TOK
  SET --> CFG
  OTTC -->|"10 · parsirani podaci"| BUS
  BUS -->|"11 · ZAP_READY · SIGNAL_LOST<br/>KEY_ERROR · REC_STATUS …"| API
  API -->|"12 · SSE push"| MOD
  MOD -->|"13 · stanje"| PR
  PR -->|"14 · render"| OSD

  class PR,MOD,OSD,API,SVC,EPG,SET,OTTC,BUS impl
  class SRV sim
  class KB hw
  class TOK,CFG buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

Slika za slajd: [`diagrams/dataflow_DF-5.png`](./diagrams/dataflow_DF-5.png)

| # | Tok | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–2 | Tastatura → KeyRouter → Presenter → Model | `KeyboardEvent` | Presenter drži tajmere (debounce 500 ms) i dodeljuje `request_id` |
| 3–4 | Model → `I_WebControlAPI` → MW moduli | REST JSON; `202 Accepted + request_id` za duge operacije | Prihvatanje zahteva ≠ završetak (instrukcije, Sek. 1) |
| 5–8 | MW moduli → `I_OttMiddlewareClient` → OTT MW server | HTTP/JSON: `LOG IN`, `GET SERVICES`, `GET EPG`; timeout 5 s | Parsiranje JSON-a je u MW-u, ne u UI-ju |
| 9 | `Setup` → disk | `session.token` (`chmod 600`), `config.json` | Token čuva samo MW (`TR-SW-01`) |
| 10–14 | Event Bus → SSE → Model → Presenter → View | `ZAP_READY`, `SIGNAL_LOST`, `KEY_ERROR`, `REC_STATUS`, … | Zastareli odgovori (manji `request_id`) se odbacuju (`TR-SW-25`) |

---

## 8. DF-6 — EPG: od OTT MW REST servera do ekrana

Zadatak traži da se servisne informacije i EPG dobavljaju od OTT MW REST servera. U DF-1 do DF-4 EPG se ne vidi namerno: Predavanje 2 traži da prvi dataflow prati samo sadržaj (*content data*), a metapodatke posebno. U DF-5 EPG je samo jedna od komandi, pa je ovde izdvojen kao posebna putanja.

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

Slika za slajd: [`diagrams/dataflow_DF-6.png`](./diagrams/dataflow_DF-6.png)

| # | Tok | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–5, 1' | `Setup`/`Service Control` ili tajmer → `EPG Control` → `I_OttMiddlewareClient` → OTT MW server → keš | `GET EPG` (token), HTTP/JSON, timeout 5 s | **Pri pokretanju** (posle potvrde sesije i liste kanala) i **periodično na svakih 30 min** (`REQ-02`, `TR-SW-09`). Parsiranje JSON-a radi MW, ne UI |
| 6–10 | Presenter → `I_WebControlAPI` → `Event Info Cache` → Presenter → OSD | `GET /api/epg?channel_id=<id>` → `{ channel_id, available, now, next, events }` (`TR-SW-24`) | Banner (`REQ-13`, `REQ-14`) i EPG ekran (`REQ-17`, `REQ-18`) čitaju **keš**, bez mrežnog zahteva pri svakom zap-u |
| B–C | Greška, timeout ili prazan odgovor | keš se ne briše | Pri neuspelom **osvežavanju** ostaje poslednji uspešno preuzet EPG. Samo ako EPG **nijednom** nije preuzet: `available: false` → banner *„Programske informacije nisu dostupne”*, EPG *„Programska šema nije dostupna”* (`TR-SW-09`, `UC-02` A2) |

---

## 9. Kada se šalje `GET CHANNEL KEY`

Ključ se **ne** traži samo pri prvoj prijavi (tada se dobija samo token) i **ne** traži se za svaki segment. `Stream RX` čita `X-Key-Id` iz zaglavlja svakog segmenta, ali to nije zahtev serveru. Zahtev se šalje samo kada je potreban ključ koji MW još nema:

| Okidač | Izvor u specifikaciji | Grana u DF-1 |
| :--- | :--- | :--- |
| Pokretanje Live TV-a (prvi kanal posle prijave / starta) | `REQ-03`, `UC-01` koraci 3 i 5 | A1 |
| Svaka promena kanala (↑/↓, broj, lista, EPG), **uključujući povratak na kanal čiji je ključ ranije pribavljen** — samo za kanal na kome se korisnik zaustavio posle debounce-a 500 ms | `REQ-08`, `REQ-09`, `UC-02` korak 2, `TR-SW-06` | A1 |
| Periodična rotacija: segment nosi novi `X-Key-Id` — dešifrovanje odmah nastavlja keširanim sledećim ključem, a zahtev služi da se dobije **novi sledeći** ključ | `REQ-04`, `TR-SW-05`, `TR-SW-07` | A2 |
| Oporavak posle prekida mreže, kada stari ključ više ne važi | `UC-01` A3, `TR-SW-07`, `NFR-10` | A2 |

**Kada se NE šalje:**
- **Neenkriptovani kanal** (`REQ-05`, `TR-SW-06`) radi u pass-through režimu kroz middleware, bez ključa. Ako se snima, middleware sam generiše slučajni ključ (bez poziva serveru, `TR-SW-10`).
- **Reprodukcija snimka**, online ili offline, koristi `.keys.json` iz sistemske memorije (DF-3).
- **Snimanje** ne traži poseban ključ: `PVR Control` u tabelu upisuje isti ključ koji Live putanja već ima (DF-2).

**Šta se čuva u RAM-u** (`TR-SW-06`, Q-27): server na `GET CHANNEL KEY` vraća **trenutni i sledeći** ključ (ne i ranije). Trenutni služi za dešifrovanje i upis u tabelu ključeva snimka; sledeći se čuva da pri rotaciji ne bi bilo čekanja. **Između kanala nema keširanja:** pri promeni kanala oba ključa se brišu, a povratak na prethodni kanal se tretira kao prelazak na novi kanal i uvek šalje `GET CHANNEL KEY` (proverava `TC-08`, korak 3).


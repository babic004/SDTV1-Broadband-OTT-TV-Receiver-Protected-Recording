# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Dataflow / Signal Path dijagrami (objedinjeni + pojedinačni `DF-1`–`DF-6`)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 2.2

---

## 1. Svrha i konvencije

Dokument prikazuje putanje medijskog signala (*Data path*) i komandi/metapodataka (*C&C / Metadata*) na strani potrošnje (*Reception → Processing → Presentation*), u skladu sa **Predavanjem 2 (Slike 4 i 5)** i kodom v1.1. Radi lakšeg snalaženja i ubacivanja u PDF/slajdove dostupni su **jedan objedinjeni dijagram celog sistema** i **šest pojedinačnih dijagrama (`DF-1`–`DF-6`)**:

* **Debela strelica sa brojem (`1`, `2`, …):** **Data** — medijski sadržaj, format i baferi.
* **Isprekidana strelica sa slovom (`A`, `B`, …):** **Metadata / C&C** — ključevi, EPG, komande, SSE događaji.
* **Žuti cilindri:** *Shared memory* / baferi i trajna skladišta (`RAM` / `ext4` disk).
* **Boja bloka:** plava = implementira tim · zelena = biblioteka · narandžasta = simulira tim · crvena = obrada greške (`NoSignal` / `KEY_ERROR`) · siva = HW/OS.

| Dijagram | Scenariji i opseg | Glavna sledljivost | Izvor / slika |
| :--- | :--- | :--- | :--- |
| **Objedinjeni (`dataflow_signal_path`)** | Sve Data (`1`–`8`) i C&C (`A`–`D`) putanje sistema (uklj. ABR i PVR) | `REQ-01`–`76`, `TR-SW-01`–`50`, `NFR-01`–`16` | [`dataflow_signal_path.md`](./diagrams/dataflow_signal_path.md) / [`.png`](./diagrams/dataflow_signal_path.png) |
| **DF-1** | Live TV na zaštićenom kanalu, ABR (`AbrController`), rotacija i greška ključa | `REQ-03`–`07`, `09`, `10`, `14`, `28`, `55`, `72`–`75`; `TR-SW-07`–`12`, `47`–`49` | [`dataflow_DF-1.md`](./diagrams/dataflow_DF-1.md) / [`.png`](./diagrams/dataflow_DF-1.png) |
| **DF-2** | Live TV + paralelno zaštićeno snimanje, `SIGNAL LOST`, pauza, ABR Multi-Period, pragovi diska | `REQ-26`–`32`, `72`, `76`; `TR-SW-15`–`21`, `50` | [`dataflow_DF-2.md`](./diagrams/dataflow_DF-2.md) / [`.png`](./diagrams/dataflow_DF-2.png) |
| **DF-3** | Reprodukcija snimka (online i offline) + nedostajući / neispravan ključ | `REQ-39`–`43`, `76`; `TR-SW-24`–`26`, `43`, `50` | [`dataflow_DF-3.md`](./diagrams/dataflow_DF-3.md) / [`.png`](./diagrams/dataflow_DF-3.png) |
| **DF-4** | Bez-dekripcijsko skraćivanje snimka (`Cut`) | `REQ-48`, `49`; `TR-SW-29`, `50` | [`dataflow_DF-4.md`](./diagrams/dataflow_DF-4.md) / [`.png`](./diagrams/dataflow_DF-4.png) |
| **DF-5** | Komande i metapodaci (C&C / Metadata): prijava, lista, `Kvalitet slike`, `13` SSE događaja | `REQ-01`–`04`, `08`–`22`, `50`–`76`; `TR-SW-01`–`06`, `31`–`42`, `46`, `48`, `49` | [`dataflow_DF-5.md`](./diagrams/dataflow_DF-5.md) / [`.png`](./diagrams/dataflow_DF-5.png) |
| **DF-6** | EPG: dobavljanje sa OTT MW REST servera, keš (`30 min`/`60 s`) i prikaz | `REQ-02`, `14`, `15`, `18`, `19`, `72`; `TR-SW-13`, `31`, `38` | [`dataflow_DF-6.md`](./diagrams/dataflow_DF-6.md) / [`.png`](./diagrams/dataflow_DF-6.png) |

---

## 2. Gde je demux u OTT prijemniku

U broadcast prijemniku **hardverski demux** filtrira TS pakete po PID-u (Predavanje 2). U našem OTT prijemniku klasični TS/PID demux ne postoji, već je uloga raspoređena u skladu sa Predavanjem 2 (*„software demux”*) i Predavanjem 4 (*„OTT commonly stores separate tracks”*):

1. **Razdvajanje na nivou traka — head-end i Shaka Player:** Video (`v1080–v360`) i audio su odvojeni *AdaptationSet*-ovi sa poravnatim `.m4s` segmentima (`2 s`, odluka `AD-08`). Shaka Player `5.3.6` (`abr.enabled = false`) predaje svaki tip u poseban MSE `SourceBuffer`.
2. **Raspakivanje kontejnera — MSE pregledača:** MSE u Chromium-u raspakuje fMP4/CMAF (`moof`/`mdat`) u H.264 AVC i AAC-LC jedinice sa PTS/DTS vremenskim oznakama i predaje ih dekoderima.

**C++ middleware ne demultipleksira.** XOR-128 radi nad celim segmentom (`out[i] = in[i] XOR key[i mod 16]`), pa su segmenti za `LiveReceiver`, `PvrControl` i `SystemCryptoPal` neprozirni binarni blokovi. Jedina provera sadržaja jeste ISO BMFF potpis (`moof`+`mdat`) posle dešifrovanja u `SystemCryptoPal` (`util/mp4::looksLikeMediaSegment`, `TR-SW-09`, `TR-SW-11`, `TR-SW-26`). Titlovi nisu deo zahteva.

---

## 3. Objedinjeni Dataflow / Signal Path dijagram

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
  MWC <-. "B: :8090 REST<br/>/ 13 SSE" .-> UI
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

Slika za PDF / slajdove: [`diagrams/dataflow_signal_path.png`](./diagrams/dataflow_signal_path.png) ([`.svg`](./diagrams/dataflow_signal_path.svg)).

---

## 4. Tabela tokova, bafera i izuzetaka (za objedinjeni dijagram)

### 4.1 Pregled putanja (`1`–`8` Data i `A`–`D` C&C / Metadata)

| Tok | Putanja | Format / protokol | Napomena i obrada grešaka |
| :--- | :--- | :--- | :--- |
| **1** | Head-end (`LinkShaper`) → `LiveReceiver` | HTTP/1.1 `.mpd`, `init-{rep}.mp4`, `{rep}/{n}.m4s` (`2 s`, `v1080–v360`) | Preuzima se `libcurl`-om; za video iznad najnižeg kvaliteta važi `2,5 s` timeout (`TR-SW-48`). `AbrController` meri bajtove/vreme i bira `{rep}` (poštujući `cap_height`). |
| **2** | `LiveReceiver` ↔ `SystemCryptoPal` | `decryptLive()` (XOR-128 + `moof`/`mdat` provera) | Neuspeh (`moof`/`mdat` nedostaje) → `NoSignalWrongKey`, retry `GET key` svake `2 s`; mreža `> 5 s` → `NoSignalNetwork`, retry `0,5 s` (`TR-SW-11`, `TR-SW-12`). |
| **3–4** | `LiveReceiver` → `Live RAM keš (40)` → `:8091` → Shaka/MSE | `HTTP 200` `/media/live/{ch}/{rep}/{n}.m4s`, fMP4 u 2 `SourceBuffer`-a | Keš indeksiran po `(n, rep)`. Shaka (`abr.enabled = false`) traži kvalitet koji odredi MW; zahtev za višim kvalitetom posle ABR pada vraća `404` (`TR-SW-49`). |
| **5** | Shaka/MSE → `VDEC/ADEC` → HDMI/Audio | `YUV` + `PCM` (`Mono`/`Stereo` Web Audio downmix) | A/V sinhronizacija $\le 150\text{ ms}$ (`NFR-11`). |
| **6** | `LiveReceiver` → `PvrControl` + Disk (`ext4`) | `pvrQueue = 16`, `p00x/`, `recording.json`, `writeDurable` | Šifrovani segmenti se ne dekriptuju pri snimanju (`CH4` dobija lokalni ključ `key_id < 0`); `NoSignal` pokreće `slate_` nit (`2 s` crni segment); promena kanala/ABR kvaliteta/pauza otvara novi `p00x` (`TR-SW-16`–`20`, `TR-SW-50`). `Copy`/`Cut` rade direktno na enkriptovanom disku (`TR-SW-28`, `TR-SW-29`). |
| **7–8** | Disk + `SystemCryptoPal` → `:8091` → Shaka/MSE | `.keys.json` (`0600`) + `/media/playback/{id}/p00x/*.m4s` | Offline i online reprodukcija bez head-end-a; nedostajući ili neispravan `.keys.json` → HTTP `403` + SSE `KEY_ERROR` (`TR-SW-24`–`26`). |
| **A–D** | OTT MW REST ↔ `MW Kontrolni moduli` / `RX` ↔ `UI` | `:8080` JSON+Bearer, `:8090` REST + `13` SSE događaja | `C&C` i `Metadata` potpuno odvojeni od `:8091` Data putanje. EPG se kešira `24 h` (`30 min` / `60 s` retry); `QUALITY_CHANGED` pokreće `selectVariantTrack` i `#notice` na `3000 ms`, `REC_SPACE_LOW` prikazuje `6 s` upozorenje, `SCHEDULE_END_REMINDER` otvara `ExtendDialog`. |

### 4.2 Baferi i zaštite u putanji signala

| Bafer / ograničenje | Veličina / prag | Uloga |
| :--- | :--- | :--- |
| `LiveReceiver` RAM keš | `40` segmenata `(n, rep)` | Besprekidno napajanje `:8091` i brza promena ABR kvaliteta bez ponovnog skidanja istog segmenta |
| `PvrControl::pvrQueue` | `16` elemenata (`~32 s`) | Producer–Consumer odvajanje sporog `fsync` diska od Live toka (`NFR-10`, `TR-SW-15`) |
| Pragovi slobodnog prostora | `500 MB` stop / `60 min` upozorenje (`StoragePal`) | Upozorenje (`REC_SPACE_LOW`) kad oprezna `1080p` procena padne ispod `60 min` uz nastavak; stop (`507` / `REC_DISK_LOW`) ispod `500 MB` (`NFR-13`) |
| Izolacija ključeva | `sys_mem/keys/` (`0700`/`0600`) | Ključevi za Live žive samo u RAM-u sesije, a za snimke isključivo u `SystemCryptoPal` (`NFR-07`) |

---

## 5. DF-1 — Live TV na zaštićenom kanalu, ABR, rotacija ključa i pogrešan ključ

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

Slika za slajd: [`diagrams/dataflow_DF-1.png`](./diagrams/dataflow_DF-1.png) ([`.svg`](./diagrams/dataflow_DF-1.svg)).

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 1 | Head-end (`headend.py` + `LinkShaper`) → `LiveReceiver` | HTTP/1.1 GET (`libcurl`, `5000 ms` opšti / `2500 ms` ABR video timeout); MPD (`v1080–v360`), `init-{rep}.mp4`, `{rep}/{n}.m4s` | Start od `liveEdge - 3` (`6 s`); pri zaostajanju `> 10` segmenata preskok napred (`TR-SW-07`). `AbrController` spušta kvalitet odmah pri sporom/nedovoljnom segmentu i podiže oprezno posle `3` stabilna (`TR-SW-48`). |
| 2–3 | `LiveReceiver` → `SystemCryptoPal` → RAM keš (`40`) | Enkriptovani `.m4s` + 16 B ključ → dešifrovan fMP4 (`moof`+`mdat` OK) | RAM keš `kCacheSegments = 40` indeksiran po `(n, rep)` u aktivnoj `Session` (bez deljenog keša ključeva između kanala, `TR-SW-08`, `TR-SW-09`). |
| 4 | RAM keš / `LocalMediaStream (:8091)` → Shaka Player `5.3.6` | Lokalni multi-rep MPD, `init-{rep}.mp4` i `{rep}/{n}.m4s` | `:8091` čeka do `1500 ms` ili nudi `404` pri zahtevu za višim kvalitetom posle ABR pada (`TR-SW-49`); Shaka (`abr.enabled=false`) poziva `selectVariantTrack()`. |
| 5–9 | Shaka + Browser MSE → VDEC / ADEC (+ Web Audio) → GPU / zvučnici | fMP4 raspakivanje → H.264 AU / AAC-LC → `YUV 4:2:0` + `RGBA OSD` → HDMI; `PCM` → ALSA/PipeWire | A/V lipsync $\le 150\text{ ms}$ (`NFR-11`); Mono/Stereo downmix preko Web Audio API-ja (`TR-SW-41`). |
| A1, B–D | Kontrola ključeva i ABR granice | `GET /api/v1/channels/{ch}/key` (`Bearer`, `{current, next}`); `setCapHeight()` | Pri startu/zap-u uzimaju se oba ključa; pri rotaciji (`16 s`) `nextKey` se promoviše bez čekanja (`TR-SW-10`). Svi ABR nivoi dele isti `key_id` po `n`. |
| E–F | `NoSignal` / `QUALITY_CHANGED` | `wrong_key` (`2 s` retry) / `network` (`> 5 s`, `0,5 s` retry); `QUALITY_CHANGED` | SSE `QUALITY_CHANGED (network)` prikazuje donje obaveštenje `#notice` na `3000 ms` (`TR-SW-49`); `SIGNAL_RESTORED` nosi trenutni `quality`. |

---

## 6. DF-2 — Live TV, paralelno zaštićeno snimanje i `SIGNAL LOST`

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

Slika za slajd: [`diagrams/dataflow_DF-2.png`](./diagrams/dataflow_DF-2.png) ([`.svg`](./diagrams/dataflow_DF-2.svg)).

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 3a–4a | `LiveReceiver` → RAM keš (`40`) → Live putanja | Kao `DF-1` | Gledanje uživo se ne prekida pokretanjem snimanja (`REQ-26`) |
| 3b–4b | `LiveReceiver` → `pvrQueue (16)` → `PvrControl::writer_` | Isti **enkriptovani** `.m4s` + ključ + metapodaci aktivnog ABR nivoa (`CH4` dobija lokalni ključ `key_id = -1, -2, ...`) | Pri punom redu odbacuje se najstariji segment uz log upozorenja; tokom pauze (`SPACE`) `onLiveSegment()` odbacuje segmente (`TR-SW-15`, `TR-SW-16`) |
| 5–6 | `writer_` / `slate_` → `util/files::writeDurable` → disk | `p00x/init-{video,audio}.mp4` i `p00x/{video,audio}/NNNNNN.m4s` + `fsync` | Segment se upisuje trajno pre ažuriranja indeksa radi otpornosti na `SIGKILL` (`TR-SW-18`, `NFR-09`) |
| 5', B' | `PvrControl::slate_` (`2 s`) → disk i `.keys.json` | ISO BMFF segment bez `sidx`, sa novim `tfdt`/`mfhd` i `key_id = 0` | U stanju `NoSignal` upisuje `"SIGNAL LOST"` sekvencu umesto programa (`TR-SW-20`) |
| A–D | Promena kanala / **ABR kvaliteta** / rotacija / pauza | Novi `<Period>` (`p001/`, ...) sa `init`, `PTO` i `video_rep`/`width`/`height`/`bandwidth` u `recording.json`; `recordSegmentKey()` | Promena ABR kvaliteta otvara nov `Period` sa novim `init-video.mp4` (`TR-SW-50`, `REQ-76`); susedni segmenti istog ključa spajaju se u `.keys.json` (`TR-SW-17`, `TR-SW-19`) |
| E | `StoragePal::freeMegabytes()` | POSIX `statvfs()` (< `60 min` / < `500 MB`) | Ispod `60 min` oprezne `1080p` procene jednom po snimku emituje `REC_SPACE_LOW` (`6 s` toast) uz nastavak snimanja; ispod `500 MB` odbija start sa `507 LOW_SPACE` ili zaustavlja aktivno snimanje razlogom `"disk_low"` uz SSE `REC_DISK_LOW` (`TR-SW-21`, `NFR-13`) |

---

## 7. DF-3 — Reprodukcija snimka (online i offline) i obrada greške ključa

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

Slika za slajd: [`diagrams/dataflow_DF-3.png`](./diagrams/dataflow_DF-3.png) ([`.svg`](./diagrams/dataflow_DF-3.svg)).

| # | Producent → potrošač | Format / protokol | Vlasnik bafera / napomena |
| :--- | :--- | :--- | :--- |
| 1–2, A–B | Disk → `PvrControl` → `SystemCryptoPal` | Enkriptovani `.m4s` + `globalIndex`; `recording.json` (`video_rep`, `width`, `height`, `bandwidth` po periodu); `.keys.json` (`0600`) | **Nema mreže u putanji** (`100%` offline, `TR-SW-24`, `NFR-12`). `playbackManifest()` generiše `<Representation>` po metapodacima svakog perioda (`TR-SW-50`). |
| 3–4, C | `SystemCryptoPal` → `LocalMediaStream (:8091)` → Shaka Player `5.3.6` | HTTP GET statički Multi-Period MPD + `p00x/{video,audio}/NNNNNN.m4s`; dekripcija samo u RAM-u (`HTTP 200`) | Dešifrovani segmenti se ne zapisuju na disk (`NFR-06`); seek `←`/`→` je tačno `±5 s` (GOP `2 s`, `Q-67`, `TR-SW-43`) |
| 5–9 | Shaka + MSE → VDEC / ADEC (+ Web Audio) → GPU / zvučnici | H.264/AAC → `YUV` + `RGBA` → HDMI i ALSA/PipeWire | A/V lipsync $\le 150\text{ ms}$ (`NFR-11`) |
| D–E | Greška ključa | `ERR_KEY_MISSING` ili `ERR_KEY_INVALID` (`moof`/`mdat` ne prolazi) → **HTTP `403`** + 1× SSE `KEY_ERROR` | `PlaybackScreen` zaustavlja plejer i prikazuje: *„Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.”* (`TR-SW-26`, `TR-SW-43`) |

---

## 8. DF-4 — Bez-dekripcijsko skraćivanje snimka (`Cut`)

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

Slika za slajd: [`diagrams/dataflow_DF-4.png`](./diagrams/dataflow_DF-4.png) ([`.svg`](./diagrams/dataflow_DF-4.svg)).

| # | Producent → potrošač | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–3 | `Receiver::cutAsync()` → `PvrControl::cut()` → disk | `POST /api/recordings/{id}/cut` (`202` + `request_id`; `400 INVALID_CUT` za `seconds <= 0` ili $\ge$ ukupno); `fs::remove()` briše odsečene `.m4s` fajlove | Rez je zaokružen na najbližu granicu segmenta od `2 s` (`std::llround`, najmanje `1` segment ostaje); `Cut` radi *in-place* bez dekripcije (`TR-SW-29`, `NFR-06`) |
| A–C | `recording.json` → `PvrControl::cut()` → `atomicWrite` → `recording.json` | Ažurirani `first_local`, `count`, `video_pto`/`audio_pto` (kod `side="start"`), `start_index`, `duration_s` i očuvani ABR atributi (`video_rep`, `width`, `height`, `bandwidth`) | Prazni periodi se uklanjaju; preostali periodi čuvaju tačan DASH `PTO` i parametre rezolucije/bitrate-a (`TR-SW-50`, `NFR-11`) |
| D–F | `.keys.json` → `SystemCryptoPal` (`load`/`saveKeyTable`) → `.keys.json` (`0600`) | Prilagođeni i pomereni `segment_start`/`segment_end` opsezi | Uklanjaju se unosi izvan novog trajanja, ostali se reindeksiraju od `0` |
| G–H | `EventBus` → UI; `ffprobe` (samo u testu) | SSE `OP_DONE {new_duration_s}` / `OP_FAILED`; `ffprobe` | Nezavisna verifikacija (`TC-36`, `NFR-15`) |

---

## 9. DF-5 — Komande i metapodaci (C&C / Metadata)

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 34, "padding": 10, "wrappingWidth": 220, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph APP["APLIKACIJA — Chromium (web/js/)"]
    KB["<b>Tastatura</b><br/>USB HID → KeyboardEvent"]
    RTR["<b>Router + Screens</b><br/>normalizeKey() · ESC korak nazad<br/>500 ms zap · 2 s unos/vol"]
    MOD["<b>Model (model.js)</b><br/>fetch REST · EventSource<br/>dodeljuje request_id"]
    OSD["<b>View / OSD</b><br/>DOM · --font-scale · CSS filter<br/>● REC / ⏸ PAUZA · 3 s ABR notice"]
  end

  subgraph MW["MIDDLEWARE — o03_receiver (C++17)"]
    API["<b>WebControlApi (:8090)</b><br/>REST /api/* · SSE /api/events<br/>200/201 ili 202 + request_id"]
    REC["<b>Receiver</b><br/>session · login · logout · quality<br/>channels · zap · record · schedule"]
    MODS["<b>ServiceControl · Setup · AbrCtrl</b><br/><b>EpgControl · Reminder · PvrControl</b><br/>poslovna logika i stanja"]
    OTTC["<b>OttClient + HttpClient</b><br/>libcurl · Bearer · 5 s / 2,5 s ABR"]
    BUS["<b>EventBus</b><br/>13 SSE tipova događaja"]
  end

  subgraph MEM["SHARED MEMORY — Disk (data_root/state/)"]
    TOK[("<b>session.token</b><br/>chmod 0600")]
    SET[("<b>settings.json</b><br/>last_channel · volume · video.quality<br/>audio · default_location")]
    CHC[("<b>channels_cache.json</b><br/>TTL 30 min")]
    SCH[("<b>schedule.json</b><br/>zakazani i propušteni termini")]
  end

  subgraph EXT["Izvan uređaja (simulirano · :8080)"]
    SRV["<b>OTT MW REST server</b><br/>/api/v1/{auth/login, services,<br/>epg, channels/{ch}/key} · /admin/*"]
  end

  KB -->|"1 · KeyboardEvent"| RTR
  RTR -->|"2 · akcija ekrana"| MOD
  MOD -->|"3 · HTTP REST (JSON)"| API
  API -->|"4 · prosleđivanje"| REC
  REC -->|"5 · obrada po domenu"| MODS
  MODS -->|"6 · HTTP/JSON + Bearer"| OTTC
  OTTC -->|"7 · REST zahtev (5 s)"| SRV
  SRV -->|"8 · HTTP 200 / 401 / 503"| OTTC
  MODS -->|"9a · 0600 token"| TOK
  MODS -->|"9b · merge_patch"| SET
  MODS -->|"9c · saved_at"| CHC
  MODS -->|"9d · atomicWrite"| SCH
  MODS -->|"10 · publish(događaj)"| BUS
  REC -->|"10' · QUALITY / CHANNELS / OP"| BUS
  BUS -->|"11 · event: &lt;IME&gt; + data JSON"| API
  API -->|"12 · SSE push"| MOD
  MOD -->|"13 · provera request_id"| RTR
  RTR -->|"14 · DOM ažuriranje"| OSD

  class RTR,MOD,OSD,API,REC,MODS,OTTC,BUS impl
  class SRV sim
  class KB hw
  class TOK,SET,CHC,SCH buf
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef hw fill:#f5f5f4,stroke:#57534e,stroke-width:1.5px,color:#1c1917
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style MW fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style APP fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
  style MEM fill:#fefce8,stroke:#a16207,stroke-width:1.5px,color:#422006
```

Slika za slajd: [`diagrams/dataflow_DF-5.png`](./diagrams/dataflow_DF-5.png) ([`.svg`](./diagrams/dataflow_DF-5.svg)).

| # | Tok | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–2 | Tastatura → `Router`/`Screens` → `Model` | `KeyboardEvent` → `normalizeKey()` | `Model` generiše rastući `request_id`; `LiveScreen` drži `500 ms` zap debounce (`TR-SW-36`, `TR-SW-37`) |
| 3–5 | `Model` → `WebControlApi (:8090)` → `Receiver` → MW moduli | HTTP/1.1 + JSON (`ThreadPool(16)`); `202 + request_id` za `zap`/`copy`/`cut`, `200`/`201` za ostale komande | Potpuna tabela ruta u [interfaces.md](./interfaces.md) Sek. 4 (`TR-SW-31`, `TR-SW-32`); `PUT /api/settings` `video.quality` odmah postavlja ABR granicu (`TR-SW-40`, `Q-132`) |
| 6–8 | MW moduli → `OttClient` → OTT MW REST server | HTTP/JSON (`libcurl`, timeout `5000 ms`, `Authorization: Bearer`) | Parsiranje JSON-a obavlja C++ MW (`nlohmann/json`), nikad UI (`TR-SW-02`, `TR-SW-04`); `/admin/bandwidth` podešava `LinkShaper` |
| 9a–9d | `Setup` / `Reminder` → `state/` na disku | `atomicWrite`: `session.token` (`0600`), `settings.json` (`video.quality="auto"`), `channels_cache.json`, `schedule.json` | Podešavanja uređaja su zajednička za naloge na uređaju (`A-25`, `TR-SW-05`, `TR-SW-34`) |
| 10–14 | `LiveReceiver`/`PvrControl`/`Reminder`/`Receiver` → `EventBus` → SSE → UI | Svih **13** SSE događaja (`ZAP_READY`, `SIGNAL_LOST`, `SIGNAL_RESTORED`, `QUALITY_CHANGED`, `REC_STATUS`, `REC_DISK_LOW`, `REC_SPACE_LOW`, `KEY_ERROR`, `OP_DONE`, `OP_FAILED`, `SCHEDULE_REMINDER`, `SCHEDULE_END_REMINDER`, `CHANNELS_UPDATED`) | `QUALITY_CHANGED (network)` prikazuje `#notice` na `3000 ms`; `REC_SPACE_LOW` prikazuje `6 s` upozorenje; `SCHEDULE_END_REMINDER` otvara `ExtendDialog`; UI odbacuje zastarele `ZAP_READY` odgovore na osnovu `lastZapRequest` (`TR-SW-32`, `TR-SW-46`, `TR-SW-49`) |

---

## 10. DF-6 — EPG: od OTT MW REST servera do ekrana

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 20, "rankSpacing": 26, "padding": 10, "wrappingWidth": 175, "curve": "basis"}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart LR
  subgraph EXT["Izvan uređaja (:8080)"]
    SRV["<b>OTT MW REST server</b><br/>GET /api/v1/epg (24 h)<br/>blokovi od 15 min<br/>(ISO 8601 + zona)"]
  end

  subgraph PROC["MIDDLEWARE — o03_receiver (C++17)"]
    EPGM["<b>Receiver + EpgControl::run()</b><br/>start/login/refreshChannels<br/>tajmer 30 min (60 s retry)"]
    OTTC["<b>OttClient::epg()</b><br/>libcurl (5 s) · nlohmann/json"]
    CACHE[("<b>EpgControl RAM keš</b><br/>po channel_id:<br/>now · next · events[]")]
    ERR["<b>Neuspeh / zastareo</b><br/>čuva prethodni keš;<br/>bez now → available: false"]
    API["<b>WebControlApi (:8090)</b><br/>GET /api/epg?channel_id=id"]
  end

  subgraph PRES["APLIKACIJA — Chromium (web/js/)"]
    SCREENS["<b>LiveScreen + EpgScreen</b><br/>Banner: zap (5 s) · I (trajno)<br/>EPG (G): 8 kolona · ENTER zap"]
    OSD["<b>View / OSD</b><br/>now + satnica + progress + next<br/>ili poruka nedostupnosti"]
  end

  EPGM -->|"1 · epg()"| OTTC
  OTTC -->|"2 · HTTP GET /epg"| SRV
  SRV -->|"3 · 24 h JSON"| OTTC
  OTTC -->|"4 · epg_ + haveEpg_"| CACHE
  OTTC -.->|"B · greška (60 s retry)"| ERR
  ERR -.->|"C · status"| CACHE
  SCREENS -->|"5 · GET /api/epg"| API
  API -->|"6 · query() (bez mreže)"| CACHE
  CACHE -->|"7 · {available, now, next}"| API
  API -->|"8 · JSON odgovor"| SCREENS
  SCREENS -->|"9 · DOM render"| OSD

  class EPGM,OTTC,API,SCREENS,OSD impl
  class SRV sim
  class CACHE buf
  class ERR err
  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef buf fill:#fef9c3,stroke:#ca8a04,stroke-width:1.5px,color:#422006
  classDef err fill:#fee2e2,stroke:#dc2626,stroke-width:1.5px,color:#450a0a
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:1.5px,stroke-dasharray:6 4,color:#7c2d12
  style PROC fill:#f8fafc,stroke:#475569,stroke-width:1.5px,color:#0f172a
  style PRES fill:#f0fdf4,stroke:#15803d,stroke-width:1.5px,color:#14532d
```

Slika za slajd: [`diagrams/dataflow_DF-6.png`](./diagrams/dataflow_DF-6.png) ([`.svg`](./diagrams/dataflow_DF-6.svg)).

| # | Producent → potrošač | Format / protokol | Napomena |
| :--- | :--- | :--- | :--- |
| 1–4 | `Receiver`/`EpgControl` → `OttClient::epg()` → OTT MW server → RAM keš | `GET /api/v1/epg` (`Authorization: Bearer`, `5000 ms` timeout, `24 h` u blokovima od `15 min`) | Osvežavanje pri startu/prijavi/dodavanju kanala, zatim na **`30 min`**, odnosno na **`60 s`** pri neuspehu dok se keš ne napuni (`TR-SW-13`, `TR-SW-14`) |
| 5–9 | `LiveScreen`/`EpgScreen` → `WebControlApi` → `EpgControl::query()` → OSD | `GET /api/epg?channel_id=<id>` → `{ channel_id, available, now, next, events }` | UI nikad ne izaziva `GET /api/v1/epg` ka head-end-u pri zapping-u ni otvaranju Info Bannera/EPG-a (`TR-SW-13`, `TR-SW-38`) |
| B–C | Greška, timeout ili zastareli podaci | Zadržava se poslednji uspešan keš; ako nijednom nije preuzet ili nema emisije za tekuće vreme → `available: false` | Info Banner prikazuje *„Programske informacije nisu dostupne”* (`REQ-15`); posle zap-a sam se gasi za `5 s`, dok na `I` ostaje otvoren do ponovnog `I` ili `ESC` (`A-53`, `TR-SW-38`) |

---

## 11. Kada se šalje `GET /api/v1/channels/{channel_id}/key`

Zahtev `GET CHANNEL KEY` **ne** šalje se pri prijavi i **ne** šalje se za svaki `.m4s` segment (`LiveReceiver::fetchSegment()` samo čita zaglavlje `X-Key-Id` iz odgovora segmenta). Poziva se isključivo iz `LiveReceiver`:

| Okidač | Izvor u specifikaciji | Grana u DF-1 |
| :--- | :--- | :--- |
| Pokretanje Live TV-a (prvi kanal posle prijave/starta) | `REQ-03`, `UC-01`, `TR-SW-07`, `TR-SW-09` | A1, B–D |
| Svaka promena kanala (`↑`/`↓`, broj, lista, EPG), uključujući povratak na prethodni kanal — tek po isteku `500 ms` debounce-a | `REQ-09`, `REQ-10`, `UC-02`, `TR-SW-09`, `TR-SW-37` | A1, B–D |
| Periodična rotacija ključa (`16 s` / `8` segmenata): `nextKey` se promoviše bez čekanja, a zahtev dovlači **novi sledeći** ključ | `REQ-03`, `REQ-28`, `TR-SW-10`, `NFR-10` | A2, B–D |
| Oporavak posle prekida mreže (`NoSignalNetwork` → povratak) ako `X-Key-Id` nije među ključevima sesije | `REQ-06`, `UC-01` A3, `TR-SW-12`, `NFR-10` | A2, B–D |
| Pogrešan ključ (`POST /admin/corrupt-key`): provera `moof`/`mdat` ne prolazi → ponovni `GET CHANNEL KEY` na svake **`2 s`** | `REQ-03`, `REQ-28`, `TR-SW-11`, `TC-49` | E, B–D |

**Kada se NE šalje:**
* **Neenkriptovani kanal (`CH4`):** `encrypted=false` ili `key_id=0` u Live TV putanji ne traži ključ (`REQ-04`, `TR-SW-09`). Pri snimanju `PvrControl` lokalno generiše slučajan 128-bitni ključ sa `key_id < 0` (`TR-SW-16`).
* **Promena ABR kvaliteta na istom kanalu:** svi ABR nivoi (`v1080–v360`) dele isti `key_id` po indeksu segmenta `n` (`TR-SW-47`).
* **Reprodukcija snimka (online i offline):** `SystemCryptoPal::decryptRecordingSegment()` čita isključivo `./sys_mem/keys/<recording_id>.keys.json` (DF-3, `TR-SW-25`).
* **Snimanje zaštićenog kanala:** `PvrControl` u `.keys.json` upisuje isti ključ koji `LiveReceiver` već poseduje za aktivni segment (DF-2, `TR-SW-15`, `TR-SW-17`).

---

## 12. Sledljivost dokumenta

Obuhvaćeni opsezi: `REQ-01`–`REQ-76`, `TR-SW-01`–`TR-SW-50` (`48` implementiranih u v1.1; planirani `TR-SW-44`–`TR-SW-45` za `REQ-23`–`25` nisu deo toka v1.1) i `NFR-01`–`NFR-16` (vidi [traceability-matrix.md](./traceability-matrix.md) v1.8).

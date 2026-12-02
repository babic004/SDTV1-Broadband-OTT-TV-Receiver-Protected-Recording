# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Specifikacija dizajna — arhitektura softverskog steka (*Architecture Design*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.4

---

## 1. Svrha i obim dokumenta

Ovaj dokument definiše arhitekturu softverskog steka za projekat **O03** (*Linux + Web*), usklađenu sa implementiranim kodom (v1.1), dokumentom [TR-SW.md](./TR-SW.md) (v4.2) i nastavnim principima iz predavanja:

* **Predavanje 5:** host SW stek (*Drivers/HAL → Platform/PAL/OS → Middleware/AL → Applications*), Slika 3;
* **Predavanje 6:** HAL/PAL, SDK-ovi, Producer–Consumer obrazac, wrapper/glue sloj;
* **Predavanje 7:** unutrašnja struktura DTV middleware-a (Comedia: API/MAL → MW core → CHAL glue).

**Sadržaj ove verzije:**
1. mapiranje blokova iz predavanja na stvarne module projekta O03 (Sekcija 2);
2. blok dijagram po slojevima HAL / PAL / AL (Sekcija 3);
3. opis slojeva i modula, uz oznaku *implementirano / biblioteka / simulirano / ne postoji u OTT-u* (Sekcija 4);
4. procesi, niti i lokacije podataka (Sekcija 5);
5. interfejsi između slojeva (Sekcija 6);
6. primeri call stack-a kroz slojeve po stvarnim pozivima iz koda (Sekcija 7);
7. arhitektonske odluke (Sekcija 8);
8. sledljivost blokova ka zahtevima `TR-SW-01`–`TR-SW-50`, `REQ-01`–`REQ-76` i `NFR-01`–`NFR-16` (Sekcija 9).

**Dataflow / signal path dijagrami** (objedinjeni + `DF-1`–`DF-6`) nalaze se u [dataflow_signal_path.md](./dataflow_signal_path.md) (v2.2). UML sekvence i dijagrami stanja (objedinjeni + `SEQ-1`–`SEQ-8`, `ST-1`–`ST-3`): [sequence_state_diagrams.md](./sequence_state_diagrams.md) (v2.2); ugovori interfejsa: [interfaces.md](./interfaces.md) (v0.7).

---

## 2. Polazni model iz predavanja i prilagođenje za O03

Predavanje 5 definiše opšti host SW stek medijskog uređaja i pitanje na koje svaki sloj odgovara:

| Sloj | Pitanje sloja (Pred. 5) | Blokovi iz predavanja (Slika 3) |
| :--- | :--- | :--- |
| **Applications** | — (komunikacija sa korisnikom) | Live TV App, VoD App, Netflix, ExoPlayer… |
| **Middleware / AL** | *Šta aplikacija, odnosno korisnik, želi?* | Application runtime, DTV Middleware (TIF, Comedia, **OTT client**), Media Player, UI Frameworks |
| **Platform / PAL / OS** | *Šta programer želi?* | OS in the small, Common libraries, DTV SDK, A/V SDKs, CA SDK, Other SDKs |
| **Drivers / HAL** | *Šta hardver može?* | TUNER, DEMUX, CAS, VDEC, ADEC, GPU, HMI, Other, ACCEL |

Naš prijemnik je **čist Broadband OTT prijemnik** u varijanti **Linux + Web**. Stvarni moduli implementirani u `web/js/` i `middleware/src/` mapiraju se na model iz predavanja na sledeći način:

| Blok iz predavanja | Stvarni blok u O03 | Status |
| :--- | :--- | :--- |
| Live TV App | **Live TV Web App** (`web/js/`: `App`, `Router`, `Model`, `screens/*.js`, MVP) | Implementirano |
| Application runtime (WebOS, Teatro…) | **Chromium / Chrome u kiosk režimu** (`--kiosk`, odvojen profil — „Linux + Web” model iz Pred. 5) | Biblioteka / dato |
| UI Frameworks | HTML5/CSS3/DOM (vanilla JS, bez dodatnih framework-a) | Dato (pregledač) |
| Media Player | **Shaka Player `5.3.6` (`abr.enabled=false`, `selectVariantTrack`) + `<video>` / MSE + Web Audio API (`Player`)** | Biblioteka (+ `Player` omotač) |
| DTV Middleware / OTT client | **OTT Client Middleware — C++17 servis (`o03_receiver` / `o03_core`)** | Implementirano |
| — Comedia API / MAL | `WebControlApi` (`I_WebControlAPI`: REST `:8090` + SSE `/api/events`) i `LocalMediaStream` (`I_LocalMediaStream`: `:8091` `/media/...`) | Implementirano |
| — Scan Control + SList | `ServiceControl` (lista kanala preko `GET /api/v1/services`, osvežavanje i mapiranje broj ↔ `channel_id`; bez RF skeniranja) | Implementirano |
| — Player Control + Xserv (Route) | `Receiver` (orkestrator sesija i ruta) + `LiveReceiver` (`Stream RX`, RAM keš `(n, rep)` od 40 segmenata, dekripcija i oporavak signala) + `AbrController` (EWMA procena propusnosti, izbor kvaliteta i ručna gornja granica) | Implementirano |
| — EPG Control + Event Info DB | `EpgControl` (keš 24 h rasporeda, osvežavanje na `30 min` / `60 s`) | Implementirano |
| — Reminder Control | `Reminder` (1 s tajmer, ±60 s podsetnici, 5 pravila validacije, `extend()`, propušteni termini) | Implementirano (proširenje) |
| — PVR Control | `PvrControl` (`pvrQueue = 16`, `writer_` i `slate_` niti, Multi-Period ABR/zapping/pauza, `playbackManifest`/`playbackSegment`, Copy/Cut/Delete) | Implementirano |
| — Setup | `Setup` (`session.token`, `settings.json` uređaja, `channels_cache.json` TTL 30 min) | Implementirano |
| — Table (PSI/SI parser) | `OttClient` + `nlohmann/json` + regex MPD parser u `LiveReceiver` (`availabilityStartTime`, kodeci) | Implementirano (+ `nlohmann/json`) |
| — CHAL / TDAL (glue) | **Glue / wrapper sloj:** `SystemCryptoPal` (`I_SystemCryptoPAL`), `StoragePal` (`I_StoragePAL`), `HttpClient` (`I_HttpClient`), `util/{files,mp4,config,log}` | Implementirano |
| OS in the small | Linux (`Ubuntu 24.04.5 LTS`): procesi, C++17 STL niti, POSIX fajlovi, soketi, tajmeri | Dato |
| Common libraries | TCP/IP stek, `libcurl`, OpenSSL, `nlohmann/json`, `cpp-httplib` (`ThreadPool(16)`), GoogleTest/CTest, Blink/V8, Mesa/OpenGL | Biblioteka |
| A/V SDKs | Medijski stek pregledača: **MSE** (raspakivanje fMP4/CMAF `moof`/`mdat` u H.264/AAC kadrove) + ugrađeni dekoderi + Web Audio API; `FFmpeg`/`ffprobe` samo za pripremu i test-verifikaciju | Biblioteka |
| CA SDK | **`SystemCryptoPal`** (XOR-128 + izolovano skladište `./sys_mem/keys/*.keys.json`, `0700`/`0600`) — zamenjuje CA SDK | Implementirano + **simulirano** skladište |
| DTV SDK (Nexus, RDK) | — | Ne postoji (nema broadcast putanje) |
| TUNER, HW DEMUX, CAS (HAL) | — (nema RF/TS demuxa: head-end šalje odvojene video/audio AdaptationSet-ove, a raspakivanje fMP4 radi MSE u pregledaču — Pred. 2: *„software demux”*, Pred. 4 str. 53) | HW: ne postoji u OTT-u · fMP4 raspakivanje: MSE |
| VDEC / ADEC | VA-API (HW) ili softverski H.264/AAC dekoder pregledača; izlaz zvuka preko ALSA/PipeWire | Dato |
| GPU | DRM/KMS + Mesa; kompozicija `<video>` i OSD sloja → HDMI TX | Dato |
| HMI | USB HID tastatura (`evdev` → `KeyboardEvent`) | Dato |
| Other I/O | NIC (Ethernet/Wi-Fi), blokovski uređaj (`ext4` disk) | Dato |

**Napomena o Predavanju 7:** „Project 2” iz predavanja (Android TV, Cuttlefish, TIF, Comedia) nije ovaj projekat. Od njega preuzimamo samo **raspodelu odgovornosti** unutar DTV middleware-a (API → core → glue). Kod nas je težište na **zaštiti sadržaja, rotaciji ključa, `SIGNAL LOST` oporavku i Multi-Period PVR-u**.

---

## 3. Blok dijagram softverskog steka (HAL / PAL / AL)

### 3.1 Mermaid dijagram

Raspored prati Sliku 3 iz Predavanja 5: slojevi su složeni odozgo nadole (*Applications → Middleware/AL → Platform/PAL → Drivers/HAL*), a ispod je simulirani head-end. Tamne trake označavaju podceline iz Predavanja 7 (*OTT client ≈ DTV middleware*, *glue ≈ CHAL*).
Boja bloka: **plava** = implementira tim · **zelena** = gotova biblioteka / OS · **narandžasta** = simulira tim · **siva isprekidana** = blok iz predavanja koji ne postoji u OTT prijemniku.
Dijagram namerno nema strelica (kao ni Slika 3); putanje podataka i komandi prikazane su u [dataflow_signal_path.md](./dataflow_signal_path.md).

Izvor: [`diagrams/blok_dijagram_HAL_PAL_AL.mmd`](./diagrams/blok_dijagram_HAL_PAL_AL.mmd) · slike za slajdove: [`.png`](./diagrams/blok_dijagram_HAL_PAL_AL.png), [`.svg`](./diagrams/blok_dijagram_HAL_PAL_AL.svg).  
Pregledni (sažeti) dijagram za prezentaciju/brzi pregled: [`blok_dijagram_HAL_PAL_AL_pregled.mmd`](./diagrams/blok_dijagram_HAL_PAL_AL_pregled.mmd) · [`.png`](./diagrams/blok_dijagram_HAL_PAL_AL_pregled.png), [`.svg`](./diagrams/blok_dijagram_HAL_PAL_AL_pregled.svg).

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 14, "rankSpacing": 22, "padding": 14, "subGraphTitleMargin": {"top": 10, "bottom": 16}, "wrappingWidth": 230}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "14px"}}}%%
flowchart TB

subgraph HOST["HOST SW — PC · Ubuntu 24.04.5 LTS (Predavanje 5, Slika 3)"]

  subgraph APP["APPLICATIONS — Live TV Web App (web/js/ · MVP)"]
    v["<b>View</b><br/>OSD ekrani (screens/*.js · DOM/CSS):<br/>Login · Live · Lista · EPG · Snimci · Playback · Settings · Dijalozi"]
    p["<b>Presenter</b><br/>Router · normalizeKey · ESC = korak nazad<br/>Tajmeri 500 ms · 2 s · 3 s ABR · 4 s · 5 s · 250 ms"]
    m["<b>Model</b><br/>model.js: fetch REST<br/>EventSource SSE · request_id"]
  end

  subgraph AL["MIDDLEWARE / AL — Šta korisnik želi?"]
    rt["<b>Application runtime</b><br/>Chromium --kiosk"]
    ui["<b>UI Framework</b><br/>HTML5 · CSS3 · DOM"]
    pl["<b>Media Player (player.js)</b><br/>Shaka 5.3.6 (abr=off) · MSE<br/>selectVariantTrack · Web Audio"]
    ottH["<b>OTT Client Middleware (o03_receiver)</b> — C++17 lokalni servis (≈ DTV Middleware, Pred. 7)"]
    api1["<b>I_WebControlAPI (:8090)</b><br/>REST /api/* · SSE /api/events"]
    api2["<b>I_LocalMediaStream (:8091)</b><br/>/media/live/* · /media/playback/*"]
    rec["<b>Receiver</b><br/>Orkestrator · sesije i rute"]
    svc["<b>ServiceControl</b><br/>Lista kanala · broj ↔ ID"]
    rx["<b>LiveReceiver</b><br/>Stream RX · RAM keš (n, rep) 40"]
    abr["<b>AbrController</b><br/>EWMA 0.5/0.15 · cap_height"]
    pvr["<b>PvrControl</b><br/>pvrQueue 16 · Multi-Period ABR<br/>writer_/slate_ · Copy/Cut/Delete"]
    epg["<b>EpgControl</b><br/>24 h keš · 30 min / 60 s"]
    rem["<b>Reminder</b><br/>1 s nadzor · ±60 s podsetnici · extend"]
    setup["<b>Setup</b><br/>session.token · settings.json · cache"]
    ottc["<b>OttClient</b><br/>REST / MPD · libcurl"]
    bus["<b>EventBus</b><br/>Observer → 13 SSE događaja"]
  end

  subgraph PAL["PLATFORM / PAL / OS — Šta programer želi? (Glue sloj ≈ Comedia CHAL)"]
    crypto["<b>SystemCryptoPal</b><br/>XOR-128 · decryptLive/Recording<br/>.keys.json · ERR_KEY_*"]
    store["<b>StoragePal</b><br/>weakly_canonical · statvfs 500 MB<br/>directorySize"]
    httpw["<b>HttpClient</b><br/>libcurl · 5 s / 2,5 s ABR · Bearer"]
    util["<b>Util / OS wrapper</b><br/>files (atomicWrite/writeDurable)<br/>mp4 (moof/tfdt/mfhd/sidx) · C++17 niti"]
    os["<b>OS in the small</b><br/>Linux: procesi, niti<br/>fajlovi, soketi"]
    common["<b>Common libs</b><br/>TCP/IP · libcurl · OpenSSL<br/>nlohmann/json · cpp-httplib (ThreadPool 16)<br/>Blink/V8 · Mesa"]
    av["<b>A/V SDK (pregledač)</b><br/>MSE · fMP4/CMAF raspakivanje<br/>H.264 / AAC · Web Audio"]
    ca["<b>CA SDK ⇒ kripto modul</b><br/>izolovana sistemska memorija<br/>./sys_mem/keys/ (0700/0600)"]
    dtv["<b>DTV SDK</b><br/>ne postoji"]
  end

  subgraph HAL["DRIVERS / HAL — Šta hardver može? (Linux kernel: open · close · ioctl · read · write)"]
    nic["<b>NIC</b><br/>Ethernet / Wi-Fi"]
    disk["<b>Disk</b><br/>ext4"]
    vdec["<b>VDEC</b><br/>VA-API / SW"]
    adec["<b>ADEC</b><br/>ALSA / PipeWire"]
    gpu["<b>GPU</b><br/>DRM/KMS → HDMI"]
    hmi["<b>HMI</b><br/>USB tastatura"]
    na["<b>TUNER · HW DEMUX · CAS</b><br/>ne postoje u OTT-u"]
  end

end

  subgraph EXT["IZVAN UREĐAJA — Simulirani Head-end (headend/headend.py · HTTP/1.1 pull)"]
    srv["<b>OTT MW REST server</b><br/>/api/v1/{auth/login, services,<br/>epg, channels/{ch}/key} · /admin/*"]
    he["<b>DASH head-end · LinkShaper</b><br/>ABR v1080–v360 · CH1–CH3 XOR-128 · CH4"]
    pub[("<b>Mediji CH1–CH4 (+ yt_dl.py)</b><br/>lokalni disk head-end-a<br/>FFmpeg ABR 1080p–360p · 2 s segmenti")]
  end

  subgraph LEG["Legenda — boja bloka označava poreklo komponente"]
    l1["Implementira tim"]
    l2["Biblioteka / OS"]
    l3["Simulira tim"]
    l4["Ne postoji u OTT-u"]
  end

  %% Nevidljive veze (~~~) samo raspoređuju redove odozgo nadole radi preglednog odnosa stranica.
  v & p & m ~~~ rt & ui & pl
  rt & ui & pl ~~~ ottH
  ottH ~~~ api1 & api2
  api1 & api2 ~~~ rec & svc & rx & abr & pvr
  rec & svc & rx & abr & pvr ~~~ epg & rem & setup & ottc & bus
  epg & rem & setup & ottc & bus ~~~ crypto & store & httpw & util
  crypto & store & httpw & util ~~~ os & common & av & ca & dtv
  os & common & av & ca & dtv ~~~ nic & disk & vdec & adec
  nic & disk & vdec & adec ~~~ gpu & hmi & na
  gpu & hmi & na ~~~ srv & he & pub
  srv & he & pub ~~~ l1 & l2 & l3 & l4

  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef api fill:#93c5fd,stroke:#1d4ed8,stroke-width:2px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef na fill:#f3f4f6,stroke:#9ca3af,stroke-width:1px,color:#6b7280,stroke-dasharray:5 4
  classDef band fill:#1e3a8a,stroke:#1e3a8a,color:#ffffff

  class v,p,m,rec,svc,rx,abr,pvr,epg,rem,setup,ottc,bus,crypto,store,httpw,util,l1 impl
  class api1,api2 api
  class rt,ui,pl,os,common,av,nic,disk,vdec,adec,gpu,hmi,l2 lib
  class srv,he,pub,ca,l3 sim
  class dtv,na,l4 na
  class ottH band

  style HOST fill:#ffffff,stroke:#0f172a,stroke-width:2.5px,color:#0f172a
  style APP fill:#eef2ff,stroke:#4338ca,stroke-width:2px,color:#1e1b4b
  style AL fill:#f0f9ff,stroke:#0369a1,stroke-width:2px,color:#0c4a6e
  style PAL fill:#f0fdf4,stroke:#15803d,stroke-width:2px,color:#14532d
  style HAL fill:#fafaf9,stroke:#57534e,stroke-width:2px,color:#1c1917
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:2px,stroke-dasharray:6 4,color:#7c2d12
  style LEG fill:#ffffff,stroke:#d1d5db,stroke-width:1px,color:#374151
```

### 3.2 Pojednostavljena verzija (za slajd i čitanje u terminalu)

Raspored prati Sliku 3 iz Predavanja 5. `[I]` = implementirano · `[B]` = biblioteka/OS · `[S]` = simulirano · `[—]` = ne postoji u OTT-u.

```text
┌────────────────────────────────────────────────────────────────────────────────────────┐
│ APPLICATIONS — Live TV Web App (web/js/)                                               │
│  [I] View: screens/*.js (DOM/CSS) │ Presenter: Router + normalizeKey + tajmeri         │
│                                   │ Model: fetch REST + EventSource SSE + request_id   │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ MIDDLEWARE / AL                                         „Šta korisnik želi?”           │
│  [B] App runtime:      [B] UI framework:   [B] Media Player (player.js):               │
│      Chromium --kiosk      HTML5/CSS3/DOM      Shaka 5.3.6 (abr=off) + Web Audio       │
│ ┌────────────────────────────────────────────────────────────────────────────────────┐ │
│ │ [I] OTT Client Middleware (o03_receiver, C++17)                                    │ │
│ │  MW API:  WebControlApi (:8090 REST + SSE) │ LocalMediaStream (:8091 /media/*)     │ │
│ │  MW core: Receiver (orkestrator) │ ServiceControl │ LiveReceiver (keš (n, rep) 40) │ │
│ │           AbrController (EWMA 0.5/0.15, cap_height) │ PvrControl (Multi-Period ABR)│ │
│ │           EpgControl (24 h, 30 min/60 s) │ Reminder (1 s, ±60 s, extend)             │ │
│ │           Setup (token/settings/cache) │ OttClient │ EventBus (13 SSE događaja)    │ │
│ └────────────────────────────────────────────────────────────────────────────────────┘ │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ PLATFORM / PAL / OS                                     „Šta programer želi?”          │
│  [I] Glue/wrapper (≈ CHAL): SystemCryptoPal │ StoragePal (weakly_canonical, statvfs)   │
│                             HttpClient (libcurl 5s/2.5s) │ Util (files/mp4/config/log) │
│  [B] OS in the small (Linux)  [B] Common libs (TCP/IP, libcurl, OpenSSL, nlohmann_json │
│                                   cpp-httplib ThreadPool(16), Blink/V8, Mesa/OpenGL)   │
│  [B] A/V SDK (MSE fMP4 raspakivanje, H.264/AAC)  [I+S] CA SDK ⇒ ./sys_mem/keys/ (0700) │
│  [—] DTV SDK                                                                           │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ DRIVERS / HAL (Linux kernel)                            „Šta hardver može?”            │
│  [B] NIC │ Disk (ext4) │ VDEC (VA-API/SW) │ ADEC (ALSA/PipeWire) │ GPU (DRM/KMS→HDMI)  │
│      HMI (USB HID tastatura)                [—] TUNER │ HW DEMUX │ CAS                 │
└────────────────────────────────────────────────────────────────────────────────────────┘
        ▲  HTTP/JSON (C&C, Metadata)          ▲  HTTP .mpd/.m4s (ABR v1080–v360, XOR-128)
┌───────┴───────────────────────────┐   ┌─────┴──────────────────────────────────┐
│ [S] OTT MW REST server            │   │ [S] DASH head-end · LinkShaper         │
│     /api/v1/{login,services,      │   │     (headend.py, XOR-128, X-Key-Id)    │
│     epg,channels/{ch}/key},/admin │   │ [S] Mediji CH1–CH4 (+ yt_dl.py ABR)    │
└───────────────────────────────────┘   └────────────────────────────────────────┘
```

---

## 4. Opis slojeva i modula

### 4.1 Applications — Live TV Web App (`web/js/`)

Prema Predavanju 5, aplikacija komunicira sa korisnikom i ne sadrži kriptografiju, pristup disku ni parsiranje medijskog toka (`TR-SW.md` Sek. 4, `TR-SW-36`).

| Komponenta | Stvarni fajl / klasa | Odgovornost |
| :--- | :--- | :--- |
| **`App` + `Router` + `normalizeKey`** | `main.js`, `router.js`, `ui.js` | Upravlja stekom aktivnih ekrana; `normalizeKey()` prosleđuje tastere gornjem ekranu (`ESC` = tačno jedan korak nazad, `REQ-20`); globalni indikator `● REC` / `⏸ PAUZA`; donje `#notice` obaveštenje (`3000 ms` pri ABR padu zbog mreže) i `REC_SPACE_LOW` upozorenje (`6000 ms`); unos teksta u fokusiranim poljima ne okida prečice (`REQ-22`). |
| **`Screens` (Presenter + View)** | `screens/{login,live,channel_list,epg,recordings,playback,settings,dialogs}.js` | `LoginScreen`, `LiveScreen` (`500 ms` zap debounce, `2 s` numerički unos i volume OSD, `5 s` automatski Banner sa oznakom kvaliteta ili trajno na `I` po `A-53`), `ChannelListScreen`, `EpgScreen`, `RecordingsScreen` + `RecordingMenu` + `CutDialog`, `PlaybackScreen` (`4 s` OSD, `250 ms` seek ponavljanje), `SettingsScreen` (Video uključuje `Kvalitet slike`, `Q-132`) + `ScheduledList` (datumi preko ponoći, `● snima se` + `ENTER` → produženje), `ConfirmDialog`, `FormDialog`, `SaveDialog`, `ReminderDialog`, `ExtendDialog`. |
| **`Model`** | `model.js` | `fetch` ka `:8090` (`I_WebControlAPI`), `EventSource('/api/events')` SSE pretplata (`13` događaja uključujući `QUALITY_CHANGED`, `REC_SPACE_LOW`, `SCHEDULE_END_REMINDER`), dodela rastućeg `request_id`. |
| **`Player`** | `player.js` | Omotač oko Shaka Player `5.3.6` (`abr: { enabled: false }`, početni `abr.restrictions` po visini iz MW-a, `inaccurateManifestTolerance: 0`), `loadToken`, `setVideoHeight()` (`selectVariantTrack(…, false)` bez brisanja bafera) i Web Audio API (`AudioContext`, `ChannelSplitterNode`, `GainNode`, `ChannelMergerNode`) za `Mono`/`Stereo` downmix (`TR-SW-36`, `TR-SW-41`, `TR-SW-49`). |

**MVP — problem i mesto u rešenju:** Bez MVP razdvajanja logika tajmera, navigacije i API poziva bila bi pomešana sa DOM/CSS kodom. U rešenju `Model` (`model.js` + `player.js`) kapsulira komunikaciju sa middleware-om, ekrani (`screens/*.js`) drže prezentacionu logiku i tajmere, a `ui.js`/DOM elementi iscrtavaju stanje.

### 4.2 Middleware / AL

**Web runtime (proces pregledača):**
* **Chromium (`--kiosk`):** izolovan web proces — pad aplikacije ne prekida rad C++17 middleware servisa ni aktivnog snimanja.
* **Shaka Player `5.3.6` (`abr.enabled = false`) + MSE:** učitava lokalne `.mpd` manifeste sa `127.0.0.1:8091`, nikad ne dobija ključeve, kvalitet prebacuje isključivo po komandi middleware-a (`QUALITY_CHANGED`) i predaje odvojene video/audio `.m4s` segmente u dva `SourceBuffer`-a.

**OTT Client Middleware (`o03_receiver` / `o03_core`, C++17):**

| Modul | Stvarna klasa / fajl | Odgovornost | Glavni TR-SW |
| :--- | :--- | :--- | :--- |
| **`WebControlApi`** | `api/web_control_api.cpp` | `cpp-httplib` REST (`:8090`): `/api/session`, `/api/auth/{login,logout}`, `/api/channels`, `/api/channels/refresh`, `/api/zap`, `/api/epg`, `/api/status` (uklj. `live.quality`), `/api/record/{start,pause,resume,stop,save}`, `/api/recordings` (`/{play,copy,cut}`), `/api/settings`, `/api/storage`, `/api/schedule` (`/{id}/extend`, `/{id}/decision`) i SSE `/api/events` (svih `13` događaja). | `TR-SW-31`, `TR-SW-33`, `TR-SW-46` |
| **`LocalMediaStream`** | `api/local_media_stream.cpp` | `cpp-httplib` medijski server (`:8091`, CORS `http://127.0.0.1:8090`) za `/media/live/{ch}/init-{rep}.mp4`, `/media/live/{ch}/{rep}/{n}.m4s` i `/media/playback/{id}/...`; potpuno odvojen od komandnog API-ja. | `TR-SW-08`, `TR-SW-24`, `TR-SW-47` |
| **`Receiver`** | `mw/receiver.cpp` | Glavni orkestrator sesije, prijave/odjave, kanala (`loadChannels`, `refreshChannels`), zapping-a, pokretanja/zaustavljanja PVR-a, `copyAsync`/`cutAsync`, podešavanja (`applyQualitySetting` → `video.quality`) i zakazanih snimanja (`startScheduled`/`stopScheduled`/`scheduleExtend`). | `TR-SW-02`–`06`, `TR-SW-14`, `TR-SW-28`, `TR-SW-29`, `TR-SW-32`, `TR-SW-33`, `TR-SW-40`, `TR-SW-46` |
| **`ServiceControl`** | `mw/service_control.cpp` | Čuva aktivnu listu kanala u RAM-u (`findById`, `findByNumber`), mapira brojeve kanala za numerički unos i listu. | `TR-SW-04`, `TR-SW-14` |
| **`LiveReceiver`** | `mw/live_receiver.cpp` | `Stream RX` Producer: preuzima multi-rep MPD i `init-{rep}.mp4`, traži ključeve (`refreshKeys`/`keyFor` bez keširanja između kanala), koristi `2,5 s` timeout za video iznad najnižeg nivoa, dekriptuje u letu (`moof`/`mdat`), puni `(n, rep)` RAM keš (`kCacheSegments = 40`), emituje `QUALITY_CHANGED` i `quality` u `ZAP_READY`/`SIGNAL_RESTORED`, detektuje `NoSignalNetwork` (`5 s` / `0,5 s` retry) i `NoSignalWrongKey` (`2 s` retry), grana segmente u `LiveSegmentSink`. | `TR-SW-07`–`TR-SW-12`, `TR-SW-15`, `TR-SW-47`–`49` |
| **`AbrController`** | `mw/abr_controller.cpp` | Centralizovani ABR odlučilac u MW: brza (`alphaFast = 0.5`) i spora (`alphaSlow = 0.15`) EWMA procena propusnosti uz `safety = 0.85`; hitan pad na spor (`slowRatio = 0.8`) ili nedovoljan segment (uključujući prvi spor segment bez procene), oprezan rast za `1` nivo posle `3` stabilna segmenta (`upFactor = 1.3`), i ručna gornja granica (`setCapHeight`). | `TR-SW-48`, `TR-SW-49` |
| **`PvrControl`** | `mw/pvr_control.cpp` | Implementira `LiveSegmentSink` (`pvrQueue = 16`), niti `writer_` i `slate_` (`2 s` `SIGNAL LOST`), lokalno šifrovanje nekriptovanih kanala (`key_id < 0`), Multi-Period strukturu (`p000/`.. pri zap-u, pauzi, `SIGNAL LOST` i promeni ABR kvaliteta + `video_rep`/`width`/`height`/`bandwidth` u `recording.json`), kvotu `500 MB` i rano upozorenje `< 60 min` (`REC_SPACE_LOW`), `openPlayback`/`playbackManifest`/`playbackSegment`, `copy`/`cut`/`remove`/`storageStats`. | `TR-SW-15`–`TR-SW-26`, `TR-SW-28`–`TR-SW-30`, `TR-SW-33`, `TR-SW-50` |
| **`EpgControl`** | `mw/epg_control.cpp` | Pozadinska nit za `GET /api/v1/epg` (`30 min` osvežavanje / `60 s` retry pri neuspehu), proračun `now`/`next`/`events`/`available` iz RAM keša. | `TR-SW-13` |
| **`Reminder`** | `mw/reminder.cpp` | Perzistencija `state/schedule.json`, 5 pravila validacije, `1 s` radna nit za `±60 s` `SCHEDULE_REMINDER` / `SCHEDULE_END_REMINDER`, start/stop/produženje (`extend()`) zakazanog snimanja, evidencija propuštenih termina (`takeMissed`). | `TR-SW-34`, `TR-SW-35`, `TR-SW-46` |
| **`Setup`** | `mw/setup.cpp` | Čitanje/upis `state/session.token` (`0600`), jedinstvena podešavanja uređaja `state/settings.json` (`merge_patch`, podrazumevano `video.quality = "auto"`), 30-minutni `state/channels_cache.json`. | `TR-SW-02`–`TR-SW-06`, `TR-SW-40` |
| **`OttClient`** | `mw/ott_client.cpp` | `I_OttMiddlewareClient`: REST pozivi ka head-end-u (`login`, `services`, `epg`, `channelKeys`) i preuzimanje DASH resursa (`fetch` sa opcionim timeout-om i merenjem delimičnih bajtova). | `TR-SW-02`, `TR-SW-04`, `TR-SW-07`, `TR-SW-10`, `TR-SW-13`, `TR-SW-48` |
| **`EventBus`** | `mw/event_bus.cpp` | Thread-safe Observer red događaja koji napaja `/api/events` SSE konekcije (`13` tipova događaja). | `TR-SW-31`, `TR-SW-32`, `TR-SW-46`, `TR-SW-49` |

### 4.3 Platform / PAL / OS

**Glue / wrapper sloj** (implementira tim; `≈ Comedia CHAL/TDAL` iz Pred. 7). Middleware moduli ne pozivaju direktno `libcurl`, `statvfs`, `weakly_canonical` ni putanje u `./sys_mem/keys/`:

| Modul | Stvarne funkcije / interfejs | Šta obmotava i izlaže middleware-u |
| :--- | :--- | :--- |
| **`SystemCryptoPal`** (`pal/system_crypto_pal.cpp`) | `decryptLive`, `xorInPlace`, `createKeyTable`, `recordSegmentKey`, `loadKeyTable`, `saveKeyTable`, `cloneKeyTable`, `deleteKeyTable`, `decryptRecordingSegment` | XOR-128 rutine, `std::random_device` za lokalne ključeve, proveru `looksLikeMediaSegment` (`moof`/`mdat`), isključiv pristup `./sys_mem/keys/*.keys.json` (`0700`/`0600`); statusi `Ok`, `ERR_KEY_MISSING`, `ERR_KEY_INVALID` (`TR-SW-09`, `TR-SW-16`, `TR-SW-17`, `TR-SW-25`, `TR-SW-26`). |
| **`StoragePal`** (`pal/storage_pal.cpp`) | `resolveInternalPath`, `isInternal`, `freeMegabytes`, `directorySize` | `std::filesystem::weakly_canonical` (blokira `..`, symlinkove i eksterne putanje `/media`, `/run/media`, `/mnt`), POSIX `statvfs` (`500 MB` prag), rekurzivni obračun veličine direktorijuma (`TR-SW-21`, `TR-SW-27`, `TR-SW-33`). |
| **`HttpClient`** (`pal/http_client.cpp`) | `get`, `postJson`, `perform` | `libcurl` (`CURLOPT_NOSIGNAL`, opšti `5 s` timeout i per-request `2,5 s` timeout za ABR video segmente iznad najnižeg nivoa uz povrat delimično preuzetih bajtova, `Authorization: Bearer <token>` i čitanje HTTP zaglavlja `X-Key-Id`, `TR-SW-02`, `TR-SW-07`, `TR-SW-48`). |
| **`Util` i OS primitivne niti** (`util/*.cpp`) | `files::atomicWrite`, `files::writeDurable`, `mp4::looksLikeMediaSegment`, `mp4::readTimescale`, `mp4::readBaseMediaDecodeTime`, `mp4::writeBaseMediaDecodeTime`, `mp4::writeSequenceNumber`, `mp4::stripTopLevelBox`, `Config::load`, `log::write` | Atomični (`*.tmp` → `fsync` → `chmod` → `rename` → `fsyncDirectory`) i trajni (`fsync`) POSIX upisi (`TR-SW-18`), ISO BMFF box obrada za `SIGNAL LOST` i `PTO` (`TR-SW-19`, `TR-SW-20`), JSON konfiguracija i logovi (`TR-SW-01`), uz C++17 `std::thread` / `std::mutex` / `std::condition_variable`. |

**CA SDK → sistemski kripto modul:** Ulogu zaštićenog CA okruženja iz Predavanja 5 simulira `SystemCryptoPal` nad direktorijumom `<data_root>/sys_mem/keys/` (`0700` / `.keys.json` `0600`). Web aplikacija nema nikakav pristup tim fajlovima.

### 4.4 Drivers / HAL

HAL je dat od strane Linux kernela (Ubuntu `24.04.5 LTS`):

| Blok | U O03 | Uloga u putanji signala |
| :--- | :--- | :--- |
| **NIC** | Ethernet / Wi-Fi drajver | Zamenjuje TUNER + DEMOD kao mrežni ulaz (*Reception*). |
| **Disk** | Blokovski drajver + `ext4` | Interno skladište: snimci, `state/*.json`, `session.token`, `sys_mem/keys/`. |
| **VDEC / ADEC** | H.264/AAC dekoderi pregledača + VA-API / ALSA / PipeWire | Dekodiranje video/audio kadrova u `YUV` i `PCM` sa A/V lipsync-om $\le 150\text{ ms}$ (`NFR-11`). |
| **GPU / HMI** | DRM/KMS + Mesa → HDMI TX; USB HID (`evdev`) | Kompozicija videa i Web OSD-a; unos daljinskih tastera preko tastature. |
| **TUNER, HW DEMUX, CAS** | — | Ne postoje u OTT prijemniku (`NFR-14`); raspakivanje fMP4 kontejnera radi MSE u pregledaču. |

---

## 5. Procesi, niti i lokacije podataka

### 5.1 Procesi

| Proces | Sadrži | Komunikacija i uloga |
| :--- | :--- | :--- |
| **P1 — Chromium / Chrome (`--kiosk`)** | Live TV Web App (`web/js/`), Shaka Player `5.3.6`, MSE, dekoderi, Web Audio | `127.0.0.1:8090` (Web UI, REST, SSE C&C) i `127.0.0.1:8091` (`/media/*` Data) ka P2. Pad pregledača ne ruši snimanje. |
| **P2 — `o03_receiver` (C++17)** | Ceo OTT Client Middleware + PAL/Util sloj | HTTP (`libcurl`) ka P3; isključivi upis u `<data_root>` na disku; sluša samo na `127.0.0.1` (`8090`, `8091`). |
| **P3 — `headend/headend.py` (Python 3)** | Simulirani OTT MW REST + DASH head-end (`channels.json`, ABR lestvica `v1080–v360`, XOR-128, `LinkShaper`, `/admin/*`) | `127.0.0.1:8080`; demo prekida mreže, pogrešnog ključa i ograničenja propusnosti izvode se kroz `POST /admin/outage`, `POST /admin/corrupt-key` i `POST /admin/bandwidth` (`16 KB` blokovi) (`Q-09`, `Q-117`, `Q-130`). |

### 5.2 Niti u P2 (`o03_receiver`, Producer–Consumer i asinhroni rad)

* **`apiServer` i `mediaServer` (`httplib::ThreadPool(16)`):** po `16` radnih niti na `:8090` (REST/SSE) i `:8091` (Live/Playback mediji); operacije sa I/O opterećenjem (`zap`, `copy`, `cut`) odmah vraćaju `202` sa `request_id`.
* **`LiveReceiver::run()` nit (Producer + ABR):** pokreće se po `zap()` pozivu (prethodna sesija gasi `running` zastavicu bez čekanja), preuzima multi-rep MPD i `init-{rep}`, pribavlja ključeve kanala, meri preuzimanje (`bytes`, `seconds`) za `AbrController` (uz `2,5 s` timeout iznad najnižeg kvaliteta), dešifruje `.m4s` segmente od `liveEdge - 3`, puni **40-segmentni RAM keš po `(n, rep)`** za `:8091` (`segmentReady` `condition_variable`), emituje `QUALITY_CHANGED` i grana validirane enkriptovane segmente ka `PvrControl::onLiveSegment()`.
* **`PvrControl::writer_` nit (Consumer):** uzima segmente iz ograničenog reda **`pvrQueue` (`kQueueLimit = 16`)**, lokalno šifruje nekriptovane kanale (`key_id < 0`), otvara novi Period pri promeni kanala, pauzi, `SIGNAL LOST` i **promeni ABR kvaliteta**, upisuje segmente trajno (`writeDurable` + `fsync`), ažurira `.keys.json` i `recording.json` (`video_rep`, `width`, `height`, `bandwidth`), i nadzire prag `500 MB` te rano upozorenje `warn_free_minutes` (`60 min` → `REC_SPACE_LOW`).
* **`PvrControl::slate_` nit:** periodično na svake `2 s` u stanju `RecState::NoSignal` generiše i upisuje `SIGNAL LOST` segment (`sidx` uklonjen, `tfdt`/`mfhd` ažurirani, `key_id = 0`) bez prekida snimka.
* **`EpgControl::run()` nit:** preuzima `GET /api/v1/epg` pri prijavi/startu i periodično na `30 min` (pri neuspehu na `60 s` do prvog uspeha).
* **`Reminder::run()` nit:** sekundni (`1 s`) nadzor zakazanih termina u `schedule.json`, slanje `SCHEDULE_REMINDER` (`-60 s` pre početka) i `SCHEDULE_END_REMINDER` (`-60 s` pre kraja), automatski start/stop, produženje (`extend()`) i evidencija propuštenih termina.
* **Odvojene (`detached`) niti za `Copy` i `Cut`:** `Receiver::copyAsync()` i `Receiver::cutAsync()` u pozadini pozivaju `PvrControl::copy()`/`cut()` i javljaju rezultat preko `EventBus` (`OP_DONE` / `OP_FAILED`).

### 5.3 Lokacije podataka (`config/receiver.json`, `data_root` = `~/.local/share/o03-receiver`)

| Podatak | Lokacija | Vlasnik (jedini pisac) |
| :--- | :--- | :--- |
| Ključevi aktivnog Live kanala (`current`, `next`) | RAM aktivne `LiveReceiver::Session` | `LiveReceiver` (brišu se pri promeni kanala) |
| Keš dešifrovanih Live segmenata (`40` kom. `(n, rep)`) i EPG (`24 h`) | RAM procesa P2 | `LiveReceiver` / `EpgControl` |
| Token sesije | `<data_root>/state/session.token` (`0600`) | `Setup` |
| Podešavanja uređaja (`video.quality` itd.), poslednji kanal, keš kanala, termini | `<data_root>/state/{settings,channels_cache,schedule}.json` | `Setup`, `Reminder` |
| Enkriptovani Multi-Period snimci + metapodaci kvaliteta | `<data_root>/recordings/<naziv>/p00x/...` + `recording.json` | `PvrControl` preko `StoragePal` / `files` |
| Tabele ključeva snimaka | `<data_root>/sys_mem/keys/<recording_id>.keys.json` (`0700`/`0600`) | **isključivo** `SystemCryptoPal` |

---

## 6. Interfejsi između slojeva

Tačni HTTP metodi, tela, statusi i JSON šeme nalaze se u [interfaces.md](./interfaces.md) (v0.7):

| Granica | Interfejs | Smer | Tip poziva |
| :--- | :--- | :--- | :--- |
| App → MW | `I_WebControlAPI` (`:8090` REST) | komanda | `200`/`201` (trenutne komande uključujući `record/*`, `status`, `storage`, `settings`, `schedule/{id}/extend`) ili `202 + request_id` (`zap`, `copy`, `cut`) |
| MW → App | `I_WebControlAPI` (`:8090` SSE) | događaj | `GET /api/events` push `event: <IME>\ndata: <JSON>` (svih `13` tipova događaja uključujući `QUALITY_CHANGED`, `REC_SPACE_LOW`, `SCHEDULE_END_REMINDER`) |
| Player → MW | `I_LocalMediaStream` (`:8091`) | Data | HTTP `GET /media/live/{ch}/init-{rep}.mp4`, `/{ch}/{rep}/{n}.m4s` i `/media/playback/{id}/...` (CORS `:8090`) |
| MW core → Head-end | `OttClient` → `HttpClient` | C&C/Media | sinhrono u radnoj niti (`libcurl`), `5000 ms` opšti timeout / `2500 ms` ABR video timeout, Bearer token |
| MW core → PAL (kripto) | `SystemCryptoPal` | Data + ključevi | sinhrono u radnoj niti (`decryptLive`, `decryptRecordingSegment`, CRUD `.keys.json`) |
| MW core → PAL (skladište) | `StoragePal` + `util/files` | Data + metapodaci | `weakly_canonical` Storage Guard, `statvfs`, `atomicWrite`, `writeDurable` |
| PAL → HAL | POSIX (`open/read/write/fsync/statvfs`), soketi | — | dato od OS-a |

---

## 7. Primeri call stack-a kroz slojeve (stvarni kod)

### 7.1 `Channel Up` sa brzim listanjem na zaštićenom kanalu (`REQ-09`, `REQ-10`, `REQ-03`)

| Sloj | Stvarni poziv / tok |
| :--- | :--- |
| **HAL** | USB HID → `evdev` → Chromium `KeyboardEvent('ArrowUp')` |
| **App** | `Router` (`normalizeKey`) → `LiveScreen.onKey('up')` → `LiveScreen.stepChannel(+1)` (odmah ažurira `channelOsd` i resetuje `500 ms` debounce tajmer) → `App.zapTo(index)` → `Model.zap(channel_id, requestId)` |
| **AL — MW API** | `WebControlApi`: `POST /api/zap` → `Receiver::zap(requestId, channelId)` (`Setup::updateSettings(last_channel)` + `LiveReceiver::zap(*channel, requestId)`) → odgovor `202 {request_id}` |
| **AL — MW core** | Stara `LiveReceiver::Session` dobija `running = false` (ne čekamo nit); nova nit `LiveReceiver::run()` poziva `prepareSession()` (`manifest.mpd`, `init-*.mp4`), `refreshKeys()` (`OttClient::channelKeys()` → `GET /api/v1/channels/{ch}/key`), zatim u petlji `fetchSegment()` |
| **PAL — glue** | `HttpClient::get()` → `libcurl` · `SystemCryptoPal::decryptLive(encrypted, key)` (`moof`/`mdat` OK) · upis u `40`-segmentni RAM keš (`segmentReady.notify_all()`) |
| **Povratak** | Prvi validan segment → `EventBus::publish("ZAP_READY", {request_id, channel_id, manifest})` → SSE → `Model` proverava `lastZapRequest` → `Player.load('/media/live/{ch}/manifest.mpd')` (`loadToken`) → `LocalMediaStream (:8091)` → Shaka/MSE → VDEC/ADEC → GPU → HDMI |

### 7.2 `Play` snimka sa nedostajućom tabelom ključeva (`REQ-39`, `REQ-40`)

| Sloj | Stvarni poziv / tok |
| :--- | :--- |
| **App** | `RecordingsScreen` → `RecordingMenu.onKey('enter')` → `Model.play(rec.recording_id)` |
| **AL — MW API & core** | `WebControlApi`: `POST /api/recordings/{id}/play` → `Receiver::play(id)` → `PvrControl::openPlayback(id, currentUser())` (provera vlasnika `404` / aktivnog snimanja `409`) → vraća `200 {manifest, duration_s, name}` |
| **Player → API → PAL** | `PlaybackScreen` pokreće `Player.load('/media/playback/{id}/manifest.mpd')`; Shaka traži `/media/playback/{id}/p000/video/000000.m4s` → `LocalMediaStream` → `PvrControl::playbackSegment()` → `files::readFile()` → `SystemCryptoPal::decryptRecordingSegment(id, globalIdx, data)` |
| **PAL greška & propagacija** | `.keys.json` nedostaje → `DecryptStatus::KeyMissing` (`"ERR_KEY_MISSING"`) → `LocalMediaStream` vraća HTTP **`403`** + `PvrControl` jednom po sesiji objavljuje `EventBus::publish("KEY_ERROR")` |
| **App** | SSE `KEY_ERROR` → `PlaybackScreen.showKeyError()` gasi plejer i ispisuje *"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."* |

### 7.3 Pad propusnosti, ABR prebacivanje (`1080p` → `360p`) i PVR Multi-Period (`REQ-73`, `REQ-74`, `REQ-76`)

| Sloj | Stvarni poziv / tok |
| :--- | :--- |
| **Head-end (`LinkShaper`)** | `POST /admin/bandwidth {"kbps": 900}` ograničava isporuku `.m4s` segmenata (`16 KB` blokovi) na kanalu |
| **PAL (`HttpClient`)** | `HttpClient::get(..., timeoutMs = 2500)` prekida spori `v1080` video segment na `2,5 s` i vraća stvarno preuzete bajtove |
| **AL — MW (`LiveReceiver` + `AbrController`)** | `AbrController::addSample()` ažurira EWMA; `choose()` zbog `slowRatio = 0.8` i niske procene odmah obara indeks na `v360`, a `LiveReceiver` preuzima `v360/{n}.m4s`, dekriptuje ga i objavljuje `EventBus::publish("QUALITY_CHANGED", {height: 360, label: "360p", auto: true, reason: "network"})` |
| **AL — PVR (`PvrControl`)** | Ako je snimanje aktivno, promena `videoRepId` u `onLiveSegment()` otvara novi Period `p00x/` sa `init-video.mp4` (`360p`) i upisuje `video_rep`/`width`/`height`/`bandwidth` u `recording.json` |
| **App (`Model` + `Player` + `LiveScreen`)** | SSE `QUALITY_CHANGED` → `Player.setVideoHeight(360)` poziva `shaka.selectVariantTrack(target, false)` bez pražnjenja bafera → `LiveScreen.updateQuality()` menja banner u `360p · Auto` i prikazuje `#notice` na `3000 ms` |

---

## 8. Arhitektonske odluke

| ID | Odluka | Obrazloženje | Status |
| :--- | :--- | :--- | :--- |
| **AD-01** | Tri procesa (Chromium `--kiosk`, `o03_receiver`, simulirani head-end); MW sluša samo na `127.0.0.1` | Pad UI-ja ne ruši snimanje; head-end je spolja i simulira prekid mreže/ključa kroz `/admin/*` | **Usvojeno (v1.0)** |
| **AD-02** | Dešifrovanje Live toka i snimaka u MW/PAL-u (`SystemCryptoPal`), nikad u pregledaču | Ključevi ne ulaze u aplikacioni sloj (`NFR-07`, `TR-SW-09`, `TR-SW-25`). *Ograničenje:* dešifrovani segmenti na `127.0.0.1` prihvatljivi su za laboratorijsku simulaciju (`Q-90/Q-91`). | **Usvojeno (v1.0)** |
| **AD-03** | Odvojeni prefiksi `/api/*` + `/api/events` (`:8090` C&C) i `/media/*` (`:8091` Data) | Razdvajanje komandnog/metapodatkovnog i medijskog toka | **Usvojeno (v1.0)** |
| **AD-04** | Multi-Period paket snimka `<naziv>/p00x/init-{video,audio}.mp4`, `<naziv>/p00x/{video,audio}/NNNNNN.m4s` i `recording.json` (`video_rep`, `width`, `height`, `bandwidth`); reprodukcija preko generisanog statičkog Multi-Period MPD-a | Promena kanala, **ABR kvaliteta**, pauza i `SIGNAL LOST` stvaraju diskontinuitet ili promenu parametara toka; svaki period ima sopstveni `init` i `PTO`, a `.keys.json` prati globalni indeks (`TR-SW-17`, `TR-SW-19`, `TR-SW-50`) | **Usvojeno (v1.1)** |
| **AD-05** | Atomični (`atomicWrite`: `*.tmp` → `fsync` → `chmod` → `rename` → `fsyncDirectory`) i trajni (`writeDurable`: `fsync`) POSIX upisi (`util/files.cpp`); segment se upisuje pre ažuriranja `.keys.json` i `recording.json` | Nagli prekid (`SIGKILL`) ostavlja konzistentno stanje do poslednjeg upisanog segmenta (`NFR-09`, `TR-SW-18`) | **Usvojeno (v1.0)** |
| **AD-06** | Rastući `request_id` za asinhroni zap/Copy/Cut i `loadToken` u `Player` omotaču | Brz zapping i promena izbora bez zagušenja ili zastarelih odgovora (`TR-SW-32`, `NFR-01`, `NFR-02`) | **Usvojeno (v1.0)** |
| **AD-07** | Snimanje neenkriptovanog kanala (`CH4`) lokalnim nasumičnim 128-bitnim ključem po neprekidnom bloku (`key_id = -1, -2, ...`) | Nula nezaštićenih segmenata na disku (`NFR-06`, `TR-SW-16`) | **Usvojeno (v1.0)** |
| **AD-08** | Head-end pakuje **odvojene video i audio trake** (ABR video `AdaptationSet` `v1080–v360` + `audio`, fMP4/CMAF) poravnatog trajanja (`2 s`) i zajedničkog indeksa / `key_id`; jedan unos u `.keys.json` pokriva obe trake | Usklađeno sa Pred. 2 (*„OTT commonly stores separate tracks”*); promena ABR nivoa na granici segmenta ne narušava `key_id` indeksiranje u `.keys.json` (`TR-SW-17`, `TR-SW-25`, `TR-SW-47`) | **Usvojeno (v1.1)** |
| **AD-09** | Centralizovani ABR u C++ middleware-u (`AbrController` + `HttpClient` timeout), dok Shaka Player radi sa `abr.enabled = false` i `selectVariantTrack()` | Shaka čita sa `127.0.0.1:8091` pa bi uvek merio brzinu localhost-a; stvarnu mrežu ka head-end-u meri isključivo `LiveReceiver` (`Q-132`, `TR-SW-48`, `TR-SW-49`) | **Usvojeno (v1.1)** |

---

## 9. Sledljivost blokova ka zahtevima

*(Poprečni zahtevi `TR-SW-01`, `TR-SW-31`, `NFR-15` važe za ceo opseg `REQ-01`–`REQ-76`; planirana proširenja `TR-SW-44`–`TR-SW-45` za `REQ-23`–`25` nisu deo v1.1 implementacije.)*

| Blok | Glavni `TR-SW` | Pokriveni `REQ` | Ključni `NFR` |
| :--- | :--- | :--- | :--- |
| Live TV Web App (`web/js/`, MVP, `Router`, `Player`) | `TR-SW-36`–`TR-SW-43`, `TR-SW-46`, `TR-SW-49` | `REQ-01`, `09`–`22`, `26`, `31`–`35`, `37`–`44`, `47`, `48`, `50`–`68`, `73`–`75` | `NFR-01`–`04`, `NFR-11`, `NFR-14` |
| `WebControlApi` + `EventBus` | `TR-SW-01`, `TR-SW-31`–`33`, `TR-SW-46`, `TR-SW-49` | Svi `REQ-01`–`REQ-76` (API most) | `NFR-01`, `NFR-02`, `NFR-14` |
| `LocalMediaStream` | `TR-SW-01`, `TR-SW-08`, `TR-SW-24`–`26`, `TR-SW-47` | `REQ-03`, `04`, `39`, `40`, `42`, `43`, `72`, `73` | `NFR-01`, `NFR-07`, `NFR-11`, `NFR-12`, `NFR-14` |
| `Receiver` + `ServiceControl` | `TR-SW-02`–`06`, `TR-SW-14`, `TR-SW-28`, `TR-SW-29`, `TR-SW-32`, `TR-SW-33`, `TR-SW-40`, `TR-SW-46` | `REQ-01`–`04`, `08`, `10`, `13`, `45`–`49`, `55`, `59`, `60`, `65`, `72`, `75` | `NFR-01`, `NFR-02`, `NFR-05`, `NFR-08`, `NFR-12` |
| `LiveReceiver` + `AbrController` (`Stream RX` + `(n, rep)` keš `40`) | `TR-SW-07`–`12`, `TR-SW-15`, `TR-SW-47`–`49` | `REQ-03`–`07`, `09`, `10`, `14`, `26`, `28`, `32`, `55`, `72`–`75` | `NFR-01`, `NFR-03`, `NFR-05`, `NFR-07`, `NFR-10`, `NFR-11`, `NFR-14`, `NFR-16` |
| `EpgControl` | `TR-SW-13` | `REQ-15`, `REQ-18`, `REQ-19` | `NFR-01`, `NFR-03` |
| `PvrControl` (`writer_` / `slate_` / Playback / Copy / Cut / Delete) | `TR-SW-15`–`26`, `TR-SW-28`–`30`, `TR-SW-33`, `TR-SW-50` | `REQ-26`–`35`, `37`–`44`, `47`–`49`, `59`, `60`, `72`, `76` | `NFR-01`, `NFR-06`–`NFR-13`, `NFR-15` |
| `Reminder` | `TR-SW-34`, `TR-SW-35`, `TR-SW-46` | `REQ-62`–`REQ-71` | `NFR-03`, `NFR-13` |
| `Setup` | `TR-SW-02`–`06`, `TR-SW-40` | `REQ-01`–`04`, `08`, `16`, `17`, `45`, `46`, `52`–`56`, `61`, `72`, `75` | `NFR-05`, `NFR-06`, `NFR-08`, `NFR-12` |
| `OttClient` + `HttpClient` | `TR-SW-02`, `TR-SW-04`, `TR-SW-07`, `TR-SW-10`, `TR-SW-13`, `TR-SW-48` | `REQ-01`–`04`, `10`, `15`, `18`, `19`, `28`, `72`, `73` | `NFR-01`, `NFR-05`, `NFR-10`–`NFR-12` |
| `SystemCryptoPal` | `TR-SW-09`, `TR-SW-11`, `TR-SW-16`, `TR-SW-17`, `TR-SW-19`, `TR-SW-20`, `TR-SW-25`, `TR-SW-26`, `TR-SW-30` | `REQ-03`, `04`, `07`, `09`, `26`–`29`, `32`, `35`, `37`, `39`, `40`, `44`, `72` | `NFR-06`–`NFR-12` |
| `StoragePal` + `util/{files,mp4}` | `TR-SW-18`, `TR-SW-19`, `TR-SW-20`, `TR-SW-21`, `TR-SW-27`, `TR-SW-28`, `TR-SW-33`, `TR-SW-34` | `REQ-27`–`32`, `34`, `36`, `47`, `59`–`64` | `NFR-06`, `NFR-09`–`NFR-11`, `NFR-13`, `NFR-15` |

---

## 10. Status dokumentacije dizajna

1. Blok dijagram arhitekture HAL/PAL/AL: [architecture_design.md](./architecture_design.md) v1.4 (usklađeno sa kodom v1.1).
2. Dataflow / signal path dijagrami (objedinjeni + `DF-1`–`DF-6`): [dataflow_signal_path.md](./dataflow_signal_path.md) v2.2.
3. UML dijagrami sekvence i stanja (objedinjeni + `SEQ-1`–`SEQ-8`, `ST-1`–`ST-3`): [sequence_state_diagrams.md](./sequence_state_diagrams.md) v2.2.
4. Ugovori interfejsa i tehnički zahtevi: [interfaces.md](./interfaces.md) v0.7 i [TR-SW.md](./TR-SW.md) v4.2.

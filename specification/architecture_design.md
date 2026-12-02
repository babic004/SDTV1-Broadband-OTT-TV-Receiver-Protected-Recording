# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Specifikacija dizajna — arhitektura softverskog steka (*Architecture Design*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.2

---

## 1. Svrha i obim dokumenta

Ovaj dokument otvara **Fazu 5 V-modela** (specifikacija dizajna). On povezuje tehničke postulate i zahteve iz [TR-SW.md](./TR-SW.md) sa konkretnim softverskim blokovima raspoređenim po slojevima host softvera, onako kako su definisani u predavanjima:

* **Predavanje 5:** host SW stek (*Drivers/HAL → Platform/PAL/OS → Middleware/AL → Applications*), Slika 3;
* **Predavanje 6:** HAL/PAL, SDK-ovi, Producer–Consumer obrazac, wrapper/glue sloj;
* **Predavanje 7:** unutrašnja struktura DTV middleware-a (Comedia: API/MAL → MW core → CHAL glue).

**Sadržaj ove verzije:**
1. mapiranje blokova iz predavanja na blokove ovog projekta (Sekcija 2);
2. blok dijagram po slojevima HAL / PAL / AL (Sekcija 3);
3. opis slojeva i modula, uz oznaku *implementirano / biblioteka / simulirano / ne postoji u OTT-u* (Sekcija 4);
4. procesi i lokacije podataka (Sekcija 5);
5. interfejsi između slojeva (Sekcija 6);
6. primeri call stack-a kroz slojeve (Sekcija 7);
7. arhitektonske odluke (Sekcija 8);
8. sledljivost blokova ka zahtevima (Sekcija 9).

**Dataflow / signal path dijagrami** nalaze se u zasebnom dokumentu [dataflow_signal_path.md](./dataflow_signal_path.md). UML sekvence i dijagrami stanja: [sequence_state_diagrams.md](./sequence_state_diagrams.md); ugovori interfejsa: [interfaces.md](./interfaces.md).

---

## 2. Polazni model iz predavanja i prilagođenje za O03

Predavanje 5 definiše opšti host SW stek medijskog uređaja i pitanje na koje svaki sloj odgovara:

| Sloj | Pitanje sloja (Pred. 5) | Blokovi iz predavanja (Slika 3) |
| :--- | :--- | :--- |
| **Applications** | — (komunikacija sa korisnikom) | Live TV App, VoD App, Netflix, ExoPlayer… |
| **Middleware / AL** | *Šta aplikacija, odnosno korisnik, želi?* | Application runtime, DTV Middleware (TIF, Comedia, **OTT client**), Media Player, UI Frameworks |
| **Platform / PAL / OS** | *Šta programer želi?* | OS in the small, Common libraries, DTV SDK, A/V SDKs, CA SDK, Other SDKs |
| **Drivers / HAL** | *Šta hardver može?* | TUNER, DEMUX, CAS, VDEC, ADEC, GPU, HMI, Other, ACCEL |

Naš prijemnik je **čist Broadband OTT prijemnik** u varijanti **Linux + Web**. Zato se opšti model prilagođava na sledeći način:

| Blok iz predavanja | Blok u O03 | Status |
| :--- | :--- | :--- |
| Live TV App | **Live TV Web App** (HTML/CSS/JS, MVP) | Implementirano |
| Application runtime (WebOS, Teatro…) | **Chromium u kiosk režimu** (full-screen pregledač bez chrome-a — „Linux + Web” model iz Pred. 5) | Biblioteka / dato |
| UI Frameworks | HTML5/CSS3/DOM (bez dodatnog frameworka) | Dato (pregledač) |
| Media Player | **Shaka Player + `HTMLMediaElement` (`<video>`) / MSE** | Biblioteka |
| DTV Middleware / OTT client | **OTT Client Middleware (C/C++17 lokalni servis)** | Implementirano |
| — Comedia API / MAL | `I_WebControlAPI` (REST + SSE) i `I_LocalMediaStream` (`/media/...`) | Implementirano |
| — Scan Control | **Service Discovery** u okviru `Service Control` (lista kanala preko `GET SERVICES`; u OTT-u nema RF skeniranja) | Implementirano |
| — Service Control | `Service Control` | Implementirano |
| — Player Control + Route (Xserv) | `Player & Route Manager` + `Stream RX` (gradi i drži aktivnu putanju signala) | Implementirano |
| — Service/Mux DB (SList) | `Service List` (keš liste kanala u memoriji) | Implementirano |
| — EPG Control + Event Information DB | `EPG Control` + `Event Info Cache` | Implementirano |
| — Reminder Control | `Reminder / Scheduler` | Implementirano (proširenje) |
| — PVR Control | `PVR Control` (`PVR Writer`, `PVR Reader`, indeks snimaka) | Implementirano |
| — Setup | `Setup` (token, poslednji kanal, podešavanja) | Implementirano |
| — Table (PSI/SI parser) | `Metadata Parser` (JSON odgovori OTT MW servera, MPD manifest) | Implementirano (+ `nlohmann/json`) |
| — CHAL / TDAL (glue) | **Glue / wrapper interfejsi:** `I_SystemCryptoPAL`, `I_StoragePAL`, `I_HttpClient`, `I_OsPAL` | Implementirano |
| OS in the small | Linux (Ubuntu 24.04.5 LTS): procesi, niti, fajlovi, soketi, tajmeri | Dato |
| Common libraries | TCP/IP stek, `libcurl`, OpenSSL, `nlohmann/json`, HTTP server `cpp-httplib`, Blink/V8 (pregledač), Mesa/OpenGL | Biblioteka |
| A/V SDKs | Medijski stek pregledača: MSE + **softverski demux** (fMP4/CMAF parser iza `SourceBuffer`-a) + ugrađeni H.264/AAC dekoderi; `FFmpeg`/`ffprobe` samo za pripremu i proveru test-medija | Biblioteka |
| CA SDK | **Sistemski kripto modul** (XOR-128 + zaštićeno skladište tabela ključeva `./sys_mem/keys/`) — zamenjuje CA SDK i bezbedno skladište | Implementirano + **simulirano** skladište |
| DTV SDK (Nexus, RDK) | — | Ne postoji (nema broadcast putanje) |
| TUNER, DEMUX, CAS (HAL) | — (prijem preuzima mrežni interfejs; **hardverski** TS/PID demux ne postoji, ali **softverski demux postoji** u A/V SDK-u pregledača — Pred. 2: *„A demux still exists conceptually… software demux”*) | HW: ne postoji u OTT-u · SW demux: biblioteka |
| VDEC / ADEC | Hardverski dekoder preko VA-API **ili** softverski dekoder pregledača (zavisi od PC-ja); izlaz zvuka preko ALSA/PipeWire | Dato |
| GPU | DRM/KMS + Mesa; kompozicija video sloja i OSD-a → HDMI TX | Dato |
| HMI | USB HID tastatura (evdev) | Dato |
| Other I/O | NIC (Ethernet/Wi-Fi), blokovski uređaj (ext4 disk) | Dato |

**Napomena o Predavanju 7:** „Project 2” iz predavanja (Android TV, Cuttlefish, TIF, Comedia) nije ovaj projekat. Od njega preuzimamo samo **raspodelu odgovornosti** unutar DTV middleware-a (API → core → glue). Predavanje 7 navodi i da je OTT middleware „značajno lakši” od broadcast middleware-a (nema PSI/SI tabela, PID rutiranja ni skeniranja frekvencija). Kod nas je težište na **zaštiti sadržaja i PVR-u**.

---

## 3. Blok dijagram softverskog steka (HAL / PAL / AL)

### 3.1 Mermaid dijagram

Raspored prati Sliku 3 iz Predavanja 5: slojevi su složeni odozgo nadole (Applications → Middleware/AL → Platform/PAL → Drivers/HAL), a ispod je spoljni svet (head-end). Tamne trake označavaju podceline iz Predavanja 7 (OTT client ≈ DTV middleware, glue ≈ CHAL).
Boja bloka: **plava** = implementira tim · **zelena** = gotova biblioteka / OS · **narandžasta** = simulira tim · **siva isprekidana** = blok iz predavanja koji ne postoji u OTT prijemniku.
Dijagram namerno nema strelica (kao i Slika 3); tokovi Data i C&C/Metadata crtaju se u posebnim numerisanim dataflow dijagramima (Sekcija 10).

Izvor: [`diagrams/blok_dijagram_HAL_PAL_AL.mmd`](./diagrams/blok_dijagram_HAL_PAL_AL.mmd) · slike za slajdove: [`.png`](./diagrams/blok_dijagram_HAL_PAL_AL.png), [`.svg`](./diagrams/blok_dijagram_HAL_PAL_AL.svg).

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 22, "rankSpacing": 18, "padding": 12, "wrappingWidth": 300}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "15px"}}}%%
flowchart TB

subgraph HOST["HOST SW — PC · Ubuntu 24.04.5 LTS (Predavanje 5, Slika 3)"]

  subgraph APP["APPLICATIONS"]
    appH["<b>Live TV Web App</b> — samo komunikacija sa korisnikom (MVP)"]
    v["<b>View</b><br/>OSD ekrani: Login · Zapper · Lista<br/>Banner · Volume · EPG · Snimci · Settings"]
    p["<b>Presenter</b><br/>KeyRouter · ESC = korak nazad<br/>tajmeri 500 ms · 2 s · 5 s · 250 ms"]
    m["<b>Model</b><br/>REST / SSE klijent<br/>request_id"]
  end

  subgraph AL["MIDDLEWARE / AL — Šta korisnik želi?"]
    webH["<b>Web runtime</b> — proces pregledača (Chromium)"]
    rt["<b>Application runtime</b><br/>Chromium kiosk"]
    ui["<b>UI Framework</b><br/>HTML5 · CSS3 · DOM"]
    pl["<b>Media Player</b><br/>Shaka Player: video / audio<br/>SourceBuffer po tipu"]
    ottH["<b>OTT Client Middleware</b> — C/C++17 lokalni servis (≈ DTV Middleware, Pred. 7)"]
    api1["<b>MW API · I_WebControlAPI</b><br/>REST /api · SSE /api/events"]
    api2["<b>MW API · I_LocalMediaStream</b><br/>/media/live · /media/playback"]
    svc["<b>Service Control</b><br/>Discovery · Service List"]
    route["<b>Player & Route Manager</b><br/>≈ Player + Xserv"]
    rx["<b>Stream RX</b><br/>Producer · bounded buffers"]
    pvr["<b>PVR Control</b><br/>Writer · Reader<br/>Copy · Cut · Delete"]
    epg["<b>EPG Control</b><br/>Event Info Cache"]
    rem["<b>Reminder / Scheduler</b><br/>zakazana snimanja"]
    setup["<b>Setup</b><br/>token · poslednji kanal<br/>podešavanja"]
    ottc["<b>I_OttMiddlewareClient</b><br/>Metadata Parser JSON / MPD"]
    bus["<b>Event Bus</b><br/>Observer → SSE"]
  end

  subgraph PAL["PLATFORM / PAL / OS — Šta programer želi?"]
    glueH["<b>Glue / wrapper sloj</b> (≈ Comedia CHAL) — MW core poziva samo ove interfejse"]
    crypto["<b>I_SystemCryptoPAL</b><br/>sistemska f-ja dekriptovanja<br/>XOR-128 · ERR_KEY_*"]
    store["<b>I_StoragePAL</b><br/>realpath · statvfs 500 MB<br/>fsync"]
    httpw["<b>I_HttpClient</b><br/>wrapper oko libcurl"]
    ospal["<b>I_OsPAL</b><br/>niti · mutex · tajmeri"]
    os["<b>OS in the small</b><br/>Linux: procesi, niti<br/>fajlovi, soketi"]
    common["<b>Common libs</b><br/>TCP/IP · libcurl · OpenSSL<br/>JSON · cpp-httplib<br/>Blink/V8 · Mesa"]
    av["<b>A/V SDK</b> (medijski stek pregledača)<br/>MSE · <b>SW Demux</b> (fMP4/CMAF)<br/>H.264 / AAC dekoderi"]
    ca["<b>CA SDK ⇒ kripto modul</b><br/>zaštićena memorija<br/>./sys_mem/keys/"]
    dtv["<b>DTV SDK</b><br/>ne postoji"]
  end

  subgraph HAL["DRIVERS / HAL — Šta hardver može?"]
    halH["<b>Linux kernel drajveri</b> — open · close · ioctl · read · write"]
    nic["<b>NIC</b><br/>Ethernet / Wi-Fi"]
    disk["<b>Disk</b><br/>ext4"]
    vdec["<b>VDEC</b><br/>VA-API / SW"]
    adec["<b>ADEC</b><br/>ALSA / PipeWire"]
    gpu["<b>GPU</b><br/>DRM/KMS → HDMI"]
    hmi["<b>HMI</b><br/>USB tastatura"]
    na["<b>TUNER · HW DEMUX · CAS</b><br/>ne postoje u OTT-u"]
  end

end

  subgraph EXT["IZVAN UREĐAJA — Production / Distribution"]
    extH["<b>Simulirani head-end</b> — HTTP, one-to-one pull (OTT)"]
    srv["<b>OTT MW REST server</b><br/>LOG IN · GET SERVICES<br/>GET EPG · GET CHANNEL KEY"]
    he["<b>DASH head-end</b><br/>channels.json · petlja<br/>CH1–CH3 XOR-128 · CH4 otvoren"]
    pub[("<b>Mediji CH1–CH4</b><br/>na disku head-end-a<br/>iz 4 HLS izvora · FFmpeg 1080p")]
  end

  subgraph LEG[" "]
    legH["<b>Legenda</b> — boja bloka označava ko ga obezbeđuje"]
    l1["Implementira tim"]
    l2["Biblioteka / OS"]
    l3["Simulira tim"]
    l4["Ne postoji u OTT-u"]
  end

  %% Nevidljive veze (~~~) se ne crtaju — samo slažu redove odozgo nadole.
  appH ~~~ v & p & m
  v & p & m ~~~ webH
  webH ~~~ rt & ui & pl
  rt & ui & pl ~~~ ottH
  ottH ~~~ api1 & api2
  api1 ~~~ svc & route
  api2 ~~~ route & rx
  svc ~~~ pvr
  route ~~~ epg
  rx ~~~ rem
  pvr ~~~ setup
  epg ~~~ ottc
  rem ~~~ bus
  setup & ottc & bus ~~~ glueH
  glueH ~~~ crypto & store & httpw & ospal
  crypto ~~~ os & common
  store ~~~ common & av
  httpw ~~~ av & ca
  ospal ~~~ ca & dtv
  os & common & av & ca & dtv ~~~ halH
  halH ~~~ nic & disk & vdec & adec & gpu & hmi & na
  nic & disk & vdec & adec & gpu & hmi & na ~~~ extH
  extH ~~~ srv & he & pub
  srv & he & pub ~~~ legH
  legH ~~~ l1 & l2 & l3 & l4

  classDef impl fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#0b1f4d
  classDef api fill:#93c5fd,stroke:#1d4ed8,stroke-width:2px,color:#0b1f4d
  classDef lib fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#0b3d1c
  classDef sim fill:#ffedd5,stroke:#ea580c,stroke-width:1.5px,color:#4a1d05
  classDef na fill:#f3f4f6,stroke:#9ca3af,stroke-width:1px,color:#6b7280,stroke-dasharray:5 4
  classDef legband fill:#ffffff,stroke:#ffffff,color:#374151
  classDef band fill:#1e3a8a,stroke:#1e3a8a,color:#ffffff

  class v,p,m,svc,route,rx,pvr,epg,rem,setup,ottc,bus,crypto,store,httpw,ospal,l1 impl
  class api1,api2 api
  class rt,ui,pl,os,common,av,nic,disk,vdec,adec,gpu,hmi,pub,l2 lib
  class srv,he,ca,l3 sim
  class dtv,na,l4 na
  class ottH,glueH,appH,halH,extH,webH band
  class legH legband

  style HOST fill:#ffffff,stroke:#0f172a,stroke-width:2.5px,color:#0f172a
  style APP fill:#eef2ff,stroke:#4338ca,stroke-width:2px,color:#1e1b4b
  style AL fill:#f0f9ff,stroke:#0369a1,stroke-width:2px,color:#0c4a6e
  style PAL fill:#f0fdf4,stroke:#15803d,stroke-width:2px,color:#14532d
  style HAL fill:#fafaf9,stroke:#57534e,stroke-width:2px,color:#1c1917
  style EXT fill:#fff7ed,stroke:#c2410c,stroke-width:2px,stroke-dasharray:6 4,color:#7c2d12
  style LEG fill:#ffffff,stroke:#d1d5db,stroke-width:1px,color:#374151
```

### 3.2 Pojednostavljena verzija (za slajd i za čitanje u terminalu)

Raspored prati Sliku 3 iz Predavanja 5. `[I]` = implementirano · `[B]` = biblioteka/OS · `[S]` = simulirano · `[—]` = ne postoji u OTT-u.

```text
┌────────────────────────────────────────────────────────────────────────────────────┐
│ APPLICATIONS                                                                       │
│  [I] Live TV Web App (MVP): View = OSD ekrani │ Presenter = KeyRouter + tajmeri    │
│                              Model = REST/SSE klijent ka MW-u                      │
├────────────────────────────────────────────────────────────────────────────────────┤
│ MIDDLEWARE / AL                                     „Šta korisnik želi?”           │
│  [B] App runtime:      [B] UI framework:   [B] Media Player:                       │
│      Chromium kiosk        HTML/CSS/DOM        Shaka Player + <video>/MSE          │
│ ┌────────────────────────────────────────────────────────────────────────────────┐ │
│ │ [I] OTT Client Middleware (C/C++17)                                            │ │
│ │  MW API:  I_WebControlAPI (REST + SSE)  │  I_LocalMediaStream (/media/...)     │ │
│ │  MW core: Service Control (+Discovery, Service List) │ Player & Route Manager  │ │
│ │           Stream RX (Producer) │ EPG Control │ PVR Control (Writer/Reader)     │ │
│ │           Reminder/Scheduler │ Setup │ I_OttMiddlewareClient + Metadata Parser │ │
│ │           Event Bus (Observer)                                                 │ │
│ └────────────────────────────────────────────────────────────────────────────────┘ │
├────────────────────────────────────────────────────────────────────────────────────┤
│ PLATFORM / PAL / OS                                 „Šta programer želi?”          │
│  [I] Glue/wrapper (≈ CHAL): I_SystemCryptoPAL │ I_StoragePAL │ I_HttpClient │      │
│                              I_OsPAL                                               │
│  [B] OS in the small (Linux)  [B] Common libs (TCP/IP, libcurl, OpenSSL, JSON,     │
│                                   HTTP/SSE server, Blink/V8, Mesa/OpenGL)          │
│  [B] A/V SDK (MSE + SW demux + dekoderi)   [I+S] CA SDK ⇒ sistemski kripto modul   │
│  [—] DTV SDK                                     + zaštićena memorija ./sys_mem/   │
├────────────────────────────────────────────────────────────────────────────────────┤
│ DRIVERS / HAL (Linux kernel)                        „Šta hardver može?”            │
│  [B] NIC │ Disk (ext4) │ VDEC (VA-API/SW) │ ADEC (ALSA/PipeWire) │ GPU (DRM/KMS →  │
│      HDMI TX) │ HMI (USB HID tastatura)        [—] TUNER │ HW DEMUX │ CAS          │
└────────────────────────────────────────────────────────────────────────────────────┘
        ▲  HTTP/JSON (C&C, Metadata)          ▲  HTTP .mpd/.m4s (Data, enkriptovano)
┌───────┴───────────────────────┐   ┌─────────┴─────────────────────────┐
│ [S] OTT MW REST server        │   │ [S] DASH head-end (XOR-128,       │
│     login/services/epg/key    │   │     rotacija X-Key-Id)            │
└───────────────────────────────┘   │ [S] mediji CH1–CH4 na disku       │
                                    └───────────────────────────────────┘
```

---

## 4. Opis slojeva i modula

### 4.1 Applications — Live TV Web App

Prema Predavanju 5, aplikacija „ne treba da radi težak posao vezan za standarde, upravljanje hardverom ili reprodukciju”. Zato Web App **ne sadrži** kriptografiju, pristup disku, parsiranje manifesta ni logiku ključeva (`TR-SW.md` Sek. 4).

| Komponenta | Odgovornost |
| :--- | :--- |
| **KeyRouter** | Jedini `keydown` slušalac; na osnovu aktivnog ekrana/stanja prosleđuje taster odgovarajućem Presenter-u; `ESC` = jedan korak nazad (`REQ-19`, `TR-SW-26`). |
| **Presenter-i** (Zapper, ChannelList, InfoBanner, Volume, EPG, Recordings, PlaybackControl, SaveDialog, Settings, Scheduler, Login) | Logika ekrana i tajmeri: 500 ms debounce, 2 s numerički unos / volume / greške, 5 s banner, 250 ms seek repeat. Pozivaju Model i ažuriraju View. |
| **View-ovi** | Čisti DOM/CSS OSD slojevi preko `<video>` elementa; samo iscrtavaju stanje. |
| **Model (MwClient)** | `fetch` ka `I_WebControlAPI`, SSE pretplata na događaje (`EventSource`), prosleđivanje `request_id`; kontrola Shaka Player instance (`load`, `unload`, `destroy`). |

**MVP — problem i mesto u rešenju:** bez MVP-a, logika tajmera, navigacije i backend poziva bila bi pomešana sa DOM kodom, pa se ponašanje (npr. otkazivanje zastarelog zapping-a) ne bi moglo testirati bez pregledača. U rešenju se to vidi kao razdvajanje fajlova `views/`, `presenters/` i `model/`. Presenter-i se mogu testirati sa lažnim (mock) Model-om i View-om.

### 4.2 Middleware / AL

**Web runtime (proces pregledača)** — gotove komponente:
* **Application runtime:** Chromium u kiosk/fullscreen režimu (Pred. 5: „full-screen browser without the usual browser chrome”). Pad aplikacije ne ruši middleware servis.
* **Media Player:** Shaka Player + MSE. Prima isključivo **lokalni** `.mpd` sa `I_LocalMediaStream` i nikada ne vidi ključeve. Bira video i audio *AdaptationSet* i svaki tip segmenata dodaje u poseban `SourceBuffer`; razdvajanje fMP4 kontejnera na elementarne tokove (softverski demux) radi medijski stek pregledača.

**OTT Client Middleware (C/C++17)** — implementira tim; u terminologiji Pred. 5/7 ovo je *DTV middleware u obliku OTT klijenta*:

| Modul | Analogija (Pred. 7) | Odgovornost | Glavni TR-SW |
| :--- | :--- | :--- | :--- |
| `I_WebControlAPI` | Comedia API / MAL | REST komande (`login`, `zap`, `epg` = `GET /api/epg?channel_id=<id>`, `record/*`, `recordings`, `copy`, `cut`, `delete`, `settings`, `schedule`, `channels/refresh`) + SSE push (`SIGNAL_LOST`, `KEY_ERROR`, `ZAP_READY`, `REC_STATUS`, `REC_DISK_LOW`, `SCHEDULE_REMINDER`, `CHANNELS_UPDATED`, `QUALITY_CHANGED`); vezan samo na `127.0.0.1`. | `TR-SW-24` |
| `I_LocalMediaStream` | izlaz Route-a ka playeru | Poslužuje lokalni `.mpd`, `init.mp4` i **dešifrovane** `.m4s` na `/media/live/...` i `/media/playback/...`; odvojen od komandnog API-ja. | `TR-SW-08` |
| `Service Control` (+ Discovery, Service List) | Scan Control + Service Control + SList | Preuzima i kešira listu kanala, mapira broj ↔ `channel_id`, izvršava `zap` sa `request_id` i otkazuje zastarele zahteve. | `TR-SW-05`, `TR-SW-25` |
| `Player & Route Manager` | Player Control + Xserv | Gradi i ruši putanju signala: Live sesija (Stream RX → dekripcija → LMS) ili Playback sesija (PVR Reader → dekripcija → LMS); tiha zamena ključa bez gašenja MSE sesije. Drži samo ključ aktivnog kanala — **bez keširanja**, pri svakoj promeni kanala ključ se ponovo pribavlja. | `TR-SW-06`, `TR-SW-07` |
| `Stream RX` | Producer iz Pred. 6 | Nit koja preuzima `.mpd`/`.m4s`, čita `X-Key-Id`, puni ograničene bafere; granata ka dekripciji (Live) i ka `PVR Writer`-u (snimanje); detekcija gubitka signala > 5 s. | `TR-SW-05`, `TR-SW-09`, `TR-SW-10` |
| `EPG Control` + `Event Info Cache` | EPG Control + Event Information DB | Preuzima EPG (`GET EPG`) pri pokretanju i periodično na svakih 30 min i kešira ga; Info Banner i EPG ekran čitaju samo keš preko `GET /api/epg`. | `TR-SW-09`, `TR-SW-24` |
| `PVR Control` | PVR Control | Start/pauza/stop, `PVR Writer` (Consumer, enkriptovani upis + `fsync`), `PVR Reader` (Producer za reprodukciju, seek na granicu segmenta), Copy/Cut/Delete, indeks snimaka po vlasniku; održava `.keys.json` **isključivo preko** `I_SystemCryptoPAL`. | `TR-SW-10`–`TR-SW-23` |
| `Reminder / Scheduler` | Reminder Control | Perzistentni termini, 5 validacija, događaj 60 s pre početka, automatski start/stop snimanja, propušteni termini. | `TR-SW-28` |
| `Setup` | Setup | Token (`chmod 600`), poslednji kanal, podešavanja; selektivno brisanje tokena pri `Log Out`-u. | `TR-SW-01`–`TR-SW-04` |
| `I_OttMiddlewareClient` + `Metadata Parser` | Table (PSI/SI) — u OTT-u JSON/MPD | Prijava, validacija tokena, lista kanala, EPG, ključ kanala; parsiranje JSON-a i MPD-a; timeout 5 s. | `TR-SW-01`, `TR-SW-02`, `TR-SW-06`, `TR-SW-09` |
| `Event Bus` | callbackovi/događaji MW-a | Observer: moduli objavljuju događaje, a SSE sloj ih asinhrono šalje Presenter-ima. | `TR-SW-24`, `TR-SW-25` |

### 4.3 Platform / PAL / OS

**Glue / wrapper sloj** (implementira tim; ≈ Comedia CHAL/TDAL iz Pred. 7). Middleware core poziva **samo** ove interfejse, nikad direktno `libcurl`, POSIX ili fajlove u `./sys_mem/`:

| Interfejs | Obmotava | Šta izlaže middleware-u |
| :--- | :--- | :--- |
| `I_SystemCryptoPAL` | XOR-128 rutine + fajlove `./sys_mem/keys/*.keys.json` | `decryptLive(buf, key)`, `createKeyTable`, `appendKeyEntry`, `closeKeyEntry`, `decryptRecordingSegment(recording_id, idx)` (sistemska funkcija za dekriptovanje), `cloneKeyTable`, `reindexKeyTable`, `deleteKeyTable`; kodovi `OK`, `ERR_KEY_MISSING`, `ERR_KEY_INVALID`. |
| `I_StoragePAL` | `realpath`, `statvfs`, `open/write/fsync/rename` | `resolveInternalPath` (odbija USB/eksterne putanje), `freeBytes`, `usageByOwner`, `atomicWrite`, `appendDurable`. |
| `I_HttpClient` | `libcurl` (+ OpenSSL za HTTPS) | `get/post` sa timeout-om, čitanje zaglavlja (`X-Key-Id`), prekid zahteva (`abort`). |
| `I_OsPAL` | `std::thread`, `mutex`, `condition_variable`, `steady_clock` | radne niti, ograničeni redovi, tajmeri. |

**Platforma** (dato / biblioteke): Linux kao *OS in the small*; *common libs* (TCP/IP, `libcurl`, OpenSSL, `nlohmann/json`, HTTP server biblioteka `cpp-httplib` — Q-42; Blink/V8 i Mesa/OpenGL unutar pregledača); *A/V SDK* je medijski stek pregledača (MSE + softverski demux + dekoderi). Naš middleware **ne demultipleksira**: segmente tretira kao neprozirne enkriptovane blokove i proverava samo ISO BMFF potpis (`moof`/`mdat`) posle dešifrovanja (`TR-SW-17`). `FFmpeg`/`ffprobe` se koriste **samo** u razvoju i testiranju (priprema i nezavisna provera medija), a ne u izvršnoj putanji.

**CA SDK → sistemski kripto modul:** u stvarnom uređaju ključevi i dešifrovanje bili bi u CA SDK-u / bezbednom okruženju (Pred. 5: „CA SDK… protected and distributed separately”). U projektu tu ulogu **simulira** `I_SystemCryptoPAL` sa ekskluzivnim pristupom direktorijumu `./sys_mem/keys/`. Direktorijum ima dozvole `0700` i vlasnik mu je korisnik pod kojim radi middleware proces. Nijedan drugi modul ne otvara te putanje, što proverava jedinični test.

**DTV SDK** ne postoji: nema tjunera, demultipleksera ni PID rutiranja.

### 4.4 Drivers / HAL

HAL je dat (Linux kernel drajveri, Pred. 5: `open`, `close`, `ioctl`, `read`, `write`); tim ga ne implementira.

| Blok | U O03 | Uloga u putanji signala |
| :--- | :--- | :--- |
| NIC | Ethernet / Wi-Fi drajver | Zamenjuje TUNER + DEMOD kao ulaz (*Reception*) |
| Disk | blokovski drajver + ext4 | Flash/Disk iz modela uređaja: snimci, token, podešavanja, `sys_mem` |
| VDEC | VA-API (HW) ili softverski dekoder pregledača | H.264 → YUV 4:2:0 frejmovi |
| ADEC / audio | softversko AAC dekodiranje + ALSA/PipeWire | PCM → zvučnici |
| GPU | DRM/KMS + Mesa | kompozicija video sloja i OSD-a → HDMI TX |
| HMI | USB HID (evdev) | tastatura kao daljinski upravljač |
| TUNER, HW DEMUX, CAS | — | ne postoje u OTT-u (NFR-14); softverski demux je u A/V SDK-u (Sek. 4.3) |

---

## 5. Procesi, niti i lokacije podataka

### 5.1 Procesi

| Proces | Sadrži | Komunikacija |
| :--- | :--- | :--- |
| **P1 — Chromium (kiosk)** | Live TV Web App, Shaka Player, MSE, dekoderi | `127.0.0.1:8090`: Web UI, REST, SSE (C&C) i `127.0.0.1:8091`: `/media/*` (Data) ka P2 |
| **P2 — `ott_mw` (C/C++17)** | ceo OTT Client Middleware + glue/PAL sloj | HTTP ka P3 / javnim tokovima; fajl sistem |
| **P3 — simulirani head-end** *(van „uređaja”, može na istom PC-ju)* | OTT MW REST server + DASH server sa XOR-128 i rotacijom ključa | HTTP; za demo prekida mreže zaustavlja se ili blokira (npr. `iptables` / gašenje procesa) |

### 5.2 Niti u P2 (Producer–Consumer, Pred. 6)

* **HTTP/SSE server nit(i)** — prihvataju komande, vraćaju `202 Accepted` + `request_id` za duge operacije (Pred./Instr.: prihvatanje zahteva ≠ završetak).
* **Stream RX nit** (Producer) — po jedna za aktivnu Live sesiju; piše u dva ograničena reda: `liveQueue` i `pvrQueue` (samo dok snimanje traje).
* **Live serve** (Consumer) — uzima iz `liveQueue`, poziva `I_SystemCryptoPAL`, predaje `I_LocalMediaStream`-u.
* **PVR Writer nit** (Consumer) — uzima iz `pvrQueue`, upisuje enkriptovano + `fsync`, ažurira tabelu ključeva.
* **PVR Reader** (Producer za reprodukciju) — na zahtev `/media/playback/...` čita segment i poziva sistemsku funkciju za dekriptovanje.
* **Worker pool** — Copy, Cut, EPG/ključ zahtevi; podržava `abort` preko `request_id`.
* **Scheduler nit** — tajmeri `Reminder`-a (60 s upozorenje, start/stop).

### 5.3 Lokacije podataka (Shared memory iz modela uređaja)

| Podatak | Lokacija | Vlasnik (jedini pisac) |
| :--- | :--- | :--- |
| Trenutni ključ kanala (Live) | RAM procesa P2 | `Player & Route Manager` preko `I_SystemCryptoPAL` |
| Token sesije | `<data_root>/state/session.token` (`0600`) | `Setup` |
| Podešavanja, poslednji kanal, termini, keš liste kanala | `<data_root>/state/settings.json`, `schedule.json`, `channels_cache.json` | `Setup`, `Reminder`, `Service Control` |
| Enkriptovani snimci + metapodaci | `<data_root>/recordings/` (ili interna lokacija iz Settings-a) | `PVR Control` preko `I_StoragePAL` |
| Tabele ključeva snimaka | `<data_root>/sys_mem/keys/<recording_id>.keys.json` (`0700` dir) | **isključivo** `I_SystemCryptoPAL` |

> Sve putanje su u `config/receiver.json` (`data_root` = `~/.local/share/o03-receiver`); snimci su u `<data_root>/recordings/`, a tabele ključeva u `<data_root>/sys_mem/keys/`. Opis: [interfaces.md](./interfaces.md) Sek. 6.

---

## 6. Interfejsi između slojeva

| Granica | Interfejs | Smer | Tip poziva |
| :--- | :--- | :--- | :--- |
| App → MW | `I_WebControlAPI` REST | komanda | asinhrono: odgovor `200` (trenutno) ili `202 + request_id` (dugo) |
| MW → App | `I_WebControlAPI` SSE | događaj | push JSON `{type, request_id?, payload}` |
| Player → MW | `I_LocalMediaStream` | Data | HTTP GET `.mpd`/`init.mp4`/`.m4s` |
| MW core → spoljni server | `I_OttMiddlewareClient` → `I_HttpClient` | C&C/Metadata | sinhrono u radnoj niti, timeout 5 s, `abort` |
| MW core → PAL (kripto) | `I_SystemCryptoPAL` | Data + ključevi | sinhrono u niti potrošača, povratni kod `OK` / `ERR_KEY_*` |
| MW core → PAL (skladište) | `I_StoragePAL` | Data + metapodaci | sinhrono u radnoj niti |
| PAL → HAL | POSIX (`open/read/write/fsync/ioctl`), soketi | — | dato od OS-a |

Tačni JSON formati zahteva, odgovora i grešaka definišu se uz UML sekvence (Sekcija 10) i dele se u timu kao ugovor interfejsa pre paralelnog rada.

---

## 7. Primeri call stack-a kroz slojeve

Po uzoru na primer iz Predavanja 5 (`startService()` → `Nexus_ParserBand_SetSettings` → demux drajver): viši slojevi imaju malo smislenih poziva, a niži duže i konkretnije sekvence. Imena funkcija su **predlog** i biće potvrđena u UML sekvencama.

### 7.1 Channel Up na zaštićenom kanalu (`REQ-08`, `REQ-09`, `REQ-03`)

| Sloj | Poziv |
| :--- | :--- |
| HAL | USB HID → evdev → Chromium `KeyboardEvent('ArrowUp')` |
| App | `KeyRouter` → `ZapperPresenter.onChannelUp()` → odmah ažurira OSD, pokreće 500 ms debounce → `MwClient.zap(channel_id, request_id)` |
| AL — MW API | `POST /api/zap` → `202 {request_id}` |
| AL — MW core | `ServiceControl.changeChannel()` → otkazuje stariji `request_id` → `PlayerRouteManager.startLive(channel)` → `OttMwClient.getChannelKey(channel_id, key_id)` → `StreamRx.start(mpd_url)` |
| PAL — glue | `I_HttpClient.get()` → `libcurl` · `I_SystemCryptoPAL.decryptLive(segment, key)` |
| PAL — platforma | soketi / TCP/IP stek (Common libs) |
| HAL | NIC drajver (`read`/`write` nad soketom) |
| Povratak | `EventBus.publish(ZAP_READY)` → SSE → `ZapperPresenter` → `player.load('/media/live/<id>/manifest.mpd')` (Shaka Player) → MSE → VDEC/ADEC → GPU → HDMI |

### 7.2 Play snimka sa nedostajućom tabelom ključeva (`REQ-30`, `REQ-31`)

| Sloj | Poziv |
| :--- | :--- |
| App | `RecordingsPresenter.onPlay(recording_id)` → `MwClient.play()` |
| AL — MW core | `PVRControl.openPlayback(recording_id, owner)` (provera vlasništva) → `PlayerRouteManager.startPlayback()` |
| AL — MW API | Shaka Player traži `/media/playback/<id>/seg_00001.m4s` → `PVRReader.readSegment(1)` |
| PAL — glue | `I_SystemCryptoPAL.decryptRecordingSegment(id, 1)` → `.keys.json` ne postoji → `ERR_KEY_MISSING` |
| AL — MW | `I_LocalMediaStream` prekida isporuku · `EventBus.publish(KEY_ERROR)` |
| App | SSE `KEY_ERROR` → View: *"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."* |

---

## 8. Arhitektonske odluke

| ID | Odluka | Obrazloženje | Status |
| :--- | :--- | :--- | :--- |
| AD-01 | Tri procesa (Chromium, `ott_mw`, simulirani head-end); MW sluša samo na `127.0.0.1` | Pad UI-ja ne ruši snimanje; head-end je spolja i može se „isključiti” za demo prekida mreže | Predlog |
| AD-02 | Dešifrovanje Live toka i snimaka u MW/PAL-u, nikad u pregledaču | Ključevi ne ulaze u aplikacioni sloj (`NFR-07`, `TR-SW-08`). **Ograničenje:** dešifrovani segmenti na `localhost` dostupni su lokalnim procesima — prihvatljivo za simulaciju, a u stvarnom uređaju rešava se zaštićenom putanjom (secure video path). | Usvojeno (TR-SW) |
| AD-03 | Odvojeni prefiksi `/api` + `/api/events` (C&C) i `/media` (Data) | Instrukcije: komandni i medijski tok razdvojiti u dizajnu | Usvojeno (TR-SW) |
| AD-04 | Snimak se čuva kao **paket** `recordings/<YYYY:MM:DD_HH:MM_CHANNEL>/`: `init_<n>.mp4`, enkriptovani `seg_<idx>.m4s` i `recording.json` (vlasnik, kanal, emisija, trajanja segmenata, periodi). Reprodukcija koristi **generisani multi-Period MPD**, sa novim periodom posle svake promene kanala i svakog nastavka posle pauze | Promena kanala i pauza prave diskontinuitet vremenskih oznaka (`tfdt`) i mogu zahtevati novi `init`; multi-Period MPD je standardni DASH način. Seek i Cut po indeksu segmenta direktno se poklapaju sa `segment_start`/`segment_end` iz `.keys.json`. | **Usvojeno** (Q-53; format: `interfaces.md` Sek. 6) |
| AD-05 | Tabela ključeva i indeks segmenata upisuju se atomično (tmp → `fsync` → `rename` → `fsync` direktorijuma); segment se upisuje pre unosa u indeks | Nagli prekid ostavlja konzistentno stanje: indeks nikad ne pokazuje na nepostojeći segment (`NFR-09`, `TR-SW-12`) | Predlog |
| AD-06 | Svaka asinhrona komanda nosi rastući `request_id`; zastareli odgovori se odbacuju i u MW-u i u Presenter-u | Brz zapping i promena izbora pre završetka operacije (`TR-SW-25`, Instr.) | Usvojeno (TR-SW) |
| AD-07 | Snimanje neenkriptovanog kanala (CH4) | Lokalno šifrovanje slučajnim ključem po bloku, `key_id < 0` (Q-55, Q-114) | Usvojeno |
| AD-08 | Head-end pakuje **odvojene video i audio trake** (dva *AdaptationSet*-a, fMP4/CMAF) sa **istim trajanjem segmenta** i istim brojem segmenta za isti vremenski interval; oba segmenta sa istim indeksom šifruju se istim `key_id`. `Stream RX` preuzima obe trake, a snimak čuva `video/` i `audio/` segmente sa zajedničkim indeksom, pa jedan unos u `.keys.json` (`segment_start`–`segment_end`) važi za obe trake | Predavanje 2: *„OTT commonly stores separate tracks”*, a video i audio fragment pokrivaju isti vremenski isečak. `FFmpeg` DASH muxer i podrazumevano piše odvojene segmente po toku (`chunk-stream0-*`, `chunk-stream1-*`). Alternativa (multipleksiran fMP4 sa obe trake u jednom segmentu) uprostila bi PVR, ali je manje standardna; njena podrška u Shaka Player-u nije proverena | **Usvojeno** (Q-54) |

---

## 9. Sledljivost blokova ka zahtevima

| Blok | TR-SW | REQ | NFR |
| :--- | :--- | :--- | :--- |
| Live TV Web App (MVP, KeyRouter) | 26 | 08–19, 29, 32, 33, 39 | 01–04 |
| `I_WebControlAPI` + Event Bus | 24, 25, 29, 30 | 01–49 | 01, 02 |
| `I_LocalMediaStream` | 08 | 03, 30 | 14 |
| `Service Control` | 05, 25 | 03, 07–12 | 02 |
| `Player & Route Manager` + `Stream RX` | 05–07, 09, 10 | 03–06, 20 | 05, 10, 11 |
| `EPG Control` | 09 | 14, 17, 18 | 05 |
| `PVR Control` (Writer/Reader) | 10–23 | 20–34, 36–38 | 04, 06, 09, 11, 13 |
| `Reminder / Scheduler` | 28 | 43–47 | 03, 13 |
| `Setup` | 01–04 | 01, 02, 07, 35, 40, 41 | 08, 12 |
| `I_OttMiddlewareClient` | 01, 02, 06, 09 | 01–06 | 05 |
| `I_SystemCryptoPAL` | 06, 11, 13, 16, 17, 21–23 | 03, 21, 22, 30, 31 | 06, 07, 12 |
| `I_StoragePAL` | 12, 14, 19, 20, 27 | 21, 24, 27, 28, 42 | 06, 08, 09, 13 |

---

## 10. Naredni koraci u Fazi 5

1. ~~Dataflow / signal path dijagrami~~ — **urađeno** u [dataflow_signal_path.md](./dataflow_signal_path.md) (DF-1 do DF-5).
2. ~~UML sekvence na nivou API poziva~~ — **urađeno** u [sequence_state_diagrams.md](./sequence_state_diagrams.md) (SEQ-1 – SEQ-6).
3. ~~Dijagram stanja~~ — **urađeno** (ST-1 aplikacija, ST-2 snimanje, ST-3 Live signal).
4. ~~JSON ugovori interfejsa~~ — **urađeno** u [interfaces.md](./interfaces.md) v0.2.

Faza 5 je time završena; sledi implementacija (Faza 6).

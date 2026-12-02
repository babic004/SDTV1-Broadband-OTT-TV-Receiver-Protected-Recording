# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Tehnički i softverski zahtevi, postulati arhitekture i interfejsa (*Technical & Software Requirements — TR-SW*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 4.2

---

## 1. Svrha i struktura dokumenta

Ovaj dokument definiše tehničke postulate, arhitekturnu organizaciju i atomske tehničko-softverske zahteve (`TR-SW-01`–`TR-SW-50`) za projekat **O03** (*Linux + Web*), gde su `TR-SW-01`–`TR-SW-43` i `TR-SW-46`–`TR-SW-50` (`48` zahteva) implementirani u verziji **v1.1**, dok `TR-SW-44`–`TR-SW-45` predstavljaju planirana proširenja za narednu verziju.

Dokument je organizovan u dve komplementarne celine:
1. **Arhitekturni i tehnološki postulati (Sekcije 2–7)** — razdvajanje razvojnog i izvršnog okruženja, izabrani standardi i formati podataka, četvoroslojna organizacija softvera, putanja signala (*Data* vs. *Metadata*), ključni logički interfejsi i obavezni dizajn šabloni.
2. **Atomski tehnički softverski zahtevi po domenima (Sekcija 8)** — `TR-SW-01`–`TR-SW-50` koji opisuju konkretan softverski mehanizam realizacije zahteva iz [FR.md](./FR.md) i [NFR.md](./NFR.md) (endpointi, protokoli, strukture podataka, niti, sistemski pozivi, kriptografske i UI mehanike), usklađeni sa stvarnom implementacijom i ugovorom interfejsa [interfaces.md](./interfaces.md).

Nefunkcionalni zahtevi i merljiva ograničenja kvaliteta izdvojeni su u poseban dokument [NFR.md](./NFR.md).

---

## 2. Razdvajanje razvojnog i izvršnog okruženja

U skladu sa projektnim smernicama, jasno se razdvajaju alati za razvoj i prevođenje od ciljnog okruženja za demonstraciju:

| Okruženje | Specifikacija i komponente | Uloga |
| :--- | :--- | :--- |
| **Izvršno okruženje (Target / Demo)** | PC sa **Ubuntu 24.04.5 LTS** (64-bit), HDMI izlaz (ekran/projektor), audio izlaz (zvučnici), tastatura kao daljinski upravljač. Pokreću se: lokalni **C/C++17 Middleware servis (`o03_receiver`)**, **Chromium/Chrome** (`--kiosk`, odvojen korisnički profil) za Web App/OSD + HTML5 `<video>`, i lokalni simulirani MPEG-DASH + OTT MW server (`headend/headend.py`). | Izvršavanje aplikacije i ponovljiva 5-minutna demonstracija uživo. |
| **Razvojno okruženje (Host / Dev)** | Ubuntu 24.04.5 LTS / 26.04.1 LTS (64-bit), `g++`/`clang++` (**C++17**), `CMake` + `Make`/`CTest`, `pkg-config`, `cpp-httplib` (sa OpenSSL-om), `libcurl`, `nlohmann/json` ($\ge 3.10$), GoogleTest (`libgtest-dev`), Git, Chrome DevTools (Console/Network), `gdb`/logovi, `FFmpeg` i `ffprobe`. | Pisanje koda, prevođenje, priprema test-medija, jedinično/integraciono testiranje i nezavisna verifikacija medija. |

---

## 3. Standardi, protokoli i formati podataka

### 3.1 Mrežni i OTT streaming stek
* **Transport i isporuka:** `IP → TCP → HTTP/1.1` (one-to-one *pull* model; bez broadcast RF front-enda, tjunera, demodulatora i hardverskog DVB CAS-a).
* **Adaptivni streaming protokol ka prijemniku (odluka tima 30.11.2026, Q-109, Q-130):** **svi kanali** koje servira head-end (CH1–CH4 i dodatni lokalni kanali) isporučuju se kao **MPEG-DASH** — manifest **MPD** (`.mpd`) i fMP4/CMAF segmenti (`init-<rep>.mp4`, `init-audio.mp4` + `.m4s`) — kako bi C++ middleware, XOR-128, provera `moof`/`mdat`, PVR i `Cut` bili jednoobrazni. **HLS** (`.m3u8`) je format izvora koje head-end preuzima pri pripremi medija, a Shaka Player u Web UI-ju podržava oba protokola (status pitanja `Q-118` predviđen za potvrdu na konsultacijama).
* **Head-end, ABR lestvica i kanali (odluke tima 30.11–02.12.2026, Q-103, Q-109–Q-115, Q-128–Q-132):**
  * Lista kanala učitava se iz konfiguracionog fajla **`channels.json`**, što omogućava dodavanje lokalnih kanala sa diska head-end-a.
  * **Adaptive streaming (Q-130, Q-132):** svaki kanal se priprema u **ABR lestvici** iz `headend/headend_config.json` (`abr_ladder`): `v1080` (`1920×1080`, `4500k`), `v720` (`1280×720`, `2500k`), `v540` (`960×540`, `1400k`), `v360` (`640×360`, `600k`) — svi sa `25 fps`, H.264 Main `yuv420p`, istim odnosom stranica `16:9`, zatvorenim GOP-om `2 s` (`-sc_threshold 0`) i zajedničkom audio trakom (`AAC-LC 48 kHz` stereo). Pošto su segmenti poravnati, promena kvaliteta je moguća na svakoj granici segmenta, a `key_id` zavisi samo od broja segmenta `n`. **Kvalitet bira C++ middleware** (`AbrController`, `TR-SW-48`), dok Shaka ima isključen sopstveni ABR i prati MW izbor. Stari jednokvalitetni kanali (`init-video.mp4`, `video/`) i dalje rade kao jedan `<Representation id="video">`. Za demo se propusnost linka simuliše putem `POST /admin/bandwidth`.
  * **Dodavanje kanala tokom rada (odluke tima 01–02.12.2026, Q-128–Q-131):** alat `scripts/yt_dl.py` preuzima video preko `yt-dlp`, transkoduje ga u **istu ABR lestvicu** kao CH1–CH4 (vršni MP4 profil `1920×1080` kopira u `v1080` i enkodira niže nivoe), atomično upisuje medije u `headend/media/<channel_id>/` i `channels.json`, te osvežava head-end (`POST /admin/reload`) i prijemnik (`POST /api/channels/refresh`, `TR-SW-14`). Direktorijum `headend/media/` nije u git repozitorijumu (Q-131).
  * **Demo kanali (4):** pripremljeni **jednokratno, lokalno na disku head-end-a** preuzimanjem sa zadatih HLS izvora, pa demonstracija i simulacija prekida mreže **ne zavise od interneta**:

    | Kanal | Izvor (`test_specification.md`) | Zaštita na head-end-u |
    | :--- | :--- | :--- |
    | **CH1** | Kaltura 1 | kriptovan XOR-128, rotacija ključa |
    | **CH2** | Kaltura 2 | kriptovan XOR-128, rotacija ključa |
    | **CH3** | Longtailvideo | kriptovan XOR-128, rotacija ključa |
    | **CH4** | Vodobox | **nekriptovan** (`key_id = 0`) — prikaz rada sa neenkriptovanim kanalom |
  * **Priprema medija:** jednokratno **offline transkodiranje** `FFmpeg` skriptom (`scripts/prepare_media.py`) u 4 ABR nivoa (`TR-SW-47`). Niži izvori (CH1–CH3) se skaliraju do vrha lestvice (`1080p`), dok se CH4 spušta sa 4K pre generisanja lestvice (Q-79, odluka tima).
  * **Live simulacija:** kratki VOD snimci ponavljaju se u petlji preko dinamičkog kliznog MPD manifesta sa prozorom od 5 segmenata i rastućim indeksom segmenta `n` (`n mod N`).
  * **EPG:** head-end dinamički generiše simulirani EPG vezan za sistemsko vreme, u **blokovima od 15 minuta**, za narednih `24 h` svih kanala.
  * Titlovi iz izvora nisu podržani (Q-104).
* **Neenkriptovani kanal (Q-100, Q-114):** CH4 (`encrypted: false`, `key_id == 0`) gleda se bez pribavljanja ključa i bez dekripcije u Live TV putanji, ali prolazi kroz C++ middleware (`LiveReceiver` → `LocalMediaStream`) radi jedinstvene putanje snimanja. **Pri snimanju** `PvrControl` pre upisa na disk šifruje njegove segmente lokalno generisanim slučajnim 128-bitnim ključem (`TR-SW-16`, `TR-SW-19`).
* **Kodeci i kontinuitet snimka:** Svi kanali dele ujednačen bazni profil (`H.264 Main @ 25 fps`, `AAC-LC 48 kHz stereo`, GOP `2 s`), dok različiti `timescale`, `presentationTimeOffset` i promene ABR kvaliteta (`width`, `height`, `bandwidth`) ostaju izolovani u posebnim DASH `<Period>` blokovima snimka (`TR-SW-19`, `TR-SW-50`).
* **Metapodaci i upravljanje (OTT MW REST API):** `HTTP/1.1` + **JSON** nad REST resursima (`LOG IN`, `LOG OUT`, `GET SERVICES`, `GET EPG`, `GET CHANNEL KEY`); tačne putanje i tela definisani su u [interfaces.md](./interfaces.md) Sek. 2.

### 3.2 Custom enkripcija, periodična rotacija ključeva i sistemska JSON tabela ključeva
* **Demonstracija pogrešnog ključa (Q-02, Q-106, Q-107, Q-116, Q-117):** simulirani head-end izlaže `POST /admin/corrupt-key` (`{"enabled": true|false, "channel_id": "ch1"}`), koji kvari oba vraćena ključa (`current` i `next`). Kada dešifrovani segment ne prođe proveru `moof`/`mdat` (`TR-SW-11`), prijemnik prikazuje **"No Signal"** i na svake `2 s` poziva `GET CHANNEL KEY`; tiha obnova zastarelog ključa (`TR-SW-10`) nastavlja da radi neprimetno u redovnoj rotaciji.
* **Algoritam enkripcije:** Višebajtni **XOR-128** sa ključem dužine **16 bajtova** primenjen ciklično na **sve bajtove** svakog `.m4s` segmenta (uključujući `moof`), uvek od bajta `0` na nivou segmenta: `out[i] = in[i] XOR key[i mod 16]`; `init-*.mp4` segmenti se ne šifruju. Head-end šifruje **u letu** pri isporuci segmenta i rotira ključ na svakih **8 segmenata (`16 s`)** na granici segmenta (Q-22–Q-25).
* **Rotacija ključeva po kanalu i `key_id`:** Svaki enkriptovani segment nosi celobrojnu oznaku **`key_id` (`int32_t`)** u HTTP zaglavlju `X-Key-Id` (Q-114): `> 0` za ključeve head-end-a (`CH1`–`CH3`), `0` za nekriptovan Live TV prenos (`CH4`) i `SIGNAL LOST` segmente u snimku (Q-124), a **negativne vrednosti** (`-1, -2, ...` po neprekidnom bloku snimanja, Q-122) za lokalno generisane ključeve pri snimanju nekriptovanih kanala. `GET CHANNEL KEY` vraća `current` i `next` ključ; `next` se čuva u RAM-u sesije radi rotacije bez čekanja.
* **Skladištenje snimaka i JSON tabela ključeva:**
  * Enkriptovani snimak čuva se isključivo na internom skladištu (`~/.local/share/o03-receiver/recordings/` ili zadatom internom poddirektorijumu) kao Multi-Period direktorijum (`recording.json` + `p000/`, `p001/`, ... sa `init-*.mp4`, `video/*.m4s`, `audio/*.m4s`).
  * Prateća **tabela ključeva** čuva se odvojeno u simuliranoj sistemskoj memoriji (`./sys_mem/keys/<recording_id>.keys.json`, direktorijum sa dozvolama `0700`, fajl sa `0600`) sa poljima `recording_id`, `owner`, `algorithm: "XOR-128"` i `entries[]` (`segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`).
  * Web UI nema direktan pristup sistemskoj memoriji ni ključevima — dešifrovanje se obavlja isključivo u PAL sloju (`I_SystemCryptoPAL`).

---

## 4. Slojevita arhitektura i podela odgovornosti (Host SW stek)

U skladu sa principima iz Predavanja 5–7 i smernicama za varijantu **Linux + Web**, softver je organizovan u četiri jasno razdvojena sloja (`middleware/CMakeLists.txt` i `web/js/`):

| Sloj | Tehnologija | Odgovornost i moduli | Implementacija / Biblioteka / Simulacija |
| :--- | :--- | :--- | :--- |
| **1. Aplikacija** (*Live TV Web App / OSD*) | HTML5, CSS3, ES6 JavaScript (Chromium) | Korisnička interakcija (`KeyboardEvent`), MVP rutiranje ekrana (`main.js`, `model.js`, `player.js`, `router.js`, `ui.js`, `screens/{login,live,channel_list,epg,recordings,playback,settings,dialogs}.js`) i prikaz videa u HTML5 `<video>`. Bez kriptografije, disk I/O i parsiranja toka. | **Implementirano:** Web OSD i MVP kontroleri.<br>**Biblioteka:** Shaka Player `5.3.6` (`abr.enabled=false`) + HTML5 `<video>` / MSE + Web Audio API. |
| **2. Middleware / AL** (*`o03_receiver`*) | C++17 | Jezgro poslovne logike: `mw/receiver`, `mw/setup`, `mw/ott_client`, `mw/service_control`, `mw/epg_control`, `mw/abr_controller`, `mw/live_receiver`, `mw/pvr_control`, `mw/reminder`, `mw/event_bus`, uz API most `api/{web_control_api,local_media_stream}` i `util/{config,files,log,mp4}`. | **Implementirano:** Svi MW, API i `util` moduli (`o03_core`).<br>**Biblioteka:** `cpp-httplib` (sa OpenSSL-om i `ThreadPool(16)` — REST, SSE, mediji) i `nlohmann/json`. |
| **3. Platform / PAL / OS** (*Platformski i wrapper sloj*) | C++17, POSIX/Linux | Izolacija zavisnosti kroz PAL omotače: `pal/system_crypto_pal` (XOR-128 dekripcija/enkripcija i ekskluzivni pristup `.keys.json`), `pal/storage_pal` (`weakly_canonical` Storage Guard, `statvfs` nadzor $500\text{ MB}$, `directorySize`), `pal/http_client` (`libcurl`, podrazumevani i per-request timeout, Bearer) i POSIX niti/sinhronizacija. | **Implementirano:** PAL wrapper klase i kripto/storage zaštita.<br>**Biblioteka:** `libcurl`, POSIX (`fcntl`/`fsync`/`statvfs`), OpenSSL, `GTest`/`CTest`.<br>**Simulirano:** `./sys_mem/keys/` i lokalni Python head-end (`headend/headend.py` + `LinkShaper`). |
| **4. Drivers / HAL** | Linux Kernel (`Ubuntu 24.04.5 LTS`) | TCP/IP mrežni stek, GPU kompozicija videa i OSD sloja ka HDMI izlazu, audio podsistem (ALSA/PipeWire), blokovski I/O diska, HID tastatura. | **Dato od OS-a / hardvera** (ne implementira se). |

---

## 5. Putanja signala i razdvajanje tokova (Data vs. Metadata)

Sistem strogo razdvaja **komandno-metapodatkovni tok (C&C / Metadata)** od **medijskog toka podataka (Data / Signal Path)**:

1. **Komandni i metapodatkovni tok (C&C / Metadata):**
   * *Web UI ↔ C++ Middleware (`127.0.0.1:8090`):* lokalni **HTTP REST** (`session`, `auth/{login,logout}`, `channels`, `channels/refresh`, `zap`, `epg`, `status`, `record/{start,pause,resume,stop,save}`, `recordings/{play,copy,cut,delete}`, `settings`, `storage`, `schedule`, `schedule/{id}/extend`, `schedule/{id}/decision`) i **SSE** (`/api/events`) sa **13** tipova događaja (`ZAP_READY`, `QUALITY_CHANGED`, `SIGNAL_LOST`, `SIGNAL_RESTORED`, `REC_STATUS`, `REC_DISK_LOW`, `REC_SPACE_LOW`, `KEY_ERROR`, `OP_DONE`, `OP_FAILED`, `SCHEDULE_REMINDER`, `SCHEDULE_END_REMINDER`, `CHANNELS_UPDATED`).
   * *C++ Middleware ↔ OTT MW Server (`127.0.0.1:8080`):* `HTTP/JSON` REST za `LOG IN`, `GET SERVICES`, `GET EPG` i `GET CHANNEL KEY`.
2. **Medijski tok podataka (Signal Path — Consumption):**
   * **Live TV putanja:** `DASH ABR Head-end (.m4s)` → `LiveReceiver::run()` + `AbrController` (meri propusnost, bira `repId`, preuzima od `liveEdge - 3` i u letu preko `SystemCryptoPal::decryptLive()` dešifruje uz proveru `moof`/`mdat`) → ograničeni **RAM keš od `40` segmenata (`kCacheSegments = 40`, mapirano po `(n, repId)`)** → `LocalMediaStream (:8091)` (čeka do `1500 ms` ili preuzima starije segmente na zahtev do `edge - 25`) → `Shaka Player (abr.enabled=false) / MSE (<video>)` → `HDMI / Zvučnici`.
   * **Paralelna putanja snimanja (Live + PVR):** Posle validacije u `LiveReceiver::fetchSegment()`, isti sirovi **enkriptovani** `.m4s` segmenti gledanog kvaliteta granaju se preko `LiveSink::onLiveSegment()` u ograničeni red `pvrQueue` (`kQueueLimit = 16`), odakle potrošačka nit `writer_` upisuje segmente na interni disk (otvarajući novi Period na promenu kanala, pauzu ili kvaliteta i lokalno XOR-šifrujući nekriptovane kanale) i ažurira `.keys.json`; paralelna nit `slate_` u stanju `NoSignal` na svake `2 s` generiše `SIGNAL LOST` segmente sa `key_id = 0`.
   * **Putanja reprodukcije snimka (Online i Offline):** `Interni disk (enkriptovani .m4s)` → `PvrControl::playbackSegment()` → `SystemCryptoPal::decryptRecordingSegment()` (čita `.keys.json` i XOR-dešifruje u RAM-u) → `LocalMediaStream (:8091)` → `Shaka Player / MSE (<video>)` → `HDMI / Zvučnici`.

---

## 6. Ključni logički interfejsi sistema

Detaljni potpisi endpointa i JSON šeme definisani su u [interfaces.md](./interfaces.md); na nivou arhitekture razgraničava se pet logičkih interfejsa:

| Interfejs | Granica | Uloga |
| :--- | :--- | :--- |
| **`I_WebControlAPI`** | Web UI ↔ C++ MW (`api/web_control_api.cpp`) | Lokalni HTTP REST + SSE (JSON) interfejs na portu `8090` za statički UI, korisničke komande, `request_id` praćenje i asinhrono obaveštavanje preko `/api/events`. |
| **`I_LocalMediaStream`** | Browser Shaka Player ↔ C++ MW (`api/local_media_stream.cpp`) | Lokalni HTTP medijski server na portu `8091` (`/media/live/...` i `/media/playback/...`) koji servira dešifrovani MPD, `init-<rep>.mp4` i `.m4s` segmente uz CORS `http://127.0.0.1:8090`. |
| **`I_OttMiddlewareClient`** | C++ MW ↔ OTT MW REST Server (`mw/ott_client.cpp`) | Klijentski interfejs preko `HttpClient` za prijavu, dobavljanje liste kanala, EPG rasporeda, periodičnih ključeva kanala i DASH medija sa head-end-a. |
| **`I_SystemCryptoPAL`** | C++ MW ↔ Platformski kripto modul (`pal/system_crypto_pal.cpp`) | Izlaže `decryptLive`, `decryptRecordingSegment`, lokalno XOR šifrovanje i ekskluzivno upravljanje `.keys.json` tabelama u izolovanom direktorijumu sistemske memorije (`0700`/`0600`). |
| **`I_StoragePAL`** | C++ MW ↔ OS fajl sistem (`pal/storage_pal.cpp`, `util/files.cpp`) | Izolacija internog skladišta (`weakly_canonical`), `statvfs` nadzor $500\text{ MB}$ rezerve, obračun zauzeća i atomični/trajni upisi (`fsync`, `rename`). |

---

## 7. Obavezni dizajn šabloni (problem i primena u rešenju)

1. **Model–View–Presenter (MVP) — u Web aplikacionom sloju:**
   * *Koji problem rešava:* Sprečava mešanje DOM/CSS prikaza sa poslovnom logikom, navigacijom menija i mrežnim pozivima; omogućava nezavisno testiranje ekrana.
   * *Gde se vidi u rešenju:* `View` (DOM/CSS elementi ekrana) samo renderuje stanje i prosleđuje `KeyboardEvent` preko `normalizeKey`; `Presenter` klase (`LiveScreen`, `ChannelListScreen`, `EpgScreen`, `RecordingsScreen`, `PlaybackScreen`, `SettingsScreen`, dijalozi) upravljaju tajmerima (`500 ms` debounce, `2 s` numerički unos/volume, `3 s` ABR `#notice`, `5 s` Info Banner, `4 s` playback OSD) i pozivaju `Model` (`model.js`).
2. **Producer–Consumer — u medijskoj putanji (C++ Middleware):**
   * *Koji problem rešava:* Odvaja ritam mrežnog preuzimanja segmenata od posluživanja ka pregledaču i sporijeg disk upisa snimka, sprečavajući blokiranje toka.
   * *Gde se vidi u rešenju:* Nit `LiveReceiver::run()` kao *Producer* puni ograničeni `40`-segmentni RAM keš (`kCacheSegments = 40`) za `LocalMediaStream` (sinhronizovan pomoću `std::mutex` + `segmentReady` `condition_variable`) i istovremeno preko `onLiveSegment()` puni `pvrQueue` (`kQueueLimit = 16`), iz kog potrošačka nit `PvrControl::writer_` upisuje segmente na disk.
3. **Observer / Asinhroni Callback i Event Bus — između slojeva:**
   * *Koji problem rešava:* Obezbeđuje da duge mrežne i disk operacije ne zamrzavaju UI i omogućava asinhrono obaveštavanje o greškama, alarmima, promenama kvaliteta i stanjima.
   * *Gde se vidi u rešenju:* `EventBus` (`mw/event_bus.cpp`) prima događaje modula (`LiveReceiver`, `PvrControl`, `Reminder`, `Receiver`) i prosleđuje ih kao SSE stream (`/api/events`) `Model` sloju (`ZAP_READY`, `QUALITY_CHANGED`, `SIGNAL_LOST`, `SIGNAL_RESTORED`, `REC_STATUS`, `REC_DISK_LOW`, `REC_SPACE_LOW`, `KEY_ERROR`, `OP_DONE`, `OP_FAILED`, `SCHEDULE_REMINDER`, `SCHEDULE_END_REMINDER`, `CHANNELS_UPDATED`).
4. **Wrapper / Glue (Adapter & Facade) — u PAL sloju:**
   * *Koji problem rešava:* Štiti prenosivu C++ middleware logiku od detalja OS-a i spoljnih biblioteka.
   * *Gde se vidi u rešenju:* `SystemCryptoPal`, `StoragePal`, `HttpClient` i `util/mp4` obmotavaju `statvfs`, `weakly_canonical`, `fsync`, `libcurl`, ISO BMFF manipulaciju (`tfdt`/`mfhd`/`sidx`) i XOR kripto rutine, tako da se npr. zamena XOR-128 algoritma sa AES-128-CTR vrši na jednom mestu bez promene middleware-a.

---

## 8. Tehnički softverski zahtevi po domenima (`TR-SW-01`–`TR-SW-50`)

Ova sekcija definiše atomske tehničke i softverske zahteve (`TR-SW-01`–`TR-SW-50`) izvedene iz funkcionalnih zahteva ([FR.md](./FR.md)) i nefunkcionalnih zahteva ([NFR.md](./NFR.md)).

### 8.1 Pokretanje sistema, sesija i konfiguracija (`TR-SW-01`–`TR-SW-06`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-01** | Konfiguracija procesa, HTTP serveri i strukturisano logovanje | C++17 izvršni proces `o03_receiver` pri pokretanju učitava JSON konfiguraciju (`config/receiver.json`, uključujući `storage.min_free_mb: 500` i `storage.warn_free_minutes: 60`), inicijalizuje logovanje u `logs/mw.log` i standardni izlaz (`<ISO-vreme> <NIVO> <MODUL> <poruka>`) i pokreće dva `cpp-httplib` servera sa po `ThreadPool(16)` na `127.0.0.1:8090` (UI/API) i `127.0.0.1:8091` (mediji), uz uredno gašenje na `SIGINT`/`SIGTERM`. | Svi `REQ-01`–`REQ-76` (sistemska infrastruktura) \| `NFR-01`, `NFR-13`, `NFR-14`, `NFR-15` |
| **TR-SW-02** | REST prijava i perzistencija HMAC sesije | `Receiver::login()` preko `OttClient` (`libcurl`, timeout `5000 ms`) šalje `POST /api/v1/auth/login`; pri HTTP `200` atomično upisuje `user` i deterministički `64`-heksadekadni `HMAC-SHA256` token u `state/session.token` van web-root direktorijuma sa dozvolama `chmod 0600` (`Authorization: Bearer <token>`), dok pri `400`/`401`/`503` odbija prijavu bez upisa sesije na disk. | `REQ-01` \| `NFR-05`, `NFR-08` |
| **TR-SW-03** | Validacija sačuvane sesije pri pokretanju i offline prepoznavanje | Pri startu `Setup::loadSession()` čita `state/session.token`, a `Receiver::restoreSession()` validira token pozivom `GET /api/v1/services`; ako servis vrati `401`, postavlja `session_invalid: true` i prazni listu kanala, dok pri mrežnoj nedostupnosti zadržava lokalni identitet (`user`), postavlja `online: false` i ostavlja dostupne offline preglede snimaka. | `REQ-02` \| `NFR-05`, `NFR-12` |
| **TR-SW-04** | Učitavanje liste kanala i 30-minutni keš na disku | Pri uspešnom `GET /api/v1/services` `Receiver::loadChannels()` puni `ServiceControl` i atomično upisuje `state/channels_cache.json` sa `saved_at` vremenom; pri mrežnom otkazu `Setup::loadChannelCache()` učitava listu sa diska ako je mlađa od `30 min` (`channel_list_ttl`), a `GET /api/channels` tokom aktivne sesije ponovo povlači listu sa head-end-a uz fallback na keš. | `REQ-02`, `REQ-03`, `REQ-04`, `REQ-72` \| `NFR-12` |
| **TR-SW-05** | Perzistencija uređajnih podešavanja i poslednjeg kanala | `Setup` održava jedinstvenu konfiguraciju uređaja (`state/settings.json`, zajedničku za naloge na uređaju) sa poljima `last_channel`, `volume`, `muted`, `video` (`brightness`, `contrast`, `font_size`, `quality` podrazumevano `"auto"`, Q-132), `audio` (`profile`) i `default_location` (provereno kroz `resolveInternalPath`), primenjujući parcijalne izmene putem `merge_patch()` i atomičnog upisa. | `REQ-03`, `REQ-08`, `REQ-16`, `REQ-17`, `REQ-52`–`REQ-56`, `REQ-61` \| `NFR-06` |
| **TR-SW-06** | Selektivna odjava (`Log Out`) i finalizacija aktivnog snimanja | `Receiver::logout()` bez pozivanja serverskog `LOG OUT` zaustavlja `LiveReceiver`, finalizuje eventualno aktivno ili pauzirano snimanje pozivom `PvrControl::stop("logout")` pod podrazumevanim nazivom i briše isključivo `state/session.token`, čuvajući snimke i `.keys.json` tabele netaknutim. | `REQ-45`, `REQ-46` \| `NFR-08` |

---

### 8.2 Live TV prijem, dešifrovanje toka i EPG (`TR-SW-07`–`TR-SW-14`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-07** | Asinhroni zapping, priprema MPD/init i klizni start toka | `LiveReceiver::zap()` gasi `running` zastavicu stare sesije bez čekanja i u novoj niti preko `OttClient` (`5000 ms` timeout) preuzima `/live/{ch}/manifest.mpd` (`availabilityStartTime`, sve video `<Representation>` nivoe i audio kodek), bira početni kvalitet (`AbrController`), preuzima `init-<rep>.mp4` i `init-audio.mp4`, zatim startuje od `max(0, liveEdge - 3)` (`6 s` iza ivice; nikad ispod segmenta `0` pri hladnom startu) i pri zaostajanju preko `10` segmenata preskače napred na `liveEdge - 3`. | `REQ-03`, `REQ-04`, `REQ-10`, `REQ-72`, `REQ-73` \| `NFR-01`, `NFR-05`, `NFR-11`, `NFR-14` |
| **TR-SW-08** | RAM keš Live segmenata po kvalitetu i lokalno DASH posluživanje (`:8091`) | `LiveReceiver` dešifrovane video i audio `.m4s` segmente smešta u ograničeni RAM keš (`kCacheSegments = 40`, mapirano po `(n, repId)` uz deljeni audio) pod mutex-om i signalizira `segmentReady`, dok `LocalMediaStream` na `127.0.0.1:8091` (`init-(\w+).mp4`, `(\w+)/(\d+).m4s`) servira MPD sa svim kvalitetima, odbija zahtev za kvalitet viši od ABR izbora sa `404` tokom pada i čeka segment do `1500 ms` ili preuzima starije do `liveEdge - 25`. | `REQ-03`, `REQ-04`, `REQ-73` \| `NFR-01`, `NFR-14` |
| **TR-SW-09** | Live XOR-128 dekripcija bez deljenog keša ključeva | `LiveReceiver::fetchSegment()` čita HTTP zaglavlje `X-Key-Id`, za šifrovane kanale preko `SystemCryptoPal::decryptLive()` ciklično XOR-dekriptuje sve bajtove segmenta od indeksa `0` i potvrđuje ISO BMFF strukturu (`moof`+`mdat`), dok kanale sa `encrypted=false` ili `key_id=0` propušta bez ključa; `currentKey` i `nextKey` postoje samo u aktivnoj sesiji, bez keša između kanala. | `REQ-03`, `REQ-04`, `REQ-09` \| `NFR-07`, `NFR-10`, `NFR-14` |
| **TR-SW-10** | Tiha periodična rotacija ključa sa `nextKey` | Kada pristigne segment sa novim `key_id` jednakim već keširanom `nextKey`, `LiveReceiver::keyFor()` odmah promoviše `nextKey` u `currentKey` bez čekanja na mrežu i odmah nakon toga poziva `GET /api/v1/channels/{ch}/key` radi dobavljanja novog sledećeg ključa unapred (rotacija na `16 s` / `8` segmenata). | `REQ-03`, `REQ-28` \| `NFR-10`, `NFR-11` |
| **TR-SW-11** | Detekcija pogrešnog ključa (`moof`/`mdat`) i oporavak na `2 s` | Ako dešifrovani segment ne prođe proveru `moof`/`mdat`, `LiveReceiver` ga odbacuje (bez prosleđivanja ka `:8091` i PVR-u), prelazi u `NoSignalWrongKey`, emituje SSE `SIGNAL_LOST {reason:"wrong_key"}` i na svake `2000 ms` ponovo poziva `GET CHANNEL KEY` dok ispravan ključ ne vrati tok od `max(0, liveEdge)` uz `SIGNAL_RESTORED`. | `REQ-03`, `REQ-07`, `REQ-28` \| `NFR-07`, `NFR-10` |
| **TR-SW-12** | Detekcija mrežnog prekida (`5 s`) i automatski oporavak (`0,5 s`) | Ako tokom pripreme ili prijema izostane validan segment duže od `5000 ms`, `LiveReceiver` prelazi u `NoSignalNetwork` i emituje SSE `SIGNAL_LOST {reason:"network"}` (`HTTP 404` plejeru), nastavlja pokušaje na `500 ms` uz dozvoljen zap na drugi kanal, a pri povratku mreže nastavlja od `max(0, liveEdge)` uz `SIGNAL_RESTORED` (uključujući trenutni `quality` objekat). | `REQ-05`, `REQ-06`, `REQ-07` \| `NFR-05`, `NFR-10`, `NFR-16` |
| **TR-SW-13** | Asinhroni EPG keš, osvežavanje i proračun `now`/`next` | `EpgControl` u pozadinskoj niti preuzima `GET /api/v1/epg` (`24 h` u blokovima od `15 min` sa vremenskom zonom), osvežava keš na `30 min` (odnosno `60 s` pri grešci do uspeha), a `GET /api/epg?channel_id=<id>` vraća isključivo keširane blokove (`now`, `next`, `events`, `available`) bez mrežnih poziva. | `REQ-15`, `REQ-18`, `REQ-19` \| `NFR-01`, `NFR-03` |
| **TR-SW-14** | Osvežavanje liste kanala tokom rada bez prekida gledanja/snimanja | Endpoint `POST /api/channels/refresh` ponovo učitava `ServiceControl`, po potrebi osvežava `EpgControl` i emituje SSE `CHANNELS_UPDATED`, pri čemu UI ažurira listu kanala i zadržava aktivni kanal bez prekidanja `LiveReceiver` i `PvrControl` sesija. | `REQ-72` \| `NFR-01` |

---

### 8.3 PVR snimanje, kontinuitet, izolacija skladišta i čuvanje (`TR-SW-15`–`TR-SW-22`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-15** | Grananje toka u `pvrQueue` i asinhroni `writer_` upis | Kada je `RecState::Recording` aktivan, `LiveReceiver` posle validacije prosleđuje sirove enkriptovane segmente kroz `onLiveSegment()` u ograničeni red `pvrQueue` (`kQueueLimit = 16`, uz odbacivanje najstarijeg i upozorenje pri prepunjenju), odakle ih nit `writer_` upisuje na disk bez blokiranja Live reprodukcije. | `REQ-26`, `REQ-32` \| `NFR-01`, `NFR-06` |
| **TR-SW-16** | Lokalna XOR-128 zaštita nekriptovanih kanala pri snimanju | Pri snimanju nekriptovanog kanala (`encrypted=false`), `PvrControl::writeLiveSegment()` generiše kriptografski nasumični 128-bitni ključ (`ChannelKey::random`) sa negativnim `key_id` (`-1, -2, ...` po neprekidnom bloku snimanja), ciklično XOR-šifruje video i audio `.m4s` pre upisa i upisuje ključ u `.keys.json`, obezbeđujući `0` neenkriptovanih segmenata na disku. | `REQ-26`, `REQ-28`, `REQ-72` \| `NFR-06`, `NFR-07` |
| **TR-SW-17** | Struktura Multi-Period snimka i izolovana `.keys.json` tabela | Svaki snimak se formira u zasebnom internom direktorijumu (`recording.json` sa `recording_id`, `name`, `owner`, `channel`, `program`, `started_at`, `status`, `periods[]` i poddirektorijumima `p000/`..), dok se prateća tabela ključeva čuva u `./sys_mem/keys/<recording_id>.keys.json` (`0700`/`0600`) sa opsezima `entries[]` (`segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`). | `REQ-27`, `REQ-28`, `REQ-37` \| `NFR-06`, `NFR-07`, `NFR-08` |
| **TR-SW-18** | Atomični i trajni upisi na disk (`writeDurable` i `atomicWrite`) | Svaki `.m4s` i `init-*.mp4` segment zapisuje se kroz `files::writeDurable()` (`fsync` + `chmod`), a `recording.json` i `.keys.json` posle svakog upisanog segmenta kroz `files::atomicWrite()` (`*.tmp` → `fsync` → `chmod` → `rename` → `fsyncDirectory`), radi očuvanja snimka do poslednjeg segmenta pri naglom prekidu (`SIGKILL`). | `REQ-27` \| `NFR-06`, `NFR-09`, `NFR-15` |
| **TR-SW-19** | Kontinuitet snimka kroz periode pri promeni ključa, kanala, kvaliteta i pauzi | `SystemCryptoPal::recordSegmentKey()` spaja uzastopne segmente istog kanala i ključa u jedan opseg i otvara novi unos pri promeni `key_id` ili kanala; pri promeni kanala, nastavku posle pauze (`SPACE`), oporavku signala ili promeni kvaliteta (`period->repId != seg.videoRepId`) `PvrControl` otvara novi `Period` (`p001/`, ...) sa sopstvenim `init-*.mp4`, `timescale`, `tfdt` i metapodacima kvaliteta. | `REQ-28`, `REQ-29`, `REQ-32`, `REQ-76` \| `NFR-10`, `NFR-11` |
| **TR-SW-20** | Snimanje `SIGNAL LOST` sekvence tokom prekida signala | Na `onSignalLost()` PVR prelazi u `RecState::NoSignal` bez prekidanja snimka, a nit `slateLoop()` na `2 s` održava `signal_lost` period tako što iz pripremljenih šablona (`slate_*`) uklanja `sidx`, ažurira `tfdt` i `mfhd` brojače (`util/mp4.cpp`) i upisuje segmente sa unosom `key_id = 0` i nultim ključem u `.keys.json`. | `REQ-27`, `REQ-28` \| `NFR-09`, `NFR-10` |
| **TR-SW-21** | Nadzor kvote (`500 MB`) i rano upozorenje prostora (`60 min`) pri startu i snimanju | `StoragePal::freeMegabytes()` preko POSIX `statvfs()` proverava dostupni prostor odredišta; `PvrControl::start()` odbija pokretanje sa `507 LOW_SPACE` ako je slobodno ispod `500 MB` i resetuje `spaceWarned_`, dok `writeLiveSegment()` jednom po snimku emituje `REC_SPACE_LOW {free_mb, free_minutes}` kada oprezna `1080p` procena (`(freeMb - minFreeMb) / kMegabytesPerMinute`) padne ispod `config_.warnFreeMinutes` (`60 min`) uz nastavak snimanja, a pri padu ispod `500 MB` emituje `REC_DISK_LOW` i finalizuje snimak razlogom `"disk_low"`. | `REQ-30`, `REQ-31` \| `NFR-03`, `NFR-13` |
| **TR-SW-22** | Zaustavljanje snimanja, preimenovanje/premeštanje i odbacivanje | `PvrControl::stop()` zaključava `recording.json` sa `status: "done"` i emituje `REC_STATUS {state:"stopped", reason:"user"}`; `PvrControl::save()` validira naziv i internu lokaciju (`409 NAME_EXISTS`, `400 INVALID_NAME`/`EXTERNAL_PATH`) i premešta snimak (`rename` ili `copy`+`remove_all`), dok potvrđeno `"Odustani"` pokreće brisanje celog snimka i `.keys.json` fajla. | `REQ-33`, `REQ-34`, `REQ-35` \| `NFR-06`, `NFR-08` |

---

### 8.4 Biblioteka snimaka, bezbednost putanja, reprodukcija i obrada (`TR-SW-23`–`TR-SW-30`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-23** | Korisnička izolacija snimaka i zaštita aktivnog snimanja | `PvrControl::list()`, `openPlayback()`, `copy()`, `cut()` i `remove()` strogo proveravaju `meta.owner == currentUser()`, vraćajući `404 NOT_FOUND` za tuđe ili nepostojeće snimke i `409 RECORDING_ACTIVE` kada je `status == "recording"`, dok lista vlasnika prikazuje aktivni snimak statusom `"Snima se"`. | `REQ-37`, `REQ-38`, `REQ-44`, `REQ-47`, `REQ-49` \| `NFR-08` |
| **TR-SW-24** | Statički Multi-Period MPD i offline reprodukcija snimaka | `PvrControl::openPlayback()` vraća lokalni URL `/media/playback/{id}/manifest.mpd`, a `playbackManifest()` iz `recording.json` generiše statički DASH Multi-Period MPD sa `timescale`, `startNumber`, `presentationTimeOffset`, `duration`, `width`, `height` i `bandwidth` za svaki neprazan period, omogućavajući potpunu offline reprodukciju i početak uvek od `0 s` nakon `ESC`. | `REQ-39`, `REQ-42`, `REQ-43`, `REQ-76` \| `NFR-11`, `NFR-12`, `NFR-15` |
| **TR-SW-25** | Sistemska funkcija dešifrovanja snimaka u RAM-u (`I_SystemCryptoPAL`) | Pri zahtevu `GET /media/playback/{id}/{p}/{track}/{n}.m4s`, `LocalMediaStream` ne pristupa tabeli ključeva, već preko `PvrControl::playbackSegment()` poziva `SystemCryptoPal::decryptRecordingSegment(id, globalIndex, data)` koje pronalazi važeći unos i XOR-dekriptuje segment isključivo u RAM-u pre slanja plejeru. | `REQ-39` \| `NFR-06`, `NFR-07`, `NFR-12` |
| **TR-SW-26** | Validacija tabele ključeva i blokada reprodukcije (`ERR_KEY_*`) | Ako `.keys.json` nedostaje ili nema opseg za traženi `globalIndex` (`ERR_KEY_MISSING`), ili je JSON oštećen odnosno dešifrovani segment nema `moof`/`mdat` (`ERR_KEY_INVALID`), `SystemCryptoPal` odbija dekripciju, `:8091` vraća HTTP `403`, a `PvrControl` emituje jedan SSE `KEY_ERROR` po sesiji kako bi UI zaustavio reprodukciju. | `REQ-40` \| `NFR-07` |
| **TR-SW-27** | Storage Guard i zabrana eksternih/USB putanja (`weakly_canonical`) | `StoragePal::resolveInternalPath()` spaja putanju sa `data_root`, normalizuje je putem `std::filesystem::weakly_canonical()` (razrešavajući `..` i simboličke linkove) i odbija svaku putanju van `data_root` sa `400 EXTERNAL_PATH` (uključujući `/media`, `/run/media`, `/mnt`) za snimanje, čuvanje, kopiranje, zakazivanje i podrazumevanu lokaciju. | `REQ-34`, `REQ-36`, `REQ-47`, `REQ-61`, `REQ-62` \| `NFR-06` |
| **TR-SW-28** | Asinhrono kopiranje snimka i kloniranje tabele ključeva (`Copy`) | `Receiver::copyAsync()` vraća `202` sa `request_id` i u pozadinskoj niti putem `PvrControl::copy()` proverava internu lokaciju, naziv (`<naziv>_kopija` ili `409 NAME_EXISTS`) i kvotu (`size + 500 MB`, `507 LOW_SPACE`), kopira enkriptovani direktorijum pod novim `recording_id`, klonira `.keys.json` (`cloneKeyTable`) i emituje `OP_DONE`/`OP_FAILED`. | `REQ-47` \| `NFR-01`, `NFR-06`, `NFR-13` |
| **TR-SW-29** | Validacija i asinhrono bezgubitno skraćivanje snimka (`Cut`) | `Receiver::cutAsync()` odmah odbija `seconds <= 0` sa `400 INVALID_CUT`, dok `PvrControl::cut()` u odvojenoj niti proverava gornju granicu, zaokružuje rez na najbližu granicu segmenta od `2 s` (ostavljajući najmanje `1` segment), uklanja odsečene enkriptovane fajlove, koriguje `firstLocal`, `PTO`, `startIndex` i `.keys.json` opsege (bez dekripcije na disk) i emituje `OP_DONE`. | `REQ-48`, `REQ-49` \| `NFR-01`, `NFR-06`, `NFR-11`, `NFR-15` |
| **TR-SW-30** | Trajno brisanje snimka i pripadajuće tabele ključeva (`Delete`) | `PvrControl::remove()` nakon potvrde korisnika (kao i kod potvrđenog odbacivanja iz `SaveDialog`) rekurzivno uklanja direktorijum snimka (`fs::remove_all`) i poziva `SystemCryptoPal::deleteKeyTable()`, čime briše `.keys.json` iz `./sys_mem/keys/` i čisti memorijski keš tabele ključeva. | `REQ-35`, `REQ-44` \| `NFR-08` |

---

### 8.5 Lokalni API most, skladište i zakazivanje snimanja (`TR-SW-31`–`TR-SW-35`, `TR-SW-46`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-31** | Lokalni HTTP REST + SSE most (`:8090`) | `WebControlApi` služi statičke datoteke Web UI-ja i implementira REST rute `/api/session`, `/api/auth/{login,logout}`, `/api/channels`, `/api/channels/refresh`, `/api/zap`, `/api/epg`, `/api/status`, `/api/record/{start,pause,resume,stop,save}`, `/api/recordings` (`/{play,copy,cut}`), `/api/settings`, `/api/storage`, `/api/schedule` (`/{id}/extend`, `/{id}/decision`) i SSE stream `/api/events` za svih `13` događaja (uključujući `QUALITY_CHANGED`, `REC_SPACE_LOW` i `SCHEDULE_END_REMINDER`). | Svi `REQ-01`–`REQ-76` (API most) \| `NFR-01`, `NFR-14` |
| **TR-SW-32** | Neblokirajuće niti i otkazivanje zastarelih zahteva (`request_id`) | Oba `cpp-httplib` servera koriste `ThreadPool(16)`, komande sa I/O opterećenjem (`zap`, `copy`, `cut`) odmah vraćaju `202` sa `request_id` dok se obrada odvija u odvojenim nitima, a `LiveReceiver::zap()` i `Player.load()` (`loadToken`) odbacuju/ignorišu rezultate zastarelih zapping zahteva radi odziva UI-ja $\le 100\text{ ms}$. | `REQ-10`, `REQ-13`, `REQ-47`, `REQ-49` \| `NFR-01`, `NFR-02` |
| **TR-SW-33** | Izveštaj stanja snimanja i proračun statistike skladišta | `GET /api/status` vraća trenutno `live` (sa `quality` objektom), `recording` i `user` stanje za inicijalnu sinhronizaciju UI indikatora, dok `GET /api/storage` (`PvrControl::storageStats()`) preko `statvfs` računa `free_mb`, konzervativnu procenu minuta `free_minutes` po maksimalnom bitrate-u `(4500000 + 128000) b/s` nakon rezerve od `500 MB`, i zbirno zauzeće `used_total_mb`, `used_own_mb`, `used_others_mb` bez imena drugih naloga. | `REQ-59`, `REQ-60` \| `NFR-08`, `NFR-13` |
| **TR-SW-34** | Perzistencija rasporeda, 5 pravila validacije, datumi preko ponoći i otkazivanje | `Reminder` čuva pune ISO termine u `state/schedule.json` (`atomicWrite`), u `add()` proverava format vremena, početak u budućnosti, kraj posle početka, internu lokaciju (`StoragePal`), prostor $\ge 500\text{ MB}$ i nepreklapanje (`400 SCHEDULE_INVALID`); `parseDateInput`/`scheduleRange`/`rangeText` (`settings.js`) prihvataju `DD.MM.YYYY`, `DD.MM.YYYY.`, `D.M.`, `danas` i `sutra`, kraj pre početka računaju u sledećem danu, a `list()` i `ScheduledList` prikazuju buduće i aktivne (`state=="recording"`, oznaka `● snima se`) termine vlasnika uz otkazivanje budućih (`cancel()`). | `REQ-62`, `REQ-63`, `REQ-64` \| `NFR-13` |
| **TR-SW-35** | Sekundni nadzor termina, 60 s podsetnici, sukob i propušteni termini | `Reminder::run()` na `1 s` radi nezavisno od UI-ja: `60 s` pre starta emituje `SCHEDULE_REMINDER`, `Pređi`/`decision` ili istek tajmera zaustavlja/čuva ručno snimanje, prebacuje kanal (`request_id=0`) i pokreće zakazani snimak; `60 s` pre `end` (ako je aktivno preko `activeFn_` i nije `!endReminded`) emituje `SCHEDULE_END_REMINDER`, na isteku kraja zaustavlja snimak (`schedule_end`), a neizvršene termine pri odjavi ili gašenju beleži kao `"missed"` (`takeMissed` pri `/api/session`). | `REQ-65`–`REQ-71` \| `NFR-03` |
| **TR-SW-46** | Produženje aktivnog zakazanog snimanja (`POST /api/schedule/{id}/extend`) | `WebControlApi` izlaže `POST /api/schedule/{id}/extend` (`{"end":"YYYY-MM-DDTHH:MM"}`); `Receiver::scheduleExtend()` poziva `Reminder::extend()` koji zahteva `state == "recording"` (`409 NOT_RECORDING`), novo vreme posle tekućeg kraja i nepreklapanje sa ostalim `"scheduled"` terminima (`400 SCHEDULE_INVALID`), ažurira `end` u `schedule.json` i resetuje `endReminded = false` za ponovno `60 s` upozorenje (bez ponovne provere diska, Q-135), dok `ExtendDialog` (`+15`/`+30`/`+60 min` ili `HH:MM`) radi i iz `SCHEDULE_END_REMINDER` i ručno bilo kada iz `ScheduledList` (`● snima se` + `ENTER`). | `REQ-65` \| `NFR-01`, `NFR-03` |

---

### 8.6 Web aplikacija, Shaka Player i OSD kontrola (`TR-SW-36`–`TR-SW-43`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-36** | Vanilla JS MVP arhitektura, `Router`, `normalizeKey` i Shaka Player | Web UI razdvaja `Model` (`model.js` REST + `EventSource`), `Player` (`player.js` nad Shaka Player `5.3.6` sa `abr: { enabled: false }`, početnim `abr.restrictions` po visini iz MW-a i `inaccurateManifestTolerance: 0`) i stek ekrana (`router.js`), gde `normalizeKey()` prosleđuje tastere gornjem ekranu (`ESC` zatvara tačno jedan korak unazad), dok fokus na tekstualnom `<input>`/`<textarea>` propušta unos bez okidanja globalnih prečica. | `REQ-01`, `REQ-20`, `REQ-22`, `REQ-50` \| `NFR-01`, `NFR-14` |
| **TR-SW-37** | Live TV zapper (`500 ms`), numerički unos (`2 s`) i lista kanala (`L`) | `LiveScreen` na `↑`/`↓` odmah menja OSD oznaku i šalje `POST /api/zap` tek posle `500 ms` tišine (kod `1` kanala osvežava samo banner bez zapa); numerički unos do `3` cifre potvrđuje `ENTER` ili `2000 ms` tajmer (poruka `"Kanal ne postoji"`, `ESC` poništava); `L` otvara centrirani `ChannelListScreen` sa cikličnim `↑`/`↓`, izborom `ENTER` i zatvaranjem na `L`/`ESC`. | `REQ-09`–`REQ-13` \| `NFR-01`, `NFR-02`, `NFR-03` |
| **TR-SW-38** | Info Banner (`I` / zap) i programski vodič (`G` — 8-kolonski EPG) | `LiveScreen` prikazuje Info Banner (kanal, oznaku kvaliteta npr. `720p · Auto` / `720p`, tekuća emisija, satnica, progress bar, sledeća emisija ili poruka nedostupnosti) pozivom lokalnog `GET /api/epg`: posle promene kanala zatvara se za `5000 ms`, dok pritisak `I` otvara/zadržava banner do ponovnog `I` ili `ESC` (`A-53`); `G` otvara `EpgScreen` raspored kanala po `15`-minutnim kolonama uz `ENTER` prelazak na kanal. | `REQ-14`, `REQ-15`, `REQ-18`, `REQ-19` \| `NFR-03` |
| **TR-SW-39** | Kontrola jačine zvuka, Mute režim i `2 s` Volume OSD | Tasteri `+`/`-` menjaju jačinu zvuka u koracima `5%` (`0–100%`) i prikazuju Volume OSD traku koja se skriva za `2000 ms`, dok `M` uključuje/isključuje `Mute` režim (`🔇 Mute`) i čuva stanje na backendu; pritisak `+`/`-` dok je `Mute` aktivan automatski izlazi iz utišavanja i menja prethodno zapamćenu jačinu. | `REQ-16`, `REQ-17`, `REQ-21` \| `NFR-03` |
| **TR-SW-40** | Video i OSD podešavanja u `Settings` (`S`) bez prekida toka | `SettingsScreen` u kategoriji `Video` menja osvetljenje i kontrast (`50–150%`, korak `10%`) preko CSS `filter` na `<video>`, veličinu teksta (`mali`/`srednji`/`veliki`) preko CSS promenljive `--font-scale` (`0.85`/`1`/`1.25`) i stavku `Kvalitet slike` (`Auto`/`1080p`/`720p`/`540p`/`360p`), čuvajući izmene preko `PUT /api/settings` gde `Receiver::applyQualitySetting()` odmah ažurira gornju granicu u `LiveReceiver` (Q-132). | `REQ-50`–`REQ-55` \| `NFR-01` |
| **TR-SW-41** | Audio profil (`Mono`/`Stereo` Web Audio downmix) i prikaz izlaza | `SettingsScreen` u kategoriji `Audio` prikazuje audio izlaz `"Speaker"` i prebacuje profil `Stereo` ↔ `Mono`; `Player.setMono(true)` lenjo povezuje `AudioContext` (`createMediaElementSource` → `ChannelSplitterNode(2)` → dva `GainNode(0.5)` → `ChannelMergerNode(2)`) radi simetričnog sabiranja oba kanala bez prekida reprodukcije. | `REQ-56`, `REQ-57` \| `NFR-01` |
| **TR-SW-42** | Biblioteka snimaka (`P`), `Settings → Recordings`, meni i dijalozi | `RecordingsScreen` (`P` ili `Settings → Recordings`, gde su dostupni i start snimanja, zakazivanje, `ScheduledList` sa otkazivanjem budućih i produženjem aktivnih `● snima se` termina, statistika memorije i podrazumevana lokacija) izlistava vlasničke snimke, otvara meni sa `Play`, `Copy`, `Cut`, `Delete`, koristi modalne dijaloge (`ConfirmDialog`, `FormDialog`, `SaveDialog`, `CutDialog`, `ReminderDialog`, `ExtendDialog`), prikazuje `REC_SPACE_LOW` upozorenje `6 s` (`main.js`) i globalni indikator `● REC` / `⏸ PAUZA`. | `REQ-26`, `REQ-31`–`REQ-35`, `REQ-37`, `REQ-38`, `REQ-44`, `REQ-47`, `REQ-48`, `REQ-58`–`REQ-68` \| `NFR-01`, `NFR-03` |
| **TR-SW-43** | Reprodukcija snimka (`PlaybackScreen`), `±5 s` premotavanje i `4 s` OSD | `PlaybackScreen` sakriva pozadinske ekrane (i `"No Signal"`), učitava statički playback MPD od `0 s`, obrađuje samo `SPACE` (pauza/nastavak), `←`/`→` (`±5 s` seek uz `250 ms` period osvežavanja kadra pri držanju), `ESC` (povratak na listu i nastavak Live TV-a) i `+`/`-`/`M`, automatski skriva OSD posle `4000 ms` tokom reprodukcije i blokira kontrole na `KEY_ERROR`. | `REQ-39`–`REQ-43` \| `NFR-04`, `NFR-11` |

---

### 8.7 Adaptive Bitrate Streaming (`TR-SW-47`–`TR-SW-50`)

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-47** | Multi-Representation ABR lestvica na head-end-u i demo shaping linka | `scripts/media_utils.py`, `prepare_media.py` i `yt_dl.py` generišu poravnate 2 s fMP4 nivoe iz `abr_ladder` (`v1080`–`v360`, zajednički GOP i audio), `headend.py` ih navodi u jednom video `<AdaptationSet>` (`@bandwidth` = vršni bitrate) sa zajedničkim `key_id` po indeksu `n`, izlaže `POST /admin/bandwidth` (`LinkShaper`), i zadržava kompatibilnost starih `video` kanala. | `REQ-72`, `REQ-73` \| `NFR-11`, `NFR-14` |
| **TR-SW-48** | `AbrController` EWMA procena propusnosti i odluka o kvalitetu | `AbrController` u C++ MW računa brzu (`alphaFast=0.5`) i sporu (`alphaSlow=0.15`) EWMA propusnost (`min` uz `safety=0.85`): prekida spori ne-najniži video segment na `2,5 s` (uz merenje delimičnih bajtova), spušta kvalitet odmah (uključujući i prvi spor segment bez procene), podiže za po `1` nivo posle `3` uzastopna stabilna segmenta (`upFactor=1.3`) i poštuje ručnu gornju granicu `setCapHeight`. | `REQ-55`, `REQ-73`, `REQ-75` \| `NFR-10`, `NFR-16` |
| **TR-SW-49** | Sinhronizacija kvaliteta MW → Shaka i donje obaveštenje (`#notice`) | `LiveReceiver` emituje `QUALITY_CHANGED` (uključujući promenu `Auto ↔ ručno` na istom nivou) i `quality` u `ZAP_READY`/`SIGNAL_RESTORED`; `Player::setVideoHeight()` poziva `shaka.selectVariantTrack(target, false)` bez brisanja bafera, `LiveScreen::updateQuality()` osvežava banner, a pad sa `reason="network"` prikazuje `#notice` na `3000 ms` bez produžavanja ponovljenim padom. | `REQ-14`, `REQ-55`, `REQ-73`, `REQ-74`, `REQ-75` \| `NFR-01`, `NFR-03`, `NFR-10` |
| **TR-SW-50** | Multi-Period PVR snimanje promenljivog kvaliteta | Kada se tokom snimanja promeni `videoRepId`, `PvrControl` otvara novi `<Period>` sa sopstvenim `init-video.mp4` i upisuje `video_rep`, `width`, `height`, `bandwidth` u `recording.json`; `playbackManifest()` generiše odgovarajući `<Representation>` po periodu, a `Copy` i `Cut` očuvaju ove atribute i `.keys.json` opsege. | `REQ-76` \| `NFR-06`, `NFR-11`, `NFR-15` |

---

### 8.8 Planirana proširenja za narednu verziju (`TR-SW-44`–`TR-SW-45`) — *(Nije implementirano u v1.1)*

| ID | Naziv | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- | :--- |
| **TR-SW-44** | *(Planirano)* Streaming/VOD katalog i detalji naslova | Dodati head-end endpoint kataloga `GET /api/v1/catalog` (naziv, opis, trajanje, dostupnost) i lokalni posrednik `GET /api/catalog` u C++ middleware-u, uz namenski UI ekran za pregled kataloga i osnovnih informacija o izabranom naslovu. *(Planirano za narednu verziju; nije implementirano u v1.1.)* | `REQ-23` \| `NFR-05` |
| **TR-SW-45** | *(Planirano)* VOD reprodukcija na zahtev i kontrole toka | Proširiti head-end/API i `PlaybackScreen` za pokretanje, pauziranje, nastavak i promenu pozicije on-demand streaming sadržaja iz kataloga uz obaveštenje pri nedostupnosti mreže ili izvora. *(Planirano za narednu verziju; ABR Live streaming i uklanjanje upscale-a su delom realizovani kroz `TR-SW-47`–`TR-SW-50`.)* | `REQ-24`, `REQ-25` \| `NFR-01`, `NFR-11` |

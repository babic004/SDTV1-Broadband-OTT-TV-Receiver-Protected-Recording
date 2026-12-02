# Tehnička dokumentacija sistema — O03 Broadband OTT TV prijemnik: Zaštićeno snimanje

**Projekat:** O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje  
**Grupa:** G7 (Obradović Duško RA 40/2023, Stevanović Siniša RA 58/2023, Babić Nikola RA 94/2023)  
**Verzija implementacije:** v1.1 (grana `main`) | **Datum:** 02.12.2026. | **Verzija dokumenta:** 1.0  

---

## 1. Uvod i pregled sistema

Sistem **O03** je softverski Broadband OTT (*Over-the-Top*) televizijski prijemnik sa zaštićenim Multi-Period PVR (*Personal Video Recorder*) snimanjem, projektovan za izvršavanje na PC platformi pod operativnim sistemom **Ubuntu 24.04.5 LTS** (`x86_64`) u arhitekturi **Linux + Web**. Prijemnik prima MPEG-DASH (*Dynamic Adaptive Streaming over HTTP*) tokove preko standardne IP mreže koristeći HTTP/1.1 *pull* model, sprovodi periodičnu rotaciju ključeva po kanalu, centralizovano prilagođava video kvalitet propusnosti linka i omogućava lokalno šifrovano snimanje, uređivanje i offline reprodukciju bez zavisnosti od komercijalnih DRM sistema (`Widevine`, `PlayReady`, `FairPlay`) i bez klasičnog RF tjunera, demodulatora ili hardverskog DVB CAS podsistema (`NFR-14`).

Izbor varijante **Linux + Web** naspram monolitne nativne C/C++ GUI implementacije (*Linux Monolit*) i *Android TV + TIF* okruženja zasnovan je na jasnom razdvajanju odgovornosti: složenost grafičkog prikaza, CSS skaliranja teksta, MSE (*Media Source Extensions*) demultipleksiranja, hardverskog/softverskog dekodiranja (`VDEC`/`ADEC`) i Web Audio obrade prepuštena je modernom pregledaču u `--kiosk` režimu (`1920×1080`, HDMI izlaz, unos preko USB HID tastature kao daljinskog upravljača), dok C++17 middleware proces (`o03_receiver`) ostaje isključivo nadležan za siguran prenos, kriptografsku zaštitu, sinhronizaciju sa spoljnim servisima, trajnost PVR snimaka i kontrolu internog skladišta.

Granice sistema određuju četiri spoljna aktera i tri izolovana procesa na radnoj stanici: primarni akter (TV gledalac preko tastature), lokalno interno skladište uređaja sa izdvojenom sistemskom memorijom za ključeve (`sys_mem/keys/`), operater head-end-a (dinamičko dodavanje kanala putem `scripts/yt_dl.py`) i simulirani OTT MW + DASH head-end servis (`headend/headend.py`). U implementaciji **v1.1** realizovana su `73` od `76` funkcionalnih zahteva (`REQ-01`–`REQ-22`, `REQ-26`–`REQ-76`), `48` od `50` tehničko-softverskih zahteva (`TR-SW-01`–`TR-SW-43`, `TR-SW-46`–`TR-SW-50`) i svih `16` nefunkcionalnih zahteva (`NFR-01`–`NFR-16`), dok su funkcionalnosti streaming/VOD kataloga i reprodukcije na zahtev (`REQ-23`–`REQ-25`, odnosno `TR-SW-44`–`TR-SW-45`) jasno označene kao planirana proširenja za narednu iteraciju.

Ova tehnička dokumentacija objašnjava *kako* je sistem interno dizajniran, modularno strukturisan i verifikovan u kodu. Polazna specifikacija zahteva nalazi se u dokumentima [FR.md](./FR.md), [NFR.md](./NFR.md), [TR-SW.md](./TR-SW.md), [HLR.md](./HLR.md), [user_story.md](./user_story.md) i [use_case.md](./use_case.md); ugovori interfejsa i konfiguracija u [interfaces.md](./interfaces.md); projektni dijagrami u [architecture_design.md](./architecture_design.md), [dataflow_signal_path.md](./dataflow_signal_path.md) i [sequence_state_diagrams.md](./sequence_state_diagrams.md); implementacione pretpostavke i timska organizacija u [assumptions.md](./assumptions.md) i [workflow_and_team_division.md](./workflow_and_team_division.md); dok su rezultati verifikacije evidentirani u [test_specification.md](./test_specification.md) i [traceability-matrix.md](./traceability-matrix.md).

---

## 2. Arhitektura sistema

### 2.1 Slojevi i procesna topologija

Softverski stek prati četvoroslojnu podelu medijskog uređaja (*Applications → Middleware / AL → Platform / PAL / OS → Drivers / HAL*), pri čemu se izvršavanje na radnoj stanici odvija kroz tri razdvojena OS procesa (`AD-01`):

1. **P1 — Pregledač (`Google Chrome / Chromium --kiosk`)** pokreće u izolovanom korisničkom profilu (`~/.local/share/o03-receiver/run/chrome-profile`) sloj **Applications** (`web/js/`, MVP obrazac) i pretraživački deo sloja **Middleware / AL** (*Application Runtime*, DOM/CSS *UI Framework* i *Media Player* omotač `Player` nad bibliotekom `Shaka Player 5.3.6` + HTML5 `<video>` / MSE + Web Audio API). Odvajanjem pregledača u sopstveni proces postiže se otpornost snimanja: eventualni pad UI procesa ne zaustavlja PVR upis ni zakazane tajmere u middleware-u.
2. **P2 — Lokalni middleware (`build/o03_receiver`, C++17)** objedinjuje poslovnu logiku sloja **Middleware / AL** (`mw/*`, `api/*`) i platformski adapter sloj **Platform / PAL / OS** (`pal/*`, `util/*`). Proces sluša isključivo na lokalnom mrežnom interfejsu `127.0.0.1` na dva odvojena TCP porta (`8090` za C&C REST/SSE i statički UI; `8091` za lokalni dešifrovani DASH) i jedini poseduje pristup skladištu `<data_root>` i direktorijumu tabele ključeva (`sys_mem/keys/`).
3. **P3 — Simulirani Head-end (`headend/headend.py`, Python 3)** predstavlja spoljni servis van prijemnika na `127.0.0.1:8080`. Objedinjuje OTT MW REST kontrolnu ravan (`/api/v1/*`), MPEG-DASH ABR medijsku ravan (`/live/*`) sa XOR-128 šifrovanjem u letu i `/admin/*` rute za determinističku simulaciju prekida mreže (`outage`), pogrešnog ključa (`corrupt-key`), zagušenja linka (`LinkShaper`) i dinamičkog dodavanja kanala (`reload`).

![Pregled arhitekture softverskog steka](./diagrams/blok_dijagram_HAL_PAL_AL_pregled.png)

Kompaktni dijagram iznad prikazuje raspodelu odgovornosti po slojevima na visokom nivou, dok se kompletna detaljna mapa komponenti nalazi na dijagramu celog softverskog steka u nastavku:

![Detaljan blok dijagram softverskog steka (HAL / PAL / AL)](./diagrams/blok_dijagram_HAL_PAL_AL.png)

Na nivou **Drivers / HAL** ne postoje hardverski TV tjuner, hardverski TS/PID demultiplekser ni hardverski DVB CAS čip (`NFR-14`). Mrežni drajver (`NIC` Ethernet/Wi-Fi) preuzima funkciju prijema signala kroz HTTP/1.1 *pull*, blokovski drajver (`ext4`) obezbeđuje trajno čuvanje snimaka i stanja, USB HID (`evdev`) isporučuje događaje tastature (`KeyboardEvent`), dok je funkcija demultipleksiranja podeljena između izvora i pregledača: head-end pakuje odvojene video (`v1080`–`v360`) i audio `AdaptationSet`-ove sa poravnatim 2-sekundnim fMP4/CMAF segmentima (`AD-08`), a pretraživački MSE sloj raspakuje `moof`/`mdat` kutije u H.264/AAC kadrove i prosleđuje ih dekoderima (`VDEC` preko VA-API ili softverski, `ADEC` preko ALSA/PipeWire), odnosno grafičkom podsistemu (`GPU` DRM/KMS + Mesa → HDMI TX) za kompoziciju videa i RGBA OSD sloja.

![Detalj sloja drajvera i hardvera (HAL)](./diagrams/blok_detail_HAL.png)

### 2.2 Blok dijagram arhitekture i komunikacionih magistrala

Sledeći blok dijagram prikazuje komunikacione magistrale između tri procesa (`P1`–`P3`), interne module middleware-a, bafere u RAM-u i trajna skladišta na disku:

```mermaid
flowchart TB
  subgraph P3["P3: Simulirani Head-end (headend.py · 127.0.0.1:8080)"]
    HE_REST["OTT MW REST (/api/v1/login, services, epg, key)"]
    HE_DASH["DASH Server + LinkShaper (/live/ch/manifest, .m4s + XOR-128)"]
    HE_DISK[("Mediji CH1..CH4 + yt_dl (ABR v1080..v360)")]
    HE_DISK --> HE_DASH
  end

  subgraph P2["P2: C++17 Middleware (o03_receiver · 127.0.0.1:8090 & :8091)"]
    subgraph AL_MOD["Middleware / AL"]
      API_CC["WebControlApi (:8090) — REST /api/* & SSE /api/events"]
      API_DATA["LocalMediaStream (:8091) — /media/live/* & /playback/*"]
      ORCH["Receiver · ServiceControl · Setup"]
      SCHED["EpgControl (30 min/60 s) · Reminder (1 s)"]
      RX["LiveReceiver (RAM keš 40) + AbrController (EWMA)"]
      PVR["PvrControl (pvrQueue 16, writer_, slate_ 2 s)"]
      BUS["EventBus (Observer → 13 SSE)"]
    end
    subgraph PAL_MOD["Platform / PAL & Util"]
      OTT["OttClient + HttpClient (libcurl 5 s / 2,5 s)"]
      CRYPTO["SystemCryptoPal (XOR-128, moof/mdat, .keys.json)"]
      STORE["StoragePal (weakly_canonical, statvfs) + util/files,mp4"]
    end
    API_CC <--> ORCH
    ORCH <--> SCHED
    ORCH --> RX
    ORCH --> PVR
    RX -->|"LiveSegmentSink"| PVR
    RX <--> API_DATA
    PVR <--> API_DATA
    RX --> BUS
    PVR --> BUS
    SCHED --> BUS
    ORCH --> BUS
    BUS -->|"SSE"| API_CC
    ORCH --> OTT
    RX --> OTT
    SCHED --> OTT
    RX --> CRYPTO
    PVR --> CRYPTO
    ORCH --> STORE
    PVR --> STORE
    SCHED --> STORE
  end

  subgraph P1["P1: Chromium --kiosk (Web UI & Media Player)"]
    UI["Live TV Web App MVP (Router · Screens · Model)"]
    SHAKA["Player (Shaka 5.3.6 abr=off · MSE · Web Audio)"]
    UI <-->|"load / selectVariantTrack"| SHAKA
  end

  DISK_DATA[("<data_root> ~/.local/share/o03-receiver/\nrecordings/ (p00x/*.m4s) · state/*.json · logs/mw.log")]
  DISK_SYS[("sys_mem/keys/<id>.keys.json (0700/0600)")]

  OTT <-->|"HTTP/1.1 + Bearer (:8080)"| HE_REST
  OTT -->|"HTTP/1.1 pull + X-Key-Id (:8080)"| HE_DASH
  UI <-->|"REST JSON & SSE (:8090)"| API_CC
  SHAKA <-->|"Decrypted DASH + CORS (:8091)"| API_DATA
  STORE <-->|"writeDurable / atomicWrite"| DISK_DATA
  CRYPTO <-->|"0700/0600"| DISK_SYS
```

### 2.3 Komunikacija između komponenti, niti i sinhronizacija

Sistem dosledno razdvaja **komandno-metapodatkovnu ravan (`C&C`)** od **medijske ravni (`Data Path`)** (`AD-03`):

* **Kontrolna ravan (`127.0.0.1:8090`):** `WebControlApi` poslužuje statičku Web aplikaciju sa korena `/`, prima JSON REST komande i izlaže trajni SSE stream `/api/events`. Kratki upiti (`session`, `channels`, `epg`, `status`, `settings`, `storage`, `schedule`, `record/*`) izvršavaju se neposredno i vraćaju `200`/`201`, dok operacije podložne mrežnom ili disk kašnjenju (`zap`, `copy`, `cut`) odmah vraćaju `HTTP 202 Accepted` sa `request_id` identifikatorom koji dodeljuje `Model` na UI strani (`AD-06`). Sva asinhrona obaveštenja (`13` definisanih tipova događaja) putuju jednosmerno iz modula u `EventBus`, odakle se šalju kroz otvorenu `text/event-stream` vezu sa `: ping\n\n` pulsom na svakih `15 s`.
* **Medijska ravan (`127.0.0.1:8091`):** `LocalMediaStream` opslužuje isključivo `/media/live/*` i `/media/playback/*` zahteve Shaka Player-a uz CORS zaglavlje ograničeno na `http://127.0.0.1:8090`. Fizičko razdvajanje portova i nezavisni `httplib::ThreadPool(16)` bazeni niti obezbeđuju da čekanje na video segment ili premotavanje snimka nikad ne uspori kontrolne REST pozive niti isporuku SSE alarma.
* **Model niti i hijerarhija zaključavanja u `o03_receiver`:** Glavna nit pokreće `mediaServer` u namenskoj niti (`mediaThread`) i blokira se u `apiServer.listen()`. Pored dva bazena od po `16` HTTP radnih niti, middleware održava šest specijalizovanih pozadinskih tokova:
  1. **`LiveReceiver::run()` (*Producer* + ABR):** svako pozivanje `zap()` alocira novi `std::shared_ptr<Session>` i prethodnoj sesiji spušta atomsku zastavicu `running = false` uz `segmentReady.notify_all()`, bez `join()` čekanja na sporu mrežu. Unutar aktivne sesije `fetchMutex` serijalizuje HTTP preuzimanja ka head-end-u (jedan segment u trenutku između radne niti i `:8091` on-demand zahteva), dok `Session::mutex` štiti stanje mašine, listu kvaliteta, ključeve i 40-segmentni `cache`.
  2. **`PvrControl::writer_` (*Consumer*):** čeka na `queueCv_` nad ograničenim redom `queue_` (`kQueueLimit = 16`, zaštićen posebnim `queueMutex_`), čime `onLiveSegment()` nikad ne čeka spor `fsync` diska; pri prepunjenju reda izbacuje se najstariji element uz `LOG_WARN`. Stanje snimanja štiti `PvrControl::mutex_`, dok jednokratnost `KEY_ERROR` objave pri reprodukciji štiti zaseban `playbackMutex_`.
  3. **`PvrControl::slate_`:** budi se svakih `100 ms` i svake `2 s` u stanju `RecState::NoSignal` generiše `SIGNAL LOST` segment pod `PvrControl::mutex_`.
  4. **`EpgControl::run()`:** čeka na `cv_` sa intervalom `30 min` (nakon uspeha) ili `60 s` (posle greške), uz trenutno buđenje na `refreshNow()`.
  5. **`Reminder::run()`:** na `1 s` pod `Reminder::mutex_` procenjuje promene stanja zakazanih termina, a izvan mutex-a poziva `startFn_` / `stopFn_` kako se zaključavanje rasporeda ne bi ukrštalo sa `LiveReceiver` i `PvrControl` mutex-ima (prevencija *deadlock*-a).
  6. **`Copy`/`Cut` pozadinske niti:** `Receiver::copyAsync()` i `cutAsync()` izvršavaju obradu na disku u odvojenim (`detached`) nitima i rezultat javljaju preko `EventBus`-a (`OP_DONE` / `OP_FAILED`).

![Objedinjeni Dataflow / Signal Path](./diagrams/dataflow_signal_path.png)

### 2.4 Primenjeni dizajn šabloni

U skladu sa principima arhitekture DTV prijemnika, sistem dosledno primenjuje četiri obrazca dizajna (`TR-SW.md` Sek. 7):

* **Model–View–Presenter (`MVP`) u Web aplikaciji (`web/js/`):** `View` sloj (`index.html`, `css/app.css`, DOM struktura ekrana) pasivno prikazuje prosleđeno stanje i hvata sirove tastaturske događaje; `Presenter` klase (`Router`, `LiveScreen`, `ChannelListScreen`, `EpgScreen`, `RecordingsScreen`, `PlaybackScreen`, `SettingsScreen`, `dialogs.js`) upravljaju fokusom, navigacijom (`ESC` korak nazad) i svim UI tajmerima; `Model` (`model.js`) jedini komunicira sa `:8090` preko `fetch()` i `EventSource`.
* **Producer–Consumer u medijskoj putanji (`o03_receiver`):** `LiveReceiver::run()` proizvodi dešifrovane segmente u 40-segmentni RAM keš (potrošač je `LocalMediaStream (:8091)` sinhronizovan preko `segmentReady` `condition_variable`) i istovremeno prosleđuje validirane enkriptovane bajtove u ograničeni `pvrQueue` (`16` elemenata), iz kog `PvrControl::writer_` potrošačka nit upisuje na disk.
* **Observer (`EventBus` → SSE):** moduli `LiveReceiver`, `PvrControl`, `Reminder` i `Receiver` ne pozivaju UI direktno niti drže HTTP objekte, već objavljuju imenovane događaje u `EventBus`, na koji je pretplaćena svaka aktivna SSE sesija pregledača.
* **Wrapper / Glue (`PAL` adapteri):** `SystemCryptoPal`, `StoragePal`, `HttpClient`, `util/files` i `util/mp4` izoluju POSIX sistemske pozive (`open`, `fsync`, `rename`, `chmod`, `statvfs`), `std::filesystem::weakly_canonical`, `libcurl` i ISO BMFF binarnu obradu od jezgra middleware-a, omogućavajući buduću zamenu kriptografskog algoritma (npr. XOR-128 u AES-128-CTR) na jednom mestu bez izmene poslovne logike.

### 2.5 Mapiranje nefunkcionalnih zahteva u arhitektonske odluke

Svaki nefunkcionalni zahtev iz [NFR.md](./NFR.md) neposredno je oblikovao odgovarajuće arhitektonske odluke (`AD-01`–`AD-09`):

Zahtev za odzivnošću UI-ja $\le 100\text{ ms}$ (`NFR-01`) i *Rapid Zapping*-om sa `500 ms` *debounce*-om (`NFR-02`) realizovan je trenutnim osvežavanjem OSD-a u `LiveScreen`-u pre mrežnog zahteva, asinhronim `ThreadPool(16)` serverima sa `202 Accepted` odgovorom, gašenjem stare `LiveReceiver::Session` zastavicom `running = false` bez blokiranja niti i odbacivanjem zastarelih događaja/učitavanja putem `request_id` i `loadToken` (`AD-06`). Tačni intervali svih OSD prikaza (`NFR-03`) smešteni su u centralizovane tajmere ekrana (`2 s`, `3 s`, `4 s`, `5 s`, `6 s`) i `1 s` nadzornu petlju `Reminder`-a (`60 s` podsetnici), dok brzina premotavanja od `±5 s` i pregled kadrova na `250 ms` (`NFR-04`) koriste fiksni zatvoreni GOP od `2 s` (`50` kadrova na `25 fps`) pa Shaka/MSE uvek dekodira od I-frejma ciljnog segmenta bez zamrzavanja. Mrežni timeout od `5 s` (`NFR-05`) i detekcija prekida signala posle `5 s` (`NFR-16`) direktno su preslikani u `CURLOPT_TIMEOUT_MS = 5000` (uz skraćeni `2500 ms` timeout za ne-najniže ABR video segmente) i `signal_lost_after = 5000 ms` prag u `LiveReceiver::run()`.

Zahtevi bezbednosti (`NFR-06`, `NFR-07`, `NFR-08`) nametnuli su odluke `AD-02` i `AD-07`: zaštićeni kanali (`CH1`–`CH3`) upisuju se na disk u originalnom XOR-128 enkriptovanom obliku bez među-dekripcije, nekriptovani `CH4` šifruje se lokalnim nasumičnim 128-bitnim ključem (`key_id = -1, -2, ...`) pre upisa, a skraćivanje (`Cut`) briše odsečene fajlove na mestu bez dešifrovanja na disk. Tabele ključeva žive izolovano u `sys_mem/keys/` (`0700`/`0600`) isključivo pod kontrolom `SystemCryptoPal`-a (`AD-02`), dešifrovanje za plejer obavlja se isključivo u RAM-u, `StoragePal::resolveInternalPath()` pomoću `fs::weakly_canonical()` odbija sve putanje van `data_root` (`/media`, `/run/media`, `/mnt`, `..`, symlinkove), vlasnička izolacija proverava polje `owner` na svakoj operaciji, a `Log Out` briše samo `state/session.token` (`0600`). Otpornost na `SIGKILL` (`NFR-09`) postignuta je odlukom `AD-05`: `files::writeDurable()` (`fsync`) upisuje segmente pre ažuriranja `.keys.json` i `recording.json`, koji se menjaju atomično preko `files::atomicWrite()` (`*.tmp` → `fsync` → `rename` → `chmod` → `fsyncDirectory`).

Kontinuitet pri rotaciji ključa, promeni kanala i varijaciji mreže uz A/V sinhronizaciju $\le 150\text{ ms}$ (`NFR-10`, `NFR-11`) oslanja se na `nextKey` prefetch u `LiveReceiver`-u, odvojene poravnate 2-sekundne fMP4 trake (`AD-08`), Multi-Period format snimka sa pojedinačnim `init-*.mp4` i `PTO` (*presentationTimeOffset*) po periodu (`AD-04`) i centralizovani `AbrController` u C++ middleware-u sa isključenim ABR-om u Shaka Player-u (`AD-09`). Offline reprodukcija (`NFR-12`) obezbeđena je time što `:8091` servira statički MPD i dešifruje lokalne segmente bez zavisnosti od head-end-a (uz `30`-minutni `channels_cache.json`). Nadzor diska (`NFR-13`) realizovan je preko POSIX `statvfs()` sa tvrdom rezervom od `500 MB` i konzervativnim `1080p` upozorenjem ispod `60 min` (`REC_SPACE_LOW`), dok su `NFR-14` i `NFR-15` ispunjeni izostavljanjem komercijalnih DRM/tjuner komponenti uz `PAL` apstrakciju i verifikovanim DASH/fMP4 uzorcima proverljivim pomoću `ffprobe` i `sha256sum`.

### 2.6 Primeri toka poziva kroz slojeve (*Call Stack*)

Sledeća tri realna scenarija ilustruju kako pozivi prolaze kroz sva četiri sloja (*HAL → App → Middleware/AL → PAL/OS*) na osnovu stvarnih metoda u kodu (`architecture_design.md` Sek. 7):

1. **Promena kanala nagore (`Channel Up`) sa brzim listanjem na zaštićenom kanalu (`REQ-09`, `REQ-10`, `REQ-03`):** USB HID tastatura šalje `evdev` događaj `ArrowUp` → `Router` (`normalizeKey`) prosleđuje `'up'` na `LiveScreen.onKey()` → `LiveScreen.stepChannel(+1)` trenutno osvežava `channelOsd` (`<= 100 ms`) i resetuje `500 ms` `zapTimer` → po isteku `500 ms` `App.zapTo()` inkrementira `requestId` (`lastZapRequest`) i preko `Model.zap()` šalje `POST /api/zap` → `WebControlApi` poziva `Receiver::zap()`, koji snima `last_channel` u `Setup`, gasi prethodnu `LiveReceiver::Session` (`running = false`), vraća `202 {request_id}` i pokreće novu nit `LiveReceiver::run()` → `prepareSession()` i `refreshKeys()` preko `OttClient`/`HttpClient` (`libcurl`) dobavljaju MPD, `init` segmente i par ključeva `{current, next}`, zatim `fetchSegment()` i `SystemCryptoPal::decryptLive()` potvrđuju `moof`/`mdat` i pune RAM keš od `40` segmenata → `EventBus::publish("ZAP_READY")` šalje SSE poruku UI-ju, `Model` proverava `lastZapRequest`, `Player.load()` (`loadToken`) povlači lokalni manifest sa `:8091` (`LocalMediaStream`) u Shaka/MSE → `VDEC/ADEC` → `GPU` DRM/KMS → HDMI.
2. **Pokretanje reprodukcije (`Play`) snimka bez tabele ključeva (`REQ-39`, `REQ-40`):** U `RecordingsScreen`-u potvrda nad `Play` u `RecordingMenu` poziva `Model.play(rec.recording_id)` → `WebControlApi` preko `Receiver::play()` i `PvrControl::openPlayback()` proverava vlasništvo (`404`) i status (`409` ako je aktivan) i vraća `200 {manifest}` → `PlaybackScreen` pokreće `Player.load('/media/playback/{id}/manifest.mpd')` → Shaka traži prvi segment `/p000/video/000000.m4s` sa `:8091` → `LocalMediaStream` poziva `PvrControl::playbackSegment()`, koji učitava šifrovane bajtove (`files::readFile`) i poziva `SystemCryptoPal::decryptRecordingSegment()` → kada `.keys.json` nedostaje, kripto modul vraća `DecryptStatus::KeyMissing` (`"ERR_KEY_MISSING"`), `:8091` vraća **HTTP `403`**, a `PvrControl` pod `playbackMutex_` jednom po sesiji emituje `EventBus::publish("KEY_ERROR")` → `PlaybackScreen.showKeyError()` poziva `player.unload()`, zaključava kontrole i ispisuje poruku greške.
3. **Pad propusnosti linka, ABR spuštanje (`1080p → 360p`) i Multi-Period snimanje (`REQ-73`, `REQ-74`, `REQ-76`):** `POST /admin/bandwidth {"kbps": 900}` aktivira `LinkShaper` (`16 KB` blokovi) na head-end-u → `HttpClient::get(..., timeoutMs = 2500)` prekida spori `v1080` segment nakon `2,5 s` i vraća delimično preuzete bajtove → `AbrController::addSample()` obara pesimističku EWMA procenu, a `choose()` (`slowRatio = 0.8`, `safety = 0.85`) odmah spušta izbor na `v360` → `LiveReceiver` preuzima `v360/{n}.m4s`, uspešno ga dešifruje, objavljuje `QUALITY_CHANGED {height: 360, auto: true, reason: "network"}` i prosleđuje `LiveSegment` preko `LiveSegmentSink` → u `PvrControl::writeLiveSegment()` različit `seg.videoRepId != period->repId` automatski otvara novi Period `p00x/` sa `init-video.mp4` (`360p`) i ažurira `recording.json` → paralelno na UI strani `App` poziva `Player.setVideoHeight(360)` (`shaka.selectVariantTrack(target, false)` bez brisanja bafera), ažurira Info Banner na `360p · Auto` i prikazuje `#notice` na `3000 ms`.

### 2.7 Tehnološki stek i zavisnosti

Na osnovu izlazne provere okruženja (`scripts/check_env.sh`), [CMakeLists.txt](../middleware/CMakeLists.txt), [install_deps.sh](../scripts/install_deps.sh) i lokalnih paketa repozitorijuma, verifikovane su sledeće verzije komponenti:

* **Operativni sistem i hardver:** Linux **Ubuntu 24.04.5 LTS** (`x86_64`); HDMI izlaz, zvučnici (`ALSA`/`PipeWire`), USB HID tastatura; `[DOPUNITI: tačan model računara za odbranu (CPU/GPU) i potvrda VA-API hardverskog H.264 dekodiranja (Q-94)]`.
* **C++17 Middleware (`o03_receiver`, `o03_core`, `o03_tests`):** kompajler `g++ 13.3.0` (`-Wall -Wextra`, `-std=c++17`), `CMake 3.28.3` (opciono `Ninja`), `pkg-config 1.8.1`; biblioteke `libcpp-httplib-dev 0.14.3` (linkovan preko `pkg_check_modules`, povezan sa `OpenSSL 3.0.13` / `libssl-dev`), `libcurl4-openssl-dev 8.5.0`, `nlohmann-json3-dev 3.11.3` ($\ge 3.10$), `zlib1g-dev 1.3`, `libbrotli-dev 1.1.0`, `libgtest-dev 1.14.0` + `CTest`.
* **Simulirani Head-end i priprema medija:** `Python 3.12.3` (samo standardna biblioteka za `headend/headend.py` i `headend/add_user.py`), `FFmpeg` i `ffprobe 6.1.1` (`libx264`, `aac`, `drawtext` + font `fonts-dejavu-core 2.37`, `dash`, `hls`, `https`) i `yt-dlp 2026.11.23` (`requirements.txt`: `yt-dlp>=2026.0.0`) u projektnom `.venv` okruženju.
* **Web UI i E2E test okruženje:** Pregledač `Google Chrome 155.0.8059.39` (ili `Chromium 155.0.8059.84`), lokalni **Shaka Player `5.3.6`** (`web/vendor/shaka-player.compiled.js`), HTML5 `<video>` / MSE / Web Audio API, vanilla ES6 JavaScript i CSS3 (bez *bundler* faze), `Node.js v22.23.5` ($\ge 18.0$) i `puppeteer-core 24.43.1` (`^24.0.0` u `tests/e2e/package.json`).

---

## 3. Detaljan dizajn po modulima

### 3.1 Simulirani Head-end i priprema medija (`headend/headend.py`, `scripts/`)

**Osnovna odgovornost:** Moduli u `headend/` i skripte za pripremu medija u `scripts/` emuliraju spoljni OTT MW REST servis i MPEG-DASH ABR medijski izvor na `127.0.0.1:8080`, garantujući ponovljivo testiranje bez oslanjanja na javni internet (`NFR-15`, `TR-SW-47`).

![Detalj spoljašnjeg Head-end sloja](./diagrams/blok_detail_EXT.png)

**Unutrašnja logika, strukture podataka i algoritmi:**
Skripte `scripts/prepare_media.py` (jednokratno preuzimanje HLS izvora `CH1`–`CH4`) i `scripts/yt_dl.py` (dinamičko dodavanje novih YouTube ili HTTP izvora, `REQ-72`) oslanjaju se na deljeni modul `scripts/media_utils.py`. `load_abr_ladder()` učitava i validira parne dimenzije i jedinstven `16:9` odnos stranica iz `headend/headend_config.json` (`v1080`, `v720`, `v540`, `v360`), dok `build_abr_dash_cmd()` kroz jedan `ffmpeg -filter_complex split=...` graf enkodira sve nivoe kvaliteta sa identičnim parametrima (`25 fps`, H.264 Main `yuv420p`, zatvoreni GOP `g = 50`, `-sc_threshold 0`, AAC-LC `48 kHz` stereo `128 kb/s`; kod `yt_dl.py` vršni `1080p` MP4 profil kopira se bez ponovnog enkodiranja pomoću `copy_top=True`). `collect_dash_segments()` iz svakog generisanog `.m4s` fajla uklanja `sidx` kutiju (`strip_sidx`), proverava da svi video nivoi dele identičan `mdhd` `timescale`, izračunava stvarni vršni `bandwidth = peak_segment_bits / segment_seconds` zaokružen na `1000 b/s` i atomično zapisuje `info.json`.

U `headend/headend.py`, klasa `HeadEnd` čuva rečnik `channels` (`Channel` objekti sa poljima `channel_id`, `number`, `name`, `encrypted`, `media_dir`, `segments`, `representations`), mapu `users` učitanu iz `users.json` (`username → HMAC-SHA256 hex token`, generisan alatom `headend/add_user.py`), početno vreme emitovanja `availability_start = now - (now % 2)` i rečnik aktivnih ključeva `keys[(channel_id, key_id)]`. Za simulaciju neprekidnog emitovanja:
* `live_edge()` vraća indeks poslednjeg kompletnog 2-sekundnog segmenta: `int((time.time() - availability_start) // 2) - 1`;
* `segment(ch, track, n)` računa `source_index = n % ch.segments` i `loop = n // ch.segments`, zatim poziva `shift_segment_time()` koja u `moof/mfhd` upisuje `sequence_number = n + 1` i na postojeći `moof/traf/tfdt` dodaje pomak `loop * ch.segments * 2 * timescale`;
* za šifrovane kanale ključ se dobija kao `key_id = n // 8 + 1` (rotacija na svakih `8` segmenata = `16 s`, zajednička za sve ABR kvalitete istog segmenta `n`), generiše se sa `os.urandom(16)` pri prvoj upotrebi i primenjuje bajt-po-bajt pomoću brze `xor128()` celobrojne operacije (`int.from_bytes` XOR ponovljenog 16-bajtnog ključa), dok za `CH4` (`encrypted: false`) segment ostaje čist uz zaglavlje `X-Key-Id: 0`;
* klasa `LinkShaper` modeluje zajedničko linkovsko zagušenje: pod `threading.Lock()` održava sledeći slobodan trenutak `next_free` tako da se svaki paket od `nbytes` zakazuje za `delta = nbytes * 8 / (kbps * 1000)` sekundi i isporučuje u komadima od `16 KB` (`CHUNK = 16384`), čime istovremeni zahtevi realno dele ukupnu propusnost linka;
* `epg()` generiše `96` petnaestominutnih blokova (`24 h`) unapred vezano za lokalnu vremensku zonu i rotirajući niz od `12` šablonskih naslova.

**Obrada grešaka:** Kada je aktiviran `STATE.outage` (`POST /admin/outage`), svi zahtevi na `/api/v1/*` i `/live/*` dobijaju `503 OUTAGE`. Zahtev van kliznog prozora `[edge - 30, edge]` vraća `404 SEGMENT_NOT_AVAILABLE`, nepoznat kvalitet `404 UNKNOWN_REPRESENTATION`, neispravan token `401 INVALID_TOKEN`, a traženje ključa za `CH4` `409 NOT_ENCRYPTED`. Kada je uključen `POST /admin/corrupt-key`, svi bajtovi vraćenog `current` i `next` ključa bitovski se invertuju (`b ^ 0xFF`). Dodavanje kanala u `channels.json` prihvata se bez prekida postojećih tokova putem `POST /admin/reload`, signala `SIGHUP` ili automatske provere `st_mtime_ns` (`reload_if_changed()`). Prekid TCP soketa pri timeout-u klijenta (`BrokenPipeError` / `ConnectionResetError`) hvata se tiho bez traceback-a.

### 3.2 API sloj i događajni most (`WebControlApi`, `LocalMediaStream`, `EventBus`)

**Osnovna odgovornost:** Moduli `api/web_control_api.cpp`, `api/local_media_stream.cpp` i `mw/event_bus.cpp` implementiraju ulazno-izlazni HTTP sloj middleware-a (`o03_receiver`), odvajajući upravljanje od medijskog toka (`TR-SW-01`, `TR-SW-08`, `TR-SW-31`, `TR-SW-32`). Detaljan tok komandnih poziva prikazan je u dijagramu [DF-5](./diagrams/dataflow_DF-5.png).

![Detalj Middleware / AL sloja](./diagrams/blok_detail_AL.png)

![Tok komandi i metapodataka (DF-5)](./diagrams/dataflow_DF-5.png)

**Unutrašnja logika i strukture podataka:** U `main.cpp` podižu se dva nezavisna `httplib::Server` objekta (`apiServer` na `:8090` i `mediaServer` na `:8091`), oba sa `ThreadPool(16)` redom zadataka. `WebControlApi` montira `web/` direktorijum na `/` i pretvara svaku REST rutu u poziv orkestratora `Receiver`, mapirajući strukturu `OpResult {int status, std::string code, std::string message, nlohmann::json data}` u standardizovan JSON uspeh ili grešku `{"error":{"code","message","details"?}}`. Za SSE kanal `GET /api/events`, svaka otvorena konekcija pregledača dobija jedinstven `id` putem `EventBus::subscribe()` (`queues_[id]`, tipa `std::deque<std::string>`). Metoda `publish(name, data)` formatira okvir `event: <name>\ndata: <json>\n\n`, upisuje ga pod `mutex_` svim aktivnim pretplatnicima (uz ograničenje od `200` poruka po redu da spor klijent ne potroši memoriju) i budi sve niti na `cv_.notify_all()`. Chunked provider na `:8090` poziva `waitNext(id, text, 15 s)`, šalje poruku ili `: ping\n\n` komentar pri isteku `15 s` i u cleanup callback-u poziva `unsubscribe(id)`. Na portu `8091`, `LocalMediaStream` postavlja podrazumevana CORS i `Cache-Control: no-cache` zaglavlja za `http://127.0.0.1:8090`, odgovara `204` na `OPTIONS .*` i delegira `/media/live/*` na `LiveReceiver`, a `/media/playback/*` na `PvrControl`.

**Obrada grešaka:** Pogrešna JSON sintaksa u telu zahteva bezbedno se svodi na prazan objekat (`bodyOf`), nepostojeći manifesti/segmenti vraćaju `404`, neispravan ključ pri reprodukciji vraća `403`, a signali `SIGINT`/`SIGTERM` zaustavljaju oba HTTP servera i čisto gase pozadinske niti.

### 3.3 Orkestrator, sesija, servisna lista i konfiguracija (`Receiver`, `Setup`, `ServiceControl`, `OttClient`)

**Osnovna odgovornost:** Ovi moduli upravljaju korisničkom sesijom, lokalnim uređajnim podešavanjima, listom dostupnih TV kanala i REST komunikacijom sa spoljnim OTT MW serverom (`REQ-01`–`04`, `REQ-08`, `REQ-45`, `REQ-46`, `REQ-52`–`56`, `REQ-61`, `REQ-72`, `TR-SW-02`–`06`, `TR-SW-14`).

**Unutrašnja logika i strukture podataka:**
* **`OttClient` (`mw/ott_client.{h,cpp}`):** obmotava `HttpClient` za head-end REST rute (`login`, `services`, `epg`, `channelKeys`) i medijske resurse (`fetch`). Metoda `statusOf()` preslikava mrežne greške (`status == 0`) i `503` u `OttStatus::NoSignal`, `401` u `Unauthorized` (`InvalidCredentials` pri logovanju), a `409` u `NotEncrypted`.
* **`Setup` (`mw/setup.{h,cpp}`):** održava `state/session.token` (`0600`), zajednička podešavanja uređaja `state/settings.json` (`defaultSettings()`: `last_channel: ""`, `volume: 50`, `muted: false`, `video: {brightness: 100, contrast: 100, font_size: "srednji", quality: "auto"}`, `audio: {profile: "stereo"}`, `default_location: "recordings"` — deljena za sve naloge, `A-25`) koja ažurira putem `nlohmann::json::merge_patch()` pod mutex-om, kao i `state/channels_cache.json` sa poljem `saved_at` i rokom važenja `channel_list_ttl = 30 min`. Ako je fajl sesije oštećen pri čitanju, `loadSession()` vraća lažni token `"invalid"` kako bi korisnik dobio poruku o neispravnoj sesiji.
* **`ServiceControl` (`mw/service_control.{h,cpp}`):** drži sortirani vektor `ChannelInfo {channelId, number, name, manifest, encrypted}` po rastućem polju `number`, uz thread-safe `findById()` i `findByNumber()`.
* **`Receiver` (`mw/receiver.{h,cpp}`):** povezuje sve module. Na startu `restoreSession()` učitava sačuvan token i poziva `loadChannels()`, čime razlikuje tri stanja (`ChannelSource::Online`, `Unauthorized`, `Cache`/`None`). Metoda `session()` pri svakom upitu iz offline režima automatski proverava povratak mreže, pokreće `epg_.start()` ako je veza uspostavljena i jednokratno preuzima propuštene termine (`reminder_.takeMissed(user_)`). Tokom prijave, svaki poziv `channels()` ponovo osvežava listu sa head-end-a (`Q-129`), dok `refreshChannels()` (pozvan iz `yt_dl.py` posle `/admin/reload`) osvežava i `ServiceControl` i `EpgControl` pa objavljuje `CHANNELS_UPDATED`. `applyQualitySetting()` čita `video.quality` (`"auto"` → `0`, odnosno visinu u pikselima) i podešava `LiveReceiver::setQualityCap()`.

**Obrada grešaka:** `requireLogin()` vraća `401 NOT_LOGGED_IN` za neprijavljene zahteve; `login()` odbija prazna polja (`400 EMPTY_FIELDS`), pogrešnu lozinku (`401 INVALID_CREDENTIALS`) i nedostupan servis (`503 NO_SIGNAL`). `updateSettings()` proverava `default_location` preko `StoragePal::resolveInternalPath()` i odbija eksternu lokaciju (`400 EXTERNAL_PATH`). Pri odjavi (`logout()`), aktivno ili pauzirano snimanje sigurno se zaustavlja (`pvr_.stop("logout")`) pod podrazumevanim nazivom pre brisanja tokena (`deleteSession()`), čuvajući `.keys.json` tabele netaknutim.

### 3.4 Live prijem, rotacija ključa i adaptivni kvalitet (`LiveReceiver`, `AbrController`)

**Osnovna odgovornost:** `LiveReceiver` upravlja aktivnim Live prijemom, dešifrovanjem i proverom validnosti segmenata u RAM-u, rotacijom ključeva, oporavkom od prekida i napajanjem `:8091` medijskog porta, dok `AbrController` centralizovano bira video kvalitet (`REQ-03`–`07`, `REQ-14`, `REQ-55`, `REQ-72`–`75`, `TR-SW-07`–`12`, `TR-SW-47`–`49`).

![Tok Live TV signala i ABR-a (DF-1)](./diagrams/dataflow_DF-1.png)

![Stanja Live signala (ST-3)](./diagrams/state_ST-3.png)

**Unutrašnja logika, strukture podataka i algoritmi:**
Ključna struktura je `LiveReceiver::Session` instancirana po svakom `zap()` pozivu. Pored podataka kanala i `requestId`, ona drži `std::atomic<bool> running`, `std::atomic<int64_t> nextNumber` (`-1` pre početka preuzimanja), vektor reprezentacija `std::vector<VideoRep> reps` sortiran opadajuće po `bandwidth`-u, aktivne ključeve `currentKey` i `nextKey`, te mapu `cache` (`std::map<int64_t, Cached>`, limit `kCacheSegments = 40`), gde svaki `Cached` čvor čuva dešifrovan `audio` string zajednički za sve kvalitete i mapu `video[repId]`.

1. **Priprema (`prepareSession`) i klizni start:** preuzima `/live/{ch}/manifest.mpd`, čita `availabilityStartTime` i parsira sve `<Representation>` elemente video i audio `AdaptationSet`-a. Početni broj segmenta postavlja se na `firstNumber = std::max<int64_t>(0, liveEdge - 3)` (`6 s` iza ivice, nikad negativan broj pri hladnom startu). Ako `next` zaostane za više od `10` segmenata iza `edge`, nit skače napred na `edge - 3`.
2. **Rotacija ključeva (`keyFor`):** nikad ne kešira ključeve između različitih kanala/zap-ova. Na osnovu zaglavlja `X-Key-Id` segmenta: ako se poklapa sa `currentKey`, ključ je odmah spreman; ako se poklapa sa `nextKey`, odmah ga promoviše u `currentKey` (bez čekanja na REST), resetuje `nextKey` i poziva `refreshKeys()` da unapred pribavi sledeći ključ (`8` segmenata = `16 s`).
3. **EWMA ABR algoritam (`AbrController`):** parametri podrazumevaju `alphaFast = 0.5`, `alphaSlow = 0.15`, `safety = 0.85`, `upFactor = 1.3`, `upStableSegments = 3` i `slowRatio = 0.8`. Svaki preuzet (ili `2500 ms` timeout-om prekinut) segment ažurira brzi i spori EWMA (`estimate = min(fast_, slow_)`), dok se za spuštanje koristi pesimistička procena `pessimistic = min(estimate, last_)`. Pri svakom izboru (`choose()`):
   * `topAllowed()` pronalazi najvišu reprezentaciju čija je `height <= capHeight_` (`0` za `Auto`); svaka izmena granice aktivira `capChanged_ = true` i odmah emituje `QUALITY_CHANGED {reason: "manual"}` čak i kad nivo ostaje isti (kako bi UI osvežio oznaku `Auto`);
   * za sve kvalitete iznad najnižeg, `fetchSegment()` postavlja `HttpClient` timeout na `segmentSeconds * 1250 = 2500 ms`, pa pri isteku računa propusnost i nad delimično pristiglim bajtovima kako bi odmah pao na odgovarajući nivo;
   * hitno spuštanje dešava se čim `fit()` pokaže da trenutni kvalitet ne staje u `pessimistic * 0.85` ili kad je segment trajao duže od `0.8 * 2 s = 1.6 s` (uključujući i prvi spori segment kad još nema procene);
   * podizanje kvaliteta moguće je samo korak po korak (`cur - 1`) nakon što `3` uzastopna segmenta zadovolje `min(estimate, last_) >= 1.3 * (up.bandwidth + audioBandwidth)`.
4. **Posluživanje ka Shaka Player-u (`mediaSegment`):** beleži `playerRep = track` i vremenski žig `playerRepAt` (`activeRep()` prati izbor plejera narednih `6 s` ali nikad iznad `repIndex` cilja ABR-a). Ako je segment u kešu, vraća se odmah; ako ga nit tek preuzima (`number >= nextNumber` i `!aboveTarget`), nit servera čeka na `segmentReady.wait_for(1500 ms)`; ako plejer tokom pada mreže traži kvalitet iznad ABR cilja (`aboveTarget`), server vraća `404` da ne troši spori link; ako je plejer zatražio raniji segment (`[edge - 25, edge]`), poziva se `fetchSegment` na zahtev bez ponovnog skidanja audija ako je već keširan.

**Obrada grešaka:** `FetchResult` razlikuje `Ok`, `Network`, `WrongKey` i `KeyUnavailable`. Pad `mp4::looksLikeMediaSegment()` u `decryptLive()` vodi u `NoSignalWrongKey` sa `SIGNAL_LOST {reason: "wrong_key"}`, retry petljom od `2000 ms` (`refreshKeys()`) i odbacivanjem nevalidnih segmenata (ne idu ni plejeru ni PVR-u). Mrežni otkaz ili `503` duži od `5000 ms` vodi u `NoSignalNetwork` sa `SIGNAL_LOST {reason: "network"}` i `500 ms` retry petljom; oporavak uvek kreće od aktuelnog `max(0, liveEdge)` (`Q-108`) uz `SIGNAL_RESTORED {channel_id, manifest, quality}` i obaveštenje PVR sink-a (`onSignalRestored()`).


### 3.5 Zaštićeno snimanje i reprodukcija (`PvrControl`)

**Osnovna odgovornost:** `PvrControl` (`mw/pvr_control.{h,cpp}`) upravlja celim životnim ciklusom PVR zapisa: neblokirajućim prihvatanjem Live segmenata, otvaranjem novih Multi-Period celina, lokalnim šifrovanjem nekriptovanih kanala, umetanjem `SIGNAL LOST` sekvenci, kontrolom kvote skladišta, bezbednim operacijama upravljanja snimcima (`Save`, `Copy`, `Cut`, `Delete`) i offline reprodukcijom preko `:8091` uz strogu izolaciju po vlasniku (`REQ-26`–`REQ-44`, `REQ-47`–`REQ-49`, `REQ-76`, `TR-SW-15`–`TR-SW-30`, `TR-SW-50`).

![Tok snimanja i SIGNAL LOST segmenata (DF-2)](./diagrams/dataflow_DF-2.png)

![Stanja PVR snimanja (ST-2)](./diagrams/state_ST-2.png)

**Unutrašnja logika i strukture podataka:**

1. **Mašina stanja (`RecState`) i red (`pvrQueue`):** Snimanje se kreće između stanja `Idle`, `Recording`, `Paused` i `NoSignal`. Po pozivu `start()`, `PvrControl` proverava `state_ == Idle`, validira odredište kroz `StoragePal::resolveInternalPath()` i proverava da li `freeMegabytes >= 500` (`config_.minFreeMb`). Ako uslovi prođu, generiše `recording_id = "rec-<unix_ms>"`, sanitizuje naziv u formatu `YYYY:MM:DD_HH:MM_<Kanal>` (`sanitizeName()` zadržava `[A-Za-z0-9_-:]`, razmake i ostale znakove pretvara u `_`, a `uniqueDirectory()` po potrebi dodaje sufiks `_2`, `_3`, …), kreira direktorijum, poziva `crypto_.createKeyTable(id, owner)` i atomično zapisuje inicijalni `recording.json` sa `status: "recording"`. Segmenti iz `LiveReceiver`-a ulaze kroz `LiveSegmentSink::onLiveSegment()` u `std::deque<LiveSegment> queue_` ograničen na `kQueueLimit = 16` elemenata pod zasebnim `queueMutex_` (ako je red pun, najstariji segment se odbacuje uz `LOG_WARN`); u stanju `Paused` ulazni segmenti se jednostavno ne stavljaju u red, tako da pauzirani interval ne zauzima prostor i ne ostavlja prazninu u zapisu (`A-35`). Pozadinska nit `writerLoop()` prazni red van zaključavanja mrežnog prijema.

2. **Multi-Period model (`RecordingPeriod` i `RecordingMeta`):** Svaki zapis na disku predstavljen je nizom perioda u `recording.json`:

   ```cpp
   struct RecordingPeriod {
     std::string dir;               // "p000", "p001", ...
     std::string kind;              // "channel" | "signal_lost"
     std::string channelId;
     int64_t startIndex = 0;        // početni globalni indeks segmenta u snimku
     int64_t firstLocal = 0;        // početni lokalni indeks fajla unutar perioda (pomeran pri Cut-u)
     int64_t count = 0;             // broj 2-sekundnih A/V parova u periodu
     uint32_t videoTimescale = 12800, audioTimescale = 48000;
     uint64_t videoPto = 0, audioPto = 0;
     std::string videoCodec = "avc1.4d4028", audioCodec = "mp4a.40.2";
     std::string repId;             // npr. "v1080", "v720", "v360" ("" kod signal_lost)
     int width = 1920, height = 1080, bandwidth = 4500000;
   };
   ```

   U `writeLiveSegment()`, novi poddirektorijum `pNNN/` (`openPeriod()`) otvara se pri svakom od pet događaja: (a) prvi segment snimka (`needNewPeriod_`), (b) promena kanala (`period->channelId != seg.channelId`), (c) skok indeksa segmenta (`seg.number != lastLiveNumber_ + 1`), (d) nastavak posle pauze ili povratak posle prekida signala, i (e) promena ABR reprezentacije (`period->repId != seg.videoRepId`, `Q-132`). `openPeriod()` čita `timescale` iz `init-*.mp4` (`mp4::readTimescale()`), postavlja `videoPto`/`audioPto` iz `tfdt` prvog segmenta novog bloka (`mp4::readBaseMediaDecodeTime()`), upisuje `init-video.mp4` i `init-audio.mp4` pomoću `files::writeDurable()` i dodaje period u `recording.json`.

3. **Politika šifrovanja na disku i `SIGNAL LOST` slate:** Za kanale zaštićene na head-end-u (`seg.channelEncrypted == true`), `appendSegment()` upisuje **neizmenjene šifrovane bajtove** (`seg.encryptedVideo`, `seg.encryptedAudio`) dobijene preko mreže — bez dešifrovanja na disk — i beleži odgovarajući `key_id` i `key_hex` za globalni indeks segmenta u `<data_root>/sys_mem/keys/<id>.keys.json`. Za neenkriptovane kanale poput `CH4` (`seg.channelEncrypted == false`), pri otvaranju svakog novog neprekidnog perioda generiše se svež nasumičan 128-bitni ključ `localKey_ = ChannelKey::random(nextLocalKeyId_--)` (`key_id = -1, -2, ...`), oba traka (`video`, `audio`) šifruju se pomoću `SystemCryptoPal::xorInPlace()` pre upisa i beleže pod negativnim `key_id`. Ako tokom snimanja `LiveReceiver` javi `onSignalLost()`, `PvrControl` prelazi u `RecState::NoSignal`, a nit `slateLoop()` svake `2 s` u poseban period `kind: "signal_lost"` upisuje kopiju unapred pripremljenog 2-sekundnog klipa `assets/signal_lost/` (`writeSlateSegment()`), prepisujući mu `tfdt` (`j * 2 * timescale`) i `mfhd` (`j + 1`) radi kontinuiteta vremenske ose i beležeći `ChannelKey::zero()` (`key_id = 0`, 32 nule) jer taj slate ne nosi zaštićeni program (`Q-124`).

4. **Nadzor kvote skladišta:** Posle svakog upisanog segmenta proverava se `freeMb = storage_.freeMegabytes(active_->dir)` preko POSIX `statvfs`. Pad ispod `500 MB` odmah objavljuje `REC_DISK_LOW` i zaustavlja snimanje (`finishRecording("disk_low")`) čuvajući sav dotadašnji sadržaj (`REQ-31`). Pored toga, konzervativna procena preostalog vremena računa se prema vršnom `1080p` protoku:

   $$\text{kMegabytesPerMinute} = \frac{(4{,}500{,}000 + 128{,}000) / 8 \cdot 60}{1024 \cdot 1024} \approx 33{,}10\text{ MB/min}$$

   Čim `freeMinutes = (freeMb - minFreeMb) / kMegabytesPerMinute` padne ispod `warnFreeMinutes` (`60`), jednom po aktivnom snimku emituje se `REC_SPACE_LOW {free_mb, free_minutes}` (`Q-135`), a snimanje se nastavlja.

5. **Biblioteka, operacije `Copy` / `Cut` / `Delete` i reprodukcija:** `scanRecordings()` rekurzivno prolazi `<data_root>`, namerno preskačući `sys_mem`, `state`, `logs` i `pNNN/` poddirektorijume čim nađe `recording.json`, a `list(owner)` i sve metode manipulacije odbijaju tuđe snimke (`404 NOT_FOUND`) ili aktivan snimak (`409 RECORDING_ACTIVE`). `copy()` proverava slobodan prostor uvećan za rezervu `500 MB`, kopira stablo fajlova, dodeljuje novi `rec-<ms>` ID i klonira `.keys.json` (`cloneKeyTable()`). `cut()` zaokružuje trajanje na granicu 2-sekundnih segmenata:

   $$\text{remove} = \operatorname{clamp}\!\left(\operatorname{llround}\!\left(\frac{\text{seconds}}{2{,}0}\right),\ 1,\ \text{total} - 1\right)$$

   ![Skraćivanje snimka bez dešifrovanja (DF-4)](./diagrams/dataflow_DF-4.png)

   Kod sečenja sa početka (`side == "start"`), `cut()` briše fajlove sa početka prvog perioda, uvećava `firstLocal`, umanjuje `count` i **pomerа `videoPto` i `audioPto`** za `n * 2 * timescale` (bez dodirivanja ijednog kriptovanog bajta preostalih `.m4s` segmenata!), briše eventualno ispražnjene `pNNN/` direktorijume, preindeksira `startIndex` preostalih perioda i pomera/odseca opsege `[segment_start, segment_end]` u `.keys.json`; kod sečenja sa kraja (`side == "end"`) brišu se fajlovi sa kraja i skraćuju gornje granice opsega ključeva. Za reprodukciju, `playbackManifest()` dinamički gradi statički Multi-Period XML MPD (`type="static"`, `mediaPresentationDuration="PT<2*N>S"`), gde svaki neprazan period dobija sopstveni `<Period id="pNNN" start="PT..." duration="PT...">` i `<SegmentTemplate>` sa `startNumber`, `presentationTimeOffset` i `$Number%06d$.m4s`. Prilikom HTTP zahteva za segment na `:8091`, `playbackSegment()` izračunava `globalIndex = p->startIndex + (localIndex - p->firstLocal)` i poziva `crypto_.decryptRecordingSegment()` u RAM-u.

![Reprodukcija snimka i provera ključa (DF-3)](./diagrams/dataflow_DF-3.png)

**Obrada grešaka:** Ako ključ nedostaje ili nakon XOR-128 dekripcije segment ne prođe proveru potpisa (`moof`/`mdat`), `playbackSegment()` vraća **HTTP `403`**, a pod zasebnim `playbackMutex_` obezbeđuje da se za dati `recording_id` emituje tačno jedan `KEY_ERROR {recording_id, code}` SSE događaj (`ERR_KEY_MISSING` ili `ERR_KEY_INVALID`) po otvaranju reprodukcije (`openPlayback()` resetuje zastavicu `keyErrorReportedFor_`). Spoljne putanje u `start()`, `save()` i `copy()` vraćaju `400 EXTERNAL_PATH`, kolizije naziva `409 NAME_EXISTS`, a nevalidni parametri sečenja (`seconds <= 0`, `seconds >= total * 2` ili nepoznato `side`) `400 INVALID_CUT`.

---

### 3.6 Elektronski programski vodič (`EpgControl`) i zakazivanje snimanja (`Reminder`)

**Osnovna odgovornost:** `EpgControl` (`mw/epg_control.{h,cpp}`) održava svežu 24-časovnu programsku šemu svih kanala i računa trenutnu/sledeću emisiju za Info Banner i EPG mrežu, dok `Reminder` (`mw/reminder.{h,cpp}`) validira, perzistira, podseća, pokreće, zaustavlja i produžava zakazana snimanja nezavisno od stanja Web UI-ja (`REQ-14`, `REQ-15`, `REQ-18`, `REQ-19`, `REQ-62`–`REQ-71`, `TR-SW-13`, `TR-SW-34`, `TR-SW-35`, `TR-SW-46`).

![Tok EPG podataka do prikaza i baze rasporeda (DF-6)](./diagrams/dataflow_DF-6.png)

**Unutrašnja logika i strukture podataka:**
* **`EpgControl`:** Poziva se po prijavi (`start()`). Pozadinska nit `run()` preuzima `GET /api/v1/epg`; ako uspe, atomično menja `epg_` i čeka `30 min` (`config_.epgRefreshMin`) na `condition_variable`; ako ne uspe, zadržava poslednji uspešan keš u memoriji i ponavlja pokušaj za `60 s` (`Q-39`), uz podršku za trenutno buđenje (`refreshNow()`, korišćeno nakon dodavanja kanala preko `yt_dl.py`). Metoda `query(channelId)` parsira ISO 8601 stringove sa lokalnom vremenskom zonom (`parseIso()` preko `timegm` minus UTC offset), pronalazi događaj za tekuće `std::time(nullptr)` (`now`) i prvi naredni (`next`), te postavlja `available: true` samo ako je trenutna emisija pronađena (`Q-40`).
* **`Reminder`:** Svi termini čuvaju se u `state/schedule.json` u okviru vektora `std::vector<ScheduleItem> items_`:

  ```cpp
  struct ScheduleItem {
    std::string id, owner, channelId, channelName, name, location;
    std::time_t start = 0, end = 0;
    std::string state = "scheduled";   // scheduled | recording | done | missed | cancelled
    bool reminded = false;
    bool endReminded = false;          // 60 s upozorenje pred kraj (REQ-65)
    bool missedNotified = false;
  };
  ```

  Pri dodavanju termina (`add()`), `Reminder` sprovodi **pet strogih pravila validacije**: (1) ispravan format `YYYY-MM-DDTHH:MM` lokalnog vremena, (2) `start > now`, (3) `end > start`, (4) `location` prolazi `StoragePal::resolveInternalPath()` i `freeMegabytes >= minFreeMb` (`500 MB`), i (5) odsustvo vremenskog preklapanja (`i.start < end && start < i.end`) sa **svim** aktivnim (`scheduled` ili `recording`) terminima bilo kog korisnika (`A-46`). Svako narušavanje vraća `400 SCHEDULE_INVALID` sa tačnim opisom razloga.
  Petlja `run()` budi se svake `1 s` i prolazi korake za sve stavke:
  1. ako je `scheduled` i `now >= i.end`: označava `state = "missed"` (uređaj bio ugašen);
  2. ako je `scheduled`, `start - now <= 60 s` (`> 0`), `!reminded` i prijavljen je vlasnik (`currentUser() == i.owner`): postavlja `reminded = true` i objavljuje `SCHEDULE_REMINDER {seconds_left: 60}`;
  3. ako je `scheduled` i `now >= i.start`: ako vlasnik nije prijavljen (`currentUser() != i.owner`, `REQ-71`, `Q-78`), stavka prelazi u `missed` bez izvršenja; inače prelazi u `recording` i izvan `Reminder::mutex_` poziva `startFn_` (`Receiver::startScheduled()` — koji gasi eventualno aktivno ručno snimanje, prebacuje kanal sa `live_.zapSync()` ako već nije aktivan i pokreće `pvr_.start()`); ako `startFn_` vrati `false` (npr. disk `< 500 MB` ili `NO_SIGNAL`), stavka prelazi u `missed`;
  4. ako je `recording`, `!endReminded` i `end - now <= 60 s` (`> 0`): ako je snimanje još aktivno (`isActive_()`), postavlja `endReminded = true` i emituje `SCHEDULE_END_REMINDER {seconds_left: 60}` za `ExtendDialog` (`Q-133`);
  5. ako je `recording` i `now >= i.end`: prelazi u `done` i poziva `stopFn_` samo ako je zakazani snimak još aktivan (`A-48` — ako ga je korisnik već ručno zaustavio na `R` i pokrenuo novo ručno snimanje, kraj starog termina ne dira novo snimanje).

  Metoda `extend(id, owner, newEnd)` dozvoljava produženje samo dok je `state == "recording"` (u suprotnom `409 NOT_RECORDING`), proverava da je `newEnd > it->end` i `newEnd > now`, proverava preklapanje sa ostalim terminima za prošireni interval (`400 SCHEDULE_INVALID`), resetuje `endReminded = false` kako bi se upozorenje ponovilo `60 s` pred novi kraj ako je ostalo više od minuta (`TC-55`), i snima ažurirani `schedule.json`. `takeMissed(owner)` jednom vraća listu propuštenih termina pri prijavi i obeležava `missedNotified = true`.

**Obrada grešaka:** Korumpiran `schedule.json` pri podizanju loguje `LOG_WARN` i inicijalizuje prazan raspored bez rušenja procesa; otkazivanje nepostojećeg ili već pokrenutog termina vraća `404 NOT_FOUND`.

---

### 3.7 Platformski sloj apstrakcije (`PAL`) i pomoćni moduli

**Osnovna odgovornost:** Moduli u `middleware/src/pal/` i `middleware/src/util/` predstavljaju granicu prema Linux POSIX okruženju, fajl sistemu i mreži (`AD-02`, `AD-05`, `NFR-06`–`NFR-09`, `NFR-13`, `NFR-14`).

![Detalj platformskog sloja apstrakcije (PAL)](./diagrams/blok_detail_PAL.png)

* **`SystemCryptoPal` (`pal/system_crypto_pal.{h,cpp}`):** Čuva tabele ključeva isključivo u `<data_root>/sys_mem/keys/<id>.keys.json`. Direktorijum se formira sa POSIX dozvolama `0700`, a sami fajlovi upisuju atomično sa `0600` (`atomicWrite(..., 0600)`), izolovano od Web UI korena. Ključ `ChannelKey` nosi `keyId` (`> 0` za head-end rotaciju, `0` za nulti ključ `SIGNAL LOST` / pass-through, `< 0` za lokalno generisane ključeve putem `std::random_device`) i `std::array<uint8_t, 16> bytes`. Primenjuje simetričnu `xorInPlace(data, key)` transformaciju (`data[i] ^= key.bytes[i % 16]`). Za optimizaciju upisa uzastopnih segmenata istog ključa, `recordSegmentKey()` održava keš poslednje tabele u `cached_` i spaja susedne indekse sa istim `(channelId, keyId)` u jedan `KeyEntry` opseg `[segmentStart, segmentEnd]`. Pri čitanju (`decryptRecordingSegment()`), razlikuje tri statusa (`DecryptStatus`):
  * `KeyMissing` (`"ERR_KEY_MISSING"`): fajl `.keys.json` ne postoji, JSON ne može da se parsira, `algorithm != "XOR-128"` ili opseg za traženi `segmentIndex` nije pronađen;
  * `KeyInvalid` (`"ERR_KEY_INVALID"`): dekriptovani bajtovi ne prolaze `mp4::looksLikeMediaSegment(data)` proveru ISO BMFF strukture (npr. `demo_keys.sh corrupt`);
  * `Ok`: ključ pronađen i dešifrovan `.m4s` segment je strukturno ispravan (`moof` + `mdat`).
  Pored toga, `decryptLive()` obavlja istu proveru na Live putanji i vraća `std::nullopt` ako dešifrovani bafer ne liči na validan fMP4 segment.
* **`StoragePal` (`pal/storage_pal.{h,cpp}`):** Pri konstrukciji kreira `data_root` i kanonizuje ga preko `fs::weakly_canonical()`. Ključna bezbednosna metoda `resolveInternalPath(userPath)` normalizuje relativnu putanju korisnika u odnosu na `data_root`, **odbacuje svaku apsolutnu putanju** (poput `/media/usb` ili `/run/media`), svaku `..` komponentu i svaki simbolički link čiji kanonizovani cilj izlazi van prefiksa `dataRoot_` (`std::mismatch`), vraćajući `std::nullopt` (što REST sloj mapira na `400 EXTERNAL_PATH`, `NFR-06`). Za merenje slobodnog prostora `freeMegabytes()` poziva POSIX `statvfs` (`f_bavail * f_frsize / (1024 * 1024)`), dok `directorySize()` sabira bajtove svih redovnih fajlova snimka za statistiku zauzeća i proveru prostora pre `Copy`.
* **`HttpClient` (`pal/http_client.{h,cpp}`):** Obmotava `libcurl` (`CURL_GLOBAL_ALL`). Za svaki `GET`/`POST` zahtev kreira izolovan `CURL*` handle (`curl_easy_init()`), postavlja `CURLOPT_NOSIGNAL = 1L` (bezbednost za višenitno okruženje bez signala), zaglavlje `Authorization: Bearer <token>`, donji limit `CURLOPT_TIMEOUT_MS` (podrazumevano `5000 ms`, odnosno `2500 ms` kod ABR probe viših nivoa kvaliteta), prikuplja zaglavlja odziva malim slovima (radi čitanja `x-key-id`) i vraća `HttpResponse` sa delimičnim baferom ako je konekcija prekinuta timeout-om (`networkError()` kad je `status == 0`).
* **Pomoćni moduli (`util/`):**
  * `files.cpp`: `atomicWrite(path, data, mode)` kreira privremeni fajl `<path>.tmp`, zapisuje sve bajtove u petlji otpornoj na `EINTR`, poziva POSIX `fsync(fd)`, zatvara deskriptor, atomično preimenuje (`::rename`) preko postojećeg fajla, primenjuje traženi `::chmod` i na kraju poziva `fsyncDirectory()` nad roditeljskim direktorijumom (`NFR-09`, `AD-05`); `writeDurable()` zapisuje segmente medija uz `0644` i `fsync(fd)` pre upisa metapodataka.
  * `mp4.cpp`: niskonivovski big-endian ISO BMFF parser bez spoljnih zavisnosti: `readTopBoxes()` prolazi top-level kutije uključujući 64-bitnu veličinu (`size == 1`) i kutiju do kraja fajla (`size == 0`); `looksLikeMediaSegment()` zahteva da je prva kutija `styp`, `sidx`, `moof` ili `emsg` i da su prisutne i `moof` i `mdat` kutije; `readTimescale()` pronalazi `moov → trak → mdia → mdhd` (v0 32-bit i v1 64-bit); `readBaseMediaDecodeTime()` i `writeBaseMediaDecodeTime()` čitaju/menjaju `moof → traf → tfdt` (v0/v1); `writeSequenceNumber()` menja `moof → mfhd`; `stripTopLevelBox()` izbacuje top-level `sidx`.
  * `config.cpp` i `log.cpp`: `Config::load()` čita `config/receiver.json`, širi `~` (`$HOME`) i određuje `webRoot` i `signalLostDir`; `log::write()` formatira `YYYY-MM-DDTHH:MM:SS.mmm LEVEL MODUL poruka` pod `g_mutex` na stdout/stderr (`INFO`/`WARN` u `middleware.log`, `ERROR` u `stderr` + fajl, `DEBUG` opciono kad je `debug_log: true`).

---

### 3.8 Web UI / OSD aplikacija i medijski plejer (`web/js/`)

**Osnovna odgovornost:** Frontend aplikacija (`index.html`, `css/app.css`, `web/js/`) radi u `Google Chrome / Chromium --kiosk` prozoru bez frameworka i build koraka, primenjujući MVP obrazac nad lokalnim Shaka Player-om `5.3.6` i isključivo lokalnim URL-ovima (`127.0.0.1:8090` i `:8091`, `REQ-09`–`REQ-22`, `REQ-37`–`REQ-43`, `REQ-50`–`REQ-68`, `TR-SW-36`–`TR-SW-43`, `TR-SW-49`).

![Detalj Web / Application sloja](./diagrams/blok_detail_APP.png)

![Stanja aplikacije i Router steka (ST-1)](./diagrams/state_ST-1.png)

**Unutrašnja logika i strukture podataka:**
* **`Router` (`web/js/router.js`):** Drži jedan globalni `keydown` slušalac na `document`. `normalizeKey()` prevodi `Arrow*`, `Enter`/`NumpadEnter`, `Escape`, `Space`, `Tab`, `NumpadAdd`/`NumpadSubtract` (`vol+`/`vol-`, `Q-82`), cifre sa glavne i numeričke tastature (`digit:0..9`) i pojedinačna slova u normalizovana imena. Stek `this.stack` drži osnovni ekran (`LoginScreen` ili `LiveScreen`) na indeksu `0` i otvorene slojeve iznad njega (lista kanala, EPG, snimci, reprodukcija, podešavanja, dijalozi). Kada je fokus u tekstualnom `<input>` elementu (`typing`), tasteri slova i cifara propuštaju se direktno u polje umesto globalnim prečicama (`REQ-22`), izuzev `Enter`, `Esc`, `Tab`, `ArrowUp`, `ArrowDown` i skupa `screen.textInputKeys` (npr. `['left', 'right']` u `CutDialog`-u). Neobrađen `esc` automatski skida samo vrh steka (`this.pop(screen)` za tačno jedan nivo, `REQ-20`), a osnovni ekran se nikad ne skida.
* **`Model` (`web/js/model.js`):** Jedina komunikaciona tačka ka `:8090`. Svim mutirajućim zahtevima automatski dodeljuje monotono rastući `request_id = ++this.requestId` (`Q-46`), podiže `Error(message)` sa `data.error.code`/`status` pri HTTP greškama i održava `EventSource('/api/events')` koji prosleđuje `13` SSE događaja registrovanim slušaocima (`on(event, fn)`).
* **`Player` (`web/js/player.js`):** Konfiguriše `shaka.Player` sa **`abr: { enabled: false }`** (jer je izvor lokalni `:8091`, pa stvarnu mrežu meri isključivo C++ `AbrController`) i `streaming.inaccurateManifestTolerance: 0`, `bufferingGoal: 10`, `rebufferingGoal: 2`, `retryParameters: { maxAttempts: 3, baseDelay: 500, backoffFactor: 1.5, timeout: 8000 }`. Metoda `load(url, startTime, height)` inkrementira `this.loadToken` (odbacivanje zastarelih zap-ova), privremeno sužava `abr.restrictions` na traženu visinu `height` da Shaka od prvog zahteva traži nivo koji je izabrao middleware, učitava manifest, zatim vraća `abr.restrictions` na `{ minHeight: 0, maxHeight: Infinity }` da bi kasniji pozivi `setVideoHeight(h)` (`shaka.selectVariantTrack(target, false)`) mogli da menjaju nivo kvaliteta na granici segmenta bez pražnjenja bafera. Za `Audio → Mono`, `setMono(true)` povezuje `<video>` kroz Web Audio API graf (`createMediaElementSource` → `ChannelSplitter(2)` → dva `GainNode(0.5)` → `ChannelMerger(2)` → `destination`) za ravnomerni L+R downmix (`Q-86`).
* **Ekrani (`screens/`) i `App` (`main.js`):** Pri startu `App.init()` poziva `GET /api/session`, povezuje SSE i primenjuje sačuvana `Settings` podešavanja na `<video>` (`filter: brightness(...) contrast(...)`, `setVolume`, `setMono`) i `:root` veličinu fonta (`font-size`: `15px` mali, `18px` srednji, `22px` veliki); prikazuje jednokratno propuštene zakazane termine (`toast(..., 6000)`). U `LiveScreen`-u (`live.js`), strelice `↑`/`↓` odmah osvežavaju gornji OSD i pokreću `500 ms` zap debounce (`NFR-02`), cifre `0–9` prihvataju do `3` cifre sa `2000 ms` tajmerom ili `ENTER`, `I` otvara trajni Info Banner (posle zap-a gasi se sam za `5000 ms`), `L` otvara `ChannelListScreen` (7 stavki centrirano kad kanala ima $\ge 7$, ciklično omotavanje), `G` 8-kolonski (2 h) `EpgScreen` do +24 h, `P` listu snimaka + `RecordingMenu` (`Play`, `Copy`, `Cut`, `Delete`) + `PlaybackScreen` (`SPACE` pauza, `←`/`→` tačan skok $\pm 5\text{ s}$ sa ponavljanjem na `250 ms` pri držanju tastera, auto-hide OSD `4000 ms` osim kad je pauziran ili pri `KEY_ERROR`), a `S` pun `SettingsScreen` (`Video` sa *Kvalitet slike* `Auto/1080p/720p/540p/360p`, `Audio`, `Recordings` sa statistikom skladišta + formom zakazivanja `Zakazana snimanja`, i `Log Out`).
* **Dijalozi (`dialogs.js`):** `SaveDialog` (podrazumevano preimenovanje/čuvanje ili `Odustani` sa dodatnom potvrdom brisanja), `ReminderDialog` (`Pređi` / `Otkaži` sa 60-sekundnim odbrojavanjem preko celog UI-ja), i `ExtendDialog` (`+15 min` / `+30 min` / `+60 min` dugmad + ručni `HH:MM` unos, automatski na `SCHEDULE_END_REMINDER` sa odbrojavanjem ili ručno nad `● snima se` stavkom, `Q-133`, `Q-134` sa podrškom za `DD.MM.YYYY[.]`, `D.M[.]`, `danas`, `sutra` i prelaze preko ponoći).

![Životni ciklus kompletnog sistema (State Diagram)](./diagrams/state_system_lifecycle.png)

**Obrada grešaka:** Kada `:8090` padne ili odbije sesiju, `App` prikazuje toast ili vraća `LoginScreen`; događaji `SIGNAL_LOST` / `SIGNAL_RESTORED` postavljaju ili uklanjaju `No Signal` prekrivač bez zaustavljanja kontrola promene kanala, otvaranja podešavanja ili biblioteke snimaka (`P`). `QUALITY_CHANGED` sa `reason === "network"` jednom prikazuje neblokirajuće donje obaveštenje `#notice` na `3000 ms` (`notice()` u `ui.js` ne resetuje tajmer ako je ista poruka već vidljiva).

---

### 3.9 Dijagrami sekvenci ključnih scenarija

#### Scenarij 1: Brzo listanje kanala (*Rapid Zapping*), periodična rotacija ključa i ABR spuštanje kvaliteta

Prvi dijagram sekvenci prati kritičnu Live TV putanju od pritiska strelice `↑`, preko `500 ms` debounce-a i `HTTP 202` asinhronog odziva, preuzimanja MPD/ključeva i tihe `16 s` rotacije ključa, pa sve do simuliranog pada mreže (`LinkShaper`) i usklađenog spuštanja kvaliteta u C++ `AbrController`-u i pretraživačkom Shaka Player-u:

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as Web UI + Shaka (:8090/:8091)
  participant API as WebControlApi & LocalMediaStream
  participant RX as LiveReceiver + AbrController
  participant CR as SystemCryptoPal
  participant HE as Head-end + LinkShaper (:8080)

  K->>UI: Strelica ↑ (brzo listanje)
  Note over UI: LiveScreen odmah menja OSD i pokreće 500 ms debounce
  UI->>API: POST /api/zap {channel_id: "ch1", request_id: 12}
  API-->>UI: HTTP 202 {request_id: 12}
  API->>RX: zap(ch1, 12) — gasi staru Session.running, pokreće novu nit
  RX->>HE: GET /live/ch1/manifest.mpd + init-v1080.mp4 + init-audio.mp4
  HE-->>RX: 200 MPD (v1080..v360) + init segmenti
  RX->>HE: GET /api/v1/channels/ch1/key
  HE-->>RX: 200 {current: key_id 17, next: key_id 18}
  RX->>HE: GET /live/ch1/v1080/{n}.m4s + audio/{n}.m4s
  HE-->>RX: 200 XOR-128 šifrovan segment + zaglavlje X-Key-Id: 17
  RX->>CR: decryptLive(encrypted, key_17) + provera moof/mdat
  CR-->>RX: OK (dešifrovan bafer u RAM keš 40 segmenata)
  RX-->>API: EventBus.publish(ZAP_READY {request_id: 12, manifest, quality})
  API-->>UI: SSE ZAP_READY
  UI->>API: GET :8091 /media/live/ch1/manifest.mpd + segmente (Shaka abr=off)

  Note over RX,HE: Periodična rotacija na 16 s (8 segmenata)
  HE-->>RX: segment n+8 sa zaglavljem X-Key-Id: 18
  Note over RX: keyFor() odmah promoviše keširani nextKey (key 18) u currentKey
  RX->>HE: GET /api/v1/channels/ch1/key (unapred dovlači key_id 19)

  Note over RX,HE: Pad mreže preko POST /admin/bandwidth
  HE-->>RX: Spor video v1080 -> prekid HTTP zahteva na 2500 ms uz delimične bajtove
  Note over RX: AbrController (EWMA + 0.85 safety) odmah obara nivo na v360
  RX-->>API: EventBus.publish(QUALITY_CHANGED {height: 360, auto: true, reason: "network"})
  API-->>UI: SSE QUALITY_CHANGED
  UI->>UI: Player.selectVariantTrack(360p, false)<br/>+ Banner + obaveštenje notice (3000 ms)
```

#### Scenarij 2: Zaštićeno Multi-Period PVR snimanje sa `SIGNAL LOST` sekvencom i offline reprodukcijom

Drugi dijagram sekvenci prikazuje neprekidno grananje Live toka u asinhroni PVR upisnik, prelazak u `SIGNAL LOST` tokom prekida signala, bezbedno čuvanje i kasniju offline reprodukciju preko `SystemCryptoPal`-a uz blokadu pri oštećenom ili nedostajućem ključu:

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as Web UI + Shaka
  participant API as WebControlApi & LocalMediaStream
  participant RX as LiveReceiver
  participant PVR as PvrControl + StoragePal
  participant CR as SystemCryptoPal

  K->>UI: Pritisak na R (pokretanje snimanja)
  UI->>API: POST /api/record/start
  API->>PVR: start(owner, ch1, program, "recordings")
  PVR->>PVR: statvfs >= 500 MB + mkdir + pvr_.saveMeta()
  PVR->>CR: createKeyTable(rec_id, owner) -> 0700/0600 .keys.json
  API-->>UI: 200 {recording_id} + SSE REC_STATUS("recording")

  loop Neprekidni prijem (writerLoop Consumer)
    RX->>PVR: onLiveSegment(seg) -> pvrQueue (limit 16)
    Note over PVR: Promena kvaliteta/kanala/pauze otvara novi period p001/
    PVR->>PVR: writeDurable(p00x/{video,audio}/NNNNNN.m4s) + atomicWrite(recording.json)
    PVR->>CR: recordSegmentKey(rec_id, globalIdx, ch, key)
  end

  alt Prekid signala tokom snimanja (mreža > 5 s ili pogrešan ključ)
    RX->>PVR: onSignalLost() -> RecState::NoSignal
    PVR->>PVR: slateLoop (svake 2 s) -> p002/ + tfdt/mfhd rewrite
    PVR->>CR: recordSegmentKey(rec_id, idx, ch, key_id=0 / zero)
    RX->>PVR: onSignalRestored() -> otvara p003/ za nastavak
  end

  K->>UI: R (stop) -> ENTER u SaveDialog
  UI->>API: POST /api/record/stop -> SSE REC_STATUS("stopped", reason: "user")
  UI->>API: POST /api/record/save {name, location}
  PVR->>PVR: resolveInternalPath(location) + saveMeta(done)

  Note over UI,CR: Offline reprodukcija snimka (head-end nedostupan)
  K->>UI: P -> ENTER -> Play
  UI->>API: POST /api/recordings/{id}/play -> 200 {manifest: ":8091/media/playback/{id}/manifest.mpd"}
  UI->>API: GET :8091 /media/playback/{id}/p000/video/000000.m4s
  API->>PVR: playbackSegment(id, "p000", "video", 0)
  PVR->>CR: decryptRecordingSegment(id, globalIdx, data)
  alt Validan ključ u .keys.json i moof/mdat potpis OK
    CR-->>PVR: DecryptStatus::Ok (dešifrovano samo u RAM-u)
    PVR-->>API: 200 + dekriptovan .m4s
  else .keys.json nedostaje ili pogrešan ključ
    CR-->>PVR: ERR_KEY_MISSING / ERR_KEY_INVALID
    PVR-->>API: HTTP 403 + jednokratni SSE KEY_ERROR
    UI->>UI: PlaybackScreen.showKeyError()<br/>blokira i zaustavlja plejer
  end
```

#### Katalog objedinjenih i pojedinačnih sekvencnih dijagrama specifikacije (`SEQ-1`–`SEQ-8`)

Pored dva fokusirana dijagrama iznad, celokupna interakcija po svim funkcionalnim grupama dokumentovana je kroz objedinjeni dijagram životnog veka i osam pojedinačnih dijagrama (`sequence_state_diagrams.md`):

![Objedinjeni UML dijagram sekvence celog sistema](./diagrams/uml_sequence_full.png)

* **SEQ-1 — Pokretanje, prijava, lista kanala i EPG:** Prikazuje dva puta pri pokretanju: automatsko učitavanje važećeg `state/session.token` (`restoreSession()`), odnosno `LoginScreen` → `POST /api/auth/login` → HMAC autentifikacija i pokretanje `EpgControl::start()` + početnog `zap`-a (`last_channel` ili prvi kanal).

![SEQ-1 — Pokretanje, prijava, lista kanala i EPG](./diagrams/seq_SEQ-1.png)

* **SEQ-2 — Promena kanala (`debounce`, otkazivanje, ključ i Live):** Ilustruje paralelno osvežavanje OSD-a u Web UI-ju, otkazivanje ranijih zahteva pomoću rastućeg `request_id` / `loadToken` mehanizma i pripremu nove `LiveReceiver::Session` niti sa startom `6 s` iza live ivice.

![SEQ-2 — Promena kanala i Rapid Zapping](./diagrams/seq_SEQ-2.png)

* **SEQ-3 — Rotacija ključa, prekid mreže i pogrešan ključ:** Pokazuje tihu promociju unapred keširanog `nextKey` na 16-sekundnoj granici (`X-Key-Id`), razlikovanje `NoSignalNetwork` (`5 s` prag, `500 ms` ponovni pokušaj) od `NoSignalWrongKey` (pad `moof`/`mdat`, `2 s` osvežavanje ključa) i nastavak isključivo od live ivice.

![SEQ-3 — Rotacija ključa i oporavak signala](./diagrams/seq_SEQ-3.png)

* **SEQ-4 — Ručno zaštićeno snimanje, pauza, zap, stop i `SaveDialog`:** Dokumentuje prelazak `RecState` stanja, grananje segmenta u `pvrQueue`, otvaranje novih `pNNN/` perioda pri promeni kanala ili pauzi, te izbor između preimenovanja, čuvanja na `ESC` ili potvrđenog odbacivanja snimka (`Odustani`).

![SEQ-4 — Ručno zaštićeno snimanje](./diagrams/seq_SEQ-4.png)

* **SEQ-5 — Lista snimaka, offline reprodukcija i blokada ključa:** Detaljiše vlasničko filtriranje, statički Multi-Period MPD na `:8091`, RAM-only dekripciju preko `SystemCryptoPal`-a i tok `HTTP 403` → jednokratni SSE `KEY_ERROR` → zaključavanje `PlaybackScreen`-a.

![SEQ-5 — Reprodukcija snimka i greške ključa](./diagrams/seq_SEQ-5.png)

* **SEQ-6 — Zakazano snimanje, podsetnik (`60 s`) i produženje (`Extend`):** Prikazuje `1 s` nadzornu petlju `Reminder`-a, otvaranje `ReminderDialog`-a na $T_0 - 60\text{ s}$, rešavanje sukoba sa aktivnim ručnim snimanjem, automatski prelazak na kanal bez interakcije korisnika i dijalog produženja (`SCHEDULE_END_REMINDER` / ručno iz liste).

![SEQ-6 — Zakazano snimanje i produženje](./diagrams/seq_SEQ-6.png)

* **SEQ-7 — Dinamičko dodavanje kanala tokom rada (`yt_dl.py` + `CHANNELS_UPDATED`):** Prikazuje transkodiranje novog izvora u ABR lestvicu (`v1080`–`v360`), bezbedni `POST /admin/reload` na `:8080` bez resetovanja aktivnih ključeva i `POST /api/channels/refresh` koji osvežava `ServiceControl` i `EpgControl` bez prekida tekućeg gledanja ili snimanja.

![SEQ-7 — Osvežavanje liste kanala tokom rada](./diagrams/seq_SEQ-7.png)

* **SEQ-8 — Adaptive streaming (`ABR`): pad, oporavak i ručna gornja granica:** Pokazuje odziv na `POST /admin/bandwidth`, `2,5 s` prekid preuzimanja, pesimističko spuštanje u `AbrController`-u, `QUALITY_CHANGED` propagaciju u `Player.selectVariantTrack(..., false)`, pojavu `#notice` trake, stepenasti oporavak posle `3` stabilna segmenta i poštovanje `video.quality` ograničenja.

![SEQ-8 — Adaptive streaming (ABR)](./diagrams/seq_SEQ-8.png)

---

## 4. Interfejsi, protokoli i formati podataka

### 4.1 Spoljni Head-end API (`127.0.0.1:8080` — `headend/headend.py`)

| Grupa / Operacija | HTTP metod i putanja | Zaglavlja / Telo zahteva | Odgovor (`200`) | Kodovi grešaka |
| :--- | :--- | :--- | :--- | :--- |
| Prijava korisnika (`LOG IN`) | `POST /api/v1/auth/login` | `{"username","password"}` | `{"token":"<64-hex>"}` | `400`, `401 INVALID_CREDENTIALS`, `503 OUTAGE` |
| Odjava (opciona na HE) | `POST /api/v1/auth/logout` | `Authorization: Bearer <t>` | `{}` *(prijemnik je ne poziva, `Q-15`)* | `401 INVALID_TOKEN`, `503 OUTAGE` |
| Lista servisa (`GET SERVICES`) | `GET /api/v1/services` | `Authorization: Bearer <t>` | `{"channels":[{"channel_id","number","name","manifest","encrypted"}]}` | `401 INVALID_TOKEN`, `503 OUTAGE` |
| Elektronski vodič (`GET EPG`) | `GET /api/v1/epg` | `Authorization: Bearer <t>` | `{"generated_at","channels":[{"channel_id","events":[{"title","start","end"}]}]}` | `401 INVALID_TOKEN`, `503 OUTAGE` |
| Ključevi kanala (`GET CHANNEL KEY`) | `GET /api/v1/channels/{id}/key` | `Authorization: Bearer <t>` | `{"channel_id","current":{"key_id","key_hex"},"next":{"key_id","key_hex"}}` | `401`, `404 UNKNOWN_CHANNEL`, `409 NOT_ENCRYPTED`, `503` |
| Live DASH manifest | `GET /live/{ch}/manifest.mpd` | — | XML dynamic MPD (prozor `5` segmenata, `v1080`–`v360` + `audio`) | `404 UNKNOWN_CHANNEL`, `503 OUTAGE` |
| Init i medijski segmenti | `GET /live/{ch}/init-{rep}.mp4`, `GET /live/{ch}/init-audio.mp4`, `GET /live/{ch}/{rep}/{n}.m4s`, `GET /live/{ch}/audio/{n}.m4s` | — | Binarno `video/mp4`; na `.m4s` zaglavlje `X-Key-Id: <id>` (XOR-128 šifrovano ako je `encrypted: true`; `init` čist) | `404 UNKNOWN_CHANNEL` / `UNKNOWN_REPRESENTATION` / `SEGMENT_NOT_AVAILABLE`, `503` |
| Admin status | `GET /admin/status` | — | `{"outage","corrupt_all","corrupt_channels","bandwidth_kbps","channels","live_edge","current_key_id","representations"}` | — |
| Ograničenje propusnosti (`ABR`) | `POST /admin/bandwidth` | `{"kbps": 1500}` (`0` / `null` = neograničeno) | `{"bandwidth_kbps": <int / null>}` | `400 INVALID_BANDWIDTH` |
| Kvar ključa kanala | `POST /admin/corrupt-key` | `{"enabled": true, "channel_id"?: "ch1"}` | `{"corrupt_all","corrupt_channels"}` | `400` |
| Prekid mreže head-end-a | `POST /admin/outage` | `{"enabled": true}` | `{"outage": <bool>}` | `400` |
| Dinamički reload kanala | `POST /admin/reload` | prazno telo | `{"reloaded": true, "channels": [...], "missing": [...]}` | `500 RELOAD_FAILED` |

### 4.2 Lokalni REST API (`127.0.0.1:8090`) i lokalni medijski strim (`127.0.0.1:8091`)

| Operacija | HTTP metod i putanja (`:8090`) | Telo / Parametri | Uspešan odgovor | Napomene i greške |
| :--- | :--- | :--- | :--- | :--- |
| Statički Web UI | `GET /` | — | `index.html`, `js/*`, `css/*`, `vendor/*` | Poslužuje direktorijum `web/` |
| Prijava | `POST /api/auth/login` | `{"username","password"}` | `200 {"user"}` | `400 EMPTY_FIELDS`, `401 INVALID_CREDENTIALS`, `503 NO_SIGNAL` |
| Stanje sesije | `GET /api/session` | — | `200 {"logged_in","user","online","missed_schedules"}` | Proverava oporavak mreže ako je ranije bio offline |
| Odjava | `POST /api/auth/logout` | `{"save_active_recording": true}` | `200 {}` | Zaustavlja aktivno snimanje i briše `session.token` |
| Lista kanala | `GET /api/channels` | — | `200 {"channels":[...],"from_cache":bool}` | Osvežava sa head-end-a ili vraća 30-min keš (`401 NOT_LOGGED_IN`) |
| Reload kanala | `POST /api/channels/refresh` | — | `200 {"channels":[...],"from_cache":bool}` | Poziva `yt_dl.py`; emituje `CHANNELS_UPDATED` (`401 NOT_LOGGED_IN`) |
| Promena kanala (`Zap`) | `POST /api/zap` | `{"channel_id","request_id"}` | `202 {"request_id"}` | Asinhrono; rezultat ide kroz `ZAP_READY` / `SIGNAL_LOST` (`404 UNKNOWN_CHANNEL`) |
| EPG podaci | `GET /api/epg?channel_id={id}` | query `channel_id` | `200 {"channel_id","available","now","next","events":[...]}` | `now`/`next` iz `EpgControl::query()` |
| Opšti status | `GET /api/status` | — | `200 {"live":{...},"recording":{...},"user"}` | Uključuje `quality` objekat (nivo, `auto`, `cap_height`, `levels`) |
| Kontrola snimanja | `POST /api/record/start`, `/pause`, `/resume`, `/stop` | `{"request_id"?}` | `200` (`start` vraća `{"recording_id","name"}`; `stop` dodaje `"location"`) | Emituje `REC_STATUS`; `409 NO_SIGNAL` / `ALREADY_RECORDING` / `NOT_RECORDING` / `NOT_PAUSED`, `507 LOW_SPACE` |
| Čuvanje / preimenovanje | `POST /api/record/save` | `{"recording_id","name","location"}` | `200 {"recording_id","name"}` | `400 INVALID_NAME` / `EXTERNAL_PATH`, `404 NOT_FOUND`, `409 NAME_EXISTS` |
| Lista snimaka | `GET /api/recordings` | — | `200 {"recordings":[...]}` | Filtrirano isključivo po `owner` |
| Pokretanje reprodukcije | `POST /api/recordings/{id}/play` | `{"request_id"?}` | `200 {"manifest","duration_s","name"}` | `manifest` pokazuje na `:8091/media/playback/{id}/manifest.mpd` (`404`, `409`) |
| Kopiranje snimka (`Copy`) | `POST /api/recordings/{id}/copy` | `{"request_id","name","location"}` | `202 {"request_id","recording_id"}` | Asinhrono → `OP_DONE` / `OP_FAILED` (`400`, `404`, `409`, `507`) |
| Skraćivanje snimka (`Cut`) | `POST /api/recordings/{id}/cut` | `{"request_id","side":"start"\|"end","seconds"}` | `202 {"request_id","recording_id"}` | Asinhrono → `OP_DONE {"new_duration_s","removed_s"}` / `OP_FAILED` (`400 INVALID_CUT`) |
| Brisanje snimka | `DELETE /api/recordings/{id}` | — | `200 {}` | Briše direktorijum i `.keys.json` (`404 NOT_FOUND`, `409 RECORDING_ACTIVE`) |
| Podešavanja | `GET /api/settings`, `PUT /api/settings` | Parcijalni JSON za `PUT` | `200 <settings JSON>` | Validira `default_location` (`400 EXTERNAL_PATH`); primenjuje `video.quality` |
| Statistika diska | `GET /api/storage` | — | `200 {"free_mb","free_minutes","used_total_mb","used_own_mb","used_others_mb"}` | Koristi `statvfs()` i zbir vlasništva |
| Zakazana snimanja | `GET /api/schedule`, `POST /api/schedule`, `DELETE /api/schedule/{id}` | `POST`: `{"channel_id","start","end","name","location"}` | `200` (`GET`/`DELETE`), `201` (`POST` novi termin) | `400 SCHEDULE_INVALID` (5 pravila), `404 NOT_FOUND` |
| Produženje termina | `POST /api/schedule/{id}/extend` | `{"end":"YYYY-MM-DDTHH:MM"}` | `200 <ažurirani termin>` | `400 SCHEDULE_INVALID`, `404 NOT_FOUND`, `409 NOT_RECORDING` |
| Odluka na podsetnik | `POST /api/schedule/{id}/decision` | `{"action":"switch"\|"cancel"}` | `200 {}` | `404 NOT_FOUND` |
| SSE tok događaja | `GET /api/events` | `Accept: text/event-stream` | Trajni tok `event: <IME>\ndata: <JSON>\n\n` | `: ping\n\n` na `15 s`; bafer max `200` po klijentu |
| Live DASH strim (`:8091`) | `GET /media/live/{ch}/manifest.mpd`, `init-{rep}.mp4`, `init-audio.mp4`, `{rep}/{n}.m4s`, `audio/{n}.m4s` | CORS: `http://127.0.0.1:8090` | `200` (`application/dash+xml` / `video/mp4`) | Vraća `404` van prozora ili iznad ABR cilja pri zagušenju (`aboveTarget`) |
| Playback DASH strim (`:8091`) | `GET /media/playback/{id}/manifest.mpd`, `{p}/init-{track}.mp4`, `{p}/{track}/{n}.m4s` | CORS: `http://127.0.0.1:8090` | `200` (dešifrovano samo u RAM-u) | **`403`** + jednokratni SSE `KEY_ERROR` ako ključ nedostaje/ne valja; `404` ako ne postoji |

### 4.3 Katalog Server-Sent Events (`GET /api/events`) događaja

| Ime događaja (`event:`) | Polja u JSON `data:` objektu | Izvor i uslov emitovanja |
| :--- | :--- | :--- |
| `ZAP_READY` | `{"request_id","channel_id","manifest","quality":{...}}` | `LiveReceiver`: prvi validan dešifrovani Live segment u kešu za dati `zap` |
| `QUALITY_CHANGED` | `{"channel_id","reason":"network"\|"recovered"\|"manual","rep_id","width","height","label","auto","cap_height","estimate_kbps","levels"}` | `LiveReceiver` / `AbrController`: promena ABR nivoa ili ručno podešavanje |
| `SIGNAL_LOST` | `{"channel_id","reason":"network"\|"wrong_key"}` | `LiveReceiver`: `> 5 s` bez validnog segmenta ili neuspeh `moof`/`mdat` provere |
| `SIGNAL_RESTORED` | `{"channel_id","manifest","quality":{...}}` | `LiveReceiver`: oporavak i prvi validno dešifrovan segment sa live ivice |
| `KEY_ERROR` | `{"recording_id","code":"ERR_KEY_MISSING"\|"ERR_KEY_INVALID"}` | `PvrControl::playbackSegment`: emitovano jednom po `openPlayback()` sesiji |
| `REC_STATUS` | `{"state":"recording"\|"paused"\|"stopped","recording_id","name","location"?,"reason"?,"duration_s"?}` | `PvrControl`: promena stanja snimanja (`reason`: `"user"`, `"disk_low"`, `"schedule_end"`, `"logout"`, `"schedule_preempt"`) |
| `REC_DISK_LOW` | `{"free_mb"}` | `PvrControl`: pad slobodnog prostora ispod `storage.min_free_mb` (`500 MB`) |
| `REC_SPACE_LOW` | `{"free_mb","free_minutes"}` | `PvrControl`: jednokratno kad `1080p` procena padne ispod `warn_free_minutes` (`60 min`) |
| `OP_DONE` | `{"request_id","op":"copy"\|"cut","recording_id","name"?,"new_duration_s"?,"removed_s"?}` | `Receiver::copyAsync` / `cutAsync`: asinhrona operacija završena uspešno |
| `OP_FAILED` | `{"request_id","op":"copy"\|"cut","recording_id","code","message"}` | `Receiver::copyAsync` / `cutAsync`: asinhrona operacija odbijena |
| `SCHEDULE_REMINDER` | `{"schedule_id","channel_id","channel_name","name","start","seconds_left":60}` | `Reminder`: `<= 60 s` pre početka zakazanog termina prijavljenog korisnika |
| `SCHEDULE_END_REMINDER` | `{"schedule_id","channel_id","channel_name","name","end","seconds_left":60}` | `Reminder`: `<= 60 s` pre isteka aktivnog zakazanog snimanja (`Q-133`) |
| `CHANNELS_UPDATED` | `{"channels":[...],"from_cache":false}` | `Receiver::refreshChannels()`: posle uspešnog `POST /api/channels/refresh` |

### 4.4 Kriptografski model, deterministički token i formati na disku

| Mehanizam / Fajl | Specifikacija formata i pravila pristupa |
| :--- | :--- |
| **Deterministički HMAC token (`Q-12`)** | $\text{token} = \operatorname{hex}(\operatorname{HMAC-SHA256}(\text{SERVER\_SECRET},\ \text{username} + \text{":"} + \text{password}))$ (`64` mala hex slova; `SERVER_SECRET` u `headend_config.json`). Čuva se u `state/session.token` (`chmod 0600`), bez isteka roka (`Q-14`). |
| **XOR-128 šifrovanje segmenta (`Q-25`)** | Svaki bajt segmenta šifruje/dešifruje se kao $\text{out}[i] = \text{in}[i] \oplus \text{key}[i \bmod 16]$ gde $i$ kreće od $0$ za svaki `.m4s` fajl (uključujući `styp`/`moof`/`mdat`). `init-*.mp4` ostaju nešifrovani. Rotacija na head-end-u na svakih `8` segmenata (`16 s`, `key_id = floor(n / 8) + 1`). |
| **`<data_root>/recordings/<naziv>/recording.json`** | `recording_id`, `name`, `owner`, `channel`, `program`, `start`, `status` (`recording`\|`done`), `segment_seconds` (`2`), `duration_s`, `periods[]` (`dir`, `kind`, `channel_id`, `start_index`, `first_local`, `count`, `video_timescale`, `audio_timescale`, `video_pto`, `audio_pto`, `video_codec`, `audio_codec`, `video_rep`, `width`, `height`, `bandwidth`). |
| **`<data_root>/sys_mem/keys/<id>.keys.json`** | Direktorijum `0700`, fajl `0600`. Polja: `recording_id`, `owner`, `algorithm: "XOR-128"`, `entries[]` sa `segment_start`, `segment_end` (inkluzivno, indeksirano od `0` za ceo snimak), `channel_id`, `key_id` (`>0` HE, `0` `SIGNAL LOST`, `<0` lokalni), `key_hex` (`32` mala hex znaka). |
| **`<data_root>/state/settings.json`** | Deljena podešavanja uređaja (`A-25`): `last_channel`, `volume` (`0`–`100`), `muted` (`bool`), `video` (`brightness`, `contrast`, `font_size`, `quality`), `audio` (`profile`: `"stereo"`\|`"mono"`), `default_location` (`"recordings"`). |
| **`<data_root>/state/schedule.json`** | Niz objekata `ScheduleItem`: `schedule_id`, `owner`, `channel_id`, `channel_name`, `name`, `location`, `start` (Unix epoch), `end` (Unix epoch), `state`, `reminded`, `end_reminded`, `missed_notified`. |

#### 4.4.1 Konkretni primeri poruka i zapisa

* **Lista kanala (`headend/channels.json` i odgovor `GET /api/v1/services`):**

```json
{
  "channels": [
    { "channel_id": "ch1", "number": 1, "name": "Kaltura 1", "manifest": "/live/ch1/manifest.mpd", "encrypted": true },
    { "channel_id": "ch4", "number": 4, "name": "Vodobox", "manifest": "/live/ch4/manifest.mpd", "encrypted": false }
  ]
}
```

* **Multi-Period metapodaci (`recording.json` sa promenom ABR kvaliteta i `SIGNAL LOST` periodom):**

```json
{
  "recording_id": "rec-1764756900000",
  "name": "2026:12:03_10:15_Kaltura_1",
  "owner": "user_a",
  "channel": "Kaltura 1",
  "program": "Dokumentarni film",
  "start": "2026-12-03T10:15:00+01:00",
  "status": "done",
  "segment_seconds": 2,
  "duration_s": 22,
  "periods": [
    {
      "dir": "p000", "kind": "channel", "channel_id": "ch1",
      "start_index": 0, "first_local": 0, "count": 5,
      "video_timescale": 12800, "audio_timescale": 48000,
      "video_pto": 4864000, "audio_pto": 18240000,
      "video_codec": "avc1.4d4028", "audio_codec": "mp4a.40.2",
      "video_rep": "v1080", "width": 1920, "height": 1080, "bandwidth": 6606000
    },
    {
      "dir": "p001", "kind": "channel", "channel_id": "ch1",
      "start_index": 5, "first_local": 0, "count": 4,
      "video_timescale": 12800, "audio_timescale": 48000,
      "video_pto": 4992000, "audio_pto": 18720000,
      "video_codec": "avc1.4d4028", "audio_codec": "mp4a.40.2",
      "video_rep": "v360", "width": 640, "height": 360, "bandwidth": 891000
    },
    {
      "dir": "p002", "kind": "signal_lost", "channel_id": "ch1",
      "start_index": 9, "first_local": 0, "count": 2,
      "video_timescale": 12800, "audio_timescale": 48000,
      "video_pto": 0, "audio_pto": 0,
      "video_codec": "avc1.4d4028", "audio_codec": "mp4a.40.2",
      "video_rep": "", "width": 1920, "height": 1080, "bandwidth": 4500000
    }
  ]
}
```

* **Generisani statički Multi-Period MPD (`GET :8091/media/playback/{id}/manifest.mpd`):**

```xml
<?xml version="1.0" encoding="utf-8"?>
<MPD xmlns="urn:mpeg:dash:schema:mpd:2011" profiles="urn:mpeg:dash:profile:isoff-live:2011"
     type="static" minBufferTime="PT2S" mediaPresentationDuration="PT22S">
  <Period id="p000" start="PT0S" duration="PT10S">
    <AdaptationSet contentType="video" mimeType="video/mp4" segmentAlignment="true" startWithSAP="1">
      <SegmentTemplate timescale="12800" duration="25600" startNumber="0" presentationTimeOffset="4864000"
                       initialization="p000/init-video.mp4" media="p000/video/$Number%06d$.m4s"/>
      <Representation id="video" codecs="avc1.4d4028" width="1920" height="1080" frameRate="25" bandwidth="6606000"/>
    </AdaptationSet>
    <AdaptationSet contentType="audio" mimeType="audio/mp4" segmentAlignment="true" startWithSAP="1">
      <SegmentTemplate timescale="48000" duration="96000" startNumber="0" presentationTimeOffset="18240000"
                       initialization="p000/init-audio.mp4" media="p000/audio/$Number%06d$.m4s"/>
      <Representation id="audio" codecs="mp4a.40.2" audioSamplingRate="48000" bandwidth="128000">
        <AudioChannelConfiguration schemeIdUri="urn:mpeg:dash:23003:3:audio_channel_configuration:2011" value="2"/>
      </Representation>
    </AdaptationSet>
  </Period>
  <!-- sledeći Period elementi p001, p002 generišu se istim šablonom -->
</MPD>
```

* **Tabela ključeva (`sys_mem/keys/rec-1764756900000.keys.json`):**

```json
{
  "recording_id": "rec-1764756900000",
  "owner": "user_a",
  "algorithm": "XOR-128",
  "entries": [
    { "segment_start": 0, "segment_end": 7,  "channel_id": "ch1", "key_id": 17, "key_hex": "00112233445566778899aabbccddeeff" },
    { "segment_start": 8, "segment_end": 8,  "channel_id": "ch1", "key_id": 18, "key_hex": "ffeeddccbbaa99887766554433221100" },
    { "segment_start": 9, "segment_end": 10, "channel_id": "ch1", "key_id": 0,  "key_hex": "00000000000000000000000000000000" }
  ]
}
```

### 4.5 Katalog kodova grešaka

Svi REST pozivi vraćaju uniformnu grešku `{"error":{"code":"<KOD>","message":"<PORUKA>"}}` uz odgovarajući HTTP status kod:

| HTTP status | Kod greške (`code`) | Modul koji generiše | Uzrok i značenje |
| :---: | :--- | :--- | :--- |
| `400` | `EMPTY_FIELDS` | `Receiver::login` | Prazno korisničko ime ili lozinka; UI takođe blokira prazan `Submit` (`0` zahteva) |
| `400` | `EXTERNAL_PATH` | `StoragePal` / `PvrControl` / `Setup` / `Reminder` | Putanja apsolutna (`/media/usb`), sadrži `..` ili symlink izlazi van `data_root` |
| `400` | `INVALID_NAME` | `PvrControl::save` | Prazan naziv snimka ili naziv sadrži znak `/` |
| `400` | `INVALID_CUT` | `Receiver::cutAsync` / `PvrControl::cut` | `seconds <= 0`, `seconds >= total * 2` ili `side` nije `start`/`end` |
| `400` | `SCHEDULE_INVALID` | `Reminder::add` / `extend` / `Receiver` | Nepoznat kanal, loš format vremena, početak u prošlosti, kraj `<=` početak/stari kraj, `< 500 MB`, ili preklapanje termina |
| `400` | `INVALID_BANDWIDTH` | `HeadEnd` (`/admin/bandwidth`) | Parametar `kbps` nije ceo broj ili je negativan |
| `401` | `NOT_LOGGED_IN` | `Receiver::requireLogin` | Prijemnik nema aktivnog korisnika (npr. po odjavi ili prvom pokretanju) |
| `401` | `INVALID_CREDENTIALS` | `Receiver::login` / `HeadEnd` | Pogrešno korisničko ime ili lozinka |
| `401` | `INVALID_TOKEN` | `HeadEnd` (`:8080`) | Token iz `Authorization: Bearer` nije pronađen u `users.json` |
| `403` | `ERR_KEY_MISSING` *(SSE `KEY_ERROR`)* | `SystemCryptoPal` → `PvrControl` → `:8091` | `.keys.json` fajl nedostaje, nečitljiv je ili nema unos za traženi segment |
| `403` | `ERR_KEY_INVALID` *(SSE `KEY_ERROR`)* | `SystemCryptoPal` → `PvrControl` → `:8091` | Dekriptovani segment snimka ne sadrži validne ISO BMFF kutije (`moof` + `mdat`) |
| `404` | `UNKNOWN_CHANNEL` | `Receiver` / `HeadEnd` | Prosleđeni `channel_id` ne postoji u aktivnoj listi servisa |
| `404` | `UNKNOWN_REPRESENTATION` | `HeadEnd` (`/live/*`) | Zahtevani ABR kvalitet (`track`) ne postoji na tom kanalu |
| `404` | `SEGMENT_NOT_AVAILABLE` | `HeadEnd` (`/live/*`) | Segment van 30-segmentnog prozora `[edge - 30, edge]` |
| `404` | `NOT_FOUND` | `PvrControl` / `Reminder` / `HeadEnd` | Nepostojeći snimak (ili tuđi `owner`), nepostojeći termin zakazivanja ili nepoznata ruta |
| `409` | `ALREADY_RECORDING` | `PvrControl::start` | Pokušaj novog snimanja dok je `RecState != Idle` |
| `409` | `NO_SIGNAL` | `Receiver::startRecording` | Pokušaj ručnog pokretanja snimanja dok je aktivan `NoSignal` |
| `409` | `NOT_RECORDING` | `PvrControl::pause`/`stop` / `Reminder::extend` | Komanda traži aktivno snimanje ili je zakazano snimanje već završeno |
| `409` | `NOT_PAUSED` | `PvrControl::resume` | Nastavljanje traženo dok snimanje nije u stanju `Paused` |
| `409` | `RECORDING_ACTIVE` | `PvrControl` (`openPlayback`, `copy`, `cut`, `remove`) | Pokušaj manipulacije ili puštanja snimka čiji je status još `recording` |
| `409` | `NAME_EXISTS` | `PvrControl::save` / `copy` | Ciljni direktorijum već postoji na zadatoj internoj lokaciji |
| `409` | `NOT_ENCRYPTED` | `HeadEnd` (`/api/v1/channels/{id}/key`) | Tražen ključ za nekriptovani kanal (`CH4`) |
| `500` | `STORAGE_ERROR` / `RELOAD_FAILED` | `PvrControl` / `HeadEnd` | Greška fajl sistema pri kreiranju/premeštanju/kopiranju ili greška učitavanja `channels.json` |
| `503` | `NO_SIGNAL` / `OUTAGE` | `Receiver` / `HeadEnd` | Mrežni otkaz ili aktiviran `POST /admin/outage` |
| `507` | `LOW_SPACE` | `PvrControl::start` / `copy` | Slobodan prostor manji od `storage.min_free_mb` (`500 MB`) ili manji od `veličina_kopije + 500 MB` |

### 4.6 Konfiguracioni parametri (`config/receiver.json` i `headend/headend_config.json`)

| Fajl | Ključ | Podrazumevana vrednost | Značenje i mesto korišćenja |
| :--- | :--- | :--- | :--- |
| `config/receiver.json` | `headend_url` | `"http://127.0.0.1:8080"` | Osnovni URL ka OTT MW + DASH head-end-u (`OttClient`, `LiveReceiver`) |
| `config/receiver.json` | `listen.bind` / `api_port` / `media_port` | `"127.0.0.1"` / `8090` / `8091` | Interfejs i TCP portovi za `WebControlApi` i `LocalMediaStream` |
| `config/receiver.json` | `paths.data_root` | `"~/.local/share/o03-receiver"` | Koren lokalnog skladišta (proširuje `~` preko `$HOME`) |
| `config/receiver.json` | `paths.recordings` | `"recordings"` | Podrazumevana interna lokacija snimaka unutar `data_root` |
| `config/receiver.json` | `paths.sys_mem_keys` | `"sys_mem/keys"` | Izolovani direktorijum za `.keys.json` (`0700`/`0600`) |
| `config/receiver.json` | `paths.session_token` | `"state/session.token"` | Putanja sačuvanog Bearer tokena (`0600`) |
| `config/receiver.json` | `paths.settings` | `"state/settings.json"` | Deljena podešavanja uređaja (kanal, zvuk, video/ABR, lokacija) |
| `config/receiver.json` | `paths.channel_cache` | `"state/channels_cache.json"` | Lokalni keš liste kanala (`30 min` TTL) |
| `config/receiver.json` | `paths.schedule` | `"state/schedule.json"` | Baza zakazanih snimanja (`Reminder`) |
| `config/receiver.json` | `paths.logs` | `"logs"` | Direktorijum u koji `log::init` otvara `mw.log` |
| `config/receiver.json` | `timing_ms.http_timeout` | `5000` | `CURLOPT_TIMEOUT_MS` za REST i osnovno preuzimanje (`NFR-05`) |
| `config/receiver.json` | `timing_ms.signal_lost_after` | `5000` | Prag za `SIGNAL_LOST {reason: "network"}` (`NFR-16`) |
| `config/receiver.json` | `timing_ms.signal_retry` | `500` | Period ponovnog pokušaja u stanju `NoSignalNetwork` |
| `config/receiver.json` | `timing_ms.wrong_key_retry` | `2000` | Period `GET CHANNEL KEY` upita u stanju `NoSignalWrongKey` |
| `config/receiver.json` | `timing_ms.zap_debounce` / `numeric_input` / `info_banner` / `seek_repeat` | `500` / `2000` / `5000` / `250` | Referentne UI vremenske konstante dokumentovane uz kod (`web/js/` definiše iste milisekunde u modulima ekrana) |
| `config/receiver.json` | `cache_min.epg_refresh` / `channel_list_ttl` | `30` / `30` | Interval osvežavanja EPG-a (`EpgControl`) i validnosti offline keša kanala (`Setup`) |
| `config/receiver.json` | `storage.min_free_mb` / `warn_free_minutes` | `500` / `60` | Tvrda rezerva slobodnog diska u `MB` i prag ranog `REC_SPACE_LOW` upozorenja u minutima (`NFR-13`) |
| `config/receiver.json` | `debug_log` *(opcioni)* | `false` | Ako je `true`, uključuje `DEBUG` nivo u `log::write()` |
| `headend/headend_config.json` | `bind` / `port` | `"127.0.0.1"` / `8080` | Adresa simuliranog head-end HTTP servera |
| `headend/headend_config.json` | `media_dir` / `channels_file` | `"media"` / `"channels.json"` | Relativne putanje u odnosu na `headend/` |
| `headend/headend_config.json` | `segment_seconds` | `2` | Trajanje fMP4/CMAF segmenta i GOP-a (u s; mora ostati `2`) |
| `headend/headend_config.json` | `server_secret` | `"o03-grupa7-simulirani-head-end-tajna"` | Fiksni HMAC-SHA256 ključ za determinističke tokene (`Q-12`) |
| `headend/headend_config.json` | `rotation_segments` / `client_delay_segments` / `window_segments` | `8` (`16 s`) / `3` (`6 s`) / `30` (`60 s`) | Rotacija ključeva, početno kašnjenje Live-a i klizni prozor dostupnih segmenata |
| `headend/headend_config.json` | `abr_ladder` | `v1080` (`4500k`), `v720` (`2500k`), `v540` (`1400k`), `v360` (`600k`) | Ciljna 16:9 ABR lestvica za `prepare_media.py` i `yt_dl.py` |
| `headend/headend_config.json` | `bandwidth_kbps` | `0` | Početno ograničenje linka (`0` = neograničeno); menja se u hodu preko `/admin/bandwidth` |

### 4.7 Mapa tastature i vremenski pragovi OSD-a

| Kontekst / Ekran | Taster (USB HID) | Normalizovano u `Router` | Akcija u UI sloju |
| :--- | :--- | :--- | :--- |
| Globalno (svi ekrani osim tekstualnog unosa / Playback-a) | `Escape` | `'esc'` | Zatvara tačno gornji sloj steka (`Router::pop()`); na `SaveDialog` čuva pod podrazumevanim nazivom; na osnovnom ekranu ne radi ništa |
| `LoginScreen` | `Tab`, `↑`/`↓`, `Enter` | `'tab'`, `'up'`, `'down'`, `'enter'` | Prelaz između polja korisničkog imena i maskirane lozinke i prijava (`submit()`) |
| `LiveScreen` | `↑` / `↓` | `'up'` / `'down'` | Ciklično listanje kanala + trenutni gornji OSD + `500 ms` debounce zap |
| `LiveScreen` | `0`–`9` (i Numpad) | `'digit:0'`..`'digit:9'` | Unos do `3` cifre broja kanala (`2000 ms` timeout ili `Enter` za momentalni zap) |
| `LiveScreen` | `L` / `I` / `G` | `'l'` / `'i'` / `'g'` | Otvara/zatvara centriranu listu kanala (`L`), trajni Info Banner (`I`) ili EPG mrežu (`G`) |
| `LiveScreen` | `R` / `Space` | `'r'` / `'space'` | Pokreće/zaustavlja snimanje (`R` otvara `SaveDialog` pri zaustavljanju); `Space` pauzira/nastavlja aktivno snimanje |
| `LiveScreen`, `Settings` *(i `Playback`)* | Numpad `+` / `-`, `M` | `'vol+'` / `'vol-'`, `'m'` | Jačina zvuka $\pm 5\%$ (automatski isključuje Mute, `Q-82`), odnosno toggle Mute režima |
| `LiveScreen` → `P` / `S` | `P` / `S` | `'p'` / `'s'` | Otvara listu snimaka korisnika (`RecordingsScreen`) odnosno meni podešavanja (`SettingsScreen`) |
| `ChannelListScreen` / `EpgScreen` | `↑`/`↓`, `←`/`→`, `Enter` | `'up'`..`'enter'` | Ciklično kretanje i potvrda kanala; u EPG-u `←`/`→` pomera 15-min blokove u okviru 24 h prozora |
| `PlaybackScreen` | `Space`, `←`/`→`, `Esc` | `'space'`, `'left'`, `'right'`, `'esc'` | Pauza/nastavak, skok tačno $\pm 5\text{ s}$ (držanje na `250 ms`), izlaz na listu snimaka; ostali navigacioni tasteri ignorisani (`Q-89`) |
| `FormDialog` / `SaveDialog` / `ExtendDialog` | `Tab`, `↑`/`↓`, `←`/`→`, `Enter` | `'tab'`..`'enter'` | Navigacija između `<input>` polja i dugmadi (`Sačuvaj`/`Odustani` ili `+15/+30/+60`); slova/cifre idu direktno u `<input>` |

| Vremenski parametar OSD-a / Tajmera | Vrednost | Izvor u kodu | Ponašanje |
| :--- | :---: | :--- | :--- |
| Zap debounce (`ZAP_DEBOUNCE_MS`) | `500 ms` | `web/js/screens/live.js` | Učitavanje kanala tek nakon tišine od poslednjeg `↑`/`↓` |
| Numerički unos (`NUMERIC_TIMEOUT_MS`) | `2000 ms` | `web/js/screens/live.js` | Potvrda broja kanala ako korisnik ne pritisne `Enter` |
| Auto Info Banner / gornji kanal OSD (`BANNER_MS`) | `5000 ms` | `web/js/screens/live.js` | Samostalno skrivanje posle zap-a (`I` otvara bez auto-hide) |
| Volume traka OSD (`VOLUME_OSD_MS`) | `2000 ms` | `web/js/screens/live.js` | Auto-hide klizača jačine zvuka |
| Kratke toast poruke (`toast()`) | `2000 ms` *(greške `4000`/`5000`/`6000`)* | `web/js/ui.js`, `main.js` | Status operacija (`2 s`), greške (`4–5 s`), `REC_SPACE_LOW` i propušteni termini (`6 s`) |
| ABR obaveštenje (`#notice`) | `3000 ms` | `web/js/ui.js`, `main.js` | Neprodužavajuća poruka pada kvaliteta usled mreže (`Loša internet konekcija...`) |
| Playback OSD auto-hide (`osdTimer`) | `4000 ms` | `web/js/screens/playback.js` | Skriva se ako video nije pauziran i nema `KEY_ERROR` greške |
| Premotavanje pri držanju (`SEEK_REPEAT_MS`) | `250 ms` | `web/js/screens/playback.js` | Ograničava brzinu uzastopnih skokova od $\pm 5\text{ s}$ radi pregleda kadrova |
| Podsetnici zakazivanja (`Reminder`) | `60 s` | `middleware/src/mw/reminder.cpp` | `SCHEDULE_REMINDER` pre početka i `SCHEDULE_END_REMINDER` pre kraja aktivnog snimanja |


---

## 5. Build, konfiguracija i pokretanje

### 5.1 Priprema okruženja (`install_deps.sh` i `check_env.sh`)

Skripta [`scripts/install_deps.sh`](../scripts/install_deps.sh) namenjena je sistemima **Ubuntu** / **Debian** i putem `apt-get` instalira ceo skup potrebnih sistemskih alata i razvojnih biblioteka:
* `build-essential`, `cmake`, `pkg-config`, `git`, `curl`, `ca-certificates`, `iproute2`;
* `ffmpeg`, `fonts-dejavu-core` (potreban `drawtext` filteru za `SIGNAL LOST`);
* C++17 zavisnosti: `libcpp-httplib-dev`, `libcurl4-openssl-dev`, `nlohmann-json3-dev`, `libgtest-dev`, `libssl-dev`, `zlib1g-dev`, `libbrotli-dev`;
* `python3`, `python3-pip`, `python3-venv`, `nodejs`, `npm`.

Pored sistemskih paketa, pripremaju se lokalni `Python` i `Node.js` resursi:

```bash
./scripts/install_deps.sh
python3 -m venv .venv && ./.venv/bin/pip install -r requirements.txt
npm ci --prefix tests/e2e
./scripts/check_env.sh
```

Skripta [`scripts/check_env.sh`](../scripts/check_env.sh) verifikuje prisustvo kompajlera `g++`, `cmake`/`ctest`, `pkg-config`, `FFmpeg` podrške (`libx264`, `aac`, `drawtext`, `dash`, `hls`, `https`), svih dev paketa, `yt-dlp` binarnog fajla u `.venv/bin/yt-dlp`, lokalnog `web/vendor/shaka-player.compiled.js` (`5.3.6`) i pregledača (`google-chrome` / `chromium`), vraćajući izlazni kod `0` kad je okruženje spremno.

### 5.2 Priprema medija i dodavanje kanala (`prepare_media.py`, `make_signal_lost.sh`, `yt_dl.py`)

Pre prvog pokretanja (ili automatski iz `run_demo.sh` ako nedostaju `headend/media/ch1/info.json` ili `assets/signal_lost/video.m4s`), pripremaju se lokalni ABR MPEG-DASH kanali `CH1`–`CH4` i 2-sekundni `SIGNAL LOST` slate:

```bash
python3 scripts/prepare_media.py --force
./scripts/make_signal_lost.sh
```

Za dinamičko dodavanje kanala tokom rada bez zaustavljanja prijemnika koristi se [`scripts/yt_dl.py`](../scripts/yt_dl.py) (npr. `.venv/bin/python scripts/yt_dl.py <URL> --name "Naziv"`), koji transkodira izvor u zajedničku ABR lestvicu (`v1080`–`v360`, `25 fps`, H.264 Main `yuv420p`, GOP `2 s`, AAC-LC `48 kHz` stereo), upisuje kanal u `headend/channels.json` i osvežava i head-end (`:8080`) i prijemnik (`:8090`):

| Opcija skripte `yt_dl.py` | Značenje i podrazumevano ponašanje |
| :--- | :--- |
| `<positional_url>` / `--url <URL>` | Izvorni YouTube ili direktni HTTP/lokalni MP4 URL |
| `--name <tekst>` | Ime kanala u listi servisa (podrazumevano iz naslova preuzetog videa) |
| `--channel-id <id>` | Eksplicitni ID kanala (`[A-Za-z0-9_-]`, npr. `ch5`); inače automatski `ch<N>` |
| `--number <int>` | Broj kanala za unos na daljinskom upravljaču ($\ge 1$) |
| `--max-duration <sec>` | Skraćuje ulazni video na zadato trajanje u sekundama (opciono) |
| `--output-dir <dir>` / `--channels-file <path>` | Prilagođena izlazna putanja medija odnosno `channels.json` fajla |
| `--headend-url <url>` | URL pokrenutog head-end-a (podrazumevano iz `headend_config.json`) |
| `--no-encrypted` | Označava novi kanal kao nekriptovan (`encrypted: false`) |
| `--no-reload` | Upisuje fajlove i `channels.json`, bez poziva `/admin/reload` i `/api/channels/refresh` |
| `--skip-register` | Priprema medije u direktorijumu bez upisa u `channels.json` |
| `--force` | Dozvoljava zamenu postojećeg kanala pod istim `--channel-id` |
| `--json` / `--quiet` (`-q`) | Potiskuje stderr dnevnike i na stdout ispisuje čist JSON rezultat (`--json`) |

### 5.3 Prevođenje C++ middleware-a i jedinični testovi

Definicija projekta u [`middleware/CMakeLists.txt`](../middleware/CMakeLists.txt) gradi statičku biblioteku `o03_core`, izvršni servis `o03_receiver` i GoogleTest izvršni binarni fajl `o03_tests`:

```bash
cmake -S middleware -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

*Napomena:* Kompajler zahteva C++17 (`-std=c++17`) sa zastavicama `-Wall -Wextra`. Paket `libcpp-httplib-dev` pronalazi se preko `pkg_check_modules(HTTPLIB REQUIRED IMPORTED_TARGET cpp-httplib)`, pa je `pkg-config` obavezan za konfiguraciju.

### 5.4 Konfiguracija, korisnici i raspored direktorijuma

Head-end podrazumevano sadrži dva naloga (`user_a / pass_a` i `user_b / pass_b` u `headend/users.json`). Novi korisnik dodaje se alatom [`headend/add_user.py`](../headend/add_user.py) koji računa deterministički HMAC-SHA256 token koristeći `server_secret` iz `headend/headend_config.json`:

```bash
python3 headend/add_user.py user_c pass_c
```

Raspored fajlova u repozitorijumu naspram izvršnog direktorijuma podataka prijemnika (`~/.local/share/o03-receiver`):

```text
SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/
├── assets/signal_lost/         # init-video.mp4, init-audio.mp4, video.m4s, audio.m4s
├── config/receiver.json        # Jedini konfiguracioni fajl prijemnika O03
├── headend/                    # headend.py, headend_config.json, channels.json, users.json, add_user.py
├── middleware/                 # CMakeLists.txt, src/{main.cpp, api/, mw/, pal/, util/}, tests/
├── scripts/                    # install_deps.sh, check_env.sh, prepare_media.py, make_signal_lost.sh,
│                               # yt_dl.py, media_utils.py, run_demo.sh, stop_demo.sh, demo_keys.sh
├── specification/              # Specifikacija zahteva, tehnička dokumentacija i diagrams/
├── tests/                      # integration/ (pytest/python3), e2e/ (ui_smoke.mjs), evidence/e2e/
└── web/                        # index.html, css/app.css, js/{main,model,player,router,ui,screens/*}, vendor/

~/.local/share/o03-receiver/    # Izvan Git repozitorijuma (paths.data_root)
├── logs/                       # headend.log, middleware.log (stdout), mw.log (rotacija/dnevnik modula)
├── recordings/                 # Interni snimci: <naziv>/recording.json + pNNN/{init-*.mp4,video/,audio/}
├── run/                        # headend.pid, middleware.pid, chrome.pid, chrome-profile/
├── state/                      # session.token (0600), settings.json, channels_cache.json, schedule.json
└── sys_mem/keys/               # Izolovana sistemska memorija (0700): <recording_id>.keys.json (0600)
```

### 5.5 Pokretanje sistema, ručni rad, zaustavljanje i reset stanja

Za normalnu demonstraciju i rad koristi se skripta [`scripts/run_demo.sh`](../scripts/run_demo.sh):

```bash
./scripts/run_demo.sh               # head-end (:8080) -> o03_receiver (:8090/:8091) -> Chrome --kiosk
./scripts/run_demo.sh --window      # Chrome u prozoru 1920x1080 umesto kiosk režima
./scripts/run_demo.sh --no-browser  # Pokreće samo pozadinske servise (za automatizovane testove)
./scripts/stop_demo.sh              # Gasi Chrome demo profil, middleware i head-end (opcija: --quiet)
```

Po potrebi se sva tri procesa mogu pokrenuti i ručno u odvojenim terminalima:

```bash
# 1. Head-end (:8080)
python3 -I headend/headend.py
# 2. Middleware (:8090 C&C REST/SSE + Web UI, :8091 lokalni dešifrovani DASH)
./build/o03_receiver config/receiver.json
# 3. Chrome u izolovanom profilu
google-chrome --user-data-dir="$HOME/.local/share/o03-receiver/run/chrome-profile" \
  --no-first-run --autoplay-policy=no-user-gesture-required \
  --app=http://127.0.0.1:8090/ --kiosk
```

Za povratak na „čisto” stanje pred demonstraciju (`TC-01` prva prijava):

```bash
./scripts/stop_demo.sh
rm -rf ~/.local/share/o03-receiver/{recordings,sys_mem,state}
```

### 5.6 Simulacija otkaza i administratorske komande za demonstraciju

Tokom rada i odbrane, sledeće lokalne komande deterministički simuliraju mrežne i kriptografske kvarove bez menjanja sistemske mreže (`iptables`):

```bash
# Prekid mreže (svi /api/v1/* i /live/* zahtevi -> HTTP 503) i povratak
curl -s -X POST http://127.0.0.1:8080/admin/outage -d '{"enabled": true}'
curl -s -X POST http://127.0.0.1:8080/admin/outage -d '{"enabled": false}'

# Slanje pogrešnog ključa za CH1 -> detekcija moof/mdat greške i "No Signal"
curl -s -X POST http://127.0.0.1:8080/admin/corrupt-key -d '{"enabled": true, "channel_id": "ch1"}'
curl -s -X POST http://127.0.0.1:8080/admin/corrupt-key -d '{"enabled": false, "channel_id": "ch1"}'

# Ograničenje propusnosti linka head-end -> prijemnik na 1500 kb/s i povratak na neograničeno
curl -s -X POST http://127.0.0.1:8080/admin/bandwidth -d '{"kbps": 1500}'
curl -s -X POST http://127.0.0.1:8080/admin/bandwidth -d '{"kbps": 0}'

# Trenutni status head-end-a i ručni reload channels.json (ili kill -HUP <headend_pid>)
curl -s http://127.0.0.1:8080/admin/status
curl -s -X POST http://127.0.0.1:8080/admin/reload

# Manipulacija tabelom ključeva snimljenog zapisa (TC-31)
./scripts/demo_keys.sh missing <recording_id>
./scripts/demo_keys.sh corrupt <recording_id>
./scripts/demo_keys.sh restore <recording_id>
```

### 5.7 Scenario za 5-minutnu demonstraciju uživo

Provereni redosled prikaza za odbranu projekta na HDMI izlazu (`test_specification.md` Sek. 4):

1. **Prijava i Live TV (`0:00`–`0:45`):** Prva prijava (`user_a / pass_a`, `TC-01`), pokretanje zaštićenog `CH1` (`TC-03`), brzo listanje `↑`/`↓` sa `500 ms` debounce-om (`TC-09`), centrirana lista `L` (`TC-11`), Info Banner `I` sa oznakom ABR kvaliteta (`TC-13`), EPG `G` (`TC-17`) i utišavanje `M` / Numpad `+` (`TC-16`).
2. **Rotacija ključa i adaptivni kvalitet (`0:45`–`1:30`):** Kratak prekid mreže dok server rotira ključ pa tihi oporavak (`TC-04`, `TC-06`), `POST /admin/corrupt-key` za `No Signal` pri pogrešnom ključu (`TC-49`), te demo ABR spuštanja i oporavka preko `POST /admin/bandwidth` (`TC-52`).
3. **Zaštićeno snimanje, pauza i promena kanala (`1:30`–`2:30`):** Pokretanje snimanja tasterom `R` (`TC-20`), pauza/nastavak na `SPACE` (`TC-25`), prelazak na drugi kanal tokom snimanja (`TC-23`), zaustavljanje i čuvanje preko `SaveDialog`-a (`TC-26`) uz nezavisnu `ffprobe` potvrdu da je fajl na disku šifrovan (`NFR-06`).
4. **Offline reprodukcija, premotavanje i blokada ključa (`2:30`–`3:45`):** Aktivacija `outage` prekida (`TC-02`), ulaz u `P` (`TC-28`), `Play` + premotavanje $\pm 5\text{ s}$ (`TC-30`, `TC-33`), zatim demonstracija blokade za nedostajući i pokvaren `.keys.json` preko `scripts/demo_keys.sh` (`TC-31`).
5. **Bezbednost, korisnička izolacija i podešavanja (`3:45`–`5:00`):** Odbijanje kopiranja na `/media/usb` (`TC-27`, `TC-36`), skraćivanje `Cut` (`TC-38`), `Settings → Video → Kvalitet slike` (`TC-40`), odjava `Settings → Log Out` sa očuvanim tabelama ključeva (`TC-35`) i prijava `user_b` radi potvrde izolacije snimaka (`TC-28`).

### 5.8 Dnevnik rada (`mw.log`) i tehničke napomene o okruženju

Middleware zapisuje jednolinijske log zapise u `~/.local/share/o03-receiver/logs/mw.log` (kao i u `logs/middleware.log` pri pokretanju preko `run_demo.sh`) u formatu:

```text
2026-12-02T11:17:00.014 INFO  RECEIVER zakazano snimanje počelo: Kaltura 3 → 200
2026-12-02T11:17:00.128 INFO  PVR   2026:12:02_11:17_Kaltura_3: novi period p000 (channel, ch3)
2026-12-02T11:17:16.405 WARN  PVR   malo prostora: još oko 10 min snimanja (830 MB)
```

Prilikom primene ovog uputstva treba uvažiti dve ključne implementacione pretpostavke iz [`assumptions.md`](./assumptions.md):
* **`A-01` (Ciljna vs. razvojna distribucija):** Razvoj i celokupna verifikacija izvršeni su na **Ubuntu 26.04** (`GCC 15`); kod koristi isključivo standardni C++17 i Ubuntu pakete (`libcpp-httplib-dev`, `libcurl4-openssl-dev`, `nlohmann-json3-dev`, `libgtest-dev`, `libssl-dev`), ali na **Ubuntu 24.04.5 LTS** (`GCC 13`) ciljno prevođenje i VA-API akceleracija ostaju otvoreni za konačnu potvrdu na računaru za odbranu (`Q-94`: `[DOPUNITI: tačan model računara za odbranu (CPU/GPU) i potvrda VA-API hardverskog H.264 dekodiranja (Q-94)]`).
* **`A-32` / `Q-90` (Model kriptografske simulacije):** Direktorijum `sys_mem/keys/` (`0700`/`0600`) i algoritam `XOR-128` predstavljaju softversku simulaciju izolovane sistemske memorije i sadržajne zaštite preko PAL granice (`SystemCryptoPal`), bez hardverskog bezbednosnog modula (TPM/TrustZone) niti komercijalnog DRM-a. Za prenos u proizvodno okruženje potrebno je zameniti isključivo `SystemCryptoPal` i head-end REST/token adapter (`OttClient`, `A-19`).

---

## 6. Testiranje, verifikacija, dokazi i Matrica sledljivosti

### 6.1 Strategija testiranja, rezultati i evidencija medija

Verifikacija sistema organizovana je u četiri nivoa u skladu sa V-modelom ([`test_specification.md`](./test_specification.md)):

1. **Jedinični testovi (`CTest` / GoogleTest, `middleware/tests/`):** Proveravaju izolovane algoritme i granične uslove klasa `mp4`, `SystemCryptoPal`, `StoragePal`, `PvrControl` (imenovanje/JSON) i `AbrController`. Ukupno **26** jediničnih testova prolazi za **0,10 s** (`0` palih):

| Izvorni test fajl | Broj testova | Pokriveni test slučajevi (`GoogleTest` nazivi) | Verifikovani zahtevi / moduli |
| :--- | :---: | :--- | :--- |
| [`test_mp4.cpp`](../middleware/tests/test_mp4.cpp) | 4 | `Mp4.RecognizesMediaSegment`, `Mp4.RejectsRandomBytes`, `Mp4.ReadsAndWritesTfdt`, `Mp4.StripsSidx` | ISO BMFF kutije, `tfdt` pomak, validacija potpisa (`moof`+`mdat`), `sidx` skidanje |
| [`test_crypto.cpp`](../middleware/tests/test_crypto.cpp) | 4 | `ChannelKeyTest.HexRoundTrip`, `CryptoTest.XorRoundTripAndWrongKeyDetection`, `CryptoTest.KeyTableExtendsAndSplitsEntries`, `CryptoTest.RecordingDecryptStatuses` | `XOR-128` povratnost, `.keys.json` spajanje opsega, `ERR_KEY_MISSING` i `ERR_KEY_INVALID` |
| [`test_storage.cpp`](../middleware/tests/test_storage.cpp) | 4 | `StorageTest.RelativePathInsideDataRootIsInternal`, `StorageTest.ExternalPathsAreRejected`, `StorageTest.SymlinkToOutsideIsRejected`, `StorageTest.FreeSpaceIsPositive` | `weakly_canonical` Storage Guard (`/media/usb`, `/run/media`, `../../etc`, `""`, `/tmp` symlink) i `statvfs` |
| [`test_pvr_naming.cpp`](../middleware/tests/test_pvr_naming.cpp) | 3 | `PvrNaming.DefaultNameFormat`, `PvrNaming.SanitizeRemovesSpecialCharacters`, `PvrMeta.JsonRoundTrip` | `YYYY:MM:DD_HH:MM_<Kanal>`, sanitizacija naziva, `RecordingMeta` seriјalizacija |
| [`test_abr.cpp`](../middleware/tests/test_abr.cpp) | 11 | `Abr.StartsAtTopWithoutEstimate`, `StartUsesKnownEstimate`, `DropsImmediatelyWhenNetworkGetsWorse`, `SlowSegmentForcesOneStepDown`, `RecoversCautiouslyOneStepAtATime`, `ManualChoiceIsUpperLimit`, `BackToAutoRaisesQualityAtOnce`, `SingleQualityChannelNeverChanges`, `ManualChangeIsReportedEvenAtSameLevel`, `FirstTimeoutWithoutAnyBytesStepsDown`, `QualityLabel` | `AbrController`: start, EWMA + `0,85` faktor, trenutni pad, spori segment `> 1,6 s`, `2,5 s` timeout, oporavak na `3` segmenta, `capHeight_` |

2. **Integracioni i API tokovi (`tests/integration/` — Python 3):** Proveravaju saradnju head-end-a (`:8080`), middleware-a (`:8090` / `:8091`) i alata `yt_dl.py`:
   * [`test_yt_dl.py`](../tests/integration/test_yt_dl.py) — **8 / 8 PASS:** provera izlaznog koda `2` pri nedostajućem URL-u, nevažećem `--channel-id` i nedostajućem `ffmpeg`-u; brisanje privremenih fajlova i očuvanje `channels.json` pri grešci preuzimanja; transkodiranje lokalnog `MP4` u `1920×1080 h264 yuv420p` + `aac 48kHz stereo` i `v1080`–`v360` lestvicu sa opadajućim protokom; bezbedan `/admin/reload` bez prekida ključeva postojećeg `CH1`.
   * [`test_api_flow.py`](../tests/integration/test_api_flow.py) — **21 / 21 PASS:** prijava `user_b`, snimanje nekriptovanog `CH4` sa pauzom (negativni lokalni ključevi `[-2, -1]` i šifrovan sadržaj na disku `!= b'styp'`), dešifrovanje svih `16/16` segmenata na `/media/playback`, snimanje `CH1` kroz mrežni `outage` (umetnuti `SIGNAL LOST` period sa `key_id = 0` i ukupno `3` Period elementa u MPD-u), odbijanje `/media/usb` na `Copy` i prihvatanje `recordings/kopije`, odbijanje nevalidnog `Cut`-a (`0 s` → `400`), `Cut` sa početka `4 s` i kraja `2 s` uz reprodukciju svih preostalih segmenata, `Delete` sa uklanjanjem `.keys.json`, vlasnička izolacija `user_a` vs `user_b`, validacija/otkazivanje zakazivanja, i `Log Out` uz očuvanje `.keys.json`.
   * [`test_schedule.py`](../tests/integration/test_schedule.py) — **5 / 5 PASS:** `SCHEDULE_REMINDER` tačno na $T_0 - 60\text{ s}$, automatsko prebacivanje na `ch3` (`ZAP_READY`), automatski početak snimanja, automatsko zaustavljanje u kraj termina (`reason: "schedule_end"`) i sačuvani snimak trajanja $\ge 50\text{ s}$.

3. **End-to-End automatizovana provera UI-ja (`tests/e2e/ui_smoke.mjs`) i izolovane sistemske provere:** Puppeteer test nad stvarnim `Google Chrome` pregledačem (`24 / 24` provera + `16` vizuelnih snimaka ekrana) verifikuje ceo grafički tok od prijave do `No Signal` scenarija, dok su dopunski E2E i izolovani skriptovi (`verify_isolated_tcs.py`, `verify_extra_tcs.mjs`) proverili i `last_channel`, `SIGKILL` (`kill -9`) oporavak na `8 s` snimka, sva 3 dela kvote diska (`< 500 MB`, `REC_SPACE_LOW` ispod `60 min`, `disk_low` zaustavljanje), `Mono` perzistenciju, propuštene termine, odzivnost tastature od max `52,1 ms` ($\le 100\text{ ms}$), ABR degradaciju/oporavak sa Multi-Period PVR zapisom i `ExtendDialog` produženje zakazanog snimanja.

4. **Nezavisna verifikacija test-medija (`ffprobe` i `sha256sum` — `NFR-15`, provereno `02.12.2026.`):**

| ID uzorka / Kanala | Trajanje i izvor | Parametri izmereni pomoću `ffprobe` (`25 fps`, H.264 Main / AAC 48 kHz stereo) | Vršni / prosečni bitrate po reprezentaciji | SHA-256 kontrolne sume (verifikovano `02.12.2026.`) |
| :--- | :--- | :--- | :--- | :--- |
| **`MEDIA-PUB-1` (`CH1`)** | `50` segmenata (`100 s`) — Kaltura 1 (`encrypted: true`) | `h264 1920x1080 25/1 fps`, `aac 48000 Hz 2 ch` | `v1080` `6606k`/`4123k`, `v720` `3469k`, `v540` `1977k`, `v360` `891k` | `info.json`: `31d8afb2...d78a2`<br>`init-v1080.mp4`: `c3018fcb...8666`<br>`init-audio.mp4`: `2ecd1a03...a3b82` |
| **`MEDIA-PUB-2` (`CH2`)** | `30` segmenata (`60 s`) — Kaltura 2 (`encrypted: true`) | `h264 1920x1080 25/1 fps`, `aac 48000 Hz 2 ch` | `v1080` `6245k`/`4364k`, `v720` `3408k`, `v540` `1979k`, `v360` `870k` | `info.json`: `0aa5bd39...63e56e`<br>`init-v1080.mp4`: `c3018fcb...8666`<br>`init-audio.mp4`: `308cbc09...b8fb4e` |
| **`MEDIA-PUB-3` (`CH3`)** | `90` segmenata (`180 s`) — Longtail (`encrypted: true`) | `h264 1920x1080 25/1 fps`, `aac 48000 Hz 2 ch` | `v1080` `5942k`/`4362k`, `v720` `3443k`, `v540` `1956k`, `v360` `901k` | `info.json`: `337d0080...e5d5`<br>`init-v1080.mp4`: `c3018fcb...8666`<br>`init-audio.mp4`: `31848944...4304d9` |
| **`MEDIA-PUB-4` (`CH4`)** | `70` segmenata (`140 s`) — Vodobox (`encrypted: false`) | `h264 1920x1080 25/1 fps`, `aac 48000 Hz 2 ch` | `v1080` `6694k`/`4275k`, `v720` `3659k`, `v540` `2096k`, `v360` `905k` | `info.json`: `f12c00b9...dd4dd`<br>`init-v1080.mp4`: `c3018fcb...8666`<br>`init-audio.mp4`: `b0dc2fca...c7cdb` |
| **`MEDIA-REC-CUT`** | PVR zapisi (`vest_test`, `CH4`, `CH1+SIGNAL LOST`) | `ffprobe` odbija sirovi `.m4s` na disku; kroz `:8091` `16/16` (`12/12` posle `Cut`) čitljivo | Podudarni periodi u `recording.json` (`v1080`–`v360` i `signal_lost`) | Dinamički verifikovano u `test_api_flow.py` i `verify_extra_tcs.mjs` |

#### Pregled svih 55 verifikovanih test slučajeva (`TC-01`–`TC-55`, status `55 / 55 uspešno` na dan `02.12.2026.`)

| ID testa | Naziv test slučaja | Tip | Sažetak dokaza verifikacije | Status |
| :--- | :--- | :--- | :--- | :---: |
| **`TC-01`** | Prva prijava korisnika, odbijanje grešaka i `chmod 600` perzistencija tokena | Integracioni + Prihvatanje | `ui_smoke.mjs` (`01_login.png`), `test_api_flow.py`, `mode=600` za `session.token` | `uspešno` |
| **`TC-02`** | Automatska prijava pri restartu (važeća sesija, nevažeća sesija, offline) | Sistemski | Dopunski E2E: auto-prijava i offline `Play` (`t=2.7→5.7 s`) pri `outage=true` | `uspešno` |
| **`TC-03`** | Pokretanje početnog zaštićenog Live TV kanala i A/V sinhronizacija | Integracioni + Prihvatanje | `ui_smoke.mjs` (`02_live_ch1.png`, `1920px`), `ffprobe` `h264 25fps + aac 48kHz` | `uspešno` |
| **`TC-04`** | Periodična rotacija ključa kanala i tiha obnova nakon prekida mreže | Sistemski + Prihvatanje | Rotacija ključeva `key_ids=39,40` bez prekida; `SIGNAL_RESTORED` posle prekida | `uspešno` |
| **`TC-05`** | Podrška za javne (neenkriptovane) kanale | Integracioni | `ui_smoke.mjs` (`04_live_ch4.png`, Vodobox pass-through režim) | `uspešno` |
| **`TC-06`** | Obrada prekida mreže tokom gledanja Live TV-a (`> 5 s`) | Sistemski | `ui_smoke.mjs` (`15_outage_no_signal.png`), `test_api_flow.py` (`SIGNAL LOST` `key_id=0`, `3` perioda) | `uspešno` |
| **`TC-07`** | Pamćenje poslednjeg gledanog kanala | Jedinični + Sistemski | Izolovani restart test (`verify_isolated_tcs.py`): sačuvan `last_channel="ch2"` | `uspešno` |
| **`TC-08`** | Sekvencijalna ciklična promena kanala (`↑`/`↓`) | Integracioni | `ui_smoke.mjs`: prelazak na `ch3` i stabilna reprodukcija (`t=402.1 s`) | `uspešno` |
| **`TC-09`** | Rapid Zapping (`500 ms` debounce i otkazivanje prethodnog zahteva) | Integracioni + Sistemski | `ui_smoke.mjs`: brzi `↑↑` proizvodi jedan prelaz na `ch3` po isteku `500 ms` | `uspešno` |
| **`TC-10`** | Direktan numerički unos broja kanala (`0–9`) | Integracioni | `ui_smoke.mjs`: unos `4` → `ch4`, nepostojeći `9` → toast „Kanal ne postoji” | `uspešno` |
| **`TC-11`** | Prikaz centrirane liste kanala (`L`) | Prihvatanje | `ui_smoke.mjs` (`05_channel_list.png`): prikaz svih 4 kanala (varijanta `< 7`) | `uspešno` |
| **`TC-12`** | Ciklično kretanje i izbor kanala iz liste (`L`) | Integracioni + Sistemski | Dopunski E2E: ciklični `↑` (`CH1 → CH4`) i potvrda `CH3` na `ENTER` | `uspešno` |
| **`TC-13`** | Automatski i ručni prikaz Info Bannera (`I`) | Integracioni | `ui_smoke.mjs` (`03_banner.png`): prikaz naziva kanala, kvaliteta i emisije | `uspešno` |
| **`TC-14`** | Sadržaj Info Bannera i obrada nedostupnog EPG-a | Integracioni | Dopunski E2E i `03_banner.png` (`1 \| Kaltura 1 \| 1080p · Auto \| Kviz \| Sledi...`) | `uspešno` |
| **`TC-15`** | Regulacija jačine zvuka u koracima od `5 %` (`+`/`-`) | Integracioni | `ui_smoke.mjs` (`07_volume.png`): `Numpad+` menja `50% → 55%` uz Volume OSD | `uspešno` |
| **`TC-16`** | Utišavanje (`M`) i automatski izlaz iz Mute režima | Integracioni | Dopunski E2E: `M` → `muted=true`, `+` → `45%` i izlaz iz Mute-a | `uspešno` |
| **`TC-17`** | Prikaz elektronskog programskog vodiča (EPG) (`G`) | Integracioni + Sistemski | `ui_smoke.mjs` (`06_epg.png`) i `mw.log` (`EPG preuzet: 4 kanala, 24 h`) | `uspešno` |
| **`TC-18`** | Navigacija kroz EPG i promena kanala iz vodiča | Prihvatanje | Dopunski E2E: `↓ + ENTER → ch2`, dok `ESC` zatvara vodič bez promene kanala | `uspešno` |
| **`TC-19`** | Globalno upravljanje tastaturom, `ESC` korak nazad i tekstualni unos | Prihvatanje | Dopunski E2E: unos `vest_test_ligrpms123` ne aktivira globalne prečice | `uspešno` |
| **`TC-20`** | Trenutno pokretanje enkriptovanog snimanja Live TV-a (`R`) | Sistemski | `ui_smoke.mjs` (`08_recording.png` `● REC`), `ffprobe` odbija sirovi `.m4s` | `uspešno` |
| **`TC-21`** | Podrazumevano čuvanje, `.keys.json` i otpornost na nagli prekid (`SIGKILL`) | Jedinični + Sistemski | Izolovani `kill -9` test očuvao snimak od `8 s` i reprodukciju `HTTP 200` | `uspešno` |
| **`TC-22`** | Ažuriranje tabele ključeva pri rotaciji ključa tokom snimanja | Jedinični + Sistemski | `ctest` (`KeyTableExtendsAndSplitsEntries`) i `CH1 > 20 s` (`key_ids=39,40`) | `uspešno` |
| **`TC-23`** | Kontinuitet snimanja i tabele ključeva pri promeni kanala | Sistemski | `ui_smoke.mjs`: snimanje započeto na `CH1`, pauza i zap na `CH2` bez prekida | `uspešno` |
| **`TC-24`** | Nadzor slobodnog prostora na disku (`500 MB`) i rano upozorenje (`60 min`) | Jedinični + Sistemski | Izolovani test potvrdio `507 LOW_SPACE`, `REC_SPACE_LOW (10 min)` i `disk_low` stop | `uspešno` |
| **`TC-25`** | Pauziranje i nastavljanje snimanja (`SPACE`) | Sistemski | `ui_smoke.mjs` (`⏸ PAUZA`), `test_api_flow.py` (`[-2, -1]` na `CH4`, `16/16` OK) | `uspešno` |
| **`TC-26`** | Zaustavljanje snimanja i dijalog za izmenu naziva i interne lokacije | Integracioni + Prihvatanje | `ui_smoke.mjs` (`09_save_dialog.png`), čuvanje `vest_test` i potvrđeno odbacivanje | `uspešno` |
| **`TC-27`** | Zabrana upisa/kopiranja na eksterne medijume i path-traversal zaštita | Jedinični | `ctest` (`StorageTest.*` **4/4 PASS**: `/media/usb`, `/run/media`, `../../etc`, `/tmp` symlink) | `uspešno` |
| **`TC-28`** | Izolacija liste snimaka po korisniku (online i offline) i HTTP `404` | Integracioni + Sistemski | `ui_smoke.mjs` (`10_recordings.png`), `test_api_flow.py` (`user_b: 4` vs `user_a: 7`) | `uspešno` |
| **`TC-29`** | Kontekstni padajući meni akcija nad snimkom | Integracioni | `ui_smoke.mjs` (`11_dropdown.png`): tačno 4 opcije (`Play`, `Copy`, `Cut`, `Delete`) | `uspešno` |
| **`TC-30`** | Reprodukcija enkriptovanog snimka (online i offline) preko `I_SystemCryptoPAL` | Sistemski + Prihvatanje | `ui_smoke.mjs` (`12_playback.png`), `test_api_flow.py` (`16/16`), offline `Play` OK | `uspešno` |
| **`TC-31`** | Blokada reprodukcije pri nedostajućoj ili neispravnoj tabeli ključeva | Jedinični + Prihvatanje | `ctest` (`RecordingDecryptStatuses`), `ui_smoke.mjs` (`13_missing_key.png`) | `uspešno` |
| **`TC-32`** | Osnovne kontrole reprodukcije snimka (`SPACE`, `ESC`) | Integracioni | Dopunski E2E potvrdio `SPACE` pauzu (`paused=true`), nastavak i izlaz na `ESC` | `uspešno` |
| **`TC-33`** | Premotavanje snimka (`±5 s`) i vizuelni pregled kadrova (`250 ms`) | Sistemski | `ui_smoke.mjs`: `ArrowRight` pomerio vreme sa `5.8 → 12.2 s` (`seek_repeat: 250`) | `uspešno` |
| **`TC-34`** | Brisanje sopstvenog snimka i pripadajuće `.keys.json` tabele (`Delete`) | Integracioni + Sistemski | `test_api_flow.py`: `DELETE /api/recordings/{id} → 200` briše i `.keys.json` | `uspešno` |
| **`TC-35`** | Minimalni okvir podešavanja i bezbedna odjava (`Log Out`) | Sistemski | `test_api_flow.py`: `Log Out` briše `session.token`, čuva sve `.keys.json` tabele | `uspešno` |
| **`TC-36`** | Interno kopiranje enkriptovanog snimka (`Copy`) | Integracioni + Sistemski | `test_api_flow.py`: odbija `/media/usb`, kopira u `recordings/kopije`, `16/16` OK | `uspešno` |
| **`TC-37`** | Validacija parametara skraćivanja snimka (`Cut`) | Jedinični + Integracioni | `test_api_flow.py`: odbija `seconds: 0` sa `HTTP 400 INVALID_CUT` | `uspešno` |
| **`TC-38`** | Izvršenje skraćivanja (`Cut`), očuvanje enkripcije i reindeksiranje `.keys.json` | Jedinični + Sistemski | `test_api_flow.py`: `start 4 s` (`16 → 12 s`) i `end 2 s` (`12 → 10 s`), `12/12` OK | `uspešno` |
| **`TC-39`** | Struktura i navigacija punog menija podešavanja (`Settings`) | Prihvatanje | `ui_smoke.mjs` (`16_settings_recordings.png`): 4 kategorije (`Video`, `Audio`, `Recordings`, `Log Out`) | `uspešno` |
| **`TC-40`** | Podešavanja kategorije `Video` i trajno čuvanje | Integracioni | Dopunski E2E: `Kvalitet slike = 720p` perzistira (`video.quality="720"`) | `uspešno` |
| **`TC-41`** | Podešavanja kategorije `Audio` | Integracioni | Dopunski E2E (`Speaker`, sync jačine) + izolovani restart test (`profile: "mono"`) | `uspešno` |
| **`TC-42`** | Podešavanja kategorije `Recordings` i statistika memorije | Integracioni | `ui_smoke.mjs` (`16_settings_recordings.png`) poklapa se sa `GET /api/storage` | `uspešno` |
| **`TC-43`** | Ručno zakazivanje snimanja i validacija 5 pravila | Jedinični + Integracioni | `test_api_flow.py` + dopunski E2E (`danas 23:00–01:00` preko ponoći, odbijanje `22:00–22:00`) | `uspešno` |
| **`TC-44`** | Lista i otkazivanje zakazanih termina | Integracioni | `test_api_flow.py`: otkazan termin se uklanja (`GET /api/schedule → []`) | `uspešno` |
| **`TC-45`** | Upozorenje `60 s` pre zakazanog snimanja i rešavanje sukoba | Integracioni | `test_schedule.py` (`SCHEDULE_REMINDER` na `T0 - 60 s`) + E2E opcija `Pređi` | `uspešno` |
| **`TC-46`** | Automatsko izvršenje zakazanog snimanja bez korisničke interakcije | Sistemski | `test_schedule.py`: auto zap `ch3`, auto start/stop (`schedule_end`), `68 s` snimak | `uspešno` |
| **`TC-47`** | Evidencija i jednokratno obaveštenje o propuštenom snimanju | Sistemski | `verify_isolated_tcs.py`: jednokratno obaveštenje pri prijavi pa prazan niz | `uspešno` |
| **`TC-48`** | Neblokirajuća odzivnost UI-ja (`≤ 100 ms`) pod opterećenjem mreže i diska | Integracioni + Sistemski | Dopunski E2E izmerio max DOM/handler latenciju `52,1 ms` kroz `20` pritisaka | `uspešno` |
| **`TC-49`** | Pogrešan ključ sa head-end-a prikazuje „No Signal” (Demo O03) | Sistemski + Prihvatanje | `ui_smoke.mjs` (`14_wrong_key_no_signal.png`): `corrupt-key → No Signal` i oporavak | `uspešno` |
| **`TC-50`** | Snimanje neenkriptovanog kanala uz lokalno šifrovanje | Sistemski | `test_api_flow.py`: lokalni `key_id=[-2, -1]` na `CH4`, sirov `!= b'styp'`, `16/16` OK | `uspešno` |
| **`TC-51`** | Dodavanje kanala tokom rada bez ponovnog pokretanja prijemnika | Integracioni + Sistemski | `test_yt_dl.py` **8/8 PASS** (`v1080=3848k..v360=575k`, reload bez prekida `CH1`) | `uspešno` |
| **`TC-52`** | Automatski pad i oporavak kvaliteta na promenljivoj mreži (`ABR`) | Jedinični + Sistemski + Prihvatanje | `ctest` (`Abr.*` **11/11 PASS**) + E2E `1500 kbps` pad (`#notice`) i oporavak na `0` | `uspešno` |
| **`TC-53`** | Ručni izbor kvaliteta kao gornja granica (`Settings → Video → Kvalitet slike`) | Integracioni + Prihvatanje | `ctest` + E2E potvrdili ručnu granicu `cap_height: 720` (`reason: "manual"`) | `uspešno` |
| **`TC-54`** | Snimanje dok se kvalitet menja (`Multi-Period` PVR + ABR) | Sistemski | Dopunski E2E: periodi `v720 -> v1080 -> v360 -> v540 -> v720` u `recording.json` | `uspešno` |
| **`TC-55`** | Produženje zakazanog snimanja pred kraj i ručno tokom snimanja | Sistemski + Prihvatanje | Dopunski E2E: `● snima se`, `ExtendDialog`, odbijanje preklapanja, `SCHEDULE_END_REMINDER` | `uspešno` |

---

### 6.2 Vizuelni dokazi end-to-end verifikacije (`tests/evidence/e2e/`)

Sledećih `16` snimaka ekrana prikupljeno je automatskim izvršavanjem `tests/e2e/ui_smoke.mjs` nad pokrenutim sistemom (`Chrome`, `1920×1080`) i dokumentuju stvarno stanje grafičkog interfejsa i svih ključnih korisničkih i kriznih tokova:

![Slika 6.1 — LoginScreen i obrada greške prijave (TC-01)](../tests/evidence/e2e/01_login.png)

![Slika 6.2 — Prikaz zaštićenog Live TV kanala CH1 (TC-03)](../tests/evidence/e2e/02_live_ch1.png)

![Slika 6.3 — Info Banner sa kanalom, ABR kvalitetom i EPG blokom (TC-13, TC-14)](../tests/evidence/e2e/03_banner.png)

![Slika 6.4 — Reprodukcija nekriptovanog kanala CH4 Vodobox (TC-05)](../tests/evidence/e2e/04_live_ch4.png)

![Slika 6.5 — Lista kanala otvorena tasterom L (TC-11, TC-12)](../tests/evidence/e2e/05_channel_list.png)

![Slika 6.6 — Elektronski programski vodič G (TC-17, TC-18)](../tests/evidence/e2e/06_epg.png)

![Slika 6.7 — OSD regulacije jačine zvuka u koracima 5 % (TC-15)](../tests/evidence/e2e/07_volume.png)

![Slika 6.8 — Aktivno zaštićeno snimanje sa ● REC indikatorom (TC-20, TC-23)](../tests/evidence/e2e/08_recording.png)

![Slika 6.9 — Dijalog za čuvanje, preimenovanje i internu lokaciju snimka (TC-26)](../tests/evidence/e2e/09_save_dialog.png)

![Slika 6.10 — Biblioteka korisničkih snimaka P (TC-28)](../tests/evidence/e2e/10_recordings.png)

![Slika 6.11 — Kontekstni meni akcija Play / Copy / Cut / Delete (TC-29)](../tests/evidence/e2e/11_dropdown.png)

![Slika 6.12 — Reprodukcija dekriptovanog snimka sa OSD vremenskom linijom (TC-30)](../tests/evidence/e2e/12_playback.png)

![Slika 6.13 — Blokada reprodukcije pri nedostajućem ključu ERR_KEY_MISSING (TC-31)](../tests/evidence/e2e/13_missing_key.png)

![Slika 6.14 — Prikaz No Signal pri pogrešnom ključu sa head-end-a (TC-49)](../tests/evidence/e2e/14_wrong_key_no_signal.png)

![Slika 6.15 — Prikaz No Signal pri prekidu mrežne veze / outage (TC-06)](../tests/evidence/e2e/15_outage_no_signal.png)

![Slika 6.16 — Settings → Recordings sa statistikom zauzeća i zakazivanjem (TC-39, TC-42)](../tests/evidence/e2e/16_settings_recordings.png)

---

### 6.3 Matrica sledljivosti (`REQ-01`–`REQ-76` i `NFR-01`–`NFR-16`)

#### Potpuna dvosmerna matrica sledljivosti funkcionalnih i nefunkcionalnih zahteva (`92` reda)

| ID zahteva | Kratak opis | Modul koji implementira | Metoda verifikacije / Test |
| :--- | :--- | :--- | :--- |
| **`REQ-01`** | Prva prijava korisnika | `Receiver::login`, `OttClient`, `Setup`, `WebControlApi`, `LoginScreen` | Integracioni + Prihvatanje: `TC-01` (`ui_smoke.mjs`, `test_api_flow.py`) |
| **`REQ-02`** | Automatsko prepoznavanje sačuvane sesije | `Receiver::restoreSession`, `Setup`, `OttClient`, `App` | Sistemski: `TC-02` (auto-prijava i offline reprodukcija) |
| **`REQ-03`** | Pokretanje Live TV kanala | `LiveReceiver`, `SystemCryptoPal`, `LocalMediaStream`, `Player` | Integracioni + Prihvatanje + Sistemski: `TC-03`, `TC-04`, `TC-49` |
| **`REQ-04`** | Reprodukcija dostupnih neenkriptovanih kanala | `LiveReceiver` (pass-through), `LocalMediaStream`, `Player` | Integracioni: `TC-05` (`04_live_ch4.png`) |
| **`REQ-05`** | Obaveštenje o prekidu mrežnog Live TV prijema | `LiveReceiver::run` (`5 s` prag), `EventBus` (`SIGNAL_LOST`), `LiveScreen` | Sistemski + Prihvatanje: `TC-06`, `TC-49` (`15_outage_no_signal.png`) |
| **`REQ-06`** | Oporavak Live TV-a posle mrežnog prekida | `LiveReceiver::run` (`0,5 s` retry, live ivica), `EventBus` (`SIGNAL_RESTORED`) | Sistemski + Prihvatanje: `TC-04`, `TC-06`, `TC-49` |
| **`REQ-07`** | Promena kanala tokom prekida signala | `Receiver::zap`, `LiveReceiver`, `LiveScreen` (`!blocked` zap) | Sistemski: `TC-06` |
| **`REQ-08`** | Pamćenje poslednjeg gledanog kanala | `Setup` (`state/settings.json`), `Receiver::zap` | Jedinični + Sistemski: `TC-07` (`verify_isolated_tcs.py`) |
| **`REQ-09`** | Promena kanala strelicama | `LiveScreen::stepChannel`, `Router`, `LiveReceiver` | Integracioni: `TC-08` (`ui_smoke.mjs`) |
| **`REQ-10`** | Učitavanje poslednjeg izabranog kanala pri brzom listanju | `LiveScreen` (`500 ms` debounce), `Model`/`Player` (`request_id`/`loadToken`), `LiveReceiver` | Integracioni + Sistemski: `TC-09`, `TC-48` |
| **`REQ-11`** | Direktan unos broja kanala | `LiveScreen` (`digit:0..9`, `2000 ms` timeout), `ServiceControl::findByNumber` | Integracioni: `TC-10` (`ui_smoke.mjs`) |
| **`REQ-12`** | Prikaz centrirane liste kanala | `ChannelListScreen` (`7` stavki centrirano, omotavanje), `ServiceControl` | Prihvatanje: `TC-11` (`05_channel_list.png`) |
| **`REQ-13`** | Izbor kanala iz liste | `ChannelListScreen::onKey`, `App::zapTo`, `LiveReceiver` | Integracioni + Sistemski: `TC-12`, `TC-48` |
| **`REQ-14`** | Prikaz i zatvaranje Info Bannera | `LiveScreen::showBanner`/`toggleBanner`, `EpgControl::query` | Integracioni: `TC-13`, `TC-14`, `TC-52` (`03_banner.png`) |
| **`REQ-15`** | Obrada nedostupnih programskih informacija info banera | `EpgControl::query` (`available: false`), `LiveScreen` | Integracioni: `TC-14` |
| **`REQ-16`** | Podešavanje jačine zvuka | `LiveScreen::changeVolume` (`±5 %`), `PlaybackScreen`, `Player::setVolume`, `Setup` | Integracioni: `TC-15` (`07_volume.png`) |
| **`REQ-17`** | Utišavanje i automatski izlaz iz Mute režima | `LiveScreen::toggleMute`, `Player::setVolume`, `Setup` | Integracioni: `TC-16` |
| **`REQ-18`** | Prikaz elektronskog programskog vodiča (EPG) | `EpgControl`, `WebControlApi`, `EpgScreen` (`8` kolona / `24 h`) | Integracioni + Sistemski: `TC-17` (`06_epg.png`) |
| **`REQ-19`** | Izbor kanala iz EPG-a | `EpgScreen::onKey` (`Enter`), `App::zapTo` | Prihvatanje: `TC-18` |
| **`REQ-20`** | Navigacija unazad tasterom ESC | `Router::pop` / `onKeyDown` (skida `1` nivo steka) | Prihvatanje: `TC-19` |
| **`REQ-21`** | Prikaz OSD nivoa jačine zvuka | `LiveScreen::showVolume` (`2000 ms` auto-hide) | Integracioni: `TC-15` |
| **`REQ-22`** | Unos teksta bez globalnih prečica | `Router::onKeyDown` (`typing` gard + `textInputKeys`) | Prihvatanje: `TC-19` (`vest_test_ligrpms123`) |
| **`REQ-23`** | Pregled dostupnog streaming sadržaja *(planirano proširenje)* | `OttClient`, `WebControlApi`, VOD katalog ekran *(nije u v1.1)* | *Planirano proširenje (`TR-SW-44`; bez `TC`)* |
| **`REQ-24`** | Pokretanje streaming reprodukcije *(planirano proširenje)* | VOD sesija u MW + `Player` *(nije u v1.1)* | *Planirano proširenje (`TR-SW-45`; bez `TC`)* |
| **`REQ-25`** | Kontrola streaming reprodukcije *(planirano proširenje)* | VOD kontrole toka i `PlaybackScreen` *(nije u v1.1)* | *Planirano proširenje (`TR-SW-45`; bez `TC`)* |
| **`REQ-26`** | Pokretanje ručnog snimanja | `Receiver::startRecording`, `PvrControl::start`, `LiveScreen` (`R`) | Sistemski: `TC-20`, `TC-50` (`08_recording.png`, `ffprobe`) |
| **`REQ-27`** | Kreiranje snimka sa podrazumevanim podacima | `PvrControl::start`/`openPeriod`, `files::writeDurable`/`atomicWrite`, `SystemCryptoPal` | Jedinični + Sistemski: `TC-21` (`test_pvr_naming`, `SIGKILL`) |
| **`REQ-28`** | Očuvanje reproduktivnosti snimka pri promeni ključa | `LiveReceiver::keyFor`, `PvrControl::appendSegment`/`writeSlateSegment`, `SystemCryptoPal` | Jedinični + Integracioni + Sistemski: `TC-22`, `TC-49` (`test_crypto`) |
| **`REQ-29`** | Nastavak snimanja pri promeni kanala | `PvrControl::writeLiveSegment` (otvara novi `pNNN/` period), `LiveSegmentSink` | Sistemski: `TC-23` |
| **`REQ-30`** | Odbijanje snimanja zbog nedovoljno prostora | `PvrControl::start`, `StoragePal::freeMegabytes` (`< 500 MB` → `507 LOW_SPACE`) | Jedinični + Sistemski: `TC-24` (`test_storage`, `verify_isolated_tcs.py`) |
| **`REQ-31`** | Upozorenje i zaustavljanje snimanja zbog manjka prostora | `PvrControl::writeLiveSegment` (`REC_SPACE_LOW` `< 60 min`, `REC_DISK_LOW` `< 500 MB`) | Jedinični + Sistemski: `TC-24` (`verify_isolated_tcs.py`) |
| **`REQ-32`** | Pauziranje i nastavljanje snimanja | `PvrControl::pause`/`resume`, `EventBus` (`REC_STATUS`), `LiveScreen` (`SPACE`) | Sistemski: `TC-25` (`test_api_flow.py`) |
| **`REQ-33`** | Zaustavljanje ručnog snimanja | `PvrControl::stop`, `WebControlApi`, `SaveDialog` | Integracioni + Prihvatanje: `TC-26` (`09_save_dialog.png`) |
| **`REQ-34`** | Izmena naziva i lokacije snimka | `PvrControl::save`, `StoragePal::resolveInternalPath`, `SaveDialog` | Integracioni + Prihvatanje: `TC-26` (`test_api_flow.py`) |
| **`REQ-35`** | Odustajanje od čuvanja snimka | `PvrControl::remove`, `SaveDialog` (`Odustani` + `ConfirmDialog`) | Integracioni + Prihvatanje: `TC-26` |
| **`REQ-36`** | Ograničenje odredišta na interno skladište | `StoragePal::resolveInternalPath` (`weakly_canonical` provera prefiksa) | Jedinični: `TC-27` (`test_storage.cpp` `4/4 PASS`) |
| **`REQ-37`** | Prikaz liste snimaka korisnika | `PvrControl::scanRecordings`/`list` (`owner` filter), `RecordingsScreen` | Integracioni + Sistemski: `TC-28` (`10_recordings.png`, `test_api_flow.py`) |
| **`REQ-38`** | Izbor radnje nad snimkom | `RecordingMenu` (`Play`, `Copy`, `Cut`, `Delete`) | Integracioni: `TC-29` (`11_dropdown.png`) |
| **`REQ-39`** | Reprodukcija snimka | `PvrControl::openPlayback`/`playbackManifest`/`playbackSegment`, `SystemCryptoPal`, `PlaybackScreen` | Sistemski + Prihvatanje: `TC-30` (`12_playback.png`, `test_api_flow.py`) |
| **`REQ-40`** | Blokada reprodukcije neispravnog snimka | `SystemCryptoPal::decryptRecordingSegment`, `:8091` `403`, `KEY_ERROR`, `PlaybackScreen` | Jedinični + Prihvatanje: `TC-31` (`test_crypto`, `13_missing_key.png`) |
| **`REQ-41`** | Pauziranje i nastavljanje reprodukcije | `PlaybackScreen::onKey('space')`, `Player.video` | Integracioni: `TC-32` |
| **`REQ-42`** | Zaustavljanje reprodukcije snimka | `PlaybackScreen::onUnmount()`, `Player::unload()` (`ESC` ili kraj videa) | Integracioni: `TC-32` |
| **`REQ-43`** | Premotavanje snimka i pregled kadrova | `PlaybackScreen::onKey('left'/'right')` (`±5 s`, `250 ms` debounce) | Sistemski: `TC-33` (`ui_smoke.mjs`) |
| **`REQ-44`** | Brisanje sopstvenog snimka | `PvrControl::remove`, `SystemCryptoPal::deleteKeyTable`, `DELETE /api/recordings/{id}` | Integracioni + Sistemski: `TC-34` (`test_api_flow.py`) |
| **`REQ-45`** | Odjava korisnika | `Receiver::logout`, `Setup::deleteSession`, `SettingsScreen` (`Log Out`) | Sistemski: `TC-35` (`test_api_flow.py`) |
| **`REQ-46`** | Potvrda odjave tokom snimanja | `SettingsScreen`, `ConfirmDialog`, `Receiver::logout` (čuva aktivan snimak) | Sistemski: `TC-35` |
| **`REQ-47`** | Kopiranje sopstvenog snimka | `Receiver::copyAsync`, `PvrControl::copy`, `SystemCryptoPal::cloneKeyTable` | Integracioni + Sistemski: `TC-36`, `TC-48` (`test_api_flow.py`) |
| **`REQ-48`** | Provera parametara skraćivanja | `Receiver::cutAsync`, `PvrControl::cut`, `CutDialog`, `parseSeconds()` | Jedinični + Integracioni: `TC-37` (`test_api_flow.py`) |
| **`REQ-49`** | Skraćivanje snimka | `PvrControl::cut` (`PTO` pomak + reindeksiranje `.keys.json`) | Jedinični + Sistemski + Integracioni: `TC-38`, `TC-48` (`test_api_flow.py`) |
| **`REQ-50`** | Izbor opcije iz menija podešavanja | `SettingsScreen` (`Video`, `Audio`, `Recordings`, `Log Out`) | Prihvatanje: `TC-39` (`16_settings_recordings.png`) |
| **`REQ-51`** | Pristup podešavanjima slike | `SettingsScreen` (kategorija `Video`), `Setup` | Integracioni: `TC-40` |
| **`REQ-52`** | Podešavanje osvetljenja | `SettingsScreen`, `Setup::updateSettings`, `App::applySettings` (`CSS brightness`) | Integracioni: `TC-40` |
| **`REQ-53`** | Podešavanje kontrasta | `SettingsScreen`, `Setup::updateSettings`, `App::applySettings` (`CSS contrast`) | Integracioni: `TC-40` |
| **`REQ-54`** | Podešavanje veličine teksta | `SettingsScreen`, `Setup::updateSettings`, `App::applySettings` (`--font-size`) | Integracioni: `TC-40` |
| **`REQ-55`** | Izbor gornje granice kvaliteta slike | `SettingsScreen`, `Receiver::applyQualitySetting`, `AbrController::setCapHeight` | Integracioni + Prihvatanje: `TC-40`, `TC-53` (`test_abr`) |
| **`REQ-56`** | Izbor audio profila | `SettingsScreen`, `Player::setMono` (Web Audio splitter/merger), `Setup` | Integracioni: `TC-41` (`verify_isolated_tcs.py`) |
| **`REQ-57`** | Prikaz izlaza zvuka | `SettingsScreen` (informativna stavka `Speaker`) | Integracioni: `TC-41` |
| **`REQ-58`** | Stavke kategorije Recordings | `SettingsScreen`, `ScheduleDialog`, `ScheduledList` | Integracioni: `TC-42` (`16_settings_recordings.png`) |
| **`REQ-59`** | Prikaz slobodnog prostora | `PvrControl::storageStats`, `StoragePal::freeMegabytes`, `SettingsScreen` | Integracioni: `TC-42` |
| **`REQ-60`** | Prikaz zauzetog prostora | `PvrControl::storageStats` (`used_total_mb`, `used_own_mb`, `used_others_mb`) | Integracioni: `TC-42` |
| **`REQ-61`** | Promena podrazumevane lokacije snimanja | `SettingsScreen`, `Receiver::updateSettings`, `StoragePal::resolveInternalPath` | Integracioni: `TC-42` |
| **`REQ-62`** | Kreiranje zakazanog termina | `Reminder::add` (5 pravila validacije), `ScheduleDialog` (`parseDateInput` / ponoć) | Jedinični + Integracioni: `TC-43`, `TC-55` (`test_api_flow.py`) |
| **`REQ-63`** | Prikaz zakazanih termina | `Reminder::list` (`owner` filter), `ScheduledList` (`● snima se`) | Integracioni: `TC-44`, `TC-55` |
| **`REQ-64`** | Otkazivanje zakazanog termina | `Reminder::cancel`, `DELETE /api/schedule/{id}`, `ScheduledList` | Integracioni: `TC-44` (`test_api_flow.py`) |
| **`REQ-65`** | Produženje zakazanog snimanja | `Reminder::extend` / `run()` (`SCHEDULE_END_REMINDER`), `ExtendDialog` | Sistemski + Prihvatanje: `TC-55` |
| **`REQ-66`** | Podsetnik pred zakazano snimanje | `Reminder::run()` (`60 s`, `SCHEDULE_REMINDER`), `ReminderDialog` | Integracioni: `TC-45` (`test_schedule.py`) |
| **`REQ-67`** | Otkazivanje termina iz podsetnika | `Reminder::decide("cancel")`, `ReminderDialog` (`ESC` / `Otkaži`) | Integracioni: `TC-45` |
| **`REQ-68`** | Razrešenje sukoba sa ručnim snimanjem | `Receiver::startScheduled` (bezbedno čuva ručni snimak), `ReminderDialog` (`Pređi`) | Integracioni: `TC-45`, `TC-55` |
| **`REQ-69`** | Početak zakazanog snimanja | `Reminder::run()`, `Receiver::startScheduled` (`zapSync` + `pvr_.start`) | Sistemski: `TC-46` (`test_schedule.py`) |
| **`REQ-70`** | Zaustavljanje zakazanog snimanja | `Reminder::run()`, `Receiver::stopScheduled` (`schedule_end`) | Sistemski: `TC-46` (`test_schedule.py`) |
| **`REQ-71`** | Obaveštenje o propuštenom terminu | `Reminder::takeMissed`, `Receiver::session`, `App` (`toast(..., 6000)`) | Sistemski: `TC-47` (`verify_isolated_tcs.py`) |
| **`REQ-72`** | Osvežavanje liste kanala bez ponovnog pokretanja prijemnika | `scripts/yt_dl.py`, `HeadEnd` (`/admin/reload`), `Receiver::refreshChannels`, `App` | Integracioni + Sistemski: `TC-51` (`test_yt_dl.py`) |
| **`REQ-73`** | Automatsko smanjenje kvaliteta na slabijoj mreži | `HeadEnd` (`LinkShaper`), `AbrController` (EWMA), `LiveReceiver`, `Player` | Jedinični + Sistemski: `TC-52`, `TC-53` (`test_abr.cpp`) |
| **`REQ-74`** | Diskretno obaveštenje pri padu kvaliteta | `EventBus` (`QUALITY_CHANGED {reason:"network"}`), `ui.js::notice()` (`3000 ms`) | Integracioni + Prihvatanje: `TC-52` |
| **`REQ-75`** | Postepeni oporavak kvaliteta pri stabilizaciji mreže | `AbrController::choose()` (`1.3 * nextBitrate`, `3` stabilna segmenta) | Jedinični + Sistemski: `TC-52`, `TC-53` (`test_abr.cpp`) |
| **`REQ-76`** | Kontinuitet snimanja pri promeni kvaliteta slike | `PvrControl::writeLiveSegment` (`repId` provera otvara `pNNN/` period), `playbackManifest` | Sistemski: `TC-54` |
| **`NFR-01`** | Performanse i odzivnost UI-ja ($\le 100\text{ ms}$) pod opterećenjem | `ThreadPool(16)`, `request_id`/`loadToken`, `pvrQueue(16)`, `Copy`/`Cut` niti, `Router` | Merenje latencije: `TC-48` (`52,1 ms <= 100 ms`), `TC-09`, `TC-12`, `TC-36`, `TC-38` |
| **`NFR-02`** | Rapid Zapping ($500\text{ ms}$ debounce + otkazivanje zahteva) | `LiveScreen::zapTimer`, `LiveReceiver::Session::running`, `Player::loadToken` | Integracioni + Mrežni trag: `TC-09`, `TC-12`, `TC-48` |
| **`NFR-03`** | Vremenska ograničenja OSD elemenata i podsetnika (`2 s`, `3 s`, `4 s`, `5 s`, `6 s`, `60 s`) | `live.js`, `playback.js`, `ui.js`, `dialogs.js`, `Reminder::run()` | Provera tajmera: `TC-10`, `TC-13`, `TC-15`, `TC-24`, `TC-45`, `TC-52`, `TC-55` |
| **`NFR-04`** | Odzivnost premotavanja ($\pm 5\text{ s}$ na `250 ms` pri držanju tastera) | `PlaybackScreen::onKey`, `Shaka/MSE` + `2 s` zatvoreni GOP | Sistemski: `TC-33` (`ui_smoke.mjs`) |
| **`NFR-05`** | Timeout mrežnih zahteva (`5 s`) | `HttpClient` (`CURLOPT_TIMEOUT_MS = 5000`), `config/receiver.json` | Integracioni + Sistemski: `TC-01`, `TC-04` |
| **`NFR-06`** | Enkriptovano skladištenje bez iznošenja na eksterne medijume | `PvrControl` (bez dekripcije na disk + lokalni ključ `CH4`), `StoragePal::resolveInternalPath` | Jedinični + `ffprobe` + inspekcija FS: `TC-20`, `TC-26`, `TC-27`, `TC-36`, `TC-38`, `TC-50` |
| **`NFR-07`** | Izolacija podataka o zaštiti snimaka (`sys_mem/keys/`, `0700`/`0600`) | `SystemCryptoPal` (RAM-only dekripcija), `:8091` bez ključeva, `:8090` bez pristupa ključevima | Pregled koda + Testovi blokade: `TC-21`, `TC-30`, `TC-31` (`test_crypto`) |
| **`NFR-08`** | Izolacija korisnika i trajnost zaštite pri odjavi | `PvrControl` (`owner` provera), `Setup::deleteSession` (ne dira `.keys.json`) | Integracioni + Sistemski: `TC-26`, `TC-28`, `TC-34`, `TC-35` |
| **`NFR-09`** | Otpornost snimanja na nagli prekid napajanja (`SIGKILL`) | `files::writeDurable` (`fsync` segmenata), `files::atomicWrite` (`*.tmp` + `rename` + `fsyncDir`) | Jedinični + Sistemski `kill -9` test: `TC-21` |
| **`NFR-10`** | Kontinuitet pri rotaciji ključa, ABR adaptaciji i oporavku mreže | `LiveReceiver` (`nextKey`, `0,5 s`/`2 s` retry, live oporavak), `AbrController`, `Player` | Sistemski: `TC-04`, `TC-06`, `TC-22`, `TC-49`, `TC-52`, `TC-54` |
| **`NFR-11`** | A/V sinhronizacija (*Lipsync* $\le 150\text{ ms}$) i poravnato skraćivanje | Odvojeni 2 s CMAF segmenti, `PTO` po periodu (`openPeriod` i `cut`), `ffprobe` | `ffprobe` PTS/DTS + reprodukcija kroz periode: `TC-03`, `TC-23`, `TC-33`, `TC-38`, `TC-54` |
| **`NFR-12`** | Offline dostupnost snimljenih sadržaja ($100\%$) | `Setup::loadSession`/`channelCache`, `PvrControl::playbackManifest`, `LocalMediaStream (:8091)` | Sistemski offline (`outage=true`): `TC-02`, `TC-28`, `TC-30` |
| **`NFR-13`** | Minimalna rezerva (`500 MB`) i rano upozorenje prostora (`60 min`) | `StoragePal::freeMegabytes` (`statvfs`), `PvrControl` (`REC_DISK_LOW` / `REC_SPACE_LOW`), `Reminder::add` | Jedinični + Sistemski: `TC-24`, `TC-36`, `TC-42`, `TC-43` |
| **`NFR-14`** | Nezavisnost od komercijalnog DRM-a i RF tjunera | Sve PAL/AL komponente (`HttpClient`, `SystemCryptoPal`, `StoragePal`, `Shaka abr=off`) | Pregled arhitekture/build-a + `TC-03`, `TC-05`, `TC-20` |
| **`NFR-15`** | Nezavisna verifikacija medija i formalna evidencija provere | `prepare_media.py`, `ffprobe`, `sha256sum`, `test_specification.md` (`4` zvanična statusa) | `TC-01`–`TC-55` + `ffprobe` / SHA-256 izveštaji |
| **`NFR-16`** | Detekcija prekida Live TV signala ($> 5\text{ s}$) | `LiveReceiver::run()` (`signal_lost_after = 5000 ms`, `SIGNAL_LOST`), `NoSignalNetwork` | Sistemski: `TC-06`, `TC-52` (`15_outage_no_signal.png`) |

#### Sažetak mapiranja tehničko-softverskih zahteva (`TR-SW-01`–`TR-SW-50`)

| Opseg `TR-SW` | Podsistem / Odgovornost | Implementacioni moduli | Status u v1.1 i test pokrivenost |
| :--- | :--- | :--- | :--- |
| **`TR-SW-01`–`06`** | Pokretanje servisa, logovanje, sesija, 30-min keš kanala, deljena podešavanja, bezbedna odjava | `main.cpp`, `util/{config,log,files}`, `Receiver`, `Setup`, `OttClient` | **Implementirano (`6/6`)** — `TC-01`–`07`, `TC-15`–`16`, `TC-35`, `TC-40`–`42`, `TC-51` |
| **`TR-SW-07`–`14`** | Live zapping, RAM keš (`40`), XOR-128 dekripcija, `nextKey` rotacija, oporavak (`2 s`/`0,5 s`), EPG, live reload kanala | `LiveReceiver`, `ServiceControl`, `EpgControl`, `LocalMediaStream`, `SystemCryptoPal` | **Implementirano (`8/8`)** — `TC-02`–`06`, `TC-08`–`09`, `TC-13`–`14`, `TC-17`–`18`, `TC-49`, `TC-51`–`52` |
| **`TR-SW-15`–`22`** | Asinhroni `pvrQueue(16)`, `CH4` lokalni ključevi, Multi-Period struktura, `writeDurable`/`atomicWrite`, `SIGNAL LOST`, kvota, `SaveDialog` | `PvrControl`, `SystemCryptoPal`, `StoragePal`, `util/{files,mp4}` | **Implementirano (`8/8`)** — `TC-20`–`28`, `TC-49`–`51`, `TC-54` |
| **`TR-SW-23`–`30`** | Korisnička izolacija, offline MPD, `I_SystemCryptoPAL` RAM dekripcija, `ERR_KEY_*` blokada, `weakly_canonical` Storage Guard, `Copy`, `Cut`, `Delete` | `PvrControl`, `StoragePal`, `SystemCryptoPal`, `LocalMediaStream` | **Implementirano (`8/8`)** — `TC-26`–`34`, `TC-36`–`38`, `TC-44`, `TC-54` |
| **`TR-SW-31`–`35`, `46`** | REST/SSE most `:8090`, neblokirajuće `ThreadPool(16)` niti/`request_id`, statistika diska, zakazivanje (5 pravila), `1 s` nadzor i `/extend` | `WebControlApi`, `EventBus`, `Receiver`, `Reminder`, `PvrControl` | **Implementirano (`6/6`)** — `TC-09`, `TC-12`, `TC-36`, `TC-38`, `TC-42`–`48`, `TC-55` |
| **`TR-SW-36`–`43`** | Web UI MVP, `Router`/`normalizeKey`, zapper (`500 ms`), Banner/EPG (`G`), zvuk (`+`/`-`/`M`), Video/Audio/Recordings postavke, Playback (`±5 s`) | `web/js/{main,model,player,router,ui,screens/*}.js` | **Implementirano (`8/8`)** — `TC-01`, `TC-06`, `TC-08`–`20`, `TC-24`–`45`, `TC-48`–`55` |
| **`TR-SW-47`–`50`** | Head-end ABR lestvica i `LinkShaper`, `AbrController` EWMA, Shaka `selectVariantTrack` + `#notice`, Multi-Period ABR PVR | `headend.py`, `prepare_media.py`, `yt_dl.py`, `AbrController`, `PvrControl`, `Player`, `ui.js` | **Implementirano (`4/4`)** — `TC-14`, `TC-40`, `TC-51`–`54`, `test_abr.cpp` |
| **`TR-SW-44`–`45`** | Streaming / VOD katalog i reprodukcija na zahtev | `OttClient`, `WebControlApi`, `Player`, novi VOD ekran | **Planirano proširenje (`2/2` van opsega v1.1)** — pokriva `REQ-23`–`REQ-25` |

---

### Dopune i otvorena pitanja za 100% kompletnost dokumentacije

Primenom pravila bez izmišljanja implementacionih činjenica, u dokumentaciji je sačuvano jedno eksplicitno obeleženo mesto koje zahteva unos sa ciljne odbrambene radne stanice:

1. **`Q-94` (Odeljak `2.7` i `5.8`):** `[DOPUNITI: tačan model računara za odbranu (CPU/GPU) i potvrda VA-API hardverskog H.264 dekodiranja (Q-94)]` — uključujući potvrdu prevođenja C++ middleware-a i rada Chrome `--kiosk` izlaza konkretno na **Ubuntu 24.04.5 LTS** (`GCC 13`) ako se odbrana ne izvodi na razvojnom Ubuntu 26.04 okruženju (`assumptions.md` `A-01`).

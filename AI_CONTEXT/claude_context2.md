# claude_context2.md — Handoff kontekst za projekat O03 (Grupa 7), stanje 01.12.2026. uveče

**Verzija:** 2.0 | **Datum:** 01.12.2026. | **Dopunjuje:** `AI_CONTEXT/claude_context.md` v1.0 (30.11.2026.)

> **Kako čitati:** `claude_context.md` i dalje važi za **Sek. 1 (projekat, tim, rok), Sek. 2 (izvori: predavanja/instrukcije),
> Sek. 4 (ponašanje sistema) i Sek. 5 (odbačene opcije)**. Njegove Sek. 6 (stanje repozitorijuma), 8 i 9 su **zastarele**
> (npr. „ne postoji nijedna linija koda” — kod postoji i radi). Ovaj dokument je **presek stanja posle 01.12.2026.**:
> šta je urađeno, kako je provereno, šta je necommit-ovano i šta sledi. Sve tvrdnje o repozitorijumu proverene su
> komandama nad repozitorijumom u trenutku pisanja.

---

## 1. Pravila rada sa korisnikom (obavezno pročitati)

* **Jezik:** srpski (latinica). Korisnik je Duško Obradović (grana `dusko_grana`).
* **Git radi korisnik sam.** LLM ne pravi commit/push osim kad korisnik to **izričito** traži; tada samo sa porukom koju korisnik da, **bez `Co-Authored-By` ili bilo kakve Claude atribucije** (korisnik je to izričito zabranio posle commita `a00bb3b`). Inače: dati tačne komande i objasniti šta rade. Pre commita uvek pokazati `git status`.
* **Ne koristiti `git add .`** — u korenu je `all-lectures.pdf` (nije u git-u) i `headend/channels.json` sa lokalnim kanalom ch5 (ne sme u commit, Q-131).
* **Ne dirati pokrenuti demo** (8080/8090/8091). Testiranje raditi na **izolovanim instancama** (Sek. 8). Pre gašenja/izmene demoa pitati.
* **Odluke tima beležiti** u `open-questions.md` (Q-xxx sa ✅ i odgovorom) i **uneti u specifikaciju** istim stilom; svakom izmenjenom dokumentu podići verziju i datum u zaglavlju (`**Datum:** … | **Verzija:** …`).
* **Ne praviti funkcionalnost koju korisnik nije tražio.** Primer: korisnik je odbio ispravke za uklanjanje kanala dok se gleda i za promenu otvoren → kriptovan dok se gleda („samo dodajemo kanale”) i odbio rečenicu o tom ograničenju u specifikaciji.
* Korisnik ceni: kratke izveštaje sa tabelom „provereno / rezultat”, merenja umesto pretpostavki, upozorenja pre rizičnih koraka.

---

## 2. Git stanje (provereno 01.12.2026. uveče)

| Grana | Vrh | Napomena |
| :--- | :--- | :--- |
| `dusko_grana` (lokalno = origin) | `b01e59a` | Sve ispod je push-ovano. **Pull Request `dusko_grana` → `main` još nije otvoren/merge-ovan.** |
| `main` (origin) | `2626aed` | Sinišina verzija sa dodavanjem kanala (bez Duškovih debug ispravki i bez ispravki iz `b01e59a`). |
| `sinisa_grana` | `2626aed` | Isto kao `main`. |
| `nikola_grana` | `fe2ad1e` | Nije pregledano u ovom četu. |
| `docs/user_story` | `278d508` | Nije pregledano u ovom četu. |
| **`dusko_ABR`** | (nova) | **Grana za adaptive streaming**, napravljena od `dusko_grana`; sadrži ABR fazu 1 (Sek. 6). Dalji ABR rad ide ovde, a `dusko_grana` i demo ostaju stabilni do odbrane. |

**Hronologija `dusko_grana` (01.12.2026.):**

| Commit | Sadržaj |
| :--- | :--- |
| `a00bb3b` | Ispravljeno kašnjenje pri promeni kanala (zap). *Sadrži `Co-Authored-By: Claude` liniju — greška, već na `main`; prepisivanje istorije nije rađeno.* |
| `c920dd9` | Merge `origin/main` (HLR „konkretizovan”, `babic004`); `main` je tada fast-forward-ovan na ovo. |
| `bc1b1cc` | „Debug + Opcija odbacivanja snimka”: Mute u Podešavanjima, Sačuvaj/Odustani, više snimanja po sesiji, specifikacija (Q-127, TC-16, TC-26). |
| `7e2e08d`, `2626aed` | Siniša: dodavanje kanala tokom rada (`yt_dl.py`, head-end reload, middleware refresh, UI). |
| `fb5310a` | Merge Sinišine verzije u `dusko_grana` (bez konflikata; jedini zajednički fajl `web/js/main.js` spojen automatski). |
| `b01e59a` | Uklonjeni Sinišini ch5/ch6 iz zajedničkog `channels.json`, fiksna rezolucija 1080p (`--res` uklonjen), README, test + **specifikacija dodavanja kanala** (REQ-48 …). Korisnik je spec dodao `--amend`-om u isti commit. |

**ABR faza 1** (drugi čet, Sek. 6) — 9 fajlova (`README.md`, `headend/headend.py`, `headend/headend_config.json`, `middleware/src/api/local_media_stream.cpp`, `middleware/src/mw/live_receiver.cpp`, `scripts/media_utils.py`, `scripts/prepare_media.py`, `scripts/yt_dl.py`, `tests/integration/test_yt_dl.py`) prebacuje se commit-om na granu **`dusko_ABR`**. Ako to još nije urađeno, ti fajlovi su necommit-ovani u radnom direktorijumu.

**Necommit-ovano (namerno):**
1. `headend/channels.json` — lokalni kanal **ch5** „wide cupic walking .3gp” (YouTube `C4w2W0TSK2g`, 50 s). **Ne commit-ovati.**
2. `all-lectures.pdf` (koren) — nije u git-u; korisnik ga po potrebi premešta ili dodaje u `.git/info/exclude`.

---

## 3. Šta je urađeno 01.12.2026. (kod)

### 3.1 Kašnjenje pri zap-u (`a00bb3b`)
* **Uzrok:** posle zap-a Shaka traži segment **iza** pozicije radne niti middleware-a; `mediaSegment()` je na njega čekao punih 1,5 s, a nit ga nikad ne donosi.
* **Ispravka:** `Session::nextNumber` (atomic) u `middleware/src/mw/live_receiver.cpp` — čeka se samo na segment ≥ pozicije niti, stariji se odmah preuzima na zahtev; `web/js/player.js`: `inaccurateManifestTolerance: 0`; `specification/assumptions.md` A-22.
* **Merenje** (headless Chrome, crni ekran = od `player.load()` do prvog frejma): pre ispravke medijana **2036 ms** (max 3670, 2/12 zapova bez slike); posle **350–560 ms**; posle merge-a sa Sinišom (5 kanala) **253 ms** medijana, max 323 ms. Taster → slika ≈ +520 ms (500 ms debounce je nameran, NFR-02).

### 3.2 UI ispravke (`bc1b1cc`)
* **Mute (`M`) radi i dok su otvorena Podešavanja** (REQ-16 kaže „globalni taster”): `App.toggleMute()` u `web/js/main.js`; `settings.js` hvata `m`; Audio → Jačina zvuka prikazuje `50% · Mute`; `applySettings()` osvežava Mute OSD.
* **Dijalog posle snimanja:** dugmad **Sačuvaj** (levo) i **Odustani (obriši snimak)** (desno), `justify-content: space-between` (klasa `choice-row spread`, bez `:has()`). Tab/↓ do dugmadi, ←/→ između njih. Odustani → `ConfirmDialog` → `DELETE /api/recordings/{id}` → „Snimak je odbačen”. Middleware nije menjan (posle stop-a snimak je `status: done`).
* **Više snimanja po sesiji:** SSE `REC_STATUS "stopped"` je događaj, ne stanje — UI ga sada pretvara u `idle` (`setRecIndicator`); ranije je drugi `R` slao stop → „Snimanje nije u toku”.

### 3.3 Dodavanje kanala tokom rada (Siniša `7e2e08d`/`2626aed` + korekcije `b01e59a`)
* `scripts/yt_dl.py`: `yt-dlp` preuzimanje → FFmpeg (1920×1080, 25 fps, H.264 Main, GOP 2 s, AAC 48 kHz) → DASH segmenti 2 s → atomičan upis u `headend/media/<ch>/` i `channels.json` (`"type": "youtube"`, podrazumevano kriptovan) → `POST /admin/reload` (head-end) → `POST /api/channels/refresh` (middleware) → SSE `CHANNELS_UPDATED` → UI zameni listu bez restarta, zadrži tekući kanal.
* Head-end: `reload_channels()`, `SIGHUP`, automatski reload pri promeni `channels.json` (mtime), novi ključevi u `headend_config.json` (`media_dir`, `channels_file`, `segment_seconds` — **mora ostati 2**, middleware računa sa 2 s).
* Middleware: `Receiver::refreshChannels()`; **`GET /api/channels` sada pri svakom pozivu (kad je korisnik prijavljen) ponovo preuzima listu** sa head-end-a (keš pri grešci) — korisnik je odlučio da ostane tako (Q-129).
* Korekcije u `b01e59a`: uklonjeni ch5/ch6 iz zajedničkog `channels.json` (mediji nisu u git-u; Q-131), uklonjena opcija `--res 720` (Q-130 — **sada prevaziđeno ABR-om, Sek. 6**).
* **Upotreba:** `python3 scripts/yt_dl.py --url URL --name "Naziv" --max-duration 180` (skripta sama prelazi na `.venv`; **bez `--max-duration` uzima ceo video**). Lokalni fajl: servirati `python3 -m http.server` i dati `http://127.0.0.1:8000/x.mp4`. Opcije: `--channel-id`, `--number`, `--no-encrypted`, `--force`, `--json`. Brisanje: `git restore headend/channels.json`, `rm -rf headend/media/chN`, `curl -X POST localhost:8080/admin/reload`, `curl -X POST localhost:8090/api/channels/refresh`.
* Izmena naziva/broja/`encrypted`: direktno u `channels.json` + ista dva `curl` poziva; ne menjati `channel_id`/`media_dir`/`manifest`; posle promene `encrypted` ponovo preći na kanal.

### 3.4 Verifikacija (sve prošlo, osim gde je navedeno)
* Middleware build + `ctest` **15/15**; `tests/integration/test_yt_dl.py` **6/6** (pre ABR-a; drugi čet javlja 8/8 posle ABR-a).
* Izolovani E2E (dodavanje kanala): lista 4 → 5 bez restarta i bez prekida gledanja, zap, snimak preko promene kanala, `.keys.json` sa oba kanala, reprodukcija — **9/9**.
* Dodatni kanali (do 10): lista sa ≥ 7 (centriranje REQ-11), omotavanje ↑/↓, dvocifreni broj (12), otvoren dodati kanal, Info Banner, EPG, brz zapping, snimak preko 3 dodata kanala + reprodukcija, uklanjanje kanala dok se snima (SIGNAL LOST, kao prekid mreže) — **17/18**.
* **Poznata ograničenja (korisnik: ne ispravljati, „samo dodajemo kanale”):** (1) uklanjanje kanala **koji se gleda** ostavlja `currentIndex` van liste (UI bez tekućeg kanala, „No Signal”, sledeći ↑ ide na CH2); (2) otvoren kanal postane kriptovan **dok se gleda** → slika stane bez „No Signal” do ponovnog zap-a (middleware uzima `encrypted` samo pri zap-u).
* `test_yt_dl.py` pokreće head-end na **fiksnom 8080** i privremeno menja pravi `headend/channels.json` — **ne pokretati dok radi demo** (vraća fajl u `finally`; provereno istim hash-om).

---

## 4. Specifikacija — trenutno stanje

| Dokument | Verzija | Bitno od 30.11. |
| :--- | :--- | :--- |
| `FR.md` | 2.6 | REQ-26 (Sačuvaj/Odustani, brisanje uz potvrdu), **REQ-48** (osvežavanje liste kanala bez restarta, Sek. 7, Proširenje) |
| `HLR.md` | 3.2 | HLR-02/HLR-08 dopunjeni US-21, UC-09 (i HLR konkretizovan od strane `babic004`) |
| `user_story.md` | 2.5 | US-10 (odbacivanje), **US-21** |
| `use_case.md` | 1.4 | UC-04 A6 (odustajanje), akter „Operater head-end-a”, **UC-09** |
| `TR-SW.md` | 3.0 | TR-SW-02 (GET /api/channels), TR-SW-23 (i REQ-26), TR-SW-24 (ruta + događaj), **TR-SW-29**, Sek. 3.1 (`yt_dl.py`, fiksni profil) |
| `interfaces.md` | 0.3 | `/admin/reload`, Sek. 2.4 (format dodatog kanala), `POST /api/channels/refresh`, SSE `CHANNELS_UPDATED` |
| `architecture_design.md` | 1.1 | `I_WebControlAPI`: nova ruta/događaj |
| `sequence_state_diagrams.md` | 1.2 | SEQ-4 (Odustani), ST-1 (`Potvrda_odbacivanja`, `M` u Settings), ST-2, **SEQ-7** „Dodavanje kanala tokom rada” (Sek. 11) |
| `test_specification.md` | 1.10 | TC-16 korak 3 (M u Settings), TC-26 korak 3 (Odustani), **TC-51** |
| `traceability-matrix.md` | 1.4 | svi novi ID-jevi, pregled pokrivenosti (US 21, UC 9, REQ 48, TR-SW 29, TC 51) |
| `open-questions.md` | 1.9 | 131 pitanje, otvorena samo Q-94, Q-95, Q-96; nove odluke **Q-127** (odbacivanje snimka), **Q-128** (dodavanje tokom rada; alat sme da pozove `refresh`), **Q-129** (GET /api/channels uvek sa head-end-a), **Q-130** (fiksnih 1080p — **prevaziđeno ABR-om**), **Q-131** (zajednički `channels.json` = CH1–CH4) |
| `assumptions.md` | (bez verzije) | A-22 ažuriran (zap) |

**Aktuelna numeracija:** `HLR-01`–`HLR-11`, `REQ-01`–`REQ-48`, `NFR-01`–`NFR-15`, `TR-SW-01`–`TR-SW-29`, `TC-01`–`TC-51`, `US-01`–`US-21`, `UC-01`–`UC-09`, `SEQ-1`–`SEQ-7`, `ST-1`–`ST-3`, `Q-01`–`Q-131`.

**Dijagrami:** izvor `.md` (Mermaid) + `.png` + `.svg` u `specification/diagrams/`; isti Mermaid blok je i u `sequence_state_diagrams.md` — menjati oba. Render: Sek. 8.

**Poznati dug u specifikaciji:**
* Svi TC imaju status `nije izvršeno` — pred odbranu upisati stvarne rezultate i dokaze (merenja iz Sek. 3.4 su dobar dokaz).
* REQ-26 traži poruku „Snimanje završeno. Snimak je sačuvan: `<naziv>`.”, a kod prikazuje „Snimak je sačuvan: `<naziv>`” — uskladiti kod ili spec (nije rađeno).
* `interfaces.md` Sek. 4.1: `REC_STATUS "stopped"` je događaj posle kog MW prelazi u `idle` — pojašnjenje nije upisano (opciono).
* **ABR nije u specifikaciji** (Sek. 6.4).

---

## 5. Pokretanje i okruženje

* Demo: `scripts/run_demo.sh` (sam prevodi middleware ako su izvori noviji; `--window`, `--no-browser`), gašenje `scripts/stop_demo.sh`. Korisnici `user_a`/`pass_a`, `user_b`/`pass_b`.
* Instalirano 01.12.: `python3-venv`, `python3-pip`; u korenu **`.venv`** (u `.gitignore`) sa `yt-dlp 2026.11.23` iz `requirements.txt`. Ceo `scripts/install_deps.sh` traži `sudo apt-get`.
* **Procesi u trenutku pisanja:** demo head-end `8080` (PID 12364), middleware `8090/8091` (PID 12370), oba iz radnog direktorijuma (sa necommit-ovanim ABR izmenama); **zaostali izolovani head-end drugog četa na `18080`** (PID 11415, scratchpad `5ed4a3d1-…`) — može se ugasiti `kill 11415`.
* Mediji na disku (`headend/media/ch1`–`ch5`) su i dalje **jedan kvalitet** (`init-video.mp4`, `video/`).

---

## 6. Adaptive streaming (ABR) — faza 1 (urađeno u drugom četu, grana **`dusko_ABR`**)

### 6.1 Dizajn
* Svaki kanal ima više video kvaliteta (DASH Representations). **Kvalitet bira middleware, ne Shaka**: Shaka čita sa `127.0.0.1:8091` i meri brzinu localhost-a (uvek bi birao 1080p); stvarnu mrežu ka head-end-u vidi samo middleware.
* Planirano: middleware meri propusnost, bira kvalitet, šalje SSE `QUALITY_CHANGED`; Shaka sa `abr.enabled=false` prati preko `selectVariantTrack`; Settings → Video: Auto / 1080p / 720p / 540p / 360p.

### 6.2 Lestvica (`headend/headend_config.json` → `abr_ladder`)
| id | Rezolucija | Ciljni bitrate |
| :--- | :--- | :--- |
| `v1080` | 1920×1080 | 4500k |
| `v720` | 1280×720 | 2500k |
| `v540` | 960×540 | 1400k |
| `v360` | 640×360 | 600k |

Svi: 25 fps, H.264 Main `yuv420p`, GOP 50 (2 s), `-sc_threshold 0` → segmenti poravnati (isti `tfdt`), promena kvaliteta na svakoj granici segmenta. Audio jedan: AAC 48 kHz stereo 128k. 960×540 umesto 854×480 (isti odnos stranica u AdaptationSet-u). Dodato i `bandwidth_kbps: 0` (0 = bez ograničenja).

### 6.3 Izmene
* **Raspored:** `headend/media/<ch>/init-v1080.mp4`, `v1080/00000.m4s` … (isto za v720/v540/v360), `init-audio.mp4`, `audio/…`, `info.json` sa `representations[]{id,width,height,bandwidth,avg_bandwidth,codec,timescale}` i `audio_bandwidth`. URL: `/live/<ch>/init-<id>.mp4`, `/live/<ch>/<id>/<n>.m4s`. **Stari kanal** (`init-video.mp4`, `video/`) automatski je kanal sa jednim kvalitetom `id="video"` i istim URL-ovima.
* `scripts/media_utils.py`: `DEFAULT_ABR_LADDER`, `load_abr_ladder()` (validacija id/dimenzija/odnosa), `build_abr_dash_cmd()` (jedna FFmpeg komanda, `split=N` + `scale`, opcija `copy_top`), `collect_dash_segments()` prima ladder.
* `scripts/prepare_media.py`: cela lestvica u jednom prolazu; već pripremljen kanal se preskače (poruka kaže treba li `--force`).
* `scripts/yt_dl.py`: lestvica iz konfiguracije; MP4 profil = vrh lestvice; enkodiranje sa `-crf 20` prešlo na ciljni bitrate (`-b:v 4500k`, maxrate 1.1×, bufsize 2×); 1080p se kopira, niži kvaliteti se enkodiraju; JSON izlaz ima `representations`.
* `headend/headend.py`: `Channel.representations`, MPD sa svim kvalitetima u jednom video AdaptationSet-u (`init-$RepresentationID$.mp4`, `$RepresentationID$/$Number$.m4s`), rute za id kvaliteta (nepoznat → `404 UNKNOWN_REPRESENTATION`), XOR ključ/`key_id` zavise samo od `n` (isti za sve kvalitete). **`LinkShaper`** simulira link (segmenti u delovima od 16 KB po zadatom kbps; MPD i REST se ne ograničavaju); **`POST /admin/bandwidth {"kbps": N}`**; `/admin/status` dobija `bandwidth_kbps` i `representations`.
* `middleware/src/mw/live_receiver.cpp` (privremeno, do faze 2): parsira MPD (`videoRepresentations`, `manifestWithSingleVideoRep`, …), `Session.videoRepId` = kvalitet sa najvećim bandwidth-om, Shaka dobija MPD samo sa tim kvalitetom; kodeci se čitaju iz izabranog Representation-a (ranije `codecs[0]/[1]`); `fetchSegment` preuzima `<id>/<n>.m4s`.
* `middleware/src/api/local_media_stream.cpp`: rute `/media/live/<ch>/init-(\w+).mp4` i `/media/live/<ch>/(\w+)/(\d+).m4s`.
* `tests/integration/test_yt_dl.py`: provere da svaki kvalitet ima init + sve segmente i da bitrate strogo opada.
* `README.md`: sekcija „Adaptive streaming”.

### 6.4 Šta nije urađeno / sukobi
* **PVR:** snima kvalitet koji MW preuzima (sada uvek najviši); **MPD snimka ima tvrdo upisano 1920×1080 i 4500000** (`middleware/src/mw/pvr_control.cpp` ~653). Plan: nov Period pri promeni kvaliteta + rezolucija/bitrate perioda iz metapodataka.
* **Web/Shaka (`player.js`):** bez izmena.
* **Specifikacija nije ažurirana i sada joj protivreči:** Q-130 („fiksnih 1080p, `--res` uklonjen”), TR-SW Sek. 3.1 i `interfaces.md` Sek. 2.2/2.4 („isti fiksni profil 1920×1080”), TR-SW-13/TR-SW-29 (ujednačen profil), Q-105, REQ-40 (Settings → Video), `claude_context.md` §5 („Resolution kao promena kvaliteta OTT streama” je bila odbačena opcija — sada ABR to uvodi preko Settings → Video, treba zapisati novu odluku). Potrebni novi REQ/TR-SW/TC i sekvenca za ABR.
* **Mediji nisu regenerisani:** za ABR `python3 scripts/prepare_media.py --force` (CH1–CH4) i ponovo dodati ch5: `python3 scripts/yt_dl.py --url "https://www.youtube.com/watch?v=C4w2W0TSK2g" --channel-id ch5 --force --max-duration 180`.
* Verifikacija iz drugog četa: 4 kvaliteta, timescale 12800, kodeci `avc1.4d4028/4d401f/4d401e`, poravnat `tfdt`; izolovani head-end 18080 (MPD, 404 za nepoznat/`../`, 2000 kb/s ≈ 250 KB/s, deljenje linka); MW E2E 18090/18091 (ABR i stari kanal → playing); `ctest` 15/15; `test_yt_dl.py` 8/8; `test_api_flow.py` nije pokrenut.

### 6.5 Pregled faze 1 u ovom četu (01.12.2026. uveče)
* Middleware sa ABR izmenama se prevodi bez upozorenja; `ctest` 15/15; stari raspored kanala radi sa istim URL-ovima; putanje su bezbedne (samo poznati id-jevi, `../` → 404).
* **Snimanje na ABR kanalu radi** (snima se najviši kvalitet), reprodukcija preko middleware-a vraća segment koji `ffprobe` dekodira kao 1920×1080 (drugi čet ovo nije testirao).
* **`/admin/bandwidth` u fazi 1 kvari Live:** middleware uvek uzima 1080p; izmereno na 1500 kb/s → **18 od 30 s „No Signal”** (3000 kb/s i bez ograničenja rade). Ne koristiti na demou dok faza 2 ne uvede izbor kvaliteta; README ga predstavlja kao ABR demo.
* Sitno: MPD ima tvrdo `par="16:9"`; neispravna lestvica jednog kanala obara reload svih kanala; `pvr_control.cpp` tvrdo 1920×1080 (problem tek kad faza 2 menja kvalitet).
* Nevezano za ABR (postojeće): log `rotacija ključa → key_id N` se ponavlja nekoliko puta, jer head-end neko vreme i dalje vraća prethodni ključ kao „trenutni”, pa middleware ponovo traži ključeve — slika se ne kvari, samo suvišni `GET CHANNEL KEY`.
* Zaostali izolovani head-end drugog četa (port 18080, PID 11415, sintetički kanali `abr` i `old`) korišćen je za ove provere; ugasiti sa `kill 11415`.

### 6.6 Faza 2 — urađeno 02.12.2026. (grana `dusko_ABR`, necommit-ovano dok korisnik ne commit-uje)
* **Odluke korisnika (Q-132):** ručni izbor = gornja granica; `Settings → Video → Kvalitet slike` (Auto/1080p/720p/540p/360p) **zamenjuje „Rezoluciju prozora”** (time je poništena odbačena opcija iz `claude_context.md` §5); snima se ono što se gleda (novi Period pri promeni kvaliteta); kvalitet u Info Banner-u (`720p · Auto` / `720p`); pri padu zbog mreže obaveštenje odozdo 3 s „Loša internet konekcija, kvalitet prikaza smanjen” (ne pri rastu, ne pri ručnoj promeni, ne produžava se).
* **Middleware:** nova klasa `mw/abr_controller.{h,cpp}` (EWMA, pad odmah na `min(procena, poslednji uzorak)`, rast jedan nivo posle 3 uzastopna brza uzorka, gornja granica); `live_receiver` — MPD sa svim kvalitetima, keš po (n, kvalitet), init po kvalitetu, nit prati kvalitet plejera ali najviše izabrani, zahtev za višim kvalitetom tokom pada → 404, segment ispred niti se ne preuzima na zahtev, video segment koji nije najniži ima istek 2,5 s, prekinuto preuzimanje je merenje, HTTP greška (503) ne spušta kvalitet; SSE `QUALITY_CHANGED`, `quality` u `ZAP_READY` i `/api/status`; `HttpClient`/`OttClient` istek po zahtevu; `Receiver::applyQualitySetting` (`video.quality`); `Setup` podrazumevano `quality: auto`; PVR period pamti `video_rep/width/height/bandwidth`, MPD snimka više nema tvrdo 1920×1080.
* **Web:** `player.js` (`abr.enabled=false`, početni kvalitet preko **`abr.restrictions`** — globalni `restrictions` u Shaka 5.3.6 trajno izbacuje ostale kvalitete!, `setVideoHeight` → `selectVariantTrack(…, false)`, pamti traženi kvalitet tokom učitavanja), `main.js` (`QUALITY_CHANGED`, uklonjena promena veličine prozora), `live.js` (kvalitet u banner-u), `settings.js`, `ui.js` (`notice()`), `index.html` (`#notice`), `app.css`. Head-end: `par` u MPD-u se računa.
* **Provera:** `ctest` **24/24** (9 novih `tests/test_abr.cpp`); izolovani E2E **19/19** (1080p → 360p za 3,5 s bez „No Signal”, oporavak do 1080p, ručnih 720p kao granica, Settings, banner, obaveštenje, snimak 1080p → 360p → 540p i reprodukcija svih delova, stari kanal, bez JS i Shaka grešaka); pogrešan ključ i prekid mreže kao ranije; zap crni ekran medijana 288 ms (pre ABR-a 253 ms).
* **Specifikacija:** REQ-49 (novo), REQ-40, REQ-14, US-22, UC-02 A-Q1–A-Q3, UC-08, TR-SW-30 (novo), TR-SW-03/13/24/29 i Sek. 3.1, `interfaces.md` (lestvica, `/admin/bandwidth`, `QUALITY_CHANGED`, `ZAP_READY.quality`, `GET /api/status`, period snimka), SEQ-8 (novo) i ST-2, TC-52–TC-54, matrica, Q-130 (revidirano), Q-132.
* **Za demo na pravim kanalima:** `python3 scripts/prepare_media.py --force` (internet, nekoliko minuta) i ponovo dodati ch5 sa `--force`.

### 6.7 Sledeći koraci ABR-a
1. ~~Middleware `AbrController`~~ (urađeno, 6.6): EWMA propusnosti; pad odmah ako je procena < ~0,9× trenutnog bitrate-a ili segment stiže sporije od ~1,6 s; rast oprezno (rezerva ~1,3×, nekoliko stabilnih segmenata). Keš po (n, kvalitet), lokalni MPD sa svim kvalitetima, SSE `QUALITY_CHANGED`.
2. Web: Shaka `abr.enabled=false` + `selectVariantTrack` na događaj; Info Banner prikazuje kvalitet; Settings → Video: Auto ili ručno.
3. PVR: nov Period pri promeni kvaliteta; MPD snimka po periodu.
4. Specifikacija (Sek. 6.4) i testovi: `test_abr.cpp`, E2E sa `/admin/bandwidth`; ponovo izmeriti zap (Sek. 3.1) — ABR ne sme da pokvari crni ekran pri zap-u.

---

## 7. Otvoreno i plan do odbrane (03.12.2026.)

1. **ABR** se razvija na grani `dusko_ABR`; u `main`/demo za odbranu ulazi samo ako faze 2–3 budu gotove i proverene (rizik: dva dana do odbrane).
2. **Pull Request `dusko_grana` → `main`** (Siniša da pregleda izmene svog koda: ch5/ch6, `--res`).
3. Specifikacija za ABR (ako ulazi u demo).
4. Izvršiti TC koji pokrivaju demo i upisati statuse i dokaze; 5 slajdova; demo scenario iz `test_specification.md` Sek. 4.
5. Otvorena pitanja: Q-94 (računar na odbrani), Q-95 (podela modula), Q-96 (struktura repoa).
6. Nepregledane grane: `nikola_grana`, `docs/user_story`.

---

## 8. Tehnike koje su se pokazale (za sledeći čet)

* **Izolovana instanca** (ne dira demo): kopija `config/receiver.json` sa drugim portovima (`api_port`, `media_port`), `headend_url` i `paths.data_root` u scratchpad; u istom folderu simlinkovi `web/` i `assets/` (middleware računa `repoRoot` kao roditelj foldera konfiguracije). Za head-end: kopija `headend.py`, `users.json`, `channels.json`, `headend_config.json` sa drugim `port`, `media/` kao simlinkovi na `headend/media/chN`. Middleware prevesti u scratchpad (`cmake -S middleware -B <scratch>/build -G Ninja`).
* **Poređenje verzija:** `git worktree add --detach <scratch>/x <commit>` + poseban build; posle `git worktree remove --force`.
* **Merenje zap-a:** puppeteer-core iz `tests/e2e/node_modules` (`createRequire`), Chrome `/usr/bin/google-chrome` headless, `--autoplay-policy=no-user-gesture-required`; omotati `o03.player.load` da beleži vreme, `video.requestVideoFrameCallback` za prvi frejm. `window.o03` je instanca aplikacije.
* **Mermaid render:** `mmdc -p pp.json` gde je `pp.json = {"executablePath":"/usr/bin/google-chrome","args":["--no-sandbox"]}`; SVG sa `--no-font-embed`, PNG sa `--size <najveća dimenzija starog PNG-a>`. **`;` u Mermaid porukama/napomenama prekida parser.** Posle rendera pogledati sliku.
* **Izmene specifikacije:** Python skripta sa listom (stari tekst, novi tekst, očekivan broj pojavljivanja) koja ništa ne upisuje ako ijedna zamena promaši.
* Pre `run_demo.sh` posle izmene middleware-a nije potrebno ručno prevođenje.

---

## 9. Produženje zakazanog snimanja pred kraj (02.12.2026., grana `dusko_zakazivanje` od `dusko_ABR`)

* **Zahtev korisnika:** zakazano snimanje (npr. utakmica) — korisnik dođe tokom snimanja; ako ode u produžetke, pred kraj može da pomeri vreme kraja.
* **Odluke (Q-133):** 60 s pre kraja dijalog „Zakazano snimanje ističe za minut” sa odbrojavanjem; brzi izbori `+15/+30/+60 min` (← →) i polje za tačno vreme `HH:MM` (↓); `ENTER` produžava, `ESC`/isteklo odbrojavanje = kraj u zakazano vreme; upozorenje se ponavlja pred novi kraj (više produženja); **preklapanje sa sledećim zakazanim terminom se odbija uz poruku**; upozorenje se ne prikazuje ako je zakazani snimak ručno zaustavljen.
* **Kod:** `mw/reminder.{h,cpp}` (`endReminded`, SSE `SCHEDULE_END_REMINDER`, `Reminder::extend`, callback „da li snimak još traje”), `mw/receiver.{h,cpp}` (`scheduleExtend`), `api/web_control_api.cpp` (`POST /api/schedule/{id}/extend`), `web/js/screens/dialogs.js` (`ExtendDialog`), `main.js`, `model.js`, `app.css`.
* **Provera:** `ctest` 24/24; izolovani E2E u stvarnom vremenu 13/13 (upozorenje 60 s pre kraja, +30 odbijeno zbog preklapanja, tačno vreme prihvaćeno, snimanje traje posle prvobitnog kraja, upozorenje ponovo pred novi kraj, ESC → kraj tačno u novo vreme). Napomena: „Pređi” u upozorenju pred početak pokreće snimanje odmah (REQ-46).
* **Specifikacija:** REQ-50, US-20, UC-05 (korak 5, A5), TR-SW-24/28, `interfaces.md` (ruta + SSE), SEQ-6 i ST-1 (sa slikama), TC-55, matrica (REQ 50, TC 55), Q-133.

## 10. Zakazivanje za sutra i preko ponoći (02.12.2026., ista grana `dusko_zakazivanje`)

* **Uzrok:** samo Web UI forma (`web/js/screens/settings.js`): datum je morao biti tačno `DD.MM.YYYY` (`03.12.2026.` sa tačkom → greška), a kraj je uvek bio istog dana kao početak (`23:00`–`01:00` → „Kraj mora biti posle početka”). Middleware je ispravan (API sa punim datumima je radio).
* **Ispravka:** `parseDateInput` (`DD.MM.YYYY[.]`, `D.M[.]`, `danas`, `sutra`, provera nepostojećih datuma, prošli `D.M.` → sledeća godina), `scheduleRange` (kraj pre početka → sledeći dan, isti → greška), `rangeText` u potvrdi i listi (`02.12. 23:00 – 03.12. 01:00`).
* **Provera:** 16/16 provera logike (uklj. 31.12. → 01.01., 31.02. nevažeći); forma u pregledaču: 5 načina za sutra/preko ponoći zakazano, `22:00–22:00` odbijeno, lista i `GET /api/schedule` tačni.
* **Specifikacija:** REQ-43, UC-05 korak 1, TC-43 korak 3, Q-134.

## 11. Upozorenje „malo prostora” (02.12.2026., ista grana)

* **Odluka korisnika (Q-135):** samo upozorenje kada oprezna procena preostalog snimanja (1080p, kao u Podešavanjima) padne ispod 60 min — jednom po snimku; ostale uočene rupe korisnik nije tražio da se rešavaju (npr. zakazano snimanje koje ne može da počne zbog prostora se samo loguje, bez obaveštenja; produženje ne proverava prostor).
* **Kod:** `util/config.{h,cpp}` + `config/receiver.json` (`storage.warn_free_minutes: 60`), `mw/pvr_control.{h,cpp}` (`spaceWarned_`, SSE `REC_SPACE_LOW`), `web/js/main.js` (poruka 6 s).
* **Provera:** izolovano (prag podignut da procena bude ~30 / ~120 min): pri ~29 min jedna poruka „Malo prostora za snimanje: ostalo još oko 29 min” odmah po početku, pri ~119 min ništa; `ctest` 24/24.
* **Uočeno, nije menjano:** tekstovi poruka o prostoru u kodu i u REQ-24 se razlikuju („Nema dovoljno prostora (potrebno najmanje 500 MB)” / „Nedovoljno prostora za snimanje”).

## 12. Produženje bilo kada tokom zakazanog snimanja (02.12.2026., ista grana)

* *Zakazana snimanja*: termin u toku označen `● snima se`; `ENTER` → `ExtendDialog` u režimu `manual` (naslov „Produži zakazano snimanje”, bez odbrojavanja, `ESC` = nazad, posle uspeha lista se osvežava); budući termini — `ENTER` i dalje otkazuje. Middleware nije menjan (`extend` je i ranije radio u bilo kom trenutku i ponovo naoružava upozorenje pred novi kraj).
* **Provera:** izolovani E2E 10/10. **Specifikacija:** REQ-44, REQ-50, UC-05 A5, TC-55 korak 5, Q-133 (dopuna).

## 13. Ispravke po pregledu kolege (02.12.2026., grana `dusko_ABR`)

Kolega je kroz svoj AI pregledao kod i našao 5 tačnih problema; svi ispravljeni:
1. Oznaka „Auto” u Banner-u se nije menjala kada ručni izbor ne menja nivo → `AbrController` pri promeni granice uvek vraća `Reason::Manual`, a `applyDecision` tada šalje `QUALITY_CHANGED` i bez prelaska.
2. `SIGNAL_RESTORED` nije nosio `quality` (kanal pokrenut tokom prekida → UI bez kvaliteta) → dodat `quality`, UI ga preuzima.
3. Prvi istek bez bajtova pre ikakvog merenja nije spuštao kvalitet → bez procene, „presporo” spušta jedan nivo.
4. `zapTo`/`showLogin` nisu brisali `state.quality` → brišu.
5. Head-end je ispisivao traceback pri prekinutom preuzimanju → `send_bytes` hvata `BrokenPipeError`/`ConnectionResetError`.

6. (Primetio korisnik) Pri pokretanju demoa ~0,5 s „No Signal” pre prve slike: head-end je tek pokrenut, live ivica 0–1, pa je middleware tražio segment „ivica − 3” < 0 (404) i posle 5 s proglasio „No Signal” → `live_receiver.cpp`: broj segmenta nikad ispod 0 (start, povratak posle prekida i pogrešnog ključa). Pri startu: prva slika posle 0,52 s umesto 6,0 s, bez „No Signal” (3/3 pokretanja).

**Provera:** `ctest` 26/26 (2 nova testa), ciljani E2E 5/5, ABR E2E 19/19, 0 traceback-a. **Specifikacija:** TR-SW-30, `interfaces.md` (`SIGNAL_RESTORED.quality`).

# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Ugovori interfejsa, formati, portovi i konfiguracija (*Interfaces & Configuration*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 0.7

---

## 1. Svrha i status

Dokument je **jedinstveni ugovor** između tri dela sistema — head-end (Python), C++ middleware i Web UI — i pišu se prema njemu UML sekvence i kod. Sadrži:
- odluke tima;
- odluke koje je tim prepustio dizajnu: Q-10, Q-12, Q-13, Q-44, Q-47 i, od 30.11.2026, sva ostala otvorena pitanja koja nisu bila na timu.

Svaka odluka je označena oznakom pitanja iz [`open-questions.md`](../open-questions.md). Dopunjuje [TR-SW.md](./TR-SW.md) i [architecture_design.md](./architecture_design.md).

**Opšta pravila JSON-a:**
- polja su u `snake_case`;
- vremena su u ISO 8601 sa lokalnom vremenskom zonom (npr. `2026-12-03T10:15:00+01:00`);
- ključevi su u hex formatu (mala slova);
- greška ima oblik `{"error": {"code": "STRING_KOD", "message": "Tekst za korisnika"}}` uz odgovarajući HTTP status.

---

## 2. Head-end (simulirani OTT MW + DASH server)

**Tehnologija (Q-05, Q-07):** Python 3, isključivo standardna biblioteka (`http.server.ThreadingHTTPServer`, `hmac`, `hashlib`, `json`, `os.urandom`), bez dodatnih paketa. Radi na **istom računaru** kao prijemnik (Q-08), na `http://127.0.0.1:8080`.

### 2.1 REST API (`/api/v1/`)

| Operacija | Metoda i putanja | Auth | Odgovor `200` | Greške |
| :--- | :--- | :--- | :--- | :--- |
| `LOG IN` | `POST /api/v1/auth/login` telo `{"username","password"}` | — | `{"token": "<64 hex>"}` | `401 INVALID_CREDENTIALS` |
| `LOG OUT` | `POST /api/v1/auth/logout` | token | `{}` — prijemnik ga **ne poziva** (Q-15) | `401` |
| `GET SERVICES` | `GET /api/v1/services` | token | vidi ispod (Q-17) | `401 INVALID_TOKEN` |
| `GET EPG` | `GET /api/v1/epg` | token | vidi ispod — **svi kanali, 24 h** (Q-30) | `401` |
| `GET CHANNEL KEY` | `GET /api/v1/channels/{channel_id}/key` | token | vidi ispod — **trenutni i sledeći** (Q-27) | `401`, `404 UNKNOWN_CHANNEL`, `409 NOT_ENCRYPTED` (CH4) |

**`GET SERVICES`** (Q-17): broj kanala za numerički unos je polje `number` iz `channels.json`.

```json
{ "channels": [
  { "channel_id": "ch1", "number": 1, "name": "Kaltura 1",
    "manifest": "/live/ch1/manifest.mpd", "encrypted": true },
  { "channel_id": "ch4", "number": 4, "name": "Vodobox",
    "manifest": "/live/ch4/manifest.mpd", "encrypted": false } ] }
```

**`GET EPG`** (Q-30, Q-115): blokovi od 15 min, od početka tekućeg bloka do +24 h.

```json
{ "generated_at": "2026-12-03T10:07:12+01:00",
  "channels": [ { "channel_id": "ch1", "events": [
    { "title": "Kaltura 1 — blok 10:00", "start": "2026-12-03T10:00:00+01:00", "end": "2026-12-03T10:15:00+01:00" } ] } ] }
```

**`GET CHANNEL KEY`** (Q-27, Q-28):

```json
{ "channel_id": "ch1",
  "current": { "key_id": 17, "key_hex": "00112233445566778899aabbccddeeff" },
  "next":    { "key_id": 18, "key_hex": "ffeeddccbbaa99887766554433221100" } }
```

### 2.2 Mediji (`/live/`) i šifrovanje

| Stavka | Odluka |
| :--- | :--- |
| Putanje | `GET /live/{ch}/manifest.mpd`, `GET /live/{ch}/init-video.mp4`, `GET /live/{ch}/init-audio.mp4`, `GET /live/{ch}/video/{n}.m4s`, `GET /live/{ch}/audio/{n}.m4s`; `{n}` je rastući globalni indeks segmenta |
| Trake | **Odvojene video i audio trake**, poravnati segmenti od 2 s, isti `{n}` za isti vremenski isečak (AD-08, Q-54) |
| Petlja | Indeks izvornog segmenta = `n mod N` (N = broj pripremljenih segmenata); MPD je **dinamički klizni** manifest sa prozorom od 5 segmenata (Q-20, Q-109) |
| Rotacija ključa | Na svakih **8 segmenata = 16 s**, uvek na granici segmenta; `key_id = floor(n / 8) + 1` po kanalu (Q-22, Q-26) |
| Generisanje ključa | `os.urandom(16)` pri prvoj upotrebi novog `key_id`; head-end pamti ključeve dok su segmenti dostupni u prozoru (Q-26) |
| Šifrovanje | **U letu**, pri isporuci segmenta (Q-23); XOR nad **svim bajtovima** `.m4s` fajla (uključujući `moof`); `init-*.mp4` se ne šifruje (Q-24) |
| Bajt-pozicija ključa | `out[i] = in[i] XOR key[i mod 16]`, `i` kreće od 0 za **svaki** segment (Q-25) |
| Zaglavlje | `X-Key-Id: <key_id>` na svakom segmentu CH1–CH3; CH4 šalje `X-Key-Id: 0` |
| Format | MPEG-DASH, fMP4/CMAF; **ABR lestvica** `v1080` 1920×1080 / `v720` 1280×720 / `v540` 960×540 / `v360` 640×360 (ciljno 4500/2500/1400/600 kb/s, `abr_ladder` u `headend_config.json`), 25 fps, H.264 Main, zatvoreni GOP 2 s, poravnati segmenti, jedan audio AAC-LC 48 kHz stereo (Q-79/Q-123/Q-130). Putanje: `/live/<ch>/init-<kvalitet>.mp4`, `/live/<ch>/<kvalitet>/<n>.m4s`, `/live/<ch>/init-audio.mp4`, `/live/<ch>/audio/<n>.m4s`; kanal pripremljen pre ABR-a ima jedan kvalitet `video` (`init-video.mp4`, `video/<n>.m4s`); nepoznat kvalitet → `404 UNKNOWN_REPRESENTATION`. CH1–CH3 se pri pripremi **uvećavaju** (izvori: 1024×576, 480×352, 416×234; CH2 uz bočne crne trake zbog odnosa stranica); CH4 se smanjuje sa 4K |

### 2.3 Admin endpointi (samo za demo i testove)

| Metoda i putanja | Telo | Efekat |
| :--- | :--- | :--- |
| `POST /admin/corrupt-key` | `{"enabled": true, "channel_id": "ch1"}` (`channel_id` opcioni) | `GET CHANNEL KEY` vraća pogrešne `current` i `next` (Q-117) |
| `POST /admin/outage` | `{"enabled": true}` | Head-end odgovara `503` na sve `/api/v1/` i `/live/` zahteve — **simulacija prekida mreže** bez `sudo`/`iptables` (Q-09) |
| `POST /admin/bandwidth` | `{"kbps": 1500}` (`0` ili `null` = bez ograničenja) | Simulira propusnost linka head-end → prijemnik: svi init i medijski segmenti dele zadati kb/s (MPD i REST API se ne ograničavaju) — demonstracija *adaptive streaming*-a (Q-132); `GET /admin/status` vraća `bandwidth_kbps` i kvalitete po kanalu |
| `POST /admin/reload` | — | Ponovo učitava `channels.json` bez prekida postojećih kanala i ključeva; odgovor `{"reloaded": true, "channels": [...], "missing": [...]}` (`missing` = kanali bez pripremljenih medija). Isto radi signal `SIGHUP`, a head-end i sam proverava izmenu `channels.json` pri `GET SERVICES`, `GET EPG`, ključu i medijima (Q-128) |

### 2.4 Dodavanje kanala tokom rada (`scripts/yt_dl.py`, Q-128–Q-131)

Alat upisuje medije u `headend/media/<channel_id>/` (isti raspored kao CH1–CH4: `init-<kvalitet>.mp4` i `<kvalitet>/NNNNN.m4s` za svaki kvalitet ABR lestvice, `init-audio.mp4`, `audio/NNNNN.m4s`, `info.json` sa listom `representations`) i dodaje unos u `channels.json`:

```json
{ "channel_id": "ch5", "number": 5, "name": "Naziv", "type": "youtube", "encrypted": true,
  "source": "https://www.youtube.com/watch?v=...", "mp4_file": "headend/media/ch5/naziv_ID.mp4",
  "media_dir": "headend/media/ch5", "manifest": "/live/ch5/manifest.mpd" }
```

* **Profil:** ista ABR lestvica kao CH1–CH4 (Sek. 2.2); najviši kvalitet je MP4 profil kanala (1920×1080, kopira se), niži se enkodiraju iz njega (Q-130).
* **`headend_config.json`:** novi ključevi `media_dir` (podrazumevano `media`), `channels_file` (`channels.json`) i `segment_seconds` (`2`). `segment_seconds` mora ostati `2`, jer middleware računa sa segmentima od 2 s.
* **Git:** `headend/media/` nije u repozitorijumu, pa zajednički `channels.json` sadrži samo CH1–CH4; dodati kanali postoje samo na računaru na kom su napravljeni (Q-131).
* Posle upisa alat poziva `POST /admin/reload` i `POST /api/channels/refresh` na prijemniku (Sek. 4, `TR-SW-29`); neuspeh drugog poziva nije greška — prijemnik kanal dobija pri sledećem `GET /api/channels` (Q-129).

---

## 3. Deterministički token (Q-12, Q-13, Q-14, Q-16)

* `token = hex( HMAC-SHA256( SERVER_SECRET, username + ":" + password ) )` — 64 hex znaka. Deterministički: isti kredencijali uvek daju isti token. Jednosmerno: iz tokena se ne dobijaju kredencijali.
* Head-end čuva `users.json` u obliku `username → token`, bez lozinki. Nalozi: `user_a`/`pass_a`, `user_b`/`pass_b` (Q-16).
* Slanje: `Authorization: Bearer <token>`.
* Token **ne ističe** (Q-14). Nevažeći token za test se dobija izmenom fajla tokena na disku prijemnika (`TC-02`).

---

## 4. Lokalni middleware: biblioteka, portovi i REST API

**Biblioteka (Q-42):** **`cpp-httplib`** iz Ubuntu repozitorijuma (`libcpp-httplib-dev`) za REST, događaje i medije. Klijentski pozivi ka head-end-u idu preko `libcurl`, JSON preko `nlohmann-json3-dev`. Proverili smo 30.11.2026: prevođenje i rad REST-a, SSE-a i medijskog porta sa CORS zaglavljem su potvrđeni (Ubuntu 26.04, `cpp-httplib` 0.26; Ubuntu paket se linkuje sa `-lcpp-httplib`).

**Događaji MW → UI: Server-Sent Events (SSE)** umesto WebSocket-a. Svi događaji idu samo u jednom smeru (middleware → UI); `cpp-httplib` nema WebSocket, a SSE radi preko običnog HTTP-a. U pregledaču se koriste ugrađeni `EventSource` i automatsko ponovno povezivanje.

**Unit testovi (Q-43):** GoogleTest (`libgtest-dev`) + CTest. **CMake:** `cpp-httplib` se uključuje preko `pkg_check_modules(HTTPLIB REQUIRED IMPORTED_TARGET cpp-httplib)`, jer Ubuntu paket nema CMake config; `find_package(CURL)`, `find_package(nlohmann_json)`, `find_package(GTest)` rade direktno.

| Port | Namena |
| :--- | :--- |
| `127.0.0.1:8090` | `/` statički Web UI · `/api/…` REST · `/api/events` SSE |
| `127.0.0.1:8091` | `/media/live/{ch}/…` i `/media/playback/{recording_id}/…` (dešifrovani MPD i segmenti); CORS `http://127.0.0.1:8090` |

**`request_id` (Q-46):** dodeljuje ga **UI** (rastući brojač u Model sloju po pokretanju UI-ja). Šalje se u svakoj komandi koja menja stanje. Middleware ga vraća u odgovoru i u SSE događajima koji su posledica te komande. Middleware otkazuje zahteve sa manjim `request_id` istog tipa, a UI odbacuje zastarele odgovore.

| Komanda | Metoda i putanja | Telo zahteva | Odgovor |
| :--- | :--- | :--- | :--- |
| Prijava | `POST /api/auth/login` | `{"username","password"}` | `200 {"user":"user_a"}` · `401 INVALID_CREDENTIALS` · `503 NO_SIGNAL` |
| Stanje sesije | `GET /api/session` | — | `200 {"logged_in": true, "user": "user_a", "online": true}` |
| Stanje prijemnika | `GET /api/status` | — | `200 {"live": {"channel_id","state","manifest","quality":{…}}, "recording": {…}}` — `quality` kao u `QUALITY_CHANGED` |
| Odjava | `POST /api/auth/logout` | `{"save_active_recording": true}` | `200 {}` |
| Kanali | `GET /api/channels` | — | `200 {"channels": [...], "from_cache": false}` — dok je korisnik prijavljen, lista se pri svakom pozivu ponovo preuzima sa head-end-a, a pri mrežnoj grešci vraća iz keša (Q-129) |
| Osvežavanje kanala | `POST /api/channels/refresh` | — | `200 {"channels": [...], "from_cache": false}` → SSE `CHANNELS_UPDATED` · `401 NOT_LOGGED_IN` (Q-128) |
| Zap | `POST /api/zap` | `{"request_id": 12, "channel_id": "ch2"}` | `202 {"request_id": 12}` → SSE `ZAP_READY` |
| EPG | `GET /api/epg?channel_id=ch1` | — | `200 {"channel_id","available","now":{...},"next":{...},"events":[...]}` |
| Snimanje | `POST /api/record/start` · `/pause` · `/resume` · `/stop` | `{"request_id": n}` | `202` → SSE `REC_STATUS` |
| Čuvanje | `POST /api/record/save` | `{"recording_id","name","location"}` | `200` · `409 NAME_EXISTS` · `400 EXTERNAL_PATH` |
| Snimci | `GET /api/recordings` | — | `200 {"recordings":[{"recording_id","name","channel","program","start","duration_s","status"}]}` |
| Play | `POST /api/recordings/{id}/play` | `{"request_id": n}` | `200 {"manifest": "http://127.0.0.1:8091/media/playback/{id}/manifest.mpd"}` · `409 RECORDING_ACTIVE` |
| Copy | `POST /api/recordings/{id}/copy` | `{"request_id","name","location"}` | `202` → SSE `OP_DONE` · `400 EXTERNAL_PATH` · `409 NAME_EXISTS` · `507 LOW_SPACE` |
| Cut | `POST /api/recordings/{id}/cut` | `{"request_id","side":"start"/"end","seconds"}` | `202` → SSE `OP_DONE {"new_duration_s"}` · `400 INVALID_CUT` |
| Delete | `DELETE /api/recordings/{id}` | — | `200` · `409 RECORDING_ACTIVE` |
| Podešavanja | `GET /api/settings` · `PUT /api/settings` | ceo objekat podešavanja | `200` |
| Zakazivanje | `GET /api/schedule` · `POST /api/schedule` · `DELETE /api/schedule/{id}` | `{"channel_id","start","end","name","location"}` | `201` · `400 SCHEDULE_INVALID` sa razlogom |
| Produženje termina | `POST /api/schedule/{id}/extend` | `{"end": "2026-12-03T22:15"}` (lokalno vreme) | `200` termin sa novim `end` · `400 SCHEDULE_INVALID` (nije posle sadašnjeg kraja, preklapanje) · `409 NOT_RECORDING` (snimanje je završeno) — `REQ-50` |

### 4.1 SSE događaji (`GET /api/events`)

Format: `event: <IME>` + `data: <JSON>`.

| Događaj | `data` |
| :--- | :--- |
| `ZAP_READY` | `{"request_id","channel_id","manifest":"http://127.0.0.1:8091/media/live/ch2/manifest.mpd","quality":{…}}` — `quality` kao kod `QUALITY_CHANGED` (početni kvalitet) |
| `SIGNAL_LOST` | `{"channel_id","reason":"network"/"wrong_key"}` |
| `SIGNAL_RESTORED` | `{"channel_id","manifest","quality":{…}}` — `quality` kao u `QUALITY_CHANGED` (potreban kada je kanal pokrenut tokom prekida, pa `ZAP_READY` nije poslat); prvi segment uspešno dešifrovan i potpis prepoznat (Q-34) |
| `KEY_ERROR` | `{"recording_id","code":"ERR_KEY_MISSING"/"ERR_KEY_INVALID"}` |
| `REC_STATUS` | `{"state":"recording"/"paused"/"stopped","recording_id","name"}` |
| `REC_DISK_LOW` | `{"free_mb"}` |
| `REC_SPACE_LOW` | `{"free_mb","free_minutes"}` — tokom snimanja procena preostalog snimanja pala je ispod `storage.warn_free_minutes`; jednom po snimku, UI prikazuje „Malo prostora za snimanje: ostalo još oko N min” (Q-135) |
| `OP_DONE` / `OP_FAILED` | `{"request_id","op","recording_id", ...}` |
| `SCHEDULE_REMINDER` | `{"schedule_id","channel_id","start","seconds_left":60}` |
| `SCHEDULE_END_REMINDER` | `{"schedule_id","channel_id","channel_name","name","end","seconds_left":60}` — 60 s pre kraja termina koji se snima; UI prikazuje dijalog „Zakazano snimanje ističe za minut” sa produženjem (`REQ-50`) |
| `CHANNELS_UPDATED` | `{"channels": [...], "from_cache": false}` — nova lista kanala posle `POST /api/channels/refresh`; UI zadržava tekući kanal (`TR-SW-29`) |
| `QUALITY_CHANGED` | `{"channel_id","rep_id":"v720","width":1280,"height":720,"label":"720p","reason":"network"/"recovered"/"manual","auto":true,"cap_height":0,"estimate_kbps","levels":[1080,720,540,360]}` — middleware je promenio kvalitet Live-a; UI prelazi na isti kvalitet, a za `reason = network` uz pad prikazuje obaveštenje 3 s (`TR-SW-30`) |

---

## 5. Signal, oporavak i snimanje bez signala

| Situacija | Ponašanje | Izvor |
| :--- | :--- | :--- |
| Nema validnog segmenta > 5 s | `SIGNAL_LOST{reason:"network"}` → „No Signal” | `REQ-06` |
| Pogrešan ključ (provera `moof`/`mdat` ne prolazi) | `SIGNAL_LOST{reason:"wrong_key"}` → „No Signal” | Q-107 |
| Ponovni pokušaj | Mreža: na **0,5 s**; pogrešan ključ: `GET CHANNEL KEY` na **2 s** | Q-33, Q-116 |
| Kraj „No Signal” | `SIGNAL_RESTORED` | Q-34 |
| Povratak | Uvek **live**: nastavlja se od poslednjeg pristiglog ispravno dešifrovanog segmenta, nedešifrovani se preskaču | Q-108 |
| Promena kanala tokom „No Signal” | Dozvoljena | Q-37 |
| `GET CHANNEL KEY` ne uspe pri promeni kanala tokom snimanja | Isto kao „No Signal” | Q-36 |
| **Snimanje dok je „No Signal” (iz bilo kog razloga)** | Snimanje se ne prekida; na pozicije bez signala upisuje se **„SIGNAL LOST” segment** (Sek. 5.1), a u `.keys.json` unos sa `key_id = 0` i `key_hex` = 32 nule. XOR sa nultim ključem ne menja bajtove, pa je slate na disku čitljiv bez ključa. To ne narušava `NFR-06`, jer slate nije zaštićeni program. | Q-35, Q-124 |
| Povratak signala tokom snimanja | Nastavlja se u isti snimak, sa novim unosom u `.keys.json` | Q-116 |
| Internet head-end-a se vrati (pass-through kanal) | Automatski oporavak, isti mehanizam od 0,5 s | Q-119 |

### 5.1 „SIGNAL LOST” segment (Q-125)

* OSD sloj se ne snima: snima se tok podataka, a OSD se iscrtava u pregledaču. Zato middleware upisuje poseban **„SIGNAL LOST” segment**.
* Sadržaj: 2 s videa 1920×1080, 25 fps, H.264 Main (crna podloga i beli tekst „SIGNAL LOST”) + 2 s AAC tišine, 48 kHz stereo. Fajlovi: `init-video.mp4`, `init-audio.mp4`, `video.m4s`, `audio.m4s`.
* Priprema: jednokratno skriptom [`scripts/make_signal_lost.sh`](../scripts/make_signal_lost.sh) (`FFmpeg`); fajlovi idu u `assets/signal_lost/` pored middleware-a.
* Upis: za svaki segment od 2 s bez signala middleware upisuje kopiju slate segmenta i ažurira `tfdt` (*baseMediaDecodeTime*) i `mfhd` (*sequence_number*), da vremenska osa bude rastuća. Svaki interval bez signala je **zaseban Period** u MPD-u snimka (AD-04), sa slate `init-*.mp4`.

---

## 6. Format snimka (AD-04, AD-08 — usvojeno; Q-53, Q-54, Q-57, Q-58, Q-122)

```text
<data_root>/recordings/<naziv>/            # npr. 2026:12:03_10:15_Kaltura_1/
  recording.json                            # metapodaci + indeks segmenata i perioda
  p000/init-video.mp4  p000/init-audio.mp4  # Period 0 (kanal/blok)
  p000/video/000000.m4s  p000/audio/000000.m4s  ...
  p001/...                                  # novi Period: promena kanala, nastavak posle pauze, „SIGNAL LOST”, promena kvaliteta slike
<data_root>/sys_mem/keys/<recording_id>.keys.json
```

* `recording_id` = `rec-<unix_ms>` (Q-57).
* Period u `recording.json` pamti i svoj video kvalitet: `video_rep`, `width`, `height`, `bandwidth` (adaptive streaming, Q-132); stari snimci bez tih polja su 1920×1080. MPD snimka opisuje svaki Period u njegovom kvalitetu.
* Naziv: `YYYY:MM:DD_HH:MM_<CHANNEL>`, gde je `<CHANNEL>` naziv kanala sa razmacima zamenjenim sa `_` i samo znakovima `[A-Za-z0-9_-]` (Q-58).
* Kolizija naziva: podrazumevani naziv dobija sufiks `_2`, `_3`, …; ako korisnik u dijalogu (čuvanje, Copy) unese postojeći naziv, prijemnik prikazuje „Naziv već postoji” i dijalog ostaje otvoren (Q-59).
* `segment_start`/`segment_end` u `.keys.json` su indeksi segmenata **unutar snimka**, isti za video i audio.
* Negativni `key_id` lokalnih ključeva broje se **u okviru jednog snimka** (`-1`, `-2`, … po `.keys.json`). Copy klonira tabelu, a Cut zadržava vrednosti (Q-122).

```json
{ "recording_id": "rec-1764756900000", "owner": "user_a", "algorithm": "XOR-128",
  "entries": [
    { "segment_start": 0,  "segment_end": 7,  "channel_id": "ch1", "key_id": 17, "key_hex": "0011…eeff" },
    { "segment_start": 8,  "segment_end": 10, "channel_id": "ch1", "key_id": 0,  "key_hex": "0000…0000" },
    { "segment_start": 11, "segment_end": 20, "channel_id": "ch4", "key_id": -1, "key_hex": "a1b2…9f00" } ] }
```

---

## 7. Konfiguracioni fajl prijemnika (Q-44, Q-47)

Sve putanje, portovi i vremenske konstante middleware-a nalaze se u **jednom fajlu: [`config/receiver.json`](../config/receiver.json)**. Putanje su relativne u odnosu na `data_root` (`~/.local/share/o03-receiver`), pa snimci i ključevi ne ulaze u Git.

| Ključ | Podrazumevano | Sadržaj |
| :--- | :--- | :--- |
| `paths.recordings` | `recordings/` | Podrazumevana interna lokacija snimaka |
| `paths.sys_mem_keys` | `sys_mem/keys/` | Simulirana sistemska memorija (`0700`) |
| `paths.session_token` | `state/session.token` | Token (`0600`) (Q-92) |
| `paths.settings` | `state/settings.json` | Podešavanja, poslednji kanal, jačina, Mute (Q-87) |
| `paths.channel_cache` | `state/channels_cache.json` | Keš liste kanala (30 min) |
| `paths.schedule` | `state/schedule.json` | Zakazana snimanja |
| `paths.logs` | `logs/` | `mw.log` (Q-48) |
| `storage.min_free_mb` | `500` | Prag ispod kog se snimanje ne pokreće / zaustavlja (`REQ-24`) |
| `storage.warn_free_minutes` | `60` | Upozorenje kada procena preostalog snimanja padne ispod ovoliko minuta (Q-135) |

**Interna lokacija (Q-60, Q-61):** svaka putanja čiji `realpath` leži **unutar `data_root`**. Sve van njega (uključujući `/media`, `/run/media`, `/mnt`) smatra se eksternom i odbija se sa `400 EXTERNAL_PATH`. U dijalozima korisnik kuca putanju relativnu u odnosu na `data_root` (npr. `recordings/emisije`).

---

## 8. Ostale odluke dizajna (30.11.2026)

| Pitanje | Odluka |
| :--- | :--- |
| Q-03 Demo ključeva nad snimkom | Skripta `scripts/demo_keys.sh`: `missing <id>` preimenuje `.keys.json` u `.bak`, `corrupt <id>` menja `key_hex` prvog unosa, `restore <id>` vraća original |
| Q-04 Minimalni obim | Sve **Obavezne** REQ (`REQ-01`–`REQ-35`) + `Copy` i `Cut` (`REQ-36`–`REQ-38`, u demo koraku 5). Puna podešavanja (`REQ-39`–`REQ-42`) i zakazivanje (`REQ-43`–`REQ-47`) — ako ostane vremena |
| Q-06 XOR-128 | Ostaje; preporuka: kratko potvrditi na konsultacijama |
| Q-39 Neuspelo osvežavanje EPG-a | Ponovni pokušaj na 60 s do uspeha, zatim redovno na 30 min |
| Q-40 Zastareo EPG | Ako u kešu nema emisije za trenutno vreme → `available: false` za `now` (poruka iz `REQ-14`) |
| Q-41 Timeout | 5 s za sve REST pozive i preuzimanje segmenata |
| Q-48 Logovi | Tekst, jedna linija: `ISO-vreme NIVO modul [request_id] poruka`; `logs/mw.log` + stdout; nivo `INFO` (`DEBUG` u konfiguraciji) |
| Q-49 Pokretanje | `scripts/run_demo.sh` (head-end → middleware → `chromium --kiosk --app=http://127.0.0.1:8090`); izlaz: `Alt+F4` ili `scripts/stop_demo.sh` |
| Q-50 Baferi | `Stream RX` preuzima 3 segmenta unapred; `liveQueue` = 4, `pvrQueue` = 16 segmenata; pun red: odbacuje se najstariji uz upozorenje u logu |
| Q-51 Početak Live-a | 3 segmenta (6 s) iza live ivice |
| Q-52 Lokalni MPD | MW preuzima MPD head-end-a i menja samo `BaseURL` na `http://127.0.0.1:8091/media/live/{ch}/` |
| Q-62 Limit snimaka | Nema, osim praga od 500 MB |
| Q-63 Emisija u metapodacima | Emisija u trenutku početka snimanja |
| Q-64 Snimak u toku | Vidi se u listi sa statusom „Snima se”; Play/Copy/Cut/Delete nad njim vraćaju `409 RECORDING_ACTIVE` |
| Q-65 Kraj reprodukcije | Povratak na listu snimaka (kao `ESC`) |
| Q-66 Play tokom snimanja | Dozvoljen; snimanje teče u pozadini, `● REC` ostaje vidljiv |
| Q-67 Seek ±5 s | **Tačno ±5 s**: Shaka/MSE dekodira od I-frejma segmenta koji sadrži ciljnu poziciju (GOP 2 s), pa poravnanje na granicu segmenta nije potrebno |
| Q-68 Kadar pri držanju | Kadar na ciljnoj poziciji (seek + pauza) na svakih 250 ms |
| Q-69 Cut | Zaokružuje se na najbližu granicu segmenta (2 s); posle izvršenja prikazuje se stvarno novo trajanje |
| Q-70 Copy | Podrazumevani naziv `<naziv>_kopija`; novi `recording_id`, isti vlasnik, klon `.keys.json` |
| Q-71 Delete aktivnog snimka | Nije dozvoljen (`409 RECORDING_ACTIVE`) |
| Q-72 Raspoloživi minuti | Slobodan prostor / zbir `bandwidth` video + audio reprezentacije iz MPD-a |
| Q-73 Zauzeće po korisnicima | Prikazuje se ukupno, sopstveno i „ostali korisnici” zbirno, bez imena (`NFR-08`) |
| Q-74 Poruke zakazivanja | „Termin se preklapa sa postojećim zakazanim snimanjem.” · „Propušteno zakazano snimanje: `<naziv>`, `<kanal>`, `<početak>`.” |
| Q-75 Unos datuma | `DD.MM.YYYY` i `HH:MM`, cifre u poljima, `←`/`→` između polja |
| Q-76 Upozorenje 60 s | Preko svega (najviši OSD sloj) |
| Q-77 Zakazivanje bez UI-ja | Middleware izvršava snimanje nezavisno od UI-ja |
| Q-78 Drugi korisnik prijavljen | Termin se ne izvršava i beleži se kao propušten za vlasnika (`REQ-47`) |
| Q-80, Q-81 Izgled i jezik | Slobodan izgled, tamna OSD tema; srpski, latinica |
| Q-83 Login | `Tab` i `↑`/`↓` između polja; lozinka maskirana |
| Q-85 Video podešavanja | Osvetljenje i kontrast 50–150 % (korak 10 %, CSS `filter` na `<video>`); Font: mali/srednji/veliki; Resolution: 1920×1080 ili 1280×720 (skalira se koren UI-ja u kiosk prozoru) |
| Q-86 Audio | Mono = downmix preko Web Audio API-ja; jačina u meniju = ista vrednost kao numpad `+`/`-` |
| Q-88 Indikatori | `● REC` / `⏸ PAUZA` gore desno, uvek vidljivi (ispod dijaloga) |
| Q-89 Tasteri u reprodukciji | Rade `SPACE`, `←`/`→`, `ESC`, numpad `+`/`-`, `M`; ostali se ignorišu |
| Q-90, Q-91 Bezbednost | `key_hex` u čistom tekstu i dešifrovani segmenti na `localhost` su prihvatljivi za simulaciju (dozvole `0700`/`0600`, MW samo na `127.0.0.1`) |
| Q-97 Dokumentacija | `README.md` i `assumptions.md` se ažuriraju posle prve radne verzije |
| Q-98 Dokazi | `tests/evidence/TC-xx/` (screenshotovi, logovi, `ffprobe` izlaz) |
| Q-118 HLS | Smatramo dovoljnim: HLS su izvori head-end-a, a Shaka Player podržava HLS. Preporuka: potvrditi na konsultacijama |
| Q-121 Testovi sa drugim brojem kanala | Posebna test konfiguracija `channels.test.json` sa 10 kanala (ponavljanje istih medija) za `TC-08` (b) i `TC-11` (a) |
| Q-126 Lista kanala | Preuzima se pri pokretanju i na 30 min; posle isteka keša bez mreže lista je prazna → „No Signal” (`REQ-03`) |

## 9. Ulaz sa tastature i prikaz (odluke tima)

| Stavka | Odluka | Izvor |
| :--- | :--- | :--- |
| Jačina zvuka | `NumpadAdd` / `NumpadSubtract` | Q-82 |
| EPG prikaz | Mreža (grid) | Q-84 |
| Rezolucija | Strim i UI: 1920×1080 (maksimum na uređaju) | Q-79, Q-123 |
| OS | Ubuntu 24.04 prema specifikaciji; razvojni računar trenutno ima Ubuntu 26.04 — kod mora da se prevodi na oba | Q-93, Q-94 |

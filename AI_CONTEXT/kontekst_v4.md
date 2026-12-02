# Kontekst projekta O03 (Grupa 7) — samostalni handoff

**Verzija:** 4.1 | **Datum:** 02.12.2026. (popodne pred odbranu 03.12.2026.)
**Zamenjuje:** `AI_CONTEXT/claude_context.md` v1.0 i ranije verzije ovog fajla — **za rad nije potreban nijedan drugi kontekst fajl**.
(`AI_CONTEXT_G7.md` i `claude_context.md` ostaju samo kao istorija.)

> Dokument je pisan za sledeći AI čet ili člana tima koji preuzima rad. Oznake izvora: `[PRED]` = predavanja
> (`all-lectures.pdf`, Predavanja 1–7), `[INSTR]` = `AI_CONTEXT/instrukcije_za_izradu_projekata.md`,
> `[TIM]` = odluka tima zapisana u specifikaciji / `open-questions.md`. Tvrdnje o repozitorijumu proverene su
> komandama u trenutku pisanja. **Prvo pročitaj Sek. 3 (git) — sukob `dusko_ABR` ↔ `sinisa_grana` je rešen i spojen u `origin/main` (`fa1c4b7`), ali treba uskladiti lokalni `main` (`c94012c`, dokazi testova, nije push-ovan) i `sinisa_grana` (`dc8256b`, tehnička dokumentacija/PDF, sadrži i lokalni `headend/channels.json` koji treba vratiti na `CH1`–`CH4`).**

---

## 1. Projekat, tim, rok

* **Projekat:** `O03` — *Broadband OTT TV prijemnik: zaštićeno snimanje* (grupni projekat, 3 studenta).
* **Tim (Grupa 7):** Obradović Duško (`RA 40/2023`, GitHub `DuskoObradovic`), Stevanović Siniša (`RA 58/2023`, `sstv2274`), Babić Nikola (`RA 94/2023`, `babic004`, vlasnik repozitorijuma).
* **Odbrana: 03.12.2026.** — 5 min prezentacija (5 slajdova: uvod, 3 sadržajna, zaključak) + 5 min demonstracija uživo (HDMI + projektor) + individualno pitanje za svakog člana.
* **Isporučivo:** (1) tehnička specifikacija (US, UC, HLR, FR/REQ, NFR, TR-SW, komponente i interfejsi, tokovi podataka, stanja, obrada grešaka, plan provere sa dokazima) + tehnička dokumentacija sistema (`specification/technical_documentation.md` / `.pdf`); (2) funkcionalna implementacija (kod + uputstvo + ponovljiv demo).
* **Zadatak:**
  * *Specifično (O03):* reprodukovati i ručno snimati stream sa jednostavnom custom enkripcijom; demonstrirati **ispravan, pogrešan i nedostajući ključ**.
  * *Zajedničko:* Live TV zapper (sledeći/prethodni, broj, lista), info banner, zvuk i utišavanje, EPG, upravljanje tastaturom kao daljinskim.
  * *Prenos:* lokalni HLS server i javni HLS/MPEG-DASH streamovi; servisne informacije i EPG sa OTT Middleware REST servera.
* **Okruženje:** PC, ciljni **Ubuntu 24.04.5 LTS** (kod preveden i verifikovan na ciljnom sistemu: `g++ 13.3.0`, `CMake 3.28.3`, `Python 3.12.3`, `FFmpeg 6.1.1`, `Google Chrome 155.0.8059.39`, `Node v22.23.5`; Duškov razvojni računar: Ubuntu 26.04, GCC 15, CMake 4.2, Python 3.14, FFmpeg 8, Chrome 158), HDMI + zvučnici, tastatura. Varijanta **Linux + Web** `[INSTR]`.

---

## 2. Pravila rada sa korisnikom (Duško) — obavezno

* **Jezik:** srpski (latinica). Kratki izveštaji, tabela „provereno / rezultat”, merenja umesto pretpostavki, upozorenja pre rizičnih koraka. Pre dizajnerskih odluka postaviti pitanja (sa preporučenom opcijom), zatim izrada → E2E provera na izolovanoj instanci → specifikacija.
* **Git radi korisnik sam.** LLM ne pravi commit/push osim na izričit zahtev; tada samo sa porukom korisnika i **bez `Co-Authored-By` / bilo kakve Claude atribucije** (izričita zabrana). Inače dati tačne komande i objasniti ih; pre commita pokazati `git status`.
* **Nikad `git add .`** — `headend/channels.json` sadrži lokalne kanale (`ch5` na Duškovom, `ch5`–`ch11` na Sinišinom računaru) koji **ne smeju** u zajednički `main`; `all-lectures.pdf` i `headend/media/` nisu u git-u. Iz `headend/` dodavati samo `headend/headend.py` / `headend_config.json`.
* **Ne dirati pokrenuti demo** (8080/8090/8091) — testirati na izolovanim instancama (Sek. 12). Pozadinske test procese ugasiti na kraju.
* **Odluke tima** → `open-questions.md` (Q-xxx sa ✅ i odgovorom) + odgovarajući dokumenti specifikacije istim stilom; podići verziju i datum u zaglavlju svakog izmenjenog dokumenta; dijagrame ponovo iscrtati.
* **Ne dodavati ono što korisnik nije tražio** (Sek. 7 — odbijeno).
* LLM ne sme sam izmišljati zahteve niti menjati zahtev da bi test prošao `[INSTR]`.

---

## 3. Git stanje (02.12.2026. popodne) — ⚠️

| Grana | Vrh | Stanje |
| :--- | :--- | :--- |
| `origin/main` | `fa1c4b7` | Spojeni PR / merge: kod sa `dusko_ABR`, atomska specifikacija sa `sinisa_grana`, `workflow_and_team_division.md` i `README.md` sa `nikola_grana`. |
| `main` *(lokalno)* | `c94012c` | **`ahead 1` u odnosu na `origin/main` (nije još push-ovan):** popunjeni dokazi testova (`test_specification.md` v2.6 — `55/55 uspešno`), `FR.md` v2.11 (`REQ-34`), `open-questions.md` v1.12 (zatvoreni `Q-95`/`Q-96`), osveženi `tests/evidence/e2e/02..16.png`, obrisani `.env.example` i `TODO.txt`. |
| `sinisa_grana` *(HEAD)* | `dc8256b` | `Lokalno = origin`. Dodati: `specification/technical_documentation.md` (v1.0), `specification/technical_documentation.pdf` (`54` str., `22 MB`), kompaktni pregled `blok_dijagram_HAL_PAL_AL_pregled.{mmd,png,svg}`, 5 izrezanih detalja slojeva `blok_detail_{EXT,AL,PAL,HAL,APP}.png` i `architecture_design.md` v1.4. **Upozorenje:** grana je odvojena pre `c94012c` (nema `c94012c` dokaze) i u `dc8256b` je greškom ušao lokalni `headend/channels.json` (`ch5`–`ch11`) — pre spajanja u `main` obavezno vratiti `headend/channels.json` na `CH1`–`CH4`. |
| `origin/dusko_ABR` | `e50cd0d` | Integrisano u `main` (`fa1c4b7`) uz dopunjeni `kontekst_v4.md`. |
| `origin/nikola_grana` | `fa3ce2c` | `workflow_and_team_division.md` i `README.md` preuzeti i spojeni u `main` (`fa1c4b7`). |
| `origin/dusko_grana` | `59230c2` | Stara arhiva; sve sa nje je u `main`. |

**Ključni commitovi do finalizacije:** `a00bb3b` zap · `bc1b1cc` Mute/Sačuvaj-Odustani/više snimanja · `fb5310a` dodavanje kanala · `5b64295` ABR · `8f3f81a` zakazivanje · `21c8031` ABR ispravke · `4ebcb0c`/`fb931f4`/`bb4b8d1` usklađivanje koda sa `dusko_ABR` + atomska spec + Nikola `workflow`/`README` · `fa1c4b7` merge u `origin/main` · `c94012c` dokazi testova na `main` · `dc8256b` tehnička dokumentacija/PDF na `sinisa_grana`.

---

## 4. Izvori i šta odakle potiče (važno za odbranu)

| Izvor | Uloga |
| :--- | :--- |
| Dodeljeni zadatak O03 + `instrukcije_za_izradu_projekata.md` | **Merodavni** zahtevi i metodologija |
| `all-lectures.pdf` (Predavanja 1–7) | **Teorijska osnova** (OTT lanac, slojevi, šabloni, moduli middleware-a) |

„Project 2” iz Predavanja 7 (Android TV, Cuttlefish, Comedia, dva TV ulaza) **nije** naš projekat — predavanja su konceptualni okvir, arhitektura je mapirana na njihove pojmove (`specification/architecture_design.md`).

**`[PRED]`:**
* Lanac Production → Distribution (OTT: IP → TCP/QUIC → HTTP(S) → HLS/DASH, one-to-one pull) → Consumption; **Data vs. Metadata** (metapodaci preko REST-a i manifesta).
* REST metode iz predavanja: `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET SERVICE INFO` + „DRM/key operations”; **`GET EPG` i `GET CHANNEL KEY` su naša proširenja `[TIM]`**.
* Zaštita: CAS hijerarhija (user key → service key/EMM → control word/ECM) i za OTT CENC + DRM. Naš XOR-128 **nije iz predavanja** — opravdan zahtevom za „jednostavnu custom enkripciju”. Analogija: *token ≈ user key, ključ kanala ≈ service key, rotacija ključa ≈ promena control worda*.
* GOP (I, pa P/B), DTS/PTS, lipsync ~150 ms (Pred. 3). **Adaptive streaming** (više reprezentacija, izbor po propusnosti) je deo OTT lanca (Versioning u Production fazi).
* Host SW stek (Pred. 5): Drivers/HAL → Platform/PAL → Middleware/AL → Applications; Linux + Web: full-screen pregledač proširen mostovima ka middleware-u.
* Producer–Consumer (Pred. 6), glue/wrapper sloj (Pred. 6–7, Comedia CHAL/TDAL), moduli DTV middleware-a (Pred. 7: Service Control, Player Control, EPG Control, Reminder Control, PVR Control, Setup …); aplikacija samo komunicira sa korisnikom.
* Dizajn deliverables: dataflow, UML sekvence (komande → API pozivi), blok dijagram slojeva, call stack.

**`[INSTR]`:** tok *slučaj upotrebe → zahtevi → dizajn → iteracije → provera* (V-model); zahtevi `REQ-XX` merljivi, obavezno vs. proširenje, rubni slučajevi; tehnički postulati sa objašnjenjem problema i gde se vidi u rešenju (npr. **MVP**); označiti implementirano / biblioteka / simulirano; Linux + Web: interfejs web ↔ native (HTTP/JSON, WebSocket), video za pregledač (`hls.js`/MSE), razdvojen komandni i medijski tok; test: oznaka → zahtev → preduslovi → koraci → očekivano → stvarno i dokaz; statusi *uspešno / neuspešno / nije izvršeno / nije moguće proveriti*; nezavisna provera (`ffprobe`, kontrolne sume); male proverljive iteracije; handover arhiva.

---

## 5. Arhitektura i tehnologija `[TIM]`

* **Tri procesa:** simulirani **head-end** (Python, `headend/headend.py`, port 8080: OTT MW REST `/api/v1/…` + DASH `/live/…` + admin simulacije), **C++17 middleware** (`middleware/`, port 8090 REST+SSE+Web UI, 8091 lokalni DASH), **Web UI** u Chrome kiosk režimu (`web/`, vanilla JS MVP + **Shaka Player 5.3.6** + MSE).
* **Middleware:** `cpp-httplib` (REST + **SSE** `GET /api/events`), `libcurl`, `nlohmann/json`, GoogleTest/CTest. Moduli: Service Control, Live Receiver (Stream RX + Player & Route), `AbrController`, EPG Control, PVR Control (Writer/Reader, Copy/Cut/Delete), Reminder/Scheduler, Setup, Receiver (fasada). PAL: `I_SystemCryptoPAL`, `I_StoragePAL`, HTTP klijent.
* **Šabloni:** MVP (UI), Producer–Consumer (Stream RX → keš → lokalni DASH / PVR Writer), Observer/Event Bus (MW → SSE → Presenter), Wrapper/Glue (PAL).
* **Kanali:** lista u `headend/channels.json`. Demo **CH1 Kaltura 1, CH2 Kaltura 2, CH3 Longtailvideo (kriptovani XOR-128), CH4 Vodobox (nekriptovan)** — jednokratno pripremljeni lokalno (`scripts/prepare_media.py`, demo ne zavisi od interneta), head-end ih vrti u petlji kao live (klizni MPD), EPG u blokovima od 15 min. Dodatni kanali tokom rada: `scripts/yt_dl.py` (Sek. 6.5) — **lokalni**, zajednički `channels.json` = CH1–CH4.
* **Mediji:** MPEG-DASH fMP4/CMAF, odvojene video/audio trake; **ABR lestvica** `v1080` 1920×1080 4500k, `v720` 1280×720 2500k, `v540` 960×540 1400k, `v360` 640×360 600k; 25 fps, H.264 Main, zatvoreni GOP 2 s, `-sc_threshold 0`, segmenti 2 s poravnati u svim kvalitetima; jedan audio AAC-LC 48 kHz stereo. Putanje `/live/<ch>/init-<id>.mp4`, `/live/<ch>/<id>/<n>.m4s`, `audio/…`; stari raspored (jedan kvalitet `video`) i dalje radi.
* **Enkripcija:** XOR-128 nad svim bajtovima segmenta, `key_id` u `X-Key-Id`, rotacija na 8 segmenata (16 s); `key_id` zavisi samo od broja segmenta (isti za sve kvalitete); `0` = nekriptovano, negativni = lokalni PVR ključevi. `GET CHANNEL KEY` vraća **trenutni i sledeći** ključ; **bez keširanja ključeva između kanala**.
* **Tabela ključeva snimka:** `<data_root>/sys_mem/keys/<recording_id>.keys.json` (`entries[]{segment_start, segment_end, channel_id, key_id, key_hex}`), pristup samo preko sistemske funkcije za dekriptovanje; greške `ERR_KEY_MISSING` / `ERR_KEY_INVALID` (provera `moof`/`mdat` posle XOR-a).
* **Snimak:** `<data_root>/recordings/<naziv>/recording.json` + periodi `p000/…` (novi period: promena kanala, nastavak posle pauze, „SIGNAL LOST”, **promena kvaliteta**); period pamti `video_rep`, `width`, `height`, `bandwidth`.
* **Ugovori** (rute, JSON, SSE, konfiguracija, format snimka): `specification/interfaces.md`. Konfiguracija prijemnika: `config/receiver.json` (portovi, putanje, tajmeri, `storage.min_free_mb: 500`, `storage.warn_free_minutes: 60`); head-end: `headend/headend_config.json` (`abr_ladder`, `bandwidth_kbps`, `segment_seconds` — **mora ostati 2**).
* **Simulirano:** OTT MW server + DASH head-end sa rotacijom ključa, „sistemski deo memorije” (`sys_mem/`), propusnost linka (`POST /admin/bandwidth`), prekid mreže (`/admin/outage`), pogrešan ključ (`/admin/corrupt-key`).

---

## 6. Ponašanje sistema (stanje koda v1.1 na `main` / `sinisa_grana`)

### 6.1 Prijava, ključevi, signal
* Login samo prvi put (deterministički HMAC token, `chmod 600`); sledeće pokretanje preskače login. Pogrešni podaci → *„Pogrešni podaci, pokušajte ponovo”*; odbijen sačuvan token → *„Neispravni login podaci”*.
* „No Signal” posle 5 s bez valjanog segmenta (ponovni pokušaj na 0,5 s, povratak uvek na live, `SIGNAL_RESTORED` kad prvi segment prođe proveru); zap dozvoljen tokom „No Signal”; snimanje tokom „No Signal” upisuje „SIGNAL LOST” segmente (`key_id 0`). Pogrešan ključ → „No Signal”, novi ključ na 2 s.
* Pri pokretanju demoa prva slika za ~0,5 s (ispravljen lažni „No Signal” pri startu, Sek. 6.7).

### 6.2 Zapper, lista, banner, zvuk, EPG
* `↑/↓` ciklično sa **500 ms debounce** i otkazivanjem zastarelih zahteva (`request_id`); cifre `0–9` (2 s ili `ENTER`); `L` lista (7 stavki, fokus u sredini); `G` EPG; `I` / automatski 5 s **Info Banner** (broj, naziv, **kvalitet `720p · Auto`**, emisija, napredak, sledeća); `+/-` 5 %, `M` Mute — **globalno, i u Podešavanjima**; `ESC` uvek jedan nivo nazad.
* **Crni ekran pri zap-u ~0,25–0,35 s** (taster → slika ~0,8 s, od toga 0,5 s je namerni debounce).

### 6.3 Adaptive streaming (REQ-73–76, REQ-55, Q-132)
* **Kvalitet bira middleware** (Shaka čita sa `127.0.0.1` i ne vidi stvarnu mrežu; ima isključen svoj ABR i prati middleware preko SSE `QUALITY_CHANGED`). Mreža oslabi → kvalitet **odmah pada** (npr. 1080p → 360p za ~3,5–4,5 s, bez „No Signal”) i odozdo se 3 s pojavi *„Loša internet konekcija, kvalitet prikaza smanjen”*; mreža se oporavi → kvalitet **raste nivo po nivo** (~20 s do 1080p), bez poruke.
* `Settings → Video → Kvalitet slike`: `Auto` / `1080p` / `720p` / `540p` / `360p` — **ručni izbor je gornja granica** (na slaboj mreži i dalje pada ispod nje). Zamenjuje raniju „Rezoluciju prozora”.
* Snima se kvalitet koji se gleda; reprodukcija prolazi kroz delove različite rezolucije.

### 6.4 Zaštićeno snimanje
* `R` → snimanje odmah (bez dijaloga), Live se ne pauzira, `● REC`; fajl `YYYY:MM:DD_HH:MM_CHANNEL` + tabela ključeva + metapodaci, upis sa `fsync`. Kanal bez enkripcije se pri snimanju šifruje lokalnim ključem.
* Promena kanala/kvaliteta tokom snimanja ne prekida snimak (novi period). `SPACE` pauza (`⏸ PAUZA`).
* Ponovni `R` → dijalog: naziv + interna lokacija, dugmad **`Sačuvaj`** (levo) i **`Odustani (obriši snimak)`** (desno, uz potvrdu); `ESC` = podrazumevani naziv. Više snimanja u istoj sesiji radi.
* Prostor: < 500 MB → snimanje se ne pokreće / automatski zaustavlja (snimak ostaje); **kada procena preostalog snimanja padne ispod 60 min** → jednom *„Malo prostora za snimanje: ostalo još oko N min”*.

### 6.5 Kanali tokom rada (REQ-72)
* `python3 scripts/yt_dl.py --url URL --name "Naziv" --max-duration 180` (sam prelazi na `.venv`; bez `--max-duration` uzima ceo video; lokalni fajl preko `python3 -m http.server`). Pravi ABR lestvicu, upisuje u `channels.json`, zove `/admin/reload` i `/api/channels/refresh` → UI dobija novu listu bez restarta (`CHANNELS_UPDATED`). `--channel-id chN --force` menja postojeći kanal.
* Uklanjanje: `git restore headend/channels.json`, `rm -rf headend/media/chN`, `curl -X POST localhost:8080/admin/reload`, `curl -X POST localhost:8090/api/channels/refresh`.

### 6.6 Lista snimaka, reprodukcija, zakazivanje
* `P` → samo snimci prijavljenog korisnika; `ENTER` → **Play / Copy / Cut / Delete**. Play radi offline preko sistemske funkcije za dekriptovanje; `←/→` ±5 s. Demo ključeva: ispravan / pogrešan (Live: „No Signal” pa oporavak) / nedostajući ili neispravan (snimak: *„Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.”*; `scripts/demo_keys.sh`). Copy samo interno (USB odbijen), Cut sa početka/kraja, Delete uz potvrdu.
* `S` → Video (osvetljenje, kontrast, font, **kvalitet slike**), Audio (Mono/Stereo, jačina, izlaz *Speaker*), Recordings (počni/zakaži, zakazana snimanja, lista, slobodna memorija MB + ~min, zauzeće po korisnicima, podrazumevana lokacija), Log Out (briše samo token).
* **Zakazivanje:** datum `03.12.2026` / `03.12.2026.` / `3.12.` / `danas` / `sutra`; **kraj pre početka = sledeći dan** (npr. 23:00–01:00); 5 validacija (budućnost, kraj posle početka, ≥ 500 MB, interna putanja, bez preklapanja). Upozorenje **60 s pre početka** (*Pređi* = odmah, *Otkaži*). **60 s pre kraja** *„Zakazano snimanje ističe za minut”* sa `+15/+30/+60 min` ili tačnim vremenom (ponavlja se pred novi kraj); **produženje i bilo kada** iz *Zakazana snimanja* (termin `● snima se` → `ENTER`); preklapanje sa sledećim terminom se odbija. Propušten termin → obaveštenje pri sledećoj prijavi.

### 6.7 Ispravke bez promene ponašanja (`21c8031`)
Lažni „No Signal” pri startu (segment < 0) · oznaka „Auto” osvežena i bez promene nivoa · `SIGNAL_RESTORED` nosi `quality` · prvi istek bez bajtova spušta kvalitet · zap briše kvalitet prethodnog kanala · head-end bez traceback-a pri prekinutom preuzimanju.

---

## 7. Odbačene opcije i odluke korisnika (ne predlagati ponovo)

* Jedan statički ključ bez tabela ključeva; blokiranje offline reprodukcije; brisanje tabela ključeva pri Log Out-u; snimanje/Copy na USB; neenkriptovano snimanje; dijalog pre početka snimanja; prekid snimanja pri promeni kanala; Log Out unutar Recordings; tehnički detalji u user story-jima; ručni unos ključa; snimanje snimljenog sadržaja; prečice `X/C/T/DELETE`; prikaz tuđih snimaka; komercijalni DRM / DVB tjuner / CAS; razvoj „kod pre dokumentacije”.
* **Promenjeno (Q-132):** ranije odbačeno „Settings → Video → Resolution menja kvalitet streama” — **sada je to „Kvalitet slike”** (ABR), a promena veličine prozora je uklonjena.
* `--res 720` / kanali različitih fiksnih rezolucija (zamenjeno ABR lestvicom); ch5/ch6 u zajedničkom `channels.json`.
* **Korisnik ne želi ispravke za:** uklanjanje kanala koji se gleda; promenu otvoren → kriptovan dok se gleda („samo dodajemo kanale”); obaveštenje kad zakazano snimanje ne može da počne zbog prostora; proveru prostora pri produženju.

---

## 8. Pokretanje i demo

* `scripts/run_demo.sh` (prvi put priprema medije i prevodi middleware; `--window`, `--no-browser`), `scripts/stop_demo.sh`. Korisnici `user_a`/`pass_a`, `user_b`/`pass_b`. Logovi: `~/.local/share/o03-receiver/logs/`.
* Mediji za ABR: `python3 scripts/prepare_media.py --force` (internet, nekoliko minuta po kanalu). **Lokalno su CH1–CH4 već ABR** (na Sinišinom računaru dodatno su pripremljeni lokalni ABR kanali `ch5`–`ch11`: *Za milion godina*, *PLjiŽ*, *Državni posao*, *Miladin Šobić*, *Leb i sol*, *Sasvim prirodno*, *Bajtbox*; mediji u `headend/media/` nisu u git-u). Grana bez ABR koda (`dusko_grana`) ne može da ih pusti.
* Simulacije: `curl -X POST localhost:8080/admin/bandwidth -d '{"kbps":1500}'` (ABR; `0` = bez ograničenja) · `/admin/outage -d '{"enabled":true}'` · `/admin/corrupt-key -d '{"enabled":true,"channel_id":"ch1"}'` · `scripts/demo_keys.sh missing|corrupt|restore <recording_id>`.
* Instalirano: `python3-venv`, `python3-pip`, `gh` (prijavljen `DuskoObradovic`), `.venv` sa `yt-dlp`.

---

## 9. Specifikacija i tehnička dokumentacija (stanje 02.12.2026.)

* **Dokumenti specifikacije (`specification/`):** `user_story.md` 2.7 (`US-01`–`22`) · `use_case.md` 1.6 (`UC-01`–`09`) · `HLR.md` 3.4 (`HLR-01`–`11`) · `FR.md` 2.11 na `main` `c94012c` (`REQ-01`–`76`: 73 realizovana + `REQ-23`–`25` planirani VOD) · `NFR.md` 1.8 (`NFR-01`–`16`) · `TR-SW.md` 4.2 (`TR-SW-01`–`50`: 48 implementiranih + `TR-SW-44`–`45` planirana) · `interfaces.md` 0.7 · `architecture_design.md` 1.4 (`sinisa_grana`, linkuje `blok_dijagram_HAL_PAL_AL_pregled`) · `dataflow_signal_path.md` 2.2 (`DF-1`–`6`) · `sequence_state_diagrams.md` 2.2 (`SEQ-1`–`8`, `ST-1`–`3`) · `test_specification.md` 2.6 na `main` `c94012c` (`TC-01`–`55`, **55/55 `uspešno`**) · `traceability-matrix.md` 1.8 · `assumptions.md` · `workflow_and_team_division.md` 1.1 · koren: `open-questions.md` 1.12 na `main` `c94012c` (`Q-01`–`135`: zatvoreni `Q-95`/`Q-96`, **otvoreno samo `Q-94`** računar/VA-API na odbrani).
* **Tehnička dokumentacija (`sinisa_grana` `dc8256b`):**
  * `specification/technical_documentation.md` (v1.0, `1189` linija, 6 poglavlja, 3 inline Mermaid dijagrama, 43 slike uklj. svih 16 E2E dokaza, 92-redna matrica sledljivosti `REQ-01`–`76` + `NFR-01`–`16` + sažetak `TR-SW-01`–`50`);
  * `specification/technical_documentation.pdf` (`54` kompaktne A4 strane, `22 MB`, generisano pomoću `puppeteer-core` + Chrome 155 + `marked@12` + `mermaid@11` + `katex@0.16`, klikabilan Sadržaj i 2-kolonska E2E galerija).
* **Novi i postojeći dijagrami (`specification/diagrams/`):** `.mmd` + `.png` + `.svg` (`21` originalni dijagram + `blok_dijagram_HAL_PAL_AL_pregled.{mmd,png,svg}` za kompaktni pregled arhitekture + 5 izrezanih detalja slojeva `blok_detail_{EXT,AL,PAL,HAL,APP}.png`). Pri izmeni sekvenci/stanja i dalje menjati i `.mmd` i `sequence_state_diagrams.md`.
* **Ključne odluke iz implementacije (`Q-127`–`Q-135`):** `Q-127` odbacivanje snimka · `Q-128` dodavanje kanala tokom rada · `Q-129` `GET /api/channels` uvek pita head-end · `Q-130` ABR lestvica · `Q-131` zajednički `channels.json` = CH1–CH4 · `Q-132` ABR korisnički (ručni = gornja granica, *Kvalitet slike*, snima se gledano, banner + obaveštenje) · `Q-133` produženje zakazanog snimanja · `Q-134` sutra/ponoć · `Q-135` upozorenje o prostoru (`60 min`).
* **Preostali dug / napomene:** stari dug je zatvoren na `main` `c94012c` (svih `55/55` TC imaju upisane dokaze, `REQ-34` poruka usklađena, `TODO.txt`/`.env.example` obrisani). Ostaju: (1) spojiti `main` (`c94012c`) i `sinisa_grana` (`dc8256b`) uz izostavljanje/resetovanje `headend/channels.json` na `CH1`–`CH4`; (2) jedno označeno mesto `[DOPUNITI]` u `technical_documentation.md`/PDF za `Q-94` (tačan računar i VA-API na odbrani); (3) u kodu `PvrControl` poruka za `REC_SPACE_LOW` / nepostojanje prostora i dalje koristi konstante iz implementacije (provereno kroz `TC-24`).

---

## 10. Provereno (01.–02.12.2026.)

| Provera | Rezultat |
| :--- | :--- |
| Finalna verifikacija na **Ubuntu 24.04.5 LTS** (`02.12.2026.`, `main` `c94012c` + `test_specification.md` v2.6) | **`55/55` TC `uspešno`** (`0` neuspešnih) |
| `ctest` (middleware, `middleware/tests/*.cpp`) | **26/26** (`0,10 s`) |
| Python integracioni testovi (`test_yt_dl.py` / `test_api_flow.py` / `test_schedule.py`) | **8/8** · **21/21** · **5/5** |
| Puppeteer E2E (`tests/e2e/ui_smoke.mjs`) + vizuelni dokazi | **24/24** + **16** snimaka ekrana (`tests/evidence/e2e/01..16.png`) |
| Dopunski / izolovani testovi (`TC-07`, `TC-21` `SIGKILL`, `TC-24` `< 500 MB`/`< 60 min`, `TC-41` `Mono`, `TC-47` propušten termin, `TC-48` odzivnost, `TC-52`–`55`) | Prošli (`TC-48` max latencija `52,1 ms ≤ 100 ms`; `TC-21` očuvao `8 s` snimka posle `kill -9`; `TC-54` Multi-Period ABR zapis) |
| Nezavisna provera medija (`ffprobe` + `sha256sum` za `CH1`–`CH4` + `MEDIA-REC-CUT`) | Verifikovano `02.12.2026.` (`h264 1920x1080 25fps`, `aac 48kHz stereo`, `v1080`–`v360` bitrate i kontrolne sume) |
| Ranije izolovane provere na Duškovom računaru (`01.–02.12.2026.`): ABR E2E / Zap / Start / Produženje / Ponoć / Prostor / Dodavanje kanala | **19/19** ABR · zap `~250–350 ms` · prva slika `0,52 s` (3/3) · produženje `13/13` & `10/10` · sutra/ponoć `16/16` & `6/6` |
| Provera tehničke dokumentacije i PDF-a (`sinisa_grana` `dc8256b`) | Python audit `6/6` poglavlja, `76/76 REQ`, `16/16 NFR`, `55/55 TC`, `0` pokvarenih linkova; PDF **`54` A4 strane**, `43/43` slika, `3/3` Mermaid, `0` KaTeX grešaka |

---

## 11. Otvoreno pre odbrane

1. **Git usklađivanje i čist `origin/main`:** spojiti lokalni `main` (`c94012c` — dokazi testova, `Q-95`/`Q-96`, `02..16.png`) i `sinisa_grana` (`dc8256b` — tehnička dokumentacija/PDF i pregled/detalji dijagrama), **obavezno vratiti `headend/channels.json` na samo `CH1`–`CH4` (`git checkout c94012c -- headend/channels.json`)**, zatim push-ovati rezultat na `origin/main`.
2. **Provera 5-min demoa na računaru za odbranu i zatvaranje `Q-94`:** proći scenario iz `test_specification.md` Sek. 4 (ABR preko `/admin/bandwidth`, pogrešan/nedostajući ključ preko `/admin/corrupt-key` i `scripts/demo_keys.sh`), pa upisati model računara/VA-API status u `open-questions.md` i na `[DOPUNITI]` mesto u `specification/technical_documentation.md` (i regenerisati PDF).
3. **Prezentacija:** pripremiti 5 slajdova (uvod, 3 sadržajna, zaključak) i podeliti individualna pitanja za odbranu.

---

## 12. Tehnike za rad (za sledeći čet)

* **Izolovana instanca:** kopija `config/receiver.json` sa drugim `api_port`/`media_port`, `headend_url` i `data_root` u scratchpad; u istom folderu simlinkovi `web/` i `assets/` (middleware računa `repoRoot` kao roditelj foldera konfiguracije). Head-end: kopija `headend.py` (posle izmena ponovo kopirati), `users.json`, `channels.json`, `headend_config.json` sa drugim `port`; `media/` simlinkovi. Middleware prevesti u scratchpad (`cmake -S middleware -B <scratch>/build -G Ninja`).
* **Pokretati kao `run_demo.sh`** (head-end i MW istovremeno + odmah stranica) da se vide problemi pri startu.
* **E2E:** puppeteer-core iz `tests/e2e/node_modules` (`createRequire`), `/usr/bin/google-chrome` headless, `--autoplay-policy=no-user-gesture-required`; `window.o03` je aplikacija; kucati prijavu samo ako je prvi ekran `LoginScreen` (inače slova na Live ekranu otvaraju Podešavanja); `evaluateOnNewDocument` za praćenje SSE i `#no-signal` od samog početka.
* **Merenje zap-a:** omotati `o03.player.load`, `video.requestVideoFrameCallback` za prvi frejm.
* **Spora mreža:** `POST /admin/bandwidth`; **malo prostora:** podići `storage.min_free_mb` u test konfiguraciji.
* **Shaka 5.3.6:** globalni `restrictions` pri učitavanju trajno izbacuje ostale kvalitete — za početni izbor koristiti `abr.restrictions`.
* **Mermaid:** `mmdc -p pp.json` (`{"executablePath":"/usr/bin/google-chrome","args":["--no-sandbox"]}`), SVG `--no-font-embed`, PNG `--size <najveća dimenzija starog>`; **`;` u porukama prekida parser**, a u `sequenceDiagram` ni **`#`** ne sme u tekst poruka; pored toga, `.svg` fajlovi sa `<foreignObject>` u Chrome `<img>` tagu imaju `naturalWidth = 0`, pa pri ugradnji u HTML/PDF za `flowchart`/`stateDiagram-v2` koristiti 2× `.png`, dok čisti sekvencni `.svg` (bez `<foreignObject>`) idu vektorski.
* **PDF build iz Markdown-a:** koristiti `puppeteer-core` + Chrome `page.pdf()` (`marked@12`, `mermaid@11`, `katex@0.16`) uz obaveznu zaštitu `$...$`/`$$...$$` i ```` ```mermaid ```` blokova placeholderima pre `marked.parse()` (da `marked` ne pretvori `_` u `<em>` unutar formula); u tabelama dodati `white-space: nowrap` za `ID`/`Status` kolone i `th code` kontrast na tamnoj pozadini.
* **Izmene specifikacije:** Python skripta (stari tekst, novi tekst, broj pojavljivanja) koja ništa ne upisuje ako ijedna zamena promaši.
* `pkill -f` sa tekstom iz same komande ubija i sopstveni shell — PID tražiti preko `ss -ltnp`. Pozadinski procesi (`nohup … &`) preživljavaju kraj četa.

---

## 13. Trošak (informativno)

Lokalni zapisi Claude Code sesija na Duškovom računaru, po API cenama Claude Opus 5.5 ($4 ulaz, $20 izlaz, $0,20 čitanje keša, $8 upis keša 1 h, po 1M tokena): 7 sesija, 810 zahteva, **≈ $106**. Najveći deo je čitanje keša (svaki korak ponovo čita ceo razgovor). Sesije Siniše i Nikole nisu uračunate.

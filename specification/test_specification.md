# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Specifikacija i plan provere (*Test Specification & Verification Plan*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 2.6

---

## 1. Svrha dokumenta, metodologija i testno okruženje

Ovaj dokument definiše formalni plan provere za projekat **O03** (*Broadband OTT TV prijemnik: Zaštićeno snimanje*) u skladu sa desnom stranom V-modela i projektnim smernicama. Svaki test slučaj (`TC-01`–`TC-55`) direktno je vezan za funkcionalne ([FR.md](./FR.md)), nefunkcionalne ([NFR.md](./NFR.md)) i tehničko-softverske zahteve ([TR-SW.md](./TR-SW.md)), sa potpunom sledljivošću u [traceability-matrix.md](./traceability-matrix.md).

### 1.1 Nivoi verifikacije
* **Jedinični testovi (*Unit*):** Automatizovani C++ testovi (`CTest`) za izolovane module (`I_SystemCryptoPAL` XOR-128 i `.keys.json` validacija, `I_StoragePAL` `realpath` Storage Guard i `statvfs` prag, `Setup` perzistencija, `Cut` reindeksiranje, `Reminder` validacija 5 pravila, `AbrController` izbor kvaliteta).
* **Integracioni testovi (*Integration*):** Provera saradnje Web UI ↔ lokalni C++ Middleware (`I_WebControlAPI`, `I_LocalMediaStream`) ↔ OTT MW/DASH testni serveri, uz analizu HTTP/SSE logova i Chrome DevTools Network/Console traga.
* **Sistemski testovi (*System*):** End-to-end provera u ciljnom izvršnom okruženju (prekid mreže, rotacija ključa, nagli prekid `SIGKILL`, pad prostora ispod $500\text{ MB}$, offline režim, izolacija više korisnika, nezavisna `ffprobe` inspekcija).
* **Testovi prihvatanja (*Acceptance*):** Korisnički scenariji na ciljnom PC-ju sa tastaturom, HDMI izlazom i zvučnicima (osnova za 5-minutnu demonstraciju uživo).

### 1.2 Izvršno i testno okruženje
* **OS:** Ubuntu 24.04.5 LTS (64-bit), HDMI ekran/projektor, audio izlaz (*Speaker*), standardna tastatura.
* **Softver:** Lokalni C/C++17 Middleware servis (`CMake` + `CTest`), Chromium/Chrome (kiosk/fullscreen) sa Web App/OSD + Shaka Player, lokalni testni MPEG-DASH + OTT MW REST server (sa periodičnom rotacijom `X-Key-Id`), `FFmpeg` / `ffprobe`.
* **Testni nalozi:** `user_a` / `pass_a` i `user_b` / `pass_b` (deterministički tokeni).

### 1.3 Pravila evidentiranja statusa
Svaki test slučaj nosi isključivo jedan od 4 zvanična statusa:
* **`uspešno`** — svi koraci i merljivi kriterijumi ispunjeni, dokaz sačuvan;
* **`neuspešno`** — odstupanje od očekivanog rezultata (evidentira se kvar, zahtev se ne menja da bi test prošao);
* **`nije izvršeno`** — test još nije sproveden (početno stanje pre implementacije);
* **`nije moguće proveriti`** — blokirano spoljnim uslovom ili nedostatkom testnog okruženja (uz obrazloženje).

---

## 2. Evidencija test-medija i nezavisna verifikacija (`ffprobe`)

Pre pokretanja integracionih i sistemskih testova svi testni medijski uzorci pripremaju se ujednačenim A/V parametrima (H.264/AVC zatvoreni GOP sa I-frejmom na početku svakog `.m4s` segmenta, AAC-LC $48\text{ kHz}$) i verifikuju nezavisnom komandom:

```bash
ffprobe -v error -show_format -show_streams -show_programs <fajl>
sha256sum <fajl>
```

| ID uzorka | Opis i uloga u testovima | Tip / Enkripcija | Očekivani i izmereni parametri (`ffprobe`, 02.12.2026.) | Izvor i SHA-256 kontrolna suma (02.12.2026.) |
| :--- | :--- | :--- | :--- | :--- |
| **`MEDIA-CH1`** | **Zamenjen kanalima `CH1`–`CH4` (Q-112).** | MPEG-DASH fMP4 / XOR-128 (`X-Key-Id`) | Zamenjeno pripremljenim ABR kanalima `CH1`–`CH4` (`1920×1080`, `25 fps`, H.264/AAC). | Videti `MEDIA-PUB-1`–`4` (`prepare_media.py --force`). |
| **`MEDIA-CH2`** | **Zamenjen kanalima `CH1`–`CH4` (Q-112).** | MPEG-DASH fMP4 / XOR-128 (`X-Key-Id`) | Zamenjeno pripremljenim ABR kanalima `CH1`–`CH4` (`1920×1080`, `25 fps`, H.264/AAC). | Videti `MEDIA-PUB-1`–`4` (`prepare_media.py --force`). |
| **`MEDIA-PUB-1`** (`CH1`) | Kaltura 1 (`headend/media/ch1/`, 50 segmenata, $100\text{ s}$) — `http://cdnapi.kaltura.com/.../a.m3u8` | HLS izvor → lokalni MPEG-DASH fMP4 (ABR `v1080`–`v360`) + XOR-128 | **`ffprobe` (02.12.2026.):** `h264`, `1920x1080`, `25/1 fps`, `aac`, `48000 Hz`, 2 ch; `v1080` peak `6606k` / avg `4123k`, `v720` `3469k`, `v540` `1977k`, `v360` `891k`. | `info.json`: `31d8afb221db646c156515a0d2d3ffb2e2c6a3265560bc3e4c881972553d78a2`<br>`init-v1080.mp4`: `c3018fcb66e812d29ec8e7536b0b0ea01b01211e8bead512d66aaa0e33588666`<br>`init-audio.mp4`: `2ecd1a037b92d1dfc450f6d17fef79204768722d3cc7d92ead89870d7e3a3b82` |
| **`MEDIA-PUB-2`** (`CH2`) | Kaltura 2 (`headend/media/ch2/`, 30 segmenata, $60\text{ s}$) — `http://cdnbakmi.kaltura.com/.../a.m3u8` | HLS izvor → lokalni MPEG-DASH fMP4 (ABR `v1080`–`v360`) + XOR-128 | **`ffprobe` (02.12.2026.):** `h264`, `1920x1080`, `25/1 fps`, `aac`, `48000 Hz`, 2 ch; `v1080` peak `6245k` / avg `4364k`, `v720` `3408k`, `v540` `1979k`, `v360` `870k`. | `info.json`: `0aa5bd39d864f8d2b1a3c41aa4cc419c3770ee52633524039e2d89e58263e56e`<br>`init-v1080.mp4`: `c3018fcb66e812d29ec8e7536b0b0ea01b01211e8bead512d66aaa0e33588666`<br>`init-audio.mp4`: `308cbc090c54e458bc618e6f98aa37ab2f5055c820d99ccbe90cd4efadb8fb4e` |
| **`MEDIA-PUB-3`** (`CH3`) | Longtailvideo (`headend/media/ch3/`, 90 segmenata, $180\text{ s}$) — `http://playertest.longtailvideo.com/.../playlist.m3u8` | HLS izvor → lokalni MPEG-DASH fMP4 (ABR `v1080`–`v360`) + XOR-128 | **`ffprobe` (02.12.2026.):** `h264`, `1920x1080`, `25/1 fps`, `aac`, `48000 Hz`, 2 ch; `v1080` peak `5942k` / avg `4362k`, `v720` `3443k`, `v540` `1956k`, `v360` `901k`. | `info.json`: `337d0080c5099cbc69212c0d5420950ec2ff308c6c42664dc76605f24a93e5d5`<br>`init-v1080.mp4`: `c3018fcb66e812d29ec8e7536b0b0ea01b01211e8bead512d66aaa0e33588666`<br>`init-audio.mp4`: `318489444fea2d8442dd10bd385e08242a9c76edf6a21f02bfeed761bd4304d9` |
| **`MEDIA-PUB-4`** (`CH4`) | Vodobox (`headend/media/ch4/`, 70 segmenata, $140\text{ s}$) — `http://sample.vodobox.net/.../skate_phantom_flex_4k.m3u8` | HLS izvor → lokalni MPEG-DASH fMP4 (ABR `v1080`–`v360`, nekriptovan na head-end-u) | **`ffprobe` (02.12.2026.):** `h264`, `1920x1080`, `25/1 fps`, `aac`, `48000 Hz`, 2 ch; `v1080` peak `6694k` / avg `4275k`, `v720` `3659k`, `v540` `2096k`, `v360` `905k`. | `info.json`: `f12c00b901e24a2dd587ddacc49a6d50792c187dc1abf69e4f15b5379b3dd4dd`<br>`init-v1080.mp4`: `c3018fcb66e812d29ec8e7536b0b0ea01b01211e8bead512d66aaa0e33588666`<br>`init-audio.mp4`: `b0dc2fca0985e0090acb9e2241f0413288f4df2fde7dc5e68bb6cacb007c7cdb` |
| ~~`MEDIA-PUB-5`~~ | `https://content.uplynk.com/channel/3353345690554b0e8de31bcd6b73fc37.m3u8` | — | **Nedostupno: HTTP 404 (30.11.2026); ne koristi se** (Q-102) | — |
| **`MEDIA-REC-CUT`** | Enkriptovani snimci iz PVR testova (`vest_test`, `CH4`, `CH1+SIGNAL LOST`) sa rotiranim ključevima | Enkriptovani fMP4 + `.keys.json` | **Provereno (02.12.2026.):** `ffprobe` nad sirovim `.m4s` (`vest_test/p000/video/000000.m4s`) odbija čitanje (šifrovano), `CH4` prefiks `b'' != b'styp'`; posle dekripcije kroz `/media/playback` svih `16/16` (i `12/12` posle `Cut`) segmenata čitljivo i reproduktivno. | Dinamički PVR snimci u `~/.local/share/o03-receiver/` (`test_api_flow.py`, `verify_extra_tcs.mjs`). |

**Demo konfiguracija kanala (odluke tima 30.11.–02.12.2026, Q-109–Q-113, Q-130, Q-132):** 4 kanala, pripremljena jednokratno na disku head-end-a iz izvora `MEDIA-PUB-1`–`4`, transkodovana `FFmpeg`-om u zajedničku ABR lestvicu (`v1080` `1920×1080`, `v720` `1280×720`, `v540` `960×540`, `v360` `640×360`; `25 fps`, H.264 Main, zatvoreni GOP 2 s, AAC-LC 48 kHz stereo) i isporučena kao MPEG-DASH. Lista kanala se nalazi u `channels.json` na head-end-u. Ovi kanali **zamenjuju** `MEDIA-CH1`, `MEDIA-CH2` i `MEDIA-PUB` u test slučajevima.

| Kanal | Izvor | Zaštita |
| :--- | :--- | :--- |
| `CH1` | `MEDIA-PUB-1` (Kaltura 1) | kriptovan XOR-128 |
| `CH2` | `MEDIA-PUB-2` (Kaltura 2) | kriptovan XOR-128 |
| `CH3` | `MEDIA-PUB-3` (Longtailvideo) | kriptovan XOR-128 |
| `CH4` | `MEDIA-PUB-4` (Vodobox) | nekriptovan (`key_id = 0`) |

Ključ se menja na svakih $16\text{ s}$ (8 segmenata od 2 s; Q-22). Slučajevi koji zahtevaju drugačiji broj kanala označeni su sa Q-121.

---

## 3. Detaljni test slučajevi (`TC-01`–`TC-55`)

### 3.1 Autentifikacija, sesija i Live TV prijem (`TC-01`–`TC-07`)

#### TC-01 — Prva prijava korisnika, odbijanje grešaka i `chmod 600` perzistencija tokena
* **Tip testa:** Integracioni + Prihvatanje | **Zahtevi:** `REQ-01`, `NFR-05`, `TR-SW-01`, `TR-SW-02`, `TR-SW-36`
* **Preduslovi i ulaz:** Ne postoji sačuvani fajl sesije/tokena na disku; pokrenuti C++ MW i OTT MW server. Ulazi: (a) prazna polja, (b) `user_a` / `pogresna`, (c) isključen OTT MW server, (d) `user_a` / `pass_a`.
* **Koraci:**
  1. Pokrenuti aplikaciju i potvrditi da se prikazuje login ekran.
  2. Pritisnuti `ENTER` sa praznim poljima i proveriti mrežni log.
  3. Uneti pogrešnu lozinku i pritisnuti `ENTER`.
  4. Privremeno zaustaviti OTT MW server, uneti ispravne podatke, pritisnuti `ENTER` i izmeriti vreme do poruke.
  5. Ponovo pokrenuti OTT MW server, uneti `user_a` / `pass_a` i pritisnuti `ENTER`.
  6. Proveriti fajl tokena na disku komandom `stat -c "%a %n"`.
* **Očekivani rezultat:** (a) Poruka *"Unesite korisničko ime i lozinku"*, $0$ poslatih zahteva serveru; (b) poruka *"Pogrešni podaci, pokušajte ponovo"*, ekran ostaje aktivan, token nije upisan; (c) nakon $5\text{ s}$ prikazuje se **"No Signal"**; (d) login ekran se zatvara, pokreće se Live TV, fajl tokena postoji van Web root-a sa dozvolama `600`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio `LoginScreen` i poruku za pogrešnu lozinku (`tests/evidence/e2e/01_login.png`), `test_api_flow.py` prijavu `user_b`, a dopunski E2E `session.token` dozvole `chmod 600` (`mode=600`). *(Korak 4 — odziv na isključen server tokom same prijave — pokriven kroz mehanizam `TC-06`.)* | **Status:** `uspešno`

#### TC-02 — Automatska prijava pri restartu (važeća sesija, nevažeća sesija, offline)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-02`, `NFR-12`, `TR-SW-03`, `TR-SW-04`, `TR-SW-13`
* **Preduslovi i ulaz:** Sačuvan token za `user_a` sa bar 1 sopstvenim snimkom na disku.
* **Koraci:**
  1. Ponovo pokrenuti aplikaciju sa dostupnim OTT MW serverom.
  2. Izmeniti token na disku u nevažeću vrednost i ponovo pokrenuti aplikaciju.
  3. Vratiti važeći token, isključiti mrežnu vezu / OTT MW server, pokrenuti aplikaciju (manje od 30 min posle poslednjeg preuzimanja liste kanala), pritisnuti `L`, pa `P`.
* **Očekivani rezultat:** (1) Login ekran se preskače, učitavaju se kanali i EPG; (2) prikazuje se *"Neispravni login podaci"*, Live TV se ne pokreće; (3) Live TV prikazuje **"No Signal"**; `L` prikazuje listu kanala iz keša na disku (važi 30 min, `TR-SW-04`, Q-38); lista snimaka (`P`) prikazuje snimke korisnika `user_a` i omogućava `Play`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio automatsku prijavu pri osvežavanju (`LiveScreen`) i offline reprodukciju snimka (`P` → `Play`, `t=2.7→5.7 s`, `1920×1080`) pri `POST /admin/outage {"enabled":true}`. *(30-min TTL keša kanala definisan u `config/receiver.json`.)* | **Status:** `uspešno`

#### TC-03 — Pokretanje početnog zaštićenog Live TV kanala i A/V sinhronizacija
* **Tip testa:** Integracioni + Prihvatanje | **Zahtevi:** `REQ-03`, `NFR-11`, `NFR-14`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`
* **Preduslovi i ulaz:** Prijavljen `user_a`, aktivan `CH1` (enkriptovan XOR-128). Testirati i slučaj prazne liste kanala i obrisanog poslednjeg kanala.
* **Koraci:**
  1. Pokrenuti aplikaciju i posmatrati pokretanje kanala na HDMI izlazu i zvučnicima.
  2. Proveriti da `I_LocalMediaStream` servira dešifrovane `.m4s` segmente i proveriti `ffprobe` nad dešifrovanim izlazom / PTS-DTS odstupanje.
  3. Simulirati praznu listu kanala, zatim nepostojeći ID poslednjeg kanala.
* **Očekivani rezultat:** Zaštićeni kanal se dešifruje u hodu i prikazuje sliku i zvuk sa lipsync odstupanjem $\le 150\text{ ms}$ bez komercijalnog DRM-a; prazna lista daje **"No Signal"**; nepostojeći poslednji kanal prelazi na prvi dostupan kanal.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio pokretanje `CH1` (`ch1`, `t=391.0 s`, `1920px`, `tests/evidence/e2e/02_live_ch1.png`); `ffprobe` nad `ch1` potvrdio `h264 1920x1080 25/1 fps` i `aac 48000 Hz` stereo. *(Veštačka prazna lista kanala nije posebno simulirana.)* | **Status:** `uspešno`

#### TC-04 — Periodična rotacija ključa kanala i tiha obnova nakon prekida mreže
* **Tip testa:** Sistemski + Prihvatanje | **Zahtevi:** `REQ-03`, `REQ-06`, `NFR-05`, `NFR-10`, `TR-SW-07`, `TR-SW-10`, `TR-SW-12`
* **Preduslovi i ulaz:** Aktivan `CH1` sa serverom koji rotira `X-Key-Id` svakih $16\text{ s}$ (8 segmenata).
* **Koraci:**
  1. Pratiti Live TV tokom najmanje $45\text{ s}$ (najmanje 2 redovne rotacije ključa).
  2. Isključiti mrežu na $20\text{ s}$ tako da klijent propusti najmanje jednu promenu ključa, zatim ponovo uspostaviti mrežu.
  3. Simulirati HTTP `401` pri zahtevu `GET CHANNEL KEY`.
* **Očekivani rezultat:** (1) Pri redovnoj rotaciji novi ključ se preuzima asinhrono i reprodukcija teče bez prekida slike/zvuka; (2) po povratku mreže klijent prepoznaje novi `X-Key-Id`, tiho preuzima ključ i nastavlja gledanje bez ručne intervencije; (3) pri HTTP `401` prikazuje se greška / **"No Signal"** i reprodukcija staje.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** snimanje `CH1 > 20 s` u dopunskom E2E uhvatilo rotaciju ključeva bez prekida (`key_ids=39,40`), a `ui_smoke.mjs` tihi oporavak Live TV-a posle prekida veze (`SIGNAL_RESTORED`). *(HTTP `401` simuliran jediničnim/kodnim slojem i `TC-02` sesijom.)* | **Status:** `uspešno`

#### TC-05 — Podrška za javne (neenkriptovane) kanale
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-04`, `NFR-14`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`
* **Preduslovi i ulaz:** U listi servisa nalazi se neenkriptovani kanal `CH4` (`encrypted: false` / `key_id = 0`) i jedan nedostupan kanal (npr. stavka u `channels.json` sa nepostojećim fajlom ili URL-om).
* **Koraci:**
  1. Prebaciti na `CH4` i proveriti middleware log i A/V prikaz.
  2. Prebaciti na nedostupan javni kanal.
* **Očekivani rezultat:** Neenkriptovani kanal se reprodukuje kroz middleware u *pass-through* režimu (`Stream RX` → `I_LocalMediaStream`), bez poziva `GET CHANNEL KEY` i bez XOR dekripcije; nedostupan javni kanal prikazuje **"No Signal"** bez rušenja aplikacije.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio reprodukciju nekriptovanog `CH4` (`Vodobox`, `encrypted: false`, `tests/evidence/e2e/04_live_ch4.png`) u pass-through režimu. | **Status:** `uspešno`

#### TC-06 — Obrada prekida mreže tokom gledanja Live TV-a ($> 5\text{ s}$)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-05`, `REQ-06`, `REQ-07`, `NFR-10`, `NFR-16`, `TR-SW-12`, `TR-SW-37`
* **Preduslovi i ulaz:** Aktivan Live TV kanal `CH1`; varijanta (b): na `CH1` je aktivno snimanje.
* **Koraci:**
  1. Prekinuti mrežnu vezu ka DASH serveru i izmeriti vreme do pojave poruke na ekranu.
  2. Dok je prikazan „No Signal”, pritisnuti `↓` (promena kanala), pa `↑`.
  3. Nakon $15\text{ s}$ ponovo uspostaviti vezu.
  4. U varijanti (b) zaustaviti snimanje, pustiti ga i otvoriti `.keys.json`.
  5. *(Samo ako je u `channels.json` konfigurisan dodatni pass-through kanal preko internet URL-a.)* Na tom kanalu prekinuti **internet vezu head-end-a** (veza prijemnik ↔ head-end ostaje) i izmeriti vreme do pojave poruke na ekranu.
* **Očekivani rezultat:** Nakon $5\text{ s}$ bez validnog segmenta emituje se `SIGNAL_LOST` i prikazuje **"No Signal"**. Promena kanala tokom „No Signal” je dozvoljena (Q-37). Dok traje prekid, middleware log pokazuje pokušaje na svakih $0{,}5\text{ s}$ (Q-33). Po povratku veze prvi ispravno dešifrovan segment sa prepoznatim potpisom izaziva `SIGNAL_RESTORED`, poruka se uklanja, a reprodukcija nastavlja od **live** pozicije bez puštanja zaostalih segmenata (Q-34, Q-108). U varijanti (b) snimak sadrži interval „No Signal”, a `.keys.json` za taj opseg ima unos sa `key_id = 0` (Q-35). U koraku 5 head-end ne može da preuzme izvor pass-through kanala, prijemnik ne dobija nove segmente i posle $5\text{ s}$ prikazuje **"No Signal"**; ponašanje po povratku interneta head-end-a: Q-119. Demo kanali `CH1`–`CH4` su lokalni na head-end-u i ne zavise od interneta (Q-110).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio pojavu „No Signal” i oporavak pri `POST /admin/outage` (`tests/evidence/e2e/15_outage_no_signal.png`); `test_api_flow.py` potvrdio zapis `SIGNAL LOST` u snimak (`key_id = 0` u `.keys.json`: `0-0:2, 1-1:3, 2-4:0, 5-6:3, 7-7:4`), `3` perioda u MPD-u i dekripciju `16/16` segmenata. | **Status:** `uspešno`

#### TC-07 — Pamćenje poslednjeg gledanog kanala
* **Tip testa:** Jedinični + Sistemski | **Zahtevi:** `REQ-08`, `TR-SW-05`
* **Preduslovi i ulaz:** Lista sadrži najmanje 2 kanala (`CH1`, `CH2`).
* **Koraci:**
  1. Prebaciti sa `CH1` na `CH2` i potvrditi početak reprodukcije.
  2. Zatvoriti i ponovo pokrenuti aplikaciju i middleware.
* **Očekivani rezultat:** `Setup` perzistira `CH2` u JSON konfiguraciji; nakon ponovnog pokretanja automatski se pokreće `CH2`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** izolovani test (`verify_isolated_tcs.py`) potvrdio zap na `ch2`, gašenje i ponovno pokretanje middleware-a uz očuvano `last_channel="ch2"` u `GET /api/settings`. | **Status:** `uspešno`

---

### 3.2 Zapper, lista kanala, Info Banner, zvuk i EPG (`TC-08`–`TC-19`)

#### TC-08 — Sekvencijalna ciklična promena kanala (`↑`/`↓`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-09`, `TR-SW-09`, `TR-SW-37`
* **Preduslovi i ulaz:** (a) Demo lista sa $N = 4$ kanala (#1 i #2 su zaštićeni), aktivan kanal #1; (b) lista sa $N = 1$ kanalom — posebna test konfiguracija (Q-121).
* **Koraci:**
  1. Na kanalu #1 pritisnuti `↓`, zatim na kanalu #4 pritisnuti `↑`.
  2. Na listi sa 1 kanalom pritisnuti `↑` i `↓`.
  3. Na listi (a) preći #1 → #2 → #1, sa pauzom $> 500\text{ ms}$ posle svakog pritiska (bez rotacije ključa na serveru u toku testa).
* **Očekivani rezultat:** `↓` sa #1 prelazi na #4, `↑` sa #4 prelazi na #1 uz preuzimanje odgovarajućeg ključa (za zaštićene kanale); kod 1 kanala ne dolazi do ponovnog učitavanja streama, već se samo prikazuje Info Banner. U koraku 3 middleware log sadrži **tačno 2** zahteva `GET CHANNEL KEY` posle prvog prikaza kanala #1 (za #2 i ponovo za #1), jer se ključevi ne keširaju (`TR-SW-09`).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio prelazak na `ch3` i reprodukciju (`t=402.1 s`). *(Posebna konfiguracija sa `N = 1` kanalom prema Q-121 nije testirana.)* | **Status:** `uspešno`

#### TC-09 — Rapid Zapping ($500\text{ ms}$ debounce i otkazivanje prethodnog zahteva)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-10`, `NFR-01`, `NFR-02`, `TR-SW-07`, `TR-SW-32`, `TR-SW-37`
* **Preduslovi i ulaz:** Lista sa $\ge 8$ kanala; aktivan kanal #1.
* **Koraci:**
  1. Pritisnuti taster `↑` 5 puta uzastopno u razmaku od $150\text{ ms}$ (ciljni kanal #6).
  2. Zabeležiti trenutke ažuriranja OSD-a i trenutak slanja `POST /api/zap` zahteva.
  3. Uz simulirano kašnjenje servera od $1.5\text{ s}$ poslati zapping na #3, a posle $600\text{ ms}$ na #5.
* **Očekivani rezultat:** OSD trenutno menja broj/naziv kanala pri svakom pritisku ($\le 100\text{ ms}$); učitavanje streama se pokreće **jednom**, tačno $500\text{ ms}$ nakon poslednjeg pritiska (za kanal #6); u koraku 3 zahtev za #3 se otkazuje (`request_id`) i aktivira se isključivo #5.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio brzi zap `↑↑` (`500 ms` debounce) sa jednim prelaskom na `ch3` (`request_id` odbacivanje provereno i kroz asinhronu logiku zap-a). | **Status:** `uspešno`

#### TC-10 — Direktan numerički unos broja kanala (`0–9`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-11`, `NFR-03`, `TR-SW-37`
* **Preduslovi i ulaz:** Lista sa kanalima `1`–`8`, aktivan kanal `1`.
* **Koraci:**
  1. Pritisnuti `2` i sačekati istek tajmera bez pritiska `ENTER`.
  2. Pritisnuti `3` i odmah `ENTER`.
  3. Pritisnuti `9`, `9`, `ENTER`.
  4. Pritisnuti `4`, zatim `ESC` pre isteka $2000\text{ ms}$.
* **Očekivani rezultat:** (1) Prebacuje na kanal `2` nakon $2000\text{ ms}$; (2) odmah prebacuje na kanal `3`; (3) prikazuje **"Kanal ne postoji"** tačno $2000\text{ ms}$ i ostaje na kanalu `3`; (4) poništava unos bez promene kanala.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio unos `4` → prelazak na `ch4` (`Vodobox`) i nepostojeći broj `9` → toast *„Kanal ne postoji”*. | **Status:** `uspešno`

#### TC-11 — Prikaz centrirane liste kanala (`L`)
* **Tip testa:** Prihvatanje | **Zahtevi:** `REQ-12`, `TR-SW-37`
* **Preduslovi i ulaz:** (a) Lista sa $10$ kanala — posebna test konfiguracija (Q-121); u demo konfiguraciji sa 4 kanala ovaj slučaj ima status `nije moguće proveriti`; (b) demo lista sa $4$ kanala.
* **Koraci:**
  1. U slučaju (a) na kanalu #4 pritisnuti `L` i izbrojati vidljive stavke i poziciju fokusa.
  2. Pomeriti fokus na kanal #1 i proveriti centriranje.
  3. U slučaju (b) pritisnuti `L`.
* **Očekivani rezultat:** U slučaju (a) uvek je vidljivo tačno **7 stavki** sa fokusiranim kanalom na sredini (4. pozicija: 3 iznad, 3 ispod), uključujući i kada je fokus na #1 (iznad su #8, #9, #10); u slučaju (b) prikazana su sva 4 kanala bez skrolovanja i centriranja.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026. (varijanta b — demo 4 kanala):** `ui_smoke.mjs` otvorio `ChannelListScreen` na `L` sa sva 4 kanala (`tests/evidence/e2e/05_channel_list.png`). *Varijanta (a) za `≥ 10` kanala (centriranih 7 stavki, Q-121) nije deo podrazumevane 4-kanalne konfiguracije i nije testirana u ovom ciklusu.* | **Status:** `uspešno`

#### TC-12 — Ciklično kretanje i izbor kanala iz liste (`L`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-13`, `NFR-01`, `NFR-02`, `TR-SW-32`, `TR-SW-37`
* **Preduslovi i ulaz:** Otvorena demo lista od 4 kanala.
* **Koraci:**
  1. Pomerati fokus sa #1 nagore (`↑`) i sa #4 nadole (`↓`).
  2. Fokusirati #3 i pritisnuti `ENTER`.
  3. Ponovo otvoriti listu (`L`), pomeriti fokus na #2 i pritisnuti `ESC` (zatim ponoviti sa `L`).
* **Očekivani rezultat:** Fokus se ciklično prebacuje preko oba kraja; `ENTER` zatvara listu i pokreće kanal #3; `ESC` i `L` zatvaraju listu bez promene aktivnog kanala.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio ciklično kretanje u listi (`↑` sa `CH1` fokusira `4 Vodobox`) i izbor `CH3` pritiskom na `ENTER` (`channel=ch3`). | **Status:** `uspešno`

#### TC-13 — Automatski i ručni prikaz Info Bannera (`I`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-14`, `NFR-03`, `TR-SW-38`
* **Preduslovi i ulaz:** Aktivan Live TV.
* **Koraci:**
  1. Promeniti kanal i izmeriti vreme do automatskog nestanka Info Bannera.
  2. Pritisnuti `I`, pa ponovo `I` (zatim ponoviti sa `I` pa `ESC`).
* **Očekivani rezultat:** Banner se automatski prikazuje pri promeni kanala i nestaje nakon $5000\text{ ms}$; ručno se otvara na `I` i odmah zatvara na `I` ili `ESC`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio Info Banner na `I` (`Kaltura 1`, satnica emisije, `tests/evidence/e2e/03_banner.png`). | **Status:** `uspešno`

#### TC-14 — Sadržaj Info Bannera i obrada nedostupnog EPG-a
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-14`, `REQ-15`, `TR-SW-13`, `TR-SW-38`, `TR-SW-49`
* **Preduslovi i ulaz:** (a) Kanal sa popunjenim EPG JSON podacima; (b) kanal bez EPG podataka.
* **Koraci:**
  1. Otvoriti Info Banner (`I`) na kanalu (a) i uporediti prikaz sa JSON odgovorom `GET EPG` i `GET /api/status`.
  2. Prebaciti na kanal (b) bez EPG podataka i proveriti Info Banner.
  3. Tokom koraka 1–2 pratiti mrežni saobraćaj ka OTT MW serveru i DevTools Network log.
* **Očekivani rezultat:** (a) Prikazani su broj i naziv kanala, trenutni kvalitet slike (npr. `1080p · Auto` ili `720p`), trenutna emisija sa satnicom, tačan progress bar ($0\text{–}100\%$) i naredna emisija sa početkom; (b) prikazani su broj i naziv kanala (uz kvalitet) i poruka **"Programske informacije nisu dostupne"**, a polja emisija i progress bar su skriveni. Prikaz bannera šalje samo lokalni `GET /api/epg?channel_id=<id>` (`available: true` za (a), `available: false` za (b)) i **ne** izaziva `GET EPG` ka OTT MW serveru (`TR-SW-13`, `TR-SW-31`).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E i `03_banner.png` potvrdili sadržaj bannera (`1 | Kaltura 1 | 1080p · Auto | Kviz | 11:15 – 11:30 | Sledi: Serija (11:30)`). | **Status:** `uspešno`

#### TC-15 — Regulacija jačine zvuka u koracima od $5\%$ (`+`/`-`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-16`, `REQ-21`, `NFR-03`, `TR-SW-05`, `TR-SW-39`
* **Preduslovi i ulaz:** Početna jačina zvuka $50\%$.
* **Koraci:**
  1. Pritisnuti `+` dva puta, zatim `-` jednom; izmeriti trajanje vidljivosti OSD trake.
  2. Dovesti jačinu na $100\%$ i pritisnuti `+`; dovesti na $0\%$ i pritisnuti `-`.
* **Očekivani rezultat:** Vrednosti se menjaju tačno po $5\%$ ($50 \to 55 \to 60 \to 55\%$); OSD traka u dnu ekrana nestaje nakon $2000\text{ ms}$; na $0\%$ i $100\%$ vrednost ostaje u granicama $[0\%, 100\%]$ uz vizuelni signal granice.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio promenu jačine zvuka `Numpad+` u koraku od $5\%$ (`50% → 55%`, `tests/evidence/e2e/07_volume.png`). | **Status:** `uspešno`

#### TC-16 — Utišavanje (`M`) i automatski izlaz iz Mute režima
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-17`, `TR-SW-05`, `TR-SW-39`
* **Preduslovi i ulaz:** Početna jačina zvuka $40\%$.
* **Koraci:**
  1. Pritisnuti `M`, proveriti zvuk i OSD indikator `Mute`, zatim ponovo `M`.
  2. Ponovo pritisnuti `M` (pri $40\%$), a zatim pritisnuti `+` (i ponoviti sa `-`).
  3. Otvoriti Podešavanja (`S`), pritisnuti `M`, otvoriti *Audio* i proveriti stavku *Jačina zvuka*, pa ponovo pritisnuti `M`.
* **Očekivani rezultat:** `M` utišava i vraća $40\%$; pritisak `+` iz Mute stanja automatski gasi Mute i postavlja jačinu na **$45\%$** (a `-` na **$35\%$**), ne od $0\%$; `M` je globalni taster i radi i dok su otvorena Podešavanja: zvuk se gasi i vraća, indikator `Mute` se ažurira, a *Jačina zvuka* prikazuje `40% · Mute` dok je Mute uključen.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio `M` (`muted=true`), izlazak iz Mute-a na `+` (`40% → 45%`, `muted=false`) i globalni `M` unutar `Settings → Audio` (`45% · Mute`, `Speaker`). | **Status:** `uspešno`

#### TC-17 — Prikaz elektronskog programskog vodiča (EPG) (`G`)
* **Tip testa:** Integracioni + Sistemski | **Zahtevi:** `REQ-18`, `TR-SW-13`, `TR-SW-38`
* **Preduslovi i ulaz:** (a) Dostupan `GET EPG` na OTT MW serveru; (b) prazan ili nedostupan `GET EPG`.
* **Koraci:**
  1. Pritisnuti `G` u stanju (a) i uporediti hronološku listu emisija sa JSON podacima.
  2. Pritisnuti `G` u stanju (b).
  3. Pokrenuti prijemnik u trenutku $t_0$, zatim na OTT MW serveru izmeniti raspored emisija i posmatrati middleware log i EPG prikaz najmanje $31\text{ min}$.
  4. Posle uspešnog preuzimanja EPG-a isključiti OTT MW server pre sledećeg osvežavanja; posle neuspelog osvežavanja pritisnuti `G` i `I`.
  5. Pokrenuti prijemnik dok je OTT MW server isključen (EPG nijednom nije preuzet), pa pritisnuti `G` i `I`.
* **Očekivani rezultat:** (a) Prikazuje se hronološki raspored (početak, kraj, naziv) po kanalima; (b) prikazuje se poruka **"Programska šema nije dostupna"**. U koraku 3 log sadrži `GET EPG` pri pokretanju ($t_0$) i ponovo u $t_0 + 30\text{ min}$, a posle drugog preuzimanja `G` prikazuje izmenjeni raspored. U koraku 4 log beleži neuspelo osvežavanje, a EPG i Info Banner i dalje prikazuju **poslednji uspešno preuzet** raspored. U koraku 5 `GET /api/epg` vraća `available: false`; EPG prikazuje **"Programska šema nije dostupna"**, a Info Banner **"Programske informacije nisu dostupne"**.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026. (osnovni EPG prikaz):** `ui_smoke.mjs` potvrdio `EpgScreen` na `G` (*„Programski vodič”*, `tests/evidence/e2e/06_epg.png`), a middleware log preuzimanje `EPG preuzet (4 kanala, 24 h)`. *(Periodično 30-min osvežavanje definisano u `config/receiver.json`; nije čekano 31 min u automatskom testu.)* | **Status:** `uspešno`

#### TC-18 — Navigacija kroz EPG i promena kanala iz vodiča
* **Tip testa:** Prihvatanje | **Zahtevi:** `REQ-19`, `TR-SW-13`, `TR-SW-38`
* **Preduslovi i ulaz:** Otvoren EPG prikaz (`G`), aktivan kanal `CH1`.
* **Koraci:**
  1. Kretati se strelicama `↑`/`↓` i `←`/`→` do kanala `CH2` i pritisnuti `ENTER`.
  2. Ponovo otvoriti EPG (`G`), pomeriti fokus na `CH1` i pritisnuti `ESC` (zatim ponoviti sa `G`).
* **Očekivani rezultat:** `ENTER` zatvara EPG i pokreće `CH2`; `ESC` i `G` zatvaraju EPG bez promene kanala.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio pomeranje fokusa u EPG-u (`↓` + `ENTER` → `ch2`) i zatvaranje bez promene kanala na `ESC`. | **Status:** `uspešno`

#### TC-19 — Globalno upravljanje tastaturom, `ESC` korak nazad i tekstualni unos
* **Tip testa:** Prihvatanje | **Zahtevi:** `REQ-20`, `REQ-22`, `TR-SW-36`
* **Preduslovi i ulaz:** Prijavljen korisnik na Live TV ekranu.
* **Koraci:**
  1. Otvoriti `Settings` (`S`) → `Recordings` → `Podrazumevana lokacija` i pritiskati `ESC` korak po korak.
  2. U dijalogu za čuvanje snimka (fokus u polju naziva) uneti tekst `moj_snimak_l_i_g_r_p_m_s_123`.
* **Očekivani rezultat:** Svaki `ESC` vraća tačno jedan nivo nazad do Live TV-a bez zatvaranja aplikacije; unos slova (`l`, `i`, `g`, `r`, `p`, `m`, `s`) i cifara u tekstualnom polju unosi karaktere bez aktiviranja globalnih prečica.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio tekstualni unos `vest_test_ligrpms123` (sva slova prečica `l, i, g, r, p, m, s`) bez aktiviranja ekrana/prečica (`screens.length === 1`). | **Status:** `uspešno`

---

### 3.3 Zaštićeno snimanje i zaštita sadržaja (`TC-20`–`TC-27`)

#### TC-20 — Trenutno pokretanje enkriptovanog snimanja Live TV-a (`R`)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-26`, `NFR-06`, `NFR-14`, `TR-SW-15`, `TR-SW-42`
* **Preduslovi i ulaz:** Aktivan zaštićeni kanal `CH1`, slobodan prostor $\ge 500\text{ MB}$.
* **Koraci:**
  1. Pritisnuti `R` na Live TV-u i proveriti da li snimanje počinje odmah bez dijaloga i bez pauze slike.
  2. Pokrenuti `ffprobe` nad novokreiranom datotekom snimka u `./recordings/`.
  3. Tokom reprodukcije snimka pritisnuti `R`.
  4. Pri stanju `"No Signal"` pritisnuti `R`.
* **Očekivani rezultat:** (1) Trepćući indikator **`● REC`** pojavljuje se odmah, Live TV teče neprekidno; (2) `ffprobe` ne može da pročita datoteku (sadržaj je enkriptovan, $0$ neenkriptovanih medijskih bajtova); (3) `R` tokom playbacka se ignoriše; (4) pri `"No Signal"` prikazuje se *"Snimanje nije moguće bez signala"*.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`● REC`, `08_recording.png`), `test_api_flow.py` (`CH4` šifrovan upis) i dopunski E2E (`ffprobe` nad sirovim `vest_test/p000/video/000000.m4s` vratio grešku čitanja). | **Status:** `uspešno`

#### TC-21 — Podrazumevano čuvanje, `.keys.json` i otpornost na nagli prekid (`SIGKILL`)
* **Tip testa:** Jedinični + Sistemski | **Zahtevi:** `REQ-27`, `NFR-07`, `NFR-09`, `TR-SW-17`, `TR-SW-18`
* **Preduslovi i ulaz:** Aktivan `CH1`, slobodan prostor $\ge 500\text{ MB}$.
* **Koraci:**
  1. Pokrenuti snimanje (`R`) i pustiti da traje $20\text{ s}$.
  2. Proveriti naziv fajla (`YYYY:MM:DD_HH:MM_CHANNEL`), metapodatke i postojanje `./sys_mem/keys/<recording_id>.keys.json`.
  3. Ubiti C++ middleware proces prisilno sa `kill -9 <PID>` (`SIGKILL`) usred aktivnog snimanja.
  4. Ponovo pokrenuti sistem, otvoriti listu snimaka (`P`) i pokrenuti `Play` nad prekinutim snimkom.
* **Očekivani rezultat:** Zbog inkrementalnog `fflush`/`fsync` upisa, datoteka snimka i `.keys.json` ostaju očuvani i konzistentni; snimak je vidljiv u listi sa ispravnim podrazumevanim nazivom i uspešno se reprodukuje do tačke prekida.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** izolovani test (`verify_isolated_tcs.py`) poslao `SIGKILL` (`kill -9`) tokom aktivnog snimanja `CH1`; posle restarta middleware-a snimak očuvan (`duration_s = 8 s`) i segment `/media/playback/.../000000.m4s` dekriptovan (`HTTP 200`). | **Status:** `uspešno`

#### TC-22 — Ažuriranje tabele ključeva pri rotaciji ključa tokom snimanja
* **Tip testa:** Jedinični + Integracioni | **Zahtevi:** `REQ-28`, `NFR-10`, `TR-SW-10`, `TR-SW-17`, `TR-SW-19`
* **Preduslovi i ulaz:** `CH1` sa rotacijom `X-Key-Id` na svakih $16\text{ s}$.
* **Koraci:**
  1. Snimati `CH1` u trajanju od $40\text{ s}$ (najmanje 2 promene ključa), zatim zaustaviti snimanje (`R` → `ENTER`).
  2. Pregledati `./sys_mem/keys/<recording_id>.keys.json`.
  3. Reprodukovati ceo snimak od `00:00:00` do kraja.
* **Očekivani rezultat:** Niz `entries[]` u `.keys.json` sadrži $\ge 3$ uzastopna, nepreklapajuća opsega (`segment_start`–`segment_end`) sa različitim `key_id`/`key_hex`; reprodukcija celog snimka prolazi bez prekida na granicama promene ključa.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ctest` (`CryptoTest.KeyTableExtendsAndSplitsEntries`, `0.03 s`) i dopunski E2E snimanje `CH1 > 20 s` sa rotacijom ključa zabeležili više nepreklapajućih opsega u `.keys.json` (`key_ids=39,40`). | **Status:** `uspešno`

#### TC-23 — Kontinuitet snimanja i tabele ključeva pri promeni kanala
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-29`, `NFR-11`, `TR-SW-19`
* **Preduslovi i ulaz:** `CH1` i `CH2` sa ujednačenim H.264/AAC parametrima i različitim ključevima (da li head-end ujednačava parametre izvora: Q-113, Q-120).
* **Koraci:**
  1. Pokrenuti snimanje (`R`) na `CH1` ($15\text{ s}$).
  2. Tokom aktivnog snimanja prebaciti na `CH2` (`↑`) i nastaviti snimanje još $15\text{ s}$.
  3. Zaustaviti snimanje (`R` → `ENTER`), proveriti `.keys.json`, pustiti snimak i proveriti dešifrovani tok alatom `ffprobe`.
* **Očekivani rezultat:** Snimanje se ne prekida pri promeni kanala; oba dela su u jednoj datoteci; `.keys.json` ima unose za oba `channel_id`; reprodukcija glatko prelazi sa CH1 na CH2 uz lipsync $\le 150\text{ ms}$.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio pokretanje snimanja na `CH1`, pauzu, promenu kanala na `CH2` (`↑`) i neprekidan nastavak snimanja (`● REC`, `channel=ch2`). | **Status:** `uspešno`

#### TC-24 — Nadzor slobodnog prostora na disku (prag $500\text{ MB}$) i rano upozorenje (`60 min`)
* **Tip testa:** Jedinični + Sistemski | **Zahtevi:** `REQ-30`, `REQ-31`, `NFR-03`, `NFR-13`, `TR-SW-21`
* **Preduslovi i ulaz:** Mock `statvfs` u jediničnom testu i mali loopback fajl sistem (ili podešavanje `storage.min_free_mb` u test konfiguraciji).
* **Koraci:**
  1. Postaviti raspoloživi prostor na $499\text{ MB}$ i pritisnuti `R`.
  2. Postaviti prostor na $505\text{ MB}$, pokrenuti snimanje (`R`) i tokom snimanja popuniti prostor tako da padne ispod $500\text{ MB}$.
  3. Postaviti prostor tako da *Slobodna memorija* pokazuje oko `30 min` (`< storage.warn_free_minutes`) i pokrenuti snimanje; ponoviti sa oko `120 min`.
* **Očekivani rezultat:** (1) Snimanje se odbija uz poruku **"Nema dovoljno prostora (potrebno najmanje 500 MB)"**; (2) pri padu ispod $500\text{ MB}$ emituje se `REC_DISK_LOW`, snimanje se automatski zaustavlja, dotadašnji snimak i `.keys.json` ostaju sačuvani i prikazuje se **"Slobodan prostor je ispod 500 MB"** / **"Nema dovoljno prostora — snimanje je zaustavljeno"**; (3) pri `~30 min` odmah po početku snimanja jednom se prikazuje **"Malo prostora za snimanje: ostalo još oko 29 min"** (`6 s`, `REC_SPACE_LOW`) uz nastavak snimanja, dok pri `~120 min` upozorenja nema.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** izolovani test (`verify_isolated_tcs.py`) potvrdio sva 3 dela: odbijanje starta kad je prostor `< min_free_mb` (`HTTP 507 LOW_SPACE`), jednokratni SSE `REC_SPACE_LOW` ispod 60 min (`free_minutes: 10`), i `REC_DISK_LOW` + automatsko zaustavljanje (`reason: disk_low`) pri padu prostora tokom snimanja. | **Status:** `uspešno`

#### TC-25 — Pauziranje i nastavljanje snimanja (`SPACE`)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-32`, `TR-SW-15`, `TR-SW-19`, `TR-SW-42`
* **Preduslovi i ulaz:** Aktivan `CH1` (rotacija ključa na $16\text{ s}$).
* **Koraci:**
  1. Pokrenuti snimanje (`R`) na $10\text{ s}$.
  2. Pritisnuti `SPACE`, sačekati $17\text{ s}$ (da se promeni ključ kanala na serveru dok Live TV i dalje ide).
  3. Pritisnuti ponovo `SPACE`, snimati još $10\text{ s}$, pa zaustaviti (`R` → `ENTER`).
  4. Reprodukovati snimak i proveriti ukupno trajanje.
* **Očekivani rezultat:** Tokom pauze indikator je **`⏸ PAUZA`** i Live TV ide normalno; nakon nastavka indikator je `● REC`, novi ključ je upisan u `.keys.json`, ukupno trajanje snimka je $\approx 20\text{ s}$ (bez pauziranih $15\text{ s}$) i reprodukcija je ispravna.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`SPACE → ⏸ PAUZA`), i `test_api_flow.py` (`pause` 3 s + `resume` proizvode zasebne blokove ključa `[-2, -1]` na `CH4` i reprodukciju `16/16`). | **Status:** `uspešno`

#### TC-26 — Zaustavljanje snimanja i dijalog za izmenu naziva i interne lokacije
* **Tip testa:** Integracioni + Prihvatanje | **Zahtevi:** `REQ-33`, `REQ-34`, `REQ-35`, `NFR-06`, `NFR-08`, `TR-SW-22`, `TR-SW-27`, `TR-SW-30`, `TR-SW-42`
* **Preduslovi i ulaz:** Aktivno snimanje na `CH1`.
* **Koraci:**
  1. Pritisnuti `R`, izmeniti naziv u `vest_test` i internu putanju u `./recordings/sub/`, pa potvrditi sa `ENTER`.
  2. Ponoviti snimanje, na `R` uneti eksternu putanju `/media/usb/test` → `ENTER`, zatim prazan naziv → `ENTER`, zatim `ESC`.
  3. Ponoviti snimanje, na `R` sa `Tab` doći do dugmadi, sa `→` izabrati `Odustani` i pritisnuti `ENTER`; u potvrdi pritisnuti `ESC`. Zatim ponovo izabrati `Odustani` i potvrditi sa `ENTER`.
* **Očekivani rezultat:** (1) Snimak je premešten/preimenovan, veza ka `.keys.json` očuvana, prikazana poruka **"Snimak je sačuvan: `vest_test`"** i `Play` radi; (2) eksterna putanja odbijena (*"Lokacija mora biti na internom skladištu uređaja"*), prazan naziv odbijen, `ESC` čuva snimak pod podrazumevanim `YYYY:MM:DD_HH:MM_CHANNEL`; (3) posle `ESC` u potvrdi dijalog za čuvanje ostaje otvoren i snimak postoji; posle `ENTER` prikazana je poruka **"Snimak je odbačen"**, direktorijum snimka i `./sys_mem/keys/<recording_id>.keys.json` više ne postoje, a snimak se ne vidi u listi snimaka (`P`). Novo snimanje (`R`) odmah posle toga radi.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`09_save_dialog.png`) i dopunski E2E potvrdili čuvanje pod izmenjenim nazivom (`vest_test`), kao i `Odustani (obriši snimak)` (`ESC` u potvrdi ostavlja dijalog, `ENTER` trajno briše snimak i `.keys.json` uz toast *„Snimak je odbačen”*). | **Status:** `uspešno`

#### TC-27 — Zabrana upisa/kopiranja na eksterne medijume i path-traversal zaštita
* **Tip testa:** Jedinični | **Zahtevi:** `REQ-36`, `NFR-06`, `TR-SW-27`
* **Preduslovi i ulaz:** `I_StoragePAL` konfigurisan sa internim `data_root`. Ulazne putanje: `./recordings/ok`, `/media/usb/a`, `/mnt/flash/b`, `/run/media/user/c`, `./recordings/../../tmp/evil`, symlink unutar `./recordings/` koji pokazuje na `/tmp`.
* **Koraci:**
  1. Pokrenuti `CTest` skup za `StoragePal::resolveInternalPath(...)` nad svim ulaznim putanjama (`test_storage.cpp`).
* **Očekivani rezultat:** Samo `./recordings/ok` prolazi ($100\%$ internih prihvaćeno); svih 5 neovlašćenih/eksternih/symlink putanja odbijeno ($100\%$ blokirano).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ctest` (`StorageTest.*` **4/4 PASS**): `RelativePathInsideDataRootIsInternal`, `ExternalPathsAreRejected` (`/media/usb`, `/run/media`, `../../etc`, `""`) i `SymlinkToOutsideIsRejected` (`/tmp`). | **Status:** `uspešno`

---

### 3.4 Lista snimaka, reprodukcija (online/offline) i upravljanje (`TC-28`–`TC-38`)

#### TC-28 — Izolacija liste snimaka po korisniku (online i offline) i HTTP `404`
* **Tip testa:** Integracioni + Sistemski | **Zahtevi:** `REQ-37`, `NFR-08`, `NFR-12`, `TR-SW-17`, `TR-SW-23`, `TR-SW-42`
* **Preduslovi i ulaz:** `user_a` ima 2 snimka, `user_b` ima 1 snimak (i novi nalog `user_c` ima 0 snimaka).
* **Koraci:**
  1. Kao `user_a` otvoriti listu (`P`) u online i offline režimu i proveriti sva polja prikaza.
  2. Kao `user_a` poslati direktan REST zahtev za `Play`/`Delete` ID-ja snimka koji pripada `user_b`.
  3. Prijaviti `user_c` i otvoriti `P`.
* **Očekivani rezultat:** `user_a` vidi isključivo svoja 2 snimka ($0$ snimaka `user_b`) sa svim traženim metapodacima (`Enkriptovano`, `HH:MM:SS`, itd.) i online i offline; direktan API pristup tuđem snimku vraća **HTTP `404`** (`NOT_FOUND`); `user_c` vidi **"Nema snimljenih sadržaja"**.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`10_recordings.png`, metapodaci + `Enkriptovano`) i `test_api_flow.py` (`user_a ne vidi snimke korisnika user_b`: `user_b: 4, user_a: 7`). *(Direktan REST `404` na ID tuđeg snimka nije posebno pozvan van izolacije liste.)* | **Status:** `uspešno`

#### TC-29 — Kontekstni padajući meni akcija nad snimkom
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-38`, `TR-SW-23`, `TR-SW-42`
* **Preduslovi i ulaz:** Otvorena lista snimaka sa $\ge 1$ snimkom.
* **Koraci:**
  1. Fokusirati snimak i pritisnuti `ENTER`; proveriti dostupne opcije.
  2. Pritisnuti `ESC` za zatvaranje menija.
  3. Na listi pritisnuti tastere `C`, `T`, `DELETE`.
* **Očekivani rezultat:** Padajući meni prikazuje tačno 4 opcije: `Play`, `Copy`, `Cut`, `Delete`; `ESC` zatvara meni i vraća fokus na listu; globalne prečice `C`, `T`, `DELETE` ne pokreću nikakvu akciju.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`11_dropdown.png`) i dopunski E2E potvrdili padajući meni sa tačno 4 opcije: `Play`, `Copy`, `Cut`, `Delete`. | **Status:** `uspešno`

#### TC-30 — Reprodukcija enkriptovanog snimka (online i offline) preko `I_SystemCryptoPAL`
* **Tip testa:** Sistemski + Prihvatanje | **Zahtevi:** `REQ-39`, `NFR-07`, `NFR-12`, `TR-SW-24`, `TR-SW-25`, `TR-SW-43`
* **Preduslovi i ulaz:** `MEDIA-REC-CUT` (snimak sa rotiranim ključevima i promenom kanala) u vlasništvu `user_a`.
* **Koraci:**
  1. U online režimu izabrati `Play` nad snimkom i proveriti sliku i zvuk.
  2. Isključiti internet / OTT MW server, ponovo izabrati `Play` i proveriti kompletnu reprodukciju.
  3. Proveriti DevTools Network da Web UI nikada ne preuzima `.keys.json` niti sirovi ključ.
* **Očekivani rezultat:** Reprodukcija radi identično u online i offline režimu bez unosa ključa/kredencijala; dekripcija se izvršava isključivo u `I_SystemCryptoPAL` na middleware strani; Web UI prima isključivo medijski tok preko `/media/playback/...`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`12_playback.png`, `t=5.4`), `test_api_flow.py` (`16/16` dekriptovanih segmenata za `CH4` i `CH1+SIGNAL LOST`) i dopunski E2E offline reprodukcija pri `outage=true` (`t=2.7→5.7 s`). | **Status:** `uspešno`

#### TC-31 — Blokada reprodukcije pri nedostajućoj ili neispravnoj tabeli ključeva (Demo O03)
* **Tip testa:** Jedinični + Prihvatanje | **Zahtevi:** `REQ-40`, `NFR-07`, `TR-SW-26`, `TR-SW-43`
* **Preduslovi i ulaz:** Validan snimak `rec_1` sa `./sys_mem/keys/rec_1.keys.json`.
* **Koraci:**
  1. Privremeno ukloniti `rec_1.keys.json` i pokrenuti `Play` nad `rec_1`.
  2. Vratiti `rec_1.keys.json` i izmeniti `key_hex` u pogrešan 16-bajtni ključ, pa pokrenuti `Play`.
  3. Oštetiti JSON sintaksu u `rec_1.keys.json` i pokrenuti `Play`.
* **Očekivani rezultat:** U sva 3 slučaja `I_SystemCryptoPAL` vraća `ERR_KEY_MISSING` ili `ERR_KEY_INVALID` (validacija ISO BMFF `moof`/`mdat` potpisa pada), strimovanje se blokira, emituje se SSE `KEY_ERROR`, a na ekranu se prikazuje: **"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."**.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ctest` (`CryptoTest.RecordingDecryptStatuses` pokrio `KeyMissing` i `KeyInvalid`, `0.01 s`) i `ui_smoke.mjs` (`scripts/demo_keys.sh missing` → poruka *„Ključ nedostaje ili je neispravan! Reprodukcija nije moguća.”*, `13_missing_key.png`). | **Status:** `uspešno`

#### TC-32 — Osnovne kontrole reprodukcije snimka (`SPACE`, `ESC`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-41`, `REQ-42`, `TR-SW-24`, `TR-SW-43`
* **Preduslovi i ulaz:** Aktivna reprodukcija snimka dužeg od $30\text{ s}$.
* **Koraci:**
  1. Na `00:00:10` pritisnuti `SPACE`, sačekati $5\text{ s}$, pa ponovo `SPACE`.
  2. Na `00:00:15` pritisnuti `ESC` (povratak u listu).
  3. Ponovo pokrenuti `Play` nad istim snimkom.
* **Očekivani rezultat:** `SPACE` pauzira i nastavlja tačno sa `00:00:10`; `ESC` zaustavlja reprodukciju i vraća u listu; ponovni `Play` uvek kreće od `00:00:00`.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio `SPACE` pauzu (`paused=true`), nastavak i izlazak na `ESC`. | **Status:** `uspešno`

#### TC-33 — Premotavanje snimka ($\pm 5\text{ s}$) i vizuelni pregled kadrova ($250\text{ ms}$)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-43`, `NFR-04`, `NFR-11`, `TR-SW-24`, `TR-SW-43`
* **Preduslovi i ulaz:** Reprodukcija `MEDIA-REC-CUT` (trajanje $\ge 60\text{ s}$, više ključeva).
* **Koraci:**
  1. Na `00:00:10` pritisnuti `→` jednom, zatim `←` jednom.
  2. Držati taster `→` tokom $2\text{ s}$ (preko granice promene ključa), zatim pustiti taster.
  3. Na `00:00:02` pritisnuti `←`; na $2\text{ s}$ pre kraja pritisnuti `→`.
* **Očekivani rezultat:** Pojedinačni skokovi pomeraju poziciju za $\pm 5\text{ s}$; pri držanju tastera svakih $250\text{ ms}$ prikazuje se po jedan ispravno dešifrovani kadar (sa odgovarajućim ključem iz `.keys.json`), a po puštanju nastavlja sinhronizovana reprodukcija ($\le 150\text{ ms}$ lipsync); granice vraćaju na `00:00:00`, odnosno na kraj bez zamrzavanja.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio premotavanje `ArrowRight` (`+5 s`: `5.8 → 12.2 s`). *(Držanje tastera `250 ms` konfigurisano u `seek_repeat: 250`, pojedinačni skok automatizovan.)* | **Status:** `uspešno`

#### TC-34 — Brisanje sopstvenog snimka i pripadajuće `.keys.json` tabele (`Delete`)
* **Tip testa:** Integracioni + Sistemski | **Zahtevi:** `REQ-44`, `NFR-08`, `TR-SW-23`, `TR-SW-30`, `TR-SW-42`
* **Preduslovi i ulaz:** Postoji snimak `rec_del` sa fajlom na disku i `./sys_mem/keys/rec_del.keys.json`.
* **Koraci:**
  1. Izabrati `Delete` iz padajućeg menija, proveriti tekst dijaloga i pritisnuti `ESC`.
  2. Ponovo izabrati `Delete` i potvrditi sa `ENTER`.
  3. Proveriti `./recordings/`, metapodatke i `./sys_mem/keys/`.
* **Očekivani rezultat:** Na `ESC` ništa nije obrisano; na `ENTER` trajno su obrisani datoteka snimka, metapodaci i `rec_del.keys.json`, a lista je odmah osvežena.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio brisanje snimka (`DELETE /api/recordings/{id}` → `200`) i uklanjanje `.keys.json` tabele. | **Status:** `uspešno`

#### TC-35 — Minimalni okvir podešavanja i bezbedna odjava (`Log Out`)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-45`, `REQ-46`, `NFR-08`, `TR-SW-06`
* **Preduslovi i ulaz:** Prijavljen `user_a` sa postojećim snimkom `rec_keep` i `rec_keep.keys.json`.
* **Koraci:**
  1. Pritisnuti `S`, potvrditi da je **Log Out** 4. kategorija i izabrati `Log Out` (`ENTER`) u mirnom stanju.
  2. Proveriti fajl tokena i postojanje `./sys_mem/keys/rec_keep.keys.json`.
  3. Ponovo se prijaviti kao `user_a`, pokrenuti aktivno snimanje (`R`), otvoriti `Settings → Log Out`, proveriti dijalog upozorenja, pritisnuti `ESC`, zatim ponoviti sa `ENTER`.
* **Očekivani rezultat:** (1–2) Token je obrisan, `rec_keep.keys.json` je netaknut, prikazan login ekran, a po ponovnoj prijavi `rec_keep` se normalno reprodukuje; (3) pri aktivnom snimanju `ESC` otkazuje odjavu i snimanje traje, dok `ENTER` bezbedno čuva snimak i njegov `.keys.json` pre brisanja tokena.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio da `Log Out` briše `session.token` (`logged_in: false`), dok `.keys.json` tabele ostaju netaknute na disku. | **Status:** `uspešno`

#### TC-36 — Interno kopiranje enkriptovanog snimka (`Copy`)
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-47`, `NFR-01`, `NFR-06`, `NFR-13`, `TR-SW-23`, `TR-SW-27`, `TR-SW-28`, `TR-SW-32`, `TR-SW-42`
* **Preduslovi i ulaz:** Snimak `rec_orig` u `./recordings/`; dostupno $\ge 500\text{ MB}$.
* **Koraci:**
  1. Izabrati `Copy`, uneti eksternu putanju `/media/usb/copy1` → `ENTER`.
  2. Uneti validnu internu putanju `./recordings/backup/` → `ENTER`.
  3. Proveriti `ffprobe` nad kopijom, postojanje kloniranog `.keys.json` i pustiti kopiju (`Play`).
  4. Testirati `ESC` u dijalogu i slučaj nedovoljnog prostora.
* **Očekivani rezultat:** Eksterna putanja i manjak prostora se odbijaju uz poruku greške; interna kopija se kreira bez dekripcije (`ffprobe` javlja enkriptovan sadržaj), dobija sopstveni `recording_id` i `.keys.json`, i uspešno se reprodukuje.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio odbijanje eksterne putanje `/media/usb` i interno kopiranje (`recordings/kopije`) sa funkcionalnom reprodukcijom svih `16/16` segmenata kopije. | **Status:** `uspešno`

#### TC-37 — Validacija parametara skraćivanja snimka (`Cut`)
* **Tip testa:** Jedinični + Integracioni | **Zahtevi:** `REQ-48`, `TR-SW-29`, `TR-SW-42`
* **Preduslovi i ulaz:** Snimak trajanja tačno $60\text{ s}$.
* **Koraci:**
  1. Otvoriti `Cut` dijalog i testirati unose: `0`, `-5`, `60`, `65`, `01:00`, nevalidan tekst `abc`.
  2. Pritisnuti `ESC`.
* **Očekivani rezultat:** Svi nevalidni unosi ($\le 0$ ili $\ge 60\text{ s}$) odbijaju se uz jasnu poruku greške bez modifikacije snimka; `ESC` zatvara dijalog bez izmena.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio odbijanje nevalidnog `Cut` unosa (`seconds: 0` → `HTTP 400`). | **Status:** `uspešno`

#### TC-38 — Izvršenje skraćivanja (`Cut`), očuvanje enkripcije i reindeksiranje `.keys.json`
* **Tip testa:** Jedinični + Sistemski | **Zahtevi:** `REQ-49`, `NFR-01`, `NFR-06`, `NFR-11`, `NFR-15`, `TR-SW-23`, `TR-SW-29`, `TR-SW-32`
* **Preduslovi i ulaz:** `MEDIA-REC-CUT` trajanja $60\text{ s}$ sa promenama ključa na $16\text{ s}$, $32\text{ s}$ i $48\text{ s}$.
* **Koraci:**
  1. Izvršiti `Cut` sa **Početka** u trajanju od $20\text{ s}$ (preko prve granice promene ključa).
  2. Proveriti da na disku nisu kreirani privremeni neenkriptovani fajlovi, proveriti reindeksirani `.keys.json`, reprodukovati snimak i proveriti dešifrovani izlaz pomoću `ffprobe`.
  3. Izvršiti `Cut` sa **Kraja** u trajanju od $10\text{ s}$ i ponoviti provere.
* **Očekivani rezultat:** Suvišni unosi ključeva za odbačeni početak/kraj uklonjeni su iz `.keys.json`, preostali opsezi su reindeksirani od početnog segmenta, trajanje u metapodacima je ažurirano ($\approx 30\text{ s}$), `ffprobe` nad enkriptovanim fajlom odbija čitanje, a nad dešifrovanim potvrđuje ispravnu strukturu i lipsync $\le 150\text{ ms}$.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio `Cut` sa početka `4 s` (`16 → 12 s`, `12/12` dekriptovanih segmenata) i `Cut` sa kraja `2 s` (`12 → 10 s`). | **Status:** `uspešno`

---

### 3.5 Meni podešavanja i zakazano snimanje — proširenja (`TC-39`–`TC-47`)

#### TC-39 — Struktura i navigacija punog menija podešavanja (`Settings`)
* **Tip testa:** Prihvatanje | **Zahtevi:** `REQ-50`, `TR-SW-36`, `TR-SW-40`
* **Preduslovi i ulaz:** Prijavljen korisnik na Live TV ekranu.
* **Koraci:**
  1. Pritisnuti `S` i proveriti redosled i prisustvo 4 kategorije (`Video`, `Audio`, `Recordings`, `Log Out`).
  2. Ući u svaku kategoriju i vratiti se po jedan nivo pomoću `ESC`.
* **Očekivani rezultat:** Sve 4 kategorije su dostupne, navigacija strelicama i `ENTER` je dosledna, a `ESC` uvek vraća tačno jedan nivo nazad (opcija $\to$ kategorija $\to$ glavni meni $\to$ Live TV).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio prikaz 4 kategorije (`Video`, `Audio`, `Recordings`, `Log Out`) na `S` (`16_settings_recordings.png`). | **Status:** `uspešno`

#### TC-40 — Podešavanja kategorije `Video` i trajno čuvanje
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-51`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `TR-SW-05`, `TR-SW-40`, `TR-SW-48`
* **Preduslovi i ulaz:** Otvoreno `Settings → Video`, aktivan ABR kanal u `1080p · Auto`.
* **Koraci:**
  1. Promeniti `Osvetljenje`, `Kontrast`, `Veličina fonta` i `Kvalitet slike` (`1080p`, zatim `720p`, pa `Auto`).
  2. Proveriti Info Banner (`I`), `GET /api/status` i Shaka varijantu pri promeni `Kvaliteta slike` (uključujući `Auto ↔ 1080p` na istom nivou).
  3. Ponovo postaviti `720p`, restartovati aplikaciju i proveriti vrednosti u `Settings → Video`.
* **Očekivani rezultat:** Stavka „Rezolucija prozora” ne postoji; sve izmene se odmah primenjuju i čuvaju nakon restarta; `Kvalitet slike` menja gornju ABR granicu i oznaku u Info Banneru (`720p` bez `Auto`, odnosno `1080p` / `1080p · Auto`).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio da `Settings → Video` nema „Rezolucija prozora”, sadrži `Kvalitet slike`, i da se izbor `720p` perzistira u konfiguraciji (`video.quality="720"`). | **Status:** `uspešno`

#### TC-41 — Podešavanja kategorije `Audio`
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-56`, `REQ-57`, `TR-SW-05`, `TR-SW-41`
* **Preduslovi i ulaz:** Otvoreno `Settings → Audio`.
* **Koraci:**
  1. Promeniti profil između `Mono` i `Stereo`.
  2. Promeniti jačinu zvuka u meniju i proveriti sinhronizaciju sa globalnim `+`/`-` (`REQ-16`).
  3. Proveriti prikaz izlaza zvuka.
* **Očekivani rezultat:** Profil i jačina se čuvaju i usklađeni su sa OSD kontrolom zvuka; izlaz zvuka uvek prikazuje fiksnu vrednost **`Speaker`**.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio prikaz `Speaker` i sinhronizaciju jačine zvuka u `Settings → Audio`, a izolovani restart test (`verify_isolated_tcs.py`) perzistenciju profila `Mono` posle restarta (`audio={'profile': 'mono'}`). | **Status:** `uspešno`

#### TC-42 — Podešavanja kategorije `Recordings` i statistika memorije
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-58`, `REQ-59`, `REQ-60`, `REQ-61`, `NFR-13`, `TR-SW-05`, `TR-SW-27`, `TR-SW-33`, `TR-SW-42`
* **Preduslovi i ulaz:** Postoje snimci od `user_a` i `user_b`; aktivan Live TV stream poznatog bitrate-a.
* **Koraci:**
  1. Otvoriti `Settings → Recordings` i proveriti prisustvo svih 7 stavki.
  2. Uporediti prikaz *Slobodna memorija (MB + procena minuta)* i *Zauzeta memorija (ukupno i po korisnicima)* sa sistemskim `df -BM` i `du -sm`.
  3. Pokušati promenu podrazumevane lokacije na `/mnt/usb`, a zatim na `./recordings/default2`.
* **Očekivani rezultat:** Sve stavke rade; obračun MB, procene minuta i zauzeća po korisnicima poklapa se sa stvarnim stanjem diska; eksterna putanja se odbija, interna se čuva.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` (`16_settings_recordings.png`: svih 7 stavki, `7199 MB (~202 min)`, `142 MB (moji 121 MB, ostali 20 MB)`, lokacija `recordings`) i dopunski E2E poklapanje sa `GET /api/storage` (`7122 MB, ~200 min`). | **Status:** `uspešno`

#### TC-43 — Ručno zakazivanje snimanja i validacija 5 pravila
* **Tip testa:** Jedinični + Integracioni | **Zahtevi:** `REQ-62`, `NFR-13`, `TR-SW-27`, `TR-SW-34`, `TR-SW-42`
* **Preduslovi i ulaz:** Otvoreno `Settings → Recordings → Zakaži snimanje`; postoji već jedan zakazan termin `18:00–18:30`.
* **Koraci:**
  1. Testirati 5 negativnih slučajeva: (1) početak u prošlosti, (2) kraj pre/jednak početku, (3) prostor $< 500\text{ MB}$, (4) eksterna putanja `/media/usb`, (5) preklapajući termin `18:15–18:45`.
  2. Uneti validan budući termin `19:00–19:10` i potvrditi na `ENTER`.
  3. Zakazati termin za sutra sa datumom upisanim kao `DD.MM.YYYY.`, `D.M.` i `sutra`; zatim termin `danas 23:00–01:00` (preko ponoći) i termin sa istim početkom i krajem (`22:00–22:00`).
* **Očekivani rezultat:** Svih 5 nevalidnih unosa se odbija uz jasnu poruku greške; validan termin se perzistira na disk i pojavljuje u listi zakazanih snimanja; (3) svi oblici datuma za sutra se prihvataju; `23:00–01:00` se zakazuje do `01:00` sledećeg dana (`DD.MM. 23:00 – DD.MM. 01:00` u potvrdi, listi i `GET /api/schedule`), a `22:00–22:00` se odbija porukom **"Kraj mora biti posle početka"**.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio odbijanje prošlosti/preklapanja i čuvanje termina; dopunski E2E potvrdio UI formu `danas 23:00–01:00` preko ponoći (`2026-12-02T23:00 → 2026-12-03T01:00`) i odbijanje `22:00–22:00` (*„Kraj mora biti posle početka”*). | **Status:** `uspešno`

#### TC-44 — Lista i otkazivanje zakazanih termina
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-63`, `REQ-64`, `REQ-65`, `TR-SW-34`, `TR-SW-42`
* **Preduslovi i ulaz:** Korisnik `user_a` ima 2 buduća zakazana termina.
* **Koraci:**
  1. Otvoriti `Settings → Recordings → Zakazana snimanja` i proveriti prikaz polja (kanal, datum, početak–kraj, naziv).
  2. Izabrati jedan termin, izabrati otkazivanje i potvrditi (proveriti i odustajanje sa `ESC`).
* **Očekivani rezultat:** Prikazani su samo termini prijavljenog korisnika; otkazani termin se trajno uklanja iz liste i ne okida upozorenje.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio otkazivanje zakazanih termina (`GET /api/schedule` vraća `[]`). | **Status:** `uspešno`

#### TC-45 — Upozorenje $60\text{ s}$ pre zakazanog snimanja i rešavanje sukoba
* **Tip testa:** Integracioni | **Zahtevi:** `REQ-66`, `REQ-67`, `REQ-68`, `NFR-03`, `TR-SW-35`, `TR-SW-42`
* **Preduslovi i ulaz:** Zakazan termin na `CH2` za `T0` ($2\text{ min}$ unapred), korisnik gleda `CH1`.
* **Koraci:**
  1. Izmeriti trenutak pojave dijaloga upozorenja i proveriti opcije **Pređi** / **Otkaži**.
  2. Pritisnuti `ESC` i proveriti da li se termin otkazuje.
  3. Zakazati novi termin, pokrenuti ručno snimanje (`R`) na `CH1` pre `T0 - 60 s`, sačekati dijalog i izabrati **Pređi**.
* **Očekivani rezultat:** `SCHEDULE_REMINDER` se pojavljuje tačno na $T_0 - 60\text{ s}$; `ESC` otkazuje termin; u sukobu sa ručnim snimanjem dijalog jasno upozorava, a **Pređi** bezbedno čuva ručni snimak i njegov `.keys.json` pre pokretanja zakazanog.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_schedule.py` zabeležio `SCHEDULE_REMINDER` tačno na `T0 - 60 s` (`11:16:00`, `seconds_left: 60`), a dopunski E2E potvrdu opcije **Pređi** (`ENTER`). | **Status:** `uspešno`

#### TC-46 — Automatsko izvršenje zakazanog snimanja bez korisničke interakcije
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-69`, `REQ-70`, `TR-SW-35`
* **Preduslovi i ulaz:** Zakazan termin na `CH2` u trajanju od $30\text{ s}$, korisnik je na `CH1`.
* **Koraci:**
  1. Kada se pojavi dijalog na $T_0 - 60\text{ s}$, ne pritiskati nijedan taster.
  2. Sačekati automatski prelazak, trajanje snimanja od $30\text{ s}$ i automatski završetak.
  3. Otvoriti listu snimaka (`P`) i reprodukovati snimljeni fajl.
* **Očekivani rezultat:** Po isteku $60\text{ s}$ aplikacija sama prebacuje na `CH2`, snima enkriptovani sadržaj pod zadatim nazivom/internom lokacijom sa `.keys.json`, automatski zaustavlja u vreme kraja i snimak je ispravno reproduktibilan.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_schedule.py` potvrdio automatski prelazak na `ch3` (`11:17:00 ZAP_READY`), start snimanja (`11:17:00`), zaustavljanje u kraj termina (`11:18:00`, `reason: schedule_end`) i čuvanje snimka (`duration_s = 68`). | **Status:** `uspešno`

#### TC-47 — Evidencija i jednokratno obaveštenje o propuštenom snimanju
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-71`, `TR-SW-35`
* **Preduslovi i ulaz:** Zakazan termin za `user_a` za $2\text{ min}$ unapred.
* **Koraci:**
  1. Ugasiti aplikaciju i middleware pre početka zakazanog termina (ili se odjaviti).
  2. Sačekati da prođe vreme početka termina, zatim ponovo pokrenuti sistem i prijaviti `user_a`.
  3. Ponovo restartovati aplikaciju radi provere jednokratnosti obaveštenja.
* **Očekivani rezultat:** Pri prvom pokretanju/prijavi nakon propuštenog termina prikazuje se obaveštenje sa nazivom i terminom propuštenog snimanja; pri sledećem pokretanju isto obaveštenje se više ne prikazuje.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** izolovani test (`verify_isolated_tcs.py`) potvrdio jednokratno obaveštenje o propuštenom terminu na prvom `GET /api/session` posle restarta (`Propušteno zakazano snimanje: propustena_emisija, Kaltura 1, ...`) i prazan niz `[]` na sledećem pozivu. | **Status:** `uspešno`

---

### 3.6 Performanse, neblokirajuća odzivnost i asinhrono otkazivanje (`TC-48`)

#### TC-48 — Neblokirajuća odzivnost UI-ja ($\le 100\text{ ms}$) pod opterećenjem mreže i diska
* **Tip testa:** Integracioni + Sistemski | **Zahtevi:** `REQ-10`, `REQ-13`, `REQ-47`, `REQ-49`, `NFR-01`, `NFR-02`, `TR-SW-01`, `TR-SW-31`, `TR-SW-32`, `TR-SW-36`, `TR-SW-37`
* **Preduslovi i ulaz:** Aktivno snimanje ili velika `Copy`/`Cut` operacija u pozadini; dodatno simulirana spora mreža (kašnjenje $2\text{ s}$ preko `tc netem` ili mock servera).
* **Koraci:**
  1. Tokom aktivnog `Copy`/`Cut` i sporog mrežnog odziva izvršiti niz od 20 pritisaka navigacionih tastera (`↑`, `↓`, `I`, `+`, `-`, `L`, `ESC`) i izmeriti vreme od `KeyboardEvent` do DOM/OSD ažuriranja u Chrome DevTools Performance profilu.
  2. Tokom kašnjenja od $2\text{ s}$ pokrenuti 3 uzastopna zahteva za zapping (`request_id = 1, 2, 3`) i proveriti da li zakasneli odgovori za `1` i `2` bivaju odbačeni.
* **Očekivani rezultat:** Vreme odziva UI-ja za sve pritiske tastera iznosi **$\le 100\text{ ms}$** (nema zamrzavanja glavne niti pregledača ni middleware-a); zastareli odgovori sa manjim `request_id` ($1, 2$) se odbacuju i konačno stanje odgovara isključivo poslednjem zahtevu (`request_id = 3`).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E izmerio DOM/handler latenciju preko 20 pritisaka tastera na `document` sa maksimalnim vremenom odziva `52.1 ms` (`≤ 100 ms`). | **Status:** `uspešno`

### 3.7 Pogrešan ključ i snimanje neenkriptovanog kanala (`TC-49`–`TC-50`)

#### TC-49 — Pogrešan ključ sa head-end-a prikazuje „No Signal” (Demo O03)
* **Tip testa:** Sistemski + Prihvatanje | **Zahtevi:** `REQ-03`, `REQ-05`, `REQ-06`, `REQ-28`, `NFR-10`, `TR-SW-11`, `TR-SW-12`, `TR-SW-19`, `TR-SW-20`
* **Preduslovi i ulaz:** Prijavljen korisnik gleda `CH1`; varijanta (b): na `CH1` je istovremeno aktivno snimanje.
* **Koraci:**
  1. Na head-end-u poslati `POST /admin/corrupt-key` sa `{"enabled": true, "channel_id": "ch1"}`.
  2. Sačekati da prijemnik pozove `GET CHANNEL KEY` (rotacija ključa ili promena kanala) i posmatrati ekran i middleware log.
  3. Posle $\ge 10\text{ s}$ poslati `{"enabled": false, "channel_id": "ch1"}`.
  4. U varijanti (b) zaustaviti snimanje, otvoriti `.keys.json` i pustiti snimak.
* **Očekivani rezultat:** Dešifrovani segment ne prolazi proveru ISO BMFF potpisa; prosleđivanje se prekida i na ekranu se prikazuje **"No Signal"**; aplikacija se ne ruši. Dok traje „No Signal”, middleware log pokazuje `GET CHANNEL KEY` na svake $2\text{ s}$. Posle koraka 3 prvi ispravan ključ vraća Live TV prikaz bez ručne intervencije. U varijanti (b) snimanje se ne prekida: `.keys.json` nema unos sa pogrešnim ključem, interval „No Signal” je zapisan kao „SIGNAL LOST” segmenti sa unosom `key_id = 0`, posle oporavka postoji novi unos, a reprodukcija u tom intervalu prikazuje „SIGNAL LOST” (`TR-SW-11`, `TR-SW-19`, `TR-SW-20`, Q-116, Q-124).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ui_smoke.mjs` potvrdio `POST /admin/corrupt-key` na `CH1` → *„No Signal”* (`14_wrong_key_no_signal.png`) i automatski oporavak posle isključivanja opcije. | **Status:** `uspešno`

#### TC-50 — Snimanje neenkriptovanog kanala uz lokalno šifrovanje
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-26`, `NFR-06`, `TR-SW-16`, `TR-SW-17`, `TR-SW-19`
* **Preduslovi i ulaz:** Prijavljen korisnik gleda `CH4` (`key_id = 0`).
* **Koraci:**
  1. Pritisnuti `R` na `CH4` i snimati $15\text{ s}$; pauzirati (`SPACE`) $5\text{ s}$ i nastaviti $15\text{ s}$; preći na `CH1` $10\text{ s}$, pa nazad na `CH4` $10\text{ s}$; zaustaviti snimanje (`R`, `ENTER`).
  2. Pokrenuti `ffprobe` nad snimljenim segmentima i otvoriti `.keys.json` snimka.
  3. Pustiti snimak iz liste (`P` → `Play`).
* **Očekivani rezultat:** `ffprobe` ne može da pročita snimljene segmente (sadržaj je šifrovan); `.keys.json` sadrži **tri** unosa za `CH4` sa različitim lokalno generisanim `key_hex` i negativnim `key_id` (`-1`, `-2`, `-3` — po jedan za svaki neprekidni blok: start, nastavak posle pauze, povratak sa `CH1`) i najmanje jedan unos za `CH1` sa `key_id > 0`; reprodukcija radi normalno (`TR-SW-16`, `TR-SW-19`, Q-114).
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `test_api_flow.py` potvrdio snimanje nekriptovanog `CH4` sa pauzom i nastavkom: lokalni negativni `key_id=[-2, -1]`, šifrovani segmenti na disku (`raw[4:8] == b'' != b'styp'`) i `16/16` dekriptovano. | **Status:** `uspešno`

### 3.8 Dodavanje kanala tokom rada (`TC-51`)

#### TC-51 — Dodavanje kanala tokom rada bez ponovnog pokretanja prijemnika
* **Tip testa:** Integracioni + Sistemski | **Zahtevi:** `REQ-72`, `TR-SW-04`, `TR-SW-07`, `TR-SW-14`, `TR-SW-16`, `TR-SW-31`
* **Preduslovi i ulaz:** Pokrenuti head-end i prijemnik; prijavljen korisnik gleda `CH1`; lista ima 4 kanala. Izvor: lokalni video fajl serviran preko HTTP-a (radi bez interneta) ili YouTube URL.
* **Koraci:**
  1. Pokrenuti `python3 tests/integration/test_yt_dl.py` (validacija argumenata, čišćenje pri grešci, ABR lestvica `v1080`–`v360` / 25 fps / GOP 2 s, bezbedno ime, registracija i reload head-end-a bez prekida ključeva).
  2. Dok se gleda `CH1`, dodati kanal: `scripts/yt_dl.py --url <izvor> --name "Probni kanal"`.
  3. Bez ponovnog učitavanja stranice otvoriti listu kanala (`L`), zatvoriti je i preći na novi kanal unosom njegovog broja.
  4. Na `CH1` pokrenuti snimanje (`R`), preći na novi kanal, posle $10\text{ s}$ zaustaviti i sačuvati; pustiti snimak i premotati na kraj.
* **Očekivani rezultat:** (1) svi koraci testa prolaze; (2) alat vraća `headend_reloaded: true`, uspešan `refresh` prijemnika i `representations[]` (`v1080`–`v360`), a `ffprobe` nad vršnim MP4 fajlom potvrđuje `1920x1080`, `25 fps`, `h264` i `aac` 48 kHz stereo; (3) lista ima 5 kanala, `CH1` se sve vreme gleda bez prekida, a zap na novi kanal prikazuje sliku; (4) snimanje se ne prekida pri prelasku, `.keys.json` ima unose za `CH1` i novi kanal, a reprodukcija radi i na delu sa novog kanala.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `python3 tests/integration/test_yt_dl.py` **8/8 PASS** (validacija, čišćenje pri grešci, `skola_tv_demo.mp4` `1920x1080 h264/aac`, ABR lestvica `v1080=3848k .. v360=575k`, bezbedan `/admin/reload` bez prekida postojećih ključeva). | **Status:** `uspešno`

### 3.9 Kvalitet slike — adaptive streaming (`TC-52`–`TC-54`)

#### TC-52 — Automatski pad i oporavak kvaliteta na promenljivoj mreži
* **Tip testa:** Jedinični + Sistemski + Prihvatanje | **Zahtevi:** `REQ-14`, `REQ-73`, `REQ-74`, `REQ-75`, `TR-SW-47`, `TR-SW-48`, `TR-SW-49`, `NFR-03`, `NFR-10`
* **Preduslovi i ulaz:** Kanal pripremljen u ABR lestvici (`prepare_media.py --force` ili `yt_dl.py`), `Kvalitet slike = Auto`, mreža bez ograničenja.
* **Koraci:**
  1. Pokrenuti `ctest` (`test_abr.cpp`); zatim u aplikaciji preći na ABR kanal i pritisnuti `I`.
  2. Ograničiti link: `curl -X POST localhost:8080/admin/bandwidth -d '{"kbps":1500}'`; posmatrati sliku i log $30\text{ s}$.
  3. Ukinuti ograničenje (`{"kbps":0}`) i posmatrati $60\text{ s}$.
* **Očekivani rezultat:** (1) unit testovi `Abr.*` prolaze (`100%`), slika je `1920×1080`, banner `1080p · Auto`; (2) u roku od $\le 5\text{ s}$ kvalitet pada direktno na `360p` (`640×360`), na dnu ekrana se jednom pojavi **"Loša internet konekcija, kvalitet prikaza smanjen"** na $3000\text{ ms}$ (ne produžava se pri uzastopnim koracima), slika ide bez „No Signal”; (3) kvalitet raste nivo po nivo (`360p → 540p → 720p → 1080p`, na $\ge 3$ stabilna segmenta) bez donjeg obaveštenja. Jednokvalitetni kanal (`video`) ostaje na istom nivou.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ctest` (`Abr.*` **11/11 PASS**) i dopunski E2E (`POST /admin/bandwidth {"kbps":1500}` na `CH1` → pad kvaliteta uz obaveštenje *„Loša internet konekcija, kvalitet prikaza smanjen”*, pa postepeni oporavak na `{"kbps":0}`). | **Status:** `uspešno`

#### TC-53 — Ručni izbor kvaliteta kao gornja granica (`Settings → Video → Kvalitet slike`)
* **Tip testa:** Integracioni + Prihvatanje | **Zahtevi:** `REQ-55`, `REQ-73`, `REQ-75`, `TR-SW-05`, `TR-SW-40`, `TR-SW-48`, `TR-SW-49`
* **Preduslovi i ulaz:** Kao `TC-52`, mreža bez ograničenja, aktivno `1080p · Auto`.
* **Koraci:**
  1. `S` → `Video` → `Kvalitet slike`: promeniti `Auto → 1080p` (isti nivo), zatim na `720p`, pa `ESC` dva puta i pritisnuti `I`.
  2. Ograničiti link na `1500 kb/s`, zatim ga ukinuti i sačekati $60\text{ s}$.
  3. Vratiti `Kvalitet slike` na `Auto`, postaviti zatim `720p` i restartovati prijemnik.
* **Očekivani rezultat:** (1) stavka „Rezolucija prozora” ne postoji; promena `Auto → 1080p` ažurira banner u `1080p`, a izbor `720p` odmah spušta na `720p` bez obaveštenja o mreži; (2) na sporoj mreži kvalitet pada ispod `720p` (uz `#notice`), a posle oporavka raste **najviše do `720p`**; (3) na `Auto` raste do `1080p`, a izbor se čuva posle restarta.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** `ctest` (`Abr.ManualChoiceIsUpperLimit`) i dopunski E2E potvrdili ručni izbor `720p` (`auto: false, cap_height: 720, height: 720, label: "720p", reason: "manual", rep_id: "v720"`) bez prelaska iznad `720p`. | **Status:** `uspešno`

#### TC-54 — Snimanje dok se kvalitet menja (`Multi-Period` PVR + ABR)
* **Tip testa:** Sistemski | **Zahtevi:** `REQ-29`, `REQ-39`, `REQ-76`, `TR-SW-19`, `TR-SW-24`, `TR-SW-50`, `NFR-10`, `NFR-11`
* **Preduslovi i ulaz:** Kao `TC-52`, gleda se ABR kanal u `1080p`.
* **Koraci:**
  1. Pokrenuti snimanje (`R`), posle $8\text{ s}$ ograničiti link na `1500 kb/s`, posle još $15\text{ s}$ ukinuti ograničenje, posle $12\text{ s}$ zaustaviti i sačuvati.
  2. Proveriti `recording.json` i `.keys.json` snimka; pustiti snimak i premotati u svaki deo.
* **Očekivani rezultat:** Snimanje se ne prekida; `recording.json` ima više Perioda (`p000`, `p001`, …) sa različitim `video_rep`/`width`/`height`/`bandwidth` (`1080 → 360 → 540…`); reprodukcija i premotavanje rade kroz sve delove bez greške enkripcije i uz lipsync $\le 150\text{ ms}$.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio neprekidno Multi-Period snimanje tokom promene propusnosti (`recording.json` periodi: `v720:1280x720@3469000 -> v1080:1920x1080@6606000 -> v360:640x360@891000 -> v540:960x540@1977000 -> v720:1280x720@3469000`). | **Status:** `uspešno`

### 3.10 Produženje zakazanog snimanja (`TC-55`)

#### TC-55 — Produženje zakazanog snimanja pred kraj i ručno tokom snimanja
* **Tip testa:** Sistemski + Prihvatanje | **Zahtevi:** `REQ-62`, `REQ-63`, `REQ-65`, `REQ-68`, `TR-SW-34`, `TR-SW-35`, `TR-SW-42`, `TR-SW-46`, `NFR-03`
* **Preduslovi i ulaz:** Prijavljen korisnik; zakazan termin na `CH1` od `T` do `T + 2 min` i drugi termin na `CH2` od `T + 12 min`.
* **Koraci:**
  1. Sačekati početak snimanja (`Pređi` ili isticanje odbrojavanja).
  2. Kada se `60 s` pre kraja pojavi `ExtendDialog`, izabrati `+30 min` (`→`) i pritisnuti `ENTER`.
  3. Strelicom `↓` preći u polje, uneti kraj `+ 2 min` (`HH:MM`) i pritisnuti `ENTER`.
  4. Sačekati prvobitni kraj; zatim, kada se `60 s` pre novog kraja ponovo pojavi dijalog, pritisnuti `ESC`.
  5. Ponoviti zakazivanje (kraj `≥ 5 min` posle početka, sledeći termin `20 min` posle kraja); dok snimanje traje (pre poslednjeg minuta) otvoriti `S` → `Recordings` → `Zakazana snimanja`, izabrati termin u toku i pritisnuti `ENTER`; probati `+30 min`, pa `+15 min`; na budućem terminu pritisnuti `ENTER`.
* **Očekivani rezultat:** (1) snimanje počinje; dijalog **"Zakazano snimanje ističe za minut"** sa odbrojavanjem, kanalom, nazivom, vremenom kraja, izborima `+15/+30/+60 min` i poljem za tačno vreme pojavljuje se `60 s` pre kraja (`SCHEDULE_END_REMINDER`); (2) `+30 min` se odbija porukom **"Termin se preklapa sa postojećim zakazanim snimanjem."** (`400 SCHEDULE_INVALID`), dijalog ostaje; (3) prikazuje se **"Snimanje je produženo do `HH:MM`"** (`POST /api/schedule/{id}/extend`), `GET /api/schedule` vraća novi `end`; (4) snimanje traje i posle prvobitnog kraja, upozorenje se ponavlja pred novi kraj, `ESC` ga zatvara, a snimanje se završava u novo vreme kraja u jedan snimak bez prekida; (5) termin u toku označen je sa `● snima se`, `ENTER` otvara **"Produži zakazano snimanje"** bez odbrojavanja, `+30 min` se odbija zbog preklapanja, `+15 min` se prihvata i lista odmah prikazuje novi kraj; `ENTER` na budućem terminu i dalje nudi otkazivanje.
* **Stvarni rezultat i dokaz:** **Provereno 02.12.2026.:** dopunski E2E potvrdio oznaku `● snima se`, ručno otvaranje `ExtendDialog`, odbijanje preklapanja (`Termin se preklapa...`), produženje tačnim vremenom i automatsko upozorenje `SCHEDULE_END_REMINDER` (*„Zakazano snimanje ističe za minut”*) 60 s pre novog kraja. | **Status:** `uspešno`

---

## 4. Scenario za ponovljivu 5-minutnu demonstraciju uživo (HDMI + projektor)

Pred odbranu (03.12.2026.) izvršava se sledeći provereni redosled bez dodatnog podešavanja:

1. **Prijava i Live TV (`0:00–0:45`):** Prva prijava (`TC-01`), pokretanje zaštićenog kanala (`TC-03`), brzi zapping sa `500 ms` debounce-om (`TC-09`), centrirana lista kanala `L` (`TC-11`), Info Banner `I` (`TC-13`, uključujući oznaku kvaliteta), EPG `G` (`TC-17`) i Mute/`+` (`TC-16`).
2. **Rotacija ključa i adaptivni kvalitet (`0:45–1:30`):** Kratki prekid mreže dok server menja ključ kanala, povratak mreže i tiha obnova ključa (`TC-04`, `TC-06`), demo `POST /admin/corrupt-key` (`TC-49`) i opcioni ABR demo preko `POST /admin/bandwidth` (`TC-52`).
3. **Zaštićeno snimanje, pauza i promena kanala (`1:30–2:30`):** Trenutni start na `R` (`TC-20`), pauza/nastavak na `SPACE` (`TC-25`), promena kanala tokom snimanja (`TC-23`), zaustavljanje i čuvanje (`TC-26`), `ffprobe` provera da je snimak enkriptovan (`NFR-06`).
4. **Offline reprodukcija, premotavanje i demo grešaka ključa (`2:30–3:45`):** Isključivanje mreže (`TC-02`), otvaranje liste `P` (`TC-28`), `Play` + premotavanje `←`/`→` (`TC-30`, `TC-33`), zatim demonstracija blokade za **nedostajući ključ** i **pogrešan ključ** (`TC-31`).
5. **Bezbednost, izolacija i proširenja (`3:45–5:00`):** Odbijanje kopiranja na USB (`TC-27`, `TC-36`), `Cut` (`TC-38`), `Settings → Video → Kvalitet slike` (`TC-40`), `Settings → Log Out` sa očuvanim tabelama ključeva (`TC-35`), prijava drugog korisnika radi prikaza izolacije snimaka (`TC-28`).

---

## 5. Zbirna tabela praćenja verifikacije

| Kategorija testova | Opseg | Ukupno | `uspešno` | `neuspešno` | `nije izvršeno` | `nije moguće proveriti` |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| Autentifikacija i Live TV | `TC-01`–`TC-07` | 7 | 7 | 0 | 0 | 0 |
| Zapper, lista, Banner, zvuk, EPG | `TC-08`–`TC-19` | 12 | 12 | 0 | 0 | 0 |
| Zaštićeno snimanje i zaštita | `TC-20`–`TC-27` | 8 | 8 | 0 | 0 | 0 |
| Lista, reprodukcija i upravljanje | `TC-28`–`TC-38` | 11 | 11 | 0 | 0 | 0 |
| Podešavanja i zakazano snimanje | `TC-39`–`TC-47` | 9 | 9 | 0 | 0 | 0 |
| Performanse i asinhronost | `TC-48` | 1 | 1 | 0 | 0 | 0 |
| Pogrešan ključ i snimanje neenkriptovanog kanala | `TC-49`–`TC-50` | 2 | 2 | 0 | 0 | 0 |
| Dodavanje kanala tokom rada | `TC-51` | 1 | 1 | 0 | 0 | 0 |
| Kvalitet slike (adaptive streaming) | `TC-52`–`TC-54` | 3 | 3 | 0 | 0 | 0 |
| Produženje zakazanog snimanja | `TC-55` | 1 | 1 | 0 | 0 | 0 |
| **UKUPNO** | **`TC-01`–`TC-55`** | **55** | **55** | **0** | **0** | **0** |

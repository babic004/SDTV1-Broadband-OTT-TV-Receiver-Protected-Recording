# claude_context.md — Handoff kontekst za projekat O03 (Grupa 7)

**Verzija:** 1.0 | **Datum:** 30.11.2026. | **Zamenjuje:** `AI_CONTEXT/AI_CONTEXT_G7.md` v2.3 (ispravljena i proverena verzija)

> **Kako je nastao ovaj dokument:** sve tvrdnje su ponovo proverene direktno nad fajlovima u repozitorijumu
> (`specification/*.md`, `AI_CONTEXT/instrukcije_za_izradu_projekata.md`) i nad tekstom `all-lectures.pdf` (105 strana, Predavanja 1–7).
> Kod svake metodološke tvrdnje naveden je **izvor**: `[PRED]` = predavanja, `[INSTR]` = instrukcije za izradu projekata,
> `[TIM]` = odluka tima zapisana u specifikaciji. Spisak ispravki u odnosu na `AI_CONTEXT_G7.md` nalazi se u Sekciji 7.

---

## 1. Projekat, tim, rok

* **Projekat:** `O03` — *Broadband OTT TV prijemnik: zaštićeno snimanje* (grupni projekat, 3 studenta).
* **Tim (Grupa 7 / G7):** Obradović Duško (`RA 40/2023`), Stevanović Siniša (`RA 58/2023`), Babić Nikola (`RA 94/2023`).
* **Odbrana:** **03.12.2026.** — 5 min prezentacija (5 slajdova: uvod, 3 sadržajna, zaključak) + 5 min demonstracija uživo (HDMI + projektor) + individualno pitanje za svakog člana.
* **Isporučivi rezultati:**
  1. Detaljna tehnička specifikacija (US, UC, HLR, FR/REQ, NFR, tehnički postulati, komponente i interfejsi, tokovi podataka, stanja, obrada grešaka, plan provere sa dokazima).
  2. Funkcionalna implementacija (izvorni kod + uputstvo za pokretanje + ponovljiva demonstracija).
* **Zadatak:**
  * *Specifični deo (O03):* reprodukovati i ručno snimati stream sa jednostavnom custom enkripcijom; demonstrirati **ispravan, pogrešan i nedostajući ključ**.
  * *Zajednički zahtevi:* Live TV zapper (sledeći/prethodni, direktan unos broja, lista servisa), info banner pri promeni servisa, regulacija i utišavanje zvuka, EPG, upravljanje tastaturom kao daljinskim (strelice, `ENTER`, brojevi, slova).
  * *Tip prenosa (Broadband OTT):* lokalni HLS server i javni HLS/MPEG-DASH streamovi; servisne informacije i EPG sa OTT Middleware (MW) REST servera.
* **Izvršno okruženje:** PC sa **Ubuntu 24.04.5 LTS**, HDMI ekran + zvučnici, tastatura. Varijanta **2. Linux + Web** (zaključano 25.11.2026.) `[INSTR]`.

---

## 2. Izvori i njihova uloga (važno za odbranu)

| Izvor | Šta je | Kako se koristi |
| :--- | :--- | :--- |
| Dodeljeni zadatak O03 + `instrukcije_za_izradu_projekata.md` | **Merodavni** zahtevi i metodologija | Definišu šta se predaje, tri varijante okruženja, V-model, pravila za zahteve i testove, MVP, `hls.js`/MSE, `ffprobe`, CTest |
| `all-lectures.pdf` (Predavanja 1–7) | **Teorijska osnova** | OTT lanac, Data vs. Metadata, GOP/PTS/DTS, slojevi HAL/PAL/AL, Producer–Consumer, glue sloj, moduli DTV middleware-a |

**Napomena:** „Project 2” iz Predavanja 7 (Android TV u Cuttlefish emulatoru, TIF, Comedia middleware, dva TV ulaza Broadcast + OTT) **nije** naš projekat. Naš O03 sa Linux + Web varijantom proizilazi iz dodeljenog zadatka i instrukcija. Predavanja koristimo kao konceptualni okvir, a arhitekturu mapiramo na njihove pojmove (vidi `specification/architecture_design.md`).

### 2.1 Šta tačno potiče iz predavanja `[PRED]`

* **Lanac:** Production (Versioning, A/V Coding, Metadata, Encryption, Chunking, Publishing) → Distribution (OTT: IP → TCP ili UDP/QUIC → HTTP(S) → HLS `.m3u8` / MPEG-DASH `.mpd` + chunkovi; one-to-one pull) → Consumption (Reception → Processing → Presentation).
* **Data vs. Metadata:** u OTT-u se metapodaci isporučuju odvojeno, preko REST API-ja (JSON/XML) i manifest fajlova.
* **REST metode koje predavanja navode:** `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET SERVICE INFO` + generički „DRM licensing and key-related operations”. Metode **`GET EPG` i `GET CHANNEL KEY` su naša proširenja `[TIM]`**.
* **Zaštita sadržaja:** predavanja opisuju CAS hijerarhiju (user key → service key/EMM → control word/ECM) i za OTT **CENC + DRM**. Naš XOR-128 nije iz predavanja — opravdan je zahtevom zadatka za „jednostavnu custom enkripciju”. Analogija za odbranu: *token ≈ user key, ključ kanala ≈ service key, rotacija ključa ≈ promena control worda*.
* **Video:** GOP počinje I-frejmom, zatim P/B frejmovi; sinhronizacija preko DTS/PTS prema zajedničkom taktu; lipsync tolerancija „roughly 150 milliseconds” (Predavanje 3).
* **Host SW stek (Predavanje 5, Slika 3):** Drivers/HAL (*„Šta hardver može?”*) → Platform/PAL/OS (*„Šta programer želi?”*: OS in the small, Common libs, DTV SDK, A/V SDKs, CA SDK) → Middleware/AL (*„Šta korisnik želi?”*: Application runtime, DTV Middleware/OTT client, Media Player, UI Frameworks) → Applications (Live TV App).
* **Linux + Web platforma (Predavanje 5):** full-screen pregledač bez chrome-a (Tizen/webOS model), proširen pluginovima/mostovima/native servisima za pristup middleware-u.
* **Producer–Consumer:** `read`/`write` nad baferima drajvera; memory-mode playback (Predavanje 6): *configure → start producer → event → read/queue → release*.
* **Glue/wrapper sloj (Predavanja 6–7, Comedia CHAL/TDAL):** middleware definiše sopstveni platformski API da bi jezgro ostalo prenosivo.
* **Moduli DTV middleware-a (Predavanje 7, Comedia):** Scan Control, Service Control, Player Control, Route (Xserv), EPG Control + Event Information DB, Reminder Control, PVR Control, Setup, Service/Mux DB, Table.
* **Aplikacija:** samo komunikacija sa korisnikom — događaji tastera, pozivi MW API-ja, prijem događaja, osvežavanje prikaza.
* **Dizajn deliverables (Predavanja 2, 5, 7):** numerisani dataflow dijagram, UML sekvence (logičke komande → API pozivi), blok dijagram svih slojeva, primeri call stack-a kroz slojeve.

### 2.2 Šta potiče iz instrukcija `[INSTR]`

* Tok: `slučaj upotrebe → zahtevi → specifikacija dizajna → implementacione iteracije → provera`.
* Zahtevi sa oznakom (`REQ-XX`), merljivi, sa načinom provere; razdvojiti obavezno od proširenja; rubni slučajevi (nedostajuća datoteka, neispravni podaci, promena izbora pre završetka operacije).
* Tehnički postulati: formati, putanja signala, raslojavanje, interfejsi, moduli, dizajn šablon (npr. **MVP**) — **uz objašnjenje problema koji rešava i gde se vidi u rešenju**.
* Označiti šta je *implementirano / biblioteka / simulirano*.
* Linux + Web: definisati komunikacioni interfejs web ↔ native (HTTP/JSON, WebSocket); video u formatu pogodnom za pregledač (`hls.js`/MSE); **komandni i medijski tok razdvojiti**.
* Test: `oznaka → zahtev → preduslovi i ulaz → koraci → očekivano → stvarno i dokaz`; jedinični / integracioni / prihvatanja; statusi **uspešno / neuspešno / nije izvršeno / nije moguće proveriti**; nezavisna provera (`ffprobe`, kontrolne sume).
* LLM ne sme sam izmišljati zahteve; ne menjati zahtev da bi test prošao; male proverljive iteracije; handover arhiva.

---

## 3. Usvojeni tehnički stack `[TIM]` (izvor: `specification/TR-SW.md` v2.7)

* **Web UI / OSD:** HTML5/CSS3/JavaScript, MVP šablon, Shaka Player + MSE + `<video>`; Chromium/Chrome u kiosk režimu.
* **Lokalni middleware:** C/C++17 servis; **`cpp-httplib`** (apt, REST + **SSE** događaji + mediji; provereno prevođenjem i testom 30.11.2026), `libcurl` (klijent ka head-end-u), `nlohmann/json`, GoogleTest + CTest. Događaji MW → UI idu preko **SSE** (`GET /api/events`, `EventSource`), a ne preko WebSocket-a, jer su jednosmerni (Q-42).
* **Mediji:** MPEG-DASH (`.mpd` + `init.mp4` + `.m4s`, fMP4/CMAF), H.264/AVC zatvoreni GOP sa I-frejmom na početku segmenta, AAC-LC 48 kHz; svi testni kanali ujednačenih parametara (pripremljeni `FFmpeg`-om).
* **Kanali (odluke 30.11.2026, Q-109–Q-117):** head-end učitava listu iz `channels.json`. Demo kanali **CH1 = Kaltura 1, CH2 = Kaltura 2, CH3 = Longtailvideo (kriptovani XOR-128), CH4 = Vodobox (nekriptovan)**, pripremljeni **jednokratno lokalno na disku head-end-a** (demo ne zavisi od interneta) i offline transkodovani `FFmpeg`-om na **1920×1080, 25 fps, H.264 Main, GOP 2 s, AAC-LC 48 kHz, segmenti 2 s** (CH1–CH3 se uvećavaju; izvori su 1024×576, 480×352, 416×234). Sve se ka prijemniku šalje kao **MPEG-DASH**; head-end izvodi petlju (klizni live MPD) i generiše EPG u blokovima od 15 min. Web UI koristi **Shaka Player**. CH4 ide kroz middleware (pass-through); pri snimanju se šifruje lokalnim slučajnim ključem po neprekidnom bloku. Otvoreno: Q-118 (da li HLS samo na ulazu head-end-a zadovoljava zadatak).
* **Enkripcija:** XOR-128 (16-bajtni ključ, ciklično nad bajtovima `.m4s` segmenta); `key_id` u HTTP zaglavlju `X-Key-Id` (opciono `X-Next-Key-Id`); javni kanali (`encrypted:false` ili `key_id==0`) u *pass-through* režimu.
* **Tabela ključeva snimka:** `./sys_mem/keys/<recording_id>.keys.json` — `recording_id`, `owner`, `algorithm:"XOR-128"`, `entries[]{segment_start, segment_end, channel_id, key_id, key_hex}`; pristup **isključivo** preko sistemske funkcije za dekriptovanje u `I_SystemCryptoPAL`; greške `ERR_KEY_MISSING` / `ERR_KEY_INVALID` (provera ISO BMFF `moof`/`mdat` potpisa posle XOR-a).
* **Interfejsi:** `I_WebControlAPI` (REST + SSE), `I_LocalMediaStream` (`/media/live/...`, `/media/playback/...`), `I_OttMiddlewareClient`, `I_SystemCryptoPAL`, `I_StoragePAL`. **Svi ugovori (putanje, JSON, portovi, događaji, format snimka, „SIGNAL LOST”): `specification/interfaces.md` v0.2.**
* **Demux:** hardverski TS/PID demux ne postoji, ali **softverski demux postoji** (Pred. 2): razdvajanje traka radi head-end (odvojeni video/audio *AdaptationSet*-ovi, AD-08) i Shaka Player (`SourceBuffer` po tipu), a demux fMP4 kontejnera radi MSE pregledača. Naš middleware ne demultipleksira (segmenti su neprozirni XOR blokovi). Titlovi nisu u zahtevima.
* **Dizajn šabloni:** MVP (Web UI), Producer–Consumer (Stream RX → baferi → dekripcija / PVR Writer), Observer/Event Bus (MW → SSE → Presenter), Wrapper/Glue (PAL).
* **Simulirano:** OTT MW REST server + DASH head-end sa rotacijom ključa, „sistemski deo memorije” (`./sys_mem/`).

---

## 4. Ponašanje sistema `[TIM]` (oznake po aktuelnim verzijama dokumenata)

> Aktuelna numeracija: `HLR-01`–`HLR-11`, `REQ-01`–`REQ-47`, `NFR-01`–`NFR-15`, `TR-SW-01`–`TR-SW-28`, `TC-01`–`TC-50`.
> Stari brojevi `HLR-12`…`HLR-52` iz ranijih verzija **više ne postoje**.

* **Prijava i ključevi** (`US-01`, `US-14`, `UC-01`, `UC-08`; `HLR-01`, `HLR-02`, `HLR-08`; `REQ-01`–`REQ-07`, `REQ-35`):
  * Login samo prvi put (korisničko ime + lozinka, `ENTER`); headend vraća **deterministički token** koji se čuva na disku (`chmod 600`, `TR-SW-01`); sledeće pokretanje preskače login.
  * Svaki kanal ima sopstveni ključ koji se periodično menja; klijent tokenom tiho preuzima novi ključ (i posle prekida mreže) bez pucanja slike (`REQ-04`, `TR-SW-07`).
  * **Bez keširanja ključeva** (`TR-SW-06` v2.2, odluka tima 30.11.2026): u RAM-u je samo ključ aktivnog kanala; svaka promena kanala, uključujući povratak na kanal čiji je ključ ranije pribavljen, šalje novi `GET CHANNEL KEY`. Ključ se traži i pri startu Live TV-a, pri rotaciji (`X-Key-Id`) i posle oporavka mreže; ne traži se za javne kanale, reprodukciju snimka ni posebno za snimanje.
  * **Signal (30.11.2026):** ponovni pokušaj na 0,5 s (mreža); `SIGNAL_RESTORED` kada se segment uspešno dešifruje i potpis prepozna; uvek se vraća na live (preskaču se nedešifrovani segmenti); zapping dozvoljen tokom „No Signal”; snimanje tokom prekida mreže beleži „No Signal” sa `key_id = 0` (Q-124: odnos prema pogrešnom ključu); lista kanala keširana na disku 30 min. Detalji: `specification/interfaces.md`.
  * Server na `GET CHANNEL KEY` vraća **trenutni i sledeći** ključ (ne i prošle; Q-27): trenutni za dešifrovanje i tabelu ključeva, sledeći se kešira da pri rotaciji nema čekanja. Između kanala nema keširanja (oba se brišu pri promeni kanala). `key_id` je `int32_t`: `> 0` head-end, `0` nekriptovano, negativni lokalni PVR ključevi (Q-114). Head-end: `POST /admin/corrupt-key {"enabled", "channel_id"?}` kvari oba ključa; prijemnik prikazuje **„No Signal”**, na 2 s ponovo traži ključ i sam se oporavlja; aktivno snimanje za to vreme ne upisuje segmente i posle oporavka nastavlja u isti snimak (Q-116, Q-117, `TC-49`).
  * Poruke: pogrešni kredencijali → *"Pogrešni podaci, pokušajte ponovo"*; odbijen sačuvan token → *"Neispravni login podaci"*; server nedostupan / prazna lista / prekid mreže > 5 s → **"No Signal"**, a offline pregled i reprodukcija snimaka ostaju mogući.
* **Zapper, lista, banner, zvuk, EPG** (`US-02`–`US-07`, `UC-02`, `UC-03`; `HLR-02`, `HLR-07`; `REQ-08`–`REQ-19`):
  * `↑`/`↓` ciklično, **500 ms debounce**, otkazivanje zastarelih zahteva (`request_id`, `TR-SW-25`).
  * Cifre `0–9`, **2 s** ili `ENTER`; nepostojeći broj → *"Kanal ne postoji"*.
  * `L` lista: najviše 7 stavki, fokus centriran (3 + fokus + 3), wrap-around; < 7 kanala bez skrolovanja.
  * `I` / automatski **5 s** Info Banner (broj, naziv, trenutna emisija + satnica + progress, sledeća emisija ili status nedostupnosti EPG-a).
  * `+`/`-` korak 5 %, OSD klizač 2 s; `M` Mute; `+`/`-` tokom Mute-a izlazi iz Mute-a od prethodne vrednosti.
  * `G` EPG; navigacija strelicama, `ENTER` menja kanal, `ESC` zatvara.
  * EPG se preuzima sa OTT MW REST servera (`GET EPG`) **pri pokretanju i periodično na svakih 30 min** i kešira u MW-u; UI ga čita samo preko `GET /api/epg?channel_id=<id>` → `{ channel_id, available, now, next, events }` (`TR-SW-09`, `TR-SW-24` v2.2).
  * `ESC` je uvek korak nazad za tačno jedan nivo.
* **Zaštićeno snimanje** (`US-08`–`US-10`, `UC-04`; `HLR-03`, `HLR-10`, `HLR-11`; `REQ-20`–`REQ-27`):
  * `R` (ili *Počni snimanje*) → snimanje počinje **odmah**, bez dijaloga; Live TV se ne pauzira; snima se **isključivo enkriptovan** stream i **samo Live TV**; `● REC`.
  * Odmah se kreiraju fajl snimka `YYYY:MM:DD_HH:MM_CHANNEL` u `./recordings/` (ili lokaciji iz Settings-a), tabela ključeva u `./sys_mem/keys/` i metapodaci (vlasnik, kanal, emisija ili `"Nepoznato"`); inkrementalni upis sa `fsync` (otpornost na nestanak struje).
  * Prag **500 MB** pre i tokom snimanja; ispod praga snimanje se automatski zaustavlja, dotadašnji snimak ostaje.
  * Promena kanala tokom snimanja **ne prekida** snimanje — novi kanal se nastavlja u isti snimak, u tabelu se dodaje novi unos.
  * `SPACE` pauzira upis (`⏸ PAUZA`), segmenti tokom pauze se odbacuju; ponovni `SPACE` nastavlja u isti fajl.
  * Ponovni `R` zaustavlja i otvara dijalog za naziv i internu lokaciju; `ENTER` potvrđuje, `ESC` zadržava podrazumevano.
  * `R` tokom reprodukcije snimka → ignoriše se; `R` u stanju "No Signal" → *"Snimanje nije moguće bez signala"*.
* **Lista i reprodukcija snimaka** (`US-11`–`US-13`, `US-16`, `UC-06`; `HLR-04`, `HLR-10`, `HLR-11`; `REQ-28`–`REQ-33`):
  * `P` (ili iz Settings-a): **samo snimci prijavljenog korisnika**; `ENTER` → drop-down **Play / Copy / Cut / Delete**.
  * *Play* radi i **offline** preko sistemske funkcije za dekriptovanje i tabele ključeva.
  * Demo ključeva (O03):
    1. **ispravan ključ** — normalna reprodukcija snimka / Live TV-a;
    2. **pogrešan (zastareo) ključ** — Live TV: mreža prekinuta, ključ rotiran na serveru, po povratku klijent detektuje neuspeh i tiho preuzima novi ključ (`UC-01` A3, `REQ-04`);
    3. **nedostajući / neispravan ključ** — snimak: `.keys.json` obrisan/oštećen/ne odgovara → *"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."* (`REQ-31`).
  * `←`/`→` ±5 s, debounce 250 ms, pri držanju po jedan kadar na 250 ms; seek poravnat na granicu segmenta / I-frejm; lipsync ≤ 150 ms.
* **Copy / Cut / Delete** (`US-15`, `US-17`, `US-18`, `UC-07`; `HLR-04`, `HLR-05`; `REQ-34`, `REQ-36`–`REQ-38`): samo iz drop-down menija; Copy isključivo interno (USB/eksterno zabranjeno, `realpath` provera) uz kloniranje tabele ključeva; Cut sa početka ili kraja, poravnat na segment, reindeksira tabelu; Delete uz potvrdu briše snimak, metapodatke i tabelu ključeva.
* **Settings, odjava, zakazivanje** (`US-14`, `US-19`, `US-20`, `UC-05`, `UC-08`; `HLR-01`, `HLR-06`; `REQ-35`, `REQ-39`–`REQ-47`):
  * `S` → 4 kategorije: **Video** (osvetljenje, rezolucija **prozora**, font OSD-a, kontrast), **Audio** (Mono/Stereo, pojačanje, izlaz fiksno *Speaker*), **Recordings** (počni/zakaži snimanje, zakazana snimanja, lista snimaka, slobodna memorija u MB i minutima, zauzeta memorija po korisnicima, podrazumevana interna lokacija), **Log Out** (zasebna 4. kategorija).
  * Log Out briše **samo token**; tabele ključeva ostaju.
  * Zakazivanje: ručni unos; 5 validacija (budućnost, kraj > početak, ≥ 500 MB, interna putanja, nepreklapanje); upozorenje **60 s** pre početka (*Pređi* / *Otkaži*, `ESC` = Otkaži), bez izbora → automatski prelazak; propušten termin (odjavljen / ugašen uređaj) → obaveštenje pri sledećoj prijavi.
* **Prioriteti:** `REQ-39`–`REQ-47` (puni Settings, statistika memorije, zakazivanje) su **Proširenje**; ostalo je **Obavezno** (`FR.md`).

---

## 5. Odbačene opcije (NE predlagati ponovo)

* Jedan statički ključ u RAM-u bez tabela ključeva.
* Blokiranje offline reprodukcije snimaka.
* Brisanje tabela ključeva pri `Log Out`-u.
* Snimanje ili `Copy` na eksterni medijum (USB).
* Neenkriptovano snimanje (checkbox).
* Dijalog za naziv/lokaciju **pre** početka snimanja.
* Dijalog upozorenja/prekid snimanja pri promeni kanala.
* `Log Out` unutar kategorije `Recordings`.
* Tehnički detalji u `user_story.md` (US su čiste korisničke priče).
* Ručni unos ključa pri prijavi ili reprodukciji.
* Snimanje već snimljenog sadržaja.
* `Settings → Video → Resolution` kao promena kvaliteta OTT streama.
* Prečice `X` (Log Out), `C` (Copy), `T` (Cut), `DELETE`.
* 300 ms debounce i prag od 50 MB (usvojeno 500 ms i 500 MB).
* Prikaz snimaka drugih korisnika.
* Komercijalni DRM (Widevine, PlayReady, FairPlay), hardverski DVB tjuner / CAS.
* Linearni razvoj („kod pre dokumentacije”).

---

## 6. Stanje repozitorijuma (provereno 30.11.2026.)

| Fajl | Verzija | Stanje |
| :--- | :--- | :--- |
| `specification/user_story.md` | 2.3 | Završeno — `US-01`–`US-20` |
| `specification/use_case.md` | 1.2 | Završeno — `UC-01`–`UC-08` |
| `specification/HLR.md` | 3.0 | Završeno — `HLR-01`–`HLR-11` (3 kategorije) |
| `specification/FR.md` | **2.4** | Završeno — `REQ-01`–`REQ-47` (`ID \| Name \| Req Statement \| Rationale \| Priority \| Parent`); v2.3: `REQ-04` (pogrešan ključ → No Signal), `REQ-20` (snimanje neenkriptovanog kanala); v2.4: `REQ-02` keš liste kanala, `REQ-06` snimanje i zapping tokom „No Signal” |
| `specification/NFR.md` | 1.1 | Završeno — `NFR-01`–`NFR-15` (`NFR-01`: UI odziv ≤ 100 ms) |
| `specification/TR-SW.md` | **2.8** | Završeno — postulati (Sek. 2–7) + `TR-SW-01`–`TR-SW-28`; v2.2: bez keširanja ključa (`TR-SW-06`), EPG start + 30 min (`TR-SW-09`), komanda `GET /api/epg` (`TR-SW-24`); v2.3: DASH lokalni + HLS javni, server vraća samo trenutni ključ, demo „pošalji pogrešan ključ”; v2.4: izvori kanala, trenutni + sledeći ključ, lokalno šifrovanje pri snimanju, „No Signal” na pogrešan ključ; v2.5: head-end preuzima HLS sa interneta i prepakuje u DASH; v2.6: CH1–CH4, `channels.json`, Shaka Player, transkodiranje, `key_id` int32, `corrupt-key`, oporavak na 2 s; v2.7: token, portovi, `SIGNAL_RESTORED`, 0,5 s, live skok, keš liste; v2.8: 1920×1080, XOR svih bajtova, rotacija 16 s, „SIGNAL LOST” za svaki „No Signal”, seek tačno ±5 s, SSE |
| `specification/test_specification.md` | **1.8** | **Urađeno** — `TC-01`–`TC-50`, svi statusi „nije izvršeno”; v1.1 dopunjeni `TC-08`, `TC-14`, `TC-17`; v1.2: `MEDIA-PUB-1`–`4` (HLS); v1.3: `TC-49` (pogrešan ključ), `TC-50` (snimanje neenkriptovanog); v1.4: `TC-06` korak 3 (internet head-end-a); v1.5: demo konfiguracija od 4 kanala (`ENC-A`/`B`/`C`, `PUB`); v1.6: kanali `CH1`–`CH4`, `TC-49`/`TC-50` prošireni; v1.7: `TC-02` (keš liste), `TC-06` (0,5 s, `SIGNAL_RESTORED`, live, snimanje tokom prekida); v1.8: rotacija 16 s, `TC-49` sa „SIGNAL LOST” |
| `specification/traceability-matrix.md` | **1.2** | **Urađeno** — US/UC → HLR → REQ → NFR/TR-SW → TC |
| `specification/architecture_design.md` | 1.0 | **Novo** — blok dijagram HAL/PAL/AL, moduli, interfejsi, call stack, odluke AD-01–AD-08 |
| `specification/dataflow_signal_path.md` | 1.0 | **Novo** — dataflow DF-1–DF-6 (Live + ključ, snimanje, reprodukcija, Cut, C&C, EPG) + tabela okidača `GET CHANNEL KEY` |
| `specification/sequence_state_diagrams.md` | 1.0 | **Novo** — UML sekvence SEQ-1 – SEQ-6 (prijava, zap, ključ/No Signal, snimanje, reprodukcija, zakazivanje) i dijagrami stanja ST-1 – ST-3; izvori u `diagrams/seq_*.md`, `diagrams/state_*.md` |
| `specification/diagrams/` | — | Dataflow izvori `dataflow_DF-1.md`…`DF-6.md` (Mermaid blok), blok dijagram `.mmd`; `.png`/`.svg` za slajdove |
| `specification/assumptions.md` | 0.1 | **Popunjeno** — pretpostavke prve radne verzije koda (A-01…A-61), treba ih pregledati sa timom |
| `open-questions.md` | 1.7 | 126 pitanja; **123 odgovoreno** (otvoreno samo Q-94 hardver, Q-95 i Q-96 podela tima). Odluke delegirane dizajnu označene su „Odluka dizajna” |
| `specification/interfaces.md` | 0.2 | **Ugovor sistema** — head-end API i JSON, token, mediji/XOR/rotacija, MW REST rute + SSE događaji, `request_id`, signal i „SIGNAL LOST”, format snimka, konfiguracija, sve delegirane odluke (Sek. 8) |
| `scripts/make_signal_lost.sh`, `scripts/demo_keys.sh`, `scripts/check_env.sh` | — | **Novo** — generisanje „SIGNAL LOST” segmenta (testirano: 2,0 s, 1920×1080, Main, 25 fps, AAC 48 kHz) i demo ključeva nad snimkom (testirano) |
| `config/receiver.json` | — | **Novo** — jedini konfiguracioni fajl prijemnika (portovi, putanje, tajmeri) |
| `TODO.txt`, `.env.example` | — | Prazno |
| `.gitignore` | — | `build/`, `headend/media/`, `tests/e2e/node_modules/`, `__pycache__/`, `.env` |
| `headend/` | v0.1 | **Kod** — `headend.py` (auth, services, EPG, ključevi, live DASH + XOR, admin simulacije), `channels.json`, `users.json`, `add_user.py`; `media/` generiše `scripts/prepare_media.py` |
| `middleware/` | v0.1 | **Kod** — C++17: `util/`, `pal/` (crypto, storage, http), `mw/` (live_receiver, pvr_control, epg, setup, reminder, receiver), `api/` (REST+SSE 8090, lokalni DASH 8091); 15 GoogleTest testova |
| `web/` | v0.1 | **Kod** — vanilla JS MVP: `model.js`, `player.js` (Shaka 5.3.6 u `vendor/`), `router.js`, `screens/` (login, live, channel_list, epg, recordings, playback, settings, dialogs) |
| `tests/` | — | `integration/test_api_flow.py` (21/21), `integration/test_schedule.py` (5/5), `e2e/ui_smoke.mjs` (24/24, puppeteer-core + Chrome) — sve prolazi 30.11.2026. |
| `scripts/run_demo.sh`, `stop_demo.sh` | — | Pokretanje/zaustavljanje celog sistema (kiosk Chrome, `--window`, `--no-browser`) |
| `all-lectures.pdf` (koren) | — | Identična kopija `AI_CONTEXT/all-lectures.pdf`, nije u git-u |

README.md je ažuriran (30.11.2026.) sa uputstvom za pokretanje, tasterima, simulacijama i testovima.

---

## 7. Ispravke u odnosu na `AI_CONTEXT_G7.md` v2.3

1. Dokument ne postoji kao `AI_CONTEXT.md` u korenu, već kao `AI_CONTEXT/AI_CONTEXT_G7.md`; u zaglavlju piše v2.3, a u §4.2 „Verzija 2.2”.
2. §2.2 koristi staru numeraciju (`HLR-16`…`HLR-52`) — zamenjeno aktuelnim `HLR-01`–`HLR-11` + `REQ-XX`.
3. §4.2 / §5: `test_specification.md` i `traceability-matrix.md` nisu prazni ni „naredni korak” — oba su urađena (v1.0).
4. §4.2: `FR.md` je v2.2 (ne v2.1); v2.0 / v1.0 u §4.2 „Status” su zastarele.
5. §4.2: radni direktorijum `/home/sinisa/...` je lokalna putanja jednog člana — koristiti relativne putanje.
6. §2.1: MVP, Shaka Player/MSE, WebSocket, CTest i `ffprobe` dolaze iz **instrukcija**, ne iz predavanja; REST metode `GET KEY`/EPG nisu iz predavanja (predavanja: `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET SERVICE INFO`).
7. Dodata napomena da „Project 2” iz predavanja (Android/Cuttlefish/Comedia) nije naš projekat.
8. Dodata otvorena pitanja OQ-09–OQ-11 (Sekcija 8).
9. Dodato upozorenje o riziku roka (Sekcija 9).

---

## 8. Otvorena pitanja

> **Kompletan spisak pitanja za implementaciju (Q-01–Q-98, sa prioritetima P1–P3) nalazi se u [`open-questions.md`](../open-questions.md).** Tim na njih odgovara sam; LLM ne pravi pretpostavke umesto tima. Otvorena OQ pitanja ispod preneta su tamo.

| ID | Pitanje | Status |
| :--- | :--- | :--- |
| OQ-01 | Stack u okviru Linux + Web | ✅ `TR-SW.md` Sek. 3–4 |
| OQ-02 | Algoritam, tabela ključeva, sistemska funkcija | ✅ `TR-SW.md` Sek. 3.2, `TR-SW-16/17` |
| OQ-03 | Ko obezbeđuje OTT MW REST + DASH server sa rotacijom ključa (postoji li gotov ili ga tim pravi, npr. Python + `FFmpeg`)? | ⏳ Otvoreno — **blokira implementaciju** |
| OQ-04 | Tačan tekst poruke o preklapanju termina i o propuštenom zakazanom snimanju (`US-20`) | ⏳ Otvoreno |
| OQ-05 | Promena kanala usred snimanja i heterogeni tokovi | ✅ ujednačeni testni kanali (`TR-SW-13`); način reprodukcije vidi `architecture_design.md` (odluka AD-04) |
| OQ-06 | Dvotačka u nazivu `YYYY:MM:DD_HH:MM_CHANNEL` | ✅ dozvoljena na `ext4`, uz escapovanje u URL-ovima |
| OQ-07 | Prioritet Log Out vs. puna podešavanja | ✅ `REQ-35` obavezno, `REQ-39`–`REQ-47` proširenje |
| OQ-08 | Oznaka grupe u zaglavljima | ✅ `Grupa 7` |
| OQ-09 | HTTP server biblioteka | ✅ `cpp-httplib` + SSE (Q-42) |
| OQ-10 | Šta radi `R` na neenkriptovanom kanalu | ✅ Rešeno 30.11.2026 (Q-55): snima se uz lokalno šifrovanje slučajnim ključem (`TR-SW-10`, `TR-SW-13`, `REQ-20`, `TC-50`) |
| OQ-11 | Tačne verzije Shaka Player i Chromium-a za demo | ⏳ Otvoreno |
| OQ-12 | Potvrditi AD-08: odvojene video/audio trake sa poravnatim segmentima i zajedničkim `key_id` po indeksu (utiče na head-end, `Stream RX`, PVR i `.keys.json`) | ⏳ Otvoreno — odluka tima |
| OQ-13 | Koliko često se EPG ponovo preuzima | ✅ Rešeno 30.11.2026: pri pokretanju i periodično na 30 min (`TR-SW-09` v2.2) |
| OQ-14 | REST komanda za EPG u `I_WebControlAPI` | ✅ Rešeno: `GET /api/epg?channel_id=<id>` (`TR-SW-24` v2.2) |
| OQ-15 | Ponašanje pri neuspelom osvežavanju EPG-a | ✅ Rešeno 30.11.2026: zadržava se poslednji preuzet EPG; ako nijednom nije preuzet → `available: false` i poruke iz `REQ-14`/`REQ-17` (`TR-SW-09`, `TC-17`) |

---

## 9. Plan i rizik

**Rizik:** danas je 30.11.2026, a odbrana je 03.12.2026. Specifikacija je kompletna, ali **ne postoji nijedna linija koda**. Implementacija je obavezan isporučivi rezultat.

**Okruženje (provereno 30.11.2026):** razvojni računar ima **Ubuntu 26.04.1 LTS** (GCC 15, CMake 4.2 + Ninja + ccache, Python 3.14, FFmpeg 8.0, **Google Chrome 158**, Valgrind, clang-format/clang-tidy, cppcheck); specifikacija cilja Ubuntu 24.04, pa kod mora da se prevodi na oba. `scripts/check_env.sh` prolazi (izlaz 0). **Funkcionalno provereno:** (1) CMake + Ninja projekat sa `cpp-httplib` + `libcurl` + `nlohmann/json` + GoogleTest/CTest, Valgrind bez grešaka — `cpp-httplib` se uključuje preko `pkg_check_modules(... cpp-httplib)`, jer Ubuntu paket nema CMake config; (2) headless Chrome + Shaka 5.3.6 (`web/vendor/`) pušta DASH 1080p H.264 Main + AAC (`avc1.4d4028`, `mp4a.40.2`): 99 dekodiranih / 0 izgubljenih kadrova; (3) `FFmpeg` preuzima HLS izvor i transkoduje ga u naš DASH profil; (4) `make_signal_lost.sh` radi; (5) Mermaid CLI radi preko `/usr/bin/google-chrome`.

**Preporučeni redosled (minimalni demonstrabilni lanac prvo):**
1. Testni head-end: `FFmpeg` → DASH (H.264/AAC, segment 2 s) + XOR-128 po segmentu + rotacija `X-Key-Id` + mini OTT MW REST (`login`, `services`, `epg`, `key`) — rešava OQ-03.
2. C++ MW: `Stream RX` → `I_SystemCryptoPAL` (XOR) → `I_LocalMediaStream` → Shaka Player u Chromium-u (dokaz: slika i zvuk).
3. Snimanje: grananje enkriptovanih segmenata u `PVR Writer` + `.keys.json`; reprodukcija preko sistemske funkcije; tri scenarija ključa.
4. Web UI MVP: login, zapper, lista, banner, zvuk, EPG.
5. Pauza / promena kanala tokom snimanja, Copy/Cut/Delete, Settings, zakazivanje (proširenja) — po preostalom vremenu.
6. Izvršiti `TC-XX` koji pokrivaju demo, sačuvati dokaze (`ffprobe`, `sha256sum`, logovi), pripremiti 5 slajdova.

**Faze V-modela:** Faza 1 (US/UC) ✅ → Faza 2 (HLR) ✅ → Faza 3/4 (FR, NFR, TR-SW) ✅ → Faza 5 ✅ (blok dijagram, dataflow DF-1–DF-6, UML sekvence SEQ-1–SEQ-6, stanja ST-1–ST-3, ugovori u `interfaces.md`, plan provere) → Faza 6 (implementacija + unit/integracioni testovi) ⏳ → Faza 7 (sistemski + prihvatni testovi / demo) ⏳.

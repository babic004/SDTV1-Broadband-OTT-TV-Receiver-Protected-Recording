# AI_CONTEXT.md — Handoff Dokument za Projekat O03 (Broadband OTT TV prijemnik)

**Verzija konteksta:** 2.4 | **Datum ažuriranja:** 30.11.2026.

---

## 1. Pregled projekta, cilj i okruženje

* **Projekat:** Šifra `O03` — *Broadband OTT TV prijemnik: zaštićeno snimanje* (grupni projekat, 3 studenta).
* **Tim (Grupa 7 / G7):**
  * Obradović Duško (`RA 40/2023`)
  * Stevanović Siniša (`RA 58/2023`)
  * Babić Nikola (`RA 94/2023`)
* **Rok i format odbrane:** **03.12.2026.** — 5 minuta prezentacija (**5 slajdova**: uvod, 3 sadržajna slajda, zaključak) + 5 minuta demonstracija uživo (HDMI + projektor) + individualno pitanje za svakog člana.
* **Obavezni isporučivi rezultati:**
  1. Detaljna tehnička specifikacija (slučajevi upotrebe, korisničke priče, HLR, LLR / funkcionalni zahtevi, NFR, tehnički postulati i TR-SW, matrica sledljivosti, specifikacija dizajna sa dijagramima, plan verifikacije sa dokazima).
  2. Funkcionalna implementacija (izvorni kod + uputstvo za pokretanje + ponovljiva demonstracija).
* **Zadatak iz postavke:**
  * *Specifični deo (O03):* Reprodukovati i ručno snimati stream sa jednostavnom custom enkripcijom; demonstrirati ispravan, pogrešan i nedostajući ključ (vidi usvojeni model rotirajućih ključeva po kanalu i sistemskih tabela ključeva u Sekciji 2.2).
  * *Zajednički zahtevi (obavezni za sve projekte):* Live TV zapper (sledeći/prethodni servis, direktan unos broja, lista servisa), info dijalog (info banner) pri promeni servisa, regulacija i utišavanje zvuka, EPG/TV vodič, upravljanje tastaturom kao daljinskim upravljačem (strelice, `ENTER`, brojevi, slova za dijaloge).
  * *Tip prenosa (Broadband OTT):* Lokalni HLS/MPEG-DASH server i javno dostupni OTT streamovi; servisne informacije i EPG dobavljaju se od OTT Middleware (MW) REST servera.
* **Razdvajanje razvojnog i izvršnog okruženja (po `instrukcije_za_izradu_projekata.md`):**
  * **Razvojno okruženje:** Linux/Ubuntu (ili uređivanje na Windows/Linux uz prevođenje i testiranje na Linux-u), Git, HTML/CSS/JavaScript + DevTools pregledača za UI, `FFmpeg` / `ffprobe` za pripremu i nezavisnu inspekciju test-medija, automatizovani testovi (`CTest`), debugger i logovi.
  * **Izvršno okruženje:** PC / **Linux** povezan na ekran/TV preko HDMI i zvučnika; od ponuđenih varijanti (*1. Linux Monolit; 2. Linux + Web; 3. Android TV + TIF*) zaključana je varijanta **2. Linux + Web** (potvrđeno 25.11.2026.).
  * **Usvojeni tehnički stack (`TR-SW.md` v2.1):** Za varijantu **Linux + Web** na izvršnom okruženju **Ubuntu 24.04.5 LTS** usvojeni su: **C/C++17** lokalni middleware servis (`libcurl`, HTTP/JSON REST + WebSocket most, `nlohmann/json`), **HTML5/CSS3/JS + `dash.js` (MSE + `<video>`)** za Web UI/OSD, **MPEG-DASH** (`.mpd` + `init.mp4` + `.m4s` H.264/AAC), custom **XOR-128** enkripcija sa rotirajućim ključevima po kanalu (`X-Key-Id`) i `.keys.json` tabelama ključeva u simuliranoj sistemskoj memoriji (`./sys_mem/keys/`), te `chmod 600` zaštita lokalnog fajla tokena. Detalji su definisani u `specification/TR-SW.md`.

---

## 2. Usvojene arhitektonske, funkcionalne i dizajnerske odluke

### 2.1 Metodološka pravila i principi iz `all-lectures.pdf` (Predavanja 1–7) i `instrukcije_za_izradu_projekata.md`

* **Obavezan tok rada (V-model):** `slučaj upotrebe → zahtevi (US → HLR → LLR/REQ + NFR + TR-SW) → specifikacija dizajna → implementacione iteracije → provera`. Svaki nivo na levoj strani V-modela ima direktan verifikacioni par na desnoj strani.
* **Pravila pisanja zahteva i tehničkih postulata:**
  * Zabranjene su nemerljive formulacije (npr. *"sistem treba da bude brz i pouzdan"*). Svaki detaljni zahtev (`REQ-XX`, `NFR-XX`) mora imati konkretnu operaciju, očekivani ishod, merljiv kriterijum i definisan način provere (`TC-XX`).
  * Jasno razdvojiti **obavezne funkcionalnosti** od **mogućih proširenja** (kako u zahtevima, tako i u test planu).
  * Obavezno definisati rubne slučajeve: nedostajuća datoteka, neispravni podaci, prekid mreže/napajanja i promena korisničkog izbora pre završetka prethodne operacije (asinhroni konflikti/otkazivanje).
  * U okviru zahteva definisati osnovne tehničke postulate: formate/standarde, tip putanje signala, raslojavanje softvera, ključne interfejse, granice modula i dizajn šablone (npr. **MVP** za aplikaciju — uz obavezno objašnjenje *koji problem rešava i gde se tačno vidi u rešenju*, ne samo navođenje naziva).
* **Konceptualni okvir i OTT pipeline (Predavanja 1, 2 i 4):**
  * Tri tehničke faze: *Production (Head-end: Versioning, A/V Coding, Metadata prep, Encryption, Chunking, Publishing) → Distribution (Broadband non-managed / OTT: IP → TCP ili UDP/QUIC → HTTP(S) → MPEG-DASH `.mpd` + fMP4/CMAF chunk fajlovi; one-to-one pull model) → Consumption (Reception → Processing → Presentation)*.
  * **OTT potrošački lanac (bez broadcast RF front-enda):** Nema RF tjunera, demodulatora, FEC-a ni hardverskog DVB CAS-a. CPU izvršava `Stream RX` (HTTP preko TCP/IP steka), `Decryption / Access Control` (sistemska funkcija za dekriptovanje), `SW Demux`, `C&C` (orkestraciju), `Metadata parsing` i `UI/HMI`. `Audio/Video Decoders` proizvode PCM audio i video frejmove, `GPU` vrši **Composition / Layering / Blending** (video + OSD sloj) ka `HDMI TX`, a zvuk ide ka zvučnicima. `Shared Memory` čini `RAM` (baferi, trenutno aktivni ključ kanala za Live TV) i `Flash / Disk` (deterministički token sa `chmod 600`, enkriptovani snimci, metapodaci, podešavanja, i **zaštićeni sistemski deo memorije** sa posebnim `.keys.json` fajlovima).
  * **Razdvajanje Data i Metadata (i komandnog vs. medijskog interfejsa u Linux + Web):**
    * *Data:* enkriptovani/dekriptovani A/V segmenti (`H.264/AVC`, `AAC-LC`, `fMP4/CMAF`).
    * *Metadata & C&C:* zasebna isporuka preko HTTP REST API-ja (`JSON` — `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET EPG`, `GET CHANNEL KEY`), `.mpd` manifesti, metapodaci lokalnih snimaka i sistemski `.keys.json` fajlovi. U Linux + Web varijanti komandni interfejs (`I_WebControlAPI`: HTTP/JSON + WebSocket) i tok medijskih podataka (`I_LocalMediaStream`) strogo su razdvojeni.
* **Video kodiranje, sinhronizacija i implikacije na O03 (Predavanje 3):**
  * Video kompresija koristi **GOP** (*Group of Pictures*): počinje celim **I-frejmom**, praćenim prediktovanim **P/B-frejmovima**. Operacije `Cut` (`US-18`), premotavanje po frejmovima (`US-16`) i prelazak na drugi kanal tokom snimanja (`US-08`) moraju uvažiti granice GOP-a / I-frejmova i segmenata.
  * Sinhronizacija se zasniva na **DTS/PTS** u odnosu na referentni takt; prihvatljiva A/V **lipsync tolerancija je $\le 150\text{ ms}$**.
* **Slojevita arhitektura Host SW-a i odgovornosti slojeva (Predavanja 5, 6 i 7):**
  * **Drivers / HAL** (*„Šta hardver može?”*): Linux kernel drajveri (`open`, `close`, `ioctl`, `read`, `write`), baferi (*producer-consumer*), VDEC/ADEC/GPU/HMI/I/O.
  * **Platform / PAL / OS** (*„Šta programer želi?”*): OS *in the small*, Common Libs (`libcurl`, POSIX/STL), **A/V SDKs** (`FFmpeg` / `ffprobe` za pripremu i verifikaciju) i **sistemski kripto/dekripcioni modul** (`I_SystemCryptoPAL` sa ekskluzivnim pristupom `.keys.json` u simuliranoj sistemskoj memoriji). Platformske zavisnosti izdvajaju se od prenosive logike kroz **wrapper / glue interfejse** (`I_SystemCryptoPAL`, `I_StoragePAL`, `I_OttMiddlewareClient`).
  * **Middleware / AL** (*„Šta aplikacija / korisnik želi?”*): C/C++17 servis sa modulima **Service Control**, **Player & Route Manager**, **EPG Control**, **Reminder / Scheduler**, **PVR Control**, **Setup** i **Local HTTP/WS Bridge**. Jasno označiti šta tim implementira, šta preuzima iz biblioteka i šta simulira.
  * **Application (Live TV Web App / OSD):** Isključivo prezentacija i korisnička interakcija (MVP šablon) + `dash.js` / MSE `<video>`. Ne sadrži kriptografiju, pristup disku ni parsiranje toka.
* **Obavezni dijagrami u fazi dizajna (Predavanja 2–7 + Instrukcije):**
  1. Arhitekturni blok dijagram po slojevima (HAL / PAL / Middleware / Web App).
  2. Dataflow / Signal Path dijagrami sa numerisanim strelicama i anotacijama protokola/formata (razdvojeno Data i Metadata, uz producer–consumer vlasništvo bafera).
  3. UML sekvencijalni dijagrami (Command & Control) sa stvarnim modulima, API pozivima, asinhronim callbackovima, greškama i otkazivanjem.
  4. Dijagram stanja ili tabela prelaza za stanje prijemnika/aplikacije.
* **Formalna provera, dokazi i rad sa LLM-om (`instrukcije_za_izradu_projekata.md` Sekcije 3–4):**
  * Svaki važan test (`TC-01`–`TC-22`) prati strukturu: `oznaka testa → zahtev → preduslovi i ulaz → koraci → očekivani rezultat → stvarni rezultat i dokaz`.
  * Razlikovati **jedinične**, **integracione**, **sistemske** i **testove prihvatanja**; jasno beležiti status: **uspešno**, **neuspešno**, **nije izvršeno**, **nije moguće proveriti**.
  * Koristiti nezavisnu proveru medija (`ffprobe -show_programs -show_streams`, SHA-256 kontrolna suma); ne menjati zahteve samo da bi test prošao; raditi u malim, proverljivim iteracijama i deliti ugovore interfejsa u timu.
  * LLM **NE SME samostalno izmišljati nedostajuće zahteve** i predstavljati ih kao deo zadatka.

### 2.2 Konkretne odluke ponašanja sistema (usklađeno sa `user_story.md` v2.3, `use_case.md` v1.2, `HLR.md` v3.0, `FR.md` v2.3)

* **Autentifikacija, rotirajući ključevi po kanalu i tabele ključeva (`US-01`, `US-12`–`US-14`, `UC-01`, `UC-06`, `UC-08`, `HLR-01`, `HLR-02`, `HLR-04`, `HLR-08`, `HLR-10`, `REQ-01`–`REQ-06`, `REQ-30`, `REQ-31`, `REQ-35`):**
  * Sa servera dolazi **već enkriptovan** Broadband OTT stream; **svaki kanal ima svoj ključ koji se periodično menja**.
  * Korisnik **samo pri prvoj prijavi** unosi korisničko ime i lozinku (bez ručnog unosa ključa, potvrda na `ENTER`). Headend vraća **deterministički token** koji se **čuva na disku** van Web root-a sa `chmod 600` (sledeće pokretanje preskače login ekran). Za iste kredencijale headend uvek vraća isti token (iz tokena se ne mogu dobiti kredencijali).
  * Za Live TV klijent tokenom pribavlja trenutno važeći ključ izabranog kanala; pri svakoj periodičnoj rotaciji ključa (ili nakon prekida mreže) klijent pomoću tokena tiho preuzima novi ključ tog kanala bez pucanja streama (`REQ-04`).
  * **Podaci o zaštiti / tabele ključeva za snimke:** Tokom snimanja sistem paralelno pravi i ažurira **tabelu ključeva** (`.keys.json`) koja beleži koji je ključ korišćen u kom periodu / za koji opseg segmenata. Tabela ključeva čuva se u **posebnom fajlu u sistemskom delu memorije** (`./sys_mem/keys/`) i pristupa joj se **isključivo pozivom sistemske funkcije za dekriptovanje videa** u `I_SystemCryptoPAL`.
  * Pogrešni kredencijali → *"Pogrešni podaci, pokušajte ponovo"*, login ekran ostaje.
  * Server odbije sačuvani token (istekao/nevažeći) → *"Neispravni login podaci"*; ponovna prijava preko *Log Out*.
  * Server nedostupan, lista kanala prazna ili prekid mreže ($> 5\text{ s}$) tokom gledanja → **"No Signal"** na Live TV-u, dok su **offline pregled i reprodukcija postojećih snimaka mogući**.
* **Zapper, Lista, Info Banner, Zvuk, EPG (`US-02`–`US-07`, `UC-02`, `UC-03`, `HLR-02`, `HLR-07`, `HLR-09`, `REQ-08`–`REQ-19`):**
  * **Channel Up/Down (`REQ-08`, `REQ-09`):** `↑`/`↓` sa cikličnim prelazom (*wrap-around*); **debounce od $500\text{ ms}$** nakon poslednjeg pritiska pre učitavanja novog streama i otkazivanje prethodnog nedovršenog zahteva (`request_id`).
  * **Numeric Zapping (`REQ-10`):** Cifre `0–9`, OSD prikaz, **$2000\text{ ms}$** timeout ili odmah na `ENTER`; nepostojeći broj → *"Kanal ne postoji"* ($2\text{ s}$).
  * **Lista kanala (`REQ-11`, `REQ-12`):** Taster `L`; prikazuje najviše **7 kanala** istovremeno, fokus **uvek centriran** (3 iznad + fokus + 3 ispod), dvosmerni *wrap-around*; za $< 7$ kanala bez skrolovanja i centriranja.
  * **Info Banner (`REQ-13`, `REQ-14`):** Taster `I` ili automatski **$5000\text{ ms}$** pri promeni kanala; sadrži broj/naziv kanala, naziv + satnicu + progress bar **trenutne** emisije, naziv + vreme početka **sledeće** emisije (ili status nedostupnosti EPG-a).
  * **Zvuk (`REQ-15`, `REQ-16`):** `+`/`-` korak **$5\%$**, horizontalni OSD klizač ($0\text{–}100\%$) vidljiv **$2000\text{ ms}$** u donjem delu ekrana; `M` je Mute/Unmute. Pritisak `+`/`-` tokom Mute moda **automatski deaktivira Mute** i nastavlja od prethodne vrednosti (ne od $0\%$).
  * **EPG (`REQ-17`, `REQ-18`):** Taster `G`, hronološki raspored emisija po kanalima sa OTT MW; navigacija strelicama i **promena kanala unutar EPG prikaza** (`ENTER` prebacuje na kanal, `ESC`/`G` zatvara).
* **Zaštićeno snimanje, pauza i upravljanje snimcima (`US-08`–`US-13`, `US-15`–`US-18`, `UC-04`, `UC-06`, `UC-07`, `HLR-03`, `HLR-04`, `HLR-05`, `HLR-08`, `HLR-10`, `HLR-11`, `REQ-20`–`REQ-38`):**
  * **Trenutno pokretanje snimanja (`REQ-20`, `REQ-21`):** Snima se **isključivo enkriptovan stream** i isključivo nad **Live TV kanalom**. Pritiskom na `R` (ili *Počni snimanje* u podešavanjima) Live TV se ne pauzira i snimanje **odmah započinje bez čekanja na `ENTER`**. Odmah se kreira snimak na podrazumevanoj internoj lokaciji (`./recordings/`) sa podrazumevanim nazivom **`YYYY:MM:DD_HH:MM_CHANNEL`** i `.keys.json` u sistemskoj memoriji (`fflush`/`fsync` radi otpornosti na nestanak struje / `SIGKILL`), uz trepćući indikator `● REC`.
  * **Prostor na disku (`REQ-24`, `NFR-13`):** Minimalni prag je **$500\text{ MB}$** pre i tokom snimanja (`statvfs`); pri padu ispod $500\text{ MB}$ snimanje se automatski zaustavlja i bezbedno čuva.
  * **Promena kanala tokom snimanja (`REQ-23`):** Snimanje se **ne prekida** — u isti snimak nastavlja se upis novog kanala uz dodavanje novog unosa ključa u `.keys.json`.
  * **Pauza snimanja (`REQ-25`):** `SPACE` tokom snimanja pauzira upis (`⏸ PAUZA`), Live TV nastavlja normalno; segmenti tokom pauze se odbacuju; ponovni `SPACE` nastavlja upis i po potrebi dopunjava `.keys.json`.
  * **Zaustavljanje i čuvanje (`REQ-26`, `REQ-27`):** Ponovnim `R` snimanje staje i otvara se dijalog za izmenu naziva i interne lokacije (`realpath` Storage Guard odbija USB/eksterne putanje); `ESC` čuva pod podrazumevanim nazivom i lokacijom.
  * **Lista snimaka i padajući meni (`REQ-28`, `REQ-29`):** Taster `P` prikazuje **isključivo snimke prijavljenog korisnika** (online i offline; `HTTP 403` za tuđe). Na `ENTER` otvara se padajući meni: **Play**, **Copy**, **Cut**, **Delete** (bez prečica na tastaturi).
  * **Reprodukcija (online i offline) i demo scenariji za ključeve (O03):**
    * *Ispravan ključ (`REQ-30`, `TC-14`):* `Play` preko `I_SystemCryptoPAL` čita `.keys.json` i dešifruje po segmentu — radi i **offline**.
    * *Periodična rotacija / oporavak Live TV (`REQ-04`, `TC-04`):* Prekid mreže tokom rotacije ključa, povratak mreže i tiha obnova ključa bez pucanja streama.
    * *Nedostajuća ili neispravna tabela ključeva (`REQ-31`, `TC-15`):* `I_SystemCryptoPAL` vraća `ERR_KEY_MISSING` / `ERR_KEY_INVALID` (ISO BMFF provera pada) i blokira reprodukciju uz poruku greške.
  * **Premotavanje (`REQ-32`, `REQ-33`):** `SPACE` pauza/nastavak, `ESC` povratak u listu (bez pamćenja pozicije); `←` ($-5\text{ s}$) / `→` ($+5\text{ s}$) sa **$250\text{ ms}$** debounce-om i prikazom po jednog dešifrovanog kadra na $250\text{ ms}$ pri držanju.
  * **Copy (`REQ-36`), Cut (`REQ-37`, `REQ-38`), Delete (`REQ-34`):** Isključivo iz padajućeg menija; `Copy` samo na internu putanju uz kloniranje `.keys.json`; `Cut` seče sa početka/kraja bez neenkriptovanog upisa na disk uz reindeksiranje `.keys.json`; `Delete` uz potvrdu briše snimak, metapodatke i `.keys.json`.
* **Podešavanja, Odjava i Zakazano snimanje (`US-14`, `US-19`, `US-20`, `UC-05`, `UC-08`, `HLR-01`, `HLR-06`, `REQ-35`, `REQ-39`–`REQ-47`):**
  * **Settings meni (`REQ-35`, `REQ-39`–`REQ-42`):** Taster `S`, **4 kategorije**: `Video` (osvetljenje, kontrast, veličina fonta, rezolucija prozora aplikacije), `Audio` (Mono/Stereo, jačina, fiksni izlaz **Speaker**), `Recordings` (snimanje, zakazivanje, lista, slobodna/zauzeta memorija po korisnicima, podrazumevana interna lokacija), **Log Out** (zasebna 4. kategorija — obavezni deo).
  * **Odjava (`REQ-35`):** Briše **samo sačuvani token** (`chmod 600` fajl); `.keys.json` fajlovi ostaju sačuvani. Odjava tokom aktivnog snimanja nudi bezbedno čuvanje snimka pre odjave.
  * **Zakazano snimanje (`REQ-43`–`REQ-47`):** Ručni unos sa validacijom 5 pravila, lista i otkazivanje, podsetnik tačno **$60\text{ s}$** pre početka (**Pređi** / **Otkaži**, rešavanje sukoba sa ručnim snimanjem), automatsko izvršenje i jednokratno obaveštenje za propušteni termin.
  * **Globalni `ESC` (`REQ-19`):** Uvek vraća tačno jedan nivo unazad bez zatvaranja aplikacije.

---

## 3. Izričito odbačene opcije (NE predlagati ponovo)

* **Jedan statički korisnički ključ isključivo u RAM-u (bez tabela ključeva):** Odbačeno — svaki kanal ima svoj periodično rotirajući ključ, a snimci koriste `.keys.json` u sistemskoj memoriji preko sistemske funkcije za dekriptovanje.
* **Blokiranje offline reprodukcije postojećih snimaka bez internet veze:** Odbačeno — offline reprodukcija radi pomoću lokalnih `.keys.json` tabela.
* **Brisanje tabela ključeva prilikom odjave (`Log Out`):** Odbačeno — `Log Out` uklanja samo token, tabele se brišu samo pri `Delete`.
* **Kopiranje ili čuvanje snimaka na eksterni medijum (USB fleš):** Odbačeno — dozvoljeno isključivo unutar internog skladišta (`realpath` Storage Guard).
* **Checkbox za neenkriptovano snimanje (`US-08`):** Odbačeno — sistem snima isključivo enkriptovani stream.
* **Dijalog za naziv i lokaciju PRE pokretanja snimanja:** Odbačeno — `R` odmah pokreće snimanje (`YYYY:MM:DD_HH:MM_CHANNEL`), a dijalog izmene se otvara pri zaustavljanju (`R`).
* **Dijalog upozorenja/prekida pri promeni kanala tokom snimanja:** Odbačeno — snimanje se nastavlja u isti snimak uz upis novog ključa u `.keys.json`.
* **`Log Out` unutar kategorije `Recordings`:** Odbačeno — `Log Out` je zasebna **4. kategorija** u `Settings`.
* **Tehnički detalji u `user_story.md`, `HLR.md` i `FR.md`:** Odbačeno — tiha zamena ključa, protokoli, endpointi, `fsync`/`realpath` i strukture tabela drže se isključivo u `TR-SW.md` (i delimično u `use_case.md`).
* **Dijalog za ručni unos ključa pri prijavi ili pri reprodukciji snimka:** Odbačeno.
* **Aktiviranje snimanja nad već snimljenim fajlovima:** Odbačeno.
* **Ručna promena kvaliteta OTT streama kroz `Settings → Video → Resolution`:** Odbačeno — menja isključivo rezoluciju prozora aplikacije.
* **Tastaturne prečice za `Log Out` (`X`), `Copy` (`C`), `Cut` (`T`) i `Delete` (`DELETE`):** Odbačeno.
* **$300\text{ ms}$ debounce za rapid zapping i $50\text{ MB}$ limit prostora:** Odbačeno — usvojeno **$500\text{ ms}$** i **$500\text{ MB}$**.
* **Prikaz snimaka drugih korisnika u listi:** Odbačeno — potpuna izolacija po korisniku (`HTTP 403`).
* **Komercijalni DRM (Widevine, PlayReady, FairPlay) i hardverski DVB tjuner/CAS:** Van opsega sistema.
* **Linearni razvoj ("sve odjednom" ili kodiranje pre dokumentacije):** Odbačeno u korist V-modela.

---

## 4. Trenutna struktura fajlova, pravila nivoa zahteva i urađeni posao

### 4.1 Strogo razdvajanje nivoa zahteva (`HLR` vs. `FR` vs. `NFR` vs. `TR-SW`) — odluka od 30.11.2026.

1. **`HLR.md` (v3.0):** Perspektiva krajnjeg korisnika — 11 zahteva (`HLR-01`–`HLR-11`) u 3 kategorije, bez tehničkih detalja, pokrivaju svih 20 `US` i 8 `UC`.
2. **`FR.md` (v2.3):** 47 atomskih funkcionalnih zahteva (`REQ-01`–`REQ-47`) u tabelarnom formatu (`ID | Name | Req Statement | Rationale | Priority | Parent`), bez tehničkih detalja (termin *podaci o zaštiti snimka*), povezani sa `traceability-matrix.md` i `test_specification.md`.
3. **`NFR.md` (v1.2):** 15 merljivih nefunkcionalnih zahteva (`NFR-01`–`NFR-15`) u 8 kategorija, sa numeričkim pragovima (uključujući odzivnost UI-ja $\le 100\text{ ms}$ u `NFR-01`) i usklađenim `TC-01`–`TC-22` referencama.
4. **`TR-SW.md` (v2.1):** Arhitekturni postulati (Sekcije 2–7) + 28 imenovanih tehničkih softverskih zahteva po domenima (`TR-SW-01`–`TR-SW-28`), uključujući `chmod 600` zaštitu tokena u `TR-SW-01`.

### 4.2 Postojeći i završeni fajlovi

* **Radni direktorijum:** `/home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording`
* **Dokumenti u `specification/` i `AI_CONTEXT/`:**
  * `specification/user_story.md` *(Verzija 2.3 — Finalna)* — Profil korisnika i 20 korisničkih priča (`US-01`–`US-20`).
  * `specification/use_case.md` *(Verzija 1.2 — Finalna)* — Akteri, granice sistema i 8 slučajeva korišćenja (`UC-01`–`UC-08`).
  * `specification/HLR.md` *(Verzija 3.0 — Finalna)* — 11 zahteva visokog nivoa (`HLR-01`–`HLR-11`).
  * `specification/FR.md` *(Verzija 2.3 — Ažurirano 30.11.2026.)* — 47 funkcionalnih zahteva (`REQ-01`–`REQ-47`) sa kolonom `Name` i linkovima ka matrici sledljivosti i planu testiranja.
  * `specification/NFR.md` *(Verzija 1.2 — Ažurirano 30.11.2026.)* — 15 nefunkcionalnih zahteva (`NFR-01`–`NFR-15`) usklađenih sa `TC-01`–`TC-22`.
  * `specification/TR-SW.md` *(Verzija 2.1 — Ažurirano 30.11.2026.)* — Arhitekturni postulati + 28 tehničkih softverskih zahteva (`TR-SW-01`–`TR-SW-28`).
  * `specification/traceability-matrix.md` *(Verzija 1.1 — Ažurirano 30.11.2026.)* — Potpuna dvosmerna sledljivost (`US/UC ↔ HLR ↔ REQ ↔ NFR ↔ TR-SW ↔ TC-01..TC-22`) bez nepokrivenih zahteva.
  * `specification/test_specification.md` *(Verzija 1.1 — Ažurirano 30.11.2026.)* — 22 kompaktna tabelarna testa razdvojena na **Obavezno** (`TC-01`–`TC-17`) i **Proširenja** (`TC-18`–`TC-22`), sa evidencijom `ffprobe` test-medija, 4 zvanična statusa i 5-minutnim demo scenarijom.
  * `specification/assumptions.md`, `open-questions.md` — trenutno prazni (popuniti pre ili paralelno sa `architecture_design.md`).
  * `AI_CONTEXT/instrukcije_za_izradu_projekata.md` *(Referentni vodič)* — Zvanične smernice predmeta.
  * `AI_CONTEXT/all-lectures.pdf` *(Referentni materijal)* — Predavanja 1–7.
  * `AI_CONTEXT/AI_CONTEXT_G7.md` *(ovaj dokument, Verzija 2.4)* — Ažurirani handover kontekst.
* **Status:** **Faza 1** (`user_story.md` v2.3, `use_case.md` v1.2), **Faza 2** (`HLR.md` v3.0), **Faza 3/4** (`FR.md` v2.3, `NFR.md` v1.2, `TR-SW.md` v2.1), kao i **matrica sledljivosti** (`traceability-matrix.md` v1.1) i **plan provere** (`test_specification.md` v1.1) su **završeni i međusobno usklađeni**. Sledeći korak je **Faza 5** (`architecture_design.md` sa UML dijagramima, uz kratko popunjavanje `assumptions.md` i `open-questions.md`).

---

## 5. Plan budućih koraka (V-Model / V-Shape) i otvorena pitanja

### 5.1 Obavezni tok rada po fazama (V-model sa sledljivošću)

Svaki artefakt na levoj strani ima direktnu referencu (`US-XX` / `UC-XX` ↔ `HLR-XX` ↔ `REQ-XX` ↔ `TR-SW-XX` / `NFR-XX` ↔ `Komponenta/UML` ↔ `TC-01`–`TC-22`) ka odgovarajućem testu na desnoj strani:

```text
FAZA 1: User Stories (US-01..20) & Use Cases (UC-01..08) [DONE] ===> FAZA 7b: Acceptance Testovi / Demo (03.12.2026)
   \                                                                         /
    FAZA 2: HLR (HLR-01..11, v3.0) [DONE] =========================> FAZA 7a: Sistemski testovi (HLR/NFR provera)
       \                                                                   /
        FAZA 3 & 4: FR (v2.3) + NFR (v1.2) + TR-SW (v2.1) [DONE] ==> FAZA 6c: Funkcionalni testovi (TC-01..TC-22)
           \                                                             /
            FAZA 5: Traceability & Test Plan [DONE] + Arhitektura/UML => FAZA 6b: Integracioni testovi (MW/AV/OSD)
               \                                                       /
                =====> FAZA 6a: Implementacija u iteracijama & Unit testovi (CTest)
```

**Detaljan redosled narednih koraka:**
1. **Popunjavanje pratećih beleški (`assumptions.md`, `open-questions.md`):** Kratko obrazložiti izbor čistog MPEG-DASH-a (`dash.js` + fMP4/CMAF) u odnosu na pominjanje HLS-a u opštoj postavci i evidentirati preostala implementaciona pitanja.
2. **Specifikacija dizajna (`architecture_design.md`):**
   * Blok dijagram softverskog steka (označiti: *implementirano* / *biblioteka* / *simulirano*).
   * Precizirati fizički format enkriptovanog snimka na disku (jedan indeksirani kontejner fajl naspram direktorijuma sa `.m4s` segmentima) usklađen sa `TR-SW-11` i `TR-SW-15`, kao i tačne JSON šeme i potpise za 5 logičkih interfejsa (`I_WebControlAPI`, `I_LocalMediaStream`, `I_OttMiddlewareClient`, `I_SystemCryptoPAL`, `I_StoragePAL`).
   * Dataflow / Signal Path dijagrami (Live dešifrovana reprodukcija sa rotacijom ključa, paralelno enkriptovano snimanje sa upisom u `.keys.json` i promenom kanala, offline/online reprodukcija snimka kroz `I_SystemCryptoPAL`, `Cut`).
   * Dijagram stanja / tabela prelaza aplikacije.
   * UML sekvencijalni dijagrami (Prijava/token/ključ po kanalu, Zapping sa debounce-om i `request_id` otkazivanjem, Ručno i zakazano snimanje, Playback iz liste kroz `I_SystemCryptoPAL` sa `ERR_KEY_*`, periodična/tiha zamena ključa pri povratku mreže).
3. **Implementacija u malim, proverljivim iteracijama (odozdo nagore + testiranje po `TC-01`–`TC-22`):**
   * Prvo rizične pretpostavke (prevod, pokretanje okruženja, poziv lokalnog interfejsa, reprodukcija, periodična rotacija ključa i sistemska tabela ključeva) → moduli + `CTest` unit testovi → integracija → acceptance testovi i proba 5-minutne prezentacije (5 slajdova) + 5-minutnog HDMI demoa.

### 5.2 Status otvorenih pitanja (ažurirano 30.11.2026.)

* **OQ-01 (Stack u okviru Linux + Web):** ✅ *Definisano u `TR-SW.md` v2.1:* **C/C++17** lokalni middleware (`libcurl`, HTTP/JSON REST + WebSocket most, `nlohmann/json`), **HTML5/CSS3/JS + `dash.js` (MSE + `<video>`)** za Web UI/OSD u Chromium/Chrome kiosk režimu na **Ubuntu 24.04.5 LTS**.
* **OQ-02 (Enkripcioni algoritam, tabela ključeva i sistemska funkcija za dekriptovanje):** ✅ *Definisano u `TR-SW.md` v2.1:* **XOR-128** (16-bajtni ključ) nad payload-om `.m4s` (fMP4/CMAF) segmenata; tabela ključeva u `./sys_mem/keys/<recording_id>.keys.json` (`recording_id`, `owner`, `algorithm`, `entries[]` sa `segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`); sistemska funkcija u `I_SystemCryptoPAL` vraća `ERR_KEY_MISSING` / `ERR_KEY_INVALID` uz validaciju ISO BMFF potpisa.
* **OQ-03 (Serverska infrastruktura):** *Otvoreno za implementaciju:* Potvrditi da li lokalni testni MPEG-DASH + OTT MW serveri već postoje ili tim pravi sopstveni testni servis (npr. Python/Node + `FFmpeg` DASH segmenter sa rotacijom `X-Key-Id`).
* **OQ-04 (`US-20` tekstovi poruka):** *Otvoreno za implementaciju:* Utvrditi tačan tekst poruke o preklapanju termina i obaveštenja o propuštenom zakazanom snimanju.
* **OQ-05 (Promena kanala tokom snimanja i heterogeni tokovi):** ✅ *Rešeno u `TR-SW.md` v2.1 (Sekcija 3.1 i `TR-SW-13`):* Svi lokalni testni kanali pripremaju se preko `FFmpeg`-a sa ujednačenim A/V parametrima (H.264/AVC zatvoreni GOP, AAC-LC $48\text{ kHz}$, ista rezolucija i framerate) kako bi promena kanala u isti snimak ostala konzistentna bez prekida dekodera.
* **OQ-06 (Dvotačka `:` u nazivu `YYYY:MM:DD_HH:MM_CHANNEL`):** ✅ *Rešeno:* Validna na Linux `ext4` fajl sistemu (uz ispravno escapovanje putanja/URL-ova).
* **OQ-07 (Zavisnost prioriteta odjave i podešavanja):** ✅ *Rešeno u `HLR.md` v3.0 i `FR.md` v2.3:* Odjava kroz podešavanja spada pod obavezni `HLR-01` i `REQ-35` (minimalni okvir `Settings` sa `Log Out`), dok su puna podešavanja (`Video`, `Audio`, `Recordings` statistika i zakazivanje) pod `HLR-06` i `REQ-39`–`REQ-47` (*Proširenje*).
* **OQ-08 (Usaglašavanje oznake grupe u zaglavlju):** ✅ *Rešeno:* Svi dokumenti u `specification/` ujednačeni su na oznaku `Grupa 7` (`G7 (Grupa 7)`).
* **OQ-09 (Fizički format snimka na disku za `TR-SW-11` / `TR-SW-15`):** *Zaključati u `architecture_design.md`:* Odlučiti da li se enkriptovani snimak čuva kao jedan indeksirani binarni fajl (npr. `.orec`) ili kao direktorijum sa `init.mp4` + enkriptovanim `.m4s` segmentima (što olakšava `Cut` i `fsync`, a zahteva preimenovanje direktorijuma u `TR-SW-15`).
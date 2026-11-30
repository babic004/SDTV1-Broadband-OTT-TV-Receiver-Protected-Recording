# AI_CONTEXT.md — Handoff Dokument za Projekat O03 (Broadband OTT TV prijemnik)

**Verzija konteksta:** 2.3 | **Datum ažuriranja:** 30.11.2026.

---

## 1. Pregled projekta, cilj i okruženje

* **Projekat:** Šifra `O03` — *Broadband OTT TV prijemnik: zaštićeno snimanje* (grupni projekat, 3 studenta).
* **Tim (Grupa 7 / G7):**
  * Obradović Duško (`RA 40/2023`)
  * Stevanović Siniša (`RA 58/2023`)
  * Babić Nikola (`RA 94/2023`)
* **Rok i format odbrane:** **03.12.2026.** — 5 minuta prezentacija (**5 slajdova**: uvod, 3 sadržajna slajda, zaključak) + 5 minuta demonstracija uživo (HDMI + projektor) + individualno pitanje za svakog člana.
* **Obavezni isporučivi rezultati:**
  1. Detaljna tehnička specifikacija (slučajevi upotrebe, korisničke priče, HLR, LLR / funkcionalni zahtevi, tehnički postulati, komponente i interfejsi, tokovi podataka, stanja, obrada grešaka, plan verifikacije sa dokazima).
  2. Funkcionalna implementacija (izvorni kod + uputstvo za pokretanje + ponovljiva demonstracija).
* **Zadatak iz postavke:**
  * *Specifični deo (O03):* Reprodukovati i ručno snimati stream sa jednostavnom custom enkripcijom; demonstrirati ispravan, pogrešan i nedostajući ključ (vidi usvojeni model rotirajućih ključeva po kanalu i sistemskih tabela ključeva u Sekciji 2.2).
  * *Zajednički zahtevi (obavezni za sve projekte):* Live TV zapper (sledeći/prethodni servis, direktan unos broja, lista servisa), info dijalog (info banner) pri promeni servisa, regulacija i utišavanje zvuka, EPG/TV vodič, upravljanje tastaturom kao daljinskim upravljačem (strelice, `ENTER`, brojevi, slova za dijaloge).
  * *Tip prenosa (Broadband OTT):* Lokalni HLS server i javno dostupni HLS/MPEG-DASH streamovi; servisne informacije i EPG dobavljaju se od OTT Middleware (MW) REST servera.
* **Razdvajanje razvojnog i izvršnog okruženja (po `instrukcije_za_izradu_projekata.md`):**
  * **Razvojno okruženje:** Linux/Ubuntu (ili uređivanje na Windows/Linux uz prevođenje i testiranje na Linux-u), Git, HTML/CSS/JavaScript + DevTools pregledača za UI, `FFmpeg` / `ffprobe` za pripremu i nezavisnu inspekciju test-medija, automatizovani testovi (`CTest` ili ekvivalent za izabrani backend), debugger i logovi.
  * **Izvršno okruženje:** PC / **Linux** povezan na ekran/TV preko HDMI i zvučnika; od ponuđenih varijanti (*1. Linux Monolit; 2. Linux + Web; 3. Android TV + TIF*) zaključana je varijanta **2. Linux + Web** (potvrđeno 25.11.2026.).
  * **Usvojeni tehnički stack (`TR-SW.md` v2.0):** Za varijantu **Linux + Web** na izvršnom okruženju **Ubuntu 24.04.5 LTS** usvojeni su: **C/C++17** lokalni middleware servis (`libcurl`, HTTP/JSON REST + WebSocket most, `nlohmann/json`), **HTML5/CSS3/JS + `dash.js` (MSE + `<video>`)** za Web UI/OSD, **MPEG-DASH** (`.mpd` + `init.mp4` + `.m4s` H.264/AAC), custom **XOR-128** enkripcija sa rotirajućim ključevima po kanalu (`X-Key-Id`) i `.keys.json` tabelama ključeva u simuliranoj sistemskoj memoriji (`./sys_mem/keys/`). Detalji su definisani u `specification/TR-SW.md`.

---

## 2. Usvojene arhitektonske, funkcionalne i dizajnerske odluke

### 2.1 Metodološka pravila i principi iz `all-lectures.pdf` (Predavanja 1–7) i `instrukcije_za_izradu_projekata.md`

* **Obavezan tok rada (V-model):** `slučaj upotrebe → zahtevi (US → HLR → LLR/REQ + tehnički postulati) → specifikacija dizajna → implementacione iteracije → provera`. Svaki nivo na levoj strani V-modela ima direktan verifikacioni par na desnoj strani.
* **Pravila pisanja zahteva i tehničkih postulata:**
  * Zabranjene su nemerljive formulacije (npr. *"sistem treba da bude brz i pouzdan"*). Svaki detaljni zahtev (`REQ-XX`) mora imati konkretnu operaciju, očekivani ishod, merljiv kriterijum i definisan način provere.
  * Jasno razdvojiti **obavezne funkcionalnosti** od **mogućih proširenja**.
  * Obavezno definisati rubne slučajeve: nedostajuća datoteka, neispravni podaci, prekid mreže/napajanja i promena korisničkog izbora pre završetka prethodne operacije (asinhroni konflikti/otkazivanje).
  * U okviru zahteva definisati osnovne tehničke postulate: formate/standarde, tip putanje signala, raslojavanje softvera, ključne interfejse, granice modula i dizajn šablone (npr. **MVP** za aplikaciju — uz obavezno objašnjenje *koji problem rešava i gde se tačno vidi u rešenju*, ne samo navođenje naziva).
* **Konceptualni okvir i OTT pipeline (Predavanja 1, 2 i 4):**
  * Tri tehničke faze: *Production (Head-end: Versioning, A/V Coding, Metadata prep, Encryption, Chunking, Publishing) → Distribution (Broadband non-managed / OTT: IP → TCP ili UDP/QUIC → HTTP(S) → HLS `.m3u8` / MPEG-DASH `.mpd` + chunk fajlovi; one-to-one pull model) → Consumption (Reception → Processing → Presentation)*.
  * **OTT potrošački lanac (bez broadcast RF front-enda):** Nema RF tjunera, demodulatora, FEC-a ni hardverskog DVB CAS-a. CPU izvršava `Stream RX` (HTTP preko TCP/IP steka), `Decryption / Access Control` (sistemska funkcija za dekriptovanje), `SW Demux`, `C&C` (orkestraciju), `Metadata parsing` i `UI/HMI`. `Audio/Video Decoders` proizvode PCM audio i video frejmove (npr. YUV 4:2:0), `GPU` vrši **Composition / Layering / Blending** (video + OSD sloj) ka `HDMI TX`, a zvuk ide ka zvučnicima. `Shared Memory` čini `RAM` (baferi, trenutno aktivni ključ kanala za Live TV) i `Flash / Disk` (deterministički token, enkriptovani snimci, metapodaci, podešavanja, i **zaštićeni sistemski deo memorije** sa posebnim fajlovima tabela ključeva).
  * **Razdvajanje Data i Metadata (i komandnog vs. medijskog interfejsa u Linux + Web):**
    * *Data:* enkriptovani/dekriptovani A/V segmenti (`H.264/AVC`, `H.265/HEVC`, `VP9`, `AV1`; audio `AAC`/`HE-AAC`/`AC-3`; kontejneri `fMP4/CMAF`, `WebM`, `MPEG-TS` chunkovi).
    * *Metadata & C&C:* zasebna isporuka preko HTTP REST API-ja (`JSON/XML` — `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET SERVICE INFO`, `GET KEY`, EPG), manifest fajlovi (`.m3u8`, `.mpd`), metapodaci lokalnih snimaka i sistemski fajlovi tabela ključeva. U Linux + Web varijanti komandni interfejs (HTTP/JSON + WebSocket) i tok medijskih podataka moraju biti jasno razdvojeni u dizajnu.
* **Video kodiranje, sinhronizacija i implikacije na O03 (Predavanje 3):**
  * Video kompresija koristi **GOP** (*Group of Pictures*): počinje celim **I-frejmom**, praćenim prediktovanim **P/B-frejmovima**. Operacije `Cut` (`US-18`), premotavanje po frejmovima (`US-16`) i prelazak na drugi kanal tokom snimanja (`US-08`) moraju uvažiti granice GOP-a / I-frejmova i segmenata.
  * Sinhronizacija se zasniva na **DTS/PTS** u odnosu na referentni takt; prihvatljiva A/V **lipsync tolerancija je ~150 ms**.
* **Slojevita arhitektura Host SW-a i odgovornosti slojeva (Predavanja 5, 6 i 7):**
  * **Drivers / HAL** (*„Šta hardver može?”*): Linux kernel drajveri (`open`, `close`, `ioctl`, `read`, `write`), baferi (*producer-consumer*), VDEC/ADEC/GPU/HMI/I/O.
  * **Platform / PAL / OS** (*„Šta programer želi?”*): OS *in the small*, Common Libs (TCP/IP, SSL, OpenGL), **A/V SDKs** (npr. `FFmpeg` / `GStreamer` / `hls.js` + MSE) i **sistemski kripto/dekripcioni modul** (sistemska funkcija za dekriptovanje videa sa ekskluzivnim pristupom tabelama ključeva u sistemskom delu memorije). Platformske zavisnosti izdvajaju se od prenosive logike kroz **wrapper / glue interfejse**.
  * **Middleware / AL** (*„Šta aplikacija / korisnik želi?”*): OTT Client, Media Player, i funkcionalni moduli: **Service Control**, **Player + Route manager**, **EPG Control / Event Information Manager**, **Reminder** (zakazana snimanja i 1-minutni tajmer), **PVR Control** (snimanje, pauza, lista, play, copy, cut, delete + održavanje tabela ključeva) i **Setup** (perzistencija podešavanja, tokena i poslednjeg kanala). Jasno označiti šta tim implementira, šta preuzima iz biblioteka i šta simulira.
  * **Application (Live TV App / Web OSD):** Isključivo prezentacija i korisnička interakcija (MVP šablon) — prima tastere, poziva asinhrone MW API-je, obrađuje callbackove/događaje i osvežava OSD. Ne sme sadržati logiku parsiranja, kriptografije ni niskog upravljanja uređajem.
* **Obavezni dijagrami u fazi dizajna (Predavanja 2–7 + Instrukcije):**
  1. Arhitekturni blok dijagram po slojevima (HAL / PAL / Middleware / Web App).
  2. Dataflow / Signal Path dijagrami sa numerisanim strelicama i anotacijama protokola/formata (razdvojeno Data i Metadata, uz producer–consumer vlasništvo bafera).
  3. UML sekvencijalni dijagrami (Command & Control) sa stvarnim modulima, API pozivima, asinhronim callbackovima, greškama i otkazivanjem.
  4. Dijagram stanja ili tabela prelaza za stanje prijemnika/aplikacije.
* **Formalna provera, dokazi i rad sa LLM-om (`instrukcije_za_izradu_projekata.md` Sekcije 3–4):**
  * Svaki važan test prati strukturu: `oznaka testa → zahtev (REQ-XX) → preduslovi i ulaz → koraci → očekivani rezultat → stvarni rezultat i dokaz`.
  * Razlikovati **jedinične**, **integracione** i **testove prihvatanja**; jasno beležiti status: **uspešno**, **neuspešno**, **nije izvršeno**, **nije moguće proveriti**.
  * Koristiti nezavisnu proveru medija (`ffprobe -show_programs -show_streams`, kontrolna suma/identitet uzoraka); ne menjati zahteve samo da bi test prošao; raditi u malim, proverljivim iteracijama i deliti ugovore interfejsa u timu.
  * LLM **NE SME samostalno izmišljati nedostajuće zahteve** i predstavljati ih kao deo zadatka.

### 2.2 Konkretne odluke ponašanja sistema (usklađeno sa `user_story.md` v2.3, `use_case.md` v1.2, `HLR.md` v2.2)

* **Autentifikacija, rotirajući ključevi po kanalu i tabele ključeva (`US-01`, `US-12`–`US-14`, `UC-01`, `UC-06`, `UC-08`, `HLR-01`–`HLR-03`, `HLR-26`–`HLR-31`, `HLR-52`):**
  * Sa servera dolazi **već enkriptovan** Broadband OTT stream; **svaki kanal ima svoj ključ koji se periodično menja**.
  * Korisnik **samo pri prvoj prijavi** unosi korisničko ime i lozinku (bez ručnog unosa ključa, potvrda na `ENTER`). Headend vraća **deterministički token** koji se **čuva na disku** (sledeće pokretanje preskače login ekran). Za iste kredencijale headend uvek vraća isti token (iz tokena se ne mogu dobiti kredencijali).
  * Za Live TV klijent tokenom pribavlja trenutno važeći ključ izabranog kanala; pri svakoj periodičnoj rotaciji ključa (ili nakon prekida mreže) klijent pomoću tokena tiho preuzima novi ključ tog kanala bez pucanja streama.
  * **Tabele ključeva za snimke:** Tokom snimanja sistem paralelno pravi i ažurira **tabelu ključeva** koja beleži koji je ključ korišćen u kom periodu / za koji opseg paketa. Tabela ključeva čuva se u **posebnom fajlu u sistemskom delu memorije** (simuliranog sistema) i pristupa joj se **isključivo pozivom sistemske funkcije za dekriptovanje videa**.
  * Pogrešni kredencijali → *"Pogrešni podaci, pokušajte ponovo"*, login ekran ostaje.
  * Server odbije sačuvani token (istekao/nevažeći) → *"Neispravni login podaci"*; ponovna prijava preko *Log Out*.
  * Server nedostupan, lista kanala prazna ili prekid mreže tokom gledanja → **"No Signal"** na Live TV-u, dok su **offline pregled i reprodukcija postojećih snimaka mogući**.
* **Zapper, Lista, Info Banner, Zvuk, EPG (`US-02`–`US-07`, `UC-02`, `UC-03`, `HLR-04`–`HLR-15`):**
  * **Channel Up/Down (`US-02`):** `↑`/`↓` sa cikličnim prelazom (*wrap-around*); **debounce od 500 ms** nakon poslednjeg pritiska pre učitavanja novog streama i preuzimanja njegovog aktivnog ključa.
  * **Numeric Zapping (`US-03`):** Cifre `0–9`, OSD prikaz, **2 s** timeout ili odmah na `ENTER`; nepostojeći broj → *"Kanal ne postoji"*.
  * **Lista kanala (`US-04`):** Taster `L`; prikazuje najviše **7 kanala** istovremeno, fokus **uvek centriran** (3 iznad + fokus + 3 ispod), dvosmerni *wrap-around*; za `< 7` kanala bez skrolovanja i centriranja.
  * **Info Banner (`US-05`):** Taster `I` ili automatski **5 s** pri promeni kanala; sadrži broj/naziv kanala, naziv + satnicu + progress bar **trenutne** emisije, naziv + vreme početka **sledeće** emisije (ili status nedostupnosti EPG-a).
  * **Zvuk (`US-06`):** `+`/`-` korak **5%**, horizontalni OSD klizač (0–100%) vidljiv **2 s** u donjem delu ekrana; `M` je Mute/Unmute. Pritisak `+`/`-` tokom Mute moda **automatski deaktivira Mute** i nastavlja od prethodne vrednosti (ne od 0%).
  * **EPG (`US-07`):** Taster `G`, hronološki raspored emisija za izabrani kanal sa OTT MW; navigacija strelicama kroz emisije i **promena kanala unutar EPG prikaza** (`ENTER` prebacuje na kanal, `ESC` zatvara).
* **Zaštićeno snimanje, pauza i upravljanje snimcima (`US-08`–`US-13`, `US-15`–`US-18`, `UC-04`, `UC-06`, `UC-07`, `HLR-16`–`HLR-29`, `HLR-32`–`HLR-39`):**
  * **Trenutno pokretanje snimanja (`US-08`, `UC-04`, `HLR-16`–`HLR-17`):** Snima se **isključivo enkriptovan stream** i isključivo nad **Live TV kanalom** (nikad nad snimljenim sadržajem). Pritiskom na `R` (ili *Počni snimanje* u podešavanjima) Live TV se ne pauzira i snimanje **odmah započinje bez čekanja na `ENTER`**. Odmah na početku kreira se datoteka na podrazumevanoj internoj lokaciji (inicijalno `./recordings/` ili iz Settings-a) sa podrazumevanim nazivom **`YYYY:MM:DD_HH:MM_CHANNEL`** i poseban fajl tabele ključeva u sistemskom delu memorije, uz indikator `● REC`. U slučaju **nestanka struje / naglog prekida rada**, do tog trenutka snimljeni sadržaj i njegova tabela ključeva ostaju sačuvani na uređaju.
  * **Prostor na disku (`US-08`, `HLR-19`):** Minimalni prag je **500 MB** pre i tokom snimanja; ako prostor padne ispod 500 MB tokom snimanja, snimanje se automatski zaustavlja i dotadašnji snimak sa tabelom ključeva ostaje sačuvan.
  * **Promena kanala tokom snimanja (`US-08`, `UC-04` A3, `HLR-18`):** Snimanje se **ne prekida** — u isti snimak nastavlja se upis novog (promenjenog) kanala, a u tabelu ključeva se dodaje novi unos sa ključem promenjenog kanala za pripadajući opseg paketa.
  * **Pauza snimanja (`US-09`, `HLR-20`–`HLR-21`):** `SPACE` tokom snimanja pauzira upis (`⏸ PAUZA`), Live TV nastavlja normalno; segmenti tokom pauze se ne baferuju i gube se; ponovni `SPACE` nastavlja upis u istu datoteku i po potrebi dopunjava tabelu ključeva ako se ključ kanala promenio tokom pauze.
  * **Zaustavljanje i čuvanje (`US-10`, `UC-04`, `HLR-22`–`HLR-23`):** Ponovnim pritiskom na `R` snimanje se zaustavlja, tabela ključeva se zaključuje i otvara se **dijalog za čuvanje** u kome korisnik može da izmeni podrazumevani naziv (`YYYY:MM:DD_HH:MM_CHANNEL`) i internu lokaciju čuvanja. Na `ENTER` snimak se finalizuje i premešta/preimenuje (uz ažuriranje reference ka tabeli ključeva) sa potvrdom; na `ESC` dijalog se zatvara, a snimak ostaje sačuvan pod podrazumevanim nazivom i lokacijom.
  * **Lista snimaka i drop-down meni (`US-11`, `HLR-24`–`HLR-25`):** Otvara se tasterom `P` ili iz Settings menija; u metapodatke snimka upisuje se korisničko ime, a lista prikazuje **isključivo snimke trenutno prijavljenog korisnika** (naziv fajla, kanal, emisija ili `"Nepoznato"`, datum/vreme, trajanje, status `Enkriptovano`). Na `ENTER` otvara se **drop-down meni**: **Play**, **Copy**, **Cut**, **Delete**.
  * **Reprodukcija (online i offline) i demo scenariji za ključeve (O03):**
    * *Ispravan ključ (`US-12`, `UC-06`, `HLR-26`, `HLR-28`):* Izborom *Play* poziva se sistemska funkcija za dekriptovanje videa koja iz posebnog fajla tabele ključeva u sistemskoj memoriji čita odgovarajuće ključeve za svaki period/paket i dešifruje snimak — radi i **offline** (bez interneta).
    * *Periodična rotacija / pogrešan stari ključ — Live TV (`UC-01` A3, `HLR-03`):* Internet veza se prekine, ključ kanala na serveru se promeni, klijent to propusti. Po povratku veze klijent detektuje neuspeh dešifrovanja starim ključem, **tiho** šalje token serveru, preuzima novi ključ kanala i nastavlja reprodukciju — na odbrani se pokazuje da **stream ne puca**.
    * *Nedostajuća ili neispravna tabela ključeva (`US-13`, `UC-06` A2, `HLR-29`):* Zadržano za demo *missing/wrong key* nad snimkom — ako fajl tabele ključeva u sistemskoj memoriji nedostaje, oštećen je ili ključ u tabeli ne odgovara enkriptovanim paketima, sistemska funkcija odbija reprodukciju i prikazuje poruku o grešci.
  * **Premotavanje (`US-16`, `HLR-34`–`HLR-35`):** Tokom reprodukcije snimka `←` (-5 s) / `→` (+5 s) sa **debouncingom na 250 ms**; pri držanju tastera prikazuje se **po jedan kadar** na svakih 250 ms, uz pronalaženje odgovarajućeg ključa iz tabele ključeva preko sistemske funkcije za dekriptovanje.
  * **Copy (`US-17`), Cut (`US-18`), Delete (`US-15`):** Isključivo iz drop-down menija nad snimkom:
    * *Copy* je dozvoljen **isključivo unutar internog skladišta uređaja** (prebacivanje na USB fleš / eksterni medijum je zabranjeno iz sigurnosnih razloga) i kreira pripadajuću tabelu ključeva u sistemskoj memoriji za kopiju.
    * *Cut* seče zadato trajanje sa početka ili kraja uz validaciju, ažurira/reindeksira tabelu ključeva u sistemskoj memoriji i ažurira trajanje u metapodacima.
    * *Delete* uz potvrdu trajno briše sopstveni snimak, metapodatke i pripadajući fajl tabele ključeva iz sistemske memorije.
* **Podešavanja, Odjava i Zakazano snimanje (`US-14`, `US-19`, `US-20`, `UC-05`, `UC-08`, `HLR-30`–`HLR-31`, `HLR-40`–`HLR-45`):**
  * **Settings meni (`US-19`, `UC-08`):** Otvara se tasterom `S` i ima **4 glavne kategorije**:
    1. *Video:* osvetljenje, rezolucija prikaza prozora (*Resolution* — menja rezoluciju prozora aplikacije, **ne** kvalitet OTT streama), veličina fonta OSD-a, kontrast.
    2. *Audio:* audio profil (*Mono* / *Stereo*), nivo pojačanja (%), sound output (uvek fiksno **Speaker**).
    3. *Recordings:* *Počni snimanje*, *Zakaži snimanje*, *Zakazana snimanja*, *Prikaži listu snimljenih videa*, *Slobodna memorija* (u MB + preračunato u **raspoložive minute** za trenutnu rezoluciju i bitrate streama), *Zauzeta memorija* (ukupno + pregled po korisnicima), *Podrazumevana lokacija čuvanja* (isključivo interna lokacija).
    4. **Log Out:** zasebna 4. kategorija (jedini način odjave korisnika sa sistema).
  * **Odjava (`US-14`, `UC-08`, `HLR-30`–`HLR-31`):** Isključivo preko *Settings → Log Out*; briše **samo sačuvani token** sa diska (**tabele ključeva u sistemskoj memoriji ostaju sačuvane** za snimke), prekida reprodukciju (ili uz potvrdu bezbedno čuva aktivni snimak i njegovu tabelu ključeva pre odjave) i vraća na login ekran (`UC-01`).
  * **Zakazano snimanje (`US-20`, `UC-05`, `HLR-43`–`HLR-45`):** Isključivo ručni unos u *Settings → Recordings → Zakaži snimanje* (kanal, datum, početak, kraj, naziv fajla, interna lokacija). Validacija pri potvrdi (početak u prošlosti, kraj pre početka, slobodan prostor < 500 MB, interna putanja, preklapanje termina). **1 minut** pre početka: upozorenje sa dugmadima **Pređi** / **Otkaži** (`ESC` = Otkaži) i odbrojavanjem; bez izbora → automatski prelazak i snimanje uz tabelu ključeva. Sukob sa aktivnim ručnim snimanjem rešava se u istom upozorenju. Ako je korisnik odjavljen ili uređaj ugašen → snimanje se beleži kao propušteno uz obaveštenje pri sledećoj prijavi. Lista i otkazivanje termina su u *Settings → Recordings → Zakazana snimanja*.
  * **Globalni `ESC`:** Uvek radi kao **korak nazad (Back)** za tačno jedan nivo u hijerarhiji menija/dijaloga/drop-down menija/reprodukcije.

---

## 3. Izričito odbačene opcije (NE predlagati ponovo)

* **Jedan statički korisnički ključ isključivo u RAM-u (bez tabela ključeva):** Odbačeno — svaki kanal ima svoj ključ koji se periodično menja, a tokom snimanja se pravi tabela ključeva u posebnom fajlu u sistemskom delu memorije (pristupa joj se pozivom sistemske funkcije za dekriptovanje videa).
* **Blokiranje offline reprodukcije postojećih snimaka bez internet veze:** Odbačeno — offline reprodukcija već snimljenih videa je omogućena zahvaljujući lokalno sačuvanim tabelama ključeva u sistemskom delu memorije.
* **Brisanje tabela ključeva prilikom odjave (`Log Out`):** Odbačeno — `Log Out` uklanja samo token, dok tabele ključeva ostaju sačuvane (brišu se samo pri brisanju pripadajućeg snimka).
* **Kopiranje ili čuvanje snimaka na eksterni medijum (USB fleš):** Odbačeno iz sigurnosnih razloga — snimanje i `Copy` dozvoljeni su isključivo unutar internog skladišta uređaja.
* **Checkbox za neenkriptovano snimanje (`US-08`):** Odbačeno — sistem snima isključivo enkriptovani stream.
* **Dijalog za naziv i lokaciju PRE pokretanja snimanja (čekanje na `ENTER` nakon `R`):** Odbačeno — `R` odmah pokreće snimanje na podrazumevanu internu lokaciju sa podrazumevanim imenom `YYYY:MM:DD_HH:MM_CHANNEL` (radi otpornosti na nestanak struje), a dijalog za promenu naziva i lokacije otvara se tek pri zaustavljanju snimanja (`R`).
* **Dijalog upozorenja/prekida pri promeni kanala tokom snimanja:** Odbačeno — promena kanala tokom snimanja nastavlja snimanje novog (promenjenog) kanala u isti fajl uz upis ključa novog kanala u tabelu ključeva.
* **`Log Out` unutar kategorije `Recordings`:** Odbačeno — `Log Out` je zasebna **4. kategorija** u `Settings` meniju.
* **Tehnički detalji (poput starog `US-13` za tihu zamenu ključa, tajmera, tastera) u `user_story.md`:** Odbačeno — `user_story.md` sadrži isključivo korisničke priče (`US-01`–`US-20`), dok je tiha zamena ključa pokrivena u `use_case.md` (`UC-01` A3) i `HLR.md` (`HLR-03`).
* **Dijalog za ručni unos ključa pri prijavi ili pri reprodukciji snimka:** Odbačeno — jednokratni login kredencijalima, token na disku, automatsko preuzimanje ključeva za Live TV i sistemske tabele ključeva za snimke.
* **Aktiviranje snimanja nad već snimljenim fajlovima:** Odbačeno — snimanje je dozvoljeno isključivo nad Live TV kanalom.
* **Ručna promena kvaliteta OTT streama kroz `Settings → Video → Resolution`:** Odbačeno — `Resolution` menja isključivo rezoluciju prozora aplikacije.
* **Tastaturne prečice za `Log Out` (`X`), `Copy` (`C`), `Cut` (`T`) i `Delete` (`DELETE`):** Odbačeno — `Log Out` je samo u `Settings`, a `Copy`/`Cut`/`Delete` samo u drop-down meniju nad snimkom.
* **300 ms debounce za rapid zapping i 50 MB limit slobodnog prostora:** Odbačeno — usvojeno **500 ms** debounce i **500 MB** minimalni prag prostora.
* **Prikaz snimaka drugih korisnika u listi (`US-11`):** Odbačeno — potpuna izolacija snimaka po prijavljenom korisniku.
* **Komercijalni DRM (Widevine, PlayReady, FairPlay) i hardverski DVB tjuner/CAS:** Van opsega sistema.
* **Linearni razvoj ("sve odjednom" ili kodiranje pre dokumentacije):** Odbačeno u korist strogog V-modela.

---

## 4. Trenutna struktura fajlova, pravila nivoa zahteva i urađeni posao

### 4.1 Strogo razdvajanje nivoa zahteva (`HLR` vs. `FR` vs. `NFR` vs. `TR-SW`) — odluka od 30.11.2026.

Radi izbegavanja preklapanja između dokumenata specifikacije, uspostavljena je stroga hijerarhija i podela odgovornosti:

1. **`HLR.md` (Zahtevi visokog nivoa):** Piše se **iz perspektive krajnjeg korisnika** koji ne poznaje unutrašnji rad sistema — opisuje *šta* sistem treba da omogući na strateškom nivou (bez `Main flow`-a i bez tehničkih termina poput tokena, JSON-a, XOR-a, `fsync`-a, REST-a). Grupisano u 11 zahteva (`HLR-01`–`HLR-11`) koji pokrivaju svih 20 `US` i 8 `UC`.
2. **`FR.md` (Funkcionalni zahtevi):** Atomičnije opisuje **funkcionalno ponašanje** u slučajevima korišćenja (koraci, tasteri, tačne poruke, merljivi funkcionalni pragovi i rubni slučajevi), **bez ulaska u tehničke implementacione detalje** (bez pominjanja HTTP metoda/kodova, endpointa, biblioteka, formata datoteka, `statvfs`, `fsync`, `realpath`, XOR-a i arhitektonskih slojeva). Svaki `REQ-01`–`REQ-47` mapiran je direktno na `HLR-01`–`HLR-11`, `US-XX` i `UC-XX`.
3. **`NFR.md` (Nefunkcionalni zahtevi):** Izdvojeni su svi opšti nefunkcionalni zahtevi i merljiva ograničenja iz `FR.md` i `TR-SW.md` (`NFR-01`–`NFR-15`: performanse i neblokirajuća odzivnost, bezbednost/enkripcija/izolacija, pouzdanost na prekid napajanja, A/V lipsync $\le 150\text{ ms}$, offline dostupnost, prag diska $500\text{ MB}$, prenosivost, verifikabilnost), sa sledljivošću ka `HLR` i `FR`.
4. **`TR-SW.md` (Tehnički i softverski zahtevi):** Kombinuje arhitekturne postulate (okruženja, standarde, 4-slojnu arhitekturu, signal path, interfejse, dizajn šablone) i **28 atomskih tehničko-softverskih zahteva (`TR-SW-01`–`TR-SW-28`)** organizovanih po domenima (Autentifikacija, Streaming/DASH/XOR, PVR/tabele ključeva, Reprodukcija/seek, Skladište/zaštita, Web UI↔MW most/zakazivanje), pri čemu je svaki `TR-SW-XX` mapiran na odgovarajuće `REQ-XX` i `NFR-XX`.

### 4.2 Postojeći i završeni fajlovi

* **Radni direktorijum:** `/home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording`
* **Dokumenti u `specification/` i `AI_CONTEXT/`:**
  * `specification/user_story.md` *(Verzija 2.3 — Finalna)* — Profil korisnika i 20 čistih korisničkih priča (`US-01`–`US-20`) bez tehničkih detalja.
  * `specification/use_case.md` *(Verzija 1.2 — Finalna)* — Akteri, granice sistema i 8 slučajeva korišćenja (`UC-01`–`UC-08`).
  * `specification/HLR.md` *(Verzija 3.0 — Ažurirano 30.11.2026.)* — 11 zahteva visokog nivoa (`HLR-01`–`HLR-11`) iz ugla korisnika, u 3 kategorije, bez `Main flow`-a i tehničkih detalja, uz pokrivenost svih `US-01`–`US-20` i `UC-01`–`UC-08`.
  * `specification/FR.md` *(Verzija 2.1 — Ažurirano 30.11.2026.)* — 47 atomskih funkcionalnih zahteva (`REQ-01`–`REQ-47`) u tabelarnom formatu (`ID | Req Statement | Rationale | Priority | Parent`), očišćenih od tehničkih detalja (uključujući zamenu termina „tabela ključeva“ opštim izrazom „podaci o zaštiti snimka“ i uklanjanje tehničkog poravnanja kadra iz `REQ-38`), mapiranih na `HLR-01`–`HLR-11`, `US-XX` i `UC-XX`.
  * `specification/NFR.md` *(Verzija 1.1 — Ažurirano 30.11.2026.)* — 15 merljivih nefunkcionalnih zahteva (`NFR-01`–`NFR-15`) u 8 kategorija, uključujući numeričku gornju granicu odzivnosti UI-ja ($\le 100\text{ ms}$) u `NFR-01`, mapiranih na `HLR-XX` i `REQ-XX`.
  * `specification/TR-SW.md` *(Verzija 2.1 — Ažurirano 30.11.2026.)* — Arhitektonski postulati, slojevi, putanje signala, interfejsi, dizajn šabloni (Sekcije 2–7) + 28 imenovanih tehničkih softverskih zahteva po domenima (`ID | Naziv | Tehnički zahtev | Sledljivost`, `TR-SW-01`–`TR-SW-28`), uključujući `chmod 600` zaštitu lokalnog fajla tokena u `TR-SW-01`. Svi međudokumentski linkovi u specifikaciji koriste relativne putanje, a zaglavlja su ujednačena na `Grupa 7`.
  * `specification/traceability-matrix.md`, `specification/assumptions.md`, `open-questions.md` — trenutno prazni (ostavljeno za naredni korak po dogovoru sa timom).
  * `AI_CONTEXT/instrukcije_za_izradu_projekata.md` *(Referentni vodič)* — Zvanične smernice predmeta.
  * `AI_CONTEXT/all-lectures.pdf` *(Referentni materijal)* — Predavanja 1–7.
  * `AI_CONTEXT/AI_CONTEXT_G7.md` *(ovaj dokument, Verzija 2.2)* — Ažurirani handover kontekst.
* **Status:** **Faza 1** (`user_story.md`, `use_case.md`), **Faza 2** (`HLR.md` v3.0) i **Faza 3/4** (`FR.md` v2.0, `NFR.md` v1.0, `TR-SW.md` v2.0) su **završene i međusobno usklađene**. Sledeći korak su `traceability-matrix.md`, `assumptions.md`, `open-questions.md` (kada tim odluči), a zatim **Faza 5** (`architecture_design.md` sa UML dijagramima i `test_specification.md`).

---

## 5. Plan budućih koraka (V-Model / V-Shape) i otvorena pitanja

### 5.1 Obavezni tok rada po fazama (V-model sa sledljivošću)

Svaki artefakt na levoj strani mora imati direktnu referencu (`US-XX` / `UC-XX` ↔ `HLR-XX` ↔ `REQ-XX` ↔ `TR-SW-XX` / `NFR-XX` ↔ `Komponenta/UML` ↔ `TC-XX`) ka odgovarajućem testu na desnoj strani:

```text
FAZA 1: User Stories (US-01..20) & Use Cases (UC-01..08) [DONE] ===> FAZA 7b: Acceptance Testovi / Demo (03.12.2026)
   \                                                                         /
    FAZA 2: HLR (HLR-01..11, v3.0) [DONE] =========================> FAZA 7a: Sistemski testovi (HLR/NFR provera)
       \                                                                   /
        FAZA 3 & 4: FR (REQ-01..47) + NFR (01..15) + TR-SW (01..28) [DONE] => FAZA 6c: Funkcionalni testovi po REQ-XX
           \                                                             /
            FAZA 5: Arhitektura, UML & Plan provere ===============> FAZA 6b: Integracioni testovi (MW/AV/OSD)
               \                                                       /
                =====> FAZA 6a: Implementacija u iteracijama & Unit testovi
```

**Detaljan redosled narednih koraka:**
1. **Popunjavanje pratećih fajlova specifikacije (po zahtevu tima):** `specification/traceability-matrix.md` (`US/UC → HLR → FR → NFR/TR-SW → TC`), `specification/assumptions.md` i `open-questions.md`.
2. **Specifikacija dizajna i plan provere (`architecture_design.md`, `test_specification.md`):**
   * Blok dijagram softverskog steka (označiti: *implementirano* / *biblioteka* / *simulirano*).
   * Dataflow / Signal Path dijagrami (Live dešifrovana reprodukcija sa rotacijom ključa, paralelno enkriptovano snimanje sa upisom u sistemsku tabelu ključeva i promenom kanala, offline/online reprodukcija snimka kroz sistemsku funkciju za dekriptovanje, `Cut`).
   * Dijagram stanja / tabela prelaza aplikacije.
   * UML sekvencijalni dijagrami (Prijava/token/ključ po kanalu, Zapping sa debounce-om, Ručno i zakazano snimanje, Playback iz liste kroz sistemsku funkciju za dekriptovanje, periodična/tiha zamena ključa pri povratku mreže).
   * Plan provere (`TC-01`–`TC-48` → `REQ-XX` / `NFR-XX` → preduslovi i ulaz → koraci → očekivani rezultat → stvarni rezultat i dokaz) sa nezavisnom `ffprobe` verifikacijom i evidencijom statusa.
3. **Implementacija u malim, proverljivim iteracijama (odozdo nagore + testiranje):**
   * Prvo rizične pretpostavke (prevod, pokretanje okruženja, poziv lokalnog interfejsa, reprodukcija, periodična rotacija ključa i sistemska tabela ključeva) → moduli + unit testovi → integracija → acceptance testovi i proba 5-minutne prezentacije (5 slajdova) + 5-minutnog HDMI demoa.

### 5.2 Status otvorenih pitanja (ažurirano 30.11.2026.)

* **OQ-01 (Stack u okviru Linux + Web):** ✅ *Definisano u `TR-SW.md` v2.0:* **C/C++17** lokalni middleware (`libcurl`, HTTP/JSON REST + WebSocket most, `nlohmann/json`), **HTML5/CSS3/JS + `dash.js` (MSE + `<video>`)** za Web UI/OSD u Chromium/Chrome kiosk režimu na **Ubuntu 24.04.5 LTS**.
* **OQ-02 (Enkripcioni algoritam, tabela ključeva i sistemska funkcija za dekriptovanje):** ✅ *Definisano u `TR-SW.md` v2.0:* **XOR-128** (16-bajtni ključ) nad payload-om `.m4s` (fMP4/CMAF) segmenata; tabela ključeva u `./sys_mem/keys/<recording_id>.keys.json` (`recording_id`, `owner`, `algorithm`, `entries[]` sa `segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`); sistemska funkcija u `I_SystemCryptoPAL` vraća `ERR_KEY_MISSING` / `ERR_KEY_INVALID` uz validaciju ISO BMFF potpisa.
* **OQ-03 (Serverska infrastruktura):** *Otvoreno za implementaciju:* Potvrditi da li lokalni testni MPEG-DASH + OTT MW serveri već postoje ili tim pravi sopstveni testni servis (npr. Python/Node + `FFmpeg` DASH segmenter sa rotacijom `X-Key-Id`).
* **OQ-04 (`US-20` tekstovi poruka):** *Otvoreno za implementaciju:* Utvrditi tačan tekst poruke o preklapanju termina i obaveštenja o propuštenom zakazanom snimanju.
* **OQ-05 (Promena kanala tokom snimanja i heterogeni tokovi):** ✅ *Rešeno u `TR-SW.md` v2.0 (Sekcija 3.1 i `TR-SW-13`):* Svi lokalni testni kanali pripremaju se preko `FFmpeg`-a sa ujednačenim A/V parametrima (H.264/AVC zatvoreni GOP, AAC-LC 48 kHz, ista rezolucija i framerate) kako bi promena kanala u isti snimak ostala konzistentna bez prekida dekodera.
* **OQ-06 (Dvotačka `:` u nazivu `YYYY:MM:DD_HH:MM_CHANNEL`):** ✅ *Rešeno:* Validna na Linux `ext4` fajl sistemu (uz ispravno escapovanje putanja/URL-ova).
* **OQ-07 (Zavisnost prioriteta `HLR-30` vs. `HLR-40` iz starog HLR-a):** ✅ *Rešeno u `HLR.md` v3.0 i `FR.md` v2.0:* Odjava kroz podešavanja spada pod obavezni `HLR-01` i `REQ-35` (minimalni okvir `Settings` sa `Log Out`), dok su puna podešavanja (`Video`, `Audio`, `Recordings` statistika i zakazivanje) pod `HLR-06` i `REQ-39`–`REQ-47` (*Proširenje*).
* **OQ-08 (Usaglašavanje oznake grupe u zaglavlju):** ✅ *Rešeno:* Svi dokumenti u `specification/` ujednačeni su na oznaku `Grupa 7` (`G7 (Grupa 7)`).
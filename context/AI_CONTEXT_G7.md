# AI_CONTEXT.md — Handoff Dokument za Projekat O03 (Broadband OTT TV prijemnik)

---

## 1. Pregled projekta, cilj i okruženje

* **Projekat:** Šifra `O03` — *Broadband OTT TV prijemnik: zaštićeno snimanje* (grupni projekat, 3 studenta).
* **Tim (Grupa VIII / u fajlovima označena kao G7):**
  * Obradović Duško (`RA 40/2023`)
  * Stevanović Siniša (`RA 58/2023`)
  * Babić Nikola (`RA 94/2023`)
* **Rok i format odbrane:** **03.12.2026.** — 5 minuta prezentacija (**5 slajdova**: uvod, 3 sadržajna slajda, zaključak) + 5 minuta demonstracija uživo (HDMI + projektor) + individualno pitanje za svakog člana.
* **Obavezni isporučivi rezultati:**
  1. Detaljna tehnička specifikacija (funkcionalni i nefunkcionalni zahtevi, komponente i interfejsi, tokovi podataka, ponašanje aplikacije, obrada grešaka, plan verifikacije).
  2. Funkcionalna implementacija (izvorni kod + uputstvo za pokretanje + demonstracija).
* **Zadatak iz postavke:**
  * *Specifični deo (O03):* Reprodukovati i ručno snimati stream sa jednostavnom custom enkripcijom; dijalogom unositi ključ i demonstrirati ispravan, pogrešan i nedostajući ključ (vidi usvojeni login tok u Sekciji 2).
  * *Zajednički zahtevi (obavezni za sve projekte):* Live TV zapper (sledeći/prethodni servis, direktan unos broja, lista servisa), info dijalog (info banner) pri promeni servisa, regulacija i utišavanje zvuka, EPG/TV vodič, upravljanje tastaturom kao daljinskim upravljačem (strelice, `ENTER`, brojevi, slova za dijaloge).
  * *Tip prenosa (Broadband OTT):* Lokalni HLS server i javno dostupni HLS/MPEG-DASH streamovi; servisne informacije i EPG dobavljaju se od OTT Middleware (MW) REST servera.
* **Ciljno okruženje i tehnologije:**
  * **OS / Platforma:** PC / **Linux** (povezan na TV/ekran preko HDMI i zvučnika); od ponuđenih platformi (*1. Linux Monolit; 2. Linux + Web; 3. Android TV sa TIF*) projekat cilja **Linux** varijantu (tačan izbor Monolit vs. Web još nije zaključan).
  * **Jezik, UI framework, A/V SDK i alati:** *Još nisu finalno izabrani* (kandidati u razmatranju prema predavanjima: C/C++/Python/JS, GTK/Qt/HTML+CSS+JS, FFmpeg/GStreamer/libvlc/mpv). Nijedan novi LLM ne sme samoinicijativno pretpostaviti stack dok se tim ne izjasni.

---

## 2. Usvojene arhitektonske, funkcionalne i dizajnerske odluke

### 2.1 Metodološka pravila i ključni principi iz predavanja (`all-lectures.pdf`, Predavanja 1–7)
* **Obavezan V-model (V-shape) rada:** Zabranjen je linearni pristup (direktno pisanje koda ili gomilanje nepovezanih zahteva). Svaki nivo specifikacije na levoj strani V-modela mora imati direktan verifikacioni par na desnoj strani (vidi Sekciju 5).
* **Pravila pisanja zahteva:**
  * Zabranjene su nejasne/nemerljive formulacije (npr. *"sistem treba da bude brz i pouzdan"*). Svaki zahtev mora imati konkretnu operaciju, očekivani ishod i merljiv kriterijum.
  * Svaki važan zahtev ima jedinstvenu oznaku (`REQ-XX`), razdvojenu na **obavezne funkcionalnosti** i **moguća proširenja**, uz definisan način provere (verifikacije).
  * Obavezno obraditi rubne slučajeve: nedostajuća datoteka, neispravni podaci, promena izbora korisnika pre završetka prethodne operacije.
* **Pravila za LLM asistenciju:** LLM pomaže u otkrivanju nejasnoća i strukturiranju, ali **NE SME samostalno izmišljati nedostajuće zahteve** i predstavljati ih kao deo zadatka.
* **Konceptualni okvir i OTT pipeline (Predavanja 1, 2 i 4):**
  * Tri tehničke faze: *Production (Head-end: Versioning, A/V Coding, Metadata prep, Encryption, Chunking, Publishing) → Distribution (Broadband non-managed / OTT: IP → TCP ili UDP/QUIC → HTTP(S) → HLS `.m3u8` / MPEG-DASH `.mpd` + chunk fajlovi; one-to-one pull model) → Consumption (Reception → Processing → Presentation)*.
  * **OTT potrošački lanac (bez broadcast RF front-enda):** Nema RF tjunera, demodulatora, FEC-a ni hardverskog DVB CAS-a. CPU izvršava `Stream RX` (HTTP preko TCP/IP steka), `Decryption / Access Control`, `SW Demux`, `C&C` (orkestraciju), `Metadata parsing` i `UI/HMI`. Posvećeni `Audio/Video Decoders` proizvode PCM audio i nekompresovane video frejmove (npr. YUV 4:2:0), `GPU` vrši **Composition / Layering / Blending** (video sloj + OSD grafički sloj) i šalje sliku na `HDMI TX` (ekran), dok zvuk ide ka zvučnicima. `Shared Memory` čini `RAM` (baferi, ključ, access token) i `Flash / Disk` (snimci, podešavanja).
  * **Razdvajanje Data i Metadata:** *Data* = enkriptovani/dekriptovani A/V segmenti (`H.264/AVC`, `H.265/HEVC`, `VP9`, `AV1`; audio `AAC`/`HE-AAC`/`AC-3`; kontejneri `fMP4/CMAF`, `WebM`, `MPEG-TS` chunkovi). *Metadata* = zasebna isporuka preko HTTP REST API-ja (`JSON/XML` — `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET SERVICE INFO`, EPG), playlist/manifest fajlovi (`.m3u8`, `.mpd` sa `Periods / Adaptation Sets / Representations`) i zaglavlja lokalnih snimaka.
* **Video kodiranje, sinhronizacija i implikacije na O03 (Predavanje 3):**
  * Video kompresija koristi prostorno i vremensko kodiranje u okviru **GOP** (*Group of Pictures*): počinje celim **I-frejmom**, praćenim prediktovanim **P/B-frejmovima** (makroblokovi, vektori pokreta, reziduali). Zbog toga operacije `Cut` (`US-19`) i frame-by-frame premotavanje (`US-17`) moraju uvažiti granice GOP-a / I-frejmova i OTT segmenata.
  * Sinhronizacija se oslanja na **DTS** (*Decoding Time Stamp*) i **PTS** (*Presentation Time Stamp*) u odnosu na zajednički referentni takt; prihvatljiva A/V **lipsync tolerancija je ~150 ms**.
* **Slojevita arhitektura Host SW-a i odgovornosti slojeva (Predavanja 5, 6 i 7):**
  * **Drivers / HAL** (*„Šta hardver može?”*): Linux kernel drajveri (`open`, `close`, `ioctl`, `read`, `write`), baferi (*producer-consumer*), VDEC/ADEC/GPU/HMI/I/O.
  * **Platform / PAL / OS** (*„Šta programer želi?”*): OS *in the small* (procesi, niti, memorija, fajl sistem), Common Libs (TCP/IP, SSL, OpenGL/DirectFB), **A/V SDKs** (na Linux-u npr. `FFmpeg` / `GStreamer` kao objektni *filter graph* pipeline-i) i kripto biblioteka. Za izolaciju zavisnosti i prenosivost koriste se **wrapper / glue slojevi**.
  * **Middleware / AL** (*„Šta aplikacija / korisnik želi?”*): OTT Client, Media Player, UI Framework, i funkcionalni blokovi po modelu iz Predavanja 7: **Service Control** (servisna lista, zapping), **Player + Route manager** (orkestracija aktivnog signal path-a), **EPG Control / Event Information Manager**, **Reminder** (zakazana snimanja i tajmeri 30s/5s za `US-21`), **PVR Control** (snimanje, pauza, lista, play, copy, cut, delete) i **Setup** (perzistencija podešavanja i poslednjeg gledanog kanala).
  * **Application (Live TV App / OSD):** Isključivo korisnička interakcija i prezentacija (MVP šablon) — prima tastere, poziva MW API-je, reaguje na **asinhrone callbackove/događaje** (zapping i mrežne operacije su neblokirajuće!) i osvežava OSD. Ne sme sadržati nisku logiku dekodiranja i mrežnih protokola.
  * *(Napomena: Predavanja 6–7 koriste Android TIF / Comedia / Broadcom Nexus za laboratorijske primere; O03 cilja **PC/Linux**, pa se primenjuju navedeni arhitekturni principi, podela slojeva i MW blokova prilagođeni Linux OTT steku.)*
* **Dve obavezne perspektive i anotacija dijagrama (Predavanja 2–7):**
  * Za svaki ključni scenario izrađuju se: (1) **Dataflow / Signal Path** (numerisane strelice sa anotacijama konkretnih protokola, formata i tipova podataka) i (2) **Command & Control — UML Sequence Diagram** (životni ciklus objekata, API pozivi kroz slojeve i asinhroni callbackovi/eventi, ne pojednostavljene strelice).

### 2.2 Konkretne odluke ponašanja sistema (definisane u `user_story_G7.md`, v1.5)
* **Autentifikacija, unos ključa, access token u RAM-u i dešifrovanje (`US-01`, `US-12`–`US-15`):**
  * Sa servera dolazi **već enkriptovan** Broadband OTT stream.
  * Pri pokretanju uređaja (ili nakon odjave) otvara se **ekran za prijavu** na kojem korisnik obavezno unosi **pristupne podatke (kredencijale) i ključ** (+ `ENTER`). Nijedno obavezno polje ne sme ostati prazno.
  * Ako su podaci i ključ ispravni, server dodeljuje **access token**, a ključ za dešifrovanje se **čuva isključivo u RAM-u** sve dok je korisnik prijavljen; sistem u hodu dešifruje live stream i pušta poslednji gledani (ili prvi) kanal uz 5s info banner.
  * *Pogrešan ključ (`US-13`):* Unos pogrešnih kredencijala ili pogrešnog ključa odbija prijavu porukom *"Niste uneli ispravne podatke za prijavu, pokušajte ponovo"*; ključ i access token se ne čuvaju u RAM-u, ekran za prijavu ostaje aktivan, a pristup programu i snimcima je blokiran.
  * *Nedostajući ključ (`US-14`):* Pokušaj prijave sa praznim poljem za ključ (ili bilo kojim praznim obaveznim poljem) odbija se porukom *"Ključ nedostaje! Unesite sve podatke za prijavu."*; dok je korisnik odjavljen (nema ni ključa ni access token-a u RAM-u), nema pristup ni Live TV programu ni listi/reprodukciji snimaka.
  * Ako je server nedostupan, nema odgovora na prijavu, lista kanala je prazna ili dođe do **prekida mreže tokom gledanja** → na ekranu se prikazuje poruka **"No Signal"**.
* **Zapper, Lista, Info Banner, Zvuk, EPG (`US-02`–`US-07`):**
  * **Channel Up/Down (`US-02`):** `↑`/`↓` sa cikličnim prelazom (*wrap-around*); **debounce od 500 ms** nakon poslednjeg pritiska pre pokretanja učitavanja novog streama.
  * **Numeric Zapping (`US-03`):** Cifre `0-9`, OSD prikaz, **2 s** timeout ili odmah na `ENTER`; nepostojeći broj → *"Kanal ne postoji"*.
  * **Lista kanala (`US-04`):** Taster `L`; prikazuje najviše **7 kanala** istovremeno, fokus je **uvek centriran** (3 iznad + fokus + 3 ispod), *wrap-around* na vrhu i dnu liste; za `< 7` kanala bez skrolovanja i centriranja.
  * **Info Banner (`US-05`):** Taster `I` ili automatski **5 s** pri promeni kanala; sadrži broj/naziv kanala, naziv + satnicu + progress bar **trenutne** emisije, naziv + vreme početka **sledeće** emisije.
  * **Zvuk (`US-06`):** `+`/`-` korak **5%**, horizontalni OSD klizač (0–100%) vidljiv **2 s** u donjem delu ekrana; `M` je Mute/Unmute. Pritisak `+`/`-` tokom Mute moda **automatski deaktivira Mute** i nastavlja regulaciju od prethodne vrednosti (ne od 0%).
  * **EPG (`US-07`):** Taster `G`, hronološki raspored emisija za izabrani kanal sa OTT MW; strelicama se navigira kroz emisije i **može se menjati kanal unutar EPG prikaza** (`ENTER` za prelazak na izabrani kanal, `ESC` za zatvaranje).
* **Zaštićeno snimanje, pauza i upravljanje snimcima (`US-08`–`US-19`):**
  * **Snimanje (`US-08`–`US-10`):** Snima se **isključivo enkriptovan stream** i snimanje se može aktivirati **isključivo nad live TV kanalom** (ne nad snimljenim sadržajima). Taster `R` ne pauzira live TV, već otvara dijalog sa poljem za naziv fajla (`Kanal_YYYYMMDD_HHMMSS`) i lokacijom čuvanja (podrazumevano iz Settings-a, inicijalno `./recordings/`).
  * **Promena kanala i prekid mreže tokom snimanja (`US-08`):** Ako korisnik promeni kanal (Zapperom ili iz liste kanala), snimanje se **ne prekida**, već se u isti snimak nastavlja snimanje **novog kanala na koji je korisnik prebacio**. Ako dođe do prekida mreže tokom snimanja, prikazuje se **"No Signal"** i to stanje se **hvata u samom snimku**.
  * **Prostor na disku (`US-08`):** Minimalni prag je **500 MB** (provera pre starta i tokom snimanja; ako padne ispod 500 MB u toku snimanja, snimanje se automatski zaustavlja i dotadašnji snimak se čuva).
  * **Pauza snimanja (`US-09`):** `SPACE` tokom snimanja pauzira upis (`⏸ PAUZA`), live TV nastavlja normalno; segmenti tokom pauze se ne baferuju i gube se; ponovni `SPACE` nastavlja snimanje u isti fajl; `R` završava snimanje (`US-10`).
  * **Lista snimaka i drop-down meni (`US-11`):** Otvara se tasterom `P` ili iz Settings menija; prikazuje **isključivo snimke trenutno prijavljenog korisnika** (metapodaci: naziv fajla, kanal, naziv emisije iz EPG-a ili `"Nepoznato"`, datum/vreme, trajanje, status `Enkriptovano`). Pritiskom na `ENTER` nad snimkom na kraju reda iskače **drop-down meni**: **Play**, **Copy**, **Cut**, **Delete**.
  * **Reprodukcija snimka (`US-12`):** Izborom **Play** sistem automatski primenjuje ključ iz RAM-a (bez ponovnog unosa) i pokreće dešifrovanu reprodukciju sa kontrolama `SPACE`, `←`/`→` i `ESC`.
  * **Premotavanje (`US-17`):** Tokom reprodukcije snimka `←` (-5s) / `→` (+5s) sa **debouncingom na 250 ms**; pri držanju strelice prikazuje se **po jedan frejm** na svakih 250 ms; skok unapred pri kraju snimka pozicionira se na **kraj snimka** (skok unazad pri početku na `00:00:00`).
  * **Copy (`US-18`), Cut (`US-19`), Delete (`US-16`):** Izvršavaju se isključivo iz drop-down menija nad snimkom; *Copy* otvara pop-up sa trenutnom lokacijom i unosom nove (npr. fleš); *Cut* seče zadato trajanje sa početka ili kraja snimka; *Delete* briše uz potvrdu (samo sopstvene snimke).
* **Podešavanja, Odjava i Zakazano snimanje (`US-15`, `US-20`, `US-21`) + Navigacija:**
  * **Settings meni (`US-20`):** Otvara se tasterom `S` sa 3 kategorije:
    1. *Video:* osvetljenje, rezolucija prikaza prozora (*Resolution* — menja rezoluciju prikaza prozora aplikacije, **ne** kvalitet OTT streama koji zavisi od mrežnog QoS-a / adaptivnog striminga na serveru), veličina fonta OSD-a, kontrast.
    2. *Audio:* audio profil (*Mono* / *Stereo*), nivo pojačanja (%), sound output (uvek fiksno **Speaker**).
    3. *Recordings:* *Počni snimanje*, *Zakaži snimanje*, *Prikaži listu snimljenih videa*, *Slobodna memorija* (u MB + preračunato u **raspoložive minute** za trenutnu rezoluciju i **bitrate**), *Zauzeta memorija* (ukupno + pregled po korisnicima), *Podrazumevana lokacija/datoteka čuvanja*, i **Log Out**.
  * **Odjava (`US-15`):** Isključivo preko *Settings → Recordings → Log Out*; briše **ključ i access token** iz RAM-a, oduzima pristup programu i snimcima, gasi reprodukciju (ili uz potvrdu čuva aktivni snimak) i vraća na login ekran (`US-01`).
  * **Zakazano snimanje (`US-21`):** 30s pre zakazanog početka:
    * Ako je izabran kanal/emisija, a gleda se drugi kanal → pop-up *"Snimanje kreće za 30s na kanalu `<kanal>`, emisija `<emisija>`"* sa opcijama **OK** i **Cancel**. Na **OK** (ili automatski ako korisnik ne odgovori) sistem prebacuje na zakazani kanal **5s pre snimanja** i po isteku 30s automatski započinje snimanje (i zaustavlja ga u zadatom vremenu kraja); na **Cancel** otkazuje snimanje.
    * Ako je korisnik već na zakazanom kanalu ili nije izabrao kanal/emisiju → samo pop-up *"Kreće snimanje za 30s"* i po isteku 30s automatski kreće snimanje.
    * Ako je korisnik odjavljen → nema ključ ni access token, pa se zakazano snimanje ne pokreće.
  * **Globalni `ESC`:** Uvek radi kao **korak nazad (Back)** za tačno jedan nivo u hijerarhiji menija/dijaloga/drop-down menija/reprodukcije.

---

## 3. Izričito odbačene opcije (NE predlagati ponovo)

* **Checkbox za neenkriptovano snimanje u `US-08`:** Odbačeno — stream je već enkriptovan na serveru i sistem sme da snima isključivo u enkriptovanom formatu.
* **Dijalog za ručni unos ključa pri reprodukciji snimka (`US-11`–`US-12`):** Odbačeno — ključ se unosi jednom na ekranu za prijavu (`US-01`), čuva u RAM-u, a snimci iz liste se puštaju direktno opcijom *Play*.
* **Ostavljanje praznog polja za prijavu / ključ i simulacija korumpiranog ključa u RAM-u (`US-01`, `US-13`, `US-14`):** Odbačeno — za pristup sistemu obavezan je unos ispravnih podataka i ključa na login ekranu; pogrešan ključ (`US-13`) i prazan/nedostajući ključ (`US-14`) blokiraju prijavu i pristup programu i snimcima.
* **Prekidanje snimanja uz dijalog upozorenja pri promeni kanala (`US-08`):** Odbačeno — pri promeni kanala tokom snimanja snimanje se nastavlja na novom kanalu na koji je korisnik prebacio.
* **Aktiviranje snimanja nad snimljenim video fajlovima (`US-08`):** Odbačeno — snimanje je dozvoljeno isključivo nad live TV kanalom.
* **Ručna promena kvaliteta OTT streama kroz `Settings → Video → Resolution` (`US-20`):** Odbačeno — `Resolution` menja isključivo rezoluciju prozora aplikacije; kvalitet OTT streama određuje adaptivni striming / QoS mreže.
* **Tastaturne prečice za `Log Out` (`X`), `Copy` (`C`), `Cut` (`T`) i `Delete` (`DELETE`):** Odbačeno — `Log Out` postoji samo u Settings meniju, a `Copy`, `Cut` i `Delete` postoje samo u drop-down meniju nad snimkom.
* **300 ms debounce za rapid zapping:** Odbačeno kao prekratko za realno HTTP iniciranje HLS segmenta; zamenjeno sa **500 ms**.
* **50 MB minimalni limit slobodnog prostora za snimanje:** Odbačeno kao premalo za video; zamenjeno sa **500 MB** uz obavezno automatsko zaustavljanje tokom snimanja ako padne ispod 500 MB.
* **Prikaz snimaka drugih korisnika u listi (`US-11`):** Odbačeno — svaki prijavljeni korisnik vidi i može brisati isključivo svoje snimke.
* **Komercijalni DRM (Widevine, PlayReady, FairPlay) i hardverski DVB tjuner/CAS:** Van opsega sistema (Broadband OTT sa custom enkripcijom).
* **Niski implementacioni detalji i sekcije "Pretpostavke" / "Matrica pokrivenosti" u User Story fajlu:** Svesno izbačeni iz `user_story_G7.md` kako bi korisničke priče ostale čitljive na nivou korisničkih ciljeva (ti detalji idu u HLR/LLR/Specifikaciju).
* **Linearni razvoj ("sve odjednom" ili kodiranje pre dokumentacije):** Odbačeno u korist strogog V-modela.

---

## 4. Trenutna struktura fajlova i urađeni posao

* **Radni direktorijum:** Root Git repozitorijuma (pitaj kada ovo pročitaš i mi ćemo ti reći koji je, a kada ti kažemo ti izmeni ovo).
* **Postojeći fajlovi:**
  * `user_story_G7.md` *(Verzija 1.5 — Finalna)* — Sadrži kontekst, profil korisnika, ulaze/izlaze (do OSD sloja), 21 detaljnu korisničku priču (`US-01`–`US-21` sa *Given-When-Then* kriterijumima i graničnim uslovima) i tabelu mapiranja tastature.
  * `AI_CONTEXT.md` *(ovaj dokument)* — Handoff kontekst, rezime pravila iz `all-lectures.pdf` i V-model plan rada.
  * `all-lectures.pdf` *(referentni materijal)* — Predavanja 1–7 (DTV/OTT pipeline, standardi, Host SW stek, HAL/PAL, Middleware/AL).
* **Status:** Faza 1 (User Stories, `US-01`–`US-21`) je **finalizovana** i spremna za prelazak na Fazu 2 (HLR) i Fazu 3 (LLR). HLR, LLR, arhitektura, UML dijagrami, specifikacija i kod još nisu započeti.

---

## 5. Plan budućih koraka (V-Model / V-Shape) i otvorena pitanja

### 5.1 Obavezni tok rada po fazama (V-model sa sledljivošću)
Svaki artefakt na levoj strani mora imati direktnu referencu (`US-XX` ↔ `HLR-XX` ↔ `REQ-XX` ↔ `Komponenta/UML` ↔ `TC-XX`) ka odgovarajućem testu na desnoj strani:

```text
FAZA 1: User Stories (US-01..21) ========================> FAZA 7b: Acceptance Testovi / Demo (03.12.2026)
   \                                                                 /
    FAZA 2: HLR (High-Level Req.) =========================> FAZA 7a: Sistemski testovi (HLR/NFR provera)
       \                                                           /
        FAZA 3 & 4: LLR (REQ-XX) + SW/Tech Req. ==========> FAZA 6c: Funkcionalni testovi po REQ-XX
           \                                                     /
            FAZA 5: Arhitektura & UML dijagrami ==========> FAZA 6b: Integracioni testovi (MW/AV/OSD)
               \                                               /
                =====> FAZA 6a: Implementacija modula & Unit testovi
```

**Detaljan redosled narednih koraka:**
1. **Zatvaranje otvorenih pitanja iz 5.2** (bar `OQ-01`, `OQ-03`, `OQ-04`, `OQ-06` pre dubljih tehničkih detalja u LLR/Arhitekturi).
2. **Definisanje HLR (*High-Level Requirements*):** Grupisani tačno prema zahtevu profesora u 3 kategorije:
   * (1) Zahtevi koji proizilaze iz korisničkih ciljeva (`US-01`–`US-21`);
   * (2) Zahtevi koji proizilaze iz razgraničenja sistema (ulazi, izlazi, granice prema OTT MW, HLS serveru, disku);
   * (3) Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja (okruženje za razvoj i izvršavanje na Linuxu).
3. **Definisanje LLR (*Low-Level / Functional Requirements*):**
   * Atomski funkcionalni zahtevi sa oznakama `REQ-01`, `REQ-02`, ... (konkretna operacija, očekivani ishod, merljivi kriterijumi u ms/MB/% i ponašanje u greškama).
   * Razdvojiti na **Obavezne** i **Proširenja** (npr. *Schedule recording*, *Cut*, napredna podešavanja ako vreme bude ograničeno).
   * Za svaki `REQ-XX` odmah definisati metodu verifikacije (`TC-XX`) i prolazak kroz slojeve arhitekture.
4. **Definisanje Software & Technical Requirements (NFR + Tehnički postulati):**
   * Opis tehničkih karakteristika, standarda/formata (HLS `.m3u8`/`.ts`, MPEG-DASH `.mpd`/fMP4, H.264/AAC, HTTP REST/JSON, custom enkripcioni format `.enc`), ograničenja sistema (500 MB prag, 500 ms zapper debounce, 250 ms seek debounce, 30 s / 5 s tajmeri zakazanog snimanja, A/V lipsync tolerancija ~150 ms iz Predavanja 3) i zavisnosti okruženja.
   * Definisanje dizajn šablona (npr. MVP za aplikacioni sloj, Observer/Callback za asinhroni OTT MW & player događaje, Producer-Consumer za segment downloader/dekripter/recorder, Wrapper/Glue za PAL/AV SDK).
5. **Kreiranje arhitekture i UML dijagrama (po `all-lectures.pdf`):**
   * **Blok dijagram softverskog steka** (HAL/Drivers → PAL/OS/Libs/A/V SDK → OTT MW/Client [Service Control, Player/Route, EPG, Reminder, PVR, Setup] → App/OSD).
   * **Dataflow dijagrami (Signal Path)** anotirani protokolima i formatima za ključne tokove (Live dešifrovana reprodukcija, paralelno enkriptovano snimanje + promena kanala + No Signal, reprodukcija snimka, `Cut`).
   * **State mašina** aplikacije/prijemnika (Init/Login → LiveTV → Recording/PausedRec → ScheduledAlert → Menu/List/EPG/DropDown → Playback/Scrubbing → Error/NoSignal).
   * **UML sekvencijalni dijagrami (Command & Control)** sa konkretnim API pozivima i asinhronim callbackovima (Prijava sa ključem i dobijanje access token-a, Zapping, Snimanje + zakazano snimanje, Playback iz liste).
   * **Plan verifikacije** (matrica sledljivosti `US-XX` → `HLR-XX` → `REQ-XX` → `TC-XX` za unit, integraciono, sistemsko i acceptance testiranje).
6. **Objedinjavanje dokumentacije u finalnu Tehničku Specifikaciju** (uključujući i 5 slajdova za 5-minutnu prezentaciju).
7. **Implementacija po V-modelu (odozdo nagore uz testiranje):** Razvoj i unit testiranje modula (kripto/RAM key & token manager, REST/EPG klijent, HLS/segment downloader, PVR recorder/scheduler/cutter, A/V player wrapper, OSD/MVP UI) → integracija → sistemska verifikacija svih `REQ-XX` → proba 5-minutne demo prezentacije preko HDMI.

### 5.2 Otvorena pitanja (za tim pre/tokom faze HLR i LLR)
* **OQ-01 (Izbor Linux varijante i stacka):** Da li radimo **1. Linux Monolit** (npr. C++/Python + Qt/GTK/SDL + libvlc/FFmpeg/mpv) ili **2. Linux + Web** (browser UI + native backend)?
* **OQ-02 (Provera demo toka za unos ključa na odbrani):** Postavka zadatka traži *"Dijalogom unositi ključ i demonstrirati ispravan, pogrešan i nedostajući ključ"*. U v1.5 `user_story_G7.md` sve tri situacije su pokrivene kroz ekran za prijavu + RAM ključ/token (`US-12`, `US-13`, `US-14`); tim treba samo da potvrdi da ovaj tok u potpunosti zadovoljava očekivanja za 5-minutni demo.
* **OQ-03 (Enkripcioni algoritam, `.enc` format za `Cut`, promenu kanala i "No Signal" tokom snimanja):** Koja tačno custom simetrična enkripcija se koristi (npr. XOR, AES-128-CTR, AES-128-GCM) i kako je organizovan `.enc` fajl (po segmentima sa zaglavljem/indeksom i metapodacima prekida) da bi `Cut` (`US-19`), frame-by-frame seek na 250 ms (`US-17`), nastavak snimanja na drugom kanalu i hvatanje *"No Signal"* intervala (`US-08`) radili bez oštećenja toka?
* **OQ-04 (Serverska infrastruktura):** Da li lokalni HLS server (sa već enkriptovanim segmentima) i OTT MW REST server već postoje u laboratorijskoj infrastrukturi ili tim mora da implementira i testne servere (npr. Python/Node + FFmpeg HLS segmenter)?
* **OQ-06 (Oznaka grupe):** U postavci zadatka stoji **Grupa VIII**, a u `user_story_G7.md` stoji **G7 (Grupa VIII)** — potvrditi tačnu oznaku pre pisanja zvanične specifikacije.
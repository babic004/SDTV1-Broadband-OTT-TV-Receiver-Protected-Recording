# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Tehnički i softverski zahtevi, postulati arhitekture i interfejsa (*Technical & Software Requirements — TR-SW*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 2.0

---

## 1. Svrha i struktura dokumenta

Ovaj dokument definiše tehničke postulate, arhitekturnu organizaciju i konkretne tehničko-softverske zahteve (`TR-SW-01`–`TR-SW-28`) za projekat **O03** (*Linux + Web*), kao direktnu osnovu za Specifikaciju dizajna, UML dijagrame i implementaciju.

Dokument je organizovan u dve komplementarne celine:
1. **Arhitekturni i tehnološki postulati (Sekcije 2–7)** — razdvajanje razvojnog i izvršnog okruženja, izabrani standardi i formati podataka, četvoroslojna organizacija softvera, putanja signala (*Data* vs. *Metadata*), ključni logički interfejsi i obavezni dizajn šabloni.
2. **Tehnički softverski zahtevi po domenima (Sekcija 8)** — atomski tehnički zahtevi (`TR-SW-XX`) koji definišu kako se funkcionalni zahtevi iz [FR.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/FR.md) realizuju u softveru (protokoli, endpointi, formati datoteka, strukture ključeva, sistemski pozivi, kriptografske i mrežne mehanike), uz eksplicitnu sledljivost ka `REQ-XX` i `NFR-XX`.

Nefunkcionalni zahtevi i merljiva ograničenja kvaliteta izdvojeni su u poseban dokument [NFR.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/NFR.md).

---

## 2. Razdvajanje razvojnog i izvršnog okruženja

U skladu sa projektnim smernicama, jasno se razdvajaju alati za razvoj i prevođenje od ciljnog okruženja za demonstraciju:

| Okruženje | Specifikacija i komponente | Uloga |
| :--- | :--- | :--- |
| **Izvršno okruženje (Target / Demo)** | PC sa **Ubuntu 24.04.5 LTS** (64-bit), HDMI izlaz (ekran/projektor), audio izlaz (zvučnici), tastatura kao daljinski upravljač. Pokreću se: lokalni **C/C++ Middleware servis**, **Chromium/Chrome** (ili Firefox) u fullscreen/kiosk režimu za Web App/OSD + HTML5 `<video>`, i po potrebi lokalni testni MPEG-DASH + OTT MW server. | Izvršavanje aplikacije i ponovljiva 5-minutna demonstracija uživo. |
| **Razvojno okruženje (Host / Dev)** | Ubuntu 24.04.5 LTS (ili editor na drugom OS-u uz obavezno prevođenje i testiranje na Ubuntu 24.04.5 LTS), `g++`/`clang++` (C++17/C++20), `CMake` + `CTest`, Git, Chrome DevTools (Console/Network), `gdb`/logovi, `FFmpeg` i `ffprobe`. | Pisanje koda, prevođenje, priprema test-medija, jedinično/integraciono testiranje i nezavisna verifikacija medija. |

---

## 3. Standardi, protokoli i formati podataka

### 3.1 Mrežni i OTT streaming stek
* **Transport i isporuka:** `IP → TCP → HTTP/1.1` (one-to-one *pull* model; bez broadcast RF front-enda, tjunera, demodulatora i hardverskog DVB CAS-a).
* **Adaptivni streaming protokol:** **MPEG-DASH** — manifest u **MPD** (`.mpd`) formatu i fragmentisani medijski segmenti u **fMP4 / CMAF** (`.m4s` + inicijalizacioni `init.mp4`) formatu.
* **Podrška za javne tokove:** Pored lokalnih enkriptovanih MPEG-DASH kanala, prijemnik podržava i javne neenkriptovane MPEG-DASH tokove (kada je kanal označen kao neenkriptovan ili `key_id == 0`, middleware radi u *pass-through* režimu).
* **Kodeci i uniformnost testnih kanala:**
  * Video: **H.264 / AVC** (zatvoreni GOP, I-frejm na početku svakog segmenta radi čistog premotavanja i operacije `Cut`).
  * Audio: **AAC-LC** (48 kHz).
  * Svi lokalni testni kanali pripremaju se preko `FFmpeg`-a sa ujednačenim A/V parametrima (ista rezolucija, framerate i audio profil) kako bi promena kanala usred snimanja u isti fajl (`REQ-23`) proizvodila konzistentan medijski tok bez prekida dekodera.
* **Metapodaci i upravljanje (OTT MW REST API):** `HTTP/1.1` + **JSON** nad REST resursima (`LOG IN`, `LOG OUT`, `GET SERVICES`, `GET EPG`, `GET CHANNEL KEY`).

### 3.2 Custom enkripcija, periodična rotacija ključeva i sistemska JSON tabela ključeva
* **Algoritam enkripcije:** Višebajtni **XOR** sa ključem dužine **16 bajtova (128 bita)** koji se ciklično primenjuje na bajtove payload-a svakog `.m4s` segmenta.
  * *Obrazloženje izbora:* radi nad proizvoljnim binarnim podacima, ne menja veličinu segmenta (nema *padding*-a), omogućava neposredno dešifrovanje proizvoljnog segmenta pri premotavanju (`REQ-33`) i skraćivanju (`REQ-38`), a u C/C++ izvršava se bez spoljnih kripto biblioteka sa zanemarljivim CPU opterećenjem.
* **Rotacija ključeva po kanalu i `key_id`:** Svaki zaštićeni kanal ima nezavisan ključ koji se periodično menja na serveru. Svaki enkriptovani segment nosi celobrojnu oznaku ključa **`key_id`** (u HTTP zaglavlju `X-Key-Id`; opciono `X-Next-Key-Id` za unapredno preuzimanje). Zbog standardnog MPEG-DASH plejbek bafera ($2\text{–}4$ segmenta unapred), pribavljanje novog ključa preko REST-a pri promeni `key_id` završava se znatno pre trenutka reprodukcije datog segmenta, bez vidljivog prekida slike.
* **Skladištenje snimaka i JSON tabela ključeva:**
  * Enkriptovani snimak čuva se isključivo na internom skladištu uređaja (npr. `./recordings/`) kao kolekcija/kontejner indeksiranih enkriptovanih fMP4 segmenata sa inicijalizacionim segmentom i metapodacima vlasnika.
  * Prateća **tabela ključeva** čuva se u **posebnom JSON fajlu** u izolovanom direktorijumu **simuliranog sistemskog dela memorije** (npr. `./sys_mem/keys/<recording_id>.keys.json`), sa strukturom:
    * `recording_id`, `owner`, `algorithm` (`"XOR-128"`), i niz `entries[]` gde svaki unos sadrži: `segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`.
  * Aplikacioni sloj (Web UI) nema direktan pristup sistemskoj memoriji ni fajlovima ključeva — dešifrovanje se obavlja **isključivo** pozivom **sistemske funkcije za dekriptovanje videa** u platformskom sloju (PAL).

---

## 4. Slojevita arhitektura i podela odgovornosti (Host SW stek)

U skladu sa principima iz Predavanja 5–7 i projektnih smernica za varijantu **Linux + Web**, softver je organizovan u četiri jasno razdvojena sloja, sa eksplicitnim razdvajanjem onoga što tim implementira, preuzima iz biblioteka i simulira:

| Sloj (po predavanjima) | Tehnologija | Odgovornost i osnovni moduli | Implementacija / Biblioteka / Simulacija |
| :--- | :--- | :--- | :--- |
| **1. Aplikacija** (*Live TV Web App / OSD*) | HTML5, CSS3, JavaScript (Browser) | Isključivo korisnička interakcija (`KeyboardEvent`), OSD slojevi (Login, Zapper, Lista kanala, Info Banner, Volume, EPG, Lista snimaka, Drop-down, Dijalozi, Settings) i prikaz videa u HTML `<video>` elementu. Ne sadrži kriptografiju, pristup disku ni parsiranje toka. | **Implementirano:** Web OSD i MVP prezentaciona logika.<br>**Biblioteka:** `dash.js` + HTML5 `<video>` / MSE. |
| **2. Middleware / AL** (*C/C++ Local OTT Service*) | C / C++17 | Jezgro poslovne logike i stanja uređaja: **Service Control** (servisna lista, zapping, debounce), **Player & Route Manager** (orkestracija Live i Playback sesija), **EPG Control**, **PVR Control** (snimanje, pauza, promena kanala u snimku, lista, Copy, Cut, Delete, ažuriranje tabela ključeva), **Reminder / Scheduler** (zakazana snimanja, 1-minutni tajmer), **Setup** (perzistencija konfiguracije i tokena), **Local HTTP/WS Bridge**. | **Implementirano:** Svi navedeni MW moduli i logika orkestracije.<br>**Biblioteka:** C++ HTTP/WebSocket biblioteka (npr. `Boost.Beast` ili `Crow`/`cpp-httplib` + WS) i `nlohmann/json`. |
| **3. Platform / PAL / OS** (*Platformski i wrapper sloj*) | C / C++17, POSIX/Linux | Izolacija platformskih i spoljnih zavisnosti kroz wrapper interfejse: **System Crypto PAL** (sistemska funkcija za dekriptovanje i ekskluzivni pristup JSON tabelama ključeva u simuliranoj sistemskoj memoriji), **Network/HTTP Client Wrapper**, **Storage & Quota Guard PAL** (zabrana eksternih/USB putanja, `statvfs` nadzor $500\text{ MB}$, `fsync` upis), **OS/Threading** (`std::thread`, `mutex`, uslovne promenljive). | **Implementirano:** Wrapper interfejsi, XOR enkripcija/dekripcija, Storage Guard.<br>**Biblioteka:** `libcurl`, POSIX/STL, `FFmpeg`/`ffprobe` (priprema i verifikacija medija).<br>**Simulirano:** Sistemski deo memorije (zaštićeni lokalni direktorijum za `.keys.json`) i lokalni OTT MW + DASH head-end serveri. |
| **4. Drivers / HAL** | Linux Kernel (`Ubuntu 24.04.5 LTS`) | TCP/IP mrežni stek, GPU kompozicija video i OSD sloja (kroz pregledač/OS) ka HDMI izlazu, audio podsistem (ALSA/PipeWire), blokovski I/O diska, HID tastatura. | **Dato od OS-a / hardvera** (ne implementira se). |

---

## 5. Putanja signala i razdvajanje tokova (Data vs. Metadata)

Sistem strogo razdvaja **komandno-metapodatkovni tok (C&C / Metadata)** od **medijskog toka podataka (Data / Signal Path)**:

1. **Komandni i metapodatkovni tok (C&C / Metadata):**
   * *Web UI ↔ C++ Middleware:* lokalni **HTTP REST** (`fetch`, JSON) za komande (`login`, `zap`, `record/start`, `record/stop`, `recordings`, `copy`, `cut`, `delete`, `settings`, `schedule`) i **WebSocket** (JSON događaji) za asinhrone notifikacije iz middleware-a ka UI-ju (`SIGNAL_LOST`, `REC_DISK_LOW`, `SCHEDULE_REMINDER`, `KEY_ERROR`, `ZAP_READY`, `REC_STATUS`).
   * *C++ Middleware ↔ OTT MW Server:* `HTTP/JSON` REST za autentifikaciju, token, listu kanala, EPG i preuzimanje periodičnih ključeva po kanalu (`channel_id`, `key_id`).
2. **Medijski tok podataka (Signal Path — Consumption):**
   * **Live TV putanja:** `DASH Server (enkriptovani .m4s)` → `C++ Stream RX (Producer)` → `Bounded Buffer` → `System Crypto PAL (XOR dekripcija tekućim ključem kanala)` → `Local HTTP Media Endpoint` → `Browser dash.js / MSE (<video>)` → `A/V Dekoderi i GPU kompozicija (Video + Web OSD)` → `HDMI / Zvučnici`.
   * **Paralelna putanja snimanja (Live + PVR):** Iz `C++ Stream RX` isti **enkriptovani** `.m4s` segmenti granaju se ka `PVR Writer (Consumer)` koji ih bez dešifrovanja upisuje na interni disk, dok istovremeno beleži aktivni `(channel_id, key_id, key_hex)` u JSON tabelu ključeva u simuliranoj sistemskoj memoriji.
   * **Putanja reprodukcije snimka (Online i Offline):** `Interni disk (enkriptovani segmenti)` → `PVR Reader (Producer)` → `System Crypto PAL (čita .keys.json iz sistemske memorije i XOR-dekriptuje po segmentu)` → `Local HTTP Media Endpoint` → `Browser dash.js / MSE (<video>)` → `HDMI / Zvučnici`.

---

## 6. Ključni logički interfejsi sistema

Detaljni potpisi funkcija i JSON šeme definišu se u narednoj fazi (Specifikacija dizajna); na nivou tehničkih zahteva razgraničava se pet osnovnih interfejsa:

| Interfejs | Granica | Uloga |
| :--- | :--- | :--- |
| **`I_WebControlAPI`** | Web UI ↔ C++ MW | Lokalni HTTP REST + WebSocket (JSON) interfejs za sve korisničke komande, identifikatore asinhronih operacija i push događaje (uz lokalnu CORS konfiguraciju). |
| **`I_LocalMediaStream`** | Browser `<video>`/`dash.js` ↔ C++ MW | Lokalni HTTP endpoint (`/media/live/...`, `/media/playback/...`) koji servira dešifrovani `.mpd`, `init.mp4` i `.m4s` segmente (odvojen od komandnog API-ja). |
| **`I_OttMiddlewareClient`** | C++ MW ↔ OTT MW REST Server | Klijentski interfejs za prijavu, validaciju tokena, dobavljanje liste kanala, EPG-a i periodičnih ključeva po kanalu. |
| **`I_SystemCryptoPAL`** | C++ MW ↔ Platformski kripto modul | Izlaže sistemsku funkciju za dekriptovanje videa i kontrolisano upisivanje/čitanje/ažuriranje/brisanje JSON tabela ključeva u simuliranom sistemskom delu memorije. |
| **`I_StoragePAL`** | C++ MW ↔ OS fajl sistem | Izolacija internog skladišta (zabrana USB/eksternih putanja), provera slobodnog prostora (`statvfs`), statistika po korisnicima i inkrementalni `fsync` upis. |

---

## 7. Obavezni dizajn šabloni (problem i primena u rešenju)

1. **Model–View–Presenter (MVP) — u Web aplikacionom sloju:**
   * *Koji problem rešava:* Sprečava mešanje DOM/CSS prikaza sa logikom stanja, navigacijom menija i pozivima ka backend-u; omogućava da se logika ekrana testira nezavisno od prikaza.
   * *Gde se vidi u rešenju:* `View` (HTML/CSS OSD komponente) samo iscrtava stanje i prosleđuje `KeyboardEvent` događaje; `Presenter` (JS kontroleri po ekranima: Zapper, ChannelList, EPG, PVRList, Settings) upravlja tajmerima (`500 ms` debounce, `2 s` numeric, `5 s` banner) i poziva `Model` (REST/WS klijent ka C++ middleware-u).
2. **Producer–Consumer — u medijskoj putanji (C++ Middleware / PAL):**
   * *Koji problem rešava:* Razdvaja promenljivu brzinu mrežnog preuzimanja segmenata od ritma dešifrovanja, upisa na disk i posluživanja ka pregledaču, sprečavajući gubitak paketa i blokiranje niti.
   * *Gde se vidi u rešenju:* Nit preuzimanja (`Stream RX`) kao *Producer* puni ograničene bafer-redove zaštićene mutex-om i uslovnim promenljivama (`std::mutex`, `std::condition_variable`), iz kojih *Consumer* niti paralelno čitaju za dešifrovanje ka lokalnom HTTP streamu i za enkriptovani upis na disk (`PVR Writer`).
3. **Observer / Asinhroni Callback i Event Bus — između slojeva:**
   * *Koji problem rešava:* Obezbeđuje da dugotrajne mrežne i disk operacije ne zamrzavaju UI i omogućava asinhrono obaveštavanje o greškama, isteku vremena i sistemskim događajima.
   * *Gde se vidi u rešenju:* Unutar C++ middleware-a moduli (`PVR`, `Reminder`, `Stream RX`) emituju događaje registrovanim slušaocima, a `WebSocket` sloj ih asinhrono prosleđuje Web Presenter-ima (`SIGNAL_LOST`, `SCHEDULE_REMINDER`, `REC_STOPPED_LOW_SPACE`), uz podršku za otkazivanje zastarelih operacija.
4. **Wrapper / Glue (Adapter & Facade) — u PAL sloju:**
   * *Koji problem rešava:* Štiti prenosivu C++ middleware logiku od direktnih zavisnosti prema spoljnim bibliotekama i detaljima operativnog sistema.
   * *Gde se vidi u rešenju:* `I_SystemCryptoPAL`, `I_StoragePAL` i `I_HttpClient` obmotavaju sistemske pozive (`statvfs`, `fsync`, `realpath`), `libcurl` i XOR kripto rutine, tako da se npr. zamena XOR algoritma sa AES-128-CTR vrši na jednom mestu bez promene middleware-a.

---

## 8. Tehnički softverski zahtevi po domenima (`TR-SW-01`–`TR-SW-28`)

Ova sekcija definiše konkretne softverske i tehničke zahteve izvedene iz funkcionalnih zahteva ([FR.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/FR.md)) i nefunkcionalnih zahteva ([NFR.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/NFR.md)), organizovane po tehničkim domenima sistema.

### 8.1 Autentifikacija i upravljanje sesijom (`TR-SW-01`–`TR-SW-04`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-01** | **REST prijava i perzistencija determinističkog tokena:** Web UI šalje zahtev `POST /api/auth/login` ka lokalnom C/C++ middleware-u, koji preko `I_OttMiddlewareClient` prosleđuje kredencijale OTT MW REST serveru sa timeout-om od $5\text{ s}$. Pri odgovoru HTTP `200`, vraćeni deterministički token trajno se zapisuje u lokalni fajl sesije na internom disku; pri HTTP `401` vraća se greška autentifikacije bez upisa na disk. | `REQ-01` \| `NFR-05` |
| **TR-SW-02** | **Validacija sačuvanog tokena pri startu i offline prepoznavanje:** Pri inicijalizaciji `Setup` modul middleware-a čita sačuvani token sa diska i validira sesiju na OTT MW REST serveru (`GET SERVICES` / validacija tokena). Pri HTTP `401`/`403` sesija se označava kao nevažeća za Live TV; pri mrežnoj grešci/timeout-u aktivira se offline lokalni identitet vlasnika iz lokalno sačuvane konfiguracije uz emitovanje statusa za Live TV. | `REQ-02` \| `NFR-12` |
| **TR-SW-03** | **Upravljanje konfiguracijom poslednjeg kanala i postavki:** `Setup` modul perzistira identifikator poslednjeg gledanog kanala, audio/video postavke (`Brightness`, `Contrast`, `Font Size`, `Resolution`, `Mono/Stereo`, `Volume`) i podrazumevanu internu putanju u lokalnom JSON konfiguracionom fajlu sa atomičnim upisom. | `REQ-07`, `REQ-15`, `REQ-40`, `REQ-41`, `REQ-42` \| — |
| **TR-SW-04** | **Selektivno brisanje tokena pri odjavi (`Log Out`):** Pri pozivu odjave middleware uklanja isključivo datoteku/zapis sačuvanog tokena sa diska, dok direktorijum simulirane sistemske memorije (`./sys_mem/keys/*.keys.json`) i fajlovi snimaka ostaju netaknuti. Ako je sesija snimanja aktivna, middleware pre brisanja tokena poziva bezbedno zaustavljanje i finalizaciju u `PVR Control`. | `REQ-35` \| `NFR-08` |

---

### 8.2 Streaming, MPEG-DASH i dekripcija Live TV-a (`TR-SW-05`–`TR-SW-09`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-05** | **Preuzimanje MPD/fMP4 segmenata i ekstrakcija `X-Key-Id`:** `Stream RX` modul preko `libcurl` HTTP klijenta preuzima `.mpd` manifest, `init.mp4` i `.m4s` segmente. Za svaki preuzeti segment čita HTTP zaglavlja `X-Key-Id` (i opciono `X-Next-Key-Id`) radi određivanja aktivnog ključa kanala. | `REQ-03`, `REQ-04`, `REQ-05` \| `NFR-10` |
| **TR-SW-06** | **XOR-128 dekripcija Live toka preko `I_SystemCryptoPAL`:** Za enkriptovani kanal (`encrypted: true` i `key_id > 0`) middleware tokenom preuzima 16-bajtni ključ (`GET CHANNEL KEY`) za dati `(channel_id, key_id)` i prosleđuje bafer segmenta u `I_SystemCryptoPAL` radi cikličnog XOR dešifrovanja u RAM-u. Za javne kanale (`encrypted: false` ili `key_id == 0`) segmenti se prosleđuju u *pass-through* režimu bez poziva dekripcije. | `REQ-03`, `REQ-05` \| `NFR-14` |
| **TR-SW-07** | **Asinhrona zamena ključa i oporavak pri prekidu mreže:** Pri detekciji nove vrednosti `X-Key-Id` (ili nakon oporavka od mrežnog prekida kada stari ključ prestane da važi), `Player & Route Manager` asinhrono preuzima novi ključ sa OTT MW REST servera koristeći sačuvani token, bez gašenja MSE sesije. Pri HTTP `401`/`5xx` ili timeout-u prekida se prosleđivanje neispravnih segmenata i šalje WebSocket događaj `KEY_ERROR` / `SIGNAL_LOST`. | `REQ-04`, `REQ-06` \| `NFR-05`, `NFR-10` |
| **TR-SW-08** | **Lokalni HTTP medijski endpoint (`I_LocalMediaStream`):** Dešifrovani `.m4s` segmenti, `init.mp4` i lokalno prilagođeni `.mpd` manifest poslužuju se isključivo preko lokalnog HTTP endpointa (`/media/live/...` i `/media/playback/...`) koji `dash.js` koristi putem Media Source Extensions (MSE) u HTML5 `<video>` elementu. | `REQ-03`, `REQ-30` \| `NFR-14` |
| **TR-SW-09** | **Detekcija gubitka signala i EPG REST sinhronizacija:** Ako `Stream RX` ne primi validan segment duže od $5\text{ s}$ (ili dođe do `HTTP 404`/timeout-a), emituje se WebSocket događaj `SIGNAL_LOST`. `EPG Control` asinhrono preuzima JSON raspored emisija preko `GET EPG` / `GET SERVICES` i kešira podatke u memoriji radi prikaza u Info Banneru i EPG prikazu. | `REQ-06`, `REQ-14`, `REQ-17` \| `NFR-05` |

---

### 8.3 Snimanje (PVR) i sistemske tabele ključeva (`TR-SW-10`–`TR-SW-15`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-10** | **Paralelno grananje enkriptovanih `.m4s` segmenata u `PVR Writer`:** Aktiviranjem snimanja `Stream RX` (Producer) prosleđuje sirove **enkriptovane** `.m4s` segmente (pre XOR dekripcije) u ograničeni bafer za `PVR Writer` (Consumer), dok paralelna grana nastavlja dekripciju ka Live TV plejeru bez zaustavljanja reprodukcije. | `REQ-20` \| `NFR-06` |
| **TR-SW-11** | **Struktura kontejnera snimka i JSON tabele ključeva:** Pri startu snimanja `PVR Control` kreira datoteku snimka pod imenom `YYYY:MM:DD_HH:MM_CHANNEL` u podrazumevanom internom direktorijumu (inicijalno `./recordings/`), zapisuje metapodatke (`recording_id`, `owner`, kanal, emisija, vreme početka), a preko `I_SystemCryptoPAL` kreira `./sys_mem/keys/<recording_id>.keys.json` sa poljima `recording_id`, `owner`, `algorithm: "XOR-128"` i `entries[]` (`segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`). | `REQ-21` \| `NFR-06`, `NFR-07`, `NFR-08` |
| **TR-SW-12** | **Inkrementalni upis sa `fsync` radi otpornosti na prekid napajanja:** Svaki zapisani enkriptovani segment u datoteku snimka i svaka izmena u `.keys.json` (kreiranje, zatvaranje opsega, dodavanje novog ključa) odmah se prazne iz bafera i sinhronizuju na disk preko `fflush` / `fsync` u `I_StoragePAL` i `I_SystemCryptoPAL`, garantujući oporavak nakon `SIGKILL` ili nestanka struje. | `REQ-21` \| `NFR-09` |
| **TR-SW-13** | **Ažuriranje `.keys.json` pri rotaciji ključa, promeni kanala i pauzi:** Pri promeni `key_id` na istom kanalu, promeni Live TV kanala tokom snimanja ili nastavku nakon pauze (`SPACE`) sa promenjenim ključem, `PVR Control` zaključuje `segment_end` tekućeg unosa u `.keys.json` i dodaje novi unos sa ažurnim `(channel_id, key_id, key_hex)` i početnim indeksom segmenta. Segmenti tokom pauze se odbacuju bez upisa; promena kanala koristi ujednačene H.264/AAC parametre testnih tokova radi očuvanja kontinuiteta istog fajla. | `REQ-22`, `REQ-23`, `REQ-25` \| `NFR-10`, `NFR-11` |
| **TR-SW-14** | **Nadzor praga slobodnog prostora preko `statvfs`:** Pre pokretanja snimanja i nakon svakog upisanog segmenta (najmanje na svake $2\text{ s}$), `I_StoragePAL` proverava slobodan prostor na internom fajl sistemu pomoću sistemskog poziva `statvfs`. Pri padu ispod $500\text{ MB}$ (`500 * 1024 * 1024` bajtova) pokreće se automatska finalizacija snimka i `.keys.json`, uz slanje WebSocket događaja `REC_DISK_LOW`. | `REQ-24` \| `NFR-13` |
| **TR-SW-15** | **Finalizacija, preimenovanje i održavanje reference na `.keys.json`:** Pri zaustavljanju snimanja zaključuje se poslednji `segment_end` i ukupno trajanje u metapodacima. Ako korisnik potvrdi izmenu naziva ili interne lokacije u dijalogu čuvanja, `I_StoragePAL` premešta/preimenuje fajl snimka (uz ispravno rukovanje dvotačkom `:` na Linux `ext4`), a `PVR Control` ažurira putanju u indeksu metapodataka uz očuvanje postojeće veze ka `recording_id` i `.keys.json`. | `REQ-26` \| `NFR-06` |

---

### 8.4 Reprodukcija snimka i premotavanje (`TR-SW-16`–`TR-SW-18`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-16** | **Sistemska funkcija za dekriptovanje snimka u `I_SystemCryptoPAL`:** Za svaki traženi segment prilikom `Play` reprodukcije (online i offline), `PVR Reader` poziva sistemsku funkciju za dekriptovanje u `I_SystemCryptoPAL`. Ona isključivo sama čita `./sys_mem/keys/<recording_id>.keys.json`, pronalazi unos za indeks datog segmenta, vrši XOR-128 dekripciju i vraća dešifrovani `.m4s` segment ka `/media/playback/...` endpointu za `dash.js` / MSE. | `REQ-30` \| `NFR-07`, `NFR-12` |
| **TR-SW-17** | **Validacija tabele ključeva i fMP4/ISO BMFF potpisa (`ERR_KEY_*`):** Sistemska funkcija za dekriptovanje proverava: (a) postojanje `.keys.json` datoteke, (b) validnost JSON šeme i pokrivenost traženog segmenta, i (c) valjanost fMP4/ISO BMFF box potpisa (npr. `moof`/`mdat`) nakon XOR operacije. U slučaju greške vraća kod `ERR_KEY_MISSING` ili `ERR_KEY_INVALID`, blokira strimovanje i emituje WebSocket događaj `KEY_ERROR`. | `REQ-31` \| `NFR-07` |
| **TR-SW-18** | **Seek poravnat na I-frejm/segment granicu i pregled kadrova:** Za skokove $\pm 5\text{ s}$ i držanje tastera sa periodom od $250\text{ ms}$, `PVR Reader` mapira ciljni timestamp na najbližu granicu `.m4s` segmenta (sa početnim I-frejmom zatvorenog GOP-a), poziva sistemsku funkciju za dekriptovanje sa odgovarajućim ključem iz `.keys.json` i prosleđuje segment plejeru; po puštanju tastera sinhronizuje A/V tok unutar $\le 150\text{ ms}$ (PTS/DTS). Pri `ESC` sesija reprodukcije se oslobađa bez čuvanja pozicije. | `REQ-32`, `REQ-33` \| `NFR-04`, `NFR-11` |

---

### 8.5 Skladištenje, zaštita putanja i operacije nad snimcima (`TR-SW-19`–`TR-SW-23`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-19** | **Kanonikalizacija putanja (`realpath`) i blokada eksternih medijuma:** `I_StoragePAL` (Storage Guard) kanonikalizuje svaku korisničku putanju sistemskim pozivom `realpath` (ili rezolucijom roditeljskog direktorijuma za novi fajl) i proverava da je prefiks strogo unutar konfigurisanog internog korena skladišta. Svaka putanja ka `/media`, `/mnt`, `/run/media`, symlink-ovima izvan korena ili *path-traversal* sekvencama (`..`) odmah se odbija. | `REQ-26`, `REQ-27`, `REQ-36`, `REQ-42`, `REQ-43` \| `NFR-06` |
| **TR-SW-20** | **Filtriranje liste snimaka i HTTP `403` kontrola vlasništva:** REST endpoint za listu snimaka i operacije `Play`/`Copy`/`Cut`/`Delete` filtriraju zapise prema `owner` polju aktivnog lokalnog identiteta korisnika. Pokušaj direktnog API pristupa snimku drugog vlasnika middleware odbija sa HTTP `403`. | `REQ-28` \| `NFR-08` |
| **TR-SW-21** | **Interno kopiranje snimka i kloniranje tabele ključeva (`Copy`):** Nakon `realpath` i `statvfs` provere odredišne interne putanje, `PVR Control` kopira enkriptovanu datoteku snimka bez dekripcije, kreira novi `recording_id` i metapodatke za kopiju, a preko `I_SystemCryptoPAL` kopira pripadajući `.keys.json` fajl u sistemskoj memoriji pod novim `recording_id`. | `REQ-36` \| `NFR-06`, `NFR-07`, `NFR-13` |
| **TR-SW-22** | **Enkriptovano skraćivanje (`Cut`) i reindeksiranje `.keys.json`:** Pri operaciji `Cut` sa početka ili kraja, `PVR Control` poravnava rez na granicu enkriptovanog fMP4 segmenta (I-frejm / GOP), izdvaja zadržane enkriptovane segmente direktno bez zapisivanja dešifrovanog videa na disk, reindeksira `segment_start`/`segment_end` u `.keys.json` (uklanjajući suvišne unose ključeva) i ažurira trajanje u metapodacima. Rezultujući snimak mora biti verifikabilan preko `ffprobe` nakon dekripcije. | `REQ-37`, `REQ-38` \| `NFR-06`, `NFR-11`, `NFR-15` |
| **TR-SW-23** | **Atomično uklanjanje snimka, metapodataka i `.keys.json` (`Delete`):** Potvrdom brisanja `PVR Control` uklanja datoteku enkriptovanog snimka i metapodatke preko `I_StoragePAL`, te poziva `I_SystemCryptoPAL` za trajno brisanje pripadajućeg `./sys_mem/keys/<recording_id>.keys.json` fajla. | `REQ-34` \| `NFR-08` |

---

### 8.6 Komunikacija Web UI ↔ Middleware, asinhronost i zakazivanje (`TR-SW-24`–`TR-SW-28`)

| ID | Tehnički zahtev | Sledljivost (FR / NFR) |
| :--- | :--- | :--- |
| **TR-SW-24** | **Lokalni REST/WebSocket most (`I_WebControlAPI`) i CORS:** Middleware izlaže lokalni HTTP REST server za komande (`login`, `zap`, `record/start`, `record/pause`, `record/stop`, `recordings`, `copy`, `cut`, `delete`, `settings`, `schedule`) uz lokalno podešena CORS zaglavlja i trajnu WebSocket konekciju ka Web UI-ju za push događaje (`SIGNAL_LOST`, `REC_DISK_LOW`, `SCHEDULE_REMINDER`, `KEY_ERROR`, `ZAP_READY`, `REC_STATUS`). | `REQ-01`–`REQ-47` \| `NFR-01` |
| **TR-SW-25** | **Asinhrono izvršavanje u nitima i otkazivanje pomoću `request_id`:** Sve mrežne (`libcurl`) i disk (`Copy`, `Cut`, snimanje) operacije izvršavaju se u pozadinskim radnim nitima C/C++ middleware-a. Svaki zapping i asinhroni zahtev nosi rastući `request_id` (ili token otkazivanja); ako noviji zahtev stigne pre završetka prethodnog, prethodna operacija se prekida (`abort`) i zastareli odgovori sa manjim `request_id` se odbacuju. | `REQ-09`, `REQ-12`, `REQ-36`, `REQ-38` \| `NFR-01`, `NFR-02` |
| **TR-SW-26** | **MVP Web UI, `KeyboardEvent` ruter i OSD tajmeri:** Web UI prati MVP šablon: centralni `KeyboardEvent` ruter na osnovu aktivnog stanja/ekrana (Live TV, Meni, Dijalog sa tekstualnim fokusom, Reprodukcija snimka) delegira komande odgovarajućem Presenter-u i garantuje `ESC` korak nazad. Presenter-i upravljaju klijentskim tajmerima (`500 ms` zapping debounce, `2000 ms` numeric/volume/error, `5000 ms` Info Banner, `250 ms` seek repeat). | `REQ-08`–`REQ-19`, `REQ-29`, `REQ-32`, `REQ-33`, `REQ-39` \| `NFR-02`, `NFR-03`, `NFR-04` |
| **TR-SW-27** | **Izračun statistike memorije u `Settings → Recordings`:** `I_StoragePAL` računa raspoloživi slobodni prostor (`statvfs` u MB), procenjuje raspoložive minute snimanja deljenjem slobodnog prostora sa trenutnim bitrate-om aktivnog streama i agregira zauzeće diska ukupno i po `owner` polju svih sačuvanih snimaka. | `REQ-42` \| `NFR-13` |
| **TR-SW-28** | **Perzistentni `Reminder / Scheduler` servis i detekcija propuštenih termina:** `Reminder` modul perzistira listu zakazanih termina po korisniku na disku, validira 5 pravila zakazivanja (budućnost, kraj > početak, `statvfs ≥ 500 MB`, `realpath` interna lokacija, nepreklapanje), emituje WebSocket događaj `SCHEDULE_REMINDER` tačno $60\text{ s}$ pre početka, automatski pokreće/zaustavlja PVR snimanje po isteku tajmera i pri startu/prijavi korisnika označava istekle neizvršene termine kao propuštene radi jednokratne notifikacije. | `REQ-43`–`REQ-47` \| `NFR-03`, `NFR-13` |

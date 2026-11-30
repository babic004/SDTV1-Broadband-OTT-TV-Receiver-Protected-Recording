# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Tehnički i softverski zahtevi, postulati arhitekture i interfejsa  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 26.11.2026. | **Verzija:** 1.0

---

## 1. Svrha dokumenta

Ovaj dokument definiše osnovne tehničke postulate, izabrane standarde i formate, razdvajanje razvojnog i izvršnog okruženja, slojevitu organizaciju softvera, ključne interfejse, dizajn šablone i merljive nefunkcionalne zahteve (`NFR-01`–`NFR-12`) za projekat **O03** (*Linux + Web*), kao direktnu osnovu za Specifikaciju dizajna i UML dijagrame.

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

| Sloj (po predavanjima)                                    | Tehnologija                         | Odgovornost i osnovni moduli                                                                                                                                                                                                                                                                                                                                                                                                                       | Implementacija / Biblioteka / Simulacija                                                                                                                                                                                                                                                                             |
| :-------------------------------------------------------- | :---------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **1. Aplikacija** (*Live TV Web App / OSD*)               | HTML5, CSS3, JavaScript (Browser)   | Isključivo korisnička interakcija (`KeyboardEvent`), OSD slojevi (Login, Zapper, Lista kanala, Info Banner, Volume, EPG, Lista snimaka, Drop-down, Dijalozi, Settings) i prikaz videa u HTML `<video>` elementu. Ne sadrži kriptografiju, pristup disku ni parsiranje toka.                                                                                                                                                                        | **Implementirano:** Web OSD i MVP prezentaciona logika.<br>**Biblioteka:** `dash.js` + HTML5 `<video>` / MSE.                                                                                                                                                                                                        |
| **2. Middleware / AL** (*C/C++ Local OTT Service*)        | C / C++17                           | Jezgro poslovne logike i stanja uređaja: **Service Control** (servisna lista, zapping, debounce), **Player & Route Manager** (orkestracija Live i Playback sesija), **EPG Control**, **PVR Control** (snimanje, pauza, promena kanala u snimku, lista, Copy, Cut, Delete, ažuriranje tabela ključeva), **Reminder / Scheduler** (zakazana snimanja, 1-minutni tajmer), **Setup** (perzistencija konfiguracije i tokena), **Local HTTP/WS Bridge**. | **Implementirano:** Svi navedeni MW moduli i logika orkestracije.<br>**Biblioteka:** C++ HTTP/WebSocket biblioteka (npr. `Boost.Beast` ili `Crow`/`cpp-httplib` + WS) i `nlohmann/json`.                                                                                                                             |
| **3. Platform / PAL / OS** (*Platformski i wrapper sloj*) | C / C++17, POSIX/Linux              | Izolacija platformskih i spoljnih zavisnosti kroz wrapper interfejse: **System Crypto PAL** (sistemska funkcija za dekriptovanje i ekskluzivni pristup JSON tabelama ključeva u simuliranoj sistemskoj memoriji), **Network/HTTP Client Wrapper**, **Storage & Quota Guard PAL** (zabrana eksternih/USB putanja, `statvfs` nadzor $500\text{ MB}$, `fsync` upis), **OS/Threading** (`std::thread`, `mutex`, uslovne promenljive).                  | **Implementirano:** Wrapper interfejsi, XOR enkripcija/dekripcija, Storage Guard.<br>**Biblioteka:** `libcurl`, POSIX/STL, `FFmpeg`/`ffprobe` (priprema i verifikacija medija).<br>**Simulirano:** Sistemski deo memorije (zaštićeni lokalni direktorijum za `.keys.json`) i lokalni OTT MW + DASH head-end serveri. |
| **4. Drivers / HAL**                                      | Linux Kernel (`Ubuntu 24.04.5 LTS`) | TCP/IP mrežni stek, GPU kompozicija video i OSD sloja (kroz pregledač/OS) ka HDMI izlazu, audio podsistem (ALSA/PipeWire), blokovski I/O diska, HID tastatura.                                                                                                                                                                                                                                                                                     | **Dato od OS-a / hardvera** (ne implementira se).                                                                                                                                                                                                                                                                    |

---

## 5. Putanja signala i razdvajanje tokova (Data vs. Metadata)

Sistem strogo razdvaja **komandno-metapodatkovni tok (C&C / Metadata)** od **medijskog toka podataka (Data / Signal Path)**:

1. **Komandni i metapodatkovni tok (C&C / Metadata):**
   * *Web UI ↔ C++ Middleware:* lokalni **HTTP REST** (`fetch`, JSON) za komande (`login`, `zap`, `record/start`, `record/stop`, `recordings`, `copy`, `cut`, `delete`, `settings`, `schedule`) i **WebSocket** (JSON događaji) za asinhrone notifikacije iz middleware-a ka UI-ju (`SIGNAL_LOST`, `REC_DISK_LOW`, `SCHEDULE_REMINDER`, `KEY_ERROR`, `ZAP_READY`, `REC_STATUS`).
   * *C++ Middleware ↔ OTT MW Server:* `HTTP/JSON` REST za autentifikaciju, token, listu kanala, EPG i preuzimanje periodičnih ključeva po kanalu (`channel_id`, `key_id`).
2. **Medijski tok podataka (Signal Path — Consumption):**
   * **Live TV putanja:** `DASH Server (enkriptovani .m4s)` → `C++ Stream RX (Producer)` → `Bounding Buffer` → `System Crypto PAL (XOR dekripcija tekućim ključem kanala)` → `Local HTTP Media Endpoint` → `Browser dash.js / MSE (<video>)` → `A/V Dekoderi i GPU kompozicija (Video + Web OSD)` → `HDMI / Zvučnici`.
   * **Paralelna putanja snimanja (Live + PVR):** Iz `C++ Stream RX` isti **enkriptovani** `.m4s` segmenti granaju se ka `PVR Writer (Consumer)` koji ih bez dešifrovanja upisuje na interni disk, dok istovremeno beleži aktivni `(channel_id, key_id, key_hex)` u JSON tabelu ključeva u simuliranoj sistemskoj memoriji.
   * **Putanja reprodukcije snimka (Online i Offline):** `Interni disk (enkriptovani segmenti)` → `PVR Reader (Producer)` → `System Crypto PAL (čita .keys.json iz sistemske memorije i XOR-dekriptuje po segmentu)` → `Local HTTP Media Endpoint` → `Browser dash.js / MSE (<video>)` → `HDMI / Zvučnici`.

---

## 6. Ključni logički interfejsi sistema

Detaljni potpisi funkcija i JSON šeme definišu se u narednoj fazi (Specifikacija dizajna); na nivou tehničkih zahteva razgraničava se pet osnovnih interfejsa:

| Interfejs                   | Granica                              | Uloga                                                                                                                                                               |
| :-------------------------- | :----------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **`I_WebControlAPI`**       | Web UI ↔ C++ MW                      | Lokalni HTTP REST + WebSocket (JSON) interfejs za sve korisničke komande, identifikatore asinhronih operacija i push događaje (uz lokalnu CORS konfiguraciju).      |
| **`I_LocalMediaStream`**    | Browser `<video>`/`dash.js` ↔ C++ MW | Lokalni HTTP endpoint (`/media/live/...`, `/media/playback/...`) koji servira dešifrovani `.mpd`, `init.mp4` i `.m4s` segmente (odvojen od komandnog API-ja).       |
| **`I_OttMiddlewareClient`** | C++ MW ↔ OTT MW REST Server          | Klijentski interfejs za prijavu, validaciju tokena, dobavljanje liste kanala, EPG-a i periodičnih ključeva po kanalu.                                               |
| **`I_SystemCryptoPAL`**     | C++ MW ↔ Platformski kripto modul    | Izlaže sistemsku funkciju za dekriptovanje videa i kontrolisano upisivanje/čitanje/ažuriranje/brisanje JSON tabela ključeva u simuliranom sistemskom delu memorije. |
| **`I_StoragePAL`**          | C++ MW ↔ OS fajl sistem              | Izolacija internog skladišta (zabrana USB/eksternih putanja), provera slobodnog prostora (`statvfs`), statistika po korisnicima i inkrementalni `fsync` upis.       |

---

## 7. Obavezni dizajn šabloni (problem i primena u rešenju)

1. **Model–View–Presenter (MVP) — u Web aplikacionom sloju:**
   * *Koji problem rešava:* Sprečava mešanje DOM/CSS prikaza sa logikom stanja, navigacijom menija i pozivima ka backend-u; omogućava da se logika ekrana testira nezavisno od prikaza.
   * *Gde se vidi u rešenju:* `View` (HTML/CSS OSD komponente) samo iscrtava stanje i prosleđuje `KeyboardEvent` događaje; `Presenter` (JS kontroleri po ekranima: Zapper, ChannelList, EPG, PVRList, Settings) upravlja tajmerima (500 ms debounce, 2 s numeric, 5 s banner) i poziva `Model` (REST/WS klijent ka C++ middleware-u).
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

## 8. Nefunkcionalni zahtevi i tehnička ograničenja (`NFR-01`–`NFR-12`)

| ID         | Kategorija                            | Merljivi zahtev / tehničko ograničenje                                                                                                                                                                                                                | Način verifikacije                                                 |
| :--------- | :------------------------------------ | :---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :----------------------------------------------------------------- |
| **NFR-01** | Odzivnost (Zapping)                   | Rapid zapping primenjuje tačan debounce od **$500\text{ ms}$**; novi zapping zahtev otkazuje prethodni nedovršeni zahtev.                                                                                                                             | Integracioni test + mrežni log (`TC-09`).                          |
| **NFR-02** | Odzivnost (OSD tajmeri)               | Numerički unos: timeout **$2000\text{ ms}$**; Info Banner: auto-hide **$5000\text{ ms}$**; Volume traka: auto-hide **$2000\text{ ms}$**; Zakazano upozorenje: **$60\text{ s}$** pre početka.                                                          | Funkcionalni testovi tajmera (`TC-10`, `TC-13`, `TC-15`, `TC-45`). |
| **NFR-03** | Premotavanje (Seek)                   | Skok $\pm 5\text{ s}$ sa debounce-om i frekvencijom pregleda kadrova na **$250\text{ ms}$**, poravnato na važeće segmente / I-frejmove.                                                                                                               | Sistemski test premotavanja (`TC-33`).                             |
| **NFR-04** | A/V sinhronizacija                    | Pri Live TV reprodukciji, reprodukciji snimka i nakon `Cut`/premotavanja A/V odstupanje (*lipsync*) mora ostati unutar **$\le 150\text{ ms}$**.                                                                                                       | `ffprobe` inspekcija PTS/DTS + provera uživo preko HDMI.           |
| **NFR-05** | Kontinuitet rotacije ključa           | Periodična zamena ključa po kanalu preko `key_id` mora se izvršiti unutar raspoloživog DASH bafera bez vidljivog zamrzavanja slike ili prekida zvuka.                                                                                                 | Sistemski test sa periodičnom rotacijom ključa (`TC-04`).          |
| **NFR-06** | Resursi diska                         | Minimalna rezerva slobodnog prostora za početak i trajanje snimanja iznosi **$500\text{ MB}$**; pri padu ispod praga snimanje se bezbedno prekida.                                                                                                    | Jedinični + sistemski test praga diska (`TC-24`).                  |
| **NFR-07** | Pouzdanost (Nestanak struje)          | Inkrementalni upis i sinhronizacija (`fsync`) segmenata i `.keys.json` tabele obezbeđuju očuvanje snimljenog materijala do poslednjeg upisanog segmenta pri naglom prekidu procesa (`SIGKILL`).                                                       | Sistemski test naglog prekida (`TC-21`).                           |
| **NFR-08** | Bezbednost snimaka                    | Na disku se nikada ne čuva dešifrovani video snimak; eksport/kopiranje/snimanje van internog skladišta (USB/eksterni medijumi) je zabranjeno.                                                                                                         | Inspekcija fajl sistema + `ffprobe` nad `.enc` + `TC-27`.          |
| **NFR-09** | Bezbednost ključeva i izolacija       | JSON tabele ključeva smeštene su u izolovanom direktorijumu simulirane sistemske memorije i dostupne su isključivo sistemskoj funkciji za dekriptovanje; svaki korisnik vidi i upravlja isključivo svojim snimcima.                                   | Pregled arhitekture/koda + `TC-28`, `TC-31`.                       |
| **NFR-10** | Offline dostupnost                    | Pregled liste sopstvenih snimaka i njihova dešifrovana reprodukcija moraju raditi bez aktivne internet veze kada postoje lokalni token i `.keys.json`.                                                                                                | Sistemski offline test (`TC-02`, `TC-30`).                         |
| **NFR-11** | Prenosivost i nezavisnost             | Rešenje ne sme zavisiti od komercijalnih DRM rešenja (Widevine/PlayReady/FairPlay) ni od hardverskog DVB tjunera/CAS-a; platformske zavisnosti izolovane su iza PAL wrappera.                                                                         | Pregled koda i build konfiguracije (`CMakeLists.txt`).             |
| **NFR-12** | Nezavisna verifikacija i ponovljivost | Svi test-mediji imaju zabeležen identitet, kontrolnu sumu i verifikovani su nezavisnim alatom `ffprobe -show_programs -show_streams`; testovi se vode u formalnom planu sa 4 statusa (*uspešno / neuspešno / nije izvršeno / nije moguće proveriti*). | Plan provere + `CTest` + `ffprobe` izveštaji.                      |
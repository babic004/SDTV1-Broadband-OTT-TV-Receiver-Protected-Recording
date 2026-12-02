# Grupa 7 — O03 — Otvorena pitanja za implementaciju

**Datum:** 02.12.2026. | **Verzija:** 1.12

Spisak pitanja na koja trenutna dokumentacija (`specification/*.md` posle `TR-SW.md` v2.2, `test_specification.md` v1.1, `architecture_design.md`, `dataflow_signal_path.md`) **ne daje odgovor**, a od kojih zavisi implementacija.

**Pravila:**
- Pitanja ne sadrže pretpostavke ni preporuke. Gde su navedene „moguće opcije”, to je samo podsetnik, a ne izbor.
- Odgovor upisati u polje **Odgovor**. Posle odluke promenu upisati u odgovarajući dokument (FR / TR-SW / test spec), a status ovde postaviti na ✅.
- Pitanja iz `AI_CONTEXT/claude_context.md` (OQ-xx) koja su još otvorena prenesena su ovde i označena.

Legenda prioriteta: **P1** = blokira početak implementacije ili demo · **P2** = potrebno pre završetka modula · **P3** = može kasnije.

---

## A. Zadatak, opseg i demonstracija

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-01 | P1 | Zadatak navodi „lokalni **HLS** server i javno dostupni HLS/MPEG-DASH streamovi”, a specifikacija koristi samo MPEG-DASH. Da li je dozvoljeno izostaviti HLS ili mora postojati bar jedan HLS kanal? | Head-end, `Stream RX`, parser manifesta, player (`dash.js` vs `hls.js`) | ✅ **Oba:** MPEG-DASH za lokalne zaštićene kanale (otvoreni standard, open-source alati), HLS za javne kanale (zadatak traži HLS). Javni URL-ovi: `MEDIA-PUB-1`–`4` u `test_specification.md`. Posledice: Q-99 – Q-105. |
| Q-02 | P1 | „Demonstrirati **pogrešan** ključ”: u Live TV-u se zastareo ključ tiho obnavlja i korisnik ne vidi grešku. Da li je to dovoljna demonstracija pogrešnog ključa ili mora postojati scenario sa vidljivom greškom? | Demo, `REQ-04`, `REQ-31`, `TC-04`, `TC-31` | ✅ Za sada **dovoljno** (tiha obnova u Live TV-u). Dodatno: head-end dobija demonstracionu funkciju **„pošalji pogrešan ključ”**. Posledice: Q-106, Q-107. |
| Q-03 | P1 | Kako se na demonstraciji proizvode „pogrešan” i „nedostajući” ključ nad snimkom (ručna izmena/brisanje `.keys.json`, pomoćna skripta, nešto drugo)? Ko priprema postupak? | Demo, `TC-31`, `scripts/` | ✅ Odluka dizajna (delegirano 30.11.2026): `scripts/demo_keys.sh` (`missing`, `corrupt`, `restore`) — `interfaces.md` Sek. 8. |
| Q-04 | P1 | Koji je **minimalni obim** koji mora raditi 03.12.? Šta se izostavlja ako ne stignemo (npr. sva *Proširenja* `REQ-36`–`REQ-47`)? | Plan iteracija | ✅ Odluka dizajna (delegirano 30.11.2026): sve Obavezne REQ + `Copy`/`Cut`; ostala proširenja ako ostane vremena. |
| Q-05 | P1 | Da li je dozvoljeno da simulirani head-end / OTT MW server bude u Python-u ili Node.js-u? | Izbor tehnologije servera | ✅ Odluka dizajna (delegirano 30.11.2026): Python 3, samo standardna biblioteka. |
| Q-06 | P2 | Da li je predmetnom nastavniku potrebno potvrditi izbor XOR-128 kao „jednostavne custom enkripcije”? | Rizik na odbrani | ✅ Odluka dizajna (delegirano 30.11.2026): XOR-128 ostaje; preporuka: potvrditi na konsultacijama. |

## B. Simulirani head-end i OTT MW REST server

| ID   | P   | Pitanje                                                                                                                                                                                                         | Zašto je bitno / gde utiče                                                                                                         | Odgovor                                                                                                                                                                                                                                            |
| :--- | :-- | :-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :--------------------------------------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Q-07 | P1 | (OQ-03) Ko pravi server i u kom jeziku? | Blokira sve integracione testove | ✅ Odluka dizajna (delegirano 30.11.2026): Python 3 (stdlib); ko piše — Q-95. `interfaces.md` Sek. 2. |
| Q-08 | P1 | Da li server na demonstraciji radi na istom PC-ju kao prijemnik ili na drugom računaru? | Prekid mreže, konfiguracija adresa | ✅ Odluka dizajna (delegirano 30.11.2026): isti računar, `127.0.0.1:8080`. |
| Q-09 | P1 | Kako se fizički simulira **prekid mreže** na demonstraciji (gašenje servera, `iptables`, izvlačenje kabla, isključenje Wi-Fi-ja)? | `TC-04`, `TC-06`, demo korak 2 | ✅ Odluka dizajna (delegirano 30.11.2026): admin endpoint `POST /admin/outage` (bez `sudo`). |
| Q-10 | P1 | Tačne putanje i HTTP metode za `LOG IN`, `LOG OUT`, `GET SERVICES`, `GET EPG`, `GET CHANNEL KEY`. | `I_OttMiddlewareClient` | ✅ Određeno u dizajnu: `specification/interfaces.md` Sek. 2 (`/api/v1/…` za REST, `/live/…` za medije, `/admin/corrupt-key`). |
| Q-11 | P1 | JSON šeme zahteva i odgovora za svaki endpoint, i HTTP kodovi grešaka. | Parser, obrada grešaka | ✅ Odluka dizajna (delegirano 30.11.2026): JSON šeme u `interfaces.md` Sek. 2 i 4. |
| Q-12 | P1 | Kako se token šalje serveru (zaglavlje `Authorization`, polje u telu, query parametar)? | Svi zaštićeni pozivi | ✅ `Authorization: Bearer <token>` (`interfaces.md` Sek. 3). |
| Q-13 | P1 | Algoritam i format **determinističkog tokena** (kako se iz kredencijala dobija uvek isti token, a da se iz tokena ne mogu dobiti kredencijali), dužina i kodiranje. | Server, `TR-SW-01` | ✅ `token = hex(HMAC-SHA256(SERVER_SECRET, username:password))`, 64 hex znaka; head-end čuva `username → token`, bez lozinki u čistom obliku (`interfaces.md` Sek. 3). |
| Q-14 | P2 | Da li token ističe? Ako da, posle koliko vremena i kako server proizvodi „istekao/nevažeći” token za test poruke *„Neispravni login podaci”*? | `REQ-02`, `TC-02` | ✅ Odluka dizajna (delegirano 30.11.2026): token ne ističe. |
| Q-15 | P2 | Da li prijemnik pri `Log Out`-u poziva serverski `LOG OUT` (i šta server tada radi sa tokenom), ili samo briše lokalni token? | `REQ-35`, `TR-SW-04` | ✅ Prijemnik **samo briše lokalni token**; serverski `LOG OUT` se ne poziva. |
| Q-16 | P2 | Gde i kako server čuva korisnike? Da li su test nalozi `user_a`/`pass_a` i `user_b`/`pass_b` konačni i da li ima još naloga? | Server, `TC-28` | ✅ Odluka dizajna (delegirano 30.11.2026): `users.json` (`username → token`); `user_a`, `user_b`. |
| Q-17 | P1 | Koja polja vraća `GET SERVICES` (npr. `channel_id`, broj, naziv, URL manifesta, `encrypted`, …)? Odakle dolazi **broj kanala** za numerički unos: posebno polje ili redosled u listi? | `Service Control`, `REQ-10` | ✅ Odluka dizajna (delegirano 30.11.2026): `channel_id`, `number` (iz `channels.json`), `name`, `manifest`, `encrypted`; broj kanala = polje `number`. |
| Q-18 | P1 | Koliko kanala ima na demonstraciji, koliko zaštićenih, a koliko javnih? (`TC-08` koristi 8 kanala, a `REQ-11` centriranje traži ≥ 7.) | Head-end, `TC-08`, `TC-11` | ✅ Demo: **4 kanala** CH1–CH4 (3 kriptovana, 1 nekriptovan; Q-111, Q-112). |
| Q-19 | P1 | Koji izvorni video klipovi se koriste za kanale (izvor, licenca, trajanje)? | Priprema test-medija | ✅ Izvori su 4 poslata HLS toka (`MEDIA-PUB-1`–`4`); traju 1–3 min (Q-111, Q-113). |
| Q-20 | P1 | Da li je live kanal **dinamički DASH** (`type="dynamic"`, live ivica, prozor segmenata) ili statički VOD koji se vrti u petlji? | Head-end, `Stream RX`, `dash.js` konfiguracija | ✅ Head-end servira **klizni live manifest** (petlja, indeks modulo broj segmenata; Q-109). |
| Q-21 | P1 | Koliko traje jedan segment? (Test-mediji navode GOP 2 s, ali ne i trajanje segmenta.) | Seek ±5 s, Cut, rotacija, `.keys.json` | ✅ Segmenti od **2 s** (Q-113). |
| Q-22 | P1 | Period rotacije ključa: `MEDIA-CH1` ima 15 s — važi li isto za sve kanale i za demo? Da li se rotacija uvek poklapa sa granicom segmenta? | Head-end, `TR-SW-13` | ✅ Odluka dizajna (delegirano 30.11.2026): na svakih 8 segmenata (16 s), uvek na granici segmenta. |
| Q-23 | P1 | Da li se segmenti šifruju **unapred** (gotovi fajlovi) ili **u letu** pri isporuci? | Head-end | ✅ Odluka dizajna (delegirano 30.11.2026): u letu, pri isporuci. |
| Q-24 | P1 | Šta tačno XOR šifruje: **ceo** `.m4s` fajl (uključujući `moof`) ili samo `mdat` payload? (`TR-SW.md` Sek. 3.2 kaže „payload”, a `TR-SW-17` proverava `moof`/`mdat` posle XOR-a.) Da li se šifruje i `init.mp4`? | Head-end, kripto modul, `TR-SW-17` | ✅ Odluka dizajna (delegirano 30.11.2026): svi bajtovi `.m4s` (uključujući `moof`); `init` se ne šifruje. |
| Q-25 | P1 | Da li XOR ključ kreće od bajta 0 na početku **svakog** segmenta? | Head-end i kripto modul moraju se poklapati | ✅ Odluka dizajna (delegirano 30.11.2026): da, od bajta 0 u svakom segmentu. |
| Q-26 | P2 | Kako se generišu ključevi i `key_id` (slučajnih 16 B? `key_id` rastući po kanalu? od koje vrednosti, s obzirom da je `0` rezervisan za javne kanale)? | Server, `.keys.json` | ✅ Odluka dizajna (delegirano 30.11.2026): `os.urandom(16)`; `key_id = floor(n/8)+1` po kanalu. |
| Q-27 | P1  | Da li `GET CHANNEL KEY` vraća ključ za traženi `key_id` (i stare ključeve), ili samo **trenutni** ključ kanala? Šta server vraća za `key_id` koji više ne važi?                                                 | `TR-SW-06`, `TR-SW-07`, oporavak posle prekida                                                                                     | ✅ **Ispravka:** server vraća **trenutni i sledeći** ključ (ne i prošle). Trenutni služi za dešifrovanje i čuvanje u tabeli ključeva; sledeći se kešira da pri rotaciji nema čekanja. Upisano u `TR-SW.md` v2.4 (Sek. 3.2, `TR-SW-06`, `TR-SW-07`). |
| Q-28 | P1 | U kom formatu je ključ u odgovoru (hex, base64)? | Parser | ✅ **hex** (32 znaka, mala slova). |
| Q-29 | P3  | Da li server šalje `X-Next-Key-Id` i da li ga prijemnik koristi za preuzimanje ključa unapred?                                                                                                                  | `TR-SW-05`                                                                                                                         | ✅ Sledeći ključ dolazi u odgovoru `GET CHANNEL KEY` i kešira se za aktivni kanal (Q-27). Da li zaglavlje `X-Next-Key-Id` i dalje postoji, odlučuje se uz JSON šemu (Q-11).                                                                         |
| Q-30 | P1 | `GET EPG`: za **sve** kanale odjednom ili za jedan kanal? Koliki vremenski opseg vraća (do kraja dana, 24 h, više dana)? Format vremena i vremenska zona? | `EPG Control`, EPG prikaz | ✅ **Svi kanali**, narednih **24 h**. |
| Q-31 | P2 | Kako se prave EPG podaci za test-kanale (ručno pisan JSON, skripta)? Da li emisije u EPG-u moraju odgovarati sadržaju videa? | Head-end, `TC-14`, `TC-17` | ✅ EPG generiše head-end, blokovi od 15 min vezani za sistemsko vreme (Q-115). |
| Q-32 | P1  | Koji konkretni **javni DASH** URL-ovi se koriste? Da li moraju imati isti A/V profil kao lokalni kanali?                                                                                                        | `REQ-05`, `TC-05`, promena kanala tokom snimanja                                                                                   | ✅ Kanali su 4 izvora `MEDIA-PUB-1`–`4` (Q-103); da li head-end ujednačava njihove A/V parametre: Q-113.                                                                                                                                            |

## C. Mreža, greške i oporavak

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-33 | P1 | Posle „No Signal”, koliko često middleware ponovo pokušava da uspostavi vezu (fiksni interval, backoff, koliko dugo)? | `REQ-06`, `TR-SW-07` | ✅ Na svakih **0,5 s**. |
| Q-34 | P1 | Kako UI saznaje da je signal **vraćen** i da treba skloniti „No Signal”? Lista WS događaja u `TR-SW-24` ima `SIGNAL_LOST`, ali nema događaj za povratak signala. | `TR-SW-24`, `REQ-06` | ✅ Kada middleware uspešno dešifruje segment i prepozna potpis (`moof`/`mdat`) → WS događaj **`SIGNAL_RESTORED`** → UI sklanja „No Signal”. |
| Q-35 | P1 | Šta se dešava sa **aktivnim snimanjem** kada nastane „No Signal”: snimanje se zaustavlja, pauzira, ili nastavlja u isti snimak posle oporavka? | `PVR Control`, `REQ-20`–`REQ-25` | ✅ Dok nema signala, na disk se upisuje ono što je na ekranu („No Signal”), sa `key_id = 0` u `.keys.json`. Usklađenost sa Q-116: Q-124; izvor „No Signal” videa: Q-125. |
| Q-36 | P2 | Šta ako `GET CHANNEL KEY` ne uspe pri promeni kanala **tokom snimanja**? | `REQ-23`, `TR-SW-13` | ✅ Odluka dizajna (delegirano 30.11.2026): isto kao „No Signal”. |
| Q-37 | P2 | Da li je promena kanala (↑/↓, broj, `L`, `G`) dozvoljena dok je prikazan „No Signal”? | KeyRouter, `Service Control` | ✅ Da. |
| Q-38 | P2 | Pokretanje **bez interneta** sa sačuvanim tokenom: lista kanala nije preuzeta. Da li se lista kanala čuva na disku od prošlog puta? Šta prikazuju `L` i `G`? | `REQ-02`, `Setup` | ✅ Lista kanala se čuva na disku **30 min** i po potrebi ponovo prikazuje. Osvežavanje: Q-126. |
| Q-39 | P2 | Posle **neuspelog** osvežavanja EPG-a: da li se pokušava ponovo pre isteka 30 min, ili se čeka sledeći redovni ciklus? | `TR-SW-09` | ✅ Odluka dizajna (delegirano 30.11.2026): ponovni pokušaj na 60 s. |
| Q-40 | P2 | Ako je zadržani EPG zastareo (trenutno vreme je posle poslednje emisije u kešu), šta prikazuju Info Banner i EPG? | `TR-SW-09`, `REQ-14` | ✅ Odluka dizajna (delegirano 30.11.2026): `now` nedostupan → poruka iz `REQ-14`. |
| Q-41 | P2 | Da li timeout od 5 s važi za **sve** pozive ka serveru (prijava, lista, EPG, ključ, segmenti) ili samo za neke? | `NFR-05`, `I_HttpClient` | ✅ Odluka dizajna (delegirano 30.11.2026): 5 s za sve. |

## D. Middleware (C/C++17) i interfejsi

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-42 | P1 | (OQ-09) Koja HTTP/WebSocket server biblioteka? | Ceo `I_WebControlAPI` i `I_LocalMediaStream` | ✅ Odluka dizajna (delegirano 30.11.2026): **`cpp-httplib`** (apt) + **SSE** umesto WebSocket-a; provereno prevođenjem i testom 30.11.2026. |
| Q-43 | P1 | Koja biblioteka za jedinične testove uz CTest (GoogleTest, Catch2, doctest, bez biblioteke)? | `tests/` | ✅ Odluka dizajna (delegirano 30.11.2026): GoogleTest + CTest. |
| Q-44 | P1 | Portovi: jedan port za `/api`, `/ws` i `/media` ili odvojeni? Gde se podešavaju (argument, konfiguracioni fajl, `.env`)? | MW, Web UI, CORS | ✅ Određeno u dizajnu: MW `127.0.0.1:8090` (Web UI, `/api`, `/ws`) i `127.0.0.1:8091` (`/media`); head-end `:8080` (`interfaces.md` Sek. 4, `config/receiver.json`). |
| Q-45 | P1 | Ko i do kada piše **JSON ugovore** za sve `/api` komande i WS događaje, pre paralelnog rada? | Usklađenost tima | ✅ Odluka dizajna (delegirano 30.11.2026): ugovori su u `interfaces.md` v0.2. |
| Q-46 | P2 | Da li `request_id` dodeljuje UI ili middleware? | `TR-SW-25` | ✅ Odluka dizajna (delegirano 30.11.2026): dodeljuje UI (rastući brojač), MW ga vraća i otkazuje starije. |
| Q-47 | P1 | Radni direktorijum: u odnosu na šta su putanje `./recordings/`, `./sys_mem/keys/` i fajlovi tokena i konfiguracije (repo, `$HOME`, poseban sistemski direktorijum)? Pod kojim korisnikom radi MW proces? | `I_StoragePAL`, `I_SystemCryptoPAL` | ✅ Jedan fajl: **`config/receiver.json`**; `data_root` = `~/.local/share/o03-receiver` (`interfaces.md` Sek. 6). |
| Q-48 | P2 | Format, lokacija i nivo logova (potrebni su kao dokaz u testovima)? | Testovi, dokazi | ✅ Odluka dizajna (delegirano 30.11.2026): tekst, jedna linija po događaju; `logs/mw.log` + stdout. |
| Q-49 | P1 | Kako se pokreće ceo sistem (jedna skripta, više komandi), redosled (server → MW → Chromium), i kako se izlazi iz kiosk režima? | Demo, `scripts/`, README | ✅ Odluka dizajna (delegirano 30.11.2026): `scripts/run_demo.sh` / `stop_demo.sh`; Chromium `--kiosk`. |
| Q-50 | P2 | Koliko segmenata unapred `Stream RX` preuzima (TR-SW kaže 2–4), koliki su kapaciteti `liveQueue`/`pvrQueue` i šta se radi kada je red pun? | `Stream RX`, Producer–Consumer | ✅ Odluka dizajna (delegirano 30.11.2026): prefetch 3; `liveQueue` 4, `pvrQueue` 16; pun red → odbaci najstariji. |
| Q-51 | P2 | Odakle Live reprodukcija kreće: od same live ivice ili nekoliko segmenata unazad? | Kašnjenje, `dash.js` podešavanja | ✅ Odluka dizajna (delegirano 30.11.2026): 3 segmenta iza live ivice. |
| Q-52 | P2 | Lokalni `.mpd` koji MW servira Shaka Player-u: da li MW prepisuje originalni MPD (menja URL-ove) ili generiše sopstveni? | `I_LocalMediaStream`, `TR-SW-08` | ✅ Odluka dizajna (delegirano 30.11.2026): MW prepisuje `BaseURL` u MPD-u head-end-a. |

## E. Snimanje (PVR) i operacije nad snimcima

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-53 | P1 | Prihvatate li AD-04 (snimak kao **direktorijum** segmenata + generisani multi-Period MPD), s obzirom da `TR-SW-11` govori o „datoteci snimka”? | Struktura snimka, Copy/Cut/Delete | ✅ Odluka dizajna (delegirano 30.11.2026): AD-04 usvojen (`interfaces.md` Sek. 6). |
| Q-54 | P1 | (OQ-12) Prihvatate li AD-08 (odvojene video i audio trake, poravnati segmenti, isti `key_id` po indeksu)? | Head-end, `Stream RX`, PVR, `.keys.json` | ✅ Odluka dizajna (delegirano 30.11.2026): AD-08 usvojen. |
| Q-55 | P1 | (OQ-10) Šta radi `R` na **javnom neenkriptovanom** kanalu? | `REQ-05` vs `REQ-20` | ✅ (OQ-10) Snimanje neenkriptovanog kanala je dozvoljeno: middleware ga pre upisa šifruje XOR-128 lokalno generisanim slučajnim ključem, upisanim u `.keys.json` (`TR-SW-10`, `TR-SW-13`, `REQ-20`, `TC-50`). |
| Q-56 | P1 | Šta se snima ako korisnik tokom snimanja pređe sa zaštićenog na **javni** kanal (ili obrnuto)? | `REQ-23`, `NFR-06` | ✅ Deo snimka sa CH4 šifruje se lokalno i dobija svoj unos u `.keys.json`; A/V parametri su ujednačeni transkodiranjem (Q-113). |
| Q-57 | P2 | Format `recording_id` (UUID, vremenska oznaka, brojač)? | `.keys.json`, metapodaci | ✅ Odluka dizajna (delegirano 30.11.2026): `rec-<unix_ms>`. |
| Q-58 | P1 | Šta je `CHANNEL` u nazivu `YYYY:MM:DD_HH:MM_CHANNEL`: naziv kanala, broj ili `channel_id`? Kako se tretiraju razmaci i specijalni znakovi u nazivu? | `TR-SW-11` | ✅ Odluka dizajna (delegirano 30.11.2026): naziv kanala, razmaci → `_`, samo `[A-Za-z0-9_-]`. |
| Q-59 | P1 | **Kolizija naziva**: dva snimka u istom minutu na istom kanalu, ili korisnik u dijalogu za čuvanje/Copy unese naziv koji već postoji. Šta se dešava? | `REQ-21`, `REQ-26`, `REQ-36` | ✅ Odluka dizajna (delegirano 30.11.2026): sufiks `_2`, `_3` za podrazumevani naziv; u dijalogu poruka „Naziv već postoji”. |
| Q-60 | P1 | Šta je tačno „**interna lokacija**”: samo putanje ispod jednog korena (koji?), ili bilo koja putanja na sistemskom disku? Po čemu se prepoznaje USB/eksterni medijum (mount tačke, drugi blok uređaj)? | `REQ-27`, `TR-SW-19` | ✅ Odluka dizajna (delegirano 30.11.2026): interna = `realpath` unutar `data_root`; sve ostalo je eksterno. |
| Q-61 | P2 | U dijalozima (čuvanje, Copy, zakazivanje, podrazumevana lokacija) korisnik putanju **kuca** ili **bira** iz ponuđene liste? | UI dijalozi | ✅ Odluka dizajna (delegirano 30.11.2026): kuca se putanja relativna u odnosu na `data_root`. |
| Q-62 | P3 | Postoji li maksimalno trajanje snimka ili maksimalan broj snimaka po korisniku? | PVR | ✅ Odluka dizajna (delegirano 30.11.2026): nema limita osim 500 MB. |
| Q-63 | P2 | Koji naziv emisije ide u metapodatke snimka: emisija u trenutku početka, ili sve emisije ako se tokom snimanja promene? | `REQ-21`, `REQ-28` | ✅ Odluka dizajna (delegirano 30.11.2026): emisija u trenutku početka. |
| Q-64 | P2 | Da li se snimak koji se **trenutno snima** prikazuje u listi `P`, i da li se može pustiti, kopirati ili obrisati? | `REQ-28`–`REQ-34` | ✅ Odluka dizajna (delegirano 30.11.2026): vidi se („Snima se”), operacije nad njim → `409`. |
| Q-65 | P2 | Šta se dešava kada reprodukcija stigne do **kraja** snimka (povratak na listu, zamrznut poslednji kadar, nešto drugo)? | `REQ-32` | ✅ Odluka dizajna (delegirano 30.11.2026): povratak na listu. |
| Q-66 | P1 | Da li korisnik može da pusti snimak (`P` → Play) dok je **snimanje aktivno**? Ako da, da li snimanje i dalje teče u pozadini? | `PVR Control`, `Player & Route Manager` | ✅ Odluka dizajna (delegirano 30.11.2026): dozvoljeno; snimanje teče u pozadini. |
| Q-67 | P1 | Seek ±5 s se poravnava na granicu segmenta (`TR-SW-18`). Ako segment nije 5 s, stvarni skok će biti drugačiji. Da li je to prihvatljivo ili skok mora biti tačno 5 s? | `REQ-33`, `TC-33` | ✅ Odluka dizajna (delegirano 30.11.2026): tačno ±5 s (Shaka/MSE dekodira od I-frejma segmenta). |
| Q-68 | P2 | „Po jedan kadar na 250 ms” pri držanju `←`/`→`: koji kadar se prikazuje (prvi I-frejm segmenta, tačna pozicija)? | `REQ-33` | ✅ Odluka dizajna (delegirano 30.11.2026): kadar na ciljnoj poziciji na 250 ms. |
| Q-69 | P2 | Cut se poravnava na granicu segmenta, pa stvarno odsečeno trajanje može da odstupi od unetog. Da li je to prihvatljivo, i da li korisnik treba da vidi stvarno novo trajanje? | `REQ-37`, `REQ-38` | ✅ Odluka dizajna (delegirano 30.11.2026): zaokruženje na 2 s; prikazuje se stvarno novo trajanje. |
| Q-70 | P2 | Copy: koji je podrazumevani naziv kopije? Da li kopija dobija novi `recording_id` i istog vlasnika? | `REQ-36`, `TR-SW-21` | ✅ Odluka dizajna (delegirano 30.11.2026): `<naziv>_kopija`, novi `recording_id`, isti vlasnik. |
| Q-71 | P3 | Da li je dozvoljen Delete snimka koji se upravo reprodukuje ili snima? | `REQ-34` | ✅ Odluka dizajna (delegirano 30.11.2026): nije dozvoljeno (`409`). |
| Q-72 | P3 | Formula za „raspoložive minute” (`REQ-42`): bitrate iz MPD-a (`bandwidth`) ili izmeren tokom rada? | `TR-SW-27` | ✅ Odluka dizajna (delegirano 30.11.2026): slobodan prostor / `bandwidth` iz MPD-a. |
| Q-73 | P3 | „Zauzeta memorija po korisnicima”: da li se prikazuju imena drugih korisnika, s obzirom na izolaciju snimaka (`NFR-08`)? | `REQ-42` | ✅ Odluka dizajna (delegirano 30.11.2026): ukupno, sopstveno i „ostali” zbirno, bez imena. |

## F. Zakazano snimanje

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-74 | P2 | (OQ-04) Tačan tekst poruke o preklapanju termina i obaveštenja o propuštenom snimanju. | `REQ-43`, `REQ-47` | ✅ Odluka dizajna (delegirano 30.11.2026): tekstovi u `interfaces.md` Sek. 8. |
| Q-75 | P2 | Format unosa datuma i vremena u UI-ju i način unosa (polja sa ciframa, strelice)? | `REQ-43` | ✅ Odluka dizajna (delegirano 30.11.2026): `DD.MM.YYYY` i `HH:MM`. |
| Q-76 | P2 | Da li se upozorenje 60 s pre termina prikazuje **preko** svega (reprodukcija snimka, meni, dijalog)? | `REQ-45` | ✅ Odluka dizajna (delegirano 30.11.2026): preko svega. |
| Q-77 | P2 | Ako middleware radi, a UI (Chromium) nije pokrenut: da li se zakazano snimanje izvršava? | `REQ-46`, `REQ-47` | ✅ Odluka dizajna (delegirano 30.11.2026): MW izvršava nezavisno od UI-ja. |
| Q-78 | P2 | Termin pripada korisniku koji ga je zakazao. Šta se dešava ako je u vreme termina prijavljen **drugi** korisnik? | `REQ-46`, `NFR-08` | ✅ Odluka dizajna (delegirano 30.11.2026): ne izvršava se; propušteno za vlasnika. |

## G. Korisnički interfejs

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-79 | P1 | Rezolucija projektora na odbrani i ciljna rezolucija UI-ja? | Layout OSD-a | ✅ Strim i UI **1920×1080**. Provereno 30.11.2026: samo CH4 (4K) to ima nativno; CH1–CH3 se uvećavaju. |
| Q-80 | P2 | Postoji li vizuelni dizajn (mockup, boje, font) ili je izgled slobodan? | Web UI | ✅ Odluka dizajna (delegirano 30.11.2026): slobodan izgled, tamna tema. |
| Q-81 | P2 | Jezik i pismo UI-ja (srpski latinica, ćirilica, engleski)? Postojeće poruke u FR su na latinici. | Svi tekstovi | ✅ Odluka dizajna (delegirano 30.11.2026): srpski, latinica. |
| Q-82 | P1 | Raspored tastature (US ili srpski)? Na US tastaturi `+` zahteva `Shift`. Da li se prihvataju i `=` i numerički `+`/`-`? | `REQ-15`, KeyRouter | ✅ **Numpad** `+`/`-` (`NumpadAdd`, `NumpadSubtract`). |
| Q-83 | P2 | Login ekran: kako se prelazi između polja (`Tab`, strelice)? Da li se lozinka maskira? | `REQ-01` | ✅ Odluka dizajna (delegirano 30.11.2026): `Tab` i `↑`/`↓`; lozinka maskirana. |
| Q-84 | P1 | EPG prikaz: jedan kanal ili mreža (grid) više kanala? Koji vremenski opseg je vidljiv na ekranu? | `REQ-17`, `REQ-18` | ✅ **Mreža (grid)**. |
| Q-85 | P2 | Settings → Video: opsezi i koraci za osvetljenje i kontrast, ponuđene vrednosti za Font Size i Resolution. Kako se menja „rezolucija prozora” dok je Chromium u kiosk/fullscreen režimu? | `REQ-40` | ✅ Odluka dizajna (delegirano 30.11.2026): opsezi u `interfaces.md` Sek. 8. |
| Q-86 | P2 | Settings → Audio: šta tehnički znači izbor Mono/Stereo? Da li je „jačina” u meniju ista vrednost kao `+`/`-`? | `REQ-41` | ✅ Odluka dizajna (delegirano 30.11.2026): Mono = downmix (Web Audio); ista jačina kao numpad. |
| Q-87 | P2 | Da li se jačina zvuka i **Mute** pamte posle ponovnog pokretanja? | `REQ-15`, `REQ-16`, `TR-SW-03` | ✅ Odluka dizajna (delegirano 30.11.2026): da, u `settings.json`. |
| Q-88 | P3 | Gde se na ekranu prikazuju `● REC` i `⏸ PAUZA` i da li ostaju vidljivi preko Info Banner-a, EPG-a i menija? | `REQ-20`, `REQ-25` | ✅ Odluka dizajna (delegirano 30.11.2026): gore desno, uvek vidljivi. |
| Q-89 | P2 | Šta rade tasteri koji nisu navedeni za ekran reprodukcije snimka (`L`, `G`, `I`, `↑`/`↓`, cifre, `R`)? `REQ-20` pokriva samo `R`. | KeyRouter, `REQ-19` | ✅ Odluka dizajna (delegirano 30.11.2026): rade `SPACE`, `←`/`→`, `ESC`, numpad `+`/`-`, `M`; ostali se ignorišu. |

## H. Bezbednost

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-90 | P2 | `.keys.json` čuva `key_hex` kao čist tekst. Da li je to prihvatljivo za simulaciju ili tabelu treba dodatno zaštititi? | `TR-SW-11`, odbrana | ✅ Odluka dizajna (delegirano 30.11.2026): prihvatljivo za simulaciju. |
| Q-91 | P3 | Dešifrovani segmenti na `localhost` dostupni su i drugim lokalnim procesima (AD-02). Da li je to prihvatljivo ograničenje? | `TR-SW-08` | ✅ Odluka dizajna (delegirano 30.11.2026): prihvatljivo (samo `127.0.0.1`). |
| Q-92 | P2 | U kom direktorijumu se čuva fajl tokena? | `TR-SW-01` | ✅ Odluka dizajna (delegirano 30.11.2026): `<data_root>/state/session.token`. |

## I. Okruženje, alati i rad tima

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-93 | P1 | (OQ-11) Tačne verzije Chromium/Chrome-a i Shaka Player-a, kao i CMake-a i GCC-a? | Build, reproduktivnost | ✅ **Ubuntu 24.04**; GCC i CMake iz Ubuntu repozitorijuma (GCC 13, CMake 3.28). Verzija Shaka Player-a se fiksira pri postavljanju projekta. |
| Q-94 | P1 | Koji računar se koristi na odbrani (hardver, GPU, podrška za VA-API dekodiranje)? | Performanse, lipsync | ⏳ Ubuntu 24.04; hardver još nije naveden. |
| Q-95 | P1 | Podela modula po članovima tima (head-end/server, middleware, Web UI, testovi)? | Plan rada | ✅ Definisano u `specification/workflow_and_team_division.md` (Sek. 3.2): Duško (arhitektura, UML, kod, ABR, zakazivanje), Siniša (rana specifikacija, TR-SW, izrada/revizija 21 dijagrama, `yt_dl.py`, testovi, finalna sinhronizacija), Nikola (repozitorijum, okruženje, pretpostavke, atomizacija dokumentacije, testiranje, workflow). |
| Q-96 | P1 | Struktura repozitorijuma za kod (npr. odvojeni folderi za server, middleware i Web UI) i Git tok (grane, gde se integriše)? | Repo | ✅ Definisano u `README.md` i `specification/workflow_and_team_division.md` (Sek. 4): direktorijumi `headend/`, `middleware/`, `web/`, `config/`, `assets/`, `scripts/`, `tests/`, `specification/`, `AI_CONTEXT/`; rad po granama članova (`dusko_grana`, `dusko_ABR`, `sinisa_grana`, `nikola_grana`) sa integracijom u `main`. |
| Q-97 | P3 | Da li ažuriramo zastareli `README.md` i popunjavamo prazan `specification/assumptions.md`? | Dokumentacija | ✅ Odluka dizajna (delegirano 30.11.2026): posle prve radne verzije. |
| Q-98 | P2 | Gde i u kom obliku se čuvaju dokazi testova (screenshotovi, logovi, `ffprobe` izlaz)? | `test_specification.md` | ✅ Odluka dizajna (delegirano 30.11.2026): `tests/evidence/TC-xx/`. |

## J. Nova pitanja iz odgovora na Q-01, Q-02 i Q-27 (30.11.2026)

Činjenice dobijene proverom javnih HLS adresa 30.11.2026:
- `MEDIA-PUB-1` – `MEDIA-PUB-4` vraćaju HTTP 200, a `uplynk` adresa vraća **404**.
- Sva četiri radna toka su **VOD** (`#EXT-X-ENDLIST`), traju 1–3 min i imaju **MPEG-TS** segmente od 4–10 s.
- `MEDIA-PUB-1` i `MEDIA-PUB-2` imaju WebVTT titlove.
- Manifesti šalju `Access-Control-Allow-Origin: *`.

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-99 | P1 | Koji HLS plejer koristimo u pregledaču (npr. `hls.js`, nativna HLS podrška pregledača, nešto drugo)? Segmenti su MPEG-TS, pa izabrano rešenje mora da ih reprodukuje na ciljnom Chromium-u (proveriti na Q-93 verziji). | Web UI, `TR-SW.md` Sek. 4 | ✅ **Shaka Player** (Q-109). |
| Q-100 | P1 | Putanja javnog HLS toka: preuzima ga **middleware** (`Stream RX` u *pass-through* režimu, kako sada kaže `TR-SW-06`, uz parser `.m3u8`), ili ga **pregledač** preuzima direktno sa CDN-a? | `TR-SW-05`, `TR-SW-06`, `TR-SW-08`, DF-1, odvajanje Data/C&C | ✅ I neenkriptovani tok ide **kroz middleware** (`Stream RX` → `I_LocalMediaStream`, *pass-through*), radi lakšeg snimanja. |
| Q-101 | P1 | Javni tokovi su VOD od 1–3 min. Šta se dešava kada se kanal „završi” na Live TV-u (ponavljanje od početka, „No Signal”, nešto drugo)? | Live TV, `REQ-05`, `REQ-06` | ✅ Kanal po završetku **kreće ispočetka**; petlju izvodi head-end (Q-109). |
| Q-102 | P2 | `uplynk` adresa vraća 404. Zamenjujemo je drugom adresom ili izbacujemo? | Lista kanala, `TC-05` | ✅ Koriste se samo 4 radna izvora; `uplynk` se izbacuje. |
| Q-103 | P1 | Ko definiše javne kanale u listi `GET SERVICES` (naziv, broj kanala) i da li OTT MW server za njih daje i EPG? | `REQ-10`, `REQ-14`, `REQ-17` | ✅ Kanali su CH1–CH4 iz 4 poslata izvora (Q-111). Head-end ih priprema lokalno (Q-110), CH1–CH3 kriptuje, CH4 ostavlja nekriptovan, održava EPG (Q-115) i šalje ih. |
| Q-104 | P2 | `MEDIA-PUB-1` i `MEDIA-PUB-2` imaju titlove, a u `MEDIA-PUB-2` je francuski `DEFAULT=YES`. Prikazuju se, isključuju ili ignorišu? Titlovi nisu u zahtevima. | HLS plejer, UI | ✅ Titlova nema: ne prikazuju se i nisu podržani. |
| Q-105 | P2 | Javni tokovi imaju više kvaliteta (do 1080p). Kvalitet bira plejer automatski (ABR) ili je fiksan? `REQ-40` kaže da Settings ne menja kvalitet streama. | HLS plejer | ✅ Posledica Q-113: svi kanali su transkodovani na jedan profil 1280×720, pa nema izbora kvaliteta. |
| Q-106 | P1 | Funkcija „pošalji pogrešan ključ” na head-end-u: kako se aktivira (REST poziv, komanda u konzoli, taster), za koji kanal, šta je tačno pogrešno (bajtovi ključa u `GET CHANNEL KEY` ili segmenti šifrovani drugim ključem od najavljenog), i koliko dugo traje (jedan zahtev ili dok se ne isključi)? | Head-end, demo | ✅ Admin opcija na head-end-u koja, dok je aktivna, na `GET CHANNEL KEY` vraća pogrešan ključ (detalji: Q-117). |
| Q-107 | P1 | Šta klijent radi kada dobije pogrešan ključ: da li Live putanja proverava rezultat dešifrovanja (kao `TR-SW-17` za snimke)? Koliko puta ponovo traži ključ, šta prikazuje korisniku i da li to utiče na aktivno snimanje? | `TR-SW-06`, `TR-SW-07`, `REQ-04`, demo | ✅ Prikazuje se **"No Signal"**; oporavak i snimanje: Q-116. |
| Q-108 | P2 | Pošto server vraća samo trenutni ključ: posle prekida mreže, segmenti sa starim `key_id` više ne mogu da se dešifruju niti upišu u tabelu ključeva. Da li klijent tada preskače na live ivicu (odbacuje te segmente), i šta se u tom slučaju upisuje u snimak? | `TR-SW-07`, `TR-SW-13`, DF-1, DF-2 | ✅ Signal uvek ide **live**: kada se poslednji pristigli segment ispravno dešifruje, nastavlja se od njega; prethodni nedešifrovani segmenti se preskaču. |

## K. Nova pitanja iz odgovora na Q-27, Q-100, Q-101, Q-103, Q-106 i Q-107 (30.11.2026)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-109 | P1 | U kom formatu head-end **isporučuje** 4 kanala prijemniku: kao HLS sa MPEG-TS segmentima (kao izvori), ili ih prepakuje u MPEG-DASH fMP4? Koji kanal je onda DASH, a koji HLS (Q-01 kaže „DASH za lokalne zaštićene, HLS za javne”)? Da li ponavljanje VOD-a (Q-101) izvodi head-end ili prijemnik? | Head-end, `Stream RX`, plejer, XOR (Q-24), snimak (AD-04) | ✅ Svi kanali sa head-end-a (CH1–CH4 i dodatni lokalni) idu kao **MPEG-DASH** (fMP4). Web UI koristi **Shaka Player** (DASH i HLS). Petlju izvodi **head-end** (klizni live manifest, indeks segmenta modulo broj segmenata). |
| Q-110 | P1 | Da li head-end izvore preuzima sa interneta **pri svakom zahtevu** (proxy), ili ih **jednom preuzme** i dalje služi lokalno? Na demonstraciji se prekida mreža (Q-09) — da li sme da „nestane” i izvor? | Head-end, demo | ✅ **Revidirano:** sve ide kroz head-end. 4 kanala se pripremaju **jednokratno lokalno na disku head-end-a**, pa demo i prekid mreže ne zavise od interneta. Opciono: dodatni pass-through kanal preko internet URL-a. |
| Q-111 | P1 | Koji od 4 izvora (`MEDIA-PUB-1`–`4`) ostaje **nekriptovan**? | Head-end, `TC-05`, `TC-50` | ✅ CH1 = Kaltura 1, CH2 = Kaltura 2, CH3 = Longtailvideo — kriptovani; **CH4 = Vodobox — nekriptovan**. |
| Q-112 | P1 | Da li i dalje postoje lokalni `FFmpeg` kanali `MEDIA-CH1`/`MEDIA-CH2` iz test plana (1280×720, 25 fps, GOP 2 s), ili su kanali isključivo 4 izvora iz Q-103? | Test plan, `TC-23`, head-end | ✅ **Revidirano:** 4 pripremljena kanala zamenjuju `MEDIA-CH1`/`CH2`/`MEDIA-PUB` u test planu (v1.6: `CH1`–`CH4`). Head-end učitava listu iz **`channels.json`**. |
| Q-113 | P1 | Izvori imaju različite rezolucije (144p–1080p) i trajanja segmenata (4–10 s), a `TR-SW-13` traži ujednačene A/V parametre da bi promena kanala tokom snimanja dala neprekidan snimak. Da li head-end transkodira izvore na zajednički profil (koji)? | `REQ-23`, `TR-SW-13`, `TC-23`, Q-21 | ✅ Jednokratno offline transkodiranje `FFmpeg` skriptom: **1280×720, 25 fps, H.264 Main, zatvoreni GOP 2 s, AAC-LC 48 kHz stereo, segmenti 2 s**. |
| Q-114 | P1 | Lokalni ključ pri snimanju neenkriptovanog kanala: generiše se jednom po snimku, pri svakom ulasku na taj kanal tokom snimanja, ili periodično? Koji `key_id` se upisuje u `.keys.json`, s obzirom da `0` označava neenkriptovan kanal? Kojim izvorom slučajnosti (npr. `/dev/urandom`)? | `TR-SW-10`, `TR-SW-13`, `.keys.json` | ✅ Jedan slučajan 16 B ključ **po neprekidnom bloku** snimanja CH4 (start, prelazak na CH4, nastavak posle pauze). `key_id` je `int32_t`: `> 0` head-end, `0` nekriptovano, **negativni** (`-1`, `-2`, …) lokalni PVR ključevi. Opseg brojanja: Q-122. |
| Q-115 | P2 | EPG za kanale čiji se izvor od 1–3 min ponavlja: da li je jedna „emisija” jedan krug izvora, ili head-end ima izmišljen raspored nezavisan od sadržaja? | Head-end, `REQ-14`, `REQ-17` | ✅ Head-end dinamički generiše EPG vezan za sistemsko vreme, u **blokovima od 15 min**, za sve kanale. |
| Q-116 | P1 | Posle **isključivanja** opcije „pogrešan ključ”: da li se prijemnik sam oporavlja (sledeći `GET CHANNEL KEY` vraća ispravan ključ i „No Signal” nestaje), i koliko često ponovo traži ključ dok je „No Signal”? Šta se za to vreme dešava sa aktivnim snimanjem (segmenti se i dalje upisuju sa pogrešnim ključem u tabeli, ili se snimanje pauzira/zaustavlja)? | `TR-SW-07`, `TR-SW-13`, `TC-49`, Q-35 | ✅ Prijemnik se sam oporavlja: dok je „No Signal”, **na 2 s** ponovo zove `GET CHANNEL KEY`. Snimanje: nevalidni segmenti i pogrešan ključ se ne upisuju (prekid u snimku); posle ispravnog ključa snimanje nastavlja u isti snimak uz novi unos (`TR-SW-07`, `TC-49`). |
| Q-117 | P2 | Kako se na head-end-u uključuje i isključuje opcija „pogrešan ključ” (REST poziv, komanda u konzoli, fajl, taster)? Važi li za sve kanale ili za izabrani? Da li se pogrešan vraća samo trenutni, samo sledeći ili oba ključa? | Head-end, demo, `TC-49` | ✅ `POST /admin/corrupt-key` sa telom `{"enabled": true ili false, "channel_id": "ch1"}`; `channel_id` je opcioni (bez njega važi za sve kriptovane kanale); kvari **oba** ključa (trenutni i sledeći). |

## L. Nova pitanja iz odgovora na Q-110 (30.11.2026)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-118 | P1 | HLS se sada koristi samo **na ulazu head-end-a**; prijemnik (naš proizvod) prima i reprodukuje isključivo MPEG-DASH. Da li to zadovoljava zahtev zadatka „lokalni HLS server i javno dostupni HLS/MPEG-DASH streamovi”, ili prijemnik mora i sam da reprodukuje bar jedan HLS tok? | Q-01, odbrana, Web UI | ✅ Odluka dizajna (delegirano 30.11.2026): smatramo dovoljnim; preporuka: potvrditi na konsultacijama. |
| Q-119 | P2 | Kada se internet head-end-a vrati: da li prijemnik automatski nastavlja reprodukciju i sklanja „No Signal” (kao `REQ-06` za mrežu prijemnika)? | `TC-06` korak 3, `TR-SW-07` | ✅ Odluka dizajna (delegirano 30.11.2026): da, isti mehanizam od 0,5 s. |
| Q-120 | P1 | Prepakivanje HLS → DASH na head-end-u: samo promena kontejnera (MPEG-TS → fMP4, bez ponovnog kodiranja) ili transkodiranje? Ovo je povezano sa Q-113 (ujednačeni A/V parametri) i Q-21 (trajanje segmenta), jer prepakovani segmenti nasleđuju trajanje izvora (4–10 s). | Head-end, seek ±5 s, Cut, `TR-SW-13` | ✅ Transkodiranje, jednokratno offline pri pripremi medija (Q-113). |

## M. Nova pitanja iz odgovora na Q-112 (30.11.2026)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-121 | P2 | Sa 4 kanala ne mogu se proveriti delovi zahteva koji traže drugačiji broj kanala: centrirana lista sa 7 stavki (`REQ-11`, zahteva ≥ 7 kanala, `TC-11` slučaj a) i lista sa 1 kanalom (`REQ-08`, `TC-08` slučaj b). Da li za te testove pravimo posebnu test konfiguraciju kanala (van demo-a), ili ostaju sa statusom „nije moguće proveriti”? | `TC-08`, `TC-11`, `REQ-08`, `REQ-11` | ✅ Odluka dizajna (delegirano 30.11.2026): `channels.test.json` sa 10 kanala. |

## N. Nova pitanja iz odgovora na Q-109–Q-117 (30.11.2026)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-122 | P2 | Negativni `key_id` lokalnih PVR ključeva (`-1`, `-2`, …): broje se **u okviru jednog snimka** (svaki `.keys.json` kreće od `-1`) ili **globalno** na uređaju? Šta se dešava pri `Copy` i `Cut`? | `TR-SW-10`, `TR-SW-21`, `TR-SW-22` | ✅ Odluka dizajna (delegirano 30.11.2026): po snimku; Copy klonira, Cut zadržava. |

## O. Prioritetni skup: pitanja neophodna za dijagrame i demo program (30.11.2026)

Od 91 otvorenog pitanja, za **UML sekvence, dijagram stanja i demo program** potrebna su samo pitanja ispod. Ostala (detalji podešavanja, proširenja, dokumentacija) mogu da sačekaju.

| Za šta | Pitanja |
| :--- | :--- |
| **Sekvence: head-end / OTT MW API** | Q-10, Q-11, Q-12, Q-13, Q-15, Q-17, Q-28, Q-30 |
| **Sekvence: UI ↔ middleware** | Q-44, Q-45, Q-46, Q-34, Q-128, Q-129 |
| **Sekvence i stanja: prekid mreže** | Q-33, Q-35, Q-37, Q-38, Q-108 |
| **Sekvence i stanja: snimanje i reprodukcija** | Q-53, Q-54, Q-64, Q-65, Q-66, Q-67, Q-89, Q-122, Q-127 |
| **Head-end implementacija** | Q-05, Q-07, Q-22, Q-23, Q-24, Q-25, Q-26, Q-128, Q-130, Q-131, Q-132 |
| **Demo scenario** | Q-03, Q-04, Q-08, Q-09, Q-58, Q-59, Q-60, Q-118 |
| **Okruženje i tim** | Q-42, Q-43, Q-47, Q-49, Q-79, Q-82, Q-84, Q-93, Q-94, Q-95, Q-96 |

## P. Nova pitanja iz odgovora od 30.11.2026 (Q-35, Q-38, Q-79)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-123 | P1 | Kontradikcija: Q-113 kaže da head-end transkoduje kanale na **1280×720**, a Q-79 da strim sa head-end-a stiže u **1080p**. Koji profil važi: 1280×720 ili 1920×1080? | `TR-SW.md` 3.1, priprema medija, `TC-23` | ✅ **1920×1080** (Q-79). |
| Q-124 | P1 | Kontradikcija: kod **prekida mreže** snimak beleži „No Signal” sa `key_id = 0` (Q-35), a kod **pogrešnog ključa**, koji takođe prikazuje „No Signal”, u snimku ostaje praznina (Q-116). Da li ova dva slučaja ostaju različita, ili i pogrešan ključ upisuje „No Signal” sa `key_id = 0`? | `TR-SW-07`, `TR-SW-13`, `TC-06`, `TC-49` | ✅ Svaki „No Signal” (bilo koji razlog) → u snimak se upisuje „SIGNAL LOST” sa `key_id = 0`. |
| Q-125 | P1 | Odakle middleware dobija **video „No Signal”** koji upisuje u snimak? Npr. unapred pripremljeni segmenti od 2 s u istom profilu kao kanali, sa tišinom u audiju. Ko ih pravi? | PVR, priprema medija | ✅ Odluka dizajna (delegirano 30.11.2026): pripremljeni „SIGNAL LOST” segment (`scripts/make_signal_lost.sh`), upisuje se uz prepravku `tfdt` — `interfaces.md` Sek. 5.1. |
| Q-126 | P2 | Lista kanala na disku važi 30 min: da li se, kao EPG, **osvežava na svakih 30 min** dok ima mreže? Šta se prikazuje ako se prijemnik pokrene bez mreže **posle** isteka 30 min? | `TR-SW-02`, `TC-02` | ✅ Bez mreže se lista ne može ni preuzeti; posle isteka keša → „No Signal”. |

## Q. Odluke iz implementacije (01–02.12.2026)

| ID | P | Pitanje | Zašto je bitno / gde utiče | Odgovor |
| :--- | :--- | :--- | :--- | :--- |
| Q-127 | P2 | Da li korisnik posle zaustavljanja snimanja može da **odbaci** snimak direktno iz dijaloga za čuvanje, umesto da ga briše naknadno iz liste snimaka? Do sada je `REQ-26` naglašavao da odustajanje (`ESC`) nikad ne gubi snimak. | `REQ-35`, `UC-04`, `US-10`, `TR-SW-22`, `TC-26`, `uml_sequence_full`, `state_system_lifecycle` | ✅ **Da.** Dijalog ima dugmad `Sačuvaj` i `Odustani`. `Odustani` traži potvrdu (`ENTER` = trajno brisanje snimka, metapodataka i `.keys.json` preko istog `DELETE /api/recordings/{id}` kao `Delete`; `ESC` = povratak u dijalog). `ESC` u samom dijalogu i dalje čuva snimak pod podrazumevanim nazivom. |
| Q-128 | P2 | Sme li head-end da dobija nove kanale **tokom rada** i kako prijemnik saznaje za njih? Alat `scripts/yt_dl.py` (grana `sinisa_grana`) posle dodavanja poziva `POST /admin/reload` na head-end-u i `POST /api/channels/refresh` na prijemniku, tj. lokalni API namenjen Web UI-ju. | Head-end, `I_WebControlAPI`, `REQ-72`, `TR-SW-14`, `uml_sequence_full` | ✅ **Da** (proširenje, `REQ-72`, `UC-09`). Za demo se prihvata da alat head-end-a direktno pozove `refresh` na prijemniku (isti računar, `127.0.0.1`); u stvarnom sistemu prijemnik bi listu osvežavao sam. Ako poziv ne uspe, prijemnik kanal dobija pri sledećem `GET /api/channels` (Q-129). |
| Q-129 | P2 | Da li `GET /api/channels` vraća listu iz memorije middleware-a ili je pri svakom pozivu ponovo preuzima sa head-end-a? | `TR-SW-04`, `uml_sequence_full`, `interfaces.md` Sek. 4 | ✅ Dok je korisnik prijavljen, **svaki poziv ponovo preuzima listu** (`GET SERVICES`) i ažurira keš; pri mrežnoj grešci vraća keš, a pri `401` sesija je nevažeća (kao `TR-SW-03`). UI je poziva samo pri ulasku u Live TV. |
| Q-130 | P1 | Alat je dozvoljavao kanale od **720p ili 1080p**, a Q-123 i `TR-SW-19` traže isti profil svih kanala (snimak se nastavlja pri promeni kanala; manifest snimka pretpostavlja 1920×1080). Koja rezolucija važi za dodate kanale? | `yt_dl.py`, `TR-SW-19`, `TR-SW-47`, `TR-SW-50`, `REQ-29`, PVR manifest | ✅ **Revidirano 02.12.2026:** uvedeno je *adaptive streaming* (`ABR`) — svaki kanal ima lestvicu `v1080`/`v720`/`v540`/`v360` (isti fps, GOP i odnos stranica, poravnati segmenti), opcija `--res` ne postoji, a snimanje pri promeni kvaliteta je rešeno novim Periodom (Q-132). (Prvobitni odgovor 01.12.2026: fiksnih 1920×1080.) |
| Q-131 | P2 | Da li kanali dodati alatom ulaze u zajednički `headend/channels.json` u git-u, iako njihovi mediji (`headend/media/`) nisu u git-u? | `channels.json`, demo, `TC-08`, `TC-11` | ✅ **Ne.** Zajednički `channels.json` sadrži samo CH1–CH4; dodati kanali su lokalni za računar head-end-a (kanali `ch5` i `ch6` sa `sinisa_grana` su uklonjeni iz zajedničkog fajla). |
| Q-132 | P2 | Kako radi *adaptive streaming* sa strane korisnika: ko bira kvalitet, šta znači ručni izbor, gde se bira, šta se snima i kako korisnik saznaje za promenu? | `REQ-14`, `REQ-55`, `REQ-73`–`REQ-76`, `TR-SW-05`, `TR-SW-19`, `TR-SW-47`–`TR-SW-50`, `TC-52`–`TC-54` | ✅ (02.12.2026) **Kvalitet bira middleware** (`AbrController` meri stvarnu mrežu; Shaka ima `abr.enabled=false` i prati MW). Kvalitet **odmah pada** kad mreža oslabi, a **raste postepeno** (3 stabilna segmenta). **Ručni izbor = gornja granica** (ispod nje važi automatika). Bira se u `Settings → Video → Kvalitet slike` (`Auto`/`1080p`/`720p`/`540p`/`360p`), koja **zamenjuje „Rezoluciju prozora”** — time je zamenjena ranija zabrana da opcija u `Video` ne menja kvalitet streama. **Snima se ono što se gleda**: promena kvaliteta otvara novi Period (`video_rep`, `width`, `height`, `bandwidth`). Kvalitet se vidi u **Info Banner-u**, a pri padu zbog mreže na dnu ekrana se na 3 s prikazuje „Loša internet konekcija, kvalitet prikaza smanjen”. |
| Q-133 | P2 | Može li korisnik pred kraj zakazanog snimanja da ga produži (npr. utakmica ode u produžetke), kako unosi novo vreme i šta ako se produženje preklopi sa sledećim zakazanim snimanjem? | `REQ-65`, `UC-05`, `TR-SW-35`, `TR-SW-46`, `SEQ-6`, `TC-55` | ✅ (02.12.2026) **Da.** 60 s pre kraja dijalog „Zakazano snimanje ističe za minut” sa odbrojavanjem; izbor **`+15` / `+30` / `+60 min`** ili **tačno vreme `HH:MM`**; `ENTER` produžava (`POST /api/schedule/{id}/extend`, upozorenje se ponavlja pred novi kraj, pa se može produžavati više puta), `ESC` ili isteklo odbrojavanje = kraj u zakazano vreme. **Preklapanje** sa sledećim zakazanim terminom se **odbija uz poruku** (`400 SCHEDULE_INVALID`, isto pravilo kao pri zakazivanju). Upozorenje se ne prikazuje ako je korisnik zakazani snimak već ručno zaustavio. **Dopuna 02.12.2026:** produženje je moguće i **bilo kada tokom snimanja** iz *Zakazana snimanja* (termin `● snima se` → `ENTER` otvara `ExtendDialog` u režimu `manual` bez odbrojavanja), bez čekanja poslednjeg minuta. |
| Q-134 | P1 | Zakazivanje za sutra i preko ponoći: forma je prihvatala samo datum tačno u obliku `DD.MM.YYYY` (bez tačke na kraju), a kraj je uvek računala u istom danu kao početak, pa `23:00`–`01:00` nije moglo da se zakaže. Kako treba? | `REQ-62`, `REQ-63`, `UC-05`, `TR-SW-34`, `TC-43`, Web UI forma | ✅ (02.12.2026) Datum se prihvata kao `DD.MM.YYYY`, `DD.MM.YYYY.`, `D.M.` / `D.M` (tekuća godina; već prošao dan → sledeća) i `danas` / `sutra`. **Kraj pre početka (na satu) = sledeći dan**; isti početak i kraj se odbija („Kraj mora biti posle početka”). Potvrda i lista prikazuju datum kraja kada je sledećeg dana (`DD.MM. HH:MM – DD.MM. HH:MM`). Middleware nije menjan — već je čuvao pune ISO datume. |
| Q-135 | P2 | Da li korisnik dobija upozorenje pre nego što se snimanje zaustavi zbog prostora (prag 500 MB, `REQ-31`)? | `REQ-31`, `TR-SW-21`, `TR-SW-31`, `NFR-13`, `TC-24`, `interfaces.md` | ✅ (02.12.2026) Da: kada **oprezna procena** preostalog snimanja (ista kao *Slobodna memorija ~min* u Podešavanjima, računata za 1080p preko `freeMb - minFreeMb`) tokom snimanja padne **ispod 60 min**, jednom po snimku emituje se SSE `REC_SPACE_LOW` i UI 6 s prikazuje „Malo prostora za snimanje: ostalo još oko N min”; snimanje se nastavlja. Prag se menja u `config/receiver.json` (`storage.warn_free_minutes`). Napomena: zakazano snimanje pri `< 500 MB` ne šalje poseban toast pri startu, a produženje termina ne proverava ponovo prostor. |

# Pretpostavke projekta O03

| Stavka | Vrednost |
| :--- | :--- |
| Projekat | O03 — Broadband OTT TV prijemnik: zaštićeno snimanje (Grupa 7) |
| Datum | 02.12.2026 |
| Odnosi se na | Finalnu v1.1 verziju koda (`headend/`, `middleware/`, `web/`, `scripts/`, `tests/` — usklađenu sa `dusko_ABR`) |
| Status | Pretpostavke implementacije usklađene sa konačnim kodom i odlukama `Q-01`–`Q-135` |

Odluke koje je tim već doneo nalaze se u `open-questions.md`, `interfaces.md` (Sek. 8 i 9) i `architecture_design.md` (AD-01..AD-08) i ovde se ne ponavljaju. Ovaj dokument sadrži samo ono što je **dodatno pretpostavljeno** tokom pisanja koda. Oznaka **[!]** znači da je pretpostavka važna za demo ili odbranu i da je treba proveriti prvu.

## 1. Okruženje i pokretanje

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-01 | Razvoj i testiranje su rađeni na Ubuntu **26.04** (GCC 15). Prevođenje na Ubuntu 24.04 (GCC 13) **nije proveravano**; kod koristi samo C++17 i apt pakete (`libcpp-httplib-dev`, `libcurl4-openssl-dev`, `nlohmann-json3-dev`, `libgtest-dev`, `libssl-dev`). **[!]** | `middleware/CMakeLists.txt` |
| A-02 | Pregledač je instalirani **Google Chrome** (`/usr/bin/google-chrome`); `run_demo.sh` pada na `chromium` ako Chrome ne postoji. Chrome se pokreće sa **odvojenim profilom** (`~/.local/share/o03-receiver/run/chrome-profile`) da ne dira lični profil. | `scripts/run_demo.sh` |
| A-03 | Shaka Player **5.3.6** je smešten lokalno u `web/vendor/` (bez CDN-a), tako da UI radi i bez interneta. | `web/vendor/` |
| A-04 | Logovi servisa idu u `~/.local/share/o03-receiver/logs/headend.log` i `middleware.log` (stdout). | `scripts/run_demo.sh` |
| A-05 | `run_demo.sh` pri prvom pokretanju sam priprema medije, pravi SIGNAL LOST segment i prevodi middleware ako je izvorni kod noviji od binarnog fajla. | `scripts/run_demo.sh` |

## 2. Head-end (simulacija)

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-10 | Head-end je napisan u **Python-u, samo standardna biblioteka** (`ThreadingHTTPServer`), bez dodatnih paketa. Za razvoj i demo koristi se lokalni simulirani servis kada zvanični OTT Middleware ili laboratorijski server nisu dostupni; to ne potvrđuje da stvarni servis ima identičan API. | `headend/headend.py` |
| A-11 | Mediji se pripremaju **unapred** (`scripts/prepare_media.py`): iz svakog HLS izvora uzima se najbolja varijanta, niži izvori se uvećavaju do vrha lestvice a 4K se spušta, pa se generiše zajednička **ABR lestvica** (`v1080` `1920×1080`, `v720` `1280×720`, `v540` `960×540`, `v360` `640×360`, `25 fps`, H.264 Main, zatvoreni GOP `2 s`, AAC-LC `48 kHz` stereo, `Q-130`, `Q-132`). Dodatni kanali tokom rada (`scripts/yt_dl.py`) koriste istu lestvicu i ostaju lokalni (`Q-131`). Dužina petlje je CH1 `100 s`, CH2 `60 s`, CH3 `180 s`, CH4 `140 s`. **[!]** | `scripts/prepare_media.py`, `scripts/yt_dl.py` |
| A-12 | Live se simulira **beskonačnom petljom** pripremljenih segmenata: segment `n` = fajl `n mod N`, uz pomeren `tfdt`. Svi kanali počinju u trenutku pokretanja head-end-a (`availabilityStartTime`). | `headend/headend.py` |
| A-13 | Head-end drži prozor od **30 segmenata** (60 s). Zahtevi izvan prozora `[ivica − 30, ivica]` dobijaju `404`. | `headend/headend_config.json` |
| A-14 | Rotacija ključa je podesiva preko `rotation_segments`; demo koristi **8 segmenata (16 s)**: `key_id = n // 8 + 1`. To omogućava ponovljivu proveru promene ključa u testovima. „Trenutni” ključ je ključ segmenta koji klijent sada gleda (ivica − 3), a „budući” je sledeći. | `headend/headend.py`, `headend/headend_config.json` |
| A-15 | XOR-128 pokriva **sve bajtove segmenta** (uključujući `styp`/`moof`). Ključ kreće ispočetka na bajtu 0 svakog segmenta. Init segmenti (`init-*.mp4`) se **ne kriptuju**. | `headend/headend.py` |
| A-16 | EPG se generiše deterministički: blokovi od 15 min za 24 h, sa izmišljenim naslovima (Vesti, Film, Kviz …) koji su različito raspoređeni po kanalu. | `headend/headend.py`, `headend_config.json` |
| A-17 | Korisnici head-end-a su `user_a / pass_a` i `user_b / pass_b` (`headend/users.json`). Novi korisnik se dodaje sa `headend/add_user.py`. Token je deterministički HMAC-SHA256 (Q-12). | `headend/users.json` |
| A-18 | Simulacije su admin rute bez autentifikacije, dostupne samo na `127.0.0.1`: `POST /admin/corrupt-key` (pogrešan **i** trenutni i budući ključ), `POST /admin/outage` (svi zahtevi → `503`), `POST /admin/bandwidth` (`LinkShaper`, `Q-132`), `POST /admin/reload` (`Q-128`) i `GET /admin/status`. | `headend/headend.py` |
| A-19 | Lokalni head-end implementira testni API za prijavu, listu kanala, EPG, ključeve i DASH medije. Strukture zahteva i odgovora opisane su lokalnim interfejsom; ne pretpostavlja se da ih zvanični OTT servis koristi bez prilagođavanja. Integracija sa stvarnim servisom zahteva potvrdu njegovog ugovora i odgovarajuće integracione testove. | `headend/headend.py`, `specification/interfaces.md` |

## 3. Middleware (C++)

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-20 | Postoji **jedan proces** sa dva HTTP servera: `8090` (Web UI, REST, SSE) i `8091` (lokalni DASH za Shaka). Oba slušaju samo na `127.0.0.1`. | `main.cpp` |
| A-21 | Svaki zap otvara **novu sesiju** sa sopstvenom niti; stara sesija se gasi. Ključevi se ne keširaju između zapova (odluka tima). | `mw/live_receiver.cpp` |
| A-22 | Segmenti se dekriptuju **na zahtev pregledača**, uz keš poslednjih `40` segmenata indeksiran po `(n, rep)`. `AbrController` bira kvalitet (sa `2,5 s` timeout-om iznad najnižeg kvaliteta), `firstNumber = max(0, n)` sprečava negativne indekse pri hladnom startu (`21c8031`), a `:8091` čeka do `1,5 s` samo na segment koji radna nit tek preuzima. | `mw/live_receiver.cpp`, `mw/abr_controller.cpp` |
| A-23 | Pogrešan ključ se prepoznaje po potpisu: posle dekripcije segment mora početi sa `styp`/`moof`, a sadržati `mdat`. Ako ne prođe, MW traži nov par ključeva svakih 2 s. Kada **poslednji** pristigli segment ponovo prođe proveru, Live se nastavlja od ivice (Q-108). | `mw/live_receiver.cpp`, `util/mp4.cpp` |
| A-24 | „No Signal” zbog mreže se javlja posle **5 s** bez uspešnog segmenta (`signal_lost_after`), sa ponovnim pokušajem na 500 ms. | `config/receiver.json` |
| A-25 | Podešavanja (jačina zvuka, video, audio, podrazumevana lokacija, poslednji kanal) su **zajednička za uređaj**, a ne po korisniku. **[!]** | `mw/setup.cpp` |
| A-26 | Pri odjavi tokom snimanja, snimanje se **zaustavlja i čuva** pod podrazumevanim nazivom, bez dijaloga. Pre odjave UI prikazuje potvrdu sa tom informacijom. | `mw/receiver.cpp`, `web/js/screens/settings.js` |
| A-27 | Kada head-end nije dostupan pri pokretanju, korisnik ostaje prijavljen sa sačuvanim tokenom, a Live prikazuje „No Signal”. Snimci se mogu gledati offline. | `mw/receiver.cpp` |

## 4. Snimanje i zaštita (PVR)

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-30 | Snimak je **direktorijum** `data_root/<lokacija>/<naziv>/`. Sadrži `recording.json` (metapodaci, periodi sa `video_rep`, `width`, `height`, `bandwidth`) i `pNNN/{init-video.mp4, init-audio.mp4, video/NNNNNN.m4s, audio/NNNNNN.m4s}`. Novi period počinje pri promeni kanala, promeni ABR kvaliteta (`Q-132`), posle pauze, pri SIGNAL LOST-u i posle povratka signala. | `mw/pvr_control.cpp` |
| A-31 | Podrazumevani naziv je `YYYY:MM:DD_HH:MM_<Kanal>`. Razmaci i specijalni znakovi se zamenjuju sa `_`; dvotačke ostaju jer ih Linux dozvoljava u imenima fajlova. | `mw/pvr_control.cpp` |
| A-32 | Na disku ostaju **originalni šifrovani bajtovi sa head-end-a**: MW ih ne dešifruje i ponovo ne šifruje. U `sys_mem/keys/<id>.keys.json` se upisuje `key_id` i ključ za opseg segmenata. `sys_mem` je softverska simulacija zaštićenog dela memorije kroz izolovan direktorijum i kontrolisani pristup preko `SystemCryptoPAL`; ne predstavlja hardverski bezbednosni modul, fizički zaštićenu memoriju niti komercijalni DRM. | `pal/system_crypto_pal.cpp` |
| A-33 | Snimci nekriptovanog CH4 se šifruju **lokalno generisanim slučajnim ključem**. Za svaki neprekidni blok (posle pauze, promene kanala ili prekida) pravi se nov ključ sa negativnim `key_id` (−1, −2, …). | `pal/system_crypto_pal.cpp` |
| A-34 | SIGNAL LOST segment je unapred napravljen klip od 2 s (`assets/signal_lost/`). U snimku se ponavlja svake 2 s dok nema signala, sa prepisanim `tfdt`, i upisuje se sa `key_id 0`. Ključ 0 je 16 nultih bajtova, pa je slate na disku praktično **nešifrovan** — on i ne nosi zaštićen sadržaj. **[!]** | `mw/pvr_control.cpp` |
| A-35 | Pauza snimanja ne upisuje ništa. Nastavak otvara novi period, pa reprodukcija ide bez praznine: pauzirani deo jednostavno ne postoji u snimku. | `mw/pvr_control.cpp` |
| A-36 | Reprodukcija ide preko statičkog **multi-Period MPD-a** na `8091`. Segment se dešifruje **samo u memoriji**, na zahtev pregledača, i nikad se ne upisuje dešifrovan na disk. | `mw/pvr_control.cpp`, `api/local_media_stream.cpp` |
| A-37 | Kada ključ nedostaje ili je neispravan, MW na zahtev segmenta vraća `403` i šalje **jedan** `KEY_ERROR` događaj po otvaranju snimka. UI tada zaustavlja reprodukciju i prikazuje poruku iz `REQ-40`. | `mw/pvr_control.cpp`, `web/js/screens/playback.js` |
| A-38 | „Interna lokacija” je **relativna putanja** unutar `data_root` (npr. `recordings/kopije`). Apsolutne putanje (`/media/usb`), `..` i simbolički linkovi van `data_root` se odbijaju sa `EXTERNAL_PATH`. | `pal/storage_pal.cpp` |
| A-39 | Copy i Cut su **asinhroni**: odgovor je `202`, a rezultat stiže kao `OP_DONE`/`OP_FAILED` preko SSE. Cut zaokružuje na segment (2 s) i preindeksira tabelu ključeva. | `mw/pvr_control.cpp` |
| A-40 | Snimci su vidljivi samo vlasniku (polje `owner` u `recording.json`). Prostor „ostalih korisnika” se prikazuje samo zbirno. | `mw/pvr_control.cpp` |

## 5. Zakazivanje

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-45 | Termini imaju **minutnu** granularnost (`YYYY-MM-DDTHH:MM`, lokalno vreme) i čuvaju se u `state/schedule.json`. | `mw/reminder.cpp` |
| A-46 | Validacija: kanal postoji, ispravan format, početak u budućnosti, kraj posle početka, bez preklapanja sa drugim terminom (bilo kog korisnika). | `mw/reminder.cpp` |
| A-47 | Ako u trenutku početka niko ne odgovori na upozorenje, MW **sam** prelazi na kanal i počinje snimanje (UI ne mora biti otvoren). „Otkaži” otkazuje samo taj termin. | `mw/reminder.cpp` |
| A-48 | Ako se tokom zakazanog snimanja ručno pritisne `R`, zakazano snimanje se zaustavlja kao ručno: otvara se dijalog za čuvanje. Ako korisnik zatim ručno pokrene novo snimanje, kraj zakazanog termina ga **ne** zaustavlja. | `mw/receiver.cpp` |
| A-49 | Forma zakazivanja podržava `DD.MM.YYYY`, `DD.MM.YYYY.`, `D.M.`, `danas` i `sutra`, a kraj na satu pre početka računa se u sledećem danu (`Q-134`). Aktivni zakazani snimak može se produžiti `60 s` pre kraja (`SCHEDULE_END_REMINDER`) ili ručno bilo kada iz liste `● snima se` (`POST /api/schedule/{id}/extend`, `Q-133`), bez ponovne provere diska; ako zakazano snimanje ne može da startuje zbog `< 500 MB`, greška se samo loguje (`Q-135`). | `mw/reminder.cpp`, `web/js/screens/settings.js`, `dialogs.js` |

## 6. Web UI

| # | Pretpostavka | Gde u kodu |
| :--- | :--- | :--- |
| A-50 | UI je **vanilla JavaScript** (ES moduli, bez build koraka i bez frameworka). Struktura je MVP: `model.js` (REST + SSE), `screens/*.js` (prezentacija), `router.js` (tastatura). | `web/js/` |
| A-51 | Jačina zvuka se menja u koracima od **5 %**, a početna vrednost je 50 %. `+`/`−` tokom Mute-a isključuje Mute. Jačina se primenjuje u pregledaču (`video.volume`), ne na nivou sistema. | `web/js/screens/live.js` |
| A-52 | Numerički unos prihvata **najviše 3 cifre**. Prelazak sledi posle 2 s ili na `ENTER`, a nepostojeći broj daje poruku „Kanal ne postoji”. | `web/js/screens/live.js` |
| A-53 | Info Banner se posle zapa sam gasi za 5 s. Kada se otvori tasterom `I`, ostaje dok se ne pritisne `I` ili `ESC`. | `web/js/screens/live.js` |
| A-54 | EPG mreža prikazuje 8 blokova (2 h) od trenutnog. `←`/`→` pomera fokus, a na ivici i vremenski prozor, do 24 h. `ENTER` prelazi na kanal u fokusiranom redu, bez obzira na izabranu emisiju. | `web/js/screens/epg.js` |
| A-55 | Lista kanala ima 7 vidljivih stavki sa fokusom u sredini i omotavanjem. Kada kanala ima manje od 7 (demo ima 4), prikazuju se svi bez centriranja. | `web/js/screens/channel_list.js` |
| A-56 | Tokom reprodukcije snimka Live se **ne prikazuje** (Shaka učitava snimak). Live se ponovo učitava posle izlaska, a OSD reprodukcije se gasi posle 4 s bez tastera. | `web/js/screens/playback.js` |
| A-57 | Stavka `Settings → Video → Kvalitet slike` (`Auto`/`1080p`/`720p`/`540p`/`360p`) postavlja gornju ABR granicu kvaliteta streama (zamenila je raniju „Rezoluciju prozora”, `Q-132`). Osvetljenje i kontrast su CSS `filter`, a Mono je downmix preko Web Audio API-ja. | `web/js/main.js`, `settings.js`, `player.js` |
| A-58 | „Izlaz zvuka” je samo informativan (`Speaker`). Izbor uređaja nije implementiran. | `web/js/screens/settings.js` |
| A-59 | Dijalog za čuvanje posle `R` otvara se samo kada snimanje zaustavi korisnik (`reason: user`); dugme `Sačuvaj` je levo, `Odustani` desno (uz potvrdu trajnog brisanja, `Q-127`), a `ESC` čuva pod podrazumevanim nazivom. Kod zakazanog kraja, odjave ili `< 500 MB` snimanje se zaustavlja bez dijaloga, dok pad oprezne procene ispod `storage.warn_free_minutes` (`60 min`) tokom snimanja jednom prikazuje `6 s` upozorenje `REC_SPACE_LOW` (`Q-135`). | `web/js/main.js`, `dialogs.js` |

## 7. Testovi

| # | Pretpostavka |
| :--- | :--- |
| A-60 | Automatski testovi traže pokrenut sistem (`scripts/run_demo.sh --no-browser`). Oni **brišu i menjaju** stanje: odjavljuju korisnika, prave i brišu snimke, a admin simulacije uključuju i isključuju. Ne pokretati ih neposredno pre demonstracije bez ponovnog pokretanja. |
| A-61 | E2E test koristi `puppeteer-core` (`tests/e2e/`, `npm ci`) i instalirani Chrome. Screenshotovi se čuvaju u `tests/evidence/e2e/`. |

## 8. Održavanje pretpostavki

1. Pretpostavka nije dokaz da je odgovarajuća funkcionalnost implementirana ili proverena.
2. Kada se pretpostavka potvrdi kroz kod, dokumentaciju ili test, rezultat treba evidentirati u odgovarajućoj specifikaciji ili izveštaju o verifikaciji.
3. Ako se pretpostavka pokaže netačnom, proceniti uticaj na zahteve, arhitekturu, implementaciju i testove.
4. Promene pretpostavki i povezanih zahteva evidentirati i usaglasiti; ne menjati ih prećutno.

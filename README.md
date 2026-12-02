# Broadband OTT TV Receiver with Protected Recording

## O projektu

Projekat O03 obuhvata razvoj softverskog Broadband OTT TV prijemnika sa podrškom za zaštićeno snimanje i reprodukciju televizijskog sadržaja. Radi se u okviru predmeta **Softver u digitalnoj televiziji** (Grupa 7).

Visokonivovski izbor je **Linux + Web**. Sistem ima tri dela:

| Deo | Tehnologija | Uloga |
| :--- | :--- | :--- |
| `headend/` | Python 3 (standardna biblioteka) | Simulirani OTT MW + DASH server: prijava, lista kanala, EPG, ključevi, live DASH sa XOR-128 i rotacijom ključa |
| `middleware/` | C++17 (cpp-httplib, libcurl, nlohmann/json) | Prijemnik: prijem i dekripcija, PVR (šifrovani snimci, tabela ključeva), REST + SSE za UI, lokalni DASH na `8091` |
| `web/` | HTML/CSS/JS + Shaka Player | OSD i reprodukcija u Chrome-u (kiosk), upravljanje samo tastaturom |

Arhitektura (slojevi HAL/PAL/AL) je opisana u `specification/architecture_design.md`, a interfejsi u `specification/interfaces.md`.

## Brzo pokretanje

```bash
scripts/install_deps.sh       # sistemski paketi i npm zavisnosti (Debian/Ubuntu)
scripts/check_env.sh          # provera da je sve instalirano
scripts/run_demo.sh           # head-end → middleware → Chrome preko celog ekrana
scripts/stop_demo.sh          # zaustavljanje
```

Komande iz primera pokreću se iz korena projekta. Instalater može da se pozove i iz drugog direktorijuma navođenjem pune putanje do `scripts/install_deps.sh`; putanje računa prema lokaciji repozitorijuma. Za sistemske pakete koristi `sudo apt`, a E2E pakete smešta u ignorisani `tests/e2e/node_modules/`. Ne pravi build niti priprema medije — to radi `run_demo.sh` pri prvom pokretanju.

Pri **prvom** pokretanju `run_demo.sh` sam:

1. preuzima i transkodira 4 HLS izvora u DASH sa ABR lestvicom kvaliteta (`scripts/prepare_media.py`, nekoliko minuta, potreban internet; vidi [Adaptive streaming](#adaptive-streaming));
2. pravi SIGNAL LOST segment;
3. prevodi middleware u `build/`.

Opcije: `--window` (Chrome u prozoru umesto kiosk režima) i `--no-browser` (samo servisi). Logovi se čuvaju u `~/.local/share/o03-receiver/logs/`.

**Korisnici:** `user_a` / `pass_a` i `user_b` / `pass_b`.

### Tasteri

| Taster | Live | Ostali ekrani |
| :--- | :--- | :--- |
| `↑` / `↓` | Sledeći / prethodni kanal | Kretanje kroz listu |
| `0`–`9`, `ENTER` | Direktan izbor kanala | — |
| `I` | Info Banner | — |
| `L` / `G` | Lista kanala / EPG | Zatvaranje |
| `P` | Lista snimaka | `ENTER` → Play / Copy / Cut / Delete |
| `R` | Početak / kraj snimanja | — |
| `SPACE` | Pauza snimanja | Pauza reprodukcije |
| `←` / `→` | — | ±5 s u reprodukciji |
| Numpad `+` / `-`, `M` | Jačina zvuka, Mute | isto |
| `S` | Podešavanja (Video, Audio, Recordings, Log Out) | — |
| `ESC` | — | Nazad |

### Simulacije za demo

```bash
curl -X POST localhost:8080/admin/corrupt-key -d '{"enabled":true,"channel_id":"ch1"}'   # pogrešan ključ → No Signal
curl -X POST localhost:8080/admin/corrupt-key -d '{"enabled":false,"channel_id":"ch1"}'  # vraćanje
curl -X POST localhost:8080/admin/outage -d '{"enabled":true}'                            # prekid mreže
curl -X POST localhost:8080/admin/bandwidth -d '{"kbps":1500}'                           # spor link (ABR); 0 = bez ograničenja
scripts/demo_keys.sh missing <recording_id>    # nedostajući ključ snimka (i: corrupt, restore)
```

`recording_id` se vidi u `GET http://127.0.0.1:8090/api/recordings`.

## Dodavanje YouTube kanala (`scripts/yt_dl.py`)

Skripta `scripts/yt_dl.py` preuzima video (preko `yt-dlp` iz `requirements.txt`), enkodira ga u MP4 profil vrha ABR lestvice (`1920x1080`, `25 fps`, H.264 Main `yuv420p`, fiksni GOP od 2 s, `-sc_threshold 0`, AAC 48 kHz stereo, `-movflags +faststart`), od njega pravi ABR lestvicu (1080p se kopira, niži kvaliteti se enkodiraju), pakuje segmente u `headend/media/<channel_id>/`, atomično registruje kanal u `headend/channels.json` i bezbedno osvežava pokrenuti head-end (`POST /admin/reload`) i middleware (`POST /api/channels/refresh`) bez prekida postojećih kanala:

```bash
python3 scripts/yt_dl.py --url "https://www.youtube.com/watch?v=..." --name "Moj Kanal"
python3 scripts/yt_dl.py --url "..." --no-encrypted --json
```

Podrazumevani media direktorijum i trajanje segmenta čitaju se iz `headend/headend_config.json` (moguće pregaziti sa `--output-dir` ili `O03_HEADEND_MEDIA_DIR`). Na `stdout` vraća strukturisan JSON sa putanjom, rezolucijom, trajanjem, nazivom i statusom reload-a.

Svi kanali koriste istu ABR lestvicu i segmente od 2 s: middleware računa sa segmentima od 2 s, pa `segment_seconds` u `headend_config.json` treba da ostane `2`. Nov kanal se dodaje samo lokalno — `headend/media/` nije u git-u, pa zajednički `headend/channels.json` sadrži samo CH1–CH4.

## Adaptive streaming

Svaki kanal ima više video kvaliteta (Q-130); lestvica je u `headend/headend_config.json` (`abr_ladder`):

| Kvalitet | Rezolucija | Ciljni bitrate |
| :--- | :--- | :--- |
| `v1080` | 1920×1080 | 4500 kb/s |
| `v720` | 1280×720 | 2500 kb/s |
| `v540` | 960×540 | 1400 kb/s |
| `v360` | 640×360 | 600 kb/s |

Svi kvaliteti imaju isti fps, odnos stranica 16:9 i fiksni GOP od 2 s, pa su segmenti poravnati i prelazak između kvaliteta je moguć na svakoj granici segmenta. Audio je jedan za sve kvalitete, a ključ (`key_id`) zavisi samo od broja segmenta.

Raspored na head-end-u (isti na disku i u URL-u): `/live/<ch>/init-<kvalitet>.mp4`, `/live/<ch>/<kvalitet>/<n>.m4s`, uz `init-audio.mp4` i `audio/<n>.m4s`. U MPD-u (`@bandwidth`) je stvarni vršni bitrate (najveći segment / 2 s). Kanali pripremljeni pre ABR-a i dalje rade kao kanal sa jednim kvalitetom `video`; za lestvicu ih treba ponovo pripremiti:

```bash
python3 scripts/prepare_media.py --force      # svi kanali iz channels.json (ili navesti ch1 ch2 ...)
```

`POST /admin/bandwidth {"kbps": N}` ograničava zajednički link head-end → prijemnik (svi medijski odgovori), za demonstraciju ABR-a.

**Izbor kvaliteta radi middleware** (meri stvarno preuzimanje segmenata ka head-end-u; Shaka ima isključen sopstveni ABR i prati ga preko SSE `QUALITY_CHANGED`): kada mreža oslabi, kvalitet odmah pada (npr. 1080p → 360p za ~3,5 s, bez „No Signal”) i na dnu ekrana se na 3 s prikaže „Loša internet konekcija, kvalitet prikaza smanjen”; kada se mreža oporavi, kvalitet raste nivo po nivo. U `Settings → Video → Kvalitet slike` bira se `Auto` ili najviši dozvoljeni kvalitet (gornja granica). Info Banner prikazuje trenutni kvalitet, a snimak prati ono što se gleda (novi Period pri promeni kvaliteta). Demo: `curl -X POST localhost:8080/admin/bandwidth -d '{"kbps":1500}'`, pa `{"kbps":0}`.

### Zakazano snimanje i nadzor prostora

* **Datumi i snimanje preko ponoći (`Q-134`):** forma zakazivanja prihvata `DD.MM.YYYY`, `DD.MM.YYYY.`, `D.M.`, `danas` i `sutra`, a ako je vreme kraja na satu pre početka (npr. `23:00–01:00`), kraj se automatski računa u sledećem danu.
* **Podsetnici i produženje (`Q-133`):** `60 s` pre početka prikazuje se dijalog *Pređi / Otkaži*, `60 s` pre kraja dijalog *„Zakazano snimanje ističe za minut”* (`+15/+30/+60 min` ili `HH:MM`), a termin koji se trenutno snima označen je sa `● snima se` u *Zakazana snimanja* i može se produžiti bilo kada na `ENTER`.
* **Rano upozorenje prostora (`Q-135`):** kada procena preostalog snimanja padne ispod praga `storage.warn_free_minutes` (`60 min` u `config/receiver.json`), jednom po snimku prikazuje se upozorenje *„Malo prostora za snimanje: ostalo još oko N min”* dok se snimanje nastavlja; ispod `storage.min_free_mb` (`500 MB`) snimanje se automatski zaustavlja.

## Testovi

| Nivo | Pokretanje | Šta proverava |
| :--- | :--- | :--- |
| Unit (GoogleTest) | `cmake --build build && (cd build && ctest)` | MP4 boksovi, XOR i tabela ključeva, putanje, nazivi snimaka, ABR izbor kvaliteta (26 testova) |
| Integracioni (REST) | `python3 tests/integration/test_api_flow.py` | Snimanje (i CH4 sa lokalnim ključem), SIGNAL LOST, reprodukcija svih segmenata, Copy/Cut/Delete, izolacija korisnika, zakazivanje, odjava |
| Integracioni (zakazivanje) | `python3 tests/integration/test_schedule.py` | Upozorenje 60 s, automatski zap, snimanje i kraj termina (~4 min) |
| E2E (Chrome) | `npm --prefix tests/e2e ci && npm --prefix tests/e2e test` | Ceo demo scenario kroz tastaturu, uz screenshotove u `tests/evidence/e2e/` |

Integracioni i E2E testovi traže pokrenut sistem (`scripts/run_demo.sh --no-browser`). Oni menjaju stanje: prave i brišu snimke i odjavljuju korisnika.

## Organizacija repozitorijuma

```text
.
├── headend/              # simulirani head-end (headend.py, channels.json, users.json, media/ — generiše se)
├── middleware/           # C++ prijemnik: src/{util,pal,mw,api}, tests/
├── web/                  # Web UI: index.html, css/, js/{model,player,router,ui,main}.js, js/screens/, vendor/
├── config/receiver.json  # konfiguracija prijemnika (portovi, putanje, tajmeri)
├── assets/signal_lost/   # segment „SIGNAL LOST” za snimanje bez signala
├── scripts/              # install_deps, run_demo, stop_demo, check_env, prepare_media, yt_dl, media_utils, make_signal_lost, demo_keys
├── tests/                # integration/, e2e/, evidence/
├── specification/        # HLR, FR, NFR, TR-SW, arhitektura, interfejsi, dijagrami, testovi, pretpostavke, nacin rada i postupak
├── AI_CONTEXT/           # kontekst projekta za nastavak rada
└── open-questions.md     # pitanja i odluke tima
```

Podaci prijemnika (snimci, tabele ključeva, sesija, podešavanja) se čuvaju van repozitorijuma, u `~/.local/share/o03-receiver/`. Čisto stanje se dobija brisanjem tog direktorijuma, uz zaustavljen sistem.

Pretpostavke implementacije su u `specification/assumptions.md`.

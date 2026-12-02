# Projekat O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Dokaz sistematskog načina rada i podele posla u timu (*Workflow, Methodology & Team Division*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.1

---

## 1. Svrha dokumenta

Ovaj dokument predstavlja formalni dokaz:
1. **sistematskog i iterativnog pristupa razvoju** projekta O03 (*Broadband OTT TV prijemnik: zaštićeno snimanje*) u skladu sa metodološkim smernicama predmeta (`AI_CONTEXT/instrukcije_za_izradu_projekata.md`) i V-modelom sa predavanja (`AI_CONTEXT/all-lectures.pdf`), uključujući disciplinovanu upotrebu LLM alata;
2. **jasne i proverljive podele rada među članovima tima**, potkrepljene kako stvarnim tokom timskih radnih sesija, tako i objektivnim dokazima iz Git istorije (grane, commitovi, Pull Request-ovi) i pratećih projektnih artefakata.

---

## 2. Dokaz sistematskog načina rada

Razvoj projekta sproveden je postupno, prateći tok:  
`analiza zadatka i konteksta → korisničke priče i slučajevi korišćenja → HLR / FR / NFR / TR-SW → arhitektura, interfejsi i dijagrami → implementacija u iteracijama → višeslojna verifikacija i usklađivanje`.

```mermaid
flowchart LR
    F0["Faza 0: Analiza, predavanja\ni izgradnja konteksta"] --> F1["Faza 1–2: US, UC, HLR,\nFR i TR-SW (zajednički rad)"]
    F1 --> F3["Faza 3–4: Paralelni rad:\natomičnost zahteva, arhitektura,\ninterfejsi i UML dijagrami"]
    F3 --> F5["Faza 5: Prva radna verzija\ni automatizovani testovi"]
    F5 --> F6["Faza 6: Timsko testiranje,\nispravke, proširenja (yt_dl, ABR,\nzakazivanje) i sinhronizacija spec."]
    F6 -. "iterativna povratna sprega\n(open-questions.md -> spec -> kod)" .-> F3
```

### 2.1 Faza 0 — Priprema, individualna analiza i izgradnja zajedničkog konteksta
1. **Savladavanje teorijske osnove i postavke:** Svi članovi tima su najpre odgledali kompletna predavanja i detaljno pročitali tekst projektnog zadatka O03 i prateća uputstva (`AI_CONTEXT/instrukcije_za_izradu_projekata.md`).
2. **Individualna priprema plana rada:** Svaki član je samostalno, uz pomoć svog LLM alata, analizirao zadatak i napravio inicijalni predlog plana rada i dekompozicije problema.
3. **Centralizacija i dvostepeno formiranje konteksta:** Nakon pojedinačne pripreme, dalji rad je centralizovan. Prvo je formiran **širi kontekst** (učitavanje zvanične postavke zadatka, instrukcija i nastavnih materijala), a zatim i **uži kontekst** kroz seriju ciljanih promptova u kojima su ugrađene odluke sa usmenih konsultacija i zaključci iz zasebnih istraživačkih sesija tima.
4. **Održavanje stabilnog *handover* konteksta:** U skladu sa smernicama za rad sa LLM alatima (izbegavanje oslanjanja na istoriju jednog razgovora i sprečavanje neusklađenih arhitektura u timu), kontekst je formalno verzionisan u repozitorijumu kroz fajlove:
   * `AI_CONTEXT/AI_CONTEXT_G7.md` (v2.4 — inicijalni i specifikacioni handover),
   * `AI_CONTEXT/claude_context.md` (teorijsko-metodološki i arhitekturni handover),
   * `AI_CONTEXT/kontekst_v4.md` (završni samostalni implementacioni i verifikacioni presek stanja v4.0, koji je zamenio raniji `claude_context2.md`).
5. **Obrazložen izbor ciljne platforme (`Linux + Web`):** Tim je zajednički razmotrio sve tri ponuđene varijante (*Linux Monolit*, *Linux + Web*, *Android TV + TIF*) i odabrao **Linux + Web** zbog:
   * jasnog razdvajanja odgovornosti (C++17 middleware + Web OSD u Chrome kiosk režimu),
   * jednostavnije i brže implementacije bez potrebe za razvojem niskonivovske grafike i dekodera od nule,
   * pouzdanih tehničkih mogućnosti i dostupnosti zrelih open-source biblioteka (`cpp-httplib`, `libcurl`, `nlohmann/json`, `Shaka Player`, `FFmpeg/ffprobe`, `GoogleTest`).

### 2.2 Faza 1–2 — Iterativna specifikacija zahteva (zajednički rad na jednom računaru)
* Tim je najpre detaljno i kroz veći broj iteracija izrađivao `specification/user_story.md` i početni `specification/HLR.md`.
* Tokom kritičke revizije uočeno je da su prvobitno napisani zahtevi visokog nivoa previše detaljni za HLR nivo. Umesto odbacivanja uloženog rada, tim je sproveo **sistematsko raslojavanje zahteva**:
  * detaljne stavke su preuređene i premeštene u funkcionalne zahteve (`specification/FR.md`),
  * zahtevi koji opisuju konkretne protokole, formate i sistemske mehanizme izdvojeni su u tehničko-softverske zahteve (`specification/TR-SW.md`),
  * naknadno su napisani čisti, sažeti zahtevi visokog nivoa (`specification/HLR.md`), a `specification/user_story.md` i `specification/use_case.md` su usklađeni sa njima.
* **Metodološka napomena o zajedničkom radu:** Celu ovu fazu sva tri člana su radila **zajedno na jednom računaru (kod kolege Siniše Stevanovića)**, diskutujući i usaglašavajući svaki zahtev pojedinačno. Zbog toga rani commitovi specifikacije (`278d508`–`b94c4f3`) u Git istoriji nose jednog autora, iako predstavljaju plod zajedničkog rada celog tima.

### 2.3 Faza 3–4 — Paralelni rad: struktura zahteva, pretpostavke, arhitektura i ključne odluke
Nakon stabilizacije polazne specifikacije, tim je podelio zaduženja i prešao na paralelan rad na zasebnim Git granama (`sinisa_grana`, `dusko_grana`, `nikola_grana`, a kasnije i `dusko_ABR`):
* **Uređivanje zahteva i sledljivosti:** Struktuiranje i atomizacija zahteva (`HLR.md`, `FR.md`, `NFR.md`, `TR-SW.md`), povezivanje u dvosmernu matricu sledljivosti (`specification/traceability-matrix.md`) i formalni plan provere (`specification/test_specification.md`).
* **Evidencija nejasnoća i pretpostavki:** Sva otvorena tehnička i funkcionalna pitanja sistematski su evidentirana i zatvarana odlukama tima u `open-questions.md` (ukupno **135** zavedenih pitanja `Q-01`–`Q-135`), dok su implementacione pretpostavke odvojeno popisane u `specification/assumptions.md` (`A-01`–`A-61`). Na pitanja o arhitekturi i pretpostavkama primarno je odgovarao Duško, uz aktivne konsultacije i pomoć Siniše i Nikole oko ključnih odluka.
* **Specifikacija dizajna:** Izrađeni su `specification/architecture_design.md`, ugovori interfejsa `specification/interfaces.md`, opis putanje signala `specification/dataflow_signal_path.md`, opisi sekvenci i stanja `specification/sequence_state_diagrams.md`, kao i kompletni dijagrami u `specification/diagrams/` (**21 dijagram**: 4 objedinjena — `blok_dijagram_HAL_PAL_AL`, `dataflow_signal_path`, `uml_sequence_full`, `state_system_lifecycle` — i 17 pojedinačnih: `DF-1`–`DF-6`, `SEQ-1`–`SEQ-8`, `ST-1`–`ST-3`).
* **Ključna arhitekturna odluka — MPEG-DASH naspram HLS (`Q-01`, `Q-99`, `Q-109`–`Q-113`, `Q-120`):**  
  Značajna tehnička rasprava u timu vodila se oko izbora formata medijskih izvora i prenosa (MPEG-DASH naspram HLS). Tim je doneo obrazloženu odluku da **podrži oba standarda kroz nadgradivu arhitekturu**:
  * izvorni medijski sadržaji mogu biti javni **HLS** tokovi (`MEDIA-PUB-1`–`4`, kao i naknadno dodati online/YouTube izvori), koje head-end jednokratno priprema i pakuje u ujednačene **MPEG-DASH (fMP4/CMAF)** segmente (što omogućava deterministički offline demo, rotirajuću XOR-128 zaštitu po segmentu i neprekidno snimanje pri promeni kanala);
  * na Web UI strani usvojen je **Shaka Player**, koji nativno podržava i MPEG-DASH i HLS, čime je obezbeđena tehnička osnova za oba protokola i kasnije nadogradnje (poput ABR lestvice kvaliteta `1080p/720p/540p/360p` u `Q-130` i `Q-132`).

### 2.4 Faza 5 — Generisanje prve radne verzije i automatizovano testiranje
* Tek nakon što su zahtevi, arhitektura, interfejsi i dijagrami bili usaglašeni, formulisana je detaljna specifikaciona instrukcija (prompt) za LLM (pripremljena na osnovu zajedničke dokumentacije, gde je Siniša formulisao inicijalni prompt za prvu verziju), na osnovu koje je nastala prva povezana radna verzija aplikacije (`headend/`, `middleware/`, `web/`, pomoćne skripte i testovi — ubačena u repozitorijum commitom `9750593` neposredno nakon `b5c21a8`).
* Paralelno sa kodom kreirani su i pokrenuti višeslojni automatizovani testovi:
  * **Jedinični testovi (C++ / GoogleTest / CTest):** `middleware/tests/test_crypto.cpp`, `test_mp4.cpp`, `test_storage.cpp`, `test_pvr_naming.cpp`, a naknadno i `test_abr.cpp`.
  * **Integracioni testovi (Python REST/Head-end):** `tests/integration/test_api_flow.py`, `test_schedule.py`, `test_yt_dl.py`.
  * **End-to-End testovi (Chrome / Puppeteer):** `tests/e2e/ui_smoke.mjs`, uz sačuvanih **16 vizuelnih dokaza** (`tests/evidence/e2e/01_login.png`–`16_settings_recordings.png`).

### 2.5 Faza 6 — Timsko testiranje, iterativne ispravke i kontrolisana proširenja
* Nakon dobijanja prve radne verzije i posle svakog većeg proširenja, **svi članovi tima (Duško, Siniša i Nikola)** su samostalno testirali aplikaciju (ručni demo scenariji, provera zahteva i automatizovani testovi) i evidentirali uočene greške i mogućnosti za unapređenje.
* **Kvalitet osnovne implementacije:** Nije bilo kritičnih arhitekturnih nedostataka niti većih grešaka u odnosu na definisanu temu zadatka O03; otkrivene greške bile su manjeg obima (npr. kašnjenje pri promeni kanala, ponašanje `Mute` u podešavanjima, višestruka snimanja u istoj sesiji) uz značajan prostor za unapređenje korisničkog interfejsa i dodatnih funkcionalnosti.
* **Zatvorena iterativna petlja (Specifikacija ↔ Kod):** Pri svakoj uočenoj grešci ili novoj funkcionalnosti tim je poštovao disciplinu da se izmena najpre evidentira i dokumentuje, a zatim sprovede i proveri u kodu:
  1. ispravke i UI unapređenja (npr. opcija odbacivanja snimka u dijalogu čuvanja — `Q-127`, `bc1b1cc`);
  2. proširenje ponude kanala preuzimanjem sadržaja sa interneta putem linka bez prekida gledanja (`scripts/yt_dl.py`, `Q-128`–`Q-131`, `7e2e08d`, `b01e59a`);
  3. nadogradnja adaptivnog streaminga (ABR) sa kontrolom kvaliteta u middleware-u i UI podešavanjima (`Q-132`, `SEQ-8`, `5b64295`);
  4. proširenja zakazanog snimanja (snimanje preko ponoći `Q-134`, produženje aktivnog termina `Q-133`, rano upozorenje prostora `REC_SPACE_LOW` `Q-135`), 6 završnih stabilizacionih ispravki i samostalni handover kontekst (`8f3f81a`, `21c8031`, `e50cd0d`);
  5. završna revizija atomičnosti, sažetosti i usklađenosti celokupne specifikacije (`HLR.md` v3.4, `FR.md` v2.10, `NFR.md` v1.8, `TR-SW.md` v4.2, `interfaces.md` v0.7, `test_specification.md` v2.5, `traceability-matrix.md` v1.8) i izrada/revizija svih 21 dijagrama — 4 objedinjena i 17 pojedinačnih (`4cb31ac`, `fe2ad1e`, `b331b19`, `a1f7c94`, `f29783c`).

---

## 3. Dokaz podele rada među članovima tima

### 3.1 Zajedničke aktivnosti (sva tri člana)
* Pregled predavanja, analiza zadatka O03 i inicijalno pojedinačno planiranje uz LLM.
* Formiranje šireg i užeg projektnog konteksta i zajednički izbor platforme **Linux + Web**.
* Zajednička izrada i raslojavanje inicijalnih korisničkih priča, HLR, FR i TR-SW zahteva na jednom računaru.
* Učešće u donošenju ključnih tehničkih odluka (posebno izbor MPEG-DASH + HLS / Shaka Player, zabrana kopiranja na USB, model rotirajućih ključeva i tabela ključeva).
* Višeslojno testiranje prve i narednih verzija aplikacije (sva tri člana — uključujući ručno, funkcionalno i regresijsko testiranje koje su sprovodili Siniša i Nikola), popisivanje grešaka i definisanje prioriteta ispravki.

### 3.2 Matrica individualnih zaduženja i dokaza iz repozitorijuma

| Član tima | Glavne oblasti odgovornosti | Konkretni rezultati i artefakti | Potvrda u Git istoriji (grane, commitovi, PR-ovi) |
| :--- | :--- | :--- | :--- |
| **Obradović Duško** *(RA 40/2023)* | Arhitektura i UML dizajn, odgovori na tehnička pitanja i pretpostavke, integracija prve demo aplikacije, otklanjanje grešaka, unapređenja UI-ja, ABR i proširenja zakazivanja | • `specification/architecture_design.md`, `interfaces.md`, `dataflow_signal_path.md`, `sequence_state_diagrams.md` i inicijalni dijagrami `specification/diagrams/*` (`DF-1`–`6`, `SEQ-1`–`8`, `ST-1`–`3`, blok dijagram)<br>• Popunjavanje tehničkih odgovora u `open-questions.md` (`Q-01`–`Q-135`)<br>• Prva povezana radna verzija (`headend/`, `middleware/`, `web/`, skripte, unit/integration/E2E testovi)<br>• Ispravke grešaka (kašnjenje zappinga, `Mute` u `Settings`, više snimanja po sesiji) i UI unapređenja (dijalog `Sačuvaj`/`Odustani` sa potvrdom odbacivanja)<br>• Integracija lokalnog dodavanja kanala (`SEQ-7`, specifikacija)<br>• Implementacija **Adaptive Bitrate Streaming (ABR)** (`abr_controller.cpp/.h`, `test_abr.cpp`, ABR lestvica, UI izbor kvaliteta)<br>• Proširenja zakazanog snimanja (snimanje preko ponoći, produženje termina, rano upozorenje prostora `REC_SPACE_LOW`) i 6 završnih ispravki (`8f3f81a`, `21c8031`)<br>• Handover `AI_CONTEXT/kontekst_v4.md` (zamenio raniji `claude_context2.md`) | Grane: `dusko_grana`, `dusko_ABR`<br>Commitovi: `b5c21a8` (58 fajlova), `9750593` (103 fajla), `a00bb3b`, `bc1b1cc`, `fb5310a`, `b01e59a`, `59230c2`, `5b64295` (48 fajlova), `8f3f81a`, `21c8031`, `e50cd0d`<br>Integracije: `bffbcb7`, `c920dd9`, `PR #6` (`ab938cc`) |
| **Stevanović Siniša** *(RA 58/2023)* | Koordinacija rane specifikacije, tehnički zahtevi (`TR-SW`), izrada, revizija i objedinjavanje dijagrama, plan testiranja, testiranje aplikacije, matrica sledljivosti, inicijalni prompt, proširenje za dodavanje kanala (`yt_dl.py`), finalna sinhronizacija specifikacije i AI konteksta | • Domaćin zajedničkih radnih sesija za inicijalne `user_story.md`, `use_case.md`, `HLR.md`, `FR.md`, `TR-SW.md` (odluke o tabelama ključeva i zabrani USB kopiranja)<br>• Prve verzije `test_specification.md` i `traceability-matrix.md`, kao i formulacija inicijalnog implementacionog prompta za prvu radnu verziju aplikacije<br>• Razvoj proširenja za preuzimanje video sadržaja sa interneta putem linka i dinamičko dodavanje kanala bez restarta: `scripts/yt_dl.py`, `scripts/media_utils.py`, izmene u `headend/headend.py` (`/admin/reload`), `middleware/` (`/api/channels/refresh`), `web/js/main.js` i integracioni test `tests/integration/test_yt_dl.py`<br>• **Izrada, revizija, objedinjavanje i ponovno generisanje dijagrama** u `specification/diagrams/` (21 dijagram: 4 objedinjena — `blok_dijagram_HAL_PAL_AL`, `dataflow_signal_path`, `uml_sequence_full`, `state_system_lifecycle` — i 17 pojedinačnih `DF-1`–`6`, `SEQ-1`–`8`, `ST-1`–`3`), usklađenih sa predavanjima i finalnim kodom<br>• **Testiranje aplikacije i verifikacija:** funkcionalno/ručno testiranje, izvršavanje jediničnih testova (26/26 CTest) i integracionog testa `test_yt_dl.py`, provera rubnih slučajeva ABR-a i snimanja<br>• Završna atomizacija i finalna sinhronizacija kompletne specifikacije sa `dusko_ABR` (`TR-SW.md` v4.2, `FR.md` v2.10, `NFR.md` v1.8, `HLR.md` v3.4, `interfaces.md` v0.7, `test_specification.md` v2.5, `traceability-matrix.md` v1.8, `AI_CONTEXT/claude_context.md`) | Grane: `docs/user_story`, `sinisa_grana`<br>Commitovi: `278d508`, `7a0b6b5`, `6988300`–`b94c4f3`, `4bfe4fd`, `3d4c168`, `8d56866`, `7e2e08d` (16 fajlova, +1470 linija), `2626aed`, `b331b19` (7 fajlova), `a1f7c94`, `f29783c`, `4ebcb0c`, `88ef6cf`<br>Integracije: `PR #1` (`9edb571`), `PR #2` (`7918e81`), `PR #3` (`9903cdd`), `PR #4` (`1b9b006`) |
| **Babić Nikola** *(RA 94/2023)* | Organizacija projekta i Git repozitorijuma, rad na tehničkoj dokumentaciji (pretpostavke, atomičnost i sažetost HLR/FR/TR-SW, otvorena pitanja, `README.md` i proces rada), automatizacija okruženja, testiranje aplikacije i integracija grana | • Inicijalno postavljanje i reorganizacija strukture repozitorijuma, `.gitignore` i ažuriranje `README.md`<br>• Izrada instalacione skripte `scripts/install_deps.sh` i dorada `scripts/check_env.sh` i `scripts/make_signal_lost.sh` radi pouzdanog pokretanja na ciljnoj platformi<br>• **Rad na projektnoj dokumentaciji:** izrada i vođenje `specification/assumptions.md`, konkretizacija `HLR.md`, temeljna revizija i atomizacija `FR.md`, usklađivanje povezanih fajlova (`NFR.md`, `TR-SW.md`, `interfaces.md`, `test_specification.md`, `traceability-matrix.md`, `open-questions.md`) i dokumentovanje načina rada i podele posla (`specification/workflow_and_team_division.md`)<br>• **Testiranje aplikacije i okruženja:** ručno i funkcionalno testiranje demo aplikacije na ciljnom sistemu, provera postupka instalacije i pokretanja, evidentiranje uočenih grešaka i predloga unapređenja<br>• Koordinacija integracije grana i Pull Request-ova u `main` | Grane: `main`, `nikola_grana`<br>Commitovi: `c53367c`, `3b1e446`, `2e00637`, `baaa4cc`, `d382d08` (9 fajlova), `8d8333d`, `4cb31ac`, `fe2ad1e` (9 fajlova), `566e55a`, `fa3ce2c`<br>Integracije: `bffbcb7`, `256ba99`, `PR #5` (`0952f51`), `2874a7f`, `PR #6` (`ab938cc`) |

---

## 4. Hronološki pregled ključnih prekretnica (Git evidencija)

Sledeća hronologija objedinjuje ključne commitove i Pull Request-ove na svim aktivnim granama repozitorijuma (`main`, `docs/user_story`, `sinisa_grana`, `dusko_grana`, `nikola_grana`, `dusko_ABR`) u periodu **25.11.2026. – 02.12.2026.** (preko **40** ne-merge commitova i **6** Pull Request-ova):

| Datum | Faza V-modela | Aktivnost i isporučeni artefakti | Grana / PR | Commit (autor u Git-u) |
| :--- | :--- | :--- | :--- | :--- |
| **25.11.2026.** | Faza 0 | Inicijalizacija i organizacija strukture Git repozitorijuma | `main` | `c53367c`, `3b1e446` *(Nikola)* |
| **25.11.2026.** | Faza 1 | Prve korisničke priče (`user_story`) i inicijalni AI kontekst *(zajednički rad)* | `docs/user_story` → `PR #1` | `278d508`, `7a0b6b5`, `9edb571` *(Siniša)* |
| **26.11.2026.** | Faza 0–2 | Reorganizacija direktorijuma (`specification/`, `open-questions.md`, `scripts/`, `tests/`) | `main` | `2e00637` *(Nikola)* |
| **26.11.2026.** | Faza 1–3 | Razdvajanje `user_story.md` i `use_case.md`, izrada `HLR.md`, tabele ključeva, zabrana USB kopiranja, beta `FR.md` i `TR-SW.md`, handover kontekst *(zajednički rad na Sinišinom računaru)* | `sinisa_grana` → `PR #2` | `6988300`–`b94c4f3`, `7918e81` *(Siniša)* |
| **30.11.2026.** | Faza 3–5 | Uređivanje `HLR`/`FR`/`TR-SW`, prve verzije `test_specification.md` i `traceability-matrix.md`, ažuriran AI kontekst | `sinisa_grana` → `PR #3`, `PR #4` | `4bfe4fd`, `3d4c168`, `8d56866` *(Siniša)* |
| **30.11.2026.** | Faza 4 | Formalno dokumentovanje pretpostavki (`specification/assumptions.md`) | `main` | `baaa4cc` *(Nikola)* |
| **30.11.2026.** | Faza 5 | Arhitektura (`architecture_design.md`), ugovori interfejsa (`interfaces.md`), dataflow/UML dijagrami (`specification/diagrams/*`) i odgovori na otvorena pitanja | `dusko_grana` | `b5c21a8` *(Duško)* |
| **30.11.2026.** | Faza 6 | Prva radna demo verzija celog sistema (`headend/`, `middleware/`, `web/`, skripte, unit/integration/E2E testovi i dokazi) | `dusko_grana` → `main` (`bffbcb7`) | `9750593` *(Duško)* |
| **01.12.2026.** | Faza 6 | Instalaciona skripta okruženja (`scripts/install_deps.sh`), `.gitignore` i konkretizacija `HLR.md` | `nikola_grana` → `PR #5` | `d382d08`, `8d8333d`, `4cb31ac` *(Nikola)* |
| **01.12.2026.** | Faza 6 | Otklanjanje kašnjenja pri promeni kanala, debug ispravke i opcija odbacivanja snimka (kod + specifikacija + dijagrami) | `dusko_grana` | `a00bb3b`, `bc1b1cc` *(Duško)* |
| **01.12.2026.** | Faza 6 | Dodavanje kanala sa interneta putem linka (`scripts/yt_dl.py`, `media_utils.py`, `/admin/reload`, `/api/channels/refresh`, `test_yt_dl.py`) | `sinisa_grana` / `main` | `7e2e08d`, `2626aed` *(Siniša)* |
| **01.12.2026.** | Faza 6 | Integracija dodavanja kanala u glavni tok, usklađivanje profila i specifikacije (`REQ-48`, `TR-SW-29`, `SEQ-7`, `TC-51`) + handover `claude_context2.md` | `dusko_grana` | `fb5310a`, `b01e59a`, `59230c2` *(Duško)* |
| **01.12.2026.** | Faza 3–5 | Revizija i atomizacija `FR.md`, ažuriranje `HLR.md`, `NFR.md`, `TR-SW.md`, `interfaces.md`, `test_specification.md`, `traceability-matrix.md` i `open-questions.md` | `nikola_grana` | `fe2ad1e` *(Nikola)* |
| **02.12.2026.** | Faza 3–5 | Atomski `TR-SW.md` v4.0, spajanje atomskih `FR` izmena i usklađivanje `NFR`, interfejsa, test plana, matrice sledljivosti i `claude_context.md` | `sinisa_grana` | `b331b19` *(Siniša)* |
| **02.12.2026.** | Faza 6–7 | Proširenje za Adaptive Bitrate Streaming (`AbrController`, `test_abr.cpp`, ABR lestvica, UI kvalitet slike, `SEQ-8`, `Q-132`) i spajanje u `main` | `dusko_ABR` → `PR #6` (`ab938cc`) | `5b64295` *(Duško)*, merge *(Nikola)* |
| **02.12.2026.** | Faza 6 | Proširenje zakazanog snimanja (ponoć `Q-134`, produženje termina `Q-133`, rano upozorenje prostora `Q-135`), 6 stabilizacionih ispravki i samostalni kontekst `AI_CONTEXT/kontekst_v4.md` | `dusko_ABR` | `8f3f81a`, `21c8031`, `e50cd0d` *(Duško)* |
| **02.12.2026.** | Faza 3–6 | Revizija i objedinjavanje dijagrama (21 dijagram: 4 objedinjena + 17 pojedinačnih), preuzimanje finalnog koda sa `dusko_ABR`, provera testova (26/26 CTest), finalna sinhronizacija atomske specifikacije i spajanje sa `main` | `sinisa_grana` | `a1f7c94`, `f29783c`, `4ebcb0c`, `88ef6cf` *(Siniša)* |
| **02.12.2026.** | Faza 0–7 | Dokumentovanje procesa rada i podele posla u timu (`specification/workflow_and_team_division.md`), ažuriranje `README.md` i usklađivanje sa `sinisa_grana` | `nikola_grana` → `sinisa_grana` | `566e55a`, `fa3ce2c` *(Nikola)* |

---

## 5. Kontrola kvaliteta, verifikacioni dokazi i integritet timskog doprinosa

1. **Dokazi verifikacije u repozitorijumu:**
   * **Unit (CTest / GoogleTest):** 5 test fajlova u `middleware/tests/` (`test_crypto.cpp`, `test_mp4.cpp`, `test_storage.cpp`, `test_pvr_naming.cpp`, `test_abr.cpp`, 26 jediničnih testova).
   * **Integracija:** 3 Python test skripte u `tests/integration/` (`test_api_flow.py`, `test_schedule.py`, `test_yt_dl.py`).
   * **E2E (Chrome + Puppeteer):** `tests/e2e/ui_smoke.mjs` i 16 snimljenih ekrana toka aplikacije u `tests/evidence/e2e/01_login.png`–`16_settings_recordings.png`.
   * **Ponovljivost pokretanja:** `scripts/install_deps.sh`, `scripts/check_env.sh`, `scripts/run_demo.sh`, `scripts/stop_demo.sh` i `scripts/demo_keys.sh`.
2. **Pravilno tumačenje Git statistike:**
   * Broj commitova i izmenjenih linija po autoru služi kao **potvrda prisustva i odgovornosti za konkretne fajlove**, ali ne predstavlja jedinu meru doprinosa.
   * Rane faze specifikacije (`25–26.11.2026.`) rađene su zajednički na jednom računaru, pa su tehnički zabeležene pod jednim Git nalogom iako su rezultat rada sva tri člana.
   * Istovremeno, commitovi koji uvode generisane dijagrame (`.svg`/`.png`), biblioteku plejera (`web/vendor/`) ili kompletnu inicijalnu strukturu koda prirodno imaju znatno više linija od analitičkog rada na atomičnosti zahteva, organizaciji projekta i verifikaciji.
3. **Spremnost za odbranu:** Svaki član tima učestvovao je u donošenju krovnih arhitekturnih odluka i testiranju celog sistema, uz jasno definisano vlasništvo nad svojim podsistemima i dokumentacijom, što omogućava da na odbrani samostalno obrazloži i svoj deo i funkcionisanje sistema kao celine.

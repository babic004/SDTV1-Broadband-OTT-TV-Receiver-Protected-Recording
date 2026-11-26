# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Zahtevi visokog nivoa (*High-Level Requirements — HLR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 26.11.2026. | **Verzija:** 1.0

---

## 1. Svrha dokumenta

Ovaj dokument definiše sažete zahteve visokog nivoa (Faza 2 V-modela) za projekat **O03**, grupisane u tri kategorije:
1. zahteve koji proizilaze iz **korisničkih ciljeva**,
2. zahteve koji proizilaze iz **razgraničenja sistema**,
3. zahteve koji proizilaze iz **osnovnih tehničkih ograničenja**.

Svaki zahtev sadrži prioritet (**Obavezno** / **Proširenje**), sledljivost ka korisničkim pričama i slučajevima korišćenja, kao i definisan način verifikacije na desnoj strani V-modela.

---

## 2. Zahtevi koji proizilaze iz korisničkih ciljeva

| ID | Opis zahteva visokog nivoa | Prioritet | Sledljivost | Način verifikacije |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-01** | Sistem mora omogućiti jednokratnu autentifikaciju korisnika kredencijalima, trajno čuvanje sesije za automatsku prijavu pri ponovnom pokretanju i bezbednu odjavu isključivo kroz meni podešavanja. | Obavezno | `US-01`, `US-15` / `UC-01`, `UC-08` | Sistemski test prijave, ponovnog pokretanja i odjave |
| **HLR-02** | Sistem mora obezbediti dešifrovanje Live TV programa i sopstvenih snimaka korisničkim ključem, tiho obnavljanje ključa pri promeni na serveru nakon prekida mreže i potpunu blokadu reprodukcije kada ključ nedostaje. | Obavezno | `US-01`, `US-12`–`US-14` / `UC-01`, `UC-06` | Acceptance demo (*Valid / Wrong / Missing Key* scenariji) |
| **HLR-03** | Sistem mora omogućiti promenu Live TV kanala cikličnim sekvencijalnim listanjem (uz zaštitu od prekomernih zahteva pri brzom listanju), direktnim unosom broja kanala i izborom iz centrirane liste servisa. | Obavezno | `US-02`–`US-04` / `UC-02` | Funkcionalni i sistemski test promene kanala |
| **HLR-04** | Sistem mora prikazivati informacije o trenutnoj i sledećoj emisiji (Info Banner) pri promeni kanala i na zahtev, kao i hronološki EPG vodič sa mogućnošću prelaska na izabrani kanal. | Obavezno | `US-05`, `US-07` / `UC-02` | Sistemski test EPG prikaza i scenarija nedostupnosti EPG-a |
| **HLR-05** | Sistem mora omogućiti korak-po-korak regulaciju jačine zvuka sa kratkotrajnim vizuelnim indikatorom i trenutno utišavanje/uključivanje zvuka (Mute). | Obavezno | `US-06` / `UC-03` | Funkcionalni test audio kontrole i graničnih stanja |
| **HLR-06** | Sistem mora omogućiti ručno snimanje isključivo enkriptovanog Live TV toka bez pauziranja gledanja, uz pauziranje/nastavljanje snimanja, zaštitu od prekida pri promeni kanala i nadzor slobodnog prostora na disku. | Obavezno | `US-08`–`US-10` / `UC-04` | Sistemski test snimanja, pauze, promene kanala i praga prostora |
| **HLR-07** | Sistem mora omogućiti pregled liste snimaka izolovane po prijavljenom korisniku, reprodukciju sopstvenih snimaka sa pauzom i premotavanjem, kao i trajno brisanje uz potvrdu. | Obavezno | `US-11`, `US-12`, `US-16`, `US-17` / `UC-06`, `UC-07` | Sistemski test izolacije korisnika, reprodukcije i brisanja |
| **HLR-08** | Sistem treba da omogući dodatno upravljanje snimcima — kopiranje enkriptovanog snimka na drugu lokaciju i skraćivanje početka ili kraja snimka uz ažuriranje metapodataka. | Proširenje | `US-18`, `US-19` / `UC-07` | Funkcionalni test kopiranja, sečenja i integriteta snimka |
| **HLR-09** | Sistem treba da obezbedi meni podešavanja (Video, Audio, Recordings sa prikazom slobodne i zauzete memorije) i ručno zakazivanje snimanja sa proverom preklapanja, upozorenjem pred početak i evidencijom propuštenih termina. | Proširenje | `US-20`, `US-21` / `UC-05`, `UC-08` | Sistemski test podešavanja i životnog ciklusa zakazanog termina |

---

## 3. Zahtevi koji proizilaze iz razgraničenja sistema

| ID | Opis zahteva visokog nivoa | Prioritet | Granica sistema | Način verifikacije |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-10** | Sistem mora omogućiti kompletno upravljanje aplikacijom preko tastature u ulozi daljinskog upravljača (navigacija, numerički i tekstualni unos, globalni korak nazad). | Obavezno | Ulaz: korisnički unos (tastatura) | Integracioni i acceptance test kontrola i menija |
| **HLR-11** | Sistem mora komunicirati sa OTT Middleware REST serverom radi autentifikacije, preuzimanja korisničkog ključa, liste servisa i EPG metapodataka, uz jasnu signalizaciju prekida veze ili nedostupnosti servera. | Obavezno | Ulaz/Interfejs: OTT MW REST server | Integracioni test REST komunikacije i prekida mreže |
| **HLR-12** | Sistem mora primati i obrađivati enkriptovane Broadband OTT medijske tokove (lokalni i javni HLS/MPEG-DASH streamovi) preko IP mreže, bez korišćenja RF tjunera ili hardverskog CAS-a. | Obavezno | Ulaz: Broadband OTT medijski tok | Integracioni test prijema lokalnog i javnog streama |
| **HLR-13** | Sistem mora isporučivati dešifrovani video sa OSD slojem na ekran (HDMI), zvuk na audio izlaz uređaja, i trajno skladištiti enkriptovane snimke, metapodatke i podešavanja na lokalni ili eksterni disk. | Obavezno | Izlazi: Video/OSD, Audio, Skladište | Sistemski test reprodukcije preko HDMI i upisa na disk |

---

## 4. Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja

| ID | Opis zahteva visokog nivoa | Prioritet | Ograničenje / Princip | Način verifikacije |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-14** | Sistem mora raditi na PC/Linux platformi po arhitektonskom modelu **Linux + Web** (Web UI/OSD u HTML/CSS/JS), bez zavisnosti od komercijalnih DRM sistema ili vlasničkog broadcast hardvera. | Obavezno | Ciljno okruženje (Linux + Web) | Test pokretanja i rada na ciljnom Linux sistemu |
| **HLR-15** | Sistem mora biti strukturiran slojevito (odvajanje prezentacionog UI/OSD sloja od middleware i A/V obrade), pri čemu mrežne i zapping operacije moraju biti asinhrone kako korisnički interfejs ne bi blokirao. | Obavezno | Slojevita arhitektura Host SW-a | Pregled arhitekture/koda i integracioni test odzivnosti |
| **HLR-16** | Korisnički ključ za dešifrovanje sme se čuvati isključivo u radnoj memoriji (RAM) i nikada na disku; svi snimci moraju biti zapisani isključivo u custom enkriptovanom formatu uz očuvanje minimalne rezerve slobodnog prostora na disku. | Obavezno | Bezbednost sadržaja i resursi diska | Provera fajl sistema i test niskog slobodnog prostora |
| **HLR-17** | Reprodukcija, premotavanje i skraćivanje snimaka moraju održavati A/V sinhronizaciju u okviru prihvatljive lipsync tolerancije (~150 ms) i uvažavati strukturu kodiranog video toka (granice GOP-a / I-frejmova i segmenata). | Obavezno | Video kodiranje i sinhronizacija | Sistemski test A/V sinhronizacije, premotavanja i `Cut` operacije |
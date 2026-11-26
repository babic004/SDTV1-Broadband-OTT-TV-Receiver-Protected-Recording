# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Slučajevi korišćenja (*Use Cases*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 26.11.2026. | **Verzija:** 1.1

---

## 1. Akteri i granice sistema

* **Primarni akter:** TV gledalac (koristi tastaturu kao daljinski upravljač; `ESC` globalno vraća jedan korak nazad).
* **Sekundarni akteri / spoljašnji sistemi:**
  * **OTT Middleware (MW) server** — autentifikacija, izdavanje tokena i korisničkog ključa, lista kanala i EPG podaci.
  * **Broadband OTT medijski server** — isporuka enkriptovanih Live TV tokova.
  * **Lokalno / eksterno skladište** — čuvanje enkriptovanih snimaka, metapodataka, tokena i podešavanja.

---

## 2. Slučajevi korišćenja

### UC-01: Prijava korisnika i pokretanje Live TV programa
**Povezane priče:** `US-01`, `US-13`

* **Akter:** TV gledalac
* **Preduslov:** Aplikacija je pokrenuta na uređaju.
* **Osnovni tok:**
  1. Pri prvom pokretanju sistem prikazuje ekran za prijavu.
  2. Gledalac unosi korisničko ime i lozinku i potvrđuje unos (`ENTER`).
  3. Server proverava podatke i vraća deterministički token koji sistem čuva lokalno, a zatim na osnovu tokena pribavlja korisnički ključ za dešifrovanje (čuva se isključivo u RAM-u).
  4. Sistem pokreće reprodukciju poslednjeg gledanog (ili prvog) kanala i prikazuje info banner na 5 sekundi.
  5. Pri narednim pokretanjima sistem preskače ekran za prijavu, automatski preuzima ključ pomoću sačuvanog tokena i odmah pokreće Live TV.
* **Alternativni tokovi:**
  * **A1 — Pogrešni kredencijali:** Prikazuje se *"Pogrešni podaci, pokušajte ponovo"* i ekran za prijavu ostaje aktivan.
  * **A2 — Nevažeći sačuvani token:** Prikazuje se *"Neispravni login podaci"*; ponovna prijava obavlja se nakon odjave.
  * **A3 — Promena ključa na serveru nakon prekida veze:** Po povratku interneta sistem detektuje da stari ključ ne važi, tiho šalje token serveru, preuzima novi ključ u RAM i nastavlja reprodukciju bez prekida.
  * **A4 — Pokretanje bez interneta ili nedostupan server (`US-13`):** Na Live TV prikazu stoji *"No Signal"*; lista snimaka ostaje dostupna, ali je reprodukcija blokirana jer ključ nije u RAM-u.
* **Postuslov:** Korisnik je prijavljen i prati dešifrovan Live TV program (ili vidi statusnu poruku).

---

### UC-02: Promena kanala i pregled programskih informacija
**Povezane priče:** `US-02`, `US-03`, `US-04`, `US-05`, `US-07`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik prati Live TV program.
* **Osnovni tok:**
  1. Gledalac menja kanal na jedan od načina:
     * strelicama `↑` / `↓` (ciklično listanje uz kratku pauzu od 500 ms kod brzog listanja),
     * unosom broja kanala (`0–9`, prebacivanje nakon 2 s ili na `ENTER`),
     * izborom iz centrirane liste kanala (`L`, do 7 vidljivih kanala sa cikličnim skrolovanjem),
     * izborom kanala unutar EPG prikaza (`G`).
  2. Sistem zaustavlja trenutni kanal, pokreće izabrani i prikazuje info banner (broj/naziv kanala, trenutna emisija sa napretkom i sledeća emisija) u trajanju od 5 sekundi.
  3. Gledalac može ručno otvoriti ili zatvoriti info banner (`I`), listu kanala (`L`) ili EPG (`G`).
* **Alternativni tokovi:**
  * **A1 — Unet nepostojeći broj kanala:** Prikazuje se *"Kanal ne postoji"* i ostaje trenutni kanal.
  * **A2 — Nedostupni EPG podaci:** Info banner prikazuje samo naziv kanala uz status da programske informacije nisu dostupne; EPG prikazuje *"Programska šema nije dostupna"*.
  * **A3 — Manje od 7 kanala u listi:** Prikazuju se svi kanali bez skrolovanja i centriranja.
* **Postuslov:** Aktivan je izabrani kanal ili traženi programski prikaz.

---

### UC-03: Kontrola zvuka
**Povezane priče:** `US-06`

* **Akter:** Gledalac
* **Preduslov:** Aplikacija je aktivna.
* **Osnovni tok:**
  1. Gledalac tasterima `+` / `-` menja jačinu zvuka u koracima od po 5%.
  2. Sistem ažurira nivo zvuka i prikazuje horizontalnu OSD traku u donjem delu ekrana tokom 2 sekunde.
  3. Pritiskom na `M` gledalac trenutno utišava zvuk (Mute), a ponovnim pritiskom vraća prethodnu jačinu.
* **Alternativni tokovi:**
  * **A1 — Pritisak `+` ili `-` tokom Mute režima:** Mute se automatski isključuje i jačina se menja od prethodne vrednosti (ne od 0%).
  * **A2 — Granične vrednosti (0% ili 100%):** Nivo ostaje nepromenjen uz kratku vizuelnu signalizaciju na traci.
* **Postuslov:** Nivo zvuka je prilagođen izboru korisnika.

---

### UC-04: Ručno zaštićeno snimanje Live TV programa
**Povezane priče:** `US-08`, `US-09`, `US-10`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik prati Live TV kanal i slobodan prostor na disku je najmanje 500 MB.
* **Osnovni tok:**
  1. Gledalac pritiska `R` (ili bira *Počni snimanje* u podešavanjima); Live TV se ne pauzira i snimanje **odmah započinje** bez čekanja na potvrdu (`ENTER`).
  2. Sistem odmah na početku kreira enkriptovanu datoteku na podrazumevanoj lokaciji sa podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL`, započinje upis enkriptovanog toka i prikazuje indikator `● REC`.
  3. Po potrebi, gledalac pritiskom na `SPACE` pauzira snimanje (`⏸ PAUZA`; live program ide dalje, dok se pauzirani segmenti ne čuvaju) i ponovnim `SPACE` nastavlja upis u isti fajl.
  4. Ponovnim pritiskom na `R` gledalac prekida/završava snimanje; sistem zaustavlja upis i otvara dijalog u kojem korisnik može da izmeni naziv datoteke (unapred popunjen podrazumevanim imenom `YYYY:MM:DD_HH:MM_CHANNEL`) i izabere lokaciju za čuvanje (unapred popunjenu podrazumevanom lokacijom).
  5. Gledalac potvrđuje unos (`ENTER`); sistem bezbedno finalizuje i čuva snimak sa metapodacima pod izabranim nazivom na izabranoj lokaciji i prikazuje potvrdu o čuvanju.
* **Alternativni tokovi:**
  * **A1 — Zatvaranje dijaloga (`ESC`) pri završetku snimanja:** Dijalog se zatvara bez izmena, a snimak ostaje sačuvan na podrazumevanoj lokaciji pod podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL`.
  * **A2 — Nestanak struje / nagli prekid rada tokom snimanja:** Pošto se datoteka od samog početka upisuje na podrazumevanu lokaciju sa podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL`, do tog trenutka snimljeni sadržaj ostaje sačuvan na disku.
  * **A3 — Promena kanala tokom snimanja:** Snimanje se ne prekida, već se u isti snimak nastavlja snimanje novog (promenjenog) kanala na koji je gledalac prebacio.
  * **A4 — Nedovoljno prostora (< 500 MB):** Pre pokretanja snimanje se odbija; ako prostor padne ispod 500 MB tokom snimanja, snimanje se automatski zaustavlja, dotadašnji snimak ostaje sačuvan pod podrazumevanim nazivom i lokacijom i prikazuje se obaveštenje.
  * **A5 — Pokušaj snimanja tokom reprodukcije snimka:** Zahtev se ignoriše (snimanje je dozvoljeno isključivo nad Live TV kanalom).
* **Postuslov:** Enkriptovani snimak je sačuvan sa metapodacima na izabranoj (ili podrazumevanoj) lokaciji i dostupan u listi snimaka vlasnika.

---

### UC-05: Zakazano snimanje
**Povezane priče:** `US-20`

* **Akter:** Prijavljeni gledalac, Sistem (tajmer)
* **Preduslov:** Korisnik je prijavljen i otvorio je *Settings → Recordings → Zakaži snimanje*.
* **Osnovni tok:**
  1. Gledalac ručno unosi kanal, datum, početak, kraj, naziv datoteke i lokaciju, pa potvrđuje unos.
  2. Sistem proverava ispravnost termina, slobodan prostor (≥ 500 MB) i eventualno preklapanje, te čuva termin u listi *Zakazana snimanja*.
  3. Jedan minut pre početka prikazuje se upozorenje sa odbrojavanjem i opcijama **Pređi** i **Otkaži**.
  4. Na **Pređi** (ili istekom tajmera bez izbora) sistem prebacuje na zakazani kanal, započinje zaštićeno snimanje i automatski ga zaustavlja u zadato vreme kraja.
* **Alternativni tokovi:**
  * **A1 — Neispravan termin ili preklapanje:** Zakazivanje se odbija (početak u prošlosti, kraj pre početka, nedovoljno prostora ili zauzet termin).
  * **A2 — Izbor Otkaži (ili `ESC`) ili otkazivanje iz liste zakazanih termina:** Zakazano snimanje se poništava.
  * **A3 — Sukob sa aktivnim ručnim snimanjem:** Rešava se kroz isto upozorenje minut pre početka.
  * **A4 — Korisnik odjavljen ili uređaj ugašen:** Snimanje se označava kao propušteno, uz obaveštenje pri sledećoj prijavi.
* **Postuslov:** Emisija je snimljena po rasporedu, otkazana ili evidentirana kao propuštena.

---

### UC-06: Pregled liste i reprodukcija snimka
**Povezane priče:** `US-11`, `US-12`, `US-13`, `US-16`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik je prijavljen (ili pokrenuo uređaj sa sačuvanim tokenom).
* **Osnovni tok:**
  1. Gledalac pritiskom na `P` (ili kroz podešavanja) otvara listu snimaka koja prikazuje isključivo njegove sopstvene snimke i njihove metapodatke (naziv, kanal, emisija, datum/vreme, trajanje, status *Enkriptovano*).
  2. Fokusiranjem snimka i pritiskom na `ENTER` otvara se padajući meni (*Play, Copy, Cut, Delete*).
  3. Gledalac bira **Play**; sistem automatski koristi ključ iz RAM-a i pokreće reprodukciju.
  4. Tokom reprodukcije dostupni su pauza (`SPACE`), skokovi `←` (-5 s) / `→` (+5 s) sa pregledom po jednog kadra na 250 ms pri držanju tastera, i povratak na listu (`ESC`).
* **Alternativni tokovi:**
  * **A1 — Prazna lista:** Prikazuje se *"Nema snimljenih sadržaja"*.
  * **A2 — Nedostajući ključ (`US-13`):** Prikazuje se *"Ključ nedostaje! Reprodukcija nije moguća."* i reprodukcija se ne pokreće.
  * **A3 — Skok izvan granica snimka:** Pozicija se postavlja na početak (`00:00:00`) ili na kraj snimka.
* **Postuslov:** Snimak je reprodukovan ili je korisnik vraćen u listu snimaka.

---

### UC-07: Upravljanje snimcima (Copy, Cut, Delete)
**Povezane priče:** `US-11`, `US-15`, `US-17`, `US-18`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Otvoren je padajući meni nad sopstvenim snimkom u listi snimaka.
* **Osnovni tok:**
  1. **Copy:** Prikazuje se dijalog sa trenutnom lokacijom i poljem za novu putanju; na potvrdu (`ENTER`) enkriptovani snimak se kopira i prikazuje se potvrda.
  2. **Cut:** Otvara se dijalog za izbor strane (*početak* ili *kraj*) i trajanja za odsecanje; na potvrdu sistem skraćuje enkriptovani snimak i ažurira trajanje u metapodacima.
  3. **Delete:** Prikazuje se dijalog za potvrdu brisanja; na `ENTER` datoteka se trajno briše sa diska i lista se osvežava.
* **Alternativni tokovi:**
  * **A1 — Otkazivanje (`ESC`):** Dijalog se zatvara bez izmena nad snimkom.
  * **A2 — Nevažeća putanja / nedostatak prostora pri Copy:** Prikazuje se greška i kopiranje se otkazuje.
  * **A3 — Dužina sečenja ≥ trajanja snimka pri Cut:** Prikazuje se greška i sečenje se odbija.
* **Postuslov:** Odabrana akcija nad snimkom je izvršena ili bezbedno otkazana.

---

### UC-08: Podešavanja sistema i odjava korisnika
**Povezane priče:** `US-14`, `US-19`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik je prijavljen u aplikaciji.
* **Osnovni tok:**
  1. Gledalac pritiskom na `S` otvara meni podešavanja sa **četiri kategorije**:
     * **Video:** osvetljenje, kontrast, veličina OSD fonta, rezolucija prozora aplikacije (ne menja kvalitet OTT streama).
     * **Audio:** profil (*Mono* / *Stereo*), jačina zvuka (%), fiksni izlaz (*Speaker*).
     * **Recordings:** *Počni snimanje*, *Zakaži snimanje*, *Zakazana snimanja*, *Prikaži listu snimljenih videa*, *Slobodna memorija* (MB + procena minuta snimanja), *Zauzeta memorija* (ukupno i po korisnicima), *Podrazumevana lokacija čuvanja*.
     * **Log Out:** zasebna kategorija za odjavu korisnika sa sistema.
  2. Gledalac podešava željene opcije i vraća se po jedan nivo unazad pomoću `ESC`.
  3. Izborom kategorije **Log Out** (`ENTER`) sistem briše sačuvani token sa diska i ključ iz RAM-a, prekida reprodukciju i vraća korisnika na ekran za prijavu (`UC-01`).
* **Alternativni tokovi:**
  * **A1 — Odjava tokom aktivnog snimanja:** Prikazuje se potvrda; `ENTER` bezbedno zaustavlja i čuva snimak (sa podrazumevanim nazivom i lokacijom) pre odjave, a `ESC` vraća korisnika u meni bez odjave.
* **Postuslov:** Podešavanja su sačuvana ili je korisnik bezbedno odjavljen.
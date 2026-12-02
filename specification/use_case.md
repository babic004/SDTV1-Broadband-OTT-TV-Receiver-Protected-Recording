# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Slučajevi korišćenja (*Use Cases*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.6

---

## 1. Akteri i granice sistema

* **Primarni akter:** TV gledalac (koristi tastaturu kao daljinski upravljač; `ESC` globalno vraća jedan korak nazad).
* **Sekundarni akteri / spoljašnji sistemi:**
  * **OTT Middleware (MW) server** — autentifikacija, izdavanje tokena i periodično rotirajućih ključeva (zaseban ključ za svaki kanal), lista kanala i EPG podaci.
  * **Broadband OTT medijski server** — isporuka enkriptovanih Live TV tokova.
  * **Operater head-end-a** — dodaje nove kanale na simulirani head-end alatom `scripts/yt_dl.py` (proširenje, `UC-09`).
  * **Lokalno skladište uređaja** — čuvanje enkriptovanih snimaka, metapodataka, tokena i podešavanja, kao i **sistemski deo memorije** u kojem se u posebnim fajlovima čuvaju tabele ključeva (eksterni/USB medijumi nisu dozvoljeni za prenos snimaka iz sigurnosnih razloga).

---

## 2. Slučajevi korišćenja

### UC-01: Prijava korisnika i pokretanje Live TV programa
**Povezane priče:** `US-01`, `US-13`

* **Akter:** TV gledalac
* **Preduslov:** Aplikacija je pokrenuta na uređaju.
* **Osnovni tok:**
  1. Pri prvom pokretanju sistem prikazuje ekran za prijavu.
  2. Gledalac unosi korisničko ime i lozinku i potvrđuje unos (`ENTER`).
  3. Server proverava podatke i vraća deterministički token koji sistem čuva lokalno, a zatim na osnovu tokena pribavlja trenutno važeći ključ za izabrani kanal.
  4. Sistem pokreće reprodukciju poslednjeg gledanog (ili prvog) kanala, dešifruje dolazne pakete tekućim ključem tog kanala i prikazuje info banner na 5 sekundi.
  5. Pri narednim pokretanjima sistem preskače ekran za prijavu, automatski potvrđuje sesiju sačuvanim tokenom, preuzima tekući ključ za aktivni kanal i odmah pokreće Live TV.
* **Alternativni tokovi:**
  * **A1 — Pogrešni kredencijali:** Prikazuje se *"Pogrešni podaci, pokušajte ponovo"* i ekran za prijavu ostaje aktivan.
  * **A2 — Nevažeći sačuvani token:** Prikazuje se *"Neispravni login podaci"*; ponovna prijava obavlja se nakon odjave.
  * **A3 — Periodična promena ključa kanala (ili promena nakon prekida veze):** Sistem detektuje da stari ključ više ne važi, tiho šalje token serveru, pribavlja novi važeći ključ za aktivni kanal i nastavlja reprodukciju bez prekida.
  * **A4 — Pokretanje bez interneta ili nedostupan server (`US-13`):** Na Live TV prikazu stoji *"No Signal"*; korisnik i dalje može da otvori listu svojih snimaka i reprodukuje postojeće snimke u offline režimu (`UC-06`).
* **Postuslov:** Korisnik je prijavljen i prati dešifrovan Live TV program (ili vidi statusnu poruku i može pristupiti lokalnim snimcima).

---

### UC-02: Promena kanala i pregled programskih informacija
**Povezane priče:** `US-02`, `US-03`, `US-04`, `US-05`, `US-07`, `US-22`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik prati Live TV program.
* **Osnovni tok:**
  1. Gledalac menja kanal na jedan od načina:
     * strelicama `↑` / `↓` (ciklično listanje uz kratku pauzu od 500 ms kod brzog listanja),
     * unosom broja kanala (`0–9`, prebacivanje nakon 2 s ili na `ENTER`),
     * izborom iz centrirane liste kanala (`L`, do 7 vidljivih kanala sa cikličnim skrolovanjem),
     * izborom kanala unutar EPG prikaza (`G`).
  2. Sistem zaustavlja trenutni kanal, pribavlja trenutno važeći ključ za novoizabrani kanal, pokreće dešifrovanu reprodukciju i prikazuje info banner (broj/naziv kanala, trenutna emisija sa napretkom i sledeća emisija) u trajanju od 5 sekundi.
  3. Gledalac može ručno otvoriti ili zatvoriti info banner (`I`), listu kanala (`L`) ili EPG (`G`).
* **Alternativni tokovi:**
  * **A1 — Unet nepostojeći broj kanala:** Prikazuje se *"Kanal ne postoji"* i ostaje trenutni kanal.
  * **A2 — Nedostupni EPG podaci:** Info banner prikazuje samo naziv kanala uz status da programske informacije nisu dostupne; EPG prikazuje *"Programska šema nije dostupna"*.
  * **A3 — Manje od 7 kanala u listi:** Prikazuju se svi kanali bez skrolovanja i centriranja.
* **Postuslov:** Aktivan je izabrani kanal (sa njegovim važećim ključem) ili traženi programski prikaz.

#### Dopuna: kvalitet slike na promenljivoj mreži (proširenje, `US-22`)
* **A-Q1 — Mreža oslabi tokom gledanja:** Prijemnik meri propusnost i brzo spušta kvalitet slike na nivo koji veza podržava (bez „No Signal”), prikazuje diskretno obaveštenje *"Loša internet konekcija, kvalitet prikaza smanjen"* na 3 s i ažurira Info Banner (npr. `360p · Auto`).
* **A-Q2 — Mreža se oporavi:** Kvalitet postepeno raste nivo po nivo bez obaveštenja, najviše do ručno izabrane gornje granice (`UC-08`).
* **A-Q3 — Aktivno snimanje:** Snimanje se ne prekida; snima se kvalitet koji se gleda, a reprodukcija snimka prolazi kroz delove različitog kvaliteta.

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
* **Preduslov:** Korisnik prati Live TV kanal i slobodan prostor na lokalnom disku je najmanje 500 MB.
* **Osnovni tok:**
  1. Gledalac pritiska `R` (ili bira *Počni snimanje* u podešavanjima); Live TV se ne pauzira i snimanje **odmah započinje** bez čekanja na potvrdu (`ENTER`).
  2. Sistem odmah na početku kreira enkriptovanu datoteku na podrazumevanoj lokalnoj lokaciji sa podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL` i poseban fajl sa **tabelom ključeva** u **sistemskom delu memorije**, započinje upis enkriptovanih paketa, beleži aktivni ključ kanala sa pripadajućim periodom/opsegom paketa i prikazuje indikator `● REC`.
  3. Pri svakoj periodičnoj promeni ključa aktivnog kanala sistem dopunjava tabelu ključeva novim unosom za naredni opseg paketa.
  4. Po potrebi, gledalac pritiskom na `SPACE` pauzira snimanje (`⏸ PAUZA`; live program ide dalje, dok se pauzirani segmenti ne čuvaju) i ponovnim `SPACE` nastavlja upis u isti fajl (uz dopunu tabele ključeva ako se ključ promenio tokom pauze).
  5. Ponovnim pritiskom na `R` gledalac prekida/završava snimanje; sistem zaustavlja upis, zaključuje tabelu ključeva i otvara dijalog u kojem korisnik može da izmeni naziv datoteke (podrazumevano `YYYY:MM:DD_HH:MM_CHANNEL`) i izabere drugu internu lokaciju na uređaju (podrazumevano lokacija iz podešavanja). Ispod polja su dugmad `Sačuvaj` i `Odustani`.
  6. Gledalac potvrđuje unos (`ENTER` ili dugme `Sačuvaj`); sistem bezbedno finalizuje i čuva snimak sa metapodacima pod izabranim nazivom na izabranoj lokaciji uređaja, ažurira referencu ka tabeli ključeva u sistemskom delu memorije i prikazuje potvrdu o čuvanju.
* **Alternativni tokovi:**
  * **A1 — Zatvaranje dijaloga (`ESC`) pri završetku snimanja:** Dijalog se zatvara bez izmena, a snimak i njegova tabela ključeva ostaju sačuvani pod podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL` i podrazumevanom lokacijom.
  * **A2 — Nestanak struje / nagli prekid rada tokom snimanja:** Pošto se datoteka od samog početka upisuje na podrazumevanu lokaciju sa podrazumevanim nazivom `YYYY:MM:DD_HH:MM_CHANNEL`, a tabela ključeva se paralelno održava u sistemskom delu memorije, do tog trenutka snimljeni sadržaj ostaje sačuvan i spreman za reprodukciju.
  * **A3 — Promena kanala tokom snimanja:** Snimanje se ne prekida, već se u isti snimak nastavlja snimanje novog kanala, a u tabelu ključeva se upisuje novi unos sa ključem promenjenog kanala.
  * **A4 — Nedovoljno prostora (< 500 MB):** Pre pokretanja snimanje se odbija; ako prostor padne ispod 500 MB tokom snimanja, snimanje se automatski zaustavlja, dotadašnji snimak i njegova tabela ključeva ostaju sačuvani pod podrazumevanim nazivom i lokacijom i prikazuje se obaveštenje.
  * **A5 — Pokušaj snimanja tokom reprodukcije snimka ili izbor eksterne/USB lokacije:** Zahtev se odbija (snimanje radi isključivo nad Live TV kanalom i čuva se isključivo na internom skladištu uređaja).
  * **A6 — Odustajanje od snimka:** U dijalogu iz koraka 5 gledalac bira dugme `Odustani`. Sistem traži potvrdu (*"Snimak `<naziv>` neće biti sačuvan i biće trajno obrisan. Nastaviti?"*). Na `ENTER` sistem trajno briše snimak, njegove metapodatke i tabelu ključeva iz sistemskog dela memorije (kao brisanje u `UC-07`) i prikazuje poruku *"Snimak je odbačen"*. Na `ESC` se vraća dijalog za čuvanje, a snimak ostaje.
* **Postuslov:** Enkriptovani snimak je sačuvan na uređaju sa pripadajućom tabelom ključeva u sistemskom delu memorije i dostupan u listi snimaka vlasnika. Izuzetak je A6: odbačeni snimak i njegova tabela ključeva više ne postoje.

---

### UC-05: Zakazano snimanje
**Povezane priče:** `US-20`

* **Akter:** Prijavljeni gledalac, Sistem (tajmer)
* **Preduslov:** Korisnik je prijavljen i otvorio je *Settings → Recordings → Zakaži snimanje*.
* **Osnovni tok:**
  1. Gledalac ručno unosi kanal, datum (npr. `03.12.2026`, `3.12.`, `danas` ili `sutra`), početak, kraj, naziv datoteke i internu lokaciju na uređaju, pa potvrđuje unos. Kraj koji je na satu pre početka označava sledeći dan (snimanje preko ponoći, npr. `23:00`–`01:00`).
  2. Sistem proverava ispravnost termina, slobodan prostor (≥ 500 MB), internu lokaciju i eventualno preklapanje, te čuva termin u listi *Zakazana snimanja*.
  3. Jedan minut pre početka prikazuje se upozorenje sa odbrojavanjem i opcijama **Pređi** i **Otkaži**.
  4. Na **Pređi** (ili istekom tajmera bez izbora) sistem prebacuje na zakazani kanal, započinje zaštićeno snimanje uz vođenje tabele ključeva u sistemskom delu memorije i automatski ga zaustavlja i čuva u zadato vreme kraja.
  5. Jedan minut pre kraja prikazuje se upozorenje **"Zakazano snimanje ističe za minut"** sa odbrojavanjem i mogućnošću produženja (`REQ-65`); bez izbora ili na `ESC` snimanje se završava u zakazano vreme.
* **Alternativni tokovi:**
  * **A1 — Neispravan termin ili preklapanje:** Zakazivanje se odbija (početak u prošlosti, kraj pre/jednak početku, nedovoljno prostora, eksterna putanja ili zauzet termin).
  * **A2 — Izbor Otkaži (ili `ESC`) ili otkazivanje iz liste zakazanih termina:** Zakazano snimanje se poništava.
  * **A3 — Sukob sa aktivnim ručnim snimanjem:** Rešava se kroz isto upozorenje minut pre početka.
  * **A4 — Korisnik odjavljen ili uređaj ugašen:** Snimanje se označava kao propušteno, uz obaveštenje pri sledećoj prijavi.
  * **A5 — Produženje pred kraj ili tokom snimanja (npr. utakmica ode u produžetke):** U upozorenju iz koraka 5 gledalac bira `+15`, `+30` ili `+60 min` ili unosi tačno vreme kraja (`HH:MM`) i potvrđuje sa `ENTER`. Sistem pomera kraj termina i snimanje se nastavlja bez prekida u isti snimak; minut pre novog kraja upozorenje se ponavlja. Ako se novi kraj preklapa sa sledećim zakazanim terminom, produženje se odbija uz poruku, a gledalac može da izabere ranije vreme. Bilo kada tokom zakazanog snimanja u *Settings → Recordings → Zakazana snimanja* termin označen sa `● snima se` na `ENTER` otvara isti dijalog bez odbrojavanja (`ESC` zatvara dijalog i ne menja kraj).
* **Postuslov:** Emisija je snimljena po rasporedu, eventualno produženom (sa tabelom ključeva u sistemskoj memoriji), otkazana ili evidentirana kao propuštena.

---

### UC-06: Pregled liste i reprodukcija snimka (online i offline)
**Povezane priče:** `US-11`, `US-12`, `US-13`, `US-16`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik je prijavljen (uključujući i offline pokretanje uređaja sa sačuvanim tokenom).
* **Osnovni tok:**
  1. Gledalac pritiskom na `P` (ili kroz podešavanja) otvara listu snimaka koja prikazuje isključivo njegove sopstvene snimke i njihove metapodatke (naziv, kanal, emisija, datum/vreme, trajanje, status *Enkriptovano*).
  2. Fokusiranjem snimka i pritiskom na `ENTER` otvara se padajući meni (*Play, Copy, Cut, Delete*).
  3. Gledalac bira **Play**; sistem poziva **sistemsku funkciju za dekriptovanje videa**, koja pristupa posebnom fajlu tabele ključeva u sistemskom delu memorije, mapira svaki paket/period na odgovarajući ključ, dešifruje sadržaj i pokreće reprodukciju (radi i bez internet veze).
  4. Tokom reprodukcije dostupni su pauza (`SPACE`), skokovi `←` (-5 s) / `→` (+5 s) sa pregledom po jednog kadra na 250 ms pri držanju tastera (uz pronalaženje odgovarajućeg ključa za ciljni period putem sistemske funkcije) i povratak na listu (`ESC`).
* **Alternativni tokovi:**
  * **A1 — Prazna lista:** Prikazuje se *"Nema snimljenih sadržaja"*.
  * **A2 — Nedostajuća ili neispravna tabela ključeva / pogrešan ključ (`US-13`):** Ako fajl tabele ključeva u sistemskoj memoriji nedostaje, oštećen je ili ključ ne odgovara enkriptovanim paketima, sistemska funkcija odbija dešifrovanje, prikazuje se poruka o grešci i reprodukcija se ne pokreće.
  * **A3 — Skok izvan granica snimka:** Pozicija se postavlja na početak (`00:00:00`) ili na kraj snimka.
* **Postuslov:** Snimak je reprodukovan ili je korisnik vraćen u listu snimaka.

---

### UC-07: Upravljanje snimcima (Copy, Cut, Delete)
**Povezane priče:** `US-11`, `US-15`, `US-17`, `US-18`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Otvoren je padajući meni nad sopstvenim snimkom u listi snimaka.
* **Osnovni tok:**
  1. **Copy:** Prikazuje se dijalog sa trenutnom lokacijom i poljem za novu **internu lokaciju na uređaju**; na potvrdu (`ENTER`) enkriptovani snimak se kopira na zadatu internu putanju, u sistemskom delu memorije kreira se pripadajuća tabela ključeva za kopiju i prikazuje se potvrda.
  2. **Cut:** Otvara se dijalog za izbor strane (*početak* ili *kraj*) i trajanja za odsecanje; na potvrdu sistem skraćuje enkriptovani snimak, ažurira i reindeksira njegovu tabelu ključeva u sistemskom delu memorije i ažurira trajanje u metapodacima.
  3. **Delete:** Prikazuje se dijalog za potvrdu brisanja; na `ENTER` trajno se brišu datoteka snimka, metapodaci i pripadajući fajl tabele ključeva iz sistemskog dela memorije, a lista se osvežava.
* **Alternativni tokovi:**
  * **A1 — Otkazivanje (`ESC`):** Dijalog se zatvara bez izmena nad snimkom i tabelom ključeva.
  * **A2 — Pokušaj kopiranja na eksterni medijum (USB fleš), nevažeća putanja ili nedostatak prostora pri Copy:** Kopiranje se odbija iz sigurnosnih ili tehničkih razloga i prikazuje se poruka o grešci.
  * **A3 — Dužina sečenja ≥ trajanja snimka pri Cut:** Prikazuje se greška i sečenje se odbija.
* **Postuslov:** Odabrana akcija nad snimkom i pratećom tabelom ključeva je izvršena ili bezbedno otkazana.

---

### UC-08: Podešavanja sistema i odjava korisnika
**Povezane priče:** `US-14`, `US-19`

* **Akter:** Prijavljeni gledalac
* **Preduslov:** Korisnik je prijavljen u aplikaciji.
* **Osnovni tok:**
  1. Gledalac pritiskom na `S` otvara meni podešavanja sa **četiri kategorije**:
     * **Video:** osvetljenje, kontrast, veličina OSD fonta, kvalitet slike (`Auto` ili ručno `1080p`/`720p`/`540p`/`360p` kao gornja granica; zamenjuje raniju rezoluciju prozora, Q-132).
     * **Audio:** profil (*Mono* / *Stereo*), jačina zvuka (%), fiksni izlaz (*Speaker*).
     * **Recordings:** *Počni snimanje*, *Zakaži snimanje*, *Zakazana snimanja*, *Prikaži listu snimljenih videa*, *Slobodna memorija* (MB + procena minuta snimanja), *Zauzeta memorija* (ukupno i po korisnicima), *Podrazumevana lokacija čuvanja* (isključivo interna lokacija na uređaju).
     * **Log Out:** zasebna kategorija za odjavu korisnika sa sistema.
  2. Gledalac podešava željene opcije i vraća se po jedan nivo unazad pomoću `ESC`.
  3. Izborom kategorije **Log Out** (`ENTER`) sistem briše **samo sačuvani token** sa diska (tabele ključeva u sistemskom delu memorije ostaju sačuvane za postojeće snimke), prekida aktivnu reprodukciju i vraća korisnika na ekran za prijavu (`UC-01`).
* **Alternativni tokovi:**
  * **A1 — Odjava tokom aktivnog snimanja:** Prikazuje se potvrda; `ENTER` bezbedno zaustavlja i čuva snimak (sa podrazumevanim nazivom/lokacijom i pratećom tabelom ključeva) pre brisanja tokena i odjave, a `ESC` vraća korisnika u meni bez odjave.
* **Postuslov:** Podešavanja su sačuvana ili je korisnik bezbedno odjavljen (bez gubitka tabela ključeva za snimke).

---

### UC-09: Dodavanje kanala tokom rada (proširenje)
**Povezane priče:** `US-21`

* **Akteri:** Operater head-end-a (pokreće dodavanje), prijavljeni gledalac (vidi i koristi novi kanal)
* **Preduslov:** Head-end je pokrenut; izvor videa je dostupan (YouTube ili drugi URL koji podržava `yt-dlp`); na računaru head-end-a su instalirani `FFmpeg` i `yt-dlp`.
* **Osnovni tok:**
  1. Operater pokreće `scripts/yt_dl.py --url <izvor> [--name <naziv>]`.
  2. Alat preuzima video, prevodi ga u zajedničku ABR lestvicu svih kanala (`1080p`/`720p`/`540p`/`360p`, 25 fps, H.264 Main, zatvoreni GOP 2 s, AAC-LC 48 kHz stereo), deli ga na DASH segmente od 2 s i pod sledećim slobodnim ID-jem i brojem kanala (npr. `ch5`, broj 5) atomično upisuje medije i unos u `channels.json`. Kanal je podrazumevano kriptovan.
  3. Alat traži od head-end-a ponovno učitavanje liste kanala (`POST /admin/reload`); postojeći kanali i ključevi rade bez prekida.
  4. Alat obaveštava prijemnik (`POST /api/channels/refresh`); prijemnik preuzima novu listu kanala i EPG i šalje Web UI-ju događaj `CHANNELS_UPDATED`.
  5. Web UI zamenjuje listu kanala, zadržava tekući kanal i osvežava otvorenu listu kanala; gledalac može odmah da pređe na novi kanal (`UC-02`) i da ga snima (`UC-04`).
* **Alternativni tokovi:**
  * **A1 — Prijemnik nije pokrenut ili niko nije prijavljen:** Korak 4 ne uspeva, ali kanal ostaje na head-end-u; prijemnik ga dobija pri sledećoj prijavi ili otvaranju Live TV-a (`GET /api/channels`).
  * **A2 — Greška pri preuzimanju ili konverziji:** Alat briše privremene fajlove, `channels.json` ostaje nepromenjen, a greška se prijavljuje izlaznim kodom.
  * **A3 — Zauzet ID ili broj kanala:** Alat odbija dodavanje, osim uz izričito `--force`.
* **Postuslov:** Novi kanal je dostupan na head-end-u i u listi kanala prijemnika, bez prekida gledanja i snimanja.

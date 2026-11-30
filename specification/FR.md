# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Detaljni funkcionalni zahtevi (*Functional Requirements — FR / LLR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 2.0

---

## 1. Svrha dokumenta, opseg i pravila sledljivosti

Ovaj dokument definiše atomske, merljive funkcionalne zahteve (`REQ-01`–`REQ-47`) za Fazu 3 V-modela projekta **O03**, razdvojene na:
* **Obavezno** — minimalni skup funkcionalnih zahteva neophodan za ispunjenje postavke zadatka i odbranu;
* **Proširenje** — dodatne funkcionalnosti sistema.

U ovoj verziji dokumenta uklonjeni su tehnički i implementacioni detalji (protokoli, endpointi, formati datoteka, kriptografski algoritmi, arhitekturni slojevi i sistemski pozivi) — oni su razrađeni u dokumentu [TR-SW.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/TR-SW.md). Opšti nefunkcionalni zahtevi (odzivnost bez blokiranja, bezbednosna ograničenja, pouzdanost, A/V kvalitet, offline dostupnost i resursi) izdvojeni su u dokument [NFR.md](file:///home/sinisa/Documents/SDTV1-Broadband-OTT-TV-Receiver-Protected-Recording/specification/NFR.md).

Svaki zahtev sadrži:
1. jedinstvenu oznaku (`REQ-XX`) i prioritet;
2. sledljivost ka ažuriranim zahtevima visokog nivoa (`HLR-01`–`HLR-11`), korisničkim pričama (`US-XX`) i slučajevima korišćenja (`UC-XX`);
3. konkretnu operaciju, očekivani funkcionalni ishod, merljive funkcionalne kriterijume i ponašanje u rubnim slučajevima;
4. tip provere i referencu na test slučaj (`TC-XX`).

---

## 2. Autentifikacija, sesija i Live TV prijem (`REQ-01`–`REQ-07`)

### REQ-01 — Prva prijava korisnika i pamćenje sesije
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-01`, `HLR-07`, `HLR-08`, `US-01`, `UC-01`
* **Opis zahteva:** Kada na uređaju ne postoji sačuvana sesija, sistem pri pokretanju prikazuje ekran za prijavu sa poljima za korisničko ime i lozinku. Pritiskom na `ENTER` sistem proverava unete podatke kod spoljnog TV servisa. Ako su podaci ispravni, sistem trajno čuva potvrdu sesije na uređaju (kako korisnik ne bi morao ponovo da se prijavljuje pri sledećem pokretanju), zatvara ekran za prijavu i prelazi na pokretanje Live TV programa.
* **Rubni slučajevi i greške:**
  * Prazno korisničko ime ili lozinka → prijava se odbija lokalno uz poruku *"Unesite korisničko ime i lozinku"*, bez slanja zahteva spoljnom servisu.
  * Pogrešni podaci za prijavu → prikazuje se poruka *"Pogrešni podaci, pokušajte ponovo"*, a ekran za prijavu ostaje aktivan.
  * Spoljni servis nedostupan ili istek vremena odgovora ($> 5\text{ s}$) → prikazuje se poruka **"No Signal"**.
* **Način provere:** Integracioni + test prihvatanja (`TC-01`: uspešna prijava, odbijanje praznih i pogrešnih podataka, nedostupan servis).

### REQ-02 — Automatska prijava pri ponovnom pokretanju
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-01`, `HLR-08`, `US-01`, `UC-01`
* **Opis zahteva:** Pri svakom pokretanju prijemnika sistem proverava postojanje sačuvane sesije na uređaju. Ako sačuvana sesija postoji, ekran za prijavu se preskače, sistem potvrđuje sesiju sa spoljnim TV servisom i preuzima listu dostupnih kanala i programske informacije.
* **Rubni slučajevi i greške:**
  * Spoljni servis odbije sačuvanu sesiju kao nevažeću → prikazuje se poruka *"Neispravni login podaci"*, Live TV se ne pokreće, a ponovna prijava moguća je nakon odjave kroz podešavanja (`REQ-35`).
  * Pokretanje bez internet veze uz postojeću sačuvanu sesiju → Live TV prikazuje **"No Signal"**, ali korisnik ostaje lokalno prepoznat i može otvoriti listu i reprodukovati sopstvene snimke (`REQ-28`, `REQ-30`).
* **Način provere:** Sistemski test (`TC-02`: restart aplikacije sa važećom sesijom, nevažećom sesijom i bez interneta).

### REQ-03 — Pokretanje početnog Live TV kanala i dešifrovanje programa
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `HLR-11`, `US-01`, `UC-01`
* **Opis zahteva:** Nakon uspešne potvrde sesije i preuzimanja liste kanala, sistem automatski pokreće poslednji gledani kanal (ili prvi kanal u listi ako prethodni izbor ne postoji). Za zaštićeni kanal sistem na osnovu aktivne sesije pribavlja trenutno važeći ključ tog kanala, dešifruje dolazni program u hodu i prikazuje sliku na ekranu uz zvuk na zvučnicima.
* **Rubni slučajevi i greške:**
  * Prazna lista kanala ili nedostupan TV izvor → prikazuje se **"No Signal"**.
  * Poslednji gledani kanal više ne postoji u listi → automatski se pokreće prvi dostupan kanal.
* **Način provere:** Integracioni + test prihvatanja (`TC-03`: pokretanje zaštićenog Live TV kanala i provera slike i zvuka).

### REQ-04 — Praćenje periodične promene ključa kanala i tiha obnova
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `HLR-11`, `US-01`, `UC-01`
* **Opis zahteva:** Svaki zaštićeni Live TV kanal periodično menja svoj ključ na spoljnom servisu. Čim sistem prepozna promenu ključa aktivnog kanala, automatski i tiho pribavlja novi važeći ključ koristeći sačuvanu sesiju i nastavlja dešifrovanje bez prekida gledanja i bez intervencije korisnika.
* **Rubni slučajevi i greške:**
  * Privremeni prekid interneta tokom promene ključa: po povratku mreže sistem prepoznaje da stari ključ više ne važi, tiho preuzima novi važeći ključ kanala i nastavlja reprodukciju bez pucanja prikaza.
  * Neuspešno preuzimanje novog ključa (odbijena sesija ili nedostupan servis) → reprodukcija se zaustavlja i prikazuje se poruka **"No Signal"** / obaveštenje o grešci.
* **Način provere:** Sistemski + test prihvatanja (`TC-04`: simulacija rotacije ključa i privremenog prekida mreže — potvrda da gledanje nastavlja bez prekida).

### REQ-05 — Podrška za javne (neenkriptovane) kanale
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `US-01`, `UC-01`
* **Opis zahteva:** Pored lokalnih zaštićenih kanala, prijemnik podržava i javno dostupne neenkriptovane kanale u listi servisa. Kada izabrani kanal nije zaštićen, sistem ga reprodukuje direktno bez pribavljanja ključa i bez dešifrovanja.
* **Rubni slučajevi i greške:**
  * Javni kanal je trenutno nedostupan → prikazuje se **"No Signal"** bez zatvaranja ili rušenja aplikacije.
* **Način provere:** Integracioni test (`TC-05`: izbor javnog kanala i provera reprodukcije).

### REQ-06 — Obrada prekida mreže tokom gledanja Live TV-a
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `US-01`, `UC-01`
* **Opis zahteva:** Ako tokom praćenja Live TV programa dođe do gubitka internet veze ili prekida prijema programa dužeg od $5\text{ s}$, sistem prikazuje poruku **"No Signal"**. Po ponovnom uspostavljanju mreže sistem automatski nastavlja reprodukciju aktivnog kanala (uz tihu obnovu ključa po `REQ-04`) i uklanja poruku.
* **Način provere:** Sistemski test (`TC-06`: isključivanje i ponovno uključivanje mreže tokom gledanja).

### REQ-07 — Pamćenje poslednjeg gledanog kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `US-01`, `UC-01`
* **Opis zahteva:** Pri svakom uspešnom prebacivanju na Live TV kanal sistem trajno beleži koji je kanal poslednji gledan, kako bi pri sledećem pokretanju aplikacije automatski pokrenuo taj isti kanal (`REQ-03`).
* **Način provere:** Jedinični + sistemski test (`TC-07`: promena kanala, ponovno pokretanje i provera aktivnog kanala).

---

## 3. Zapper, lista kanala, Info Banner, zvuk i EPG (`REQ-08`–`REQ-19`)

### REQ-08 — Sekvencijalna ciklična promena kanala (Channel Up/Down)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-02`, `UC-02`
* **Opis zahteva:** Tokom gledanja Live TV-a pritisak na `↑` bira sledeći kanal u listi, a pritisak na `↓` prethodni. Na krajevima liste primenjuje se ciklični prelaz (*wrap-around*): sa poslednjeg kanala `↑` prelazi na prvi, a sa prvog `↓` prelazi na poslednji. Pri prelasku na izabrani kanal sistem zaustavlja prethodni, preuzima ključ novog kanala i pokreće njegovu reprodukciju.
* **Rubni slučajevi i greške:**
  * Lista ima samo 1 kanal → pritisak `↑`/`↓` ne pokreće ponovno učitavanje kanala, već samo prikazuje Info Banner.
* **Način provere:** Funkcionalni test (`TC-08`: ciklično listanje napred i nazad preko oba kraja liste).

### REQ-09 — Odloženo učitavanje i otkazivanje pri brzom listanju kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-09`, `US-02`, `UC-02`
* **Opis zahteva:** Pri uzastopnim brzim pritiscima `↑` ili `↓`, sistem odmah ažurira prikaz broja i naziva ciljnog kanala na ekranu, ali **ne započinje učitavanje novog kanala** sve dok ne prođe **$500\text{ ms}$** bez novog pritiska. Ako korisnik zada novu promenu kanala dok je prethodno učitavanje još u toku, prethodni zahtev se otkazuje i pokreće se isključivo poslednji izabrani kanal.
* **Način provere:** Integracioni test (`TC-09`: 5 brzih pritisaka u razmaku od $150\text{ ms}$ — potvrda da se učitava samo konačno izabrani kanal nakon $500\text{ ms}$).

### REQ-10 — Direktan numerički unos broja kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-03`, `UC-02`
* **Opis zahteva:** Pritiskom numeričkih tastera `0–9` tokom gledanja Live TV-a u gornjem delu ekrana prikazuju se unete cifre. Nakon isteka **$2000\text{ ms}$** od poslednje unete cifre ili odmah pritiskom na `ENTER`, sistem proverava da li postoji kanal sa tim rednim brojem i prebacuje na njega.
* **Rubni slučajevi i greške:**
  * Unet nepostojeći broj kanala → prikazuje se poruka **"Kanal ne postoji"** (vidljiva $2\text{ s}$), a sistem ostaje na trenutnom kanalu.
  * Pritisak `ESC` tokom unosa cifara → unos se poništava bez promene kanala.
* **Način provere:** Funkcionalni test (`TC-10`: unos postojećeg broja sa istekom vremena i sa `ENTER`, unos nepostojećeg broja, poništavanje sa `ESC`).

### REQ-11 — Prikaz centrirane liste kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-04`, `UC-02`
* **Opis zahteva:** Pritisak tastera `L` tokom gledanja Live TV-a otvara vertikalnu listu svih dostupnih kanala sa fokusom postavljenim na trenutno aktivan kanal. Kada lista ima $\ge 7$ kanala, istovremeno se prikazuje **7 stavki** tako da je fokusirani kanal uvek centriran (3 kanala iznad i 3 kanala ispod).
* **Rubni slučajevi i greške:**
  * Lista ima $< 7$ kanala → prikazuju se svi kanali bez skrolovanja i bez centriranja.
* **Način provere:** Test prihvatanja (`TC-11`: provera za listu sa $\ge 7$ kanala i sa $< 7$ kanala).

### REQ-12 — Ciklično kretanje i izbor kanala iz liste
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `HLR-09`, `US-04`, `UC-02`
* **Opis zahteva:** Unutar otvorene liste kanala tasteri `↑`/`↓` pomeraju fokus ciklično (*wrap-around* na vrhu i dnu liste). Pritisak `ENTER` zatvara listu i prebacuje na fokusirani kanal (uz otkazivanje eventualnog prethodnog neizvršenog prebacivanja). Pritisak `ESC` ili ponovni `L` zatvara listu bez promene kanala.
* **Način provere:** Funkcionalni test (`TC-12`: ciklično kretanje na oba kraja, potvrda sa `ENTER`, zatvaranje sa `ESC`/`L`).

### REQ-13 — Automatski i ručni prikaz Info Bannera
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-05`, `UC-02`
* **Opis zahteva:** Info Banner se automatski prikazuje pri svakoj promeni kanala i pokretanju Live TV-a, kao i ručno pritiskom na taster `I`. Banner se automatski sakriva nakon **$5000\text{ ms}$** ili odmah pritiskom na `ESC` ili `I`.
* **Način provere:** Funkcionalni test (`TC-13`: merenje automatskog sakrivanja nakon $5\text{ s}$ i ručnog otvaranja/zatvaranja).

### REQ-14 — Sadržaj Info Bannera i obrada nedostupnih programskih informacija
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-08`, `US-05`, `UC-02`
* **Opis zahteva:** Info Banner prikazuje: redni broj i naziv kanala, naziv trenutne emisije sa satnicom (npr. `14:00 – 15:30`), indikator napretka trenutne emisije ($0\text{–}100\%$) i naziv sledeće emisije sa vremenom početka.
* **Rubni slučajevi i greške:**
  * Programski podaci nisu dostupni za aktivni kanal → prikazuju se redni broj i naziv kanala uz poruku **"Programske informacije nisu dostupne"**, dok polja emisija i indikator napretka ostaju skriveni.
* **Način provere:** Integracioni test (`TC-14`: provera sa dostupnim programskim podacima i bez njih).

### REQ-15 — Regulacija jačine zvuka u koracima od 5%
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-06`, `UC-03`
* **Opis zahteva:** Globalni tasteri `+` i `-` povećavaju, odnosno smanjuju jačinu zvuka za **$5\%$** u opsegu $[0\%, 100\%]$. Pri svakoj promeni u donjem delu ekrana prikazuje se horizontalna traka jačine zvuka koja ostaje vidljiva **$2000\text{ ms}$** od poslednjeg pritiska, a zatim se automatski sakriva.
* **Rubni slučajevi i greške:**
  * Na $100\%$ pritisak `+` (ili na $0\%$ pritisak `-`) ne menja vrednost i kratko vizuelno signalizira dostignutu granicu.
* **Način provere:** Funkcionalni test (`TC-15`: koraci po $5\%$, granice $0\%$ i $100\%$, trajanje prikaza $2\text{ s}$).

### REQ-16 — Utišavanje i automatski izlaz iz Mute režima
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-06`, `UC-03`
* **Opis zahteva:** Pritisak globalnog tastera `M` uključuje režim utišavanja (*Mute*): zvuk na zvučnicima se gasi, a na ekranu se prikazuje indikator utišavanja (`Mute`). Ponovni pritisak na `M` vraća jačinu zvuka na vrednost pre utišavanja. Ako je zvuk utišan i korisnik pritisne `+` ili `-`, sistem **automatski izlazi iz Mute režima** i menja jačinu za $\pm 5\%$ počevši od **prethodne zapamćene vrednosti** (ne od $0\%$).
* **Način provere:** Funkcionalni test (`TC-16`: Mute/Unmute i pritisak `+`/`-` iz Mute stanja pri npr. $40\%$).

### REQ-17 — Prikaz elektronskog programskog vodiča (EPG)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `HLR-08`, `US-07`, `UC-02`
* **Opis zahteva:** Pritisak tastera `G` tokom gledanja Live TV-a otvara programski vodič (EPG) koji prikazuje hronološku listu emisija (vreme početka, vreme kraja, naziv) preuzetih od spoljnog TV servisa za dostupne kanale.
* **Rubni slučajevi i greške:**
  * Programski podaci su nedostupni ili prazni → prikazuje se poruka **"Programska šema nije dostupna"**.
* **Način provere:** Integracioni test (`TC-17`: prikaz EPG podataka i provera poruke pri nedostupnosti).

### REQ-18 — Navigacija kroz EPG i promena kanala iz vodiča
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-07`, `US-07`, `UC-02`
* **Opis zahteva:** U otvorenom EPG prikazu strelice `↑`/`↓` i `←`/`→` pomeraju fokus kroz kanale i raspored emisija. Pritisak `ENTER` zatvara EPG i pokreće reprodukciju izabranog kanala; pritisak `ESC` ili `G` zatvara EPG bez promene kanala.
* **Način provere:** Test prihvatanja (`TC-18`: navigacija kroz vodič i prebacivanje na drugi kanal).

### REQ-19 — Globalno upravljanje tastaturom i korak nazad (`ESC`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-07`, `US-01`–`US-20`, `UC-01`–`UC-08`
* **Opis zahteva:** Sistem prihvata komande preko tastature (`↑/↓`, `←/→`, `0–9`, `ENTER`, `ESC`, `L`, `I`, `G`, `S`, `+/-`, `M`, `R`, `P`, `SPACE`, `a–z`) u zavisnosti od aktivnog ekrana (Live TV, Meni, Dijalog, Reprodukcija snimka). Taster `ESC` uvek vraća **tačno jedan nivo unazad** u hijerarhiji bez zatvaranja aplikacije. Kada je fokus na tekstualnom polju za unos, slova i cifre služe za unos teksta i ne pokreću globalne prečice.
* **Način provere:** Test prihvatanja (`TC-19`: provera tastera u svim ekranima i provera da unos teksta u dijalogu ne aktivira globalne prečice).

---

## 4. Zaštićeno snimanje i zaštita podataka (`REQ-20`–`REQ-27`)

### REQ-20 — Trenutno pokretanje enkriptovanog snimanja Live TV programa
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-07`, `HLR-10`, `US-08`, `UC-04`
* **Opis zahteva:** Pritiskom na taster `R` (ili izborom *Počni snimanje* u podešavanjima) tokom gledanja Live TV programa, snimanje **odmah započinje bez dijaloga i bez čekanja na potvrdu (`ENTER`)**, dok Live TV nastavlja da se prikazuje bez pauziranja. Sistem na uređaj upisuje **isključivo enkriptovani sadržaj** (nikada nezaštićeni video) i prikazuje trepćući crveni indikator **`● REC`**.
* **Rubni slučajevi i greške:**
  * Pritisak `R` tokom reprodukcije već snimljenog videa → zahtev se ignoriše (snimanje je dozvoljeno isključivo nad Live TV kanalom).
  * Pritisak `R` kada je Live TV u stanju `"No Signal"` → snimanje se ne pokreće i prikazuje se poruka *"Snimanje nije moguće bez signala"*.
* **Način provere:** Sistemski test (`TC-20`: pokretanje na `R`, provera da prikaz ne staje i provera da je zapisana datoteka nečitljiva bez dešifrovanja).

### REQ-21 — Podrazumevano čuvanje, evidencija ključeva i otpornost na prekid napajanja
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-08`, `HLR-10`, `US-08`, `UC-04`
* **Opis zahteva:** Odmah pri pokretanju snimanja sistem kreira:
  1. datoteku snimka na podrazumevanoj internoj lokaciji uređaja sa podrazumevanim nazivom **`YYYY:MM:DD_HH:MM_CHANNEL`** (vreme početka i naziv početnog kanala);
  2. pripadajuću tabelu ključeva u zaštićenoj memoriji uređaja sa početnim unosom aktivnog ključa kanala i pripadajućeg opsega snimljenog sadržaja;
  3. metapodatke snimka (vlasnik/korisničko ime, kanal, naziv emisije iz EPG-a ili `"Nepoznato"`, vreme početka).
  Snimljeni sadržaj i tabela ključeva zapisuju se kontinualno tako da u slučaju naglog prekida napajanja ili gašenja uređaja dotadašnji snimak i njegova tabela ključeva ostaju sačuvani i dostupni za reprodukciju.
* **Način provere:** Jedinični + sistemski test (`TC-21`: nagli prekid rada tokom snimanja, ponovno pokretanje i potvrda da je snimak vidljiv u listi i reproduktibilan do tačke prekida).

### REQ-22 — Ažuriranje tabele ključeva pri promeni ključa tokom snimanja
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-10`, `US-08`, `UC-04`
* **Opis zahteva:** Kada tokom aktivnog snimanja dođe do periodične promene ključa na kanalu (`REQ-04`), sistem zaključuje opseg prethodnog ključa u tabeli ključeva i odmah beleži novi unos sa novim ključem kanala za naredni deo snimka.
* **Način provere:** Jedinični + integracioni test (`TC-22`: snimanje preko najmanje 2 promene ključa i provera neprekidne reprodukcije celog snimka).

### REQ-23 — Kontinuitet snimanja i tabele ključeva pri promeni kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-11`, `US-08`, `UC-04`
* **Opis zahteva:** Ako korisnik tokom aktivnog snimanja promeni Live TV kanal (na bilo koji način iz `REQ-08`–`REQ-18`), snimanje se **ne prekida**. Sistem nastavlja da snima program novog kanala u istu datoteku snimka i u pripadajuću tabelu ključeva dodaje novi unos sa ključem promenjenog kanala za taj deo snimka.
* **Način provere:** Sistemski test (`TC-23`: početak snimanja na jednom kanalu, prebacivanje na drugi kanal, završetak i provera reprodukcije oba dela).

### REQ-24 — Nadzor slobodnog prostora na uređaju (prag 500 MB)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-08`, `US-08`, `UC-04`
* **Opis zahteva:** Pre pokretanja snimanja sistem proverava raspoloživi slobodni prostor na internom skladištu uređaja. Ako je slobodan prostor **$< 500\text{ MB}$**, snimanje se odbija uz poruku **"Nedovoljno prostora za snimanje"**. Tokom aktivnog snimanja prostor se kontinualno prati; ako padne ispod **$500\text{ MB}$**, snimanje se automatski zaustavlja, dotadašnji snimak i tabela ključeva bezbedno se čuvaju pod podrazumevanim nazivom i lokacijom, a prikazuje se poruka **"Snimanje prekinuto: nedovoljno prostora. Snimak je sačuvan do ovog trenutka."**.
* **Način provere:** Jedinični + sistemski test (`TC-24`: provera odbijanja pre snimanja i automatskog zaustavljanja pri padu ispod $500\text{ MB}$ tokom snimanja).

### REQ-25 — Pauziranje i nastavljanje snimanja (`SPACE`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-07`, `HLR-10`, `US-09`, `UC-04`
* **Opis zahteva:** Tokom aktivnog snimanja pritisak tastera `SPACE` pauzira snimanje i menja indikator iz `● REC` u **`⏸ PAUZA`**, dok se Live TV program i dalje normalno prikazuje (program emitovan tokom pauze ne čuva se u snimku). Ponovni pritisak na `SPACE` vraća indikator na `● REC`, proverava da li se ključ aktivnog kanala promenio tokom pauze (i po potrebi beleži novi unos u tabelu ključeva) i nastavlja snimanje u istu datoteku.
* **Način provere:** Sistemski test (`TC-25`: snimanje 10 s → pauza 10 s uz promenu ključa → nastavak 10 s → provera trajanja ~20 s i ispravne reprodukcije).

### REQ-26 — Zaustavljanje snimanja i izmena naziva i interne lokacije
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-07`, `HLR-08`, `US-10`, `UC-04`
* **Opis zahteva:** Ponovnim pritiskom na taster `R` tokom aktivnog (ili pauziranog) snimanja, sistem zaustavlja snimanje, gasi indikator `● REC`/`⏸ PAUZA`, zaključuje poslednji unos u tabeli ključeva i otvara dijalog za čuvanje sa poljima:
  1. naziv snimka (unapred popunjeno podrazumevanim `YYYY:MM:DD_HH:MM_CHANNEL`);
  2. interna lokacija čuvanja (unapred popunjeno podrazumevanom internom lokacijom iz podešavanja).
  Potvrdom na `ENTER` sistem proverava da je izabrana lokacija **interna**, čuva snimak pod zadatim nazivom i lokacijom uz očuvanje veze sa tabelom ključeva i prikazuje poruku: **"Snimanje završeno. Snimak je sačuvan: `<naziv>`."**.
* **Rubni slučajevi i greške:**
  * Pritisak `ESC` u dijalogu → dijalog se zatvara, a snimak i tabela ključeva ostaju sačuvani pod podrazumevanim nazivom i lokacijom.
  * Unos eksterne/prenosive putanje ili neispravne/neupisive putanje → prikazuje se greška (*"Dozvoljene su samo interne lokacije uređaja"* / *"Neispravna putanja"*), a dijalog čeka ispravku ili `ESC`.
  * Prazan naziv ili naziv koji već postoji → sistem zahteva unos valjanog jedinstvenog naziva.
* **Način provere:** Funkcionalni + test prihvatanja (`TC-26`: čuvanje sa izmenjenim nazivom/lokacijom, otkazivanje sa `ESC`, odbijanje eksterne putanje).

### REQ-27 — Zabrana upisa i kopiranja snimaka na eksterne medijume
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-08`, `HLR-10`, `US-10`, `US-17`, `UC-04`, `UC-07`
* **Opis zahteva:** Sistem pri svakom zadavanju putanje za snimanje, kopiranje, zakazivanje ili podrazumevanu lokaciju proverava da se putanja nalazi isključivo unutar dozvoljenog internog skladišta uređaja i odbija svaki pokušaj čuvanja ili iznošenja snimaka na prenosive/eksterne medijume (npr. USB fleš) ili izvan internog prostora.
* **Način provere:** Jedinični test (`TC-27`: provera dozvoljenih internih putanja i odbijanja eksternih/neovlašćenih putanja).

---

## 5. Lista snimaka, reprodukcija (online/offline) i upravljanje (`REQ-28`–`REQ-38`)

### REQ-28 — Lista snimaka izolovana po prijavljenom korisniku (online i offline)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-07`, `HLR-10`, `US-11`, `US-13`, `UC-06`
* **Opis zahteva:** Pritiskom na taster `P` (ili iz menija podešavanja) otvara se lista snimaka koja prikazuje **isključivo snimke čiji je vlasnik trenutno prijavljeni korisnik**, bez obzira na to da li je uređaj trenutno povezan na internet. Za svaki snimak prikazuju se: naziv snimka, naziv kanala, naziv emisije (ili `"Nepoznato"`), datum i vreme snimanja, trajanje (`HH:MM:SS`) i status zaštite (`Enkriptovano`).
* **Rubni slučajevi i greške:**
  * Korisnik nema sopstvenih snimaka → prikazuje se poruka **"Nema snimljenih sadržaja"**.
  * Drugi korisnik na istom uređaju ima snimke → ti snimci se ne prikazuju i nije im moguće pristupiti.
* **Način provere:** Integracioni + sistemski test (`TC-28`: snimanje sa 2 različita naloga i provera izolacije sa i bez interneta).

### REQ-29 — Kontekstni padajući meni akcija nad snimkom
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-05`, `HLR-07`, `US-11`, `UC-06`, `UC-07`
* **Opis zahteva:** Fokusiranjem snimka u listi (`↑`/`↓`) i pritiskom na `ENTER` otvara se padajući meni sa tačno 4 opcije: `Play`, `Copy`, `Cut`, `Delete`. Kretanje kroz opcije vrši se strelicama `↑`/`↓`, potvrda sa `ENTER`, a povratak na listu tasterom `ESC`. Ne postoje zasebne globalne prečice na tastaturi za `Copy`, `Cut` ili `Delete`.
* **Način provere:** Funkcionalni test (`TC-29`: otvaranje, kretanje, izbor opcije i povratak na listu pomoću `ESC`).

### REQ-30 — Reprodukcija snimka sa dešifrovanjem (online i offline)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-10`, `HLR-11`, `US-12`, `US-13`, `UC-06`
* **Opis zahteva:** Izborom opcije `Play` (`ENTER`) sistem pokreće reprodukciju izabranog snimka. Svaki deo snimka dešifruje se pomoću odgovarajućeg ključa iz pripadajuće tabele ključeva u zaštićenoj memoriji uređaja, bez ponovnog unošenja kredencijala ili ključa od strane korisnika. Reprodukcija radi identično i kada uređaj nema internet vezu.
* **Način provere:** Sistemski + test prihvatanja (`TC-30`: reprodukcija snimka sa više rotiranih ključeva i promenom kanala, u online i offline režimu).

### REQ-31 — Blokada reprodukcije pri nedostajućoj ili neispravnoj tabeli ključeva
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-10`, `US-13`, `UC-06`
* **Opis zahteva:** Pre i tokom dešifrovanja snimka sistem proverava postojanje i ispravnost pripadajuće tabele ključeva u zaštićenoj memoriji, kao i da li ključ iz tabele ispravno dešifruje sadržaj snimka. Ako tabela ključeva nedostaje, ako je oštećena ili ako sadrži pogrešan ključ, reprodukcija se blokira i prikazuje se poruka: **"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."**.
* **Način provere:** Jedinični + test prihvatanja (`TC-31`: demonstracija reprodukcije kada tabela ključeva nedostaje i kada je ključ pogrešan).

### REQ-32 — Osnovne kontrole reprodukcije snimka (`SPACE`, `ESC`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-07`, `US-12`, `UC-06`
* **Opis zahteva:** Tokom reprodukcije snimka pritisak `SPACE` pauzira, odnosno nastavlja reprodukciju sa trenutne pozicije. Pritisak `ESC` potpuno zaustavlja reprodukciju i vraća korisnika u listu snimaka (pozicija gledanja se ne pamti; sledeće pokretanje sa `Play` uvek kreće od `00:00:00`).
* **Način provere:** Funkcionalni test (`TC-32`: pauza/nastavak i povratak na listu uz ponovno pokretanje od početka).

### REQ-33 — Premotavanje snimka skokovima po $\pm 5\text{ s}$ i vizuelni pregled kadrova
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-07`, `HLR-09`, `HLR-11`, `US-16`, `UC-06`
* **Opis zahteva:** Tokom reprodukcije snimka taster `←` pomera poziciju za **$-5\text{ s}$**, a `→` za **$+5\text{ s}$** uz odloženo izvršavanje na **$250\text{ ms}$** pri brzom ponavljanju. Dok korisnik drži taster `←` ili `→`, na svakih **$250\text{ ms}$** prikazuje se po jedan dešifrovani kadar (koristeći odgovarajući ključ za tu poziciju iz tabele ključeva), a po puštanju tastera nastavlja se puna sinhronizovana reprodukcija sa dostignute pozicije.
* **Rubni slučajevi i greške:**
  * Skok unazad kada je trenutna pozicija $< 5\text{ s}$ → pozicionira se na `00:00:00`.
  * Skok unapred preko kraja snimka → pozicionira se na kraj snimka (ili bezbedno završava reprodukciju bez zamrzavanja).
* **Način provere:** Sistemski test (`TC-33`: pojedinačni skokovi $\pm 5\text{ s}$, držanje tastera sa prikazom kadra na $250\text{ ms}$, granice početka i kraja).

### REQ-34 — Brisanje sopstvenog snimka i pripadajuće tabele ključeva (`Delete`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-07`, `HLR-10`, `US-15`, `UC-07`
* **Opis zahteva:** Izborom opcije `Delete` iz padajućeg menija prikazuje se dijalog za potvrdu: **"Obrisati snimak `<naziv>`? [ENTER - Da / ESC - Ne]"**. Potvrdom na `ENTER` sistem trajno briše datoteku snimka, njegove metapodatke i pripadajuću tabelu ključeva iz zaštićene memorije, te odmah osvežava listu snimaka. Pritisak `ESC` zatvara dijalog bez brisanja.
* **Način provere:** Integracioni + sistemski test (`TC-34`: potvrda brisanja i provera da su uklonjeni i snimak i tabela ključeva; otkazivanje sa `ESC`).

### REQ-35 — Minimalni okvir podešavanja i bezbedna odjava korisnika (`Log Out`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-01`, `HLR-03`, `HLR-07`, `HLR-10`, `US-14`, `UC-08`
* **Opis zahteva:** Pritisak tastera `S` otvara meni podešavanja u kojem je **Log Out** zasebna **4. kategorija** (jedini način odjave sa uređaja; ne postoji posebna prečica za odjavu). Izborom `Log Out` (`ENTER`) sistem briše **isključivo sačuvanu sesiju korisnika** sa uređaja (tabele ključeva za snimke u zaštićenoj memoriji ostaju sačuvane), prekida aktivnu reprodukciju i vraća ekran za prijavu (`REQ-01`).
* **Rubni slučajevi i greške:**
  * Odjava tokom aktivnog snimanja → prikazuje se dijalog za potvrdu (*"Snimanje je u toku. Sačuvati snimak i odjaviti se?"*); `ENTER` bezbedno zaustavlja snimanje i čuva snimak i njegovu tabelu ključeva pod podrazumevanim nazivom i lokacijom pre odjave; `ESC` otkazuje odjavu i vraća u meni.
* **Način provere:** Sistemski test (`TC-35`: odjava u mirnom stanju uz proveru očuvanosti tabela ključeva; odjava tokom aktivnog snimanja).

### REQ-36 — Kopiranje enkriptovanog snimka isključivo unutar uređaja (`Copy`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-05`, `HLR-08`, `HLR-10`, `US-17`, `UC-07`
* **Opis zahteva:** Izborom `Copy` iz padajućeg menija otvara se dijalog koji prikazuje trenutnu lokaciju snimka i polje za unos nove **interne lokacije na uređaju**. Na potvrdu (`ENTER`) sistem proverava da je putanja interna (`REQ-27`), da postoji dovoljno prostora i dozvola za upis, kopira enkriptovani snimak, kreira pridružene metapodatke i kopiju tabele ključeva u zaštićenoj memoriji, te prikazuje potvrdu uspeha.
* **Rubni slučajevi i greške:**
  * Pokušaj kopiranja na USB/eksternu putanju, nepostojeću putanju ili uz nedovoljno prostora → kopiranje se odbija i prikazuje poruka o grešci.
  * Pritisak `ESC` → zatvara dijalog bez kopiranja.
* **Način provere:** Integracioni test (`TC-36`: uspešno interno kopiranje i reprodukcija kopije; odbijanje eksterne putanje i manjka prostora).

### REQ-37 — Validacija parametara skraćivanja snimka (`Cut`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-05`, `HLR-07`, `US-18`, `UC-07`
* **Opis zahteva:** Izborom `Cut` iz padajućeg menija otvara se dijalog za izbor strane odsecanja (**Početak** ili **Kraj**) i unos trajanja koje se uklanja (u sekundama ili `MM:SS`). Sistem odbija vrednosti $\le 0$ ili vrednosti $\ge$ ukupnog trajanja snimka uz poruku o grešci; pritisak `ESC` zatvara dijalog bez izmena.
* **Način provere:** Jedinični + funkcionalni test (`TC-37`: validni unosi, nula, negativan unos, unos $\ge$ trajanja).

### REQ-38 — Izvršenje skraćivanja snimka i usklađivanje tabele ključeva (`Cut`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-05`, `HLR-10`, `HLR-11`, `US-18`, `UC-07`
* **Opis zahteva:** Nakon potvrde validnog skraćivanja (`ENTER`), sistem uklanja zadati deo sa početka ili kraja snimka (poravnato na najbližu validnu granicu kadra kako bi slika ostala ispravna i bez nezaštićenog zapisivanja na disk), usklađuje i reindeksira tabelu ključeva u zaštićenoj memoriji (uklanjajući suvišne ključeve za odbačeni deo), ažurira trajanje u metapodacima i prikazuje potvrdu.
* **Način provere:** Jedinični + sistemski test (`TC-38`: skraćivanje sa početka i kraja preko granice promene ključa i provera reprodukcije).

---

## 6. Meni podešavanja i zakazano snimanje — proširenja (`REQ-39`–`REQ-47`)

### REQ-39 — Struktura i navigacija punog menija podešavanja (`Settings`)
* **Prioritet:** Proširenje *(osnovni okvir + `Log Out` su Obavezno po `REQ-35`)* | **Sledljivost:** `HLR-06`, `HLR-07`, `US-19`, `UC-08`
* **Opis zahteva:** Meni podešavanja (`S`) sadrži 4 glavne kategorije: `Video`, `Audio`, `Recordings`, `Log Out`. Kretanje se vrši strelicama, izbor sa `ENTER`, a `ESC` uvek vraća tačno jedan nivo unazad (opcija → kategorija → glavni meni → Live TV).
* **Način provere:** Test prihvatanja (`TC-39`: prolazak kroz sve kategorije i povratak korak-po-korak sa `ESC`).

### REQ-40 — Podešavanja kategorije `Video`
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-08`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Video` omogućava podešavanje i trajno čuvanje: osvetljenja (*Brightness*), kontrasta (*Contrast*), veličine teksta na ekranu (*Font Size*) i rezolucije prozora aplikacije (*Resolution* — menja isključivo dimenzije prikaza aplikacije, a **ne** kvalitet dolaznog TV programa). Izmene se primenjuju odmah.
* **Način provere:** Funkcionalni test (`TC-40`: promena svake opcije, restart i provera sačuvanih podešavanja).

### REQ-41 — Podešavanja kategorije `Audio`
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-08`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Audio` omogućava izbor profila (*Mono* / *Stereo*), prikaz i podešavanje jačine zvuka u procentima ($0\text{–}100\%$, usklađeno sa `REQ-15`) i prikaz fiksne vrednosti izlaza zvuka: **`Speaker`**.
* **Način provere:** Funkcionalni test (`TC-41`: promena profila, podešavanje jačine i provera prikaza `Speaker`).

### REQ-42 — Podešavanja kategorije `Recordings` i pregled zauzeća memorije
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-08`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Recordings` sadrži opcije: *Počni snimanje* (`REQ-20`), *Zakaži snimanje* (`REQ-43`), *Zakazana snimanja* (`REQ-44`), *Prikaži listu snimljenih videa* (`REQ-28`), *Slobodna memorija* (prikaz u MB i procena preostalih minuta snimanja za trenutni kvalitet programa), *Zauzeta memorija* (ukupno i po pojedinačnim korisnicima) i *Podrazumevana lokacija čuvanja* (validirana kao interna putanja po `REQ-27`).
* **Način provere:** Integracioni test (`TC-42`: provera prikaza slobodnih minuta, zauzeća po korisnicima i izmene podrazumevane interne lokacije).

### REQ-43 — Ručno kreiranje i validacija zakazanog termina snimanja
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-08`, `US-20`, `UC-05`
* **Opis zahteva:** U *Settings → Recordings → Zakaži snimanje* korisnik ručno unosi: kanal, datum, vreme početka, vreme kraja, naziv snimka i internu lokaciju. Pri potvrdi (`ENTER`) sistem proverava da li je: (1) početak u budućnosti, (2) kraj posle početka, (3) slobodan prostor $\ge 500\text{ MB}$, (4) lokacija interna (`REQ-27`), i (5) termin bez preklapanja sa već zakazanim terminima. Neispravan ili preklapajući unos se odbija uz jasnu poruku o grešci.
* **Način provere:** Jedinični + funkcionalni test (`TC-43`: validan termin i svih 5 negativnih validacionih slučajeva).

### REQ-44 — Lista i otkazivanje zakazanih termina
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-07`, `US-20`, `UC-05`
* **Opis zahteva:** U *Settings → Recordings → Zakazana snimanja* prikazani su svi budući zakazani termini prijavljenog korisnika (kanal, datum, početak–kraj, naziv) sa mogućnošću otkazivanja izabranog termina uz potvrdu.
* **Način provere:** Funkcionalni test (`TC-44`: pregled i otkazivanje zakazanog termina pre početka).

### REQ-45 — Upozorenje 1 minut pre zakazanog snimanja i rešavanje sukoba
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-07`, `US-20`, `UC-05`
* **Opis zahteva:** Tačno **$60\text{ s}$** (1 minut) pre početka zakazanog termina sistem prikazuje dijalog upozorenja sa odbrojavanjem i opcijama **Pređi** i **Otkaži** (`ESC` = Otkaži). Ako je u tom trenutku aktivno ručno snimanje, dijalog jasno upozorava korisnika da će izbor **Pređi** bezbedno zaustaviti i sačuvati tekuće ručno snimanje pre pokretanja zakazanog.
* **Način provere:** Integracioni test (`TC-45`: provera okidanja na $-60\text{ s}$, izbor `Pređi`, `Otkaži` i sukob sa aktivnim ručnim snimanjem).

### REQ-46 — Automatsko izvršenje zakazanog snimanja
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-10`, `US-20`, `UC-05`
* **Opis zahteva:** Na izbor **Pređi** ili po isteku odbrojavanja od $60\text{ s}$ bez odgovora korisnika, sistem automatski prebacuje na zakazani kanal, pokreće enkriptovano snimanje pod zadatim nazivom i internom lokacijom uz vođenje tabele ključeva u zaštićenoj memoriji, i automatski zaustavlja i čuva snimak u zadato vreme kraja termina.
* **Način provere:** Sistemski test (`TC-46`: kompletan ciklus zakazanog snimanja bez korisničke interakcije i provera reprodukcije).

### REQ-47 — Evidencija i obaveštenje o propuštenom zakazanom snimanju
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-06`, `HLR-08`, `US-20`, `UC-05`
* **Opis zahteva:** Ako u vreme početka zakazanog termina korisnik nije prijavljen ili je aplikacija/uređaj bio isključen, sistem po sledećem pokretanju i prijavi tog korisnika označava termin kao *propušten* i prikazuje jednokratno obaveštenje sa nazivom i terminom propuštenog snimanja.
* **Način provere:** Sistemski test (`TC-47`: zakazivanje, gašenje aplikacije preko termina, pokretanje i provera obaveštenja).

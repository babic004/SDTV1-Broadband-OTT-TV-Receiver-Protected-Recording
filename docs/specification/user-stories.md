# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje
**Dokument:** Korisničke priče (User Stories)
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)
**Datum:** 25.11.2026. | **Verzija:** 1.5 (Finalna)

---

## 1. Kontekst i Razgraničenje Sistema

### 1.1 Profil korisnika
Krajnji korisnik (pretplatnik / gledalac TV programa) koji koristi PC/Linux uređaj povezan na ekran/TV. Korisnik nema inženjersko znanje o mrežnim protokolima ili kriptografskim primitivama. Njegov cilj je jednostavno praćenje TV programa uz autentifikaciju na sistem i bezbedno arhiviranje odabranog sadržaja uz zaštitu ključem.

### 1.2 Ulazi u sistem
- **Korisnički unos:** Tastatura koja zamenjuje daljinski upravljač — strelice, numerički tasteri, kontrolni tasteri i alfanumerički tasteri za unos korisničkih podataka (login) i teksta u dijalozima.
- **Mrežni metapodaci:** Podaci od OTT Middleware (MW) servera koji sadrže listu kanala, programsku šemu (EPG) i odgovore na autentifikaciju (access token i potvrda ključa za dešifrovanje).
- **Mrežni medijski tok:** Enkriptovani Broadband OTT stream (HLS ili javno dostupni zaštićeni stream sa lokalnog ili udaljenog servera).

### 1.3 Izlazi iz sistema
- **Video izlaz:** OSD (On-Screen Display) sloj prikazan na ekranu sa dešifrovanim video sadržajem.
- **Audio izlaz:** Zvuk kroz audio izlaz uređaja.
- **Skladište snimaka:** Enkriptovana datoteka snimka sačuvana na lokalnom disku ili eksternom medijumu.

---

## 2. Korisničke priče (*User Stories*)

### 2.1 Osnovne TV funkcionalnosti (Zapper & Kontrole)

#### US-01: Pokretanje uređaja, prijava korisnika i dešifrovanje Live TV programa
- **Kao:** Pretplatnik / TV gledalac,
- **Želim da:** se po pokretanju uređaja (ili nakon odjave) prikaže ekran za prijavu gde unosim svoje pristupne podatke i ključ,
- **Kako bih:** se uspešno autentifikovao na server, dobio access token, sačuvao ključ za dešifrovanje toka u RAM i počeo da pratim zaštićeni program.
- **Kriterijumi prihvatanja:**
  - *Given* uređaj/aplikacija je pokrenuta (ili se korisnik prethodno odjavio),
  - *When* se prikaže OSD ekran za prijavu i korisnik popuni sva obavezna polja (kredencijale i ključ) i pritisne `ENTER`,
  - *Then* server vrši proveru podataka; u slučaju uspeha dodeljuje access token, a ključ za dešifrovanje se čuva u radnoj memoriji (RAM) sve dok je korisnik prijavljen,
  - *And* sistem preuzima enkriptovani live stream sa servera, dešifruje ga u hodu pomoću ključa iz RAM-a i započinje reprodukciju poslednjeg gledanog (ili prvog) kanala,
  - *And* prikazuje se info banner u trajanju od 5 sekundi sa imenom kanala, trenutnom emisijom i sledećom emisijom.
- **Granični uslovi:**
  - Neispravni podaci ili pogrešan ključ → Na ekranu se ispisuje: *"Niste uneli ispravne podatke za prijavu, pokušajte ponovo"*, ekran za prijavu ostaje aktivan i reprodukcija se ne pokreće sve dok se ne unesu ispravni podaci (`US-13`).
  - Prazno polje za prijavu / nedostajući ključ → Korisnik ne može da nastavi sa praznim poljima; sistem odbija prijavu, prikazuje poruku o nedostajućim podacima/ključu (`US-14`) i ekran za prijavu ostaje aktivan.
  - Server nedostupan, nema odgovora na prijavu, lista kanala prazna ili dođe do prekida mreže tokom gledanja → Na ekranu se prikazuje poruka **"No Signal"**.

---

#### US-02: Promena kanala preko Zappera (Sledeći / Prethodni)
- **Kao:** TV gledalac,
- **Želim da:** tasterima strelica GORE / DOLE prelazim na sledeći ili prethodni kanal,
- **Kako bih:** brzo prelistavao dostupne programe.
- **Kriterijumi prihvatanja:**
  - *When* pritisnem strelicu GORE (ili DOLE),
  - *Then* trenutni stream se zaustavlja, pokreće se sledeći (ili prethodni) kanal i prikazuje se info banner.
- **Granični uslovi:**
  - Kraj liste → Ciklični prelaz (*wrap-around*): sa poslednjeg kanala ide se na prvi i obrnuto.
  - Brzo višestruko pritiskanje (*rapid zapping*) → Sistem evidentira svaki pritisak ali **ne pokreće učitavanje** novog kanala dok korisnik ne prestane da pritiska taster. Tek nakon pauze od 500 ms od poslednjeg pritiska sistem učitava traženi kanal. Ovaj mehanizam sprečava uzaludne zahteve ka serveru usled brzog listanja, a vrednost 500 ms odabrana je jer je to minimalno realno vreme potrebno da HTTP klijent inicira i dobavi prvi segment novog HLS toka; kraće vrednosti (npr. 300 ms) nisu dovoljne da bi se razlikovala namera korisnika od slučajnog broja pritisaka.

---

#### US-03: Direktan unos broja kanala (Numeric Zapping)
- **Kao:** TV gledalac,
- **Želim da:** pomoću numeričkih tastera direktno ukucam redni broj kanala,
- **Kako bih:** odmah prešao na željeni kanal bez sekvencijalnog listanja.
- **Kriterijumi prihvatanja:**
  - *When* pritisnem numerički taster,
  - *Then* na ekranu se ispisuje uneta cifra u OSD polju,
  - *And* nakon isteka 2 sekunde od poslednjeg pritisnutog broja (ili momentalno na `ENTER`) sistem prebacuje na taj kanal.
- **Granični uslovi:**
  - Unet nepostojeći broj → Prikaz obaveštenja "Kanal ne postoji", sistem ostaje na trenutnom programu.

---

#### US-04: Lista servisa (Channel List)
- **Kao:** TV gledalac,
- **Želim da:** pritiskom na taster `L` otvorim pregled svih dostupnih kanala,
- **Kako bih:** imao pregled celokupne ponude i direktno izabrao kanal.
- **Kriterijumi prihvatanja:**
  - Prikazuje se vertikalna lista kanala sa vidljivim fokusom na trenutnom kanalu.
  - Lista prikazuje najviše **7 kanala istovremeno**; sa svakim pritiskom strelice lista se pomera tako da je fokusirani kanal uvek centriran (tj. prikazuju se 3 kanala iznad i 3 kanala ispod fokusiranog).
  - Navigacija strelicama GORE/DOLE, izbor na `ENTER`, zatvaranje bez promene na `ESC`.
  - Ciklična navigacija (*wrap-around*): na vrhu liste pritiskom strelice GORE fokus prelazi na poslednji kanal, a na dnu liste pritiskom strelice DOLE na prvi kanal.
- **Granični uslovi:**
  - Manje od 7 kanala u listi → Lista prikazuje sve kanale bez skrolovanja; centriranje se ne primenjuje.

---

#### US-05: Info banner kanala
- **Kao:** TV gledalac,
- **Želim da:** pritiskom na taster `I` ili automatski pri promeni kanala vidim informacije o emisijama,
- **Kako bih:** saznao šta se trenutno emituje, koliko traje i šta sledi.
- **Kriterijumi prihvatanja:**
  - Banner sadrži: redni broj i naziv kanala, naziv **trenutne** emisije sa satnicom (npr. 14:00 – 15:30), progress bar koji pokazuje koliko je emisije odgledano, naziv **sledeće** emisije sa vremenom početka.
  - Automatski nestaje nakon 5 sekundi ili pritiskom na `ESC` / `I`.
- **Granični uslovi:**
  - EPG podaci nedostupni → Prikazuje se naziv kanala uz status "Programske informacije nisu dostupne"; polja za emisije su prazna.

---

#### US-06: Regulacija i utišavanje zvuka
- **Kao:** TV gledalac,
- **Želim da:** tasterima `+` i `-` podešavam jačinu zvuka, a tasterom `M` trenutno utišam/uključim ton,
- **Kako bih:** kontrolisao nivo glasnoće u zavisnosti od ambijenta.
- **Kriterijumi prihvatanja:**
  - Pritisak na `+` / `-` menja volumen za korak od 5% i prikazuje **grafičku traku jačine zvuka** kao horizontalni OSD element (klizač od 0% do 100%) u donjem delu ekrana; traka **ostaje vidljiva 2 sekunde** od poslednjeg pritiska tastera za volumen, a zatim se automatski sakriva.
  - Pritisak na `M` aktivira Mute: zvuk se gasi, traka prikazuje ikonicu 🔇 i vrednost "Mute"; ponovni pritisak na `M` vraća zvuk na prethodnu jačinu i ažurira traku.
  - Ako je korisnik u Mute modu i pritisne `+` ili `-`: Mute se **automatski deaktivira**, volumen se podešava u traženom smeru od prethodne vrednosti (ne od 0%) i prikazuje se traka sa novim nivoom.
- **Granični uslovi:**
  - Volumen je na 100% i korisnik pritisne `+` → Nema promene; traka kratko trepne na maksimumu.
  - Volumen je na 0% i korisnik pritisne `-` → Nema promene; traka kratko trepne na minimumu.

---

#### US-07: Elektronski programski vodič (EPG)
- **Kao:** TV gledalac,
- **Želim da:** pritiskom na taster `G` vidim raspored emisija i po potrebi promenim kanal unutar EPG prikaza,
- **Kako bih:** planirao gledanje narednog sadržaja.
- **Kriterijumi prihvatanja:**
  - Otvara se prikaz sa hronološkom listom emisija za izabrani kanal (satnica i naziv), preuzet od OTT MW servera.
  - Navigacija strelicama omogućava kretanje kroz emisije i promenu kanala unutar EPG prikaza (prelazak na izabrani kanal na `ENTER`), zatvaranje na `ESC`.
- **Granični uslovi:**
  - EPG podaci nedostupni → Prikaz poruke "Programska šema nije dostupna".

---

### 2.2 Zaštićeno snimanje (Specifični zadatak O03)

#### US-08: Pokretanje zaštićenog snimanja live toka
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** pritiskom na taster `R` otvorim dijalog i pokrenem snimanje trenutnog programa na disk,
- **Kako bih:** sačuvao emitovani sadržaj isključivo u zaštićenom (enkriptovanom) obliku.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen i prati live TV program (dešifrovan ključem iz RAM-a),
  - *When* pritisne taster `R`,
  - *Then* video se NE pauzira, a pojavljuje se modalni dijalog za snimanje sa elementima:
    1. Polje za unos naziva datoteke (unapred popunjeno generisanim nazivom: `Kanal_YYYYMMDD_HHMMSS`; korisnik može da ga izmeni).
    2. Polje za odabir lokacije za čuvanje (podrazumevano lokacija iz podešavanja, inicijalno `./recordings/`; moguće uneti putanju ka eksternom medijumu/fleš disku).
    *(Napomena: Sistem čuva isključivo enkriptovani stream; nema opcije za snimanje u nezaštićenom formatu. Snimanje se može aktivirati isključivo nad live TV kanalom, a ne tokom reprodukcije već snimljenih sadržaja).*
  - *When* korisnik potvrdi unos na `ENTER`,
  - *Then* započinje upis enkriptovanih segmenata u datoteku, a na ekranu se aktivira trepćući crveni indikator `● REC`.
- **Granični uslovi:**
  - Korisnik pritisne `ESC` → Dijalog se zatvara, snimanje se **ne pokreće**.
  - Slobodan prostor na disku manji od **500 MB** pri pokretanju → Prikazuje se poruka "Nedovoljno prostora za snimanje", snimanje se ne pokreće.
  - Slobodan prostor na disku padne ispod **500 MB** tokom snimanja → Snimanje se **automatski prekida**, datoteka se bezbedno zatvara i prikazuje se poruka: "Snimanje prekinuto: nedovoljno prostora. Snimak je sačuvan do ovog trenutka."
  - Korisnik promeni kanal tokom snimanja (preko Zappera ili otvaranjem liste kanala i izborom drugog kanala) → Snimanje se ne prekida, već se u isti snimak nastavlja snimanje novog kanala na koji je korisnik prebacio.
  - Prekid mreže tokom snimanja → Na ekranu se prikazuje **"No Signal"** i to stanje ("No Signal") se hvata u samom snimku.
  - Korisnik pokuša pokretanje snimanja tokom reprodukcije postojećeg snimka → Snimanje se ne aktivira (dozvoljeno je isključivo nad live TV kanalom).

---

#### US-09: Pauziranje i nastavljanje snimanja
- **Kao:** TV gledalac,
- **Želim da:** tokom aktivnog snimanja mogu privremeno da pauziram snimanje i da ga nastavim,
- **Kako bih:** izbegao snimanje neželjenih delova programa bez gašenja cele sesije snimanja.
- **Kriterijumi prihvatanja:**
  - *Given* snimanje je aktivno (prikazan indikator `● REC`),
  - *When* pritisnem taster `SPACE`,
  - *Then* snimanje se pauzira: indikator prelazi u `⏸ PAUZA`, a segmenti se **ne upisuju** na disk,
  - *And* live reprodukcija na ekranu nastavlja normalno.
  - *When* ponovo pritisnem `SPACE`,
  - *Then* snimanje se nastavlja, indikator se vraća na `● REC` i novi segmenti se ponovo upisuju u istu datoteku.
- **Granični uslovi:**
  - Tokom pauze snimanja segment koji se emituje se gubi (nije u baferu) — ovo je poznato i očekivano ponašanje.

---

#### US-10: Zaustavljanje snimanja
- **Kao:** TV gledalac,
- **Želim da:** ponovnim pritiskom na taster `R` zaustavim snimanje,
- **Kako bih:** finalizovao i sačuvao datoteku snimka.
- **Kriterijumi prihvatanja:**
  - Indikator `● REC` se gasi, datoteka se bezbedno zatvara sa svim metapodacima.
  - Prikazuje se notifikacija: "Snimanje završeno. Snimak je sačuvan: `<naziv datoteke>`."

---

#### US-11: Pregled liste snimaka i izbor akcije
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** pritiskom na taster `P` (ili izborom opcije iz menija sa podešavanjima) otvorim listu svojih snimljenih sadržaja i odabirom snimka dobijem meni sa opcijama,
- **Kako bih:** jednostavno pokrenuo gledanje ili upravljao snimkom (kopiranje, sečenje, brisanje).
- **Kriterijumi prihvatanja:**
  - U listi su prikazani **isključivo snimci koje je snimio trenutno prijavljeni korisnik**.
  - Za svaki snimak prikazuju se metapodaci: naziv datoteke, naziv kanala, naziv emisije (iz EPG-a u trenutku snimanja), datum i vreme snimanja, trajanje snimka, status zaštite (Enkriptovano).
  - Prazna lista → Obaveštenje "Nema snimljenih sadržaja".
  - Kada korisnik fokusira željeni snimak i pritisne `ENTER`, na kraju reda/uz snimak se otvara **drop-down meni** sa sledećim opcijama:
    1. **Play** (reprodukcija snimka korišćenjem ključa iz RAM-a)
    2. **Copy** (kopiranje snimka na drugu lokaciju)
    3. **Cut** (sečenje početka ili kraja snimka)
    4. **Delete** (brisanje snimka)
  - Kroz opcije drop-down menija navigira se strelicama (`↑` / `↓`), potvrđuje sa `ENTER`, a tasterom `ESC` drop-down meni se zatvara (korak nazad na listu snimaka).
  - Pritiskom na `ESC` dok je lista otvorena korisnik ide korak nazad (na Live TV ili u meni podešavanja, u zavisnosti odakle je lista otvorena).
- **Granični uslovi:**
  - EPG podaci nisu bili dostupni u trenutku snimanja → Polje "Naziv emisije" prikazuje "Nepoznato".

---

#### US-12: Reprodukcija snimka — ISPRAVAN KLJUČ (Valid Key Demo)
- **Kao:** Prijavljeni vlasnik snimka sa odgovarajućim ključem u RAM-u,
- **Želim da:** izborom opcije **Play** u drop-down meniju nad snimkom odmah započnem gledanje,
- **Kako bih:** bez ponovnog unosa ključa reprodukovao zaštićeni sadržaj za koji imam pravo pristupa.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen (ispravan ključ i access token se nalaze u RAM-u) i otvorio je drop-down meni nad enkriptovanim snimkom,
  - *When* odabere opciju **Play** i pritisne `ENTER`,
  - *Then* sistem automatski primenjuje ključ iz RAM-a, dešifrovanje uspeva i počinje normalna reprodukcija zvuka i slike,
  - *And* dostupne su kontrole: pauza (`SPACE`), premotavanje (`←` / `→`) i korak nazad / izlaz na listu snimaka (`ESC`).

---

#### US-13: Prijava i zaštita sadržaja — POGREŠAN KLJUČ (Wrong Key Demo)
- **Kao:** Korisnik koji se prijavljuje na uređaj (pri pokretanju ili posle odjave),
- **Želim da:** sistem odbije prijavu kada unesem pogrešan ključ,
- **Kako bi:** neovlašćeni pristup programu i enkriptovanim snimcima bio sprečen.
- **Kriterijumi prihvatanja:**
  - *Given* uređaj je pokrenut ili je korisnik odjavljen i prikazan je ekran za prijavu (`US-01`),
  - *When* korisnik u ekranu za prijavu unese pogrešan ključ i pritisne `ENTER`,
  - *Then* prijava ne uspeva, ključ i access token se ne čuvaju u RAM-u, a pristup i reprodukcija programa i snimaka se **NE pokreću**,
  - *And* prikazuje se poruka: *"Niste uneli ispravne podatke za prijavu, pokušajte ponovo"*, dok ekran za prijavu ostaje aktivan.

---

#### US-14: Prijava i zaštita sadržaja — NEDOSTAJUĆI KLJUČ (Missing Key Demo)
- **Kao:** Neprijavljeni / odjavljeni korisnik bez aktivnog ključa za dešifrovanje i access token-a u RAM-u,
- **Želim da:** sistem ne dozvoli nastavak bez unetog ključa i potpuno blokira pristup programu i snimcima kada ključ nedostaje,
- **Kako bi:** enkriptovani program i snimci ostali zaštićeni sve dok se korisnik uspešno ne prijavi sa ispravnim podacima i ključem.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik nije prijavljen (ili se odjavio putem `US-15`), pa u RAM-u ne postoje ni ključ za dešifrovanje ni access token i prikazan je ekran za prijavu (`US-01`),
  - *When* korisnik pokuša da potvrdi prijavu (`ENTER`) sa **praznim poljem za ključ** (ili bilo kojim praznim obaveznim poljem za prijavu),
  - *Then* sistem detektuje nedostatak ključa/podataka, odbija prijavu i **NE dozvoljava pristup** Live TV programu niti listi/reprodukciji enkriptovanih snimaka,
  - *And* prikazuje se upozorenje: *"Ključ nedostaje! Unesite sve podatke za prijavu."* dok ekran za prijavu ostaje aktivan sve dok korisnik ne unese ispravne pristupne podatke i ključ.

---

### 2.3 Dodatne funkcionalnosti (Odjava, Upravljanje snimcima i Podešavanja)

#### US-15: Odjava korisnika (Log Out)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** se odjavim sa uređaja isključivo putem opcije *Log Out* u meniju sa podešavanjima,
- **Kako bih:** uklonio svoj ključ i access token iz RAM-a i onemogućio pristup programu i mojim snimcima drugim korisnicima, bez rizika od slučajne odjave pritiskom na taster.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen i nalazi se u meniju sa podešavanjima (`US-20`),
  - *When* u kategoriji *Recordings* odabere opciju **Log Out** i pritisne `ENTER`,
  - *Then* ključ za dešifrovanje i access token se brišu iz RAM-a, korisnik gubi pristup programu i snimcima, aktivna reprodukcija se prekida i sistem se vraća na početni ekran za prijavu (`US-01`).
- **Granični uslovi:**
  - Snimanje je aktivno u trenutku odjave → Prikazuje se dijalog za potvrdu; po potvrdi (`ENTER`) snimanje se bezbedno zaustavlja i datoteka čuva pre odjave, a na `ESC` se vraća korak nazad u meni bez odjave.

---

#### US-16: Brisanje snimljenog sadržaja
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** iz drop-down menija nad snimkom u listi snimaka odaberem opciju **Delete**,
- **Kako bih:** uklonio nepotrebne snimke i oslobodio prostor na disku.
- **Kriterijumi prihvatanja:**
  - *Given* otvorena je lista snimaka (u kojoj se prikazuju isključivo snimci trenutno prijavljenog korisnika) i otvoren je drop-down meni nad željenim snimkom (`US-11`),
  - *When* odaberem opciju **Delete** (`ENTER`),
  - *Then* prikazuje se dijalog za potvrdu: *"Obrisati snimak `<naziv>`? [ENTER - Da / ESC - Ne]"*,
  - *When* potvrdim sa `ENTER`, datoteka se trajno briše sa diska i lista snimaka se ažurira.
- **Granični uslovi:**
  - Pokušaj brisanja tuđeg snimka nije moguć jer su korisniku vidljivi i dostupni isključivo njegovi sopstveni snimci.
  - Korisnik pritisne `ESC` → Dijalog se zatvara i vraća korisnika korak nazad bez brisanja datoteke.

---

#### US-17: Premotavanje i skok kroz snimak
- **Kao:** TV gledalac tokom reprodukcije snimka,
- **Želim da:** strelicama LEVO / DESNO skačem po 5 sekundi unazad/unapred i vidim pregled frejmova pri držanju tastera,
- **Kako bih:** lako pronašao željenu scenu u snimku.
- **Kriterijumi prihvatanja:**
  - *Given* u toku je reprodukcija snimka (`US-12`),
  - *When* pritisnem strelicu `←` (LEVO), pozicija reprodukcije skače unazad za **-5 sekundi**; kada pritisnem `→` (DESNO), skače unapred za **+5 sekundi**.
  - *And* sistem primenjuje **debouncing na svakih 250 ms** prilikom uzastopnih pritisaka ili držanja tastera.
  - *And* dok korisnik **drži pritisnutu strelicu** (`←` ili `→`), na ekranu se na svakih 250 ms prikazuje **po jedan frejm** (vizuelni pregled pozicije), a puna reprodukcija se nastavlja po puštanju tastera.
- **Granični uslovi:**
  - Skok unazad na početku snimka (< 5s) → Pozicionira se na `00:00:00`.
  - Skok unapred pri kraju snimka → Pozicionira se na kraj snimka.

---

#### US-18: Kopiranje snimka na drugu lokaciju (Copy)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** iz drop-down menija nad snimkom u listi odaberem opciju **Copy** kako bih kopirao izabrani snimak na drugu lokaciju (npr. fleš memoriju),
- **Kako bih:** napravio rezervnu kopiju ili preneo zaštićeni snimak na drugi medijum.
- **Kriterijumi prihvatanja:**
  - *Given* otvorena je lista snimaka (`P` ili iz menija podešavanja) i otvoren je drop-down meni nad izabranim snimkom (`US-11`),
  - *When* odaberem opciju **Copy** (`ENTER`),
  - *Then* iskače pop-up dijalog koji prikazuje **trenutnu lokaciju** datoteke i polje za unos nove odredišne lokacije,
  - *When* unesem odredišnu putanju i potvrdim sa `ENTER`,
  - *Then* enkriptovani snimak se kopira na zadatu lokaciju uz prikaz potvrde o uspešnom kopiranju.
- **Granični uslovi:**
  - Odredišna putanja ne postoji ili nema dozvole za pisanje / dovoljno prostora → Prikazuje se poruka o grešci i kopiranje se otkazuje.
  - Pritisak na `ESC` → Pop-up dijalog se zatvara i vraća korisnika korak nazad bez kopiranja.

---

#### US-19: Sečenje dela snimka (Cut)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** iz drop-down menija nad snimkom u listi odaberem opciju **Cut** da bih skratio neželjeni deo sa početka ili kraja snimka,
- **Kako bih:** uklonio suvišne reklame ili uvod/odjavu i sačuvao samo željeni deo emisije.
- **Kriterijumi prihvatanja:**
  - *Given* u listi snimaka je otvoren drop-down meni nad željenim snimkom (`US-11`),
  - *When* odaberem opciju **Cut** (`ENTER`),
  - *Then* otvara se dijalog za sečenje gde biram stranu za odsecanje (**početak** ili **kraj** snimka) i zadajem vremensku granicu/trajanje dela koji se uklanja,
  - *When* potvrdim sa `ENTER`,
  - *Then* neželjeni deo sa početka ili kraja se uklanja, a skraćeni enkriptovani snimak se čuva sa ažuriranim trajanjem u metapodacima.
- **Granični uslovi:**
  - Zadata dužina sečenja je jednaka ili veća od ukupnog trajanja snimka → Prikazuje se greška i sečenje se odbija.
  - Pritisak na `ESC` → Dijalog se zatvara i vraća korisnika korak nazad bez izmene originalnog snimka.

---

#### US-20: Meni sa podešavanjima (Settings)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** pritiskom na taster `S` otvorim meni sa podešavanjima sistema i krećem se kroz njega uz povratak unazad pomoću `ESC`,
- **Kako bih:** prilagodio sliku, zvuk, opcije snimanja, pratio zauzeće memorije i odjavio se sa uređaja.
- **Kriterijumi prihvatanja:**
  - Pritiskom na `S` otvara se OSD meni podeljen u tri glavne kategorije (navigacija strelicama, potvrda `ENTER`):
    1. **Video:**
       - Podešavanje osvetljenja (Brightness)
       - Izbor rezolucije prikaza prozora (Resolution — menja rezoluciju prikaza prozora aplikacije, ne kvalitet samog OTT streama)
       - Podešavanje veličine fonta OSD teksta (Font Size)
       - Podešavanje kontrasta (Contrast)
    2. **Audio:**
       - Izbor audio profila (*Mono* ili *Stereo*)
       - Prikaz i regulacija nivoa pojačanja zvuka (Volume u %)
       - Sound output (prikazuje fiksnu vrednost: **Speaker**)
    3. **Recordings:**
       - *Počni snimanje* (pokreće isti tok kao taster `R` — `US-08`)
       - *Zakaži snimanje* (unos/izbor kanala ili emisije i termina početka i kraja snimanja)
       - *Prikaži listu snimljenih videa* (otvara listu snimaka kao taster `P` — `US-11`)
       - *Slobodna memorija:* prikaz slobodnog prostora na disku i preračunato u **raspoložive minute snimanja** na osnovu **trenutne rezolucije i bitrate-a**
       - *Zauzeta memorija:* prikaz ukupno zauzetog prostora sa pregledom **koliko je memorije zauzeo svaki pojedinačni korisnik**
       - *Podrazumevana lokacija/datoteka čuvanja:* podešavanje default direktorijuma u kojem se čuvaju svi snimci
       - *Log Out:* jedina opcija za odjavu korisnika sa sistema (`US-15`)
  - Taster `ESC` uvek vraća **jedan korak unazad** (Back): iz podešavanja konkretne opcije u podmeni kategorije, iz podmenija u glavni meni podešavanja, a iz glavnog menija podešavanja nazad u Live TV.

---

#### US-21: Zakazano snimanje (Scheduled Recording)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** unapred zakažem snimanje emisije/kanala ili termina i dobijem obaveštenje 30 sekundi pre početka snimanja,
- **Kako bih:** na vreme bio obavešten o početku snimanja i po potrebi potvrdio prebacivanje na zakazani kanal ili otkazao snimanje.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen i zakazao je snimanje putem opcije *Zakaži snimanje* u meniju sa podešavanjima (`US-20`),
  - *When* do početka zakazanog snimanja ostane **30 sekundi**, a korisnik je pri zakazivanju **izabrao kanal/emisiju** dok se trenutno reprodukuje **drugi kanal**,
  - *Then* na ekranu se prikazuje pop-up dijalog: *"Snimanje kreće za 30s na kanalu `<kanal>`, emisija `<emisija>`"* sa opcijama **OK** i **Cancel**:
    1. **OK** — korisnik potvrđuje zakazano snimanje; sistem prebacuje na zakazani kanal (5 sekundi pre početka snimanja) i započinje zaštićeno snimanje (koje se automatski zaustavlja u zadatom vremenu kraja),
    2. **Cancel** — zakazano snimanje se otkazuje, a korisnik ostaje na trenutnom kanalu.
  - *When* do početka zakazanog snimanja ostane **30 sekundi**, a korisnik se **već nalazi na zakazanom kanalu** (ili pri zakazivanju **nije izabrao kanal i emisiju**),
  - *Then* na ekranu se prikazuje samo pop-up obaveštenje: *"Kreće snimanje za 30s"*, a po isteku 30 sekundi automatski započinje zaštićeno snimanje (i automatski se zaustavlja u zadatom vremenu kraja).
- **Granični uslovi:**
  - Korisnik ne izabere nijednu opciju u pop-up dijalogu za promenu kanala → Automatski se bira **OK**, sistem prebacuje na zakazani kanal **5 sekundi pre početka snimanja** i po isteku 30 sekundi automatski započinje snimanje.
  - Korisnik je odjavljen → Nema pristup ključu ni access token-u, pa zakazano snimanje ne može da se pokrene bez aktivne prijave.

---

## 3. Tabela upravljanja tastaturom (Daljinski upravljač)

| Taster | Funkcionalnost | Kontekst |
| :--- | :--- | :--- |
| **GORE / DOLE** | Channel Up / Channel Down / Navigacija u meniju i drop-down listi | Live TV Zapper / Meni |
| **LEVO / DESNO** | Premotavanje (-5s / +5s, držanje za frejmove) / Navigacija | Reprodukcija snimka / Meni |
| **0 – 9** | Direktan unos broja kanala / unos cifara | Live TV Zapper / Dijalog |
| **ENTER** | Potvrda unosa / Otvaranje drop-down menija nad snimkom / Izbor opcije | Globalno |
| **ESC** | Korak nazad (Back) — iz podmenija/dijaloga/drop-down menija, iz menija u Live TV, izlaz iz reprodukcije snimka | Globalno |
| **L** | Otvaranje / zatvaranje liste kanala | Live TV |
| **I** | Prikaz / gašenje info bannera | Live TV |
| **G** | Otvaranje EPG programskog vodiča | Live TV |
| **S** | Otvaranje / zatvaranje menija sa podešavanjima | Live TV / Globalno |
| **+ / -** | Pojačavanje / stišavanje zvuka | Globalno |
| **M** | Mute / Unmute zvuka | Globalno |
| **R** | Start snimanja (otvara dijalog) / Stop snimanja | Live TV |
| **P** | Otvaranje liste snimaka | Live TV |
| **SPACE** | Pauza / Nastavak snimanja (tokom REC) | Aktivno snimanje |
| **SPACE** | Pauza / Nastavak reprodukcije snimka | Reprodukcija snimka |
| **Slova (a-z)** | Unos teksta (login podaci, naziv datoteke, putanja) | Dijaloški prozori |

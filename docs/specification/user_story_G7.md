# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje
**Dokument:** Korisničke priče (User Stories)
**Oznaka projekta:** O03 | **Grupa:** G7
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)
**Datum:** 25.11.2026. | **Verzija:** 1.6 (Finalna)

---

## 1. Kontekst i Razgraničenje Sistema

### 1.1 Profil korisnika
Krajnji korisnik (pretplatnik / gledalac TV programa) koji koristi PC/Linux uređaj povezan na ekran/TV. Korisnik nema inženjersko znanje o mrežnim protokolima ili kriptografskim primitivama. Njegov cilj je jednostavno praćenje TV programa uz jednokratnu prijavu na sistem i bezbedno arhiviranje odabranog sadržaja uz zaštitu njegovim korisničkim ključem.

### 1.2 Ulazi u sistem
- **Korisnički unos:** Tastatura koja zamenjuje daljinski upravljač — strelice, numerički tasteri, kontrolni tasteri i alfanumerički tasteri za unos korisničkih podataka (login) i teksta u dijalozima.
- **Mrežni metapodaci:** Podaci od OTT Middleware (MW) servera koji sadrže listu kanala, programsku šemu (EPG), odgovor na autentifikaciju (deterministički token korisnika) i korisnički ključ za dešifrovanje (dobija se slanjem tokena).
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
- **Želim da:** samo pri prvoj prijavi unesem svoje pristupne podatke, a da pri svakom sledećem pokretanju odmah gledam program,
- **Kako bih:** dobio pristup zaštićenom programu bez stalnog ponovnog unosa korisničkog imena i lozinke.
- **Kriterijumi prihvatanja:**
  - **Prva prijava (na uređaju ne postoji sačuvan token):**
    - *Given* uređaj/aplikacija je pokrenuta i na disku ne postoji token,
    - *When* se prikaže OSD ekran za prijavu i korisnik unese korisničko ime i lozinku (bez unosa ključa) i pritisne `ENTER`,
    - *Then* headend proverava podatke i u slučaju uspeha vraća **token**, koji se čuva na disku uređaja.
    - Za iste korisničko ime i lozinku headend **uvek vraća isti (deterministički) token**; iz tokena se ne mogu dobiti korisničko ime i lozinka, ali se iz korisničkog imena i lozinke uvek dobija isti token.
  - **Pokretanje sa sačuvanim tokenom (korisnik je ranije bio prijavljen):**
    - *Given* na disku postoji sačuvan token,
    - *When* se aplikacija pokrene,
    - *Then* ekran za prijavu se **ne prikazuje**.
  - **Dobijanje ključa i reprodukcija (u oba slučaja):**
    - Sistem šalje token serveru i dobija **korisnički ključ** za dešifrovanje (svaki korisnik ima svoj ključ); ključ se čuva **isključivo u radnoj memoriji (RAM)** i ne upisuje se na disk,
    - *And* sistem preuzima enkriptovani live stream sa servera, dešifruje ga u hodu pomoću ključa iz RAM-a i započinje reprodukciju poslednjeg gledanog (ili prvog) kanala,
    - *And* prikazuje se info banner u trajanju od 5 sekundi sa imenom kanala, trenutnom emisijom i sledećom emisijom.
- **Granični uslovi:**
  - Neispravni kredencijali pri prijavi → Na ekranu se ispisuje: *"Pogrešni podaci, pokušajte ponovo"*, ekran za prijavu ostaje aktivan i reprodukcija se ne pokreće sve dok se ne unesu ispravni podaci.
  - Server odbije sačuvani token (istekao ili nevažeći) → Prikazuje se poruka o grešci *"Neispravni login podaci"*; reprodukcija se ne pokreće, a korisnik se ponovo prijavljuje preko opcije *Log Out* (`US-15`).
  - Server nedostupan, nema odgovora na prijavu, lista kanala prazna ili dođe do prekida mreže tokom gledanja → Na ekranu se prikazuje poruka **"No Signal"**.
  - Tokom gledanja se prekine internet veza, a u međuvremenu se korisnički ključ na serveru promeni → Sistem tiho šalje token, preuzima novi ključ u RAM i reprodukcija se nastavlja (detaljno u `US-13`).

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
  - Korisnik pokuša promenu kanala tokom snimanja → Dijalog upozorenja: *"Snimanje je u toku. Prekinuti snimanje? [ENTER - Da / ESC - Ne]"*.
    - `ENTER` (Da) → Snimanje se zaustavlja i snimak se čuva na isti način kao u `US-10` (uz notifikaciju o sačuvanom snimku), a zatim se prelazi na traženi kanal.
    - `ESC` (Ne) → Dijalog se zatvara, snimanje se nastavlja i sistem ostaje na trenutnom kanalu.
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
  - Pri čuvanju snimka u njegove metapodatke upisuje se **korisničko ime** korisnika koji ga je snimio.
  - U listi su prikazani **isključivo snimci čije je upisano korisničko ime isto kao korisničko ime trenutno prijavljenog korisnika**.
  - Za svaki snimak prikazuju se metapodaci: naziv datoteke, naziv kanala, naziv emisije (iz EPG-a u trenutku snimanja), datum i vreme snimanja, trajanje snimka, status zaštite (Enkriptovano).
  - Prazna lista → Obaveštenje "Nema snimljenih sadržaja".
  - Kada korisnik fokusira željeni snimak i pritisne `ENTER`, na kraju reda/uz snimak se otvara **drop-down meni** sa sledećim opcijama:
    1. **Play** (reprodukcija snimka korišćenjem ključa iz RAM-a — `US-12`)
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
  - *Given* korisnik je prijavljen (korisnički ključ se nalazi u RAM-u) i otvorio je drop-down meni nad enkriptovanim snimkom,
  - *When* odabere opciju **Play** i pritisne `ENTER`,
  - *Then* sistem direktno primenjuje jedan korisnički ključ iz RAM-a (nema tabele ključeva po sekcijama), dešifrovanje uspeva i počinje normalna reprodukcija zvuka i slike,
  - *And* dostupne su kontrole: pauza (`SPACE`), premotavanje (`←` / `→`) i korak nazad / izlaz na listu snimaka (`ESC`).

---

#### US-13: Promena ključa tokom loše konekcije — POGREŠAN KLJUČ (Wrong Key Demo)
- **Kao:** Prijavljeni TV gledalac koji gleda Live TV,
- **Želim da:** se reprodukcija ne raspadne kada se moj ključ promeni dok je internet veza u prekidu,
- **Kako bih:** nastavio gledanje bez ikakve intervencije, iako je sistem neko vreme pokušavao da dešifruje pakete pogrešnim (starim) ključem.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik gleda Live TV dešifrovan ključem iz RAM-a,
  - *And* internet veza se prekine, a u međuvremenu se korisnički ključ na serveru promeni (klijent tu promenu propusti),
  - *When* se veza vrati i paketi enkriptovani novim ključem ponovo pristižu,
  - *Then* sistem pokušava da ih dešifruje starim ključem, otkriva da ključ ne odgovara,
  - *And* **tiho** (bez poruke korisniku) ponovo šalje token serveru, dobija novi ključ, zamenjuje stari ključ novim u RAM-u i nastavlja reprodukciju,
  - *And* reprodukcija se ne raspada (nema rušenja aplikacije ni trajno oštećene slike/zvuka).
- **Napomena za demonstraciju:** Na odbrani se pokazuje da stream nastavlja normalno posle promene ključa propuštene zbog loše konekcije.

---

#### US-14: Reprodukcija snimka — NEDOSTAJUĆI KLJUČ (Missing Key Demo)
- **Kao:** Prethodno prijavljen korisnik (token postoji na disku) koji je pokrenuo aplikaciju bez internet veze,
- **Želim da:** sistem jasno zabrani reprodukciju snimka kada ključ ne može da se preuzme,
- **Kako bi:** enkriptovani snimak ostao zaštićen ako ključ nije prisutan u RAM-u.
- **Kriterijumi prihvatanja:**
  - *Given* na disku postoji sačuvan token, ali pri pokretanju aplikacije nema internet veze, pa sistem ne može da tokenom preuzme ključ sa servera (u RAM-u nema ključa),
  - *Then* za Live TV se prikazuje poruka **"No Signal"** (kao u `US-01`),
  - *And* lista snimaka (`US-11`) je dostupna,
  - *When* korisnik iz drop-down menija nad snimkom odabere **Play** (`ENTER`),
  - *Then* sistem detektuje nedostatak ključa u RAM-u i reprodukcija se **NE pokreće**,
  - *And* prikazuje se upozorenje: *"Ključ nedostaje! Reprodukcija nije moguća."*, a pritiskom na `ESC` korisnik se vraća korak nazad na listu snimaka.

---

### 2.3 Dodatne funkcionalnosti (Odjava, Upravljanje snimcima i Podešavanja)

#### US-15: Odjava korisnika (Log Out)
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** se odjavim sa uređaja isključivo putem opcije *Log Out* u meniju sa podešavanjima,
- **Kako bih:** uklonio svoj token sa diska i ključ iz RAM-a i onemogućio pristup programu i mojim snimcima drugim korisnicima, bez rizika od slučajne odjave pritiskom na taster.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen i nalazi se u meniju sa podešavanjima (`US-20`),
  - *When* u kategoriji *Recordings* odabere opciju **Log Out** i pritisne `ENTER`,
  - *Then* token se briše sa diska, ključ za dešifrovanje se briše iz RAM-a, aktivna reprodukcija se prekida i sistem se vraća na ekran za prijavu (`US-01`),
  - *And* pri sledećem pokretanju aplikacije prikazuje se ekran za prijavu.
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
  - Skok unapred pri kraju snimka → Pozicionira se na kraj snimka ili bezbedno zaustavlja reprodukciju.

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
       - *Zakaži snimanje* (ručni unos kanala i termina početka i kraja snimanja — `US-21`)
       - *Zakazana snimanja* (pregled i otkazivanje zakazanih termina — `US-21`)
       - *Prikaži listu snimljenih videa* (otvara listu snimaka kao taster `P` — `US-11`)
       - *Slobodna memorija:* prikaz slobodnog prostora na disku i preračunato u **raspoložive minute snimanja** na osnovu **trenutne rezolucije i bitrate-a streama**
       - *Zauzeta memorija:* prikaz ukupno zauzetog prostora sa pregledom **koliko je memorije zauzeo svaki pojedinačni korisnik**
       - *Podrazumevana lokacija/datoteka čuvanja:* podešavanje default direktorijuma u kojem se čuvaju svi snimci
       - *Log Out:* jedina opcija za odjavu korisnika sa sistema (`US-15`)
  - Taster `ESC` uvek vraća **jedan korak unazad** (Back): iz podešavanja konkretne opcije u podmeni kategorije, iz podmenija u glavni meni podešavanja, a iz glavnog menija podešavanja nazad u Live TV.

---

#### US-21: Zakazivanje snimanja
- **Kao:** Prijavljeni TV gledalac,
- **Želim da:** u meniju sa podešavanjima ručno zakažem snimanje izabranog kanala u zadatom terminu,
- **Kako bih:** snimio emisiju bez potrebe da u trenutku njenog početka ručno pokrećem snimanje.
- **Kriterijumi prihvatanja:**
  - *Given* korisnik je prijavljen i nalazi se u meniju *Settings → Recordings* (`US-20`),
  - *When* odabere opciju *Zakaži snimanje* (`ENTER`),
  - *Then* otvara se dijalog sa poljima: kanal, datum, vreme početka, vreme kraja, naziv datoteke i lokacija za čuvanje (kao u `US-08`),
  - *When* popuni polja i potvrdi sa `ENTER`,
  - *Then* termin se čuva u listi zakazanih snimanja trenutno prijavljenog korisnika.
  - **Upozorenje pre početka:** 1 minut pre početka termina prikazuje se dijalog: *"Zakazano snimanje kanala '<naziv kanala>' počinje za minut. Pređite na kanal '<naziv kanala>' ili otkažite snimanje."*
    - Dijalog ima dva dugmeta — **Pređi** i **Otkaži** — između kojih se bira strelicama, a potvrđuje sa `ENTER`.
    - U dijalogu je prikazan tajmer koji odbrojava do početka, uz poruku da će sistem automatski preći na kanal ako snimanje ne bude otkazano.
    - `ESC` ima istu ulogu kao dugme **Otkaži**.
    - **Pređi** ili istek tajmera → sistem prelazi na zakazani kanal i u trenutku početka termina pokreće snimanje.
    - **Otkaži** / `ESC` → zakazano snimanje se otkazuje, korisnik ostaje na trenutnom kanalu.
  - Tokom zakazanog snimanja važe ista pravila kao kod ručnog snimanja (`US-08`–`US-10`); po isteku vremena kraja snimanje se automatski zaustavlja i snimak čuva kao u `US-10`.
  - **Pregled zakazanih snimanja:** U *Settings → Recordings → Zakazana snimanja* korisnik vidi listu svojih zakazanih termina i može da otkaže (obriše) izabrani termin pre njegovog početka.
- **Granični uslovi:**
  - Neispravan unos pri potvrdi dijaloga (`ENTER`) → Zakazivanje se ne prihvata; prikazuje se poruka koja navodi **koji uslov nije zadovoljen**, a korisnik ostaje u dijalogu (sa sačuvanim unetim vrednostima) da ispravi unos. Proveravaju se uslovi:
    - vreme početka je u prošlosti,
    - vreme kraja je pre vremena početka,
    - slobodan prostor na izabranoj lokaciji je manji od **500 MB**.
  - Novi termin se preklapa sa već zakazanim snimanjem → Zakazivanje se odbija uz poruku o preklapanju; postojeći termin ostaje nepromenjen.
  - U trenutku upozorenja je aktivno ručno snimanje (`R`) → U dijalogu upozorenja korisnik bira: **Pređi** (ručno snimanje se zaustavlja i čuva kao u `US-10`, zatim kreće zakazano) ili **Otkaži** (ručno snimanje se nastavlja, zakazano se otkazuje).
  - U trenutku početka korisnik nije prijavljen (na uređaju nema sačuvanog tokena) ili je uređaj ugašen → Snimanje se preskače i označava kao propušteno; korisnik se o propuštenom snimanju obaveštava pri sledećoj prijavi.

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
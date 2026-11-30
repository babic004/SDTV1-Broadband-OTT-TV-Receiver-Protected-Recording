# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Zahtevi visokog nivoa (*High-Level Requirements — HLR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 3.0

---

## 1. Svrha i struktura dokumenta

Ovaj dokument definiše zahteve visokog nivoa (Faza 2 V-modela) za projekat **O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje**. Za razliku od detaljnih funkcionalnih i tehničkih zahteva, zahtevi u ovom dokumentu pisani su **iz perspektive krajnjeg korisnika (TV gledaoca)** koji ne poznaje unutrašnji način rada sistema — oni opisuju *šta* sistem omogućava korisniku i pod kojim opštim pravilima radi, bez navođenja tehničkih mehanizama i detalja implementacije.

Radi jasnoće i pravilnog nivoa apstrakcije, srodne mogućnosti objedinjene su u **11 zahteva visokog nivoa (`HLR-01`–`HLR-11`)** po korisničkim ciljevima, granicama sistema i osnovnim ograničenjima. Svaki zahtev visokog nivoa mapira se na više korisničkih priča (`US-XX`) i više slučajeva korišćenja (`UC-XX`), čime je obezbeđena potpuna pokrivenost svih 20 korisničkih priča (`US-01`–`US-20`) i svih 8 slučajeva korišćenja (`UC-01`–`UC-08`).

Dokument zadržava podelu u tri kategorije:
1. **Zahtevi koji proizilaze iz korisničkih ciljeva** (`HLR-01`–`HLR-06`) — opisuju vrednost i mogućnosti koje gledalac koristi na prijemniku;
2. **Zahtevi koji proizilaze iz razgraničenja sistema** (`HLR-07`–`HLR-08`) — određuju spoljašnje granice sistema prema korisniku, internet TV servisima i unutrašnjem skladištu uređaja;
3. **Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja** (`HLR-09`–`HLR-11`) — definišu opšte okruženje izvršavanja, pravila zaštite snimljenog sadržaja i očuvanje kvaliteta reprodukcije.

Svaki zahtev opisan je kroz kolone: **HLR ID**, **Naslov**, **Opis**, **Prioritet** (`Obavezno` ili `Proširenje`) i **Sledljivost** (`US-XX`, `UC-XX`). Osnovna mogućnost bezbedne odjave kroz podešavanja pripada obaveznom obimu (`HLR-01`), dok su puna podešavanja prikaza, zvuka, pregleda prostora i zakazivanja snimanja obuhvaćena kao proširenje (`HLR-06`).

---

## 2. Pregled zahteva visokog nivoa

### 2.1 Zahtevi koji proizilaze iz korisničkih ciljeva

| HLR ID | Naslov | Opis | Prioritet | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-01** | Prijava korisnika, automatsko prepoznavanje i bezbedna odjava | Sistem treba da omogući prijavljivanje korisnika sopstvenim nalogom pri prvom korišćenju i automatsko prepoznavanje pri ponovnom pokretanju uređaja, kao i bezbednu odjavu isključivo kroz meni sa podešavanjima radi sprečavanja slučajne odjave i zaštite pristupa programu i snimcima korisnika. | Obavezno | `US-01`, `US-14`, `UC-01`, `UC-08` |
| **HLR-02** | Praćenje TV programa uživo, promena kanala i pregled programskih informacija | Sistem treba da omogući praćenje TV programa uživo sa mogućnošću brze promene kanala (listanjem, direktnim unosom broja ili izborom iz liste kanala), pregleda informacija o trenutnoj i narednoj emisiji, korišćenja elektronskog programskog vodiča (EPG) i podešavanja jačine ili utišavanja zvuka. | Obavezno | `US-01`, `US-02`, `US-03`, `US-04`, `US-05`, `US-06`, `US-07`, `UC-01`, `UC-02`, `UC-03` |
| **HLR-03** | Enkriptovano snimanje TV programa uživo sa zaštitom od gubitka podataka | Sistem treba da omogući trenutno enkriptovano snimanje TV programa uživo bez prekidanja gledanja i bez prekida pri promeni kanala, uz pauziranje, nastavljanje i zaustavljanje sa mogućnošću izmene naziva i interne lokacije čuvanja, kao i zaštitu snimka od gubitka podataka pri naglom prekidu napajanja, manjku prostora ili odjavi. | Obavezno | `US-08`, `US-09`, `US-10`, `UC-02`, `UC-04`, `UC-08` |
| **HLR-04** | Pregled, zaštićena reprodukcija (online i offline) i brisanje sopstvenih snimaka | Sistem treba da omogući prijavljenom korisniku pregled liste isključivo svojih snimaka, reprodukciju sa brzim premotavanjem uz vizuelni pregled kadrova i bez internet veze, blokiranje gledanja snimka ako podaci o zaštiti nedostaju ili nisu ispravni, kao i trajno brisanje nepotrebnih snimaka uz potvrdu. | Obavezno | `US-11`, `US-12`, `US-13`, `US-15`, `US-16`, `UC-01`, `UC-06`, `UC-07` |
| **HLR-05** | Organizacija i skraćivanje sačuvanih snimaka na uređaju | Sistem treba da omogući prijavljenom korisniku kopiranje izabranog zaštićenog snimka na drugu lokaciju unutar samog uređaja (bez iznošenja na prenosive medijume) i skraćivanje suvišnih delova sa početka ili kraja snimka uz očuvanje njegove zaštite. | Proširenje | `US-17`, `US-18`, `UC-06`, `UC-07` |
| **HLR-06** | Prilagođavanje podešavanja uređaja i zakazivanje snimanja | Sistem treba da omogući prijavljenom korisniku da na jednom mestu prilagodi prikaz slike, zvuk i opcije snimanja uz uvid u raspoloživi i zauzeti prostor na uređaju, kao i da unapred zakaže snimanje željenih emisija, pregleda i otkazuje zakazane termine i dobije obaveštenje pred početak snimanja. | Proširenje | `US-19`, `US-20`, `UC-05`, `UC-08` |

---

### 2.2 Zahtevi koji proizilaze iz razgraničenja sistema

| HLR ID | Naslov | Opis | Prioritet | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-07** | Upravljanje putem tastature i isporuka slike i zvuka korisniku | Sistem treba da prihvata sve komande korisnika preko tastature u ulozi daljinskog upravljača (sa doslednim povratkom za jedan korak unazad) i da prikazuje TV sliku, menije i obaveštenja na povezanom ekranu ili TV-u, uz reprodukciju zvuka na zvučnicima uređaja. | Obavezno | `US-01`–`US-20`, `UC-01`–`UC-08` |
| **HLR-08** | Razmena sadržaja sa spoljnim TV servisima i oslanjanje na interno skladište | Sistem treba da preuzima TV kanale uživo, listu kanala, programske vodiče i potvrdu prava pristupa preko internet veze od spoljnih TV servisa (uz jasno obaveštenje korisnika pri prekidu signala ili mreže), dok se svi snimci, podešavanja i podaci o pristupu čuvaju isključivo u unutrašnjoj memoriji uređaja, bez upotrebe prenosivih medijuma. | Obavezno | `US-01`, `US-04`, `US-05`, `US-07`, `US-08`, `US-10`, `US-13`, `US-17`, `US-19`, `US-20`, `UC-01`, `UC-02`, `UC-04`, `UC-05`, `UC-06`, `UC-07`, `UC-08` |

---

### 2.3 Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja

| HLR ID | Naslov | Opis | Prioritet | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-09** | Rad u Linux i Web okruženju uz neprekidnu odzivnost interfejsa | Sistem treba da funkcioniše kao softverski internet TV prijemnik u Linux okruženju sa veb-zasnovanim korisničkim interfejsom (bez oslanjanja na klasičan antenski ili kablovski TV hardver i komercijalne sisteme zaštite) i da obezbedi trenutnu odzivnost na komande korisnika bez blokiranja pri promeni kanala, učitavanju ili snimanju. | Obavezno | `US-01`, `US-02`, `US-03`, `US-04`, `US-07`, `US-08`, `US-16`, `US-18`, `UC-01`, `UC-02`, `UC-04`, `UC-06`, `UC-07` |
| **HLR-10** | Zaštita snimljenog sadržaja, izolacija korisnika i trajnost zaštite | Sistem treba da obezbedi da svi snimci budu sačuvani isključivo u enkriptovanom obliku na samom uređaju (bez mogućnosti prenošenja na eksterne medijume) i vidljivi samo svom vlasniku, pri čemu podaci o zaštiti snimaka ostaju sačuvani i nakon odjave korisnika kako bi postojeći snimci ostali dostupni i van mreže, a uklanjaju se tek brisanjem samog snimka. | Obavezno | `US-08`, `US-10`, `US-11`, `US-12`, `US-13`, `US-14`, `US-15`, `US-17`, `US-18`, `UC-04`, `UC-06`, `UC-07`, `UC-08` |
| **HLR-11** | Očuvanje usklađenosti i neprekidnosti slike i zvuka | Sistem treba da tokom gledanja programa uživo, promene kanala tokom aktivnog snimanja, kao i pri reprodukciji, premotavanju i skraćivanju snimaka očuva neprekidnost sadržaja i međusobnu usklađenost slike i zvuka. | Obavezno | `US-01`, `US-02`, `US-06`, `US-08`, `US-12`, `US-16`, `US-18`, `UC-01`, `UC-02`, `UC-03`, `UC-04`, `UC-06`, `UC-07` |

# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Zahtevi visokog nivoa (*High-Level Requirements — HLR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 3.1

---

## 1. Svrha i struktura dokumenta

Ovaj dokument definiše zahteve visokog nivoa (Faza 2 V-modela) za projekat **O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje**. Za razliku od detaljnih funkcionalnih i tehničkih zahteva, zahtevi u ovom dokumentu pisani su **iz perspektive krajnjeg korisnika (TV gledaoca)** koji ne poznaje unutrašnji način rada sistema — oni opisuju *šta* sistem omogućava korisniku i pod kojim opštim pravilima radi, bez navođenja tehničkih mehanizama i detalja implementacije.

Radi jasnoće i pravilnog nivoa apstrakcije, srodne mogućnosti objedinjene su u **11 zahteva visokog nivoa (`HLR-01`–`HLR-11`)** prema korisničkim ciljevima, granicama sistema i osnovnim ograničenjima. Svaki zahtev povezan je sa korisničkim pričama (`US-XX`) i slučajevima korišćenja (`UC-XX`), čime su obuhvaćene korisničke priče `US-01`–`US-20` i slučajevi korišćenja `UC-01`–`UC-08`.

Dokument zadržava podelu u tri kategorije:
1. **Zahtevi koji proizilaze iz korisničkih ciljeva** (`HLR-01`–`HLR-06`) — opisuju vrednost i mogućnosti koje gledalac koristi na prijemniku;
2. **Zahtevi koji proizilaze iz razgraničenja sistema** (`HLR-07`–`HLR-08`) — određuju spoljašnje granice sistema prema korisniku, internet TV servisima i unutrašnjem skladištu uređaja;
3. **Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja** (`HLR-09`–`HLR-11`) — definišu okruženje izvršavanja, zaštitu snimljenog sadržaja i očuvanje kvaliteta reprodukcije.

Svaki zahtev opisan je kroz kolone: **HLR ID**, **Naslov**, **Opis**, **Prioritet** (`Obavezno` ili `Proširenje`) i **Sledljivost** (`US-XX`, `UC-XX`). Osnovna mogućnost bezbedne odjave kroz podešavanja pripada obaveznom obimu (`HLR-01`), dok su puna podešavanja prikaza, zvuka, pregleda prostora i zakazivanja snimanja obuhvaćena kao proširenje (`HLR-06`).

---

## 2. Pregled zahteva visokog nivoa

### 2.1 Zahtevi koji proizilaze iz korisničkih ciljeva

| HLR ID     | Naslov                                   | Opis                                                                                                                                                                                                                                                                                   | Prioritet  | Sledljivost                                                                              |
| :--------- | :--------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :--------- | :--------------------------------------------------------------------------------------- |
| **HLR-01** | Prijava i odjava korisnika               | Sistem treba da omogući prijavljivanje korisnika sopstvenim nalogom pri prvom korišćenju, automatsko prepoznavanje pri ponovnom pokretanju uređaja i bezbednu odjavu iz menija sa podešavanjima, radi sprečavanja slučajne odjave i zaštite pristupa programu i snimcima.              | Obavezno   | `US-01`, `US-14`, `UC-01`, `UC-08`                                                       |
| **HLR-02** | Gledanje TV programa i pregled vodiča    | Sistem treba da omogući gledanje programa uživo, promenu kanala listanjem, unosom broja ili izborom iz liste, pregled informacija o emisijama i elektronskog programskog vodiča (EPG), kao i podešavanje jačine ili utišavanje zvuka.                                                  | Obavezno   | `US-01`, `US-02`, `US-03`, `US-04`, `US-05`, `US-06`, `US-07`, `UC-01`, `UC-02`, `UC-03` |
| **HLR-03** | Snimanje programa uživo                  | Sistem treba da omogući početak snimanja bez prekida gledanja ili promene kanala, pauziranje, nastavljanje i zaustavljanje snimanja, kao i izmenu naziva i lokacije snimka na uređaju. Snimak treba da ostane sačuvan pri prekidu napajanja, nedostatku prostora ili odjavi korisnika. | Obavezno   | `US-08`, `US-09`, `US-10`, `UC-02`, `UC-04`, `UC-08`                                     |
| **HLR-04** | Pregled, reprodukcija i brisanje snimaka | Sistem treba da omogući korisniku pregled svojih snimaka i reprodukciju sa brzim premotavanjem i prikazom kadrova bez internet veze. Reprodukcija se blokira ako podaci o zaštiti nedostaju ili nisu ispravni, a trajno brisanje snimka zahteva potvrdu.                               | Obavezno   | `US-11`, `US-12`, `US-13`, `US-15`, `US-16`, `UC-01`, `UC-06`, `UC-07`                   |
| **HLR-05** | Kopiranje i skraćivanje snimaka          | Sistem treba da omogući korisniku kopiranje zaštićenog snimka na drugu lokaciju unutar uređaja i uklanjanje suvišnih delova sa početka ili kraja snimka, uz očuvanje zaštite snimka.                                                                                                   | Proširenje | `US-17`, `US-18`, `UC-06`, `UC-07`                                                       |
| **HLR-06** | Podešavanja i zakazivanje snimanja       | Sistem treba da omogući korisniku podešavanje slike i zvuka, pregled zauzetog i raspoloživog prostora, zakazivanje i otkazivanje snimanja i obaveštenje pred početak zakazanog snimanja.                                                                                               | Proširenje | `US-19`, `US-20`, `UC-05`, `UC-08`                                                       |

---

### 2.2 Zahtevi koji proizilaze iz razgraničenja sistema

| HLR ID | Naslov | Opis | Prioritet | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-07** | Upravljanje tastaturom i prikaz na uređaju | Sistem treba da prima komande korisnika preko tastature koja služi kao daljinski upravljač, uključujući povratak za jedan korak, i da prikazuje sliku, menije i obaveštenja na povezanom ekranu ili TV-u uz reprodukciju zvuka na zvučnicima uređaja. | Obavezno | `US-01`–`US-20`, `UC-01`–`UC-08` |
| **HLR-08** | TV servisi i lokalno skladištenje | Sistem treba da preuzima kanale, liste kanala, programske vodiče i potvrde prava pristupa preko interneta od spoljnih TV servisa, uz obaveštenje korisnika pri prekidu veze ili signala. Snimci, podešavanja i podaci o pristupu čuvaju se u internoj memoriji uređaja. | Obavezno | `US-01`, `US-04`, `US-05`, `US-07`, `US-08`, `US-10`, `US-13`, `US-17`, `US-19`, `US-20`, `UC-01`, `UC-02`, `UC-04`, `UC-05`, `UC-06`, `UC-07`, `UC-08` |

---

### 2.3 Zahtevi koji proizilaze iz osnovnih tehničkih ograničenja

| HLR ID | Naslov | Opis | Prioritet | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **HLR-09** | Rad u Linux i Web okruženju uz neprekidnu odzivnost interfejsa | Sistem treba da radi kao softverski internet TV prijemnik u Linux okruženju sa veb korisničkim interfejsom, bez klasičnog antenskog ili kablovskog TV hardvera i komercijalnih sistema zaštite. Interfejs treba da ostane odzivan na komande korisnika tokom promene kanala, učitavanja i snimanja. | Obavezno | `US-01`, `US-02`, `US-03`, `US-04`, `US-07`, `US-08`, `US-16`, `US-18`, `UC-01`, `UC-02`, `UC-04`, `UC-06`, `UC-07` |
| **HLR-10** | Zaštita i vlasništvo nad snimcima | Sistem treba da čuva snimke u enkriptovanom obliku i omogući pristup samo njihovim vlasnicima. Podaci o zaštiti čuvaju se i nakon odjave, tako da reprodukcija postojećih snimaka radi bez internet veze; uklanjaju se tek brisanjem snimka. | Obavezno | `US-08`, `US-10`, `US-11`, `US-12`, `US-13`, `US-14`, `US-15`, `US-17`, `US-18`, `UC-04`, `UC-06`, `UC-07`, `UC-08` |
| **HLR-11** | Očuvanje usklađenosti i neprekidnosti slike i zvuka | Sistem treba da tokom gledanja programa uživo, promene kanala tokom aktivnog snimanja, kao i pri reprodukciji, premotavanju i skraćivanju snimaka očuva neprekidnost sadržaja i međusobnu usklađenost slike i zvuka. | Obavezno | `US-01`, `US-02`, `US-06`, `US-08`, `US-12`, `US-16`, `US-18`, `UC-01`, `UC-02`, `UC-03`, `UC-04`, `UC-06`, `UC-07` |

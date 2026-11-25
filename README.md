# Broadband OTT TV Receiver with Protected Recording

## 1. O projektu

Ovaj projekat predstavlja razvoj softverskog Broadband OTT TV prijemnika sa podrškom za zaštićeno snimanje i reprodukciju televizijskog sadržaja.

Projekat se realizuje u okviru predmeta **Softver u digitalnoj televiziji**.

Izabrana arhitektura je **Linux + Web**. Sistem se razvija softverski, bez unapred implementiranog rešenja koje bi predstavljalo osnovu aplikacije.

Glavni cilj je razvoj aplikacije koja omogućava:

- Reprodukciju televizijskih programa uživo (Live TV).
- Pregled i promenu dostupnih TV kanala (Live TV Zapper).
- Pregled elektronskog programskog vodiča (EPG).
- Upravljanje jačinom zvuka i utišavanje.
- Snimanje izabranog televizijskog sadržaja.
- Zaštitu snimljenog sadržaja pomoću šifrovanja.
- Reprodukciju šifrovanog sadržaja uz proveru korisničkog ključa.

Konkretne tehnologije, interfejsi, protokoli i način implementacije definišu se u tehničkoj specifikaciji i arhitektonskoj dokumentaciji.

---

## 2. Organizacija projekta

Projekat je organizovan u nekoliko glavnih celina:

| Folder / fajl | Namena |
|---|---|
| `context/` | Kontekst projekta, trenutno stanje rada i predaja zadataka između članova tima i AI agenata |
| `docs/` | Zvanična projektna i tehnička dokumentacija |
| `src/` | Izvorni kod aplikacije |
| `tests/` | Automatizovani testovi i testni podaci |
| `scripts/` | Skripte za automatizaciju razvoja i održavanja projekta |
| `deploy/` | Konfiguracija i dokumentacija za instalaciju i pokretanje sistema |
| `README.md` | Glavni opis projekta i organizacije repozitorijuma |
| `AGENTS.md` | Pravila i instrukcije za AI agente |
| `TODO.md` | Pregled većih zadataka i narednih aktivnosti |
| `.gitignore` | Definiše fajlove i foldere koje Git ne treba da prati |
| `.env.example` | Primer konfiguracije promenljivih okruženja, bez stvarnih tajni |
| `LICENSE` | Licenca projekta |

---

## 3. `context/` – kontekst projekta

Folder `context/` namenjen je čuvanju sažetih i aktuelnih informacija koje su potrebne članovima tima i AI agentima da razumeju projekat i nastave prethodno započeti rad.

Njegova svrha nije čuvanje kompletne istorije razgovora, već očuvanje važnih informacija, odluka, zaključaka i trenutnog stanja projekta.

### Sadržaj:

**`PROJECT_BRIEF.md`**

Kratak pregled projekta. Sadrži osnovne informacije o temi, cilju, izabranoj arhitekturi, glavnim funkcionalnostima, ograničenjima i najvažnijim dokumentima.

Ovo je početni dokument koji AI agent ili novi član tima treba da pročita kako bi stekao osnovno razumevanje projekta.

**`CURRENT_STATE.md`**

Opisuje trenutno stanje projekta:

- Završene aktivnosti.
- Aktivnosti koje su u toku.
- Aktivnosti koje još nisu započete.
- Trenutno prihvaćene odluke.
- Otvoreni problemi i blokade.
- Naredni koraci.

Dokument treba redovno ažurirati kako bi prikazivao stvarno stanje projekta.

**`TEAM_HANDOFF.md`**

Dokument za predaju rada između članova tima ili AI agenata.

Treba da sadrži:

- Ko je radio na zadatku.
- Na čemu je radio.
- Šta je završeno.
- Koji su fajlovi promenjeni.
- Koje su odluke donete.
- Šta je ostalo nerešeno.
- Koji su sledeći koraci.

Cilj je da drugi član tima može da nastavi rad bez ponovnog istraživanja svega što je prethodno urađeno.

**`handoffs/`**

Arhiva prethodnih izveštaja o predaji rada.

Može sadržati dokumente organizovane po datumu ili zadatku, kako bi se sačuvala istorija važnih predaja između članova tima i AI agenata.

---

## 4. `docs/` – zvanična dokumentacija projekta

Folder `docs/` sadrži kompletnu zvaničnu dokumentaciju projekta.

Dokumentacija je podeljena prema svojoj nameni: specifikacija, arhitektura, verifikacija i upravljanje projektom.

### 4.1. `docs/specification/` – specifikacija sistema

Ova celina definiše **šta sistem treba da radi** i koje zahteve mora da ispuni.

Sadrži funkcionalne i nefunkcionalne zahteve, korisničke priče, slučajeve korišćenja i druge elemente specifikacije.

**`00-overview.md`**

Opšti pregled specifikacije: namena sistema, njegov cilj, obuhvat i osnovne funkcionalnosti.

**`scope-and-stakeholders.md`**

Definiše obuhvat projekta i zainteresovane strane (stakeholders).

Objašnjava šta ulazi u projekat, šta nije predmet projekta i ko su korisnici sistema.

**`user-stories.md`**

Sadrži korisničke priče (User Stories).

One opisuju funkcionalnosti iz perspektive korisnika i objašnjavaju šta korisnik želi da postigne korišćenjem sistema.

**`use-cases/`**

Sadrži detaljne opise slučajeva korišćenja (Use Cases) i pripadajuće dijagrame.

Use Case opisuje interakciju između aktera i sistema, uključujući osnovni tok događaja, alternativne tokove i očekivano ponašanje sistema.

**`requirements/`**

Centralno mesto za dokumentovanje zahteva sistema.

- `HLR.md` – High-Level Requirements. Sadrži zahteve visokog nivoa koji opisuju glavne sposobnosti i funkcionalnosti sistema.
- `FR.md` – Functional Requirements. Sadrži detaljne funkcionalne zahteve koji definišu konkretno ponašanje sistema.
- `NFR.md` – Non-Functional Requirements. Sadrži nefunkcionalne zahteve koji opisuju kvalitet sistema, kao što su performanse, bezbednost, pouzdanost, upotrebljivost i održavanje.
- `TR-SW.md` – Tehnički i softverski zahtevi, prema terminologiji i podeli definisanoj u materijalima predmeta.

Svaki zahtev treba da ima jedinstveni identifikator, jasan opis i način na koji se može proveriti.

**`traceability-matrix.md`**

Matrica sledljivosti zahteva (Requirements Traceability Matrix).

Povezuje zahteve sa njihovim izvorima, komponentama sistema koje ih realizuju i testovima kojima se proverava njihovo ispunjenje.

Cilj je da nijedan zahtev ne ostane bez odgovarajuće implementacije i provere.

### 4.2. `docs/architecture/` – arhitektura sistema

Ova celina opisuje **kako je sistem organizovan**, od kojih se komponenti sastoji i kako one međusobno komuniciraju.

**`system-architecture.md`**

Centralni dokument arhitekture. Opisuje Linux + Web arhitekturu, glavne komponente, njihove odgovornosti, međusobnu komunikaciju i izabrane tehnologije.

**`diagrams/`**

Sadrži UML i druge arhitektonske dijagrame.

Mogući dijagrami:

- Use Case Diagram – slučajevi korišćenja.
- Component Diagram – komponente sistema.
- Sequence Diagram – redosled komunikacije između komponenti.
- Activity Diagram – tok aktivnosti i procesi.
- Deployment Diagram – raspored komponenti u izvršnom okruženju.

**`interfaces/`**

Sadrži opise interfejsa i načina komunikacije između komponenti.

Na primer:

- Frontend – Backend komunikacija.
- REST API interfejsi.
- Integracija sa OTT Middleware serverom.
- Interfejsi modula za snimanje i šifrovanje.

**`decisions/`**

Sadrži dokumente o arhitektonskim odlukama (Architecture Decision Records – ADR).

Svaka važna odluka dokumentuje problem, razmatrane opcije, izabrano rešenje, razlog izbora i posledice odluke.

`ADR-TEMPLATE.md` predstavlja šablon za dokumentovanje novih arhitektonskih odluka.

Primeri mogućih odluka:

- Izbor tehnologije za backend.
- Izbor tehnologije za frontend.
- Način preuzimanja i snimanja HLS stream-a.
- Izbor kriptografskog algoritma.
- Način čuvanja i provere ključeva.

### 4.3. `docs/verification/` – dokumentacija o testiranju i verifikaciji

Ova celina opisuje **kako se proverava da li sistem ispunjava definisane zahteve**.

Važno je razlikovati ovu dokumentaciju od automatizovanog testnog koda koji se nalazi u `tests/`.

**`test-strategy.md`**

Definiše opštu strategiju testiranja: ciljeve, nivoe testiranja, pristup, testno okruženje i kriterijume uspešnosti.

**`test-plan.md`**

Definiše konkretan plan testiranja: šta će biti testirano, kojim redosledom, u kom okruženju, ko je odgovoran i koji su očekivani rezultati.

**`test-cases.md`**

Sadrži konkretne test slučajeve (Test Cases).

Svaki test treba da ima:

- Jedinstveni identifikator.
- Vezu sa zahtevom koji proverava.
- Preduslove.
- Korake izvršavanja.
- Očekivani rezultat.
- Stvarni rezultat.
- Status: PASS / FAIL / NOT EXECUTED.

**`test-results/`**

Čuva izveštaje o izvršenim testovima, rezultate verifikacije, evidenciju pronađenih grešaka i druge dokaze o ispravnosti sistema.

### 4.4. `docs/project-management/` – upravljanje projektom

Sadrži dokumentaciju koja pomaže u organizaciji rada i praćenju otvorenih pitanja i odluka.

**`assumptions.md`**

Evidencija pretpostavki koje se koriste tokom razvoja, ali još nisu potvrđene.

Svaka pretpostavka treba da ima opis, razlog, status i način na koji će biti proverena.

Potvrđene činjenice i neproverene pretpostavke moraju biti jasno razdvojene.

**`open-questions.md`**

Spisak nerešenih pitanja i nepoznanica u vezi sa projektom.

Na primer: podržane mogućnosti OTT Middleware servera, način snimanja HLS stream-a, čuvanje kriptografskih ključeva i ponašanje sistema u slučaju prekida mreže.

Kada se pitanje reši, odgovor treba evidentirati i povezati sa odgovarajućom dokumentacijom ili arhitektonskom odlukom.

**`meeting-notes/`**

Sadrži beleške sa sastanaka tima.

Preporučeni format naziva fajla je `YYYY-MM-DD-meeting-topic.md`.

Beleške treba da sadrže učesnike, teme, donete odluke i zadatke koji su proistekli iz sastanka.

---

## 5. `src/` – izvorni kod aplikacije

Folder `src/` namenjen je implementaciji aplikacije.

Kod je razdvojen na frontend i backend kako bi se jasno odvojile korisnička prezentacija i poslovna logika sistema.

### `src/frontend/`

Sadrži implementaciju korisničkog interfejsa.

Obuhvata delove aplikacije kao što su:

- Glavni TV interfejs.
- Video plejer.
- Lista TV kanala i promena kanala.
- EPG prikaz.
- Kontrole zvuka.
- Interfejs za upravljanje snimanjem.
- Dijalog za unos ključa.
- Prikaz i reprodukcija snimljenog sadržaja.

### `src/backend/`

Sadrži serversku logiku aplikacije.

Obuhvata funkcionalnosti kao što su:

- Komunikacija sa frontend-om.
- Integracija sa OTT Middleware REST serverom.
- Upravljanje TV servisima i podacima.
- Obrada zahteva za snimanje.
- Preuzimanje i obrada video sadržaja.
- Šifrovanje i dešifrovanje snimaka.
- Upravljanje lokalnim skladištem.

Konačna unutrašnja struktura frontend-a i backend-a zavisiće od izabranih tehnologija i arhitektonskih odluka.

---

## 6. `tests/` – automatizovani testovi

Ovaj folder sadrži testni kod, testne skripte i podatke potrebne za automatizovano testiranje aplikacije.

Za razliku od `docs/verification/`, gde se opisuje šta i kako treba testirati, ovde se nalaze konkretni testovi koji se izvršavaju.

**`unit/`**

Jedinični testovi. Proveravaju ispravnost pojedinačnih funkcija i modula.

**`integration/`**

Integracioni testovi. Proveravaju da li različite komponente pravilno sarađuju, na primer frontend i backend, backend i skladište ili backend i eksterni servisi.

**`e2e/`**

End-to-end testovi. Proveravaju kompletne korisničke scenarije kroz aplikaciju, od početne akcije korisnika do očekivanog rezultata.

**`fixtures/`**

Sadrži kontrolisane testne podatke i resurse koji su potrebni za izvođenje testova.

Mogući primeri su testni konfiguracioni podaci, kontrolisani HLS izvori i uzorci za proveru rada modula za snimanje i šifrovanje.

---

## 7. `scripts/` – automatizacija razvoja

Ovaj folder sadrži Bash i druge pomoćne skripte koje pojednostavljuju svakodnevni rad na projektu.

Cilj je da svi članovi tima mogu da izvršavaju iste operacije na standardizovan način.

Predviđene skripte:

| Skripta | Namena |
|---|---|
| `setup.sh` | Provera razvojnog okruženja i instalacija projektnih zavisnosti |
| `dev.sh` | Pokretanje aplikacije u razvojnom režimu |
| `test.sh` | Pokretanje automatizovanih testova |
| `lint.sh` | Provera kvaliteta i stila koda |
| `clean.sh` | Uklanjanje privremenih i generisanih fajlova |
| `README.md` | Objašnjenje namene skripti i načina korišćenja |

Skripte treba implementirati nakon definisanja tehnologija i alata koji će se koristiti.

Instalacija zavisnosti treba da se oslanja na odgovarajuće upravljače paketima i lock fajlove, kako bi svi članovi tima koristili usklađene verzije biblioteka.

---

## 8. `deploy/` – instalacija i pokretanje sistema

Folder `deploy/` namenjen je konfiguraciji i dokumentaciji potrebnoj za instalaciju i pokretanje završne aplikacije u ciljnom okruženju.

U zavisnosti od izabranog načina isporuke, može sadržati:

- Docker konfiguraciju, ukoliko se koristi Docker.
- Nginx konfiguraciju, ukoliko se koristi kao web server ili reverse proxy.
- systemd servisne fajlove.
- Konfiguraciju produkcionog okruženja.
- Uputstva za instalaciju i pokretanje aplikacije na Linux sistemu.

Ovaj folder se popunjava kada budu definisani zahtevi ciljnog okruženja i način isporuke aplikacije.

---

## 9. Konfiguracija i pomoćni fajlovi

### `AGENTS.md`

Sadrži pravila i instrukcije za AI agente koji rade na projektu, kao što su Codex i drugi coding agent-i.

Definiše:

- Osnovne informacije o projektu.
- Dokumente koje agent treba da pročita pre rada.
- Pravila za menjanje dokumentacije i koda.
- Konvencije za imenovanje fajlova i zahteva.
- Način rada sa Git-om i testovima.
- Pravila za ažuriranje projektnog konteksta.

Cilj je da različiti AI agenti rade u skladu sa istim pravilima i da ne narušavaju već donete odluke.

### `TODO.md`

Služi za kratak pregled važnijih zadataka i sledećih aktivnosti.

Za detaljniju timsku organizaciju, dodelu odgovornih članova i praćenje statusa zadataka mogu se koristiti GitHub Issues i GitHub Projects.

### `.gitignore`

Definiše koje lokalne fajlove i foldere Git treba da ignoriše.

Tu spadaju, na primer, instalirane zavisnosti, lokalna konfiguracija sa tajnama, logovi, privremeni fajlovi i generisani rezultati.

### `.env.example`

Primer konfiguracionih promenljivih koje aplikacija može koristiti.

Sadrži samo nazive i primer vrednosti. Stvarne lozinke, API tokeni, kriptografski ključevi i drugi poverljivi podaci ne smeju se čuvati u ovom fajlu niti slati na GitHub.

### `LICENSE`

Definiše uslove pod kojima se projekat i njegov sadržaj mogu koristiti, menjati i distribuirati.

---

## 10. Pravila organizacije projekta

Kako bi repozitorijum ostao pregledan i dosledan, potrebno je pridržavati se sledećih pravila:

1. Zvanična dokumentacija projekta čuva se u `docs/`.
2. Trenutni kontekst rada i informacije o predaji zadataka čuvaju se u `context/`.
3. Izvorni kod aplikacije čuva se u `src/`.
4. Automatizovani testovi čuvaju se u `tests/`.
5. Testna strategija, planovi i rezultati dokumentuju se u `docs/verification/`.
6. Svaki zahtev mora da ima jedinstveni identifikator.
7. Zahtevi treba da budu jasni, nedvosmisleni i proverljivi.
8. Važne arhitektonske odluke dokumentuju se u `docs/architecture/decisions/`.
9. Nepotvrđene informacije moraju biti označene kao pretpostavke.
10. Poverljivi podaci i ključevi ne smeju se commit-ovati u Git.
11. Pre prihvatanja izmena koje predlažu AI agenti potrebno je pregledati njihov sadržaj.
12. Nakon završenog zadatka potrebno je ažurirati relevantne dokumente o trenutnom stanju i predaji rada.

---

## 11. Rad sa Git-om i verzionisanje

Git se koristi za praćenje istorije izmena, saradnju članova tima i vraćanje prethodnih verzija projekta.

Preporučeni način rada:

- Svaki član tima radi na zasebnoj grani za konkretnu funkcionalnost ili zadatak.
- Izmene se čuvaju kroz smislene i manje commit-ove.
- Pre spajanja grana proveravaju se izmene.
- Važne završene celine mogu se označiti Git tag-ovima.
- Za poništavanje već prihvaćenih commit-ova koristi se `git revert`, uz poštovanje zajedničke istorije repozitorijuma.

Primer kreiranja grane:

```bash
git switch -c feature/recording-module
```

Primer kreiranja commit-a:

```bash
git add .
git commit -m "Implement recording module"
```

Pregled istorije:

```bash
git log --oneline --graph
```

Na ovaj način moguće je pratiti razvoj projekta i vratiti se na prethodno stabilno stanje.

---

## 12. Rad sa AI agentima i prenos konteksta

Repozitorijum je organizovan tako da podržava rad sa AI coding agentima.

Pre početka rada na zadatku, agent treba da:

1. Pročita `AGENTS.md`.
2. Pročita `context/PROJECT_BRIEF.md`.
3. Pročita `context/CURRENT_STATE.md`.
4. Pročita `context/TEAM_HANDOFF.md` ukoliko nastavlja prethodno započet zadatak.
5. Pregleda relevantnu zvaničnu dokumentaciju iz `docs/`.
6. Proveri postojeće izmene i stanje Git repozitorijuma.

Tokom rada agent treba da poštuje postojeću dokumentaciju i arhitektonske odluke.

Ne sme samostalno da izmišlja mogućnosti eksternih servisa, API endpoint-e ili tehnička ograničenja koja nisu potvrđena.

Nakon završetka zadatka, agent treba da:

- Navede šta je urađeno.
- Navede koji su fajlovi promenjeni.
- Zabeleži donete odluke.
- Evidentira nerešena pitanja.
- Ažurira `context/CURRENT_STATE.md`.
- Ažurira `context/TEAM_HANDOFF.md` kada je potrebno predati rad drugom članu tima ili agentu.

**Važno:** Git čuva istoriju promena u repozitorijumu, ali ne čuva automatski istoriju razgovora sa AI agentima. Zato se važne informacije iz razgovora moraju sažeti i sačuvati u projektnom kontekstu i zvaničnoj dokumentaciji.

---

## 13. Završna napomena

Predložena struktura predstavlja organizacionu osnovu projekta.

Ne moraju svi folderi i fajlovi odmah biti popunjeni. Pojedini delovi, kao što su `src/`, `tests/`, `scripts/` i `deploy/`, razvijaće se postepeno, u skladu sa odlukama o tehnologijama i napretkom implementacije.

Osnovni princip organizacije je razdvajanje:

- **Šta sistem treba da radi** – `docs/specification/`.
- **Kako je sistem projektovan** – `docs/architecture/`.
- **Kako se proverava ispravnost sistema** – `docs/verification/` i `tests/`.
- **Kako se realizuje sistem** – `src/`.
- **Kako se organizuje i predaje rad** – `context/` i `docs/project-management/`.
- **Kako se automatizuju razvojne operacije** – `scripts/`.
- **Kako se sistem instalira i pokreće** – `deploy/`.

Ovakva organizacija treba da omogući da svi članovi tima, bez obzira na to na kom delu projekta rade, mogu jednostavno da pronađu potrebne informacije i nastave razvoj bez nepotrebnog ponavljanja već završenog rada.

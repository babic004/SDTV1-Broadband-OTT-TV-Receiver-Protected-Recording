# Grupa VIII — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Detaljni funkcionalni zahtevi (*Low-Level Requirements — LLR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa VIII)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 26.11.2026. | **Verzija:** 1.0

---

## 1. Svrha dokumenta i pravila sledljivosti

Ovaj dokument definiše atomske, merljive funkcionalne zahteve (`REQ-01`–`REQ-48`) za Fazu 3 V-modela projekta **O03**, razdvojene na:
* **Obavezno** — minimalni skup zahteva neophodan za ispunjenje postavke zadatka i odbranu;
* **Proširenje** — dodatne funkcionalnosti sistema.

Svaki zahtev sadrži:
1. jedinstvenu oznaku (`REQ-XX`) i prioritet;
2. sledljivost ka `HLR-XX`, `US-XX` i `UC-XX`;
3. konkretnu operaciju, očekivani ishod, merljive kriterijume i ponašanje u greškama / rubnim slučajevima;
4. tip provere i referencu na test slučaj (`TC-XX`) koji će biti razrađen u Planu provere (*Test Specification*).

---

## 2. Autentifikacija, sesija i Live TV prijem (`REQ-01`–`REQ-07`)

### REQ-01 — Prva prijava korisnika i dobijanje determinističkog tokena
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-01`, `HLR-47`, `US-01`, `UC-01`
* **Opis zahteva:** Kada na lokalnom disku ne postoji sačuvani token, aplikacija pri pokretanju prikazuje OSD ekran za prijavu sa poljima za korisničko ime i lozinku. Pritiskom na `ENTER` Web UI šalje asinhroni zahtev `POST /api/auth/login` lokalnom C/C++ middleware-u, koji autentifikuje korisnika na OTT MW REST serveru. Pri uspehu (HTTP `200`) server vraća deterministički token koji middleware trajno upisuje na lokalni disk, a ekran za prijavu se zatvara.
* **Rubni slučajevi i greške:**
  * Prazno korisničko ime ili lozinka → prijava se odbija lokalno uz poruku *"Unesite korisničko ime i lozinku"*, bez slanja zahteva serveru.
  * Pogrešni kredencijali (HTTP `401`) → prikazuje se *"Pogrešni podaci, pokušajte ponovo"*, ekran za prijavu ostaje aktivan.
  * Server nedostupan / istek vremena odgovora ($> 5\text{ s}$) → prikazuje se poruka **"No Signal"**.
* **Način provere:** Integracioni + test prihvatanja (`TC-01`: uspešna prijava, ponovljivost istog determinističkog tokena, pogrešni i prazni podaci).

### REQ-02 — Automatska prijava pri ponovnom pokretanju
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `US-01`, `UC-01`
* **Opis zahteva:** Pri pokretanju prijemnika middleware proverava postojanje sačuvanog tokena na disku. Ako token postoji, aplikacija preskače ekran za prijavu, šalje token OTT MW serveru radi validacije sesije i preuzima listu servisa i EPG podatke.
* **Rubni slučajevi i greške:**
  * Server odbije sačuvani token (HTTP `401`/`403`) → prikazuje se poruka *"Neispravni login podaci"*, Live TV se ne pokreće; ponovna prijava moguća je nakon odjave kroz *Settings → Log Out*.
  * Pokretanje bez internet veze uz postojeći token → Live TV prikazuje **"No Signal"**, ali korisnik ostaje lokalno prepoznat i može otvoriti listu i reprodukovati svoje snimke (`REQ-26`, `REQ-28`).
* **Način provere:** Sistemski test (`TC-02`: restart aplikacije sa važećim tokenom, nevažećim tokenom i bez mreže).

### REQ-03 — Pokretanje početnog Live TV kanala i dešifrovanje toka
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-02`, `HLR-03`, `HLR-48`, `US-01`, `UC-01`
* **Opis zahteva:** Nakon uspešne validacije sesije i dobavljanja liste servisa, middleware automatski pokreće poslednji gledani kanal (iz perzistentne konfiguracije) ili prvi kanal u listi ako istorija ne postoji. Za enkriptovani MPEG-DASH kanal middleware pomoću tokena pribavlja tekući 16-bajtni XOR ključ za taj kanal, dešifruje `.m4s` segmente preko sistemske funkcije za dekriptovanje i prosleđuje ih preko lokalnog HTTP medijskog endpointa ka `<video>` / `dash.js` (MSE) plejeru u Web UI-ju.
* **Rubni slučajevi i greške:**
  * Prazna lista kanala ili nedostupan medijski server → prikazuje se **"No Signal"**.
  * Poslednji gledani kanal više ne postoji u listi → automatski se pokreće prvi dostupan kanal.
* **Način provere:** Integracioni + test prihvatanja (`TC-03`: pokretanje enkriptovanog lokalnog MPEG-DASH kanala i provera zvuka/slike preko HDMI).

### REQ-04 — Periodična rotacija ključa po kanalu i tiha obnova nakon prekida mreže
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-47`, `US-01`, `UC-01`
* **Opis zahteva:** Svaki zaštićeni kanal ima sopstveni ključ koji se periodično menja na serveru i identifikuje celobrojnom oznakom `key_id` (isporučenom u HTTP zaglavlju `X-Key-Id` segmenta). Čim middleware detektuje novu vrednost `key_id` (ili nagoveštaj `X-Next-Key-Id`), asinhrono šalje zahtev OTT MW serveru sa sačuvanim tokenom, preuzima novi ključ za aktivni kanal i nastavlja dešifrovanje bez prekida reprodukcije.
* **Rubni slučajevi i greške:**
  * Prekid interneta tokom rotacije ključa: po povratku mreže middleware prepoznaje novi `key_id` na dolaznom segmentu, **tiho** pribavlja novi ključ tokenom i nastavlja reprodukciju bez ručne intervencije i bez pucanja plejera.
  * Neuspešno dobavljanje ključa (HTTP `401`/`5xx`/timeout) → zaustavlja se prosleđivanje neispravnih segmenata i WebSocket-om se šalje status greške / **"No Signal"**.
* **Način provere:** Sistemski + acceptance demo test (`TC-04`: simulacija rotacije ključa i privremenog prekida mreže — potvrda da stream nastavlja bez pucanja).

### REQ-05 — Podrška za javne (neenkriptovane) MPEG-DASH tokove
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-48`, `US-01`, `UC-01`
* **Opis zahteva:** Pored lokalnih enkriptovanih kanala, prijemnik mora podržavati i javno dostupne neenkriptovane MPEG-DASH (`.mpd` + fMP4/CMAF) strimove u listi servisa. Kada servis nosi oznaku `encrypted: false` (ili `key_id == 0`), middleware prosleđuje segmente u *pass-through* režimu bez pozivanja XOR dekripcije.
* **Rubni slučajevi i greške:**
  * Javni stream nedostupan (HTTP `404`/timeout) → prikazuje se **"No Signal"** bez rušenja aplikacije.
* **Način provere:** Integracioni test (`TC-05`: izbor javnog MPEG-DASH kanala i provera reprodukcije).

### REQ-06 — Obrada prekida mreže tokom gledanja Live TV-a
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-47`, `HLR-48`, `UC-01`
* **Opis zahteva:** Ako tokom gledanja Live TV-a dođe do gubitka mreže ili prestanka isporuke segmenata u trajanju dužem od $5\text{ s}$, middleware emituje WebSocket događaj `SIGNAL_LOST`, a Web UI prikazuje poruku **"No Signal"**. Po ponovnom uspostavljanju mreže sistem automatski nastavlja reprodukciju (uz tihu obnovu ključa po `REQ-04`) i uklanja poruku.
* **Način provere:** Sistemski test (`TC-06`: isključivanje i ponovno uključivanje mreže tokom gledanja).

### REQ-07 — Čuvanje poslednjeg gledanog kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-03`, `HLR-49`, `UC-01`
* **Opis zahteva:** Pri svakom uspešnom prebacivanju na Live TV kanal middleware zapisuje identifikator aktivnog kanala u lokalni konfiguracioni fajl, kako bi pri sledećem pokretanju automatski startovao taj kanal (`REQ-03`).
* **Način provere:** Jedinični + sistemski test (`TC-07`: promena kanala, restart aplikacije i provera pokrenutog kanala).

---

## 3. Zapper, lista servisa, Info Banner, zvuk i EPG (`REQ-08`–`REQ-19`)

### REQ-08 — Sekvencijalna ciklična promena kanala (Channel Up/Down)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-04`, `HLR-46`, `US-02`, `UC-02`
* **Opis zahteva:** Tokom Live TV prikaza taster `↑` bira sledeći kanal u listi, a taster `↓` prethodni. Na krajevima liste primenjuje se ciklični prelaz (*wrap-around*): sa poslednjeg kanala `↑` prelazi na prvi, a sa prvog `↓` prelazi na poslednji. Pri promeni kanala zaustavlja se prethodni tok, preuzima ključ za novi kanal i pokreće novi tok.
* **Rubni slučajevi i greške:**
  * Lista ima samo 1 kanal → pritisak `↑`/`↓` ne pokreće nepotrebno ponovno učitavanje, već samo prikazuje Info Banner.
* **Način provere:** Funkcionalni test (`TC-08`: ciklično listanje napred i nazad preko granica liste).

### REQ-09 — Debounce mehanizam i otkazivanje pri brzom listanju (Rapid Zapping)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-05`, `HLR-51`, `US-02`, `UC-02`
* **Opis zahteva:** Pri uzastopnim brzim pritiscima `↑` ili `↓`, Web UI/middleware ažurira ciljni kanal i OSD broj/naziv odmah, ali **ne pokreće mrežno učitavanje streama** sve dok ne prođe tačno **$500\text{ ms}$** bez novog pritiska. Ako novi zapping zahtev stigne dok je prethodni asinhroni zapping još u toku, prethodni zahtev se otkazuje (*abort/cancel*), a izvršava se isključivo poslednji.
* **Način provere:** Integracioni test (`TC-09`: 5 brzih pritisaka u razmaku od $150\text{ ms}$ — provera u logu/DevTools-u da je poslat samo 1 zahtev za učitavanje konačnog kanala nakon $500\text{ ms}$).

### REQ-10 — Direktan numerički unos broja kanala (Numeric Zapping)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-06`, `HLR-07`, `US-03`, `UC-02`
* **Opis zahteva:** Pritiskom numeričkih tastera `0–9` na Live TV ekranu, u gornjem delu OSD-a ispisuju se unete cifre. Nakon isteka **$2000\text{ ms}$** od poslednje unete cifre ili momentalno pritiskom na `ENTER`, sistem traži kanal sa tim rednim brojem i pokreće ga.
* **Rubni slučajevi i greške:**
  * Unet nepostojeći broj kanala → prikazuje se poruka **"Kanal ne postoji"** (vidljiva $2\text{ s}$), a sistem ostaje na trenutnom kanalu.
  * Pritisak `ESC` tokom unosa cifara → unos se poništava bez promene kanala.
* **Način provere:** Funkcionalni test (`TC-10`: unos postojećeg broja sa timeout-om i sa `ENTER`, unos nepostojećeg broja).

### REQ-11 — Prikaz centrirane liste kanala (Channel List)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-08`, `US-04`, `UC-02`
* **Opis zahteva:** Pritisak tastera `L` tokom Live TV-a otvara vertikalni OSD sloj sa listom svih dostupnih kanala, pri čemu je fokus na trenutno aktivnom kanalu. Kada lista ima $\ge 7$ kanala, istovremeno se prikazuje tačno **7 stavki** tako da je fokusirani kanal uvek centriran (3 kanala iznad i 3 kanala ispod).
* **Rubni slučajevi i greške:**
  * Lista ima $< 7$ kanala → prikazuju se svi kanali bez skrolovanja i bez centriranja.
* **Način provere:** Test prihvatanja (`TC-11`: provera za listu sa $\ge 7$ kanala i sa $< 7$ kanala).

### REQ-12 — Ciklično kretanje i izbor kanala iz liste
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-09`, `US-04`, `UC-02`
* **Opis zahteva:** Unutar otvorene liste kanala tasteri `↑`/`↓` pomeraju fokus ciklično (*wrap-around* na vrhu i dnu liste). Pritisak `ENTER` zatvara listu i prebacuje na fokusirani kanal (uz otkazivanje eventualnog prethodnog zappinga). Pritisak `ESC` ili ponovni `L` zatvara listu bez promene kanala.
* **Način provere:** Funkcionalni test (`TC-12`: wrap-around na oba kraja, potvrda sa `ENTER`, zatvaranje sa `ESC`/`L`).

### REQ-13 — Automatski i ručni prikaz Info Bannera
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-10`, `US-05`, `UC-02`
* **Opis zahteva:** Info Banner se automatski prikazuje pri svakoj promeni kanala i pokretanju Live TV-a, kao i ručno pritiskom na taster `I`. Banner se automatski sakriva nakon tačno **$5000\text{ ms}$** ili odmah pritiskom na `ESC` ili `I`.
* **Način provere:** Funkcionalni test (`TC-13`: merenje automatskog skrivanja na $5\text{ s}$ i ručnog otvaranja/zatvaranja).

### REQ-14 — Sadržaj Info Bannera i obrada nedostupnog EPG-a
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-11`, `US-05`, `UC-02`
* **Opis zahteva:** Info Banner prikazuje: redni broj i naziv kanala, naziv trenutne emisije sa satnicom (npr. `14:00 – 15:30`), progress bar odgledanog procenta trenutne emisije ($0\text{–}100\%$) i naziv sledeće emisije sa vremenom početka.
* **Rubni slučajevi i greške:**
  * EPG podaci nisu dostupni za aktivni kanal → prikazuju se redni broj i naziv kanala uz poruku **"Programske informacije nisu dostupne"**, dok polja emisija i progress bar ostaju prazna/skrivena.
* **Način provere:** Integracioni test (`TC-14`: provera sa validnim EPG JSON-om i sa nedostupnim EPG-om).

### REQ-15 — Regulacija jačine zvuka u koracima od 5%
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-12`, `US-06`, `UC-03`
* **Opis zahteva:** Globalni tasteri `+` i `-` povećavaju, odnosno smanjuju jačinu zvuka za tačno **$5\%$** u opsegu $[0\%, 100\%]$. Pri svakoj promeni u donjem delu ekrana prikazuje se horizontalna OSD traka jačine zvuka koja ostaje vidljiva **$2000\text{ ms}$** od poslednjeg pritiska, a zatim se automatski sakriva.
* **Rubni slučajevi i greške:**
  * Na $100\%$ pritisak `+` (ili na $0\%$ pritisak `-`) ne menja vrednost i kratko vizuelno trepne granični indikator trake.
* **Način provere:** Funkcionalni test (`TC-15`: koraci po $5\%$, granice $0\%$ i $100\%$, trajanje prikaza $2\text{ s}$).

### REQ-16 — Utišavanje i automatski izlaz iz Mute režima
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-13`, `US-06`, `UC-03`
* **Opis zahteva:** Pritisak globalnog tastera `M` aktivira Mute: audio izlaz se gasi, a OSD traka prikazuje ikonicu 🔇 i natpis `"Mute"`. Ponovni pritisak na `M` vraća jačinu zvuka na vrednost pre utišavanja. Ako je sistem u Mute režimu i korisnik pritisne `+` ili `-`, Mute se **automatski deaktivira**, a jačina se menja za $\pm 5\%$ počevši od **prethodne zapamćene vrednosti** (ne od $0\%$).
* **Način provere:** Funkcionalni test (`TC-16`: Mute/Unmute i pritisak `+`/`-` iz Mute stanja pri npr. $40\%$).

### REQ-17 — Prikaz EPG programskog vodiča
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-14`, `HLR-47`, `US-07`, `UC-02`
* **Opis zahteva:** Pritisak tastera `G` na Live TV ekranu otvara OSD EPG prikaz koji asinhrono dobavlja hronološku listu emisija (vreme početka, vreme kraja, naziv) od OTT MW REST servera za kanale iz liste servisa.
* **Rubni slučajevi i greške:**
  * EPG server nedostupan ili prazna šema → prikazuje se poruka **"Programska šema nije dostupna"**.
* **Način provere:** Integracioni test (`TC-17`: prikaz EPG podataka i provera greške pri nedostupnosti).

### REQ-18 — Navigacija kroz EPG i promena kanala iz EPG prikaza
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-15`, `US-07`, `UC-02`
* **Opis zahteva:** U otvorenom EPG prikazu strelice `↑`/`↓` pomeraju fokus kroz kanale/emisije, a `←`/`→` kroz raspored emisija/kanale. Pritisak `ENTER` zatvara EPG i pokreće reprodukciju izabranog kanala; pritisak `ESC` ili `G` zatvara EPG bez promene kanala.
* **Način provere:** Test prihvatanja (`TC-18`: navigacija i prebacivanje na drugi kanal iz EPG-a).

### REQ-19 — Globalno mapiranje tastature i hijerarhijski korak nazad (`ESC`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-46`, `UC-01`–`UC-08`
* **Opis zahteva:** Web UI presreće `KeyboardEvent` događaje za sve definisane tastere (`↑/↓`, `←/→`, `0–9`, `ENTER`, `ESC`, `L`, `I`, `G`, `S`, `+/-`, `M`, `R`, `P`, `SPACE`, `a-z`) u skladu sa aktivnim kontekstom (Live TV, Meni, Dijalog, Reprodukcija snimka). Taster `ESC` uvek vraća **tačno jedan nivo unazad** u hijerarhiji bez zatvaranja aplikacije. Kada je fokus na tekstualnom polju dijaloga, slova i cifre služe za unos teksta, a ne kao globalne prečice.
* **Način provere:** Test prihvatanja (`TC-19`: provera svih tastera u svim kontekstima i provera da unos teksta u dijalogu ne okida `R`/`S`/`L`/`M`).

---

## 4. Zaštićeno snimanje i sistemske tabele ključeva (`REQ-20`–`REQ-27`)

### REQ-20 — Trenutno pokretanje enkriptovanog snimanja Live TV toka
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-16`, `HLR-52`, `US-08`, `UC-04`
* **Opis zahteva:** Pritiskom na taster `R` (ili izborom *Počni snimanje* u podešavanjima) tokom praćenja Live TV-a, snimanje **odmah započinje bez dijaloga i bez čekanja na `ENTER`**, dok Live TV nastavlja da se reprodukuje bez pauze. Middleware paralelno upisuje primljene **enkriptovane** MPEG-DASH segmente (nikada dešifrovani video) na disk, a Web UI prikazuje trepćući crveni indikator **`● REC`**.
* **Rubni slučajevi i greške:**
  * Pritisak `R` tokom reprodukcije već snimljenog videa → zahtev se ignoriše (snimanje je dozvoljeno isključivo nad Live TV kanalom).
  * Pritisak `R` kada je Live TV u stanju `"No Signal"` → snimanje se ne pokreće i prikazuje se poruka *"Snimanje nije moguće bez signala"*.
* **Način provere:** Sistemski test (`TC-20`: pokretanje na `R`, provera da video ne staje i da `ffprobe` ne može da očita enkriptovani `.enc` fajl direktno).

### REQ-21 — Podrazumevani naziv, sistemska JSON tabela ključeva i otpornost na prekid napajanja
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-17`, `HLR-49`, `HLR-52`, `US-08`, `UC-04`
* **Opis zahteva:** Odmah pri pokretanju snimanja middleware kreira:
  1. datoteku snimka na podrazumevanoj internoj lokaciji (inicijalno `./recordings/`) sa podrazumevanim nazivom **`YYYY:MM:DD_HH:MM_CHANNEL`** (vreme početka i naziv početnog kanala);
  2. pripadajući **JSON fajl tabele ključeva** u zaštićenom direktorijumu simulirane sistemske memorije (npr. `./sys_mem/keys/<recording_id>.keys.json`) sa početnim unosom (`segment_start`, `segment_end`, `channel_id`, `key_id`, `key_hex`);
  3. zapis metapodataka (vlasnik/korisničko ime, kanal, naziv emisije iz EPG-a ili `"Nepoznato"`, vreme početka).
  Svaki snimljeni segment i svaka promena u JSON tabeli ključeva upisuju se i sinhronizuju (`fsync`/flush) na disk inkrementalno. U slučaju naglog prekida napajanja ili gašenja procesa, dotadašnji snimak i njegova tabela ključeva ostaju sačuvani i čitljivi za reprodukciju.
* **Način provere:** Jedinični + sistemski test (`TC-21`: prisilno gašenje procesa `SIGKILL` usred snimanja, ponovno pokretanje i potvrda da je snimak vidljiv u listi i reproduktibilan do tačke prekida).

### REQ-22 — Periodično ažuriranje JSON tabele ključeva tokom snimanja
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-16`, `HLR-52`, `US-08`, `UC-04`
* **Opis zahteva:** Kada tokom aktivnog snimanja dođe do periodične rotacije ključa na kanalu (`REQ-04`), middleware zaključuje `segment_end` prethodnog unosa u JSON tabeli ključeva i odmah dodaje novi unos sa novim `key_id`, novim 16-bajtnim ključem i početnim indeksom segmenta.
* **Način provere:** Jedinični + integracioni test (`TC-22`: snimanje preko najmanje 2 rotacije ključa, inspekcija JSON tabele i uspešna reprodukcija celog snimka preko granice rotacije).

### REQ-23 — Kontinuitet snimanja i tabele ključeva pri promeni kanala
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-18`, `US-08`, `UC-04`
* **Opis zahteva:** Ako korisnik tokom aktivnog snimanja promeni Live TV kanal (bilo kojim putem iz `REQ-08`–`REQ-18`), snimanje se **ne prekida**. Middleware nastavlja upis enkriptovanih segmenata novog kanala u istu datoteku snimka (sa jedinstvenim kodek/rezolucionim parametrima lokalnih kanala) i u pripadajuću JSON tabelu ključeva dodaje novi unos sa `channel_id`, `key_id` i ključem novog kanala.
* **Način provere:** Sistemski test (`TC-23`: početak snimanja na Kanalu 1, prebacivanje na Kanal 2, završetak i verifikacija da snimak reprodukuje oba dela bez greške).

### REQ-24 — Nadzor slobodnog prostora na disku (prag 500 MB)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-19`, `US-08`, `UC-04`
* **Opis zahteva:** Pre pokretanja snimanja middleware proverava raspoloživi prostor na internom disku (`statvfs`). Ako je slobodan prostor **$< 500\text{ MB}$**, snimanje se odbija uz poruku **"Nedovoljno prostora za snimanje"**. Tokom aktivnog snimanja prostor se proverava na svakom upisanom segmentu (ili svakih $2\text{ s}$); ako padne ispod **$500\text{ MB}$**, snimanje se automatski zaustavlja, datoteka i JSON tabela ključeva se bezbedno zatvaraju pod podrazumevanim nazivom i lokacijom, a prikazuje se poruka **"Snimanje prekinuto: nedovoljno prostora. Snimak je sačuvan do ovog trenutka."**.
* **Način provere:** Jedinični + sistemski test (`TC-24`: test sa simuliranim/ograničenim prostorom ispod $500\text{ MB}$ pre i tokom snimanja).

### REQ-25 — Pauziranje i nastavljanje snimanja (`SPACE`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-20`, `HLR-21`, `US-09`, `UC-04`
* **Opis zahteva:** Tokom aktivnog snimanja pritisak tastera `SPACE` pauzira upis segmenata na disk i menja indikator iz `● REC` u **`⏸ PAUZA`**, dok Live TV nastavlja normalno (segmenti emitovani tokom pauze ne baferuju se i trajno se preskaču). Ponovni pritisak na `SPACE` vraća indikator na `● REC`, proverava da li se ključ aktivnog kanala promenio tokom pauze (i po potrebi dodaje novi unos u JSON tabelu ključeva) i nastavlja upis u istu datoteku snimka.
* **Način provere:** Sistemski test (`TC-25`: snimanje 10 s → pauza 10 s uz rotaciju ključa → nastavak 10 s → provera da snimak traje ~20 s i reprodukuje se bez greške).

### REQ-26 — Zaustavljanje snimanja i dijalog za izmenu naziva i interne lokacije
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-22`, `HLR-23`, `US-10`, `UC-04`
* **Opis zahteva:** Ponovnim pritiskom na taster `R` tokom aktivnog (ili pauziranog) snimanja, middleware zaustavlja upis, gasi indikator `● REC`/`⏸ PAUZA`, zaključuje poslednji unos u JSON tabeli ključeva i otvara OSD dijalog za čuvanje sa poljima:
  1. naziv datoteke (unapred popunjen podrazumevanim `YYYY:MM:DD_HH:MM_CHANNEL`);
  2. interna lokacija čuvanja (unapred popunjena podrazumevanom lokacijom iz podešavanja).
  Potvrdom na `ENTER` middleware validira da je lokacija **interna** (unutar dozvoljenog direktorijuma uređaja), premešta/preimenuje datoteku snimka, ažurira metapodatke i referencu ka JSON tabeli ključeva u sistemskoj memoriji i prikazuje: **"Snimanje završeno. Snimak je sačuvan: `<naziv>`."**.
* **Rubni slučajevi i greške:**
  * Pritisak `ESC` u dijalogu → dijalog se zatvara, a snimak i tabela ključeva ostaju sačuvani pod podrazumevanim nazivom i lokacijom.
  * Unos eksterne/USB putanje ili nepostojeće/neupisive putanje → dijalog prikazuje grešku (*"Dozvoljene su samo interne lokacije uređaja"* / *"Neispravna putanja"*) i čeka korekciju ili `ESC`.
  * Prazan naziv ili naziv koji već postoji → traži se ispravka ili potvrda jedinstvenog naziva.
* **Način provere:** Funkcionalni + test prihvatanja (`TC-26`: čuvanje sa novim imenom/internom lokacijom, otkazivanje sa `ESC`, odbijanje USB putanje).

### REQ-27 — Zabrana snimanja na eksterne/prenosive medijume
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-49`, `HLR-52`, `US-10`, `US-17`, `UC-04`, `UC-07`
* **Opis zahteva:** Platformski modul za skladište (*Storage Guard*) kanonikalizuje (`realpath`) svaku korisničku putanju zadatu pri završetku snimanja, kopiranju, zakazivanju ili u podešavanjima, i odbija svaku putanju izvan dozvoljenog internog korena skladišta uređaja (uključujući `/media`, `/mnt`, `/run/media`, symlink-ove i `..` izlaske).
* **Način provere:** Jedinični test (`TC-27`: testovi sa validnim internim putanjama, `/media/usb`, `/tmp` i `../../` path-traversal pokušajima).

---

## 5. Lista snimaka, reprodukcija (online/offline) i upravljanje (`REQ-28`–`REQ-38`)

### REQ-28 — Lista snimaka izolovana po prijavljenom korisniku (online i offline)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-24`, `HLR-28`, `US-11`, `US-13`, `UC-06`
* **Opis zahteva:** Pritiskom na taster `P` (ili iz menija podešavanja) otvara se lista snimaka koja prikazuje **isključivo snimke čiji je vlasnik trenutno prijavljeni korisnik**, bez obzira na to da li uređaj trenutno ima internet vezu. Za svaki snimak prikazuju se: naziv datoteke, naziv kanala, naziv emisije (ili `"Nepoznato"`), datum i vreme snimanja, trajanje (`HH:MM:SS`) i status zaštite (`Enkriptovano`).
* **Rubni slučajevi i greške:**
  * Korisnik nema snimaka → prikazuje se poruka **"Nema snimljenih sadržaja"**.
  * Drugi korisnik na istom uređaju ima snimke → ti snimci se ne prikazuju u listi i API odbija pristup njima (HTTP `403`).
* **Način provere:** Integracioni + sistemski test (`TC-28`: snimanje sa 2 različita naloga i provera izolacije online i offline).

### REQ-29 — Kontekstni drop-down meni akcija nad snimkom
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-25`, `US-11`, `UC-06`, `UC-07`
* **Opis zahteva:** Fokusiranjem snimka u listi (`↑`/`↓`) i pritiskom na `ENTER` uz izabrani red otvara se padajući meni sa tačno 4 opcije: `Play`, `Copy`, `Cut`, `Delete`. Navigacija unutar menija vrši se strelicama `↑`/`↓`, izbor na `ENTER`, a zatvaranje (korak nazad na listu) tasterom `ESC`. Ne postoje zasebne globalne prečice na tastaturi za `Copy`, `Cut` ili `Delete`.
* **Način provere:** Funkcionalni test (`TC-29`: otvaranje, navigacija, potvrda i povratak `ESC`).

### REQ-30 — Reprodukcija snimka preko sistemske funkcije za dekriptovanje (Valid Key Demo, online i offline)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-26`, `HLR-28`, `HLR-52`, `US-12`, `US-13`, `UC-06`
* **Opis zahteva:** Izborom opcije `Play` (`ENTER`) middleware pokreće lokalnu sesiju reprodukcije snimka. Za svaki traženi segment snimka middleware poziva **sistemsku funkciju za dekriptovanje videa**, koja čita pripadajući JSON fajl tabele ključeva iz simuliranog sistemskog dela memorije, pronalazi važeći 16-bajtni ključ za indeks datog segmenta, vrši XOR dekripciju i vraća dešifrovani `.m4s` segment ka lokalnom HTTP endpointu za `<video>` / `dash.js` u Web UI-ju. Operacija mora raditi identično i kada uređaj nema internet vezu.
* **Način provere:** Sistemski + acceptance demo test (`TC-30`: reprodukcija snimka sa više rotiranih ključeva i promenom kanala u online i offline režimu).

### REQ-31 — Blokada reprodukcije pri nedostajućoj ili neispravnoj tabeli ključeva (Missing / Wrong Key Demo)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-29`, `HLR-52`, `US-13`, `UC-06`
* **Opis zahteva:** Pri pozivu sistemske funkcije za dekriptovanje proverava se: (a) postojanje pripadajućeg JSON fajla tabele ključeva u sistemskom delu memorije, (b) validna JSON struktura i pokrivenost traženih segmenata, i (c) ispravnost dešifrovanog segmenta (validacija fMP4/ISO BMFF box potpisa nakon XOR operacije). Ako tabela nedostaje, oštećena je ili sadrži pogrešan ključ, sistemska funkcija vraća kod greške (`ERR_KEY_MISSING` ili `ERR_KEY_INVALID`), reprodukcija se blokira, a UI prikazuje: **"Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."**.
* **Način provere:** Jedinični + acceptance demo test (`TC-31`: demo sa obrisanim fajlom tabele ključeva i demo sa izmenjenim/pogrešnim ključem u tabeli).

### REQ-32 — Osnovne kontrole reprodukcije snimka (`SPACE`, `ESC`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-27`, `US-12`, `UC-06`
* **Opis zahteva:** Tokom reprodukcije snimka pritisak `SPACE` pauzira, odnosno nastavlja reprodukciju sa iste pozicije. Pritisak `ESC` potpuno zaustavlja reprodukciju, oslobađa sesiju u middleware-u i vraća korisnika u listu snimaka (pozicija gledanja se ne čuva; sledeći `Play` uvek kreće od `00:00:00`).
* **Način provere:** Funkcionalni test (`TC-32`: pauza/nastavak i povratak na listu sa ponovnim pokretanjem od `00:00:00`).

### REQ-33 — Premotavanje snimka skokovima po $\pm 5\text{ s}$ i vizuelni pregled kadrova
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-34`, `HLR-35`, `HLR-53`, `US-16`, `UC-06`
* **Opis zahteva:** Tokom reprodukcije snimka taster `←` pomera poziciju za **$-5\text{ s}$**, a `→` za **$+5\text{ s}$**. Sistem primenjuje **debounce od $250\text{ ms}$** na uzastopne pritiske ili držanje tastera. Dok korisnik drži `←` ili `→`, na svakih **$250\text{ ms}$** prikazuje se po jedan dešifrovani kadar (poravnat na I-frejm/segment koristeći odgovarajući ključ iz JSON tabele preko sistemske funkcije), a po puštanju tastera nastavlja se puna sinhronizovana reprodukcija.
* **Rubni slučajevi i greške:**
  * Skok unazad kada je pozicija $< 5\text{ s}$ → pozicionira se na `00:00:00`.
  * Skok unapred preko kraja snimka → pozicionira se na kraj snimka (ili bezbedno zaustavlja reprodukciju bez zamrzavanja).
* **Način provere:** Sistemski test (`TC-33`: pojedinačni skokovi $\pm 5\text{ s}$, držanje tastera sa proverom intervala $250\text{ ms}$, granice početka i kraja).

### REQ-34 — Brisanje sopstvenog snimka i pripadajuće tabele ključeva (`Delete`)
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-32`, `HLR-33`, `US-15`, `UC-07`
* **Opis zahteva:** Izborom `Delete` iz drop-down menija prikazuje se dijalog za potvrdu: **"Obrisati snimak `<naziv>`? [ENTER - Da / ESC - Ne]"**. Potvrdom na `ENTER` middleware trajno briše enkriptovanu datoteku snimka, njen zapis metapodataka i pripadajući JSON fajl tabele ključeva iz sistemskog dela memorije, a lista snimaka se odmah osvežava. Pritisak `ESC` zatvara dijalog bez brisanja.
* **Način provere:** Integracioni + sistemski test (`TC-34`: potvrda brisanja i provera fajl sistema da su obrisani i snimak i `.keys.json`; provera otkazivanja na `ESC`).

### REQ-35 — Minimalni okvir Settings menija i bezbedna odjava korisnika (`Log Out`)
* **Prioritet:** Obavezno *(rešava zavisnost `HLR-30` vs. `HLR-40`)* | **Sledljivost:** `HLR-30`, `HLR-31`, `HLR-40`, `US-14`, `UC-08`
* **Opis zahteva:** Pritisak tastera `S` otvara OSD meni podešavanja u kojem je **Log Out** zasebna **4. kategorija** (jedini način odjave sa uređaja; ne postoji posebna prečica za odjavu). Izborom kategorije `Log Out` (`ENTER`) middleware briše **isključivo sačuvani token sa diska** (JSON tabele ključeva u sistemskom delu memorije ostaju sačuvane), zaustavlja aktivnu reprodukciju i vraća aplikaciju na ekran za prijavu (`REQ-01`).
* **Rubni slučajevi i greške:**
  * Odjava tokom aktivnog snimanja → prikazuje se dijalog za potvrdu (*"Snimanje je u toku. Sačuvati snimak i odjaviti se?"*); `ENTER` bezbedno zaustavlja snimanje i čuva datoteku i JSON tabelu ključeva pod podrazumevanim nazivom/lokacijom pre brisanja tokena; `ESC` otkazuje odjavu i vraća u meni.
* **Način provere:** Sistemski test (`TC-35`: odjava u mirnom stanju, provera da je token obrisan a `.keys.json` sačuvan; odjava tokom aktivnog snimanja).

### REQ-36 — Kopiranje enkriptovanog snimka isključivo unutar uređaja (`Copy`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-36`, `HLR-37`, `US-17`, `UC-07`
* **Opis zahteva:** Izborom `Copy` iz drop-down menija otvara se pop-up dijalog koji prikazuje trenutnu putanju i polje za unos nove **interne putanje na uređaju**. Na `ENTER` middleware proverava da je putanja interna (`REQ-27`), da postoji dovoljno prostora i dozvola za pisanje, kopira enkriptovanu datoteku snimka, kreira novi pridruženi zapis metapodataka i kopiju JSON tabele ključeva u sistemskom delu memorije, te prikazuje potvrdu uspeha.
* **Rubni slučajevi i greške:**
  * Pokušaj kopiranja na USB/eksternu putanju, nepostojeći direktorijum ili nedovoljno prostora → kopiranje se otkazuje i prikazuje poruka o grešci.
  * Pritisak `ESC` → zatvara dijalog bez kopiranja.
* **Način provere:** Integracioni test (`TC-36`: uspešno interno kopiranje i reprodukcija kopije; odbijanje USB putanje i manjka prostora).

### REQ-37 — Validacija parametara skraćivanja snimka (`Cut`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-38`, `US-18`, `UC-07`
* **Opis zahteva:** Izborom `Cut` iz drop-down menija otvara se dijalog za izbor strane odsecanja (**Početak** ili **Kraj**) i unos trajanja za uklanjanje (u sekundama ili `MM:SS`). Sistem odbija vrednosti $\le 0$ ili vrednosti $\ge$ ukupnog trajanja snimka uz poruku o grešci; pritisak `ESC` zatvara dijalog bez izmena.
* **Način provere:** Jedinični + funkcionalni test (`TC-37`: validni unosi, nula, negativan unos, unos $\ge$ trajanja).

### REQ-38 — Izvršenje skraćivanja snimka i reindeksiranje JSON tabele ključeva (`Cut`)
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-39`, `HLR-53`, `US-18`, `UC-07`
* **Opis zahteva:** Nakon potvrde validnog skraćivanja (`ENTER`), middleware poravnava granicu reza na najbližu granicu enkriptovanog fMP4 segmenta (I-frejm / GOP granica), uklanja odbačene segmente sa početka ili kraja bez nezaštićenog zapisivanja na disk, ažurira i reindeksira `segment_start`/`segment_end` u pripadajućoj JSON tabeli ključeva u sistemskoj memoriji (uklanjajući suvišne ključeve), ažurira trajanje u metapodacima i prikazuje potvrdu.
* **Način provere:** Jedinični + sistemski test (`TC-38`: sečenje sa početka i sa kraja preko granice rotacije ključa, nezavisna `ffprobe` provera dešifrovanog rezultata i reprodukcija).

---

## 6. Meni podešavanja i zakazano snimanje — proširenja (`REQ-39`–`REQ-48`)

### REQ-39 — Struktura i navigacija punog menija podešavanja (`Settings`)
* **Prioritet:** Proširenje *(osnovni okvir + `Log Out` su Obavezno po `REQ-35`)* | **Sledljivost:** `HLR-40`, `US-19`, `UC-08`
* **Opis zahteva:** Meni podešavanja (`S`) sadrži 4 glavne kategorije: `Video`, `Audio`, `Recordings`, `Log Out`. Navigacija se vrši strelicama, izbor sa `ENTER`, a `ESC` uvek vraća jedan nivo unazad (opcija → kategorija → glavni meni → Live TV).
* **Način provere:** Test prihvatanja (`TC-39`: prolazak kroz sve nivoe i povratak korak-po-korak sa `ESC`).

### REQ-40 — Podešavanja kategorije `Video`
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-41`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Video` omogućava podešavanje i trajno čuvanje: osvetljenja (*Brightness*), kontrasta (*Contrast*), veličine OSD fonta (*Font Size*) i rezolucije prikaza prozora aplikacije (*Resolution* — menja isključivo dimenzije prozora/viewport-a aplikacije, a **ne** bitrate/rezoluciju OTT streama). Izmene se primenjuju odmah.
* **Način provere:** Funkcionalni test (`TC-40`: promena svake opcije, restart i provera perzistencije).

### REQ-41 — Podešavanja kategorije `Audio`
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-41`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Audio` omogućava izbor profila (*Mono* / *Stereo*), prikaz i podešavanje jačine zvuka u procentima ($0\text{–}100\%$, sinhronizovano sa `REQ-15`) i prikaz fiksne vrednosti izlaza zvuka: **`Speaker`**.
* **Način provere:** Funkcionalni test (`TC-41`: prebacivanje Mono/Stereo, promena Volume i provera prikaza `Speaker`).

### REQ-42 — Podešavanja kategorije `Recordings` i statistika memorije
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-42`, `US-19`, `UC-08`
* **Opis zahteva:** Kategorija `Recordings` sadrži opcije: *Počni snimanje* (`REQ-20`), *Zakaži snimanje* (`REQ-43`), *Zakazana snimanja* (`REQ-45`), *Prikaži listu snimljenih videa* (`REQ-28`), *Slobodna memorija* (prikaz u MB + preračunato u raspoložive minute na osnovu trenutnog bitrate-a/rezolucije), *Zauzeta memorija* (ukupno + pregled zauzeća po svakom korisniku) i *Podrazumevana lokacija čuvanja* (validirana kao interna putanja po `REQ-27`).
* **Način provere:** Integracioni test (`TC-42`: tačnost proračuna slobodnih minuta i zauzeća po korisnicima, izmena podrazumevane interne lokacije).

### REQ-43 — Ručno kreiranje i validacija zakazanog termina snimanja
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-43`, `US-20`, `UC-05`
* **Opis zahteva:** U *Settings → Recordings → Zakaži snimanje* korisnik ručno unosi: kanal, datum, vreme početka, vreme kraja, naziv fajla i internu lokaciju. Pri potvrdi (`ENTER`) middleware validira: (1) početak je u budućnosti, (2) kraj je posle početka, (3) slobodan prostor $\ge 500\text{ MB}$, (4) lokacija je interna (`REQ-27`), i (5) termin se ne preklapa ni sa jednim postojećim zakazanim terminom. Neispravan ili preklapajući unos se odbija uz jasnu poruku o grešci.
* **Način provere:** Jedinični + funkcionalni test (`TC-43`: validan termin i svih 5 negativnih validacionih slučajeva).

### REQ-44 — Lista i otkazivanje zakazanih termina
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-44`, `US-20`, `UC-05`
* **Opis zahteva:** U *Settings → Recordings → Zakazana snimanja* prikazani su svi budući zakazani termini prijavljenog korisnika (kanal, datum, početak–kraj, naziv) sa mogućnošću otkazivanja izabranog termina uz potvrdu.
* **Način provere:** Funkcionalni test (`TC-44`: pregled i otkazivanje termina pre početka).

### REQ-45 — Upozorenje 1 minut pre zakazanog snimanja i rešavanje sukoba
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-44`, `US-20`, `UC-05`
* **Opis zahteva:** Tačno **$60\text{ s}$** (1 minut) pre početka zakazanog termina middleware putem WebSocket-a šalje događaj `SCHEDULE_REMINDER`, a Web UI prikazuje pop-up sa odbrojavanjem i dugmadima **Pređi** i **Otkaži** (`ESC` = Otkaži). Ako je u tom trenutku aktivno ručno snimanje, isti dijalog jasno upozorava korisnika da će izbor **Pređi** bezbedno zaustaviti i sačuvati tekuće ručno snimanje pre pokretanja zakazanog.
* **Način provere:** Integracioni test (`TC-45`: provera okidanja na $-60\text{ s}$, izbor `Pređi`, `Otkaži` i sukob sa ručnim snimanjem).

### REQ-46 — Automatsko izvršenje zakazanog snimanja
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-45`, `US-20`, `UC-05`
* **Opis zahteva:** Na izbor **Pređi** ili po isteku odbrojavanja od $60\text{ s}$ bez korisničkog izbora, sistem automatski prebacuje na zakazani kanal, pokreće enkriptovano snimanje pod zadatim nazivom i internom lokacijom uz vođenje JSON tabele ključeva u sistemskoj memoriji, i automatski zaustavlja i čuva snimak u tačno vreme kraja termina.
* **Način provere:** Sistemski test (`TC-46`: kompletan ciklus zakazanog snimanja bez korisničke interakcije i provera reprodukcije).

### REQ-47 — Evidencija i obaveštenje o propuštenom zakazanom snimanju
* **Prioritet:** Proširenje | **Sledljivost:** `HLR-45`, `US-20`, `UC-05`
* **Opis zahteva:** Ako u vreme početka zakazanog termina korisnik nije prijavljen ili je aplikacija/uređaj bio ugašen, middleware po sledećem pokretanju i prijavi tog korisnika označava termin kao *propušten* i prikazuje jednokratno obaveštenje sa nazivom i terminom propuštenog snimanja.
* **Način provere:** Sistemski test (`TC-47`: zakazivanje, gašenje aplikacije preko termina, pokretanje i provera obaveštenja).

### REQ-48 — Asinhrono izvršavanje i otkazivanje zahteva bez blokiranja UI-ja
* **Prioritet:** Obavezno | **Sledljivost:** `HLR-51`, `UC-01`–`UC-08`
* **Opis zahteva:** Sve mrežne (REST, preuzimanje MPD/segmenata, preuzimanje ključa) i disk operacije (`Copy`, `Cut`, snimanje) izvršavaju se asinhrono u pozadinskim nitima C/C++ middleware-a. Web UI nikada ne blokira prihvatanje tastera tokom trajanja operacije, a svaki zahtev nosi identifikator operacije radi odbacivanja zastarelih odgovora kada korisnik promeni izbor pre završetka prethodne operacije.
* **Način provere:** Integracioni test (`TC-48`: slanje novog zahteva tokom sporog mrežnog odgovora i potvrda da UI ostaje odzivan i primenjuje samo poslednji izbor).
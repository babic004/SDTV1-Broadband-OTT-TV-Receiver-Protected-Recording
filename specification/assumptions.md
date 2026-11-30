# Assumptions – O03 Broadband OTT TV prijemnik

**Projekat:** O03 – Broadband OTT TV prijemnik: zaštićeno snimanje  
**Grupa:** G7  
**Verzija dokumenta:** 1.1  
**Datum ažuriranja:** 30.11.2026.

---

## 1. Svrha dokumenta

Ovaj dokument sadrži pretpostavke koje se koriste kao polazna osnova tokom specifikacije, projektovanja, implementacije i testiranja sistema.

Pretpostavke predstavljaju okolnosti, ponašanja eksternih sistema ili tehnička ograničenja koja je tim prihvatio kao osnovu za rad. Njihovo prihvatanje ne znači nužno da je njihova dostupnost ili ispravnost već praktično potvrđena.

Pretpostavke ne zamenjuju formalne funkcionalne, nefunkcionalne i tehničke zahteve. Kada se neka pretpostavka potvrdi kroz dokumentaciju, testiranje ili odluku tima, odgovarajuće informacije treba preneti u relevantnu specifikaciju, arhitektonsku odluku ili dokumentaciju interfejsa.

## ASM-001 – Dostupnost OTT Middleware i testne serverske infrastrukture

**Opis:**

Pretpostavlja se da će tokom razvoja i demonstracije biti dostupan OTT Middleware REST servis i odgovarajući medijski server za isporuku testnih televizijskih tokova.

Ukoliko zvanični serverski servisi nisu dostupni u laboratorijskom okruženju, biće obezbeđeni lokalni simulirani servisi koji implementiraju potreban ugovor interfejsa.

**Obuhvaćene funkcionalnosti:**

- Autentifikacija korisnika.
- Validacija korisničke sesije.
- Dobavljanje liste kanala.
- Dobavljanje EPG podataka.
- Dobavljanje ključeva za izabrane kanale.
- Isporuka lokalnih testnih medijskih tokova.

**Posledica ako pretpostavka nije ispunjena:**

Potrebno je implementirati odgovarajuće testne serverske servise ili prilagoditi integraciono okruženje.

**Način provere:**

Potvrditi dostupnost laboratorijskih servisa ili demonstrirati rad lokalnih simuliranih servisa.

**Izvor:** AI_CONTEXT_G7.md – pregled projekta i otvoreno pitanje OQ-03; TR-SW.md – odeljci 3 i 4.

---

## ASM-002 – Dostupnost očekivanih funkcionalnosti OTT Middleware API-ja

**Opis:**

Pretpostavlja se da OTT Middleware servis podržava operacije potrebne za rad prijemnika:

- Prijavu korisnika i dobijanje determinističkog tokena.
- Validaciju postojeće sesije.
- Odjavu korisnika.
- Dobavljanje liste dostupnih servisa.
- Dobavljanje EPG podataka.
- Dobavljanje trenutno važećeg ključa određenog kanala.

Pretpostavlja se da su odgovori servisa dostupni u strukturiranom formatu pogodnom za obradu u lokalnom middleware-u.

Tačni URL-ovi, JSON strukture, HTTP statusi i detalji komunikacionog protokola moraju biti potvrđeni kroz dokumentaciju ili implementaciju testnog servisa. Njihove konkretne vrednosti ne treba izmišljati niti smatrati potvrđenim dok ne budu proverene.

**Posledica ako pretpostavka nije ispunjena:**

Potrebno je prilagoditi lokalni klijentski interfejs i uskladiti funkcionalne zahteve sa stvarnim mogućnostima servera.

**Način provere:**

Integracionim testovima proveriti sve potrebne operacije i njihove uspešne i neuspešne odgovore.

**Izvor:** FR.md – REQ-01–REQ-05; HLR.md – zahtevi za autentifikaciju, sesiju, servise, EPG i ključeve; TR-SW.md – odeljak 3.1.

---

## ASM-003 – Kontrolisana simulacija periodične rotacije ključeva

**Opis:**

Pretpostavlja se da testni medijski server može da simulira periodičnu promenu ključa po kanalu i da uz odgovarajuće medijske segmente dostavlja informaciju o identifikatoru ključa (`key_id`).

Za potrebe demonstracije pretpostavlja se da se rotacija može kontrolisati ili ponovljivo izazvati, tako da je moguće proveriti:

- Preuzimanje novog ključa.
- Ažuriranje tabele ključeva tokom snimanja.
- Nastavak Live TV reprodukcije nakon promene ključa.
- Reprodukciju snimka koji sadrži segmente šifrovane različitim ključevima.

Tačan vremenski interval rotacije ključeva nije unapred određen ovim dokumentom i treba ga definisati u konfiguraciji testnog okruženja.

**Posledica ako pretpostavka nije ispunjena:**

Neće biti moguće ponovljivo demonstrirati i proveriti ponašanje sistema pri rotaciji ključeva bez dodatne serverske simulacije.

**Način provere:**

Demonstrirati najmanje dve uzastopne vrednosti `key_id` i uspešnu reprodukciju odgovarajućih segmenata.

**Izvor:** AI_CONTEXT_G7.md – odluke o rotaciji ključeva i otvoreno pitanje OQ-02; FR.md – REQ-04 i zahtevi za tabelu ključeva; TR-SW.md – odeljak 3.2.

---

## ASM-004 – Šifrovanje javnih i nešifrovanih izvora prilikom snimanja

**Opis:**

Pretpostavlja se da, ukoliko korisnik pokrene zaštićeno snimanje nad javnim/nešifrovanim televizijskim kanalom, sistem primenjuje lokalno šifrovanje sadržaja pre njegovog upisa na interno skladište.

Time se obezbeđuje da svi snimci nastali kroz funkcionalnost zaštićenog snimanja budu sačuvani u zaštićenom obliku, nezavisno od toga da li je ulazni Live TV stream već šifrovan.

Ovo ponašanje je odvojeno od Live TV reprodukcije javnih/nešifrovanih kanala, za koje je predviđen `pass-through` režim bez pozivanja dekripcije ulaznog toka.

**Posledica:**

Snimak javnog/nešifrovanog kanala mora biti zaštićen pre čuvanja, a njegova kasnija reprodukcija mora koristiti isti kontrolisani postupak pristupa i dešifrovanja kao i drugi zaštićeni snimci.

**Način provere:**

Pokrenuti snimanje javnog nešifrovanog kanala i proveriti da li je rezultat sačuvan u zaštićenom obliku i da li je moguća reprodukcija putem predviđene funkcije za dešifrovanje.

**Izvor:** AI_CONTEXT_G7.md – specifični deo zadatka O03; FR.md – REQ-05 i zahtevi za snimanje; TR-SW.md – odeljci 3.1 i 3.2.

---

## ASM-005 – Jedinstvena ulazna rezolucija kanala i skaliranje pri prikazu

**Opis:**

Pretpostavlja se da će svi televizijski kanali odnosno streamovi koji se koriste u okviru projekta i demonstracije biti isporučivani u istoj, unapred definisanoj ulaznoj video rezoluciji. Na primer, ako tim za testno okruženje izabere Full HD, svi kanali/streamovi u obuhvatu demonstracije koristiće ulaznu rezoluciju 1920 × 1080.

Korisniku je omogućeno da kroz podešavanja izabere željenu rezoluciju prikaza na ekranu. Izbor rezolucije prikaza ne menja izvornu rezoluciju, bitrate niti sam sadržaj dolaznog OTT stream-a.

Prilikom prikazivanja, uređaj automatski skalira dekodiranu video sliku kako bi je prilagodio izabranoj rezoluciji odnosno dimenzijama prikaznog prostora. Ova operacija predstavlja skaliranje pri prikazu, a ne ponovno kodiranje ili transkodiranje izvornog stream-a.

Svi lokalni testni kanali pripremaju se sa istom ulaznom rezolucijom. Ostali parametri potrebni za kontinuitet snimanja pri promeni kanala, kao što su kodek, framerate, audio profil, vremenske oznake i struktura segmenata, usaglašavaju se prema tehničkoj specifikaciji i konfiguraciji testnih tokova.

**Posledica:**

Promena kanala tokom aktivnog snimanja ne zahteva obradu razlika u ulaznoj rezoluciji između kanala, jer svi kanali/streamovi u obuhvatu projekta koriste istu ulaznu rezoluciju.

Promena rezolucije prikaza ne menja format ni kvalitet izvornog snimljenog sadržaja.

**Način provere:**

1. Pomoću `ffprobe` proveriti ulaznu rezoluciju svih testnih kanala/streamova.
2. Izabrati različite vrednosti rezolucije prikaza u podešavanjima aplikacije.
3. Proveriti da se video slika pravilno skalira i prilagođava izabranom prikazu.
4. Proveriti da promena rezolucije prikaza ne menja ulazne parametre stream-a.
5. Promeniti kanal tokom aktivnog snimanja i proveriti kontinuitet reprodukcije snimljenog sadržaja.

**Izvor:** AI_CONTEXT_G7.md – odeljak 2.2 i otvoreno pitanje OQ-05; FR.md – REQ-23 i REQ-40; HLR.md – HLR-41; TR-SW.md – odeljak 3.1.

---

## ASM-006 – Simulacija zaštićenog sistemskog dela memorije

**Opis:**

Pretpostavlja se da će se za potrebe projekta zaštićeni sistemski deo memorije simulirati pomoću posebnog, izolovanog direktorijuma na lokalnom Linux fajl sistemu.

U tom direktorijumu čuvaju se JSON tabele ključeva povezane sa snimljenim sadržajem.

Pristup tabelama ključeva ostvaruje se isključivo preko predviđene sistemske funkcije za dešifrovanje. Web korisnički interfejs nema direktan pristup tim fajlovima niti neposredno upravlja ključevima.

Ova simulacija predstavlja model logičke izolacije i kontrole pristupa u okviru projektne aplikacije. Ne predstavlja implementaciju hardverskog bezbednosnog modula, fizički zaštićene memorije ili produkcionog DRM sistema.

**Posledica:**

Bezbednosna svojstva demonstracije ograničena su na implementiranu softversku kontrolu pristupa u okviru Linux aplikacije i jasno definisanu granicu između Web UI-ja i sistemske funkcije za dešifrovanje.

**Način provere:**

Proveriti da Web UI ne može direktno pristupati tabelama ključeva i da se operacije čitanja i dešifrovanja obavljaju preko predviđene sistemske funkcije.

**Izvor:** AI_CONTEXT_G7.md – odeljak 2.1; TR-SW.md – odeljci 3.2, 4 i 6.

---

## 2. Napomena o održavanju pretpostavki

1. Prihvaćena pretpostavka ne predstavlja automatski dokaz da je odgovarajuća funkcionalnost implementirana ili verifikovana.
2. Kada se pretpostavka proveri, rezultat provere treba zabeležiti u odgovarajućoj tehničkoj dokumentaciji ili izveštaju o verifikaciji.
3. Ako pretpostavka postane potvrđeni tehnički uslov sistema, potrebno je razmotriti da li je treba preneti u `FR.md`, `HLR.md`, `TR-SW.md` ili arhitektonski dokument.
4. Ako se pokaže da pretpostavka nije tačna, tim mora da proceni uticaj na zahteve, arhitekturu, implementaciju i testove.
5. Promena pretpostavke ne sme se sprovoditi tako što se tiho menjaju povezani zahtevi; promene moraju biti evidentirane i usaglašene sa timom.

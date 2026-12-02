# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Nefunkcionalni zahtevi (*Non-Functional Requirements — NFR*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.8

---

## 1. Svrha dokumenta i pravila sledljivosti

Ovaj dokument objedinjuje sve nefunkcionalne zahteve, kvalitativne atribute i merljiva ograničenja sistema za projekat **O03** (*Linux + Web*), razdvojene od funkcionalnih zahteva ([FR.md](./FR.md)) i tehničko-softverskih zahteva ([TR-SW.md](./TR-SW.md)). Potpuna dvosmerna sledljivost i detaljni koraci verifikacije za sve test slučajeve (`TC-01`–`TC-55`) nalaze se u dokumentima [traceability-matrix.md](./traceability-matrix.md) i [test_specification.md](./test_specification.md).

Svaki zahtev sadrži:
1. jedinstvenu oznaku (`NFR-XX`) i kategoriju;
2. jasan opis i merljivi kriterijum prihvatljivosti;
3. način verifikacije (i vezu sa test slučajevima `TC-01`–`TC-55`);
4. sledljivost ka zahtevima visokog nivoa (`HLR-XX`) i funkcionalnim zahtevima (`REQ-XX`).

---

## 2. Pregled nefunkcionalnih zahteva po kategorijama

### 2.1 Performanse i odzivnost

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-01** | **Neblokirajuća odzivnost korisničkog interfejsa:** Korisnički interfejs mora ostati trenutan za prihvatanje tastera i navigaciju tokom mrežnih operacija, promene kanala, preuzimanja programa i operacija nad snimcima (`Copy`, `Cut`, snimanje). | Odziv korisničkog interfejsa na pritisak tastera mora iznositi **$\le 100\text{ ms}$** i pod opterećenjem mrežnih ili disk operacija; zastareli odgovori prethodno otkazanih operacija moraju biti odbačeni. | Integracioni i sistemski test odzivnosti pri sporoj mreži i merenje vremena obrade unosa (`TC-09`, `TC-12`, `TC-36`, `TC-38`, `TC-48`). | `HLR-09` \| `REQ-10`, `REQ-13`, `REQ-47`, `REQ-49` |
| **NFR-02** | **Odzivnost pri brzom listanju kanala (Rapid Zapping):** Sistem mora sprečiti suvišno učitavanje tokova tokom uzastopne promene kanala i otkazati prethodne nedovršene zahteve. | Debounce zadrška pre pokretanja učitavanja iznosi tačno **$500\text{ ms}$** od poslednjeg pritiska; novi zahtev otkazuje prethodni aktivni zapping. | Integracioni test + mrežni log (`TC-09`, `TC-12`, `TC-48`). | `HLR-02`, `HLR-09` \| `REQ-10`, `REQ-13` |
| **NFR-03** | **Vremenska ograničenja OSD elemenata i obaveštenja:** Svi vremenski kontrolisani OSD prikazi i tajmeri moraju poštovati definisane intervale. | Numerički unos kanala: **$2000\text{ ms}$**; Info Banner auto-hide: **$5000\text{ ms}$**; Volume traka auto-hide: **$2000\text{ ms}$**; poruka `"Kanal ne postoji"`: **$2000\text{ ms}$**; obaveštenje pri padu kvaliteta slike (ABR): **$3000\text{ ms}$**; rano upozorenje o malom prostoru (`REC_SPACE_LOW`): **$6000\text{ ms}$**; podsetnik pred početak i pred kraj zakazanog snimanja: **$60\text{ s}$**. | Integracioni i sistemski testovi tajmera (`TC-10`, `TC-13`, `TC-15`, `TC-24`, `TC-45`, `TC-52`, `TC-55`). | `HLR-02`, `HLR-06`, `HLR-07` \| `REQ-11`, `REQ-14`, `REQ-16`, `REQ-21`, `REQ-31`, `REQ-65`, `REQ-66`, `REQ-67`, `REQ-74` |
| **NFR-04** | **Odzivnost premotavanja snimka:** Skokovi i brzi vizuelni pregled kadrova tokom premotavanja moraju se izvršavati ujednačenim ritmom bez zamrzavanja plejera. | Skok po koraku iznosi **$\pm 5\text{ s}$**, dok je debounce i period osvežavanja pojedinačnog kadra pri držanju tastera **$250\text{ ms}$**. | Sistemski test premotavanja (`TC-33`). | `HLR-04`, `HLR-09` \| `REQ-43` |
| **NFR-05** | **Timeout mrežnih zahteva:** Sistem mora završiti svaki mrežni zahtev ka spoljnjem servisu koji ne dobije odgovor u zadatom roku. | Zahtev istekne posle **$5\text{ s}$**. | Integracioni i sistemski testovi prijave i pribavljanja ključa (`TC-01`, `TC-04`). | `HLR-01`, `HLR-02`, `HLR-08`, `HLR-11` \| `REQ-01`, `REQ-03` |
| **NFR-16** | **Detekcija prekida Live TV signala:** Sistem mora prepoznati da prijem Live TV signala nije dostupan i obavestiti korisnika. | Poruka "No Signal" prikazuje se ako validan prijem nije dostupan duže od **$5\text{ s}$**. | Sistemski test prekida signala (`TC-06`). | `HLR-02`, `HLR-08` \| `REQ-05` |

---

### 2.2 Bezbednost i zaštita sadržaja

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-06** | **Enkriptovano skladištenje i zabrana iznošenja van uređaja:** Snimljeni televizijski sadržaj nikada se ne sme zapisivati na disk u nezaštićenom obliku, niti prenositi na spoljne medijume. | **$0$** neenkriptovanih medijskih bajtova snimka na disku (uključujući i tokom `Cut`); **$100\%$** odbijenih pokušaja snimanja ili kopiranja na eksterne/USB putanje izvan internog skladišta. | Inspekcija fajl sistema + `ffprobe` nad snimljenim fajlom + testovi putanja (`TC-20`, `TC-26`, `TC-27`, `TC-36`, `TC-38`, `TC-50`). | `HLR-03`, `HLR-05`, `HLR-08`, `HLR-10` \| `REQ-26`, `REQ-34`, `REQ-36`, `REQ-47`, `REQ-49`, `REQ-61` |
| **NFR-07** | **Izolacija podataka o zaštiti snimaka:** Podaci o zaštiti snimaka (ključevi i opsezi važenja) moraju biti izdvojeni od korisničkog interfejsa i dostupni isključivo kroz zaštićeni mehanizam dešifrovanja. | Podaci o zaštiti smešteni su u izolovanom sistemskom delu memorije; Web UI nema direktan pristup ključevima niti fajlovima zaštite; neispravni ili nedostajući podaci o zaštiti uvek blokiraju reprodukciju. | Pregled arhitekture/koda + testovi odbijanja i izolacije (`TC-21`, `TC-30`, `TC-31`). | `HLR-04`, `HLR-10` \| `REQ-27`, `REQ-39`, `REQ-40` |
| **NFR-08** | **Izolacija korisnika i trajnost zaštite pri odjavi:** Svaki korisnik sme videti i obrađivati isključivo sopstvene snimke, a odjava ne sme uništiti zaštitu postojećih snimaka. | Korisnik vidi **$0$** snimaka drugih naloga (online i offline); `Log Out` briše isključivo sesiju/token korisnika, dok podaci o zaštiti snimaka ostaju očuvani sve do brisanja samog snimka (`Delete`). | Integracioni + sistemski test (`TC-26`, `TC-28`, `TC-34`, `TC-35`). | `HLR-01`, `HLR-04`, `HLR-10` \| `REQ-35`, `REQ-37`, `REQ-44`, `REQ-45`, `REQ-46` |

---

### 2.3 Pouzdanost i otpornost na greške

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-09** | **Otpornost snimanja na nagli prekid napajanja:** Snimljeni materijal i prateći podaci o zaštiti moraju ostati očuvani i čitljivi u slučaju iznenadnog gašenja uređaja ili procesa. | Inkrementalni upis i sinhronizacija na disk obezbeđuju oporavak i reprodukciju snimka do poslednjeg upisanog segmenta nakon prisilnog prekida (`SIGKILL` / nestanak struje). | Jedinični + sistemski test naglog prekida (`TC-21`). | `HLR-03` \| `REQ-27` |
| **NFR-10** | **Kontinuitet pri rotaciji ključa, adaptaciji kvaliteta i oporavku mreže:** Periodična promena ključa, adaptivna promena kvaliteta slike (ABR) i privremeni prekid mreže ne smeju izazvati pad aplikacije ni nepotreban „No Signal”. | Zamena ključa i prelaz između nivoa kvaliteta obavljaju se na granici segmenta bez prekida gledanja/snimanja; na slaboj mreži kvalitet pada bez prikaza „No Signal” dok je podržan najniži nivo, a po povratku mreže aplikacija se samostalno oporavlja. | Sistemski test rotacije, ABR adaptacije i prekida mreže (`TC-04`, `TC-06`, `TC-22`, `TC-49`, `TC-52`, `TC-54`). | `HLR-02`, `HLR-11` \| `REQ-03`, `REQ-06`, `REQ-28`, `REQ-73`, `REQ-75`, `REQ-76` |

---

### 2.4 Kvalitet A/V reprodukcije

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-11** | **A/V sinhronizacija (*Lipsync*) i kontinuitet toka:** Slika i zvuk moraju ostati međusobno usklađeni tokom gledanja uživo, nakon promene kanala tokom snimanja, kao i nakon premotavanja i skraćivanja (`Cut`). | Vremensko odstupanje između audio i video toka (*lipsync*) mora ostati unutar **$\le 150\text{ ms}$**, uz poravnanje rezova i premotavanja na važeće granice kadrova. | `ffprobe` inspekcija vremenskih oznaka (PTS/DTS) + provera uživo preko HDMI izlaza (`TC-03`, `TC-23`, `TC-33`, `TC-38`). | `HLR-11` \| `REQ-03`, `REQ-29`, `REQ-43`, `REQ-49` |

---

### 2.5 Dostupnost

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-12** | **Offline dostupnost snimljenih sadržaja:** Postojeći snimci prijavljenog korisnika moraju ostati pregledni i reproduktibilni i bez aktivne internet veze. | **$100\%$** lokalnih funkcija liste i reprodukcije sopstvenih snimaka radi bez pristupa mreži kada na uređaju postoje sačuvana sesija korisnika i odgovarajući podaci o zaštiti snimka. | Sistemski offline test (`TC-02`, `TC-28`, `TC-30`). | `HLR-04`, `HLR-08`, `HLR-10` \| `REQ-02`, `REQ-37`, `REQ-39` |

---

### 2.6 Resursi i ograničenja skladišta

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-13** | **Minimalna rezerva i rano upozorenje prostora na disku:** Sistem mora štititi uređaj od potpunog popunjavanja interne memorije tokom ručnog, zakazanog snimanja i kopiranja. | Minimalni prag slobodnog prostora iznosi **$500\text{ MB}$** (`storage.min_free_mb`); prag ranog upozorenja tokom snimanja iznosi **$60\text{ min}$** oprezne `1080p` procene preostalog snimanja (`storage.warn_free_minutes`, jednokratni `REC_SPACE_LOW`); pri padu ispod **$500\text{ MB}$** snimanje se automatski zaustavlja uz bezbedno čuvanje do tada snimljenog sadržaja. | Jedinični + sistemski test praga diska (`TC-24`, `TC-36`, `TC-42`, `TC-43`). | `HLR-03`, `HLR-06`, `HLR-08` \| `REQ-30`, `REQ-31`, `REQ-47`, `REQ-59`, `REQ-62` |

---

### 2.7 Prenosivost i nezavisnost

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-14** | **Nezavisnost od komercijalnog DRM-a i RF hardvera:** Rešenje mora raditi kao softverski Broadband OTT prijemnik na ciljnom Linux + Web okruženju bez vlasničkih DRM sistema i hardverskog tjunera. | **$0$** zavisnosti od Widevine/PlayReady/FairPlay DRM-a i hardverskog DVB tjunera/CAS-a; sve sistemske i OS zavisnosti izolovane su iza platformskog sloja apstrakcije. | Pregled arhitekture, koda i build konfiguracije (`TC-03`, `TC-05`, `TC-20`). | `HLR-09` \| `REQ-03`, `REQ-04`, `REQ-26` |

---

### 2.8 Verifikabilnost i ponovljivost

| ID | Opis zahteva | Merljivi kriterijum | Način verifikacije | Sledljivost |
| :--- | :--- | :--- | :--- | :--- |
| **NFR-15** | **Nezavisna verifikacija medija i formalna evidencija provere:** Test-mediji i rezultati snimanja/skraćivanja moraju biti proverljivi nezavisnim alatima i praćeni u formalnom planu testiranja. | Svi test-mediji imaju evidentiran identitet i kontrolnu sumu, provereni su nezavisnim alatom (`ffprobe`), a svaki test nosi jedan od 4 statusa (*uspešno / neuspešno / nije izvršeno / nije moguće proveriti*). | Plan provere + automatizovani testovi + `ffprobe` izveštaji (`TC-01`–`TC-55`). | `HLR-09`, `HLR-11` \| `REQ-01`–`REQ-76` |

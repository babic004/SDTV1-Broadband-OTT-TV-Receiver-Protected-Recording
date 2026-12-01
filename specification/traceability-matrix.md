# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Matrica sledljivosti (*Traceability Matrix*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 30.11.2026. | **Verzija:** 1.4

---

## 1. Svrha dokumenta i pravila sledljivosti

Ovaj dokument obezbeđuje potpunu dvosmernu sledljivost (*forward* i *backward traceability*) kroz sve faze V-modela za projekat **O03**:

$$\text{US / UC} \longleftrightarrow \text{HLR} \longleftrightarrow \text{FR (REQ)} \longleftrightarrow \text{NFR / TR-SW} \longleftrightarrow \text{TC}$$

Povezani dokumenti specifikacije:
* Korisničke priče: [user_story.md](./user_story.md) (`US-01`–`US-20`)
* Slučajevi korišćenja: [use_case.md](./use_case.md) (`UC-01`–`UC-08`)
* Zahtevi visokog nivoa: [HLR.md](./HLR.md) (`HLR-01`–`HLR-11`)
* Detaljni funkcionalni zahtevi: [FR.md](./FR.md) (`REQ-01`–`REQ-67`)
* Nefunkcionalni zahtevi: [NFR.md](./NFR.md) (`NFR-01`–`NFR-16`)
* Tehnički i softverski zahtevi: [TR-SW.md](./TR-SW.md) (`TR-SW-01`–`TR-SW-28`)
* Specifikacija i plan testiranja: [test_specification.md](./test_specification.md) (`TC-01`–`TC-50`)

---

## 2. Strateška matrica sledljivosti (`HLR-01`–`HLR-11`)

| HLR ID | Prioritet | Korisničke priče (`US`) | Slučajevi korišćenja (`UC`) | Funkcionalni zahtevi (`REQ`) | Nefunkcionalni zahtevi (`NFR`) | Tehnički zahtevi (`TR-SW`) | Test slučajevi (`TC`) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **HLR-01** | Obavezno | `US-01`, `US-14` | `UC-01`, `UC-08` | `REQ-01`, `REQ-02`, `REQ-35` , `REQ-51` | `NFR-05`, `NFR-08` | `TR-SW-01`, `TR-SW-02`, `TR-SW-04`, `TR-SW-24` | `TC-01`, `TC-02`, `TC-35` |
| **HLR-02** | Obavezno | `US-01`–`US-07` | `UC-01`, `UC-02`, `UC-03` | `REQ-03`–`REQ-18`, `REQ-63`, `REQ-66`, `REQ-67` | `NFR-02`, `NFR-03`, `NFR-05`, `NFR-10`, `NFR-16` | `TR-SW-03`, `TR-SW-05`–`TR-SW-09`, `TR-SW-24`–`TR-SW-26` | `TC-03`–`TC-18`, `TC-49` |
| **HLR-03** | Obavezno | `US-08`, `US-09`, `US-10` | `UC-02`, `UC-04`, `UC-08` | `REQ-20`–`REQ-26`, `REQ-35` , `REQ-48`, `REQ-49`, `REQ-51`, `REQ-62` | `NFR-06`, `NFR-09`, `NFR-13` | `TR-SW-04`, `TR-SW-10`–`TR-SW-15`, `TR-SW-19`, `TR-SW-24` | `TC-20`–`TC-26`, `TC-35`, `TC-50` |
| **HLR-04** | Obavezno | `US-11`, `US-12`, `US-13`, `US-15`, `US-16` | `UC-01`, `UC-06`, `UC-07` | `REQ-28`–`REQ-34` , `REQ-50` | `NFR-04`, `NFR-07`, `NFR-08`, `NFR-12` | `TR-SW-08`, `TR-SW-16`–`TR-SW-18`, `TR-SW-20`, `TR-SW-23`, `TR-SW-24`, `TR-SW-26` | `TC-28`–`TC-34` |
| **HLR-05** | Proširenje | `US-17`, `US-18` | `UC-06`, `UC-07` | `REQ-29`, `REQ-36`, `REQ-37`, `REQ-38` | `NFR-06` | `TR-SW-19`, `TR-SW-21`, `TR-SW-22`, `TR-SW-24`–`TR-SW-26` | `TC-29`, `TC-36`, `TC-37`, `TC-38` |
| **HLR-06** | Proširenje | `US-19`, `US-20` | `UC-05`, `UC-08` | `REQ-39`–`REQ-47` , `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-57`, `REQ-58`, `REQ-59`, `REQ-60`, `REQ-61`, `REQ-62`, `REQ-65` | `NFR-03`, `NFR-13` | `TR-SW-03`, `TR-SW-19`, `TR-SW-24`, `TR-SW-26`–`TR-SW-28` | `TC-39`–`TC-47` |
| **HLR-07** | Obavezno | `US-01`–`US-20` | `UC-01`–`UC-08` | `REQ-01`, `REQ-08`, `REQ-10`–`REQ-13`, `REQ-15`–`REQ-20`, `REQ-25`, `REQ-26`, `REQ-28`, `REQ-29`, `REQ-32`–`REQ-35`, `REQ-37`, `REQ-39`, `REQ-44`, `REQ-45`, `REQ-49`, `REQ-50`, `REQ-51`, `REQ-60`, `REQ-61`, `REQ-62`, `REQ-63`, `REQ-64`, `REQ-67` | `NFR-03` | `TR-SW-24`, `TR-SW-26` | `TC-01`, `TC-08`, `TC-10`–`TC-13`, `TC-15`–`TC-20`, `TC-25`, `TC-26`, `TC-28`, `TC-29`, `TC-32`–`TC-35`, `TC-37`, `TC-39`, `TC-44`, `TC-45` |
| **HLR-08** | Obavezno | `US-01`, `US-04`, `US-05`, `US-07`, `US-08`, `US-10`, `US-13`, `US-17`, `US-19`, `US-20` | `UC-01`, `UC-02`, `UC-04`–`UC-08` | `REQ-01`–`REQ-07`, `REQ-14`, `REQ-17`, `REQ-21`, `REQ-24`, `REQ-26`, `REQ-27`, `REQ-36`, `REQ-40`–`REQ-43`, `REQ-47` , `REQ-48`, `REQ-49`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-57`, `REQ-58`, `REQ-59`, `REQ-66`, `REQ-67` | `NFR-05`, `NFR-06`, `NFR-12`, `NFR-13`, `NFR-16` | `TR-SW-01`–`TR-SW-03`, `TR-SW-05`–`TR-SW-09`, `TR-SW-11`, `TR-SW-14`, `TR-SW-15`, `TR-SW-19`, `TR-SW-21`, `TR-SW-27`, `TR-SW-28` | `TC-01`–`TC-07`, `TC-14`, `TC-17`, `TC-21`, `TC-24`, `TC-26`, `TC-27`, `TC-36`, `TC-40`–`TC-43`, `TC-47` |
| **HLR-09** | Obavezno | `US-01`–`US-04`, `US-07`, `US-08`, `US-16`, `US-18` | `UC-01`, `UC-02`, `UC-04`, `UC-06`, `UC-07` | `REQ-09`, `REQ-12`, `REQ-33` | `NFR-01`, `NFR-02`, `NFR-04`, `NFR-14`, `NFR-15` | `TR-SW-06`, `TR-SW-08`, `TR-SW-18`, `TR-SW-24`–`TR-SW-26` | `TC-09`, `TC-12`, `TC-33`, `TC-48` |
| **HLR-10** | Obavezno | `US-08`, `US-10`–`US-15`, `US-17`, `US-18` | `UC-04`, `UC-06`, `UC-07`, `UC-08` | `REQ-20`–`REQ-22`, `REQ-25`, `REQ-27`, `REQ-28`, `REQ-30`, `REQ-31`, `REQ-34`–`REQ-36`, `REQ-38`, `REQ-46` , `REQ-51`, `REQ-65` | `NFR-06`, `NFR-07`, `NFR-08`, `NFR-12` | `TR-SW-04`, `TR-SW-10`–`TR-SW-13`, `TR-SW-16`, `TR-SW-17`, `TR-SW-19`–`TR-SW-23`, `TR-SW-28` | `TC-20`–`TC-22`, `TC-25`, `TC-27`, `TC-28`, `TC-30`, `TC-31`, `TC-34`–`TC-36`, `TC-38`, `TC-46` |
| **HLR-11** | Obavezno | `US-01`, `US-02`, `US-06`, `US-08`, `US-12`, `US-16`, `US-18` | `UC-01`–`UC-04`, `UC-06`, `UC-07` | `REQ-03`, `REQ-04`, `REQ-23`, `REQ-30`, `REQ-33`, `REQ-38` | `NFR-05`, `NFR-10`, `NFR-11`, `NFR-15` | `TR-SW-05`–`TR-SW-08`, `TR-SW-13`, `TR-SW-16`, `TR-SW-18`, `TR-SW-22` | `TC-03`, `TC-04`, `TC-23`, `TC-30`, `TC-33`, `TC-38` |

---

## 3. Detaljna matrica funkcionalnih zahteva (`REQ-01`–`REQ-67`)

Napomena: `NFR-15` (nezavisna verifikacija medija i formalna evidencija provere) i `TR-SW-24` (lokalni REST/SSE most) primenjuju se poprečno na ceo opseg zahteva `REQ-01`–`REQ-67`; u tabeli su za svaki zahtev navedeni neposredno povezani `NFR` i `TR-SW` zahtevi.

| REQ ID | Naziv zahteva | Prioritet | `US` | `UC` | `HLR` | `NFR` | `TR-SW` | Test slučaj (`TC`) | Nivo provere |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **REQ-01** | Prva prijava korisnika | Obavezno | `US-01` | `UC-01` | `HLR-01`, `HLR-07`, `HLR-08` | `NFR-05` | `TR-SW-01`, `TR-SW-24` | `TC-01` | Integracioni + Prihvatanje |
| **REQ-02** | Automatsko prepoznavanje sačuvane sesije | Obavezno | `US-01` | `UC-01` | `HLR-01`, `HLR-08` | `NFR-12` | `TR-SW-02`, `TR-SW-09`, `TR-SW-24` | `TC-02` | Sistemski |
| **REQ-03** | Pokretanje Live TV kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08`, `HLR-11` | `NFR-11`, `NFR-14` | `TR-SW-05`, `TR-SW-06`, `TR-SW-08`, `TR-SW-24` | `TC-03` | Integracioni + Prihvatanje |
| **REQ-04** | Nastavak Live TV-a pri promeni ključa | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08`, `HLR-11` | `NFR-10` | `TR-SW-05`, `TR-SW-07`, `TR-SW-24` | `TC-04`, `TC-49` | Sistemski + Prihvatanje |
| **REQ-05** | Reprodukcija neenkriptovanog kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-14` | `TR-SW-05`, `TR-SW-06`, `TR-SW-24` | `TC-05` | Integracioni |
| **REQ-06** | Obaveštenje o prekidu mrežnog Live TV prijema | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-16` | `TR-SW-09`, `TR-SW-24` | `TC-06` | Sistemski |
| **REQ-07** | Pamćenje poslednjeg gledanog kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-07` | Jedinični + Sistemski |
| **REQ-08** | Promena kanala strelicama | Obavezno | `US-02` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-06`, `TR-SW-24`, `TR-SW-26` | `TC-08` | Integracioni |
| **REQ-09** | Učitavanje poslednjeg izabranog kanala pri brzom listanju | Obavezno | `US-02` | `UC-02` | `HLR-02`, `HLR-09` | `NFR-01`, `NFR-02` | `TR-SW-24`, `TR-SW-25`, `TR-SW-26` | `TC-09`, `TC-48` | Integracioni |
| **REQ-10** | Direktan unos broja kanala | Obavezno | `US-03` | `UC-02` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-24`, `TR-SW-26` | `TC-10` | Integracioni |
| **REQ-11** | Prikaz centrirane liste kanala | Obavezno | `US-04` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-11` | Prihvatanje |
| **REQ-12** | Ciklično kretanje i izbor kanala iz liste | Obavezno | `US-04` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-09` | `NFR-01`, `NFR-02` | `TR-SW-24`, `TR-SW-25`, `TR-SW-26` | `TC-12`, `TC-48` | Integracioni |
| **REQ-13** | Prikaz i zatvaranje Info Bannera | Obavezno | `US-05` | `UC-02` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-24`, `TR-SW-26` | `TC-13` | Integracioni |
| **REQ-14** | Sadržaj Info Bannera i obrada nedostupnih programskih informacija | Obavezno | `US-05` | `UC-02` | `HLR-02`, `HLR-08` | — | `TR-SW-09`, `TR-SW-24`, `TR-SW-26` | `TC-14` | Integracioni |
| **REQ-15** | Podešavanje jačine zvuka | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-03`, `TR-SW-24`, `TR-SW-26` | `TC-15` | Integracioni |
| **REQ-16** | Utišavanje i automatski izlaz iz Mute režima | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-16` | Integracioni |
| **REQ-17** | Prikaz elektronskog programskog vodiča (EPG) | Obavezno | `US-07` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | — | `TR-SW-09`, `TR-SW-24`, `TR-SW-26` | `TC-17` | Integracioni |
| **REQ-18** | Navigacija kroz EPG i promena kanala iz vodiča | Obavezno | `US-07` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-18` | Prihvatanje |
| **REQ-19** | Navigacija unazad tasterom ESC | Obavezno | `US-01`–`US-20` | `UC-01`–`UC-08` | `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-19` | Prihvatanje |
| **REQ-20** | Pokretanje ručnog snimanja | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-10` | `NFR-06`, `NFR-14` | `TR-SW-10`, `TR-SW-13`, `TR-SW-24` | `TC-20`, `TC-50` | Sistemski |
| **REQ-21** | Kreiranje snimka sa podrazumevanim podacima | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08`, `HLR-10` | `NFR-07`, `NFR-09` | `TR-SW-11`, `TR-SW-12`, `TR-SW-24` | `TC-21` | Jedinični + Sistemski |
| **REQ-22** | Reproduktivnost snimka posle promene ključa | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-10` | `NFR-10` | `TR-SW-13`, `TR-SW-24` | `TC-22` | Jedinični + Integracioni |
| **REQ-23** | Nastavak snimanja pri promeni kanala | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-11` | `NFR-11` | `TR-SW-13`, `TR-SW-24` | `TC-23` | Sistemski |
| **REQ-24** | Odbijanje snimanja zbog nedovoljno prostora | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08` | `NFR-13` | `TR-SW-14`, `TR-SW-24` | `TC-24` | Jedinični + Sistemski |
| **REQ-25** | Pauziranje i nastavljanje snimanja | Obavezno | `US-09` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-10` | — | `TR-SW-13`, `TR-SW-24` | `TC-25` | Sistemski |
| **REQ-26** | Zaustavljanje ručnog snimanja | Obavezno | `US-10` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-08` | `NFR-06` | `TR-SW-15`, `TR-SW-19`, `TR-SW-24` | `TC-26` | Integracioni + Prihvatanje |
| **REQ-27** | Ograničenje odredišta na interno skladište | Obavezno | `US-10`, `US-17` | `UC-04`, `UC-07` | `HLR-08`, `HLR-10` | `NFR-06` | `TR-SW-19`, `TR-SW-24` | `TC-27` | Jedinični |
| **REQ-28** | Prikaz liste snimaka korisnika | Obavezno | `US-11`, `US-13` | `UC-06` | `HLR-04`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-20`, `TR-SW-24` | `TC-28` | Integracioni + Sistemski |
| **REQ-29** | Izbor radnje nad snimkom | Obavezno | `US-11` | `UC-06`, `UC-07` | `HLR-04`, `HLR-05`, `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-29` | Integracioni |
| **REQ-30** | Reprodukcija snimka | Obavezno | `US-12`, `US-13` | `UC-06` | `HLR-04`, `HLR-10`, `HLR-11` | `NFR-07`, `NFR-12` | `TR-SW-08`, `TR-SW-16`, `TR-SW-24` | `TC-30` | Sistemski + Prihvatanje |
| **REQ-31** | Blokada reprodukcije neispravnog snimka | Obavezno | `US-13` | `UC-06` | `HLR-04`, `HLR-10` | `NFR-07` | `TR-SW-17`, `TR-SW-24` | `TC-31` | Jedinični + Prihvatanje |
| **REQ-32** | Pauziranje i nastavljanje reprodukcije | Obavezno | `US-12` | `UC-06` | `HLR-04`, `HLR-07` | — | `TR-SW-18`, `TR-SW-24`, `TR-SW-26` | `TC-32` | Integracioni |
| **REQ-33** | Premotavanje snimka i pregled kadrova | Obavezno | `US-16` | `UC-06` | `HLR-04`, `HLR-07`, `HLR-09`, `HLR-11` | `NFR-04`, `NFR-11` | `TR-SW-18`, `TR-SW-24`, `TR-SW-26` | `TC-33` | Sistemski |
| **REQ-34** | Brisanje sopstvenog snimka | Obavezno | `US-15` | `UC-07` | `HLR-04`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-23`, `TR-SW-24` | `TC-34` | Integracioni + Sistemski |
| **REQ-35** | Odjava korisnika | Obavezno | `US-14` | `UC-08` | `HLR-01`, `HLR-03`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-04`, `TR-SW-24` | `TC-35` | Sistemski |
| **REQ-36** | Kopiranje sopstvenog snimka | Proširenje | `US-17` | `UC-07` | `HLR-05`, `HLR-08`, `HLR-10` | `NFR-01`, `NFR-06`, `NFR-13` | `TR-SW-19`, `TR-SW-21`, `TR-SW-24`, `TR-SW-25` | `TC-36`, `TC-48` | Integracioni |
| **REQ-37** | Provera parametara skraćivanja | Proširenje | `US-18` | `UC-07` | `HLR-05`, `HLR-07` | — | `TR-SW-22`, `TR-SW-24` | `TC-37` | Jedinični + Integracioni |
| **REQ-38** | Skraćivanje snimka | Proširenje | `US-18` | `UC-07` | `HLR-05`, `HLR-10`, `HLR-11` | `NFR-01`, `NFR-06`, `NFR-11` | `TR-SW-22`, `TR-SW-24`, `TR-SW-25` | `TC-38`, `TC-48` | Jedinični + Sistemski |
| **REQ-39** | Struktura menija podešavanja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-39` | Prihvatanje |
| **REQ-40** | Pristup podešavanjima slike | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-40` | Integracioni |
| **REQ-41** | Izbor audio profila | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-41` | Integracioni |
| **REQ-42** | Stavke kategorije Recordings | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-19`, `TR-SW-24`, `TR-SW-27` | `TC-42` | Integracioni |
| **REQ-43** | Kreiranje zakazanog termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-08` | `NFR-13` | `TR-SW-19`, `TR-SW-24`, `TR-SW-28` | `TC-43` | Jedinični + Integracioni |
| **REQ-44** | Prikaz zakazanih termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | — | `TR-SW-24`, `TR-SW-28` | `TC-44` | Integracioni |
| **REQ-45** | Podsetnik pred zakazano snimanje | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | `NFR-03` | `TR-SW-24`, `TR-SW-28` | `TC-45` | Integracioni |
| **REQ-46** | Početak zakazanog snimanja | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-10` | — | `TR-SW-24`, `TR-SW-28` | `TC-46` | Sistemski |
| **REQ-47** | Obaveštenje o propuštenom terminu | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-08` | — | `TR-SW-24`, `TR-SW-28` | `TC-47` | Sistemski |
| `REQ-48` | Zaustavljanje snimanja zbog manjka prostora | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08` | `NFR-13` | `TR-SW-14` | `TC-24` | Jedinični + Sistemski |
| `REQ-49` | Izmena naziva i lokacije snimka | Obavezno | `US-10` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-08` | `NFR-06` | `TR-SW-15`, `TR-SW-19` | `TC-26` | Integracioni + Prihvatanje |
| `REQ-50` | Zaustavljanje reprodukcije snimka | Obavezno | `US-12` | `UC-06` | `HLR-04`, `HLR-07` | — | `TR-SW-18`, `TR-SW-26` | `TC-32` | Integracioni |
| `REQ-51` | Potvrda odjave tokom snimanja | Obavezno | `US-14` | `UC-08` | `HLR-01`, `HLR-03`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-04`, `TR-SW-24` | `TC-35` | Sistemski |
| `REQ-52` | Podešavanje osvetljenja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-40` | Integracioni |
| `REQ-53` | Podešavanje kontrasta | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-40` | Integracioni |
| `REQ-54` | Podešavanje veličine teksta | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-40` | Integracioni |
| `REQ-55` | Podešavanje rezolucije prozora | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-40` | Integracioni |
| `REQ-56` | Prikaz izlaza zvuka | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-03`, `TR-SW-24` | `TC-41` | Integracioni |
| `REQ-57` | Prikaz slobodnog prostora | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | `NFR-13` | `TR-SW-24`, `TR-SW-27` | `TC-42` | Integracioni |
| `REQ-58` | Prikaz zauzetog prostora | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-24`, `TR-SW-27` | `TC-42` | Integracioni |
| `REQ-59` | Promena podrazumevane lokacije snimanja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | `NFR-06` | `TR-SW-19`, `TR-SW-24` | `TC-42` | Integracioni |
| `REQ-60` | Otkazivanje zakazanog termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | — | `TR-SW-24`, `TR-SW-28` | `TC-44` | Integracioni |
| `REQ-61` | Otkazivanje termina iz podsetnika | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | `NFR-03` | `TR-SW-24`, `TR-SW-28` | `TC-45` | Integracioni |
| `REQ-62` | Razrešenje sukoba sa ručnim snimanjem | Proširenje | `US-20` | `UC-05` | `HLR-03`, `HLR-06`, `HLR-07` | — | `TR-SW-24`, `TR-SW-28` | `TC-45` | Integracioni |
| `REQ-63` | Prikaz OSD nivoa jačine zvuka | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-24`, `TR-SW-26` | `TC-15` | Integracioni |
| `REQ-64` | Unos teksta bez globalnih prečica | Obavezno | `US-01–US-20` | `UC-01–UC-08` | `HLR-07` | — | `TR-SW-24`, `TR-SW-26` | `TC-19` | Prihvatanje |
| `REQ-65` | Zaustavljanje zakazanog snimanja | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-10` | — | `TR-SW-24`, `TR-SW-28` | `TC-46` | Sistemski |
| `REQ-66` | Oporavak Live TV-a posle mrežnog prekida | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-10` | `TR-SW-07`, `TR-SW-09`, `TR-SW-24` | `TC-06` | Sistemski |
| `REQ-67` | Promena kanala tokom prekida signala | Obavezno | `US-01` | `UC-01`, `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | — | `TR-SW-09`, `TR-SW-24`, `TR-SW-26` | `TC-06` | Sistemski |

---

## 4. Matrica nefunkcionalnih zahteva (`NFR-01`–`NFR-16`)

| NFR ID | Kategorija | `HLR` | `REQ` | `TR-SW` | Test slučajevi (`TC`) / Verifikacija |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **NFR-01** | Performanse i odzivnost ($\le 100\text{ ms}$) | `HLR-09` | `REQ-09`, `REQ-12`, `REQ-36`, `REQ-38` | `TR-SW-24`, `TR-SW-25`, `TR-SW-26` | `TC-09`, `TC-48` |
| **NFR-02** | Rapid Zapping ($500\text{ ms}$ debounce + otkazivanje) | `HLR-02`, `HLR-09` | `REQ-09`, `REQ-12` | `TR-SW-25`, `TR-SW-26` | `TC-09`, `TC-12`, `TC-48` |
| **NFR-03** | OSD tajmeri ($2\text{ s}$, $5\text{ s}$, $60\text{ s}$) | `HLR-02`, `HLR-06`, `HLR-07` | `REQ-10`, `REQ-13`, `REQ-15`, `REQ-45` , `REQ-63` | `TR-SW-26`, `TR-SW-28` | `TC-10`, `TC-13`, `TC-15`, `TC-45` |
| **NFR-04** | Odzivnost premotavanja ($\pm 5\text{ s}$, $250\text{ ms}$) | `HLR-04`, `HLR-09` | `REQ-33` | `TR-SW-18`, `TR-SW-26` | `TC-33` |
| **NFR-05** | Timeout mrežnih zahteva ($5\text{ s}$) | `HLR-01`, `HLR-02`, `HLR-08`, `HLR-11` | `REQ-01`, `REQ-04` | `TR-SW-01`, `TR-SW-07`, `TR-SW-09` | `TC-01`, `TC-04` |
| **NFR-16** | Detekcija prekida Live TV signala ($5\text{ s}$) | `HLR-02`, `HLR-08` | `REQ-06` | `TR-SW-09` | `TC-06` |
| **NFR-06** | Enkriptovano skladištenje i zabrana USB/eksternih putanja | `HLR-03`, `HLR-05`, `HLR-08`, `HLR-10` | `REQ-20`, `REQ-27`, `REQ-36`, `REQ-38` , `REQ-49` | `TR-SW-10`, `TR-SW-11`, `TR-SW-15`, `TR-SW-19`, `TR-SW-21`, `TR-SW-22` | `TC-20`, `TC-27`, `TC-36`, `TC-38`, `TC-50` |
| **NFR-07** | Izolacija podataka o zaštiti snimaka | `HLR-04`, `HLR-10` | `REQ-21`, `REQ-30`, `REQ-31` | `TR-SW-11`, `TR-SW-16`, `TR-SW-17`, `TR-SW-21` | `TC-21`, `TC-30`, `TC-31` + pregled arhitekture |
| **NFR-08** | Izolacija korisnika i trajnost zaštite pri odjavi | `HLR-01`, `HLR-04`, `HLR-10` | `REQ-28`, `REQ-34`, `REQ-35` , `REQ-51` | `TR-SW-04`, `TR-SW-11`, `TR-SW-20`, `TR-SW-23` | `TC-28`, `TC-34`, `TC-35` |
| **NFR-09** | Otpornost snimanja na nagli prekid napajanja (`SIGKILL`) | `HLR-03` | `REQ-21` | `TR-SW-12` | `TC-21` |
| **NFR-10** | Kontinuitet pri rotaciji ključa i oporavku mreže | `HLR-02`, `HLR-11` | `REQ-04`, `REQ-66` | `TR-SW-05`, `TR-SW-07`, `TR-SW-13` | `TC-04`, `TC-06`, `TC-22`, `TC-49` |
| **NFR-11** | A/V sinhronizacija (*Lipsync* $\le 150\text{ ms}$) | `HLR-11` | `REQ-03`, `REQ-23`, `REQ-33`, `REQ-38` | `TR-SW-13`, `TR-SW-18`, `TR-SW-22` | `TC-03`, `TC-23`, `TC-33`, `TC-38` + `ffprobe` |
| **NFR-12** | Offline dostupnost snimljenih sadržaja ($100\%$) | `HLR-04`, `HLR-08`, `HLR-10` | `REQ-02`, `REQ-30` | `TR-SW-02`, `TR-SW-16` | `TC-02`, `TC-28`, `TC-30` |
| **NFR-13** | Minimalna rezerva prostora na disku ($500\text{ MB}$) | `HLR-03`, `HLR-06`, `HLR-08` | `REQ-24`, `REQ-36`, `REQ-43` , `REQ-48` | `TR-SW-14`, `TR-SW-21`, `TR-SW-27`, `TR-SW-28` | `TC-24`, `TC-36`, `TC-43` |
| **NFR-14** | Nezavisnost od komercijalnog DRM-a i RF hardvera | `HLR-09` | `REQ-03`, `REQ-05`, `REQ-20` | `TR-SW-06`, `TR-SW-08` | `TC-03`, `TC-05`, `TC-20` + inspekcija koda/builda |
| **NFR-15** | Nezavisna verifikacija medija i formalna evidencija | `HLR-09`, `HLR-11` | `REQ-01`–`REQ-67` | `TR-SW-22` | `TC-01`–`TC-50` + `ffprobe` izveštaji |

---

## 5. Matrica tehničkih softverskih zahteva (`TR-SW-01`–`TR-SW-28`)

| TR-SW ID | Naziv tehničkog zahteva | Sloj / Modul | `REQ` | `NFR` | Test slučajevi (`TC`) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **TR-SW-01** | REST prijava, perzistencija i `chmod 600` zaštita tokena | MW (`Setup`) + PAL (`I_OttMiddlewareClient`) | `REQ-01` | `NFR-05` | `TC-01` |
| **TR-SW-02** | Validacija sačuvanog tokena pri startu i offline identitet | MW (`Setup`) + PAL (`I_OttMiddlewareClient`) | `REQ-02` | `NFR-12` | `TC-02` |
| **TR-SW-03** | Konfiguracija poslednjeg kanala i A/V postavki | MW (`Setup`) + PAL (`I_StoragePAL`) | `REQ-07`, `REQ-15`, `REQ-40`, `REQ-41`, `REQ-42` , `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-57`, `REQ-58`, `REQ-59`, `REQ-63` | — | `TC-07`, `TC-15`, `TC-40`, `TC-41`, `TC-42` |
| **TR-SW-04** | Selektivno brisanje tokena pri `Log Out` | MW (`Setup`, `PVR Control`) | `REQ-35` , `REQ-51` | `NFR-08` | `TC-35` |
| **TR-SW-05** | Preuzimanje MPD/fMP4 segmenata i ekstrakcija `X-Key-Id` | MW (`Stream RX`) + PAL (`libcurl`) | `REQ-03`, `REQ-04`, `REQ-05` | `NFR-10` | `TC-03`, `TC-04`, `TC-05` |
| **TR-SW-06** | XOR-128 dekripcija Live toka (bez keširanja ključeva) preko `I_SystemCryptoPAL` | PAL (`I_SystemCryptoPAL`) | `REQ-03`, `REQ-05`, `REQ-08` | `NFR-14` | `TC-03`, `TC-05`, `TC-08` |
| **TR-SW-07** | Asinhrona zamena ključa i oporavak pri prekidu mreže | MW (`Player & Route Manager`) | `REQ-04`, `REQ-66` | `NFR-05`, `NFR-10` | `TC-04`, `TC-06`, `TC-49` |
| **TR-SW-08** | Lokalni HTTP medijski endpoint (`I_LocalMediaStream`) | MW (`Local Media Endpoint`) + Web (Shaka Player/MSE) | `REQ-03`, `REQ-30` | `NFR-14` | `TC-03`, `TC-30` |
| **TR-SW-09** | Detekcija gubitka signala i EPG REST sinhronizacija (start + na 30 min) | MW (`Stream RX`, `EPG Control`) | `REQ-02`, `REQ-06`, `REQ-14`, `REQ-17`, `REQ-66`, `REQ-67` | `NFR-05`, `NFR-16` | `TC-06`, `TC-14`, `TC-17` |
| **TR-SW-10** | Paralelno grananje enkriptovanih `.m4s` segmenata | MW (`Stream RX` → `PVR Writer`) | `REQ-20` | `NFR-06` | `TC-20`, `TC-50` |
| **TR-SW-11** | Struktura kontejnera snimka i `.keys.json` tabele | MW (`PVR Control`) + PAL (`I_SystemCryptoPAL`) | `REQ-21` | `NFR-06`, `NFR-07`, `NFR-08` | `TC-21` |
| **TR-SW-12** | Inkrementalni upis sa `fflush`/`fsync` | PAL (`I_StoragePAL`, `I_SystemCryptoPAL`) | `REQ-21` | `NFR-09` | `TC-21` |
| **TR-SW-13** | Ažuriranje `.keys.json` pri rotaciji, promeni kanala i pauzi | MW (`PVR Control`) | `REQ-20`, `REQ-22`, `REQ-23`, `REQ-25` | `NFR-10`, `NFR-11` | `TC-22`, `TC-23`, `TC-25`, `TC-50` |
| **TR-SW-14** | Nadzor slobodnog prostora preko `statvfs` ($500\text{ MB}$) | PAL (`I_StoragePAL`) + MW (`PVR Control`) | `REQ-24` , `REQ-48` | `NFR-13` | `TC-24` |
| **TR-SW-15** | Finalizacija, preimenovanje i održavanje reference na `.keys.json` | MW (`PVR Control`) + PAL (`I_StoragePAL`) | `REQ-26` , `REQ-49` | `NFR-06` | `TC-26` |
| **TR-SW-16** | Sistemska funkcija za dekriptovanje snimka (`I_SystemCryptoPAL`) | MW (`PVR Reader`) + PAL (`I_SystemCryptoPAL`) | `REQ-30` | `NFR-07`, `NFR-12` | `TC-30` |
| **TR-SW-17** | Validacija `.keys.json` i ISO BMFF potpisa (`ERR_KEY_*`) | PAL (`I_SystemCryptoPAL`) | `REQ-31` | `NFR-07` | `TC-31` |
| **TR-SW-18** | Seek na I-frejm/segment granicu i pregled kadrova | MW (`PVR Reader`) | `REQ-32`, `REQ-33` , `REQ-50` | `NFR-04`, `NFR-11` | `TC-32`, `TC-33` |
| **TR-SW-19** | Kanonikalizacija putanja (`realpath`) i blokada USB/eksternih putanja | PAL (`I_StoragePAL` — Storage Guard) | `REQ-26`, `REQ-27`, `REQ-36`, `REQ-42`, `REQ-43` , `REQ-49`, `REQ-59` | `NFR-06` | `TC-26`, `TC-27`, `TC-36`, `TC-42`, `TC-43` |
| **TR-SW-20** | Filtriranje liste snimaka i HTTP `403` kontrola vlasništva | MW (`PVR Control`, `I_WebControlAPI`) | `REQ-28` | `NFR-08` | `TC-28` |
| **TR-SW-21** | Interno kopiranje snimka i kloniranje `.keys.json` (`Copy`) | MW (`PVR Control`) + PAL (`I_StoragePAL`, `I_SystemCryptoPAL`) | `REQ-36` | `NFR-06`, `NFR-07`, `NFR-13` | `TC-36` |
| **TR-SW-22** | Enkriptovano skraćivanje (`Cut`) i reindeksiranje `.keys.json` | MW (`PVR Control`) + PAL (`I_SystemCryptoPAL`) | `REQ-37`, `REQ-38` | `NFR-06`, `NFR-11`, `NFR-15` | `TC-37`, `TC-38` |
| **TR-SW-23** | Atomično uklanjanje snimka, metapodataka i `.keys.json` (`Delete`) | MW (`PVR Control`) + PAL (`I_StoragePAL`, `I_SystemCryptoPAL`) | `REQ-34` | `NFR-08` | `TC-34` |
| **TR-SW-24** | Lokalni REST/SSE most (`I_WebControlAPI`) i CORS | MW (`Local HTTP/SSE Bridge`) | `REQ-01`–`REQ-67` | `NFR-01` | `TC-01`–`TC-50` |
| **TR-SW-25** | Asinhrono izvršavanje u nitima i otkazivanje (`request_id`) | MW (`Service Control`, `PVR Control`, `OS/Threading`) | `REQ-09`, `REQ-12`, `REQ-36`, `REQ-38` | `NFR-01`, `NFR-02` | `TC-09`, `TC-12`, `TC-36`, `TC-38`, `TC-48` |
| **TR-SW-26** | MVP Web UI, `KeyboardEvent` ruter i OSD tajmeri | Web App (`View` / `Presenter` / `Model`) | `REQ-08`–`REQ-19`, `REQ-29`, `REQ-32`, `REQ-33`, `REQ-39` , `REQ-50`, `REQ-63`, `REQ-64` | `NFR-01`, `NFR-02`, `NFR-03`, `NFR-04` | `TC-08`–`TC-19`, `TC-29`, `TC-32`, `TC-33`, `TC-39`, `TC-48` |
| **TR-SW-27** | Izračun statistike memorije u `Settings → Recordings` | PAL (`I_StoragePAL`) + MW (`PVR Control`) | `REQ-42` , `REQ-57`, `REQ-58` | `NFR-13` | `TC-42` |
| **TR-SW-28** | Perzistentni `Reminder / Scheduler` i detekcija propuštenih termina | MW (`Reminder / Scheduler`) | `REQ-43`–`REQ-47` , `REQ-60`, `REQ-61`, `REQ-62`, `REQ-65` | `NFR-03`, `NFR-13` | `TC-43`–`TC-47` |

---

## 6. Izveštaj o pokrivenosti (*Coverage Summary*)

| Artefakt specifikacije | Ukupan broj | Pokriveno sledljivošću | Nepokriveni (*Orphans*) | Napomena |
| :--- | :---: | :---: | :---: | :--- |
| Korisničke priče (`US`) | 20 | 20 ($100\%$) | 0 | Sve mapirane na `UC`, `HLR` i `REQ`. |
| Slučajevi korišćenja (`UC`) | 8 | 8 ($100\%$) | 0 | Svi mapirani na `HLR` i `REQ`. |
| Zahtevi visokog nivoa (`HLR`) | 11 | 11 ($100\%$) | 0 | 9 obaveznih (`HLR-01`–`04`, `HLR-07`–`11`), 2 proširenja (`HLR-05`, `HLR-06`). |
| Funkcionalni zahtevi (`REQ`) | 67 | 67 (100%) | 0 | 43 obavezna i 24 proširenja; pojedinačne veze navedene su u tabelama. |
| Nefunkcionalni zahtevi (`NFR`) | 16 | 16 ($100\%$) | 0 | Svaki `NFR` ima merljiv kriterijum i bar jedan `TC` ili formalnu inspekciju. |
| Tehnički zahtevi (`TR-SW`) | 28 | 28 ($100\%$) | 0 | Svaki `TR-SW` direktno podržava bar jedan `REQ` i pokriven je testom. |
| Test slučajevi (`TC`) | 50 | 50 (100%) | 0 | TC-01–TC-47 pokrivaju funkcionalne tokove; TC-48–TC-50 pokrivaju odzivnost i dodatne scenarije. |

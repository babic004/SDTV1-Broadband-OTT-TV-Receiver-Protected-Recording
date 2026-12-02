# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** Matrica sledljivosti (*Traceability Matrix*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.8

---

## 1. Svrha dokumenta i pravila sledljivosti

Ovaj dokument obezbeđuje potpunu dvosmernu sledljivost (*forward* i *backward traceability*) kroz sve faze V-modela za projekat **O03**:

$$\text{US / UC} \longleftrightarrow \text{HLR} \longleftrightarrow \text{FR (REQ)} \longleftrightarrow \text{NFR / TR-SW} \longleftrightarrow \text{TC}$$

Povezani dokumenti specifikacije:
* Korisničke priče: [user_story.md](./user_story.md) (`US-01`–`US-22`)
* Slučajevi korišćenja: [use_case.md](./use_case.md) (`UC-01`–`UC-09`)
* Zahtevi visokog nivoa: [HLR.md](./HLR.md) (`HLR-01`–`HLR-11`)
* Detaljni funkcionalni zahtevi: [FR.md](./FR.md) (`REQ-01`–`REQ-76`)
* Nefunkcionalni zahtevi: [NFR.md](./NFR.md) (`NFR-01`–`NFR-16`)
* Tehnički i softverski zahtevi: [TR-SW.md](./TR-SW.md) (`TR-SW-01`–`TR-SW-50`; `48` implementiranih + `2` planirana proširenja)
* Specifikacija i plan testiranja: [test_specification.md](./test_specification.md) (`TC-01`–`TC-55`)

---

## 2. Strateška matrica sledljivosti (`HLR-01`–`HLR-11`)

| HLR ID | Prioritet | Korisničke priče (`US`) | Slučajevi korišćenja (`UC`) | Funkcionalni zahtevi (`REQ`) | Nefunkcionalni zahtevi (`NFR`) | Tehnički zahtevi (`TR-SW`) | Test slučajevi (`TC`) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **HLR-01** | Obavezno | `US-01`, `US-14` | `UC-01`, `UC-08` | `REQ-01`, `REQ-02`, `REQ-45`, `REQ-46` | `NFR-05`, `NFR-08` | `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-06`, `TR-SW-07`, `TR-SW-12`, `TR-SW-17`, `TR-SW-22`, `TR-SW-23`, `TR-SW-30`, `TR-SW-33`, `TR-SW-36`, `TR-SW-44` | `TC-01`, `TC-02`, `TC-04`, `TC-26`, `TC-28`, `TC-34`, `TC-35` |
| **HLR-02** | Obavezno | `US-01`, `US-02`, `US-03`, `US-04`, `US-05`, `US-06`, `US-07`, `US-21`, `US-22` | `UC-01`, `UC-02`, `UC-03`, `UC-09` | `REQ-03`, `REQ-04`, `REQ-05`, `REQ-06`, `REQ-07`, `REQ-08`, `REQ-09`, `REQ-10`, `REQ-11`, `REQ-12`, `REQ-13`, `REQ-14`, `REQ-15`, `REQ-16`, `REQ-17`, `REQ-18`, `REQ-19`, `REQ-21`, `REQ-23`, `REQ-24`, `REQ-25`, `REQ-72`, `REQ-73`, `REQ-74`, `REQ-75` | `NFR-02`, `NFR-03`, `NFR-05`, `NFR-10`, `NFR-16` | `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-05`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-10`, `TR-SW-11`, `TR-SW-12`, `TR-SW-13`, `TR-SW-14`, `TR-SW-16`, `TR-SW-19`, `TR-SW-20`, `TR-SW-32`, `TR-SW-35`, `TR-SW-37`, `TR-SW-38`, `TR-SW-39`, `TR-SW-42`, `TR-SW-44`, `TR-SW-45`, `TR-SW-47`, `TR-SW-48`, `TR-SW-49` | `TC-01`, `TC-03`, `TC-04`, `TC-05`, `TC-06`, `TC-07`, `TC-08`, `TC-09`, `TC-10`, `TC-11`, `TC-12`, `TC-13`, `TC-14`, `TC-15`, `TC-16`, `TC-17`, `TC-18`, `TC-22`, `TC-45`, `TC-48`, `TC-49`, `TC-51`, `TC-52`, `TC-53` |
| **HLR-03** | Obavezno | `US-08`, `US-09`, `US-10`, `US-14`, `US-20` | `UC-04`, `UC-05`, `UC-08` | `REQ-26`, `REQ-27`, `REQ-28`, `REQ-29`, `REQ-30`, `REQ-31`, `REQ-32`, `REQ-33`, `REQ-34`, `REQ-35`, `REQ-46`, `REQ-68`, `REQ-76` | `NFR-06`, `NFR-09`, `NFR-13` | `TR-SW-05`, `TR-SW-06`, `TR-SW-10`, `TR-SW-11`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-18`, `TR-SW-19`, `TR-SW-20`, `TR-SW-21`, `TR-SW-22`, `TR-SW-25`, `TR-SW-27`, `TR-SW-28`, `TR-SW-29`, `TR-SW-30`, `TR-SW-33`, `TR-SW-34`, `TR-SW-35`, `TR-SW-42`, `TR-SW-46`, `TR-SW-50` | `TC-20`, `TC-21`, `TC-22`, `TC-23`, `TC-24`, `TC-25`, `TC-26`, `TC-27`, `TC-35`, `TC-36`, `TC-38`, `TC-42`, `TC-43`, `TC-45`, `TC-49`, `TC-50`, `TC-54`, `TC-55` |
| **HLR-04** | Obavezno | `US-11`, `US-12`, `US-13`, `US-15`, `US-16` | `UC-06`, `UC-07` | `REQ-37`, `REQ-38`, `REQ-39`, `REQ-40`, `REQ-41`, `REQ-42`, `REQ-43`, `REQ-44` | `NFR-04`, `NFR-07`, `NFR-08`, `NFR-12` | `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-06`, `TR-SW-09`, `TR-SW-11`, `TR-SW-16`, `TR-SW-17`, `TR-SW-22`, `TR-SW-23`, `TR-SW-24`, `TR-SW-25`, `TR-SW-26`, `TR-SW-30`, `TR-SW-33`, `TR-SW-42`, `TR-SW-43`, `TR-SW-50` | `TC-02`, `TC-21`, `TC-26`, `TC-28`, `TC-29`, `TC-30`, `TC-31`, `TC-32`, `TC-33`, `TC-34`, `TC-35`, `TC-54` |
| **HLR-05** | Proširenje | `US-11`, `US-17`, `US-18` | `UC-06`, `UC-07` | `REQ-38`, `REQ-47`, `REQ-48`, `REQ-49` | `NFR-06` | `TR-SW-05`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-18`, `TR-SW-22`, `TR-SW-23`, `TR-SW-25`, `TR-SW-27`, `TR-SW-28`, `TR-SW-29`, `TR-SW-32`, `TR-SW-42` | `TC-20`, `TC-26`, `TC-27`, `TC-29`, `TC-36`, `TC-37`, `TC-38`, `TC-48`, `TC-50` |
| **HLR-06** | Proširenje | `US-19`, `US-20`, `US-22` | `UC-05`, `UC-08` | `REQ-50`, `REQ-51`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-57`, `REQ-58`, `REQ-59`, `REQ-60`, `REQ-61`, `REQ-62`, `REQ-63`, `REQ-64`, `REQ-65`, `REQ-66`, `REQ-67`, `REQ-68`, `REQ-69`, `REQ-70`, `REQ-71` | `NFR-03`, `NFR-13` | `TR-SW-05`, `TR-SW-13`, `TR-SW-21`, `TR-SW-27`, `TR-SW-28`, `TR-SW-33`, `TR-SW-34`, `TR-SW-35`, `TR-SW-36`, `TR-SW-37`, `TR-SW-38`, `TR-SW-39`, `TR-SW-40`, `TR-SW-41`, `TR-SW-42`, `TR-SW-46`, `TR-SW-48`, `TR-SW-49` | `TC-10`, `TC-13`, `TC-15`, `TC-24`, `TC-36`, `TC-39`, `TC-40`, `TC-41`, `TC-42`, `TC-43`, `TC-44`, `TC-45`, `TC-46`, `TC-47`, `TC-53`, `TC-55` |
| **HLR-07** | Obavezno | `US-01`–`US-22` | `UC-01`–`UC-08` | `REQ-01`, `REQ-07`, `REQ-09`, `REQ-11`, `REQ-12`, `REQ-13`, `REQ-14`, `REQ-16`, `REQ-17`, `REQ-18`, `REQ-19`, `REQ-20`, `REQ-21`, `REQ-22`, `REQ-23`, `REQ-25`, `REQ-26`, `REQ-32`, `REQ-33`, `REQ-34`, `REQ-35`, `REQ-37`, `REQ-38`, `REQ-41`, `REQ-42`, `REQ-43`, `REQ-44`, `REQ-45`, `REQ-46`, `REQ-48`, `REQ-50`, `REQ-63`, `REQ-64`, `REQ-65`, `REQ-66`, `REQ-67`, `REQ-68`, `REQ-74` | `NFR-03` | `TR-SW-01`, `TR-SW-02`, `TR-SW-05`, `TR-SW-06`, `TR-SW-09`, `TR-SW-11`, `TR-SW-12`, `TR-SW-13`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-19`, `TR-SW-22`, `TR-SW-23`, `TR-SW-24`, `TR-SW-27`, `TR-SW-29`, `TR-SW-30`, `TR-SW-31`, `TR-SW-32`, `TR-SW-34`, `TR-SW-35`, `TR-SW-36`, `TR-SW-37`, `TR-SW-38`, `TR-SW-39`, `TR-SW-40`, `TR-SW-42`, `TR-SW-43`, `TR-SW-44`, `TR-SW-45`, `TR-SW-46`, `TR-SW-49` | `TC-01`, `TC-06`, `TC-08`, `TC-10`, `TC-11`, `TC-12`, `TC-13`, `TC-15`, `TC-16`, `TC-17`, `TC-18`, `TC-19`, `TC-20`, `TC-25`, `TC-26`, `TC-28`, `TC-29`, `TC-32`, `TC-33`, `TC-34`, `TC-35`, `TC-37`, `TC-39`, `TC-44`, `TC-45`, `TC-48`, `TC-50`, `TC-52`, `TC-55` |
| **HLR-08** | Obavezno | `US-01`, `US-02`, `US-05`, `US-07`, `US-08`, `US-10`, `US-17`, `US-19`, `US-20`, `US-21`, `US-22` | `UC-01`, `UC-02`, `UC-04`, `UC-05`, `UC-07`, `UC-08`, `UC-09` | `REQ-01`, `REQ-02`, `REQ-03`, `REQ-04`, `REQ-05`, `REQ-06`, `REQ-07`, `REQ-08`, `REQ-15`, `REQ-18`, `REQ-23`, `REQ-24`, `REQ-27`, `REQ-30`, `REQ-31`, `REQ-33`, `REQ-34`, `REQ-35`, `REQ-36`, `REQ-47`, `REQ-51`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-57`, `REQ-58`, `REQ-59`, `REQ-60`, `REQ-61`, `REQ-62`, `REQ-65`, `REQ-71`, `REQ-72`, `REQ-74` | `NFR-05`, `NFR-06`, `NFR-12`, `NFR-13`, `NFR-16` | `TR-SW-01`, `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-05`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-10`, `TR-SW-11`, `TR-SW-12`, `TR-SW-13`, `TR-SW-14`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-18`, `TR-SW-20`, `TR-SW-21`, `TR-SW-22`, `TR-SW-23`, `TR-SW-24`, `TR-SW-25`, `TR-SW-27`, `TR-SW-28`, `TR-SW-29`, `TR-SW-30`, `TR-SW-31`, `TR-SW-32`, `TR-SW-33`, `TR-SW-34`, `TR-SW-35`, `TR-SW-36`, `TR-SW-38`, `TR-SW-40`, `TR-SW-41`, `TR-SW-42`, `TR-SW-44`, `TR-SW-45`, `TR-SW-46`, `TR-SW-48`, `TR-SW-49` | `TC-01`, `TC-02`, `TC-03`, `TC-04`, `TC-05`, `TC-06`, `TC-07`, `TC-14`, `TC-17`, `TC-20`, `TC-21`, `TC-24`, `TC-26`, `TC-27`, `TC-28`, `TC-30`, `TC-36`, `TC-38`, `TC-40`, `TC-41`, `TC-42`, `TC-43`, `TC-44`, `TC-47`, `TC-48`, `TC-49`, `TC-50`, `TC-51`, `TC-52`, `TC-53`, `TC-55` |
| **HLR-09** | Obavezno | `US-02`, `US-04`, `US-16` | `UC-02`, `UC-06` | `REQ-10`, `REQ-13`, `REQ-25`, `REQ-43` | `NFR-01`, `NFR-02`, `NFR-04`, `NFR-14`, `NFR-15` | `TR-SW-01`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-13`, `TR-SW-14`, `TR-SW-15`, `TR-SW-18`, `TR-SW-24`, `TR-SW-28`, `TR-SW-29`, `TR-SW-31`, `TR-SW-32`, `TR-SW-36`, `TR-SW-37`, `TR-SW-40`, `TR-SW-41`, `TR-SW-42`, `TR-SW-43`, `TR-SW-45`, `TR-SW-46`, `TR-SW-47`, `TR-SW-49` | `TC-01`, `TC-02`, `TC-03`, `TC-04`, `TC-05`, `TC-06`, `TC-07`, `TC-08`, `TC-09`, `TC-10`, `TC-11`, `TC-12`, `TC-13`, `TC-14`, `TC-15`, `TC-16`, `TC-17`, `TC-18`, `TC-19`, `TC-20`, `TC-21`, `TC-22`, `TC-23`, `TC-24`, `TC-25`, `TC-26`, `TC-27`, `TC-28`, `TC-29`, `TC-30`, `TC-31`, `TC-32`, `TC-33`, `TC-34`, `TC-35`, `TC-36`, `TC-37`, `TC-38`, `TC-39`, `TC-40`, `TC-41`, `TC-42`, `TC-43`, `TC-44`, `TC-45`, `TC-46`, `TC-47`, `TC-48`, `TC-49`, `TC-50`, `TC-51`, `TC-52`, `TC-53`, `TC-54`, `TC-55` |
| **HLR-10** | Obavezno | `US-08`, `US-09`, `US-10`, `US-11`, `US-12`, `US-13`, `US-14`, `US-15`, `US-17`, `US-18`, `US-20` | `UC-04`, `UC-05`, `UC-06`, `UC-07`, `UC-08` | `REQ-26`, `REQ-27`, `REQ-28`, `REQ-32`, `REQ-36`, `REQ-37`, `REQ-39`, `REQ-40`, `REQ-44`, `REQ-45`, `REQ-46`, `REQ-47`, `REQ-49`, `REQ-69`, `REQ-70` | `NFR-06`, `NFR-07`, `NFR-08`, `NFR-12` | `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-05`, `TR-SW-06`, `TR-SW-09`, `TR-SW-10`, `TR-SW-11`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-18`, `TR-SW-19`, `TR-SW-20`, `TR-SW-22`, `TR-SW-23`, `TR-SW-24`, `TR-SW-25`, `TR-SW-26`, `TR-SW-27`, `TR-SW-28`, `TR-SW-29`, `TR-SW-30`, `TR-SW-32`, `TR-SW-33`, `TR-SW-35`, `TR-SW-42`, `TR-SW-43`, `TR-SW-50` | `TC-02`, `TC-20`, `TC-21`, `TC-22`, `TC-25`, `TC-26`, `TC-27`, `TC-28`, `TC-30`, `TC-31`, `TC-34`, `TC-35`, `TC-36`, `TC-38`, `TC-46`, `TC-48`, `TC-49`, `TC-50`, `TC-54` |
| **HLR-11** | Obavezno | `US-01`, `US-02`, `US-08`, `US-12`, `US-13`, `US-16`, `US-18`, `US-22` | `UC-01`, `UC-02`, `UC-04`, `UC-06`, `UC-07` | `REQ-03`, `REQ-24`, `REQ-29`, `REQ-39`, `REQ-43`, `REQ-49`, `REQ-73`, `REQ-75`, `REQ-76` | `NFR-05`, `NFR-10`, `NFR-11`, `NFR-15` | `TR-SW-01`, `TR-SW-02`, `TR-SW-03`, `TR-SW-04`, `TR-SW-05`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-10`, `TR-SW-11`, `TR-SW-12`, `TR-SW-18`, `TR-SW-19`, `TR-SW-20`, `TR-SW-23`, `TR-SW-24`, `TR-SW-25`, `TR-SW-29`, `TR-SW-32`, `TR-SW-43`, `TR-SW-44`, `TR-SW-45`, `TR-SW-47`, `TR-SW-48`, `TR-SW-49`, `TR-SW-50` | `TC-01`, `TC-02`, `TC-03`, `TC-04`, `TC-05`, `TC-06`, `TC-07`, `TC-08`, `TC-09`, `TC-10`, `TC-11`, `TC-12`, `TC-13`, `TC-14`, `TC-15`, `TC-16`, `TC-17`, `TC-18`, `TC-19`, `TC-20`, `TC-21`, `TC-22`, `TC-23`, `TC-24`, `TC-25`, `TC-26`, `TC-27`, `TC-28`, `TC-29`, `TC-30`, `TC-31`, `TC-32`, `TC-33`, `TC-34`, `TC-35`, `TC-36`, `TC-37`, `TC-38`, `TC-39`, `TC-40`, `TC-41`, `TC-42`, `TC-43`, `TC-44`, `TC-45`, `TC-46`, `TC-47`, `TC-48`, `TC-49`, `TC-50`, `TC-51`, `TC-52`, `TC-53`, `TC-54`, `TC-55` |

---

## 3. Detaljna matrica funkcionalnih zahteva (`REQ-01`–`REQ-76`)

Napomena: `NFR-15` (nezavisna verifikacija medija i formalna evidencija provere), `TR-SW-01` (konfiguracija procesa i serveri) i `TR-SW-31` (lokalni REST/SSE most `:8090`) primenjuju se poprečno na ceo opseg zahteva; u tabeli su za svaki zahtev navedeni neposredno povezani `NFR`, specifični `TR-SW` i `TC` elementi.

| REQ ID | Naziv zahteva | Prioritet | `US` | `UC` | `HLR` | `NFR` | `TR-SW` | Test slučaj (`TC`) | Nivo provere |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **REQ-01** | Prva prijava korisnika | Obavezno | `US-01` | `UC-01` | `HLR-01`, `HLR-07`, `HLR-08` | `NFR-05` | `TR-SW-02`, `TR-SW-36` | `TC-01` | Integracioni + Prihvatanje |
| **REQ-02** | Automatsko prepoznavanje sačuvane sesije | Obavezno | `US-01` | `UC-01` | `HLR-01`, `HLR-08` | `NFR-12` | `TR-SW-03`, `TR-SW-04` | `TC-02` | Sistemski |
| **REQ-03** | Pokretanje Live TV kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08`, `HLR-11` | `NFR-05`, `NFR-10`, `NFR-11`, `NFR-14` | `TR-SW-04`, `TR-SW-05`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-10`, `TR-SW-11` | `TC-03`, `TC-04`, `TC-49` | Integracioni + Prihvatanje + Sistemski |
| **REQ-04** | Reprodukcija dostupnih neenkriptovanih kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-14` | `TR-SW-04`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09` | `TC-05` | Integracioni |
| **REQ-05** | Obaveštenje o prekidu mrežnog Live TV prijema | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-16` | `TR-SW-12` | `TC-06`, `TC-49` | Sistemski + Prihvatanje |
| **REQ-06** | Oporavak Live TV-a posle mrežnog prekida | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | `NFR-10` | `TR-SW-12` | `TC-04`, `TC-06`, `TC-49` | Sistemski + Prihvatanje |
| **REQ-07** | Promena kanala tokom prekida signala | Obavezno | `US-01` | `UC-01`, `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | — | `TR-SW-11`, `TR-SW-12` | `TC-06` | Sistemski |
| **REQ-08** | Pamćenje poslednjeg gledanog kanala | Obavezno | `US-01` | `UC-01` | `HLR-02`, `HLR-08` | — | `TR-SW-05` | `TC-07` | Jedinični + Sistemski |
| **REQ-09** | Promena kanala strelicama | Obavezno | `US-02` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-09`, `TR-SW-37` | `TC-08` | Integracioni |
| **REQ-10** | Učitavanje poslednjeg izabranog kanala pri brzom listanju | Obavezno | `US-02` | `UC-02` | `HLR-02`, `HLR-09` | `NFR-01`, `NFR-02` | `TR-SW-07`, `TR-SW-32`, `TR-SW-37` | `TC-09`, `TC-48` | Integracioni + Sistemski |
| **REQ-11** | Direktan unos broja kanala | Obavezno | `US-03` | `UC-02` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-37` | `TC-10` | Integracioni |
| **REQ-12** | Prikaz centrirane liste kanala | Obavezno | `US-04` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-37` | `TC-11` | Prihvatanje |
| **REQ-13** | Izbor kanala iz liste | Obavezno | `US-04` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-09` | `NFR-01`, `NFR-02` | `TR-SW-32`, `TR-SW-37` | `TC-12`, `TC-48` | Integracioni + Sistemski |
| **REQ-14** | Prikaz i zatvaranje Info Bannera | Obavezno | `US-05`, `US-22` | `UC-02` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-38`, `TR-SW-49` | `TC-13`, `TC-14`, `TC-52` | Integracioni |
| **REQ-15** | Obrada nedostupnih programskih informacija info banera | Obavezno | `US-05` | `UC-02` | `HLR-02`, `HLR-08` | — | `TR-SW-13`, `TR-SW-38` | `TC-14` | Integracioni |
| **REQ-16** | Podešavanje jačine zvuka | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-05`, `TR-SW-39` | `TC-15` | Integracioni |
| **REQ-17** | Utišavanje i automatski izlaz iz Mute režima | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | — | `TR-SW-05`, `TR-SW-39` | `TC-16` | Integracioni |
| **REQ-18** | Prikaz elektronskog programskog vodiča (EPG) | Obavezno | `US-07` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | — | `TR-SW-13`, `TR-SW-38` | `TC-17` | Integracioni + Sistemski |
| **REQ-19** | Izbor kanala iz EPG-a | Obavezno | `US-07` | `UC-02` | `HLR-02`, `HLR-07` | — | `TR-SW-13`, `TR-SW-38` | `TC-18` | Prihvatanje |
| **REQ-20** | Navigacija unazad tasterom ESC | Obavezno | `US-01`, `US-02`, `US-03`, `US-04`, `US-05`, `US-06`, `US-07`, `US-08`, `US-09`, `US-10`, `US-11`, `US-12`, `US-13`, `US-14`, `US-15`, `US-16`, `US-17`, `US-18`, `US-19`, `US-20` | `UC-01`, `UC-02`, `UC-03`, `UC-04`, `UC-05`, `UC-06`, `UC-07`, `UC-08` | `HLR-07` | — | `TR-SW-36` | `TC-19` | Prihvatanje |
| **REQ-21** | Prikaz OSD nivoa jačine zvuka | Obavezno | `US-06` | `UC-03` | `HLR-02`, `HLR-07` | `NFR-03` | `TR-SW-39` | `TC-15` | Integracioni |
| **REQ-22** | Unos teksta bez globalnih prečica | Obavezno | `US-01`–`US-20` | `UC-01`–`UC-08` | `HLR-07` | — | `TR-SW-36` | `TC-19` | Prihvatanje |
| **REQ-23** | Pregled dostupnog streaming sadržaja | Proširenje | `US-02` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | — | `TR-SW-44` *(planirano)* | — *(planirano proširenje)* | — *(planirano)* |
| **REQ-24** | Pokretanje streaming reprodukcije | Proširenje | `US-02` | `UC-02` | `HLR-02`, `HLR-08`, `HLR-11` | — | `TR-SW-45` *(planirano)* | — *(planirano proširenje)* | — *(planirano)* |
| **REQ-25** | Kontrola streaming reprodukcije | Proširenje | `US-02` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-09` | — | `TR-SW-45` *(planirano)* | — *(planirano proširenje)* | — *(planirano)* |
| **REQ-26** | Pokretanje ručnog snimanja | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-10` | `NFR-06`, `NFR-14` | `TR-SW-15`, `TR-SW-16`, `TR-SW-42` | `TC-20`, `TC-50` | Sistemski |
| **REQ-27** | Kreiranje snimka sa podrazumevanim podacima | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08`, `HLR-10` | `NFR-07`, `NFR-09` | `TR-SW-17`, `TR-SW-18`, `TR-SW-20` | `TC-21` | Jedinični + Sistemski |
| **REQ-28** | Očuvanje reproduktivnosti snimka pri promeni ključa | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-10` | `NFR-10` | `TR-SW-10`, `TR-SW-11`, `TR-SW-16`, `TR-SW-17`, `TR-SW-19`, `TR-SW-20` | `TC-22`, `TC-49` | Jedinični + Integracioni + Sistemski + Prihvatanje |
| **REQ-29** | Nastavak snimanja pri promeni kanala | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-11` | `NFR-11` | `TR-SW-19` | `TC-23` | Sistemski |
| **REQ-30** | Odbijanje snimanja zbog nedovoljno prostora | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08` | `NFR-13` | `TR-SW-21` | `TC-24` | Jedinični + Sistemski |
| **REQ-31** | Upozorenje i zaustavljanje snimanja zbog manjka prostora | Obavezno | `US-08` | `UC-04` | `HLR-03`, `HLR-08` | `NFR-03`, `NFR-13` | `TR-SW-21` | `TC-24` | Jedinični + Sistemski |
| **REQ-32** | Pauziranje i nastavljanje snimanja | Obavezno | `US-09` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-10` | — | `TR-SW-15`, `TR-SW-19`, `TR-SW-42` | `TC-25` | Sistemski |
| **REQ-33** | Zaustavljanje ručnog snimanja | Obavezno | `US-10` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-08` | — | `TR-SW-22`, `TR-SW-42` | `TC-26` | Integracioni + Prihvatanje |
| **REQ-34** | Izmena naziva i lokacije snimka | Obavezno | `US-10` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-08` | `NFR-06` | `TR-SW-22`, `TR-SW-27`, `TR-SW-42` | `TC-26` | Integracioni + Prihvatanje |
| **REQ-35** | Odustajanje od čuvanja snimka | Obavezno | `US-10` | `UC-04` | `HLR-03`, `HLR-07`, `HLR-08` | `NFR-08` | `TR-SW-22`, `TR-SW-30`, `TR-SW-42` | `TC-26` | Integracioni + Prihvatanje |
| **REQ-36** | Ograničenje odredišta na interno skladište | Obavezno | `US-10`, `US-17` | `UC-04`, `UC-07` | `HLR-08`, `HLR-10` | `NFR-06` | `TR-SW-27` | `TC-27` | Jedinični |
| **REQ-37** | Prikaz liste snimaka korisnika | Obavezno | `US-11`, `US-13` | `UC-06` | `HLR-04`, `HLR-07`, `HLR-10` | `NFR-08`, `NFR-12` | `TR-SW-17`, `TR-SW-23`, `TR-SW-42` | `TC-28` | Integracioni + Sistemski |
| **REQ-38** | Izbor radnje nad snimkom | Obavezno | `US-11` | `UC-06`, `UC-07` | `HLR-04`, `HLR-05`, `HLR-07` | — | `TR-SW-23`, `TR-SW-42` | `TC-29` | Integracioni |
| **REQ-39** | Reprodukcija snimka | Obavezno | `US-12`, `US-13` | `UC-06` | `HLR-04`, `HLR-10`, `HLR-11` | `NFR-07`, `NFR-12` | `TR-SW-24`, `TR-SW-25`, `TR-SW-43` | `TC-30` | Sistemski + Prihvatanje |
| **REQ-40** | Blokada reprodukcije neispravnog snimka | Obavezno | `US-13` | `UC-06` | `HLR-04`, `HLR-10` | `NFR-07` | `TR-SW-26`, `TR-SW-43` | `TC-31` | Jedinični + Prihvatanje |
| **REQ-41** | Pauziranje i nastavljanje reprodukcije | Obavezno | `US-12` | `UC-06` | `HLR-04`, `HLR-07` | — | `TR-SW-43` | `TC-32` | Integracioni |
| **REQ-42** | Zaustavljanje reprodukcije snimka | Obavezno | `US-12` | `UC-06` | `HLR-04`, `HLR-07` | — | `TR-SW-24`, `TR-SW-43` | `TC-32` | Integracioni |
| **REQ-43** | Premotavanje snimka i pregled kadrova | Obavezno | `US-16` | `UC-06` | `HLR-04`, `HLR-07`, `HLR-09`, `HLR-11` | `NFR-04`, `NFR-11` | `TR-SW-24`, `TR-SW-43` | `TC-33` | Sistemski |
| **REQ-44** | Brisanje sopstvenog snimka | Obavezno | `US-15` | `UC-07` | `HLR-04`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-23`, `TR-SW-30`, `TR-SW-42` | `TC-34` | Integracioni + Sistemski |
| **REQ-45** | Odjava korisnika | Obavezno | `US-14` | `UC-08` | `HLR-01`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-06` | `TC-35` | Sistemski |
| **REQ-46** | Potvrda odjave tokom snimanja | Obavezno | `US-14` | `UC-08` | `HLR-01`, `HLR-03`, `HLR-07`, `HLR-10` | `NFR-08` | `TR-SW-06` | `TC-35` | Sistemski |
| **REQ-47** | Kopiranje sopstvenog snimka | Proširenje | `US-17` | `UC-07` | `HLR-05`, `HLR-08`, `HLR-10` | `NFR-01`, `NFR-06`, `NFR-13` | `TR-SW-23`, `TR-SW-27`, `TR-SW-28`, `TR-SW-32`, `TR-SW-42` | `TC-36`, `TC-48` | Integracioni + Sistemski |
| **REQ-48** | Provera parametara skraćivanja | Proširenje | `US-18` | `UC-07` | `HLR-05`, `HLR-07` | — | `TR-SW-29`, `TR-SW-42` | `TC-37` | Jedinični + Integracioni |
| **REQ-49** | Skraćivanje snimka | Proširenje | `US-18` | `UC-07` | `HLR-05`, `HLR-10`, `HLR-11` | `NFR-01`, `NFR-06`, `NFR-11` | `TR-SW-23`, `TR-SW-29`, `TR-SW-32` | `TC-38`, `TC-48` | Jedinični + Sistemski + Integracioni |
| **REQ-50** | Izbor opcije iz menija podešavanja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-07` | — | `TR-SW-36`, `TR-SW-40` | `TC-39` | Prihvatanje |
| **REQ-51** | Pristup podešavanjima slike | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-40` | `TC-40` | Integracioni |
| **REQ-52** | Podešavanje osvetljenja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-05`, `TR-SW-40` | `TC-40` | Integracioni |
| **REQ-53** | Podešavanje kontrasta | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-05`, `TR-SW-40` | `TC-40` | Integracioni |
| **REQ-54** | Podešavanje veličine teksta | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-05`, `TR-SW-40` | `TC-40` | Integracioni |
| **REQ-55** | Izbor gornje granice kvaliteta slike | Proširenje | `US-19`, `US-22` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-05`, `TR-SW-40`, `TR-SW-48`, `TR-SW-49` | `TC-40`, `TC-53` | Integracioni + Prihvatanje |
| **REQ-56** | Izbor audio profila | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-05`, `TR-SW-41` | `TC-41` | Integracioni |
| **REQ-57** | Prikaz izlaza zvuka | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-41` | `TC-41` | Integracioni |
| **REQ-58** | Stavke kategorije Recordings | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-42` | `TC-42` | Integracioni |
| **REQ-59** | Prikaz slobodnog prostora | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | `NFR-13` | `TR-SW-33`, `TR-SW-42` | `TC-42` | Integracioni |
| **REQ-60** | Prikaz zauzetog prostora | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | — | `TR-SW-33`, `TR-SW-42` | `TC-42` | Integracioni |
| **REQ-61** | Promena podrazumevane lokacije snimanja | Proširenje | `US-19` | `UC-08` | `HLR-06`, `HLR-08` | `NFR-06` | `TR-SW-05`, `TR-SW-27`, `TR-SW-42` | `TC-42` | Integracioni |
| **REQ-62** | Kreiranje zakazanog termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-08` | `NFR-13` | `TR-SW-27`, `TR-SW-34`, `TR-SW-42` | `TC-43`, `TC-55` | Jedinični + Integracioni |
| **REQ-63** | Prikaz zakazanih termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | — | `TR-SW-34`, `TR-SW-42` | `TC-44`, `TC-55` | Integracioni |
| **REQ-64** | Otkazivanje zakazanog termina | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | — | `TR-SW-34`, `TR-SW-42` | `TC-44` | Integracioni |
| **REQ-65** | Produženje zakazanog snimanja | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07`, `HLR-08` | `NFR-03` | `TR-SW-35`, `TR-SW-42`, `TR-SW-46` | `TC-55` | Sistemski + Prihvatanje |
| **REQ-66** | Podsetnik pred zakazano snimanje | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | `NFR-03` | `TR-SW-35`, `TR-SW-42` | `TC-45` | Integracioni |
| **REQ-67** | Otkazivanje termina iz podsetnika | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-07` | `NFR-03` | `TR-SW-35`, `TR-SW-42` | `TC-45` | Integracioni |
| **REQ-68** | Razrešenje sukoba sa ručnim snimanjem | Proširenje | `US-20` | `UC-05` | `HLR-03`, `HLR-06`, `HLR-07` | — | `TR-SW-35`, `TR-SW-42` | `TC-45`, `TC-55` | Integracioni |
| **REQ-69** | Početak zakazanog snimanja | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-10` | — | `TR-SW-35` | `TC-46` | Sistemski |
| **REQ-70** | Zaustavljanje zakazanog snimanja | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-10` | — | `TR-SW-35` | `TC-46` | Sistemski |
| **REQ-71** | Obaveštenje o propuštenom terminu | Proširenje | `US-20` | `UC-05` | `HLR-06`, `HLR-08` | — | `TR-SW-35` | `TC-47` | Sistemski |
| **REQ-72** | Osvežavanje liste kanala bez ponovnog pokretanja prijemnika | Proširenje | `US-21` | `UC-09` | `HLR-02`, `HLR-08` | — | `TR-SW-04`, `TR-SW-07`, `TR-SW-14`, `TR-SW-16`, `TR-SW-47` | `TC-51` | Integracioni + Sistemski |
| **REQ-73** | Automatsko smanjenje kvaliteta na slabijoj mreži | Proširenje | `US-22` | `UC-02` | `HLR-02`, `HLR-11` | `NFR-10`, `NFR-16` | `TR-SW-07`, `TR-SW-08`, `TR-SW-47`, `TR-SW-48`, `TR-SW-49` | `TC-52`, `TC-53` | Jedinični + Sistemski |
| **REQ-74** | Diskretno obaveštenje pri padu kvaliteta | Proširenje | `US-22` | `UC-02` | `HLR-02`, `HLR-07`, `HLR-08` | `NFR-03` | `TR-SW-49` | `TC-52` | Integracioni + Prihvatanje |
| **REQ-75** | Postepeni oporavak kvaliteta pri stabilizaciji mreže | Proširenje | `US-22` | `UC-02` | `HLR-02`, `HLR-11` | `NFR-10` | `TR-SW-48`, `TR-SW-49` | `TC-52`, `TC-53` | Jedinični + Sistemski |
| **REQ-76** | Kontinuitet snimanja pri promeni kvaliteta slike | Proširenje | `US-08`, `US-22` | `UC-02`, `UC-04` | `HLR-03`, `HLR-11` | `NFR-06`, `NFR-10`, `NFR-11` | `TR-SW-19`, `TR-SW-24`, `TR-SW-50` | `TC-54` | Sistemski |

---

## 4. Matrica nefunkcionalnih zahteva (`NFR-01`–`NFR-16`)

| NFR ID | Kategorija | `HLR` | `REQ` | `TR-SW` | Test slučajevi (`TC`) / Verifikacija |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **NFR-01** | Performanse i odzivnost ($\le 100\text{ ms}$) | `HLR-09` | `REQ-10`, `REQ-13`, `REQ-47`, `REQ-49` | `TR-SW-01`, `TR-SW-07`, `TR-SW-08`, `TR-SW-13`, `TR-SW-14`, `TR-SW-15`, `TR-SW-28`, `TR-SW-29`, `TR-SW-31`, `TR-SW-32`, `TR-SW-36`, `TR-SW-37`, `TR-SW-40`, `TR-SW-41`, `TR-SW-42`, `TR-SW-45`, `TR-SW-46`, `TR-SW-49` | `TC-09`, `TC-12`, `TC-36`, `TC-38`, `TC-48` |
| **NFR-02** | Rapid Zapping ($500\text{ ms}$ debounce + otkazivanje) | `HLR-02`, `HLR-09` | `REQ-10`, `REQ-13` | `TR-SW-32`, `TR-SW-37` | `TC-09`, `TC-12`, `TC-48` |
| **NFR-03** | OSD tajmeri ($2\text{ s}$, $3\text{ s}$, $5\text{ s}$, $6\text{ s}$, $60\text{ s}$) | `HLR-02`, `HLR-06`, `HLR-07` | `REQ-11`, `REQ-14`, `REQ-16`, `REQ-21`, `REQ-31`, `REQ-65`, `REQ-66`, `REQ-67`, `REQ-74` | `TR-SW-13`, `TR-SW-21`, `TR-SW-35`, `TR-SW-37`, `TR-SW-38`, `TR-SW-39`, `TR-SW-42`, `TR-SW-46`, `TR-SW-49` | `TC-10`, `TC-13`, `TC-15`, `TC-24`, `TC-45`, `TC-52`, `TC-55` |
| **NFR-04** | Odzivnost premotavanja ($\pm 5\text{ s}$, $250\text{ ms}$) | `HLR-04`, `HLR-09` | `REQ-43` | `TR-SW-43` | `TC-33` |
| **NFR-05** | Timeout mrežnih zahteva ($5\text{ s}$) | `HLR-01`, `HLR-02`, `HLR-08`, `HLR-11` | `REQ-01`, `REQ-03` | `TR-SW-02`, `TR-SW-03`, `TR-SW-07`, `TR-SW-12`, `TR-SW-44` | `TC-01`, `TC-04` |
| **NFR-16** | Detekcija prekida Live TV signala ($5\text{ s}$) | `HLR-02`, `HLR-08` | `REQ-05`, `REQ-73` | `TR-SW-12`, `TR-SW-48` | `TC-06`, `TC-52` |
| **NFR-06** | Enkriptovano skladištenje i zabrana USB/eksternih putanja | `HLR-03`, `HLR-05`, `HLR-08`, `HLR-10` | `REQ-26`, `REQ-34`, `REQ-36`, `REQ-47`, `REQ-49`, `REQ-61`, `REQ-76` | `TR-SW-05`, `TR-SW-15`, `TR-SW-16`, `TR-SW-17`, `TR-SW-18`, `TR-SW-22`, `TR-SW-25`, `TR-SW-27`, `TR-SW-28`, `TR-SW-29`, `TR-SW-50` | `TC-20`, `TC-26`, `TC-27`, `TC-36`, `TC-38`, `TC-50`, `TC-54` |
| **NFR-07** | Izolacija podataka o zaštiti snimaka | `HLR-04`, `HLR-10` | `REQ-27`, `REQ-39`, `REQ-40` | `TR-SW-09`, `TR-SW-11`, `TR-SW-16`, `TR-SW-17`, `TR-SW-25`, `TR-SW-26` | `TC-21`, `TC-30`, `TC-31` + pregled arhitekture/koda |
| **NFR-08** | Izolacija korisnika i trajnost zaštite pri odjavi | `HLR-01`, `HLR-04`, `HLR-10` | `REQ-35`, `REQ-37`, `REQ-44`, `REQ-45`, `REQ-46` | `TR-SW-02`, `TR-SW-06`, `TR-SW-17`, `TR-SW-22`, `TR-SW-23`, `TR-SW-30`, `TR-SW-33` | `TC-26`, `TC-28`, `TC-34`, `TC-35` |
| **NFR-09** | Otpornost snimanja na nagli prekid napajanja (`SIGKILL`) | `HLR-03` | `REQ-27` | `TR-SW-18`, `TR-SW-20` | `TC-21` |
| **NFR-10** | Kontinuitet pri rotaciji ključa, adaptaciji kvaliteta i oporavku mreže | `HLR-02`, `HLR-11` | `REQ-03`, `REQ-06`, `REQ-28`, `REQ-73`, `REQ-75`, `REQ-76` | `TR-SW-09`, `TR-SW-10`, `TR-SW-11`, `TR-SW-12`, `TR-SW-19`, `TR-SW-20`, `TR-SW-48`, `TR-SW-49` | `TC-04`, `TC-06`, `TC-22`, `TC-49`, `TC-52`, `TC-54` |
| **NFR-11** | A/V sinhronizacija (*Lipsync* $\le 150\text{ ms}$) | `HLR-11` | `REQ-03`, `REQ-29`, `REQ-43`, `REQ-49`, `REQ-76` | `TR-SW-07`, `TR-SW-10`, `TR-SW-19`, `TR-SW-24`, `TR-SW-29`, `TR-SW-43`, `TR-SW-45`, `TR-SW-47`, `TR-SW-50` | `TC-03`, `TC-23`, `TC-33`, `TC-38`, `TC-54` + `ffprobe` |
| **NFR-12** | Offline dostupnost snimljenih sadržaja ($100\%$) | `HLR-04`, `HLR-08`, `HLR-10` | `REQ-02`, `REQ-37`, `REQ-39` | `TR-SW-03`, `TR-SW-04`, `TR-SW-24`, `TR-SW-25` | `TC-02`, `TC-28`, `TC-30` |
| **NFR-13** | Minimalna rezerva i upozorenje prostora ($500\text{ MB}$ / $60\text{ min}$) | `HLR-03`, `HLR-06`, `HLR-08` | `REQ-30`, `REQ-31`, `REQ-47`, `REQ-59`, `REQ-62` | `TR-SW-01`, `TR-SW-21`, `TR-SW-28`, `TR-SW-33`, `TR-SW-34` | `TC-24`, `TC-36`, `TC-42`, `TC-43` |
| **NFR-14** | Nezavisnost od komercijalnog DRM-a i RF hardvera | `HLR-09` | `REQ-03`, `REQ-04`, `REQ-26` | `TR-SW-01`, `TR-SW-07`, `TR-SW-08`, `TR-SW-09`, `TR-SW-31`, `TR-SW-36`, `TR-SW-47` | `TC-03`, `TC-05`, `TC-20` + pregled arhitekture/koda |
| **NFR-15** | Nezavisna verifikacija medija i formalna evidencija | `HLR-09`, `HLR-11` | `REQ-01`–`REQ-76` | `TR-SW-01`, `TR-SW-18`, `TR-SW-24`, `TR-SW-29`, `TR-SW-50` | `TC-01`–`TC-55` + `ffprobe` izveštaji |

---

## 5. Matrica tehničkih softverskih zahteva (`TR-SW-01`–`TR-SW-50`)

| TR-SW ID | Naziv tehničkog zahteva | Sloj / Modul | `REQ` | `NFR` | Test slučajevi (`TC`) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **TR-SW-01** | Konfiguracija procesa, HTTP serveri i strukturisano logovanje | MW (`main.cpp`, `util/config`, `util/log`, `api/*`) | `REQ-01`–`REQ-76` *(poprečno)* | `NFR-01`, `NFR-13`, `NFR-14`, `NFR-15` | `TC-01`–`TC-55` (eksplicitno: `TC-01`, `TC-48`) |
| **TR-SW-02** | REST prijava i perzistencija HMAC sesije | MW (`Receiver::login`, `OttClient`, `Setup`, `util/files`) | `REQ-01` | `NFR-05`, `NFR-08` | `TC-01` |
| **TR-SW-03** | Validacija sačuvane sesije pri pokretanju i offline prepoznavanje | MW (`Setup`, `Receiver::restoreSession`) + `OttClient` | `REQ-02` | `NFR-05`, `NFR-12` | `TC-02` |
| **TR-SW-04** | Učitavanje liste kanala i 30-minutni keš na disku | MW (`Receiver::loadChannels`, `Setup`, `ServiceControl`) | `REQ-02`, `REQ-03`, `REQ-04`, `REQ-72` | `NFR-12` | `TC-02`, `TC-51` |
| **TR-SW-05** | Perzistencija uređajnih podešavanja i poslednjeg kanala | MW (`Setup`) + PAL (`StoragePal`) | `REQ-03`, `REQ-08`, `REQ-16`, `REQ-17`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55`, `REQ-56`, `REQ-61` | `NFR-06` | `TC-07`, `TC-15`, `TC-16`, `TC-40`, `TC-41`, `TC-42`, `TC-53` |
| **TR-SW-06** | Selektivna odjava (`Log Out`) i finalizacija aktivnog snimanja | MW (`Receiver::logout`, `Setup`, `PvrControl`) | `REQ-45`, `REQ-46` | `NFR-08` | `TC-35` |
| **TR-SW-07** | Asinhroni zapping, priprema MPD/init i klizni start toka | MW (`LiveReceiver`, `AbrController`, `OttClient`) | `REQ-03`, `REQ-04`, `REQ-10`, `REQ-72`, `REQ-73` | `NFR-01`, `NFR-05`, `NFR-11`, `NFR-14` | `TC-03`, `TC-04`, `TC-05`, `TC-09`, `TC-51`, `TC-52` |
| **TR-SW-08** | RAM keš Live segmenata po kvalitetu i lokalno DASH posluživanje (`:8091`) | MW (`LiveReceiver`) + API (`LocalMediaStream`) | `REQ-03`, `REQ-04`, `REQ-73` | `NFR-01`, `NFR-14` | `TC-03`, `TC-05`, `TC-52` |
| **TR-SW-09** | Live XOR-128 dekripcija bez deljenog keša ključeva | MW (`LiveReceiver`) + PAL (`SystemCryptoPal`) | `REQ-03`, `REQ-04`, `REQ-09` | `NFR-07`, `NFR-10`, `NFR-14` | `TC-03`, `TC-05`, `TC-08` |
| **TR-SW-10** | Tiha periodična rotacija ključa sa `nextKey` | MW (`LiveReceiver::keyFor`, `OttClient`) | `REQ-03`, `REQ-28` | `NFR-10`, `NFR-11` | `TC-04`, `TC-22` |
| **TR-SW-11** | Detekcija pogrešnog ključa (`moof`/`mdat`) i oporavak na `2 s` | MW (`LiveReceiver`, `EventBus`) + PAL (`SystemCryptoPal`) | `REQ-03`, `REQ-07`, `REQ-28` | `NFR-07`, `NFR-10` | `TC-49` |
| **TR-SW-12** | Detekcija mrežnog prekida (`5 s`) i automatski oporavak (`0,5 s`) | MW (`LiveReceiver`, `EventBus`, `ServiceControl`) | `REQ-05`, `REQ-06`, `REQ-07` | `NFR-05`, `NFR-10`, `NFR-16` | `TC-04`, `TC-06`, `TC-49` |
| **TR-SW-13** | Asinhroni EPG keš, osvežavanje i proračun `now`/`next` | MW (`EpgControl`, `OttClient`) + API (`WebControlApi`) | `REQ-15`, `REQ-18`, `REQ-19` | `NFR-01`, `NFR-03` | `TC-02`, `TC-14`, `TC-17`, `TC-18` |
| **TR-SW-14** | Osvežavanje liste kanala tokom rada bez prekida gledanja/snimanja | MW (`Receiver::refreshChannels`, `ServiceControl`, `EpgControl`) + UI | `REQ-72` | `NFR-01` | `TC-51` |
| **TR-SW-15** | Grananje toka u `pvrQueue` i asinhroni `writer_` upis | MW (`LiveReceiver` → `PvrControl::pvrQueue`, `writer_`) | `REQ-26`, `REQ-32` | `NFR-01`, `NFR-06` | `TC-20`, `TC-25` |
| **TR-SW-16** | Lokalna XOR-128 zaštita nekriptovanih kanala pri snimanju | MW (`PvrControl`) + PAL (`SystemCryptoPal::xorInPlace`) | `REQ-26`, `REQ-28`, `REQ-72` | `NFR-06`, `NFR-07` | `TC-50`, `TC-51` |
| **TR-SW-17** | Struktura Multi-Period snimka i izolovana `.keys.json` tabela | MW (`PvrControl`) + PAL (`SystemCryptoPal` `.keys.json`) | `REQ-27`, `REQ-28`, `REQ-37` | `NFR-06`, `NFR-07`, `NFR-08` | `TC-21`, `TC-22`, `TC-28`, `TC-50` |
| **TR-SW-18** | Atomični i trajni upisi na disk (`writeDurable` i `atomicWrite`) | PAL / Util (`util/files`: `writeDurable`, `atomicWrite`) | `REQ-27` | `NFR-06`, `NFR-09`, `NFR-15` | `TC-21` |
| **TR-SW-19** | Kontinuitet snimka kroz periode pri promeni ključa, kanala, kvaliteta i pauzi | MW (`PvrControl::openPeriod`) + PAL (`SystemCryptoPal`) + `util/mp4` | `REQ-28`, `REQ-29`, `REQ-32`, `REQ-76` | `NFR-10`, `NFR-11` | `TC-22`, `TC-23`, `TC-25`, `TC-49`, `TC-50`, `TC-54` |
| **TR-SW-20** | Snimanje `SIGNAL LOST` sekvence tokom prekida signala | MW (`PvrControl::slateLoop`) + `util/mp4` + PAL (`SystemCryptoPal`) | `REQ-27`, `REQ-28` | `NFR-09`, `NFR-10` | `TC-49` |
| **TR-SW-21** | Nadzor kvote (`500 MB`) i rano upozorenje (`60 min`) pri startu i snimanju | PAL (`StoragePal::freeMegabytes`) + MW (`PvrControl`, `EventBus`) | `REQ-30`, `REQ-31` | `NFR-03`, `NFR-13` | `TC-24` |
| **TR-SW-22** | Zaustavljanje snimanja, preimenovanje/premeštanje i odbacivanje | MW (`PvrControl::stop`/`save`/`remove`) + UI (`SaveDialog`) | `REQ-33`, `REQ-34`, `REQ-35` | `NFR-06`, `NFR-08` | `TC-26` |
| **TR-SW-23** | Korisnička izolacija snimaka i zaštita aktivnog snimanja | MW (`PvrControl`: `list`, `openPlayback`, `copy`, `cut`, `remove`) | `REQ-37`, `REQ-38`, `REQ-44`, `REQ-47`, `REQ-49` | `NFR-08` | `TC-28`, `TC-29`, `TC-34`, `TC-36`, `TC-38` |
| **TR-SW-24** | Statički Multi-Period MPD i offline reprodukcija snimaka | MW (`PvrControl::playbackManifest`) + API (`LocalMediaStream`) | `REQ-39`, `REQ-42`, `REQ-43`, `REQ-76` | `NFR-11`, `NFR-12`, `NFR-15` | `TC-30`, `TC-32`, `TC-33`, `TC-54` |
| **TR-SW-25** | Sistemska funkcija dešifrovanja snimaka u RAM-u (`I_SystemCryptoPAL`) | API (`LocalMediaStream`) + MW (`PvrControl`) + PAL (`SystemCryptoPal`) | `REQ-39` | `NFR-06`, `NFR-07`, `NFR-12` | `TC-30` |
| **TR-SW-26** | Validacija tabele ključeva i blokada reprodukcije (`ERR_KEY_*`) | PAL (`SystemCryptoPal`) + MW (`PvrControl`, `EventBus`) + `:8091` | `REQ-40` | `NFR-07` | `TC-31` |
| **TR-SW-27** | Storage Guard i zabrana eksternih/USB putanja (`weakly_canonical`) | PAL (`StoragePal::resolveInternalPath`, `weakly_canonical`) | `REQ-34`, `REQ-36`, `REQ-47`, `REQ-61`, `REQ-62` | `NFR-06` | `TC-26`, `TC-27`, `TC-36`, `TC-42`, `TC-43` |
| **TR-SW-28** | Asinhrono kopiranje snimka i kloniranje tabele ključeva (`Copy`) | MW (`Receiver::copyAsync`, `PvrControl::copy`) + PAL (`StoragePal`, `SystemCryptoPal`) | `REQ-47` | `NFR-01`, `NFR-06`, `NFR-13` | `TC-36` |
| **TR-SW-29** | Validacija i asinhrono bezgubitno skraćivanje snimka (`Cut`) | MW (`Receiver::cutAsync`, `PvrControl::cut`) + PAL (`SystemCryptoPal`) | `REQ-48`, `REQ-49` | `NFR-01`, `NFR-06`, `NFR-11`, `NFR-15` | `TC-37`, `TC-38` |
| **TR-SW-30** | Trajno brisanje snimka i pripadajuće tabele ključeva (`Delete`) | MW (`PvrControl::remove`) + PAL (`SystemCryptoPal::deleteKeyTable`) | `REQ-35`, `REQ-44` | `NFR-08` | `TC-26`, `TC-34` |
| **TR-SW-31** | Lokalni HTTP REST + SSE most (`:8090`) | API (`WebControlApi`, `EventBus` — `/api/*` + `/api/events`) | `REQ-01`–`REQ-76` *(poprečno)* | `NFR-01`, `NFR-14` | `TC-01`–`TC-55` (eksplicitno: `TC-48`, `TC-51`, `TC-52`, `TC-55`) |
| **TR-SW-32** | Neblokirajuće niti i otkazivanje zastarelih zahteva (`request_id`) | MW (`main.cpp` `ThreadPool(16)`, `Receiver`, `LiveReceiver`) + Web (`Player`) | `REQ-10`, `REQ-13`, `REQ-47`, `REQ-49` | `NFR-01`, `NFR-02` | `TC-09`, `TC-12`, `TC-36`, `TC-38`, `TC-48` |
| **TR-SW-33** | Izveštaj stanja snimanja i proračun statistike skladišta | MW (`Receiver::status`, `PvrControl::storageStats`) + PAL (`StoragePal`) | `REQ-59`, `REQ-60` | `NFR-08`, `NFR-13` | `TC-42` |
| **TR-SW-34** | Perzistencija rasporeda, 5 pravila validacije, datumi preko ponoći i otkazivanje | MW (`Reminder`) + PAL (`StoragePal`) + Web (`settings.js`) | `REQ-62`, `REQ-63`, `REQ-64` | `NFR-13` | `TC-43`, `TC-44`, `TC-55` |
| **TR-SW-35** | Sekundni nadzor termina, 60 s podsetnici, sukob i propušteni termini | MW (`Reminder::run`, `Receiver::startScheduled`/`stopScheduled`) | `REQ-65`, `REQ-66`, `REQ-67`, `REQ-68`, `REQ-69`, `REQ-70`, `REQ-71` | `NFR-03` | `TC-45`, `TC-46`, `TC-47`, `TC-55` |
| **TR-SW-36** | Vanilla JS MVP arhitektura, `Router`, `normalizeKey` i Shaka Player | Web App (`main.js`, `model.js`, `player.js`, `router.js`, `login.js`) | `REQ-01`, `REQ-20`, `REQ-22`, `REQ-50` | `NFR-01`, `NFR-14` | `TC-01`, `TC-19`, `TC-39`, `TC-48` |
| **TR-SW-37** | Live TV zapper (`500 ms`), numerički unos (`2 s`) i lista kanala (`L`) | Web App (`screens/live.js`, `screens/channel_list.js`) | `REQ-09`, `REQ-10`, `REQ-11`, `REQ-12`, `REQ-13` | `NFR-01`, `NFR-02`, `NFR-03` | `TC-06`, `TC-08`, `TC-09`, `TC-10`, `TC-11`, `TC-12`, `TC-48` |
| **TR-SW-38** | Info Banner (`I` / zap) i programski vodič (`G` — 8-kolonski EPG) | Web App (`screens/live.js`, `screens/epg.js`) | `REQ-14`, `REQ-15`, `REQ-18`, `REQ-19` | `NFR-03` | `TC-13`, `TC-14`, `TC-17`, `TC-18`, `TC-52` |
| **TR-SW-39** | Kontrola jačine zvuka, Mute režim i `2 s` Volume OSD | Web App (`screens/live.js`, `main.js`, `player.js`) | `REQ-16`, `REQ-17`, `REQ-21` | `NFR-03` | `TC-15`, `TC-16` |
| **TR-SW-40** | Video i OSD podešavanja u `Settings` (`S`) bez prekida toka | Web App (`screens/settings.js`, `main.js`, `Receiver::applyQualitySetting`) | `REQ-50`, `REQ-51`, `REQ-52`, `REQ-53`, `REQ-54`, `REQ-55` | `NFR-01` | `TC-39`, `TC-40`, `TC-53` |
| **TR-SW-41** | Audio profil (`Mono`/`Stereo` Web Audio downmix) i prikaz izlaza | Web App (`screens/settings.js`, `player.js` Web Audio API) | `REQ-56`, `REQ-57` | `NFR-01` | `TC-41` |
| **TR-SW-42** | Biblioteka snimaka (`P`), `Settings → Recordings`, meni i dijalozi | Web App (`screens/recordings.js`, `settings.js`, `dialogs.js`, `main.js`) | `REQ-26`, `REQ-31`, `REQ-32`, `REQ-33`, `REQ-34`, `REQ-35`, `REQ-37`, `REQ-38`, `REQ-44`, `REQ-47`, `REQ-48`, `REQ-58`, `REQ-59`, `REQ-60`, `REQ-61`, `REQ-62`, `REQ-63`, `REQ-64`, `REQ-65`, `REQ-66`, `REQ-67`, `REQ-68` | `NFR-01`, `NFR-03` | `TC-20`, `TC-24`, `TC-25`, `TC-26`, `TC-28`, `TC-29`, `TC-34`, `TC-36`, `TC-37`, `TC-42`, `TC-43`, `TC-44`, `TC-45`, `TC-55` |
| **TR-SW-43** | Reprodukcija snimka (`PlaybackScreen`), `±5 s` premotavanje i `4 s` OSD | Web App (`screens/playback.js`, `player.js`) | `REQ-39`, `REQ-40`, `REQ-41`, `REQ-42`, `REQ-43` | `NFR-04`, `NFR-11` | `TC-30`, `TC-31`, `TC-32`, `TC-33` |
| **TR-SW-44** | *(Planirano)* Streaming/VOD katalog i detalji naslova | Head-end + MW (`OttClient`, `WebControlApi`) + Web UI *(planirano)* | `REQ-23` | `NFR-05` | — *(planirano proširenje)* |
| **TR-SW-45** | *(Planirano)* VOD reprodukcija na zahtev i kontrole toka | Head-end VOD + MW + Web (`Player`, `PlaybackScreen`) *(planirano)* | `REQ-24`, `REQ-25` | `NFR-01`, `NFR-11` | — *(planirano proširenje)* |
| **TR-SW-46** | Produženje aktivnog zakazanog snimanja (`POST /api/schedule/{id}/extend`) | MW (`Reminder::extend`, `Receiver`, `WebControlApi`) + Web (`ExtendDialog`, `ScheduledList`) | `REQ-65` | `NFR-01`, `NFR-03` | `TC-55` |
| **TR-SW-47** | Multi-Representation ABR lestvica na head-end-u i demo shaping linka | Head-end (`headend.py`, `LinkShaper`, `abr_ladder`) + `scripts/{media_utils,prepare_media,yt_dl}.py` | `REQ-72`, `REQ-73` | `NFR-11`, `NFR-14` | `TC-51`, `TC-52` |
| **TR-SW-48** | `AbrController` EWMA procena propusnosti i odluka o kvalitetu | MW (`mw/abr_controller.{h,cpp}`, `mw/live_receiver`, `pal/http_client`) | `REQ-55`, `REQ-73`, `REQ-75` | `NFR-10`, `NFR-16` | `TC-52`, `TC-53` *(uklj. `test_abr.cpp`)* |
| **TR-SW-49** | Sinhronizacija kvaliteta MW → Shaka i donje obaveštenje (`#notice`) | MW (`EventBus`) + Web (`main.js`, `player.js`, `live.js`, `ui.js`) | `REQ-14`, `REQ-55`, `REQ-73`, `REQ-74`, `REQ-75` | `NFR-01`, `NFR-03`, `NFR-10` | `TC-14`, `TC-52`, `TC-53` |
| **TR-SW-50** | Multi-Period PVR snimanje promenljivog kvaliteta | MW (`PvrControl` / `RecordingPeriod`: `video_rep`, `width`, `height`, `bandwidth`) | `REQ-76` | `NFR-06`, `NFR-11`, `NFR-15` | `TC-54` |

---

## 6. Izveštaj o pokrivenosti (*Coverage Summary*)

| Artefakt specifikacije | Ukupan broj | Pokriveno sledljivošću | Nepokriveni (*Orphans*) | Napomena |
| :--- | :---: | :---: | :---: | :--- |
| Korisničke priče (`US`) | 22 | 22 ($100\%$) | 0 | Sve mapirane na `UC`, `HLR` i `REQ`. |
| Slučajevi korišćenja (`UC`) | 9 | 9 ($100\%$) | 0 | Svi mapirani na `HLR` i `REQ`. |
| Zahtevi visokog nivoa (`HLR`) | 11 | 11 ($100\%$) | 0 | 9 obaveznih (`HLR-01`–`04`, `HLR-07`–`11`), 2 proširenja (`HLR-05`, `HLR-06`). |
| Funkcionalni zahtevi (`REQ`) | 76 | 76 ($100\%$ u `TR-SW`) / 73 ($96{,}1\%$ u `TC`) | 0 u `TR-SW` / 3 u `TC` *(planirano)* | Svih 76/76 `REQ` ima specifičan `TR-SW`; 73/76 `REQ` je implementirano i pokriveno testovima (uklj. `REQ-65` u `TC-55`), dok su `REQ-23`–`REQ-25` pokriveni planiranim `TR-SW-44`–`45` bez `TC`. |
| Nefunkcionalni zahtevi (`NFR`) | 16 | 16 ($100\%$) | 0 | Svaki `NFR` ima merljiv kriterijum, povezane `TR-SW` i bar jedan `TC`. |
| Tehnički zahtevi (`TR-SW`) | 50 | 48 implementiranih ($100\%$ u `TC`) + 2 planirana | 0 | `TR-SW-01`–`TR-SW-43` i `TR-SW-46`–`TR-SW-50` implementirani u v1.1 i pokriveni testovima (`TC-01`–`TC-55`); `TR-SW-44`–`TR-SW-45` planirana proširenja. |
| Test slučajevi (`TC`) | 55 | 55 ($100\%$) | 0 | `TC-01`–`TC-47` funkcionalni tokovi; `TC-48` odzivnost; `TC-49`–`TC-50` pogrešan ključ / neenkriptovano snimanje; `TC-51` dodavanje kanala; `TC-52`–`TC-54` adaptive streaming (ABR); `TC-55` produženje zakazanog snimanja. |

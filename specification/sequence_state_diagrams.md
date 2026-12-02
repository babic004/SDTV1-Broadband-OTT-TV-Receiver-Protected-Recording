# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** UML dijagrami sekvence i stanja sistema (objedinjeni + pojedinačni `SEQ-1`–`SEQ-8`, `ST-1`–`ST-3`)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 2.2

---

## 1. Svrha i konvencije

Dokument sadrži **dva objedinjena dijagrama za PDF pregled** (`uml_sequence_full` i `state_system_lifecycle`) i **jedanaest pojedinačnih dijagrama za slajdove i detaljan uvid** (`SEQ-1`–`SEQ-8` i `ST-1`–`ST-3`), usklađene sa implementacijom v1.1 i dokumentima [interfaces.md](./interfaces.md) (v0.7) i [TR-SW.md](./TR-SW.md) (v4.2).

* **Konvencije sekvence:** puna strelica = sinhroni poziv/HTTP zahtev · isprekidana = odgovor · otvoreni vrh (`-)`) = asinhroni poziv / SSE događaj (`EventBus`).
* Izvori su u [`diagrams/`](./diagrams/), uz `.png` i `.svg` eksport.

| ID | Dijagram | Sledljivost | Izvor / slika |
| :--- | :--- | :--- | :--- |
| **uml_sequence_full** | Objedinjena UML sekvenca (svih 5 životnih faza sistema) | `UC-01`–`UC-09`, `REQ-01`–`76` (`REQ-23`–`25` plan.), `TR-SW-01`–`50`, `TC-01`–`55` | [`uml_sequence_full.md`](./diagrams/uml_sequence_full.md) / [`.png`](./diagrams/uml_sequence_full.png) |
| **state_system_lifecycle** | Objedinjeni dijagram stanja (`Router`, `LiveState`, `RecState`) | `REQ-01`–`22`, `26`–`71`, `73`–`76`; `TR-SW-06`–`22`, `35`–`43`, `46`, `48`–`50` | [`state_system_lifecycle.md`](./diagrams/state_system_lifecycle.md) / [`.png`](./diagrams/state_system_lifecycle.png) |
| **SEQ-1** | Pokretanje, prijava, lista kanala i EPG | `UC-01`; `REQ-01`–`03`, `08`, `71`; `TR-SW-02`–`05`, `13`, `31`, `36`; `TC-01`, `02`, `47` | [`seq_SEQ-1.md`](./diagrams/seq_SEQ-1.md) / [`.png`](./diagrams/seq_SEQ-1.png) |
| **SEQ-2** | Promena kanala: debounce, otkazivanje, ključ i Live TV (`abr=off`) | `UC-02`; `REQ-03`, `04`, `08`–`10`, `14`, `15`; `TR-SW-05`, `07`–`09`, `13`, `32`, `37`, `38`, `49`; `TC-03`–`14` | [`seq_SEQ-2.md`](./diagrams/seq_SEQ-2.md) / [`.png`](./diagrams/seq_SEQ-2.png) |
| **SEQ-3** | Rotacija ključa, prekid mreže i pogrešan ključ | `UC-01` A3; `REQ-03`, `05`–`07`, `28`; `TR-SW-10`–`12`, `19`, `20`, `49`; `TC-04`, `06`, `22`, `49` | [`seq_SEQ-3.md`](./diagrams/seq_SEQ-3.md) / [`.png`](./diagrams/seq_SEQ-3.png) |
| **SEQ-4** | Ručno zaštićeno snimanje: start, pauza, zap, stop i čuvanje/odbacivanje | `UC-04`; `REQ-26`–`36`, `76`; `TR-SW-15`–`22`, `27`, `30`, `42`, `50`; `TC-20`–`27`, `50` | [`seq_SEQ-4.md`](./diagrams/seq_SEQ-4.md) / [`.png`](./diagrams/seq_SEQ-4.png) |
| **SEQ-5** | Lista i reprodukcija snimka (online/offline) i greške ključa | `UC-06`; `REQ-37`–`43`; `TR-SW-23`–`26`, `43`, `50`; `TC-28`–`33` | [`seq_SEQ-5.md`](./diagrams/seq_SEQ-5.md) / [`.png`](./diagrams/seq_SEQ-5.png) |
| **SEQ-6** | Zakazano snimanje i produženje *(proširenje)* | `UC-05`; `REQ-62`–`71`; `TR-SW-34`, `35`, `42`, `46`; `TC-43`–`47`, `55` | [`seq_SEQ-6.md`](./diagrams/seq_SEQ-6.md) / [`.png`](./diagrams/seq_SEQ-6.png) |
| **SEQ-7** | Osvežavanje liste kanala tokom rada (`yt_dl.py` ABR + `CHANNELS_UPDATED`) | `UC-09`; `REQ-72`; `TR-SW-04`, `07`, `14`, `31`, `47`; `TC-51` | [`seq_SEQ-7.md`](./diagrams/seq_SEQ-7.md) / [`.png`](./diagrams/seq_SEQ-7.png) |
| **SEQ-8** | Adaptive streaming (ABR): pad mreže, oporavak i ručna granica | `UC-02` A-Q1–A-Q3, `UC-08`; `REQ-14`, `55`, `73`–`76`; `TR-SW-40`, `47`–`50`; `TC-40`, `52`–`54` | [`seq_SEQ-8.md`](./diagrams/seq_SEQ-8.md) / [`.png`](./diagrams/seq_SEQ-8.png) |
| **ST-1** | Stanja aplikacije (`Router` stek, ekrani i tasteri) | `REQ-01`–`22`, `33`–`71`, `74`, `75`; `TR-SW-36`–`43`, `46`, `49` | [`state_ST-1.md`](./diagrams/state_ST-1.md) / [`.png`](./diagrams/state_ST-1.png) |
| **ST-2** | Stanja snimanja (`PvrControl::RecState`) | `REQ-26`–`35`, `46`, `68`–`70`, `76`; `TR-SW-15`–`22`, `35`, `50` | [`state_ST-2.md`](./diagrams/state_ST-2.md) / [`.png`](./diagrams/state_ST-2.png) |
| **ST-3** | Stanja Live signala (`LiveReceiver::LiveState`) | `REQ-03`–`07`, `28`, `45`, `46`, `73`–`75`; `TR-SW-06`–`12`, `48`, `49` | [`state_ST-3.md`](./diagrams/state_ST-3.md) / [`.png`](./diagrams/state_ST-3.png) |

---

## 2. Objedinjeni UML dijagram sekvence (`uml_sequence_full`)

Slika za PDF / slajdove: [`diagrams/uml_sequence_full.png`](./diagrams/uml_sequence_full.png) ([`.svg`](./diagrams/uml_sequence_full.svg)).

```mermaid
%%{init: {"sequence": {"diagramMarginX": 12, "diagramMarginY": 12, "actorMargin": 26, "messageMargin": 24, "boxMargin": 8, "noteMargin": 8, "mirrorActors": true, "useMaxWidth": false}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "13px"}}}%%
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as Web UI<br/>+ Shaka
  participant API as MW API<br/>:8090 / :8091
  participant MW as Receiver · EPG<br/>Reminder · Setup
  participant RX as LiveReceiver<br/>+ AbrController
  participant PVR as PvrControl<br/>+ CryptoPal
  participant HE as Head-end<br/>+ LinkShaper

  rect rgb(239, 246, 255)
    Note over K,HE: Faza 1 — Prijava, servisi, EPG i osvežavanje kanala (UC-01, UC-09)
    UI->>API: GET /api/session (logged_in false)
    K->>UI: username, password + ENTER
    UI->>API: POST /api/auth/login
    API->>HE: POST /api/v1/auth/login → 200 access_token
    Note over MW: Setup snima session.token (0600)
    MW->>HE: GET /services + GET /epg (30 min / 60 s retry)
    HE-->>MW: lista kanala + 24 h EPG
    UI->>API: GET /api/events (SSE pretplata)
    opt Operater dodaje kanal (yt_dl.py + POST /admin/reload)
      API->>HE: POST /api/channels/refresh → osveži servise i EPG
      API-->>UI: SSE CHANNELS_UPDATED
    end
  end

  rect rgb(240, 253, 244)
    Note over K,HE: Faza 2 — Zap, ključ, rotacija i No Signal oporavak (UC-02, UC-01 A3)
    K->>UI: ↑/↓ / broj / Lista / EPG (500 ms debounce)
    UI->>API: POST /api/zap {channel_id, request_id} → 202
    MW->>RX: gasi staru Session.running, pokreće novu nit
    RX->>HE: GET /live/{ch}/manifest.mpd + init-{rep}.mp4
    opt Zaštićeni kanal (CH1–CH3)
      RX->>HE: GET /api/v1/channels/{ch}/key → {current, next}
    end
    RX->>HE: GET /live/{ch}/{rep}/{n}.m4s (zaglavlje X-Key-Id)
    RX->>PVR: decryptLive() + provera moof/mdat
    API-->>UI: SSE ZAP_READY {request_id, manifest, quality}
    UI->>API: GET :8091 /media/live/{ch}/manifest.mpd + .m4s (Shaka abr=off)
    alt Rotacija ključa (X-Key-Id == next)
      RX->>HE: promoviše nextKey, dovlači novi next ključ
    else Prekid mreže (>5 s) ili neispravan ključ (corrupt-key)
      API-->>UI: SSE SIGNAL_LOST
      RX->>HE: retry 0,5 s (mreža) / GET key svake 2 s (ključ)
      API-->>UI: SSE SIGNAL_RESTORED {quality}
    end
  end

  rect rgb(255, 247, 237)
    Note over K,HE: Faza 3 — Adaptive Streaming ABR: pad mreže, oporavak i ručna granica (UC-02 A-Q1–Q3, UC-08)
    HE-->>RX: LinkShaper (/admin/bandwidth) usporava .m4s
    Note over RX: timeout 2,5 s / EWMA pad → bira niži {rep}
    API-->>UI: SSE QUALITY_CHANGED {height, auto true, reason "network"}
    Note over UI: selectVariantTrack(false) + Banner + donje obaveštenje 3000 ms
    opt Oporavak (3 stabilna) ili Settings → Video → Kvalitet slike
      K->>UI: Settings → Auto / 1080p / 720p / 540p / 360p
      UI->>API: PUT /api/settings {video.quality}
      MW->>RX: setCapHeight() → SSE QUALITY_CHANGED {reason "manual"}
    end
  end

  rect rgb(245, 243, 255)
    Note over K,HE: Faza 4 — Zaštićeno snimanje (ručno/zakazano), Multi-Period i Cut/Copy (UC-04, UC-05, UC-07)
    alt Ručno (R) ili zakazano (Reminder -60 s SCHEDULE_REMINDER)
      API->>PVR: start() — provera ≥500 MB (inače 507) + kreira .keys.json
    end
    loop Tokom snimanja (Live reprodukcija ostaje neprekinuta)
      RX->>PVR: enkr. segment → pvrQueue(16) → writer_ fsync (CH4 lokalni ključ)
      Note over PVR: Zap, pauza (SPACE), promena ABR ili NoSignal (slate 2 s) → Period p00x, ispod 60 min → REC_SPACE_LOW
    end
    opt Produženje zakazanog (-60 s SCHEDULE_END_REMINDER ili lista snima se)
      UI->>API: POST /api/schedule/{id}/extend {end}
      API-->>UI: 200 novi kraj (ili 400 preklapanje)
    end
    K->>UI: R stop (ili istek zakazanog termina)
    API-->>UI: SSE REC_STOPPED → SaveDialog (save ili Potvrda_odbacivanja DELETE)
    opt Naknadna obrada (P → Meni: Copy / Cut)
      UI->>API: POST /api/recordings/{id}/{copy|cut} → 202
      Note over PVR: klonira/skraćuje pakete i .keys.json bez dekripcije
      API-->>UI: SSE OP_DONE
    end
  end

  rect rgb(254, 242, 242)
    Note over K,HE: Faza 5 — Offline reprodukcija, greška ključa i odjava (UC-06, UC-08)
    K->>UI: P → izaberi snimak → Play
    UI->>API: POST /api/recordings/{id}/play → :8091 /media/playback/{id}/*
    API->>PVR: decryptRecordingSegment(.keys.json, bez head-end-a)
    alt Ispravan .keys.json
      PVR-->>UI: 200 dešifrovani fMP4 (←/→ ±5 s, SPACE pauza)
    else ERR_KEY_MISSING / ERR_KEY_INVALID
      PVR-->>API: HTTP 403 + once KEY_ERROR
      API-->>UI: SSE KEY_ERROR → gasi plejer i poruka o grešci ključa
    end
    K->>UI: Settings → Log Out → POTVRDI
    UI->>API: POST /api/auth/logout → gasi RX i briše session.token
  end
```

### 2.1 Sledljivost po fazama objedinjene sekvence

| Faza | Use Case | Pokriveni `REQ` | `TR-SW` i `TC` |
| :--- | :--- | :--- | :--- |
| **Faza 1 — Prijava, EPG i osvežavanje** | `UC-01`, `UC-09` | `REQ-01`, `02`, `08`, `15`, `18`, `19`, `71`, `72` | `TR-SW-01`–`05`, `13`, `14`, `31`, `36`; `TC-01`, `02`, `47`, `51` |
| **Faza 2 — Zap, ključ, rotacija, `NoSignal`** | `UC-02`, `UC-01` A3 | `REQ-03`–`07`, `09`–`14`, `20`–`22`, `28` | `TR-SW-07`–`12`, `32`, `37`–`39`, `49`; `TC-03`–`16`, `49` |
| **Faza 3 — ABR adaptacija i granica** | `UC-02` A-Q1–Q3, `UC-08` | `REQ-14`, `55`, `73`–`75` | `TR-SW-40`, `47`–`49`; `TC-40`, `52`–`54` |
| **Faza 4 — PVR, zakazivanje, `Cut`/`Copy`** | `UC-04`, `UC-05`, `UC-07` | `REQ-26`–`36`, `44`–`49`, `58`–`71`, `76` | `TR-SW-15`–`22`, `27`–`30`, `33`–`35`, `42`, `46`, `50`; `TC-20`–`27`, `35`, `36`, `43`–`47`, `50`, `55` |
| **Faza 5 — Offline reprodukcija, `KEY_ERROR`, odjava** | `UC-06`, `UC-08` | `REQ-08`, `37`–`43`, `50`–`57` | `TR-SW-06`, `23`–`26`, `40`, `41`, `43`; `TC-28`–`34`, `38`–`42` |

---

## 3. Objedinjeni dijagram stanja sistema (`state_system_lifecycle`)

Objedinjuje sve tri mašine stanja (`Router` stek, `LiveReceiver::LiveState` i `PvrControl::RecState`) sa usmerenjem `direction LR` unutar kompozitnih celina radi čitljivosti u PDF-u.

Slika za PDF / slajdove: [`diagrams/state_system_lifecycle.png`](./diagrams/state_system_lifecycle.png) ([`.svg`](./diagrams/state_system_lifecycle.svg)).

```mermaid
%%{init: {"state": {"dividerMargin": 12, "padding": 10, "fontSize": 13}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "13px"}}}%%
stateDiagram-v2
  direction LR

  state "1. Aplikacija — Router stek (web/js/router.js)" as UI_Router {
    direction LR
    [*] --> Provera_sesije
    Provera_sesije --> Login : logged_in=false
    Provera_sesije --> LiveTV : token važi
    Provera_sesije --> Neispr_sesija : session_invalid
    Neispr_sesija --> Settings : S
    Neispr_sesija --> Lista_snimaka : P
    Login --> LiveTV : ENTER

    state LiveTV {
      direction LR
      [*] --> Gledanje
      Gledanje --> No_Signal : SIGNAL_LOST
      No_Signal --> Gledanje : SIGNAL_RESTORED
    }

    LiveTV --> Lista_EPG : L / G
    Lista_EPG --> LiveTV : ENTER / ESC
    LiveTV --> Save_dlg : REC stop
    Save_dlg --> LiveTV : Save / ESC
    Save_dlg --> Potvrda_odb : Odustani
    Potvrda_odb --> Save_dlg : ESC
    Potvrda_odb --> LiveTV : ENTER

    LiveTV --> Settings : S
    state Settings {
      direction LR
      [*] --> Kategorije
      Kategorije --> Podmeni : ENTER / →
      Podmeni --> Kategorije : ESC
      Podmeni --> ExtendDialog : ENTER (snima se)
      ExtendDialog --> Podmeni : ENTER / ESC
    }
    Settings --> LiveTV : ESC / S
    Settings --> Potvrda_odj : Log Out (ESC nazad)
    Potvrda_odj --> Login : ENTER
    Podmeni --> Lista_snimaka : Snimci

    LiveTV --> Lista_snimaka : P
    Lista_snimaka --> LiveTV : ESC
    Lista_snimaka --> Meni_snimka : ENTER
    Meni_snimka --> Lista_snimaka : ESC / OK
    Meni_snimka --> Reprodukcija : Play

    state Reprodukcija {
      direction LR
      [*] --> Pusta
      Pusta --> Pauza : SPACE
      Pauza --> Pusta : SPACE
      Pusta --> Greska_klj : KEY_ERROR
    }
    Reprodukcija --> Lista_snimaka : ESC / ended
  }

  state "2–3. Pozadinske C++ MW mašine (LiveReceiver + PvrControl)" as MW_FSM {
    direction TB

    state "2. Live signal i ABR (LiveReceiver::LiveState)" as Live_FSM {
      direction LR
      [*] --> L_Idle
      L_Idle --> L_Akt : zap()
      state L_Akt {
        direction LR
        [*] --> Starting
        Starting --> Playing : ZAP_READY
        Starting --> NoSigNet : mreža >5s
        Starting --> NoSigKey : moof/mdat
        Playing --> NoSigNet : mreža >5s
        NoSigNet --> Playing : 0,5s OK
        Playing --> NoSigKey : ključ
        NoSigKey --> Playing : 2s OK
        Playing --> Starting : zap()
        NoSigNet --> Starting : zap()
        NoSigKey --> Starting : zap()
      }
      L_Akt --> L_Idle : Log Out
    }

    state "3. Snimanje (PvrControl::RecState)" as Pvr_FSM {
      direction LR
      [*] --> P_Idle
      P_Idle --> P_Akt : start() ≥500 MB
      state P_Akt {
        direction LR
        [*] --> Recording
        Recording --> Paused : SPACE
        Paused --> Recording : SPACE (p00x)
        Recording --> Rec_NoSig : SIGNAL_LOST
        Rec_NoSig --> Recording : RESTORED (p00x)
        Rec_NoSig --> Paused : SPACE
      }
      P_Akt --> P_Idle : finish()
    }
  }
```

### 3.1 Kontrole i prelazi specifični za stanja

| Kontekst | Dozvoljeni tasteri / prelazi i napomene |
| :--- | :--- |
| **`LiveTV` (`Gledanje` / `No_Signal`)** | `↑`/`↓` (`500 ms`), `0–9` (`2000 ms`), `+`/`-`/`M`, `L` (lista), `G` (EPG), `I` (Banner trajno), `R` (Start/Stop REC), `SPACE` (Pauza REC), `S` (Settings), `P` (Snimci). `SCHEDULE_REMINDER` otvara `ReminderDialog`, a `SCHEDULE_END_REMINDER` otvara `ExtendDialog` iznad vrha steka (gde god je aktivno zakazano snimanje). |
| **`PlaybackScreen` (`Reprodukcija`)** | `SPACE` (pauza/nastavak), `←`/`→` (`±5 s`, `250 ms`), `+`/`-`/`M`, `ESC` (povratak na listu i nastavak Live TV-a). U `Greska_klj` kontrole premotavanja su blokirane. `LiveReceiver` ostaje aktivan u pozadini zbog snimanja (`Q-66`). |
| **`Live_FSM` (`LiveState`)** | U `Playing`, `AbrController` menja `{rep}` bez gašenja sesije (`QUALITY_CHANGED`); rotacija promoviše `nextKey` i traži sledeći ključ. Svaki `zap()` gasi staru `Session.running` zastavicu i briše ključeve prethodnog kanala. |
| **`Pvr_FSM` (`RecState`)** | U `Recording`, promena kanala, ABR kvaliteta, pauza ili oporavak otvaraju novi `<Period>` (`p00x/`). U `Paused`, `onLiveSegment()` odbacuje segmente. U `Rec_NoSig`, `slate_` nit svake `2 s` upisuje `SIGNAL LOST` (`key_id = 0`). |

---

## 4. SEQ-1 — Pokretanje, prijava, lista kanala i EPG

Prilikom pokretanja `o03_receiver` poziva `Receiver::restoreSession()`. UI preko `GET /api/session` dobija ishod (nema sesije → `LoginScreen`; važeća online; odbijen token `session_invalid`; offline uz keš liste od `30 min`) i jednokratno obaveštenje o propuštenim terminima (`missed_schedules`).

Sledljivost: `UC-01`; `REQ-01`, `REQ-02`, `REQ-03`, `REQ-08`, `REQ-71`; `TR-SW-02`–`05`, `TR-SW-13`, `TR-SW-31`, `TR-SW-36`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI App / LoginScreen
  participant M as UI Model
  participant API as MW WebControlApi
  participant REC as MW Receiver
  participant SET as MW Setup
  participant SVC as MW ServiceControl
  participant EPG as MW EpgControl
  participant OC as MW OttClient
  participant STO as PAL StoragePal
  participant HE as Head-end

  Note over REC,SET: Pri startu procesa: Receiver::restoreSession()
  REC->>SET: loadSession()
  SET->>STO: readFile(state/session.token)
  UI->>M: init()
  M->>API: GET /api/session
  API->>REC: session()
  alt token ne postoji
    API-->>M: 200 logged_in=false
    M-->>UI: otvori LoginScreen
    K->>UI: korisničko ime + lozinka, ENTER
    UI->>M: login(u, p)
    M->>API: POST /api/auth/login
    API->>REC: login(u, p)
    REC->>OC: login(u, p) (timeout 5 s)
    OC->>HE: POST /api/v1/auth/login
    alt ispravni kredencijali
      HE-->>OC: 200 {token (64 hex)}
      OC-->>REC: Ok
      REC->>SET: saveSession({user, token}, 0600)
      SET->>STO: atomicWrite(state/session.token)
      REC->>OC: services()
      OC->>HE: GET /api/v1/services
      HE-->>OC: 200 {channels}
      REC->>SVC: setChannels(channels)
      REC->>SET: saveChannelCache(channels)
      REC-)EPG: start() (24 h + osvežavanje 30 min)
      EPG-)OC: epg() → GET /api/v1/epg
      API-->>M: 200 {user}
    else pogrešni podaci
      HE-->>OC: 401 INVALID_CREDENTIALS
      API-->>M: 401 "Pogrešni podaci, pokušajte ponovo"
    else server nedostupan / prazna polja
      API-->>M: 503 NO_SIGNAL / 400 EMPTY_FIELDS
    end
  else token postoji na disku
    REC->>OC: services() (Bearer token)
    OC->>HE: GET /api/v1/services
    alt 200 Online
      HE-->>OC: {channels}
      REC->>SVC: setChannels(channels)
      REC->>SET: saveChannelCache(channels)
      REC-)EPG: start()
      API-->>M: 200 {logged_in=true, online=true, missed_schedules}
    else 401 Odbijen sačuvan token
      REC->>SVC: setChannels([])
      API-->>M: 200 {logged_in=true, session_invalid=true}
      M-->>UI: "Neispravni login podaci — S → Log Out"
    else mreža nedostupna (offline)
      REC->>SET: loadChannelCache() (TTL 30 min)
      API-->>M: 200 {logged_in=true, online=false, channels, missed_schedules}
      M-->>UI: Live TV "No Signal", P lista snimaka radi offline
    end
  end
  M->>API: GET /api/settings + GET /api/channels + GET /api/status
  API-->>M: {last_channel, video/audio, channels, rec_state}
  M->>API: POST /api/zap {request_id, channel_id=last_channel}
  Note over M,API: nastavak: SEQ-2
```

Slika za slajd: [`diagrams/seq_SEQ-1.png`](./diagrams/seq_SEQ-1.png) ([`.svg`](./diagrams/seq_SEQ-1.svg)).

---

## 5. SEQ-2 — Promena kanala: debounce, otkazivanje, ključ i pokretanje Live-a

`LiveScreen` odmah ažurira OSD i šalje `POST /api/zap` tek posle `500 ms` tišine. `LiveReceiver::zap()` gasi `running` zastavicu stare sesije i odbacuje prethodne ključeve. `LiveReceiver::run()` preuzima multi-rep MPD i `init-{rep}.mp4`, traži `{current, next}` ključ, puni `40`-segmentni `(n, rep)` RAM keš i emituje `ZAP_READY {request_id, manifest, quality}`. Shaka Player `5.3.6` (`abr.enabled = false`) učitava MPD preko `:8091`, dok Info Banner prikazuje i tekući kvalitet (`REQ-14`, `TR-SW-49`).

Sledljivost: `UC-02`; `REQ-03`, `REQ-04`, `REQ-08`–`10`, `REQ-14`, `REQ-15`; `TR-SW-05`, `TR-SW-07`–`09`, `TR-SW-13`, `TR-SW-32`, `TR-SW-37`, `TR-SW-38`, `TR-SW-49`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant LIVE as UI LiveScreen
  participant M as UI Model
  participant PL as UI Player (Shaka abr=off)
  participant API as MW WebControlApi
  participant REC as MW Receiver
  participant RX as MW LiveReceiver + ABR
  participant OC as MW OttClient
  participant CRY as PAL SystemCryptoPal
  participant LMS as MW LocalMediaStream
  participant HE as Head-end

  K->>LIVE: ↑ (kanal 2)
  LIVE->>LIVE: prikaži channelOsd, start 500 ms tajmer
  K->>LIVE: ↑ (kanal 3) pre isteka 500 ms
  LIVE->>LIVE: ažuriraj channelOsd, resetuj tajmer 500 ms
  Note over LIVE: istekao debounce 500 ms
  LIVE->>M: zap(ch3, request_id=3)
  M->>API: POST /api/zap {request_id=3, channel_id=ch3}
  API->>REC: zap(3, ch3)
  REC->>RX: zap(ch3, 3) (stara Session.running=false, brišu se stari ključevi)
  REC->>REC: Setup::updateSettings(last_channel=ch3)
  API-->>M: 202 {request_id=3, channel_id=ch3}

  RX->>OC: fetch(/live/ch3/manifest.mpd + init-{rep}.mp4 + init-audio.mp4)
  HE-->>RX: multi-rep MPD (v1080–v360) + init segmenti
  alt encrypted == true (CH1–CH3)
    RX->>OC: channelKeys(ch3)
    OC->>HE: GET /api/v1/channels/ch3/key (Bearer)
    HE-->>OC: 200 {current, next}
  else encrypted == false (CH4)
    Note over RX: bez poziva za ključ (key_id = 0)
  end

  loop od liveEdge - 3 (segmenti po 2 s, izabrani {rep})
    RX->>OC: GET /live/ch3/{rep}/n.m4s i audio/n.m4s
    HE-->>RX: enkriptovan segment + X-Key-Id
    RX->>CRY: decryptLive(segment, key)
    CRY-->>RX: plain fMP4 (moof/mdat OK)
    RX->>RX: upis u RAM keš ((n, rep), limit 40) + segmentReady.notify_all()
  end

  RX-)API: EventBus ZAP_READY {request_id=3, manifest, quality}
  API-)M: SSE ZAP_READY
  M->>M: request_id == lastZapRequest (zastareli se odbacuju)
  M->>PL: load(http://127.0.0.1:8091/media/live/ch3/manifest.mpd, quality)
  PL->>LMS: GET manifest.mpd · init-{rep}.mp4 · {rep}/n.m4s · audio/n.m4s
  LMS->>RX: manifest() / initSegment() / mediaSegment() (čeka do 1,5 s ili edge-25)
  LMS-->>PL: 200 dešifrovani fMP4
  PL-->>K: slika i zvuk
  LIVE->>API: GET /api/epg?channel_id=ch3 (samo keš)
  API-->>LIVE: 200 {available, now, next}
  LIVE-->>K: Info Banner (kanal, kvalitet, EPG, 5 s auto-hide)
```

Slika za slajd: [`diagrams/seq_SEQ-2.png`](./diagrams/seq_SEQ-2.png) ([`.svg`](./diagrams/seq_SEQ-2.svg)).

---

## 6. SEQ-3 — Rotacija ključa, prekid mreže i pogrešan ključ

**A:** tiha rotacija promovisanjem keširanog `nextKey`. **B:** mrežni prekid (`POST /admin/outage`) — `"No Signal"` posle `5 s`, ponovni pokušaj na `0,5 s`, povratak direktno na `liveEdge` (`SIGNAL_RESTORED {quality}`). **C:** pogrešan ključ (`POST /admin/corrupt-key`) — neprolazak `moof`/`mdat` provere, `"No Signal"`, `GET CHANNEL KEY` na svake `2 s`. Tokom snimanja u B i C `PvrControl::slate_` na svake `2 s` upisuje `SIGNAL LOST` segmente sa `key_id = 0`.

Sledljivost: `UC-01` A3; `REQ-03`, `REQ-05`–`07`, `REQ-28`; `TR-SW-10`–`12`, `TR-SW-19`, `TR-SW-20`, `TR-SW-49`; `TC-04`, `TC-06`, `TC-22`, `TC-49`.

```mermaid
sequenceDiagram
  autonumber
  participant M as UI Model
  participant API as MW WebControlApi
  participant RX as MW LiveReceiver
  participant CRY as PAL SystemCryptoPal
  participant PVR as MW PvrControl (writer_ / slate_)
  participant OC as MW OttClient
  participant HE as Head-end

  rect rgba(219,234,254,0.5)
  Note over RX,HE: A — redovna rotacija ključa (na 16 s / 8 segmenata)
  HE-->>RX: segment n, zaglavlje X-Key-Id = next.key_id
  RX->>RX: keyFor(): promoviše nextKey → currentKey (bez čekanja)
  RX->>CRY: decryptLive(segment, currentKey) → OK
  RX-)PVR: onLiveSegment(LiveSegment sa novim key) [ako snimanje traje]
  RX->>OC: refreshKeys(): GET /api/v1/channels/{ch}/key
  HE-->>OC: 200 {current, novi next}
  end

  rect rgba(254,226,226,0.5)
  Note over RX,HE: B — prekid mreže (POST /admin/outage)
  RX->>OC: GET segment n
  HE-->>RX: 503 / timeout (nema validnog segmenta > 5 s)
  RX->>RX: setState(NoSignalNetwork)
  RX-)API: EventBus SIGNAL_LOST {reason="network"}
  API-)M: SSE SIGNAL_LOST → "No Signal"
  opt snimanje aktivno
    RX-)PVR: onSignalLost() → RecState::NoSignal
    PVR->>PVR: slateLoop() na 2 s: sidx strip, tfdt/mfhd, key_id = 0 ("SIGNAL LOST")
  end
  loop na svakih 500 ms (liveEdge)
    RX->>OC: GET live segment
    HE-->>RX: 503
  end
  HE-->>RX: 200 (mreža vraćena, liveEdge)
  opt X-Key-Id nije u sesiji
    RX->>OC: GET /api/v1/channels/{ch}/key → {current, next}
  end
  RX->>CRY: decryptLive(segment) → OK (moof/mdat prepoznat)
  Note over RX: nedešifrovani zaostali segmenti se preskaču (uvek live)
  RX-)API: EventBus SIGNAL_RESTORED {manifest, quality}
  API-)M: SSE SIGNAL_RESTORED → ukloni "No Signal", osveži kvalitet
  opt snimanje aktivno
    RX-)PVR: onSignalRestored() → novi Period p00x na sledećem segmentu
  end
  end

  rect rgba(254,243,199,0.5)
  Note over RX,HE: C — pogrešan ključ (POST /admin/corrupt-key)
  OC-->>RX: pokvareni current i next
  RX->>CRY: decryptLive(segment, key)
  CRY-->>RX: nullopt (moof/mdat NIJE prepoznat)
  RX-)API: EventBus SIGNAL_LOST {reason="wrong_key"}
  API-)M: SSE SIGNAL_LOST → "No Signal"
  opt snimanje aktivno
    RX-)PVR: onSignalLost() → "SIGNAL LOST" (key_id=0, pogrešan ključ SE NE UPISUJE)
  end
  loop na svakih 2 s
    RX->>OC: refreshKeys() → GET /api/v1/channels/{ch}/key
    RX->>OC: fetchSegment(liveEdge)
  end
  HE-->>RX: ispravan ključ → decryptLive() OK
  RX-)API: EventBus SIGNAL_RESTORED {manifest, quality}
  API-)M: SSE SIGNAL_RESTORED (+ onSignalRestored ka PVR-u)
  end
```

Slika za slajd: [`diagrams/seq_SEQ-3.png`](./diagrams/seq_SEQ-3.png) ([`.svg`](./diagrams/seq_SEQ-3.svg)).

---

## 7. SEQ-4 — Ručno zaštićeno snimanje: start, pauza, zap, stop i čuvanje/odbacivanje

`R` odmah pokreće snimanje (`POST /api/record/start` vraća sinhrono `200 {recording_id, name}` i šalje SSE `REC_STATUS`). Segmenti se upisuju trajno (`writeDurable` + `fsync`), `CH4` dobija lokalni ključ (`key_id = -1, -2, ...`), a pauza, promena kanala, `SIGNAL LOST` ili promena ABR kvaliteta otvara novi Period (`p001/`, `p002/` sa `video_rep`/`width`/`height`/`bandwidth`, `TR-SW-50`). Pri zaustavljanju `SaveDialog` omogućava preimenovanje/premeštanje, `ESC` čuva podrazumevano, a potvrđeno `"Odustani"` briše snimak i `.keys.json`.

Sledljivost: `UC-04`; `REQ-26`–`36`, `REQ-76`; `TR-SW-15`–`22`, `TR-SW-27`, `TR-SW-30`, `TR-SW-42`, `TR-SW-50`; `TC-20`–`27`, `TC-50`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI LiveScreen / SaveDialog
  participant M as UI Model
  participant API as MW WebControlApi
  participant PVR as MW Receiver / PvrControl
  participant RX as MW LiveReceiver
  participant CRY as PAL SystemCryptoPal
  participant STO as PAL StoragePal / files

  K->>UI: R
  UI->>M: recordStart()
  M->>API: POST /api/record/start {request_id}
  API->>PVR: recordStart() → pvr_.start(owner, ch, program, loc)
  PVR->>STO: freeMegabytes(dir) (statvfs)
  alt nema signala
    API-->>M: 409 NO_SIGNAL
  else slobodno < 500 MB
    API-->>M: 507 LOW_SPACE
  else dovoljno prostora
    PVR->>STO: resolveInternalPath + create_directories(dir)
    PVR->>CRY: createKeyTable(recording_id, owner)
    PVR->>STO: atomicWrite(recording.json, status="recording")
    API-->>M: 200 {recording_id, name}
    PVR-)API: EventBus REC_STATUS {state="recording"}
    API-)M: SSE REC_STATUS → prikaži ● REC
  end

  loop svaki LiveSegment u stanju Recording
    RX-)PVR: onLiveSegment(seg) → pvrQueue.push (kQueueLimit=16)
    Note over PVR: writer_ nit preuzima segment iz pvrQueue
    alt nov Period (prvi seg / novi kanal / ABR / pauza / NoSignal)
      PVR->>STO: openPeriod(p00x, video_rep, w/h, bitrate) → writeDurable(init-*.mp4)
      opt seg.channelEncrypted == false (CH4)
        PVR->>PVR: ChannelKey::random(nextLocalKeyId_--) (key_id < 0)
      end
    end
    alt CH4 (nekriptovan izvor)
      PVR->>CRY: SystemCryptoPal::xorInPlace(plain, localKey)
    end
    PVR->>STO: writeDurable(p00x/{video,audio}/NNNNNN.m4s) (fsync)
    PVR->>CRY: recordSegmentKey(recId, globalIdx, chId, key) (.keys.json 0600)
    PVR->>STO: atomicWrite(recording.json)
    PVR->>STO: freeMegabytes()
    opt slobodno < 500 MB
      PVR-)API: EventBus REC_DISK_LOW + REC_STATUS {state="stopped", reason="disk_low"}
    end
  end

  K->>UI: SPACE
  UI->>M: recordPause() → POST /api/record/pause → 200
  Note over PVR: RecState::Paused — onLiveSegment() odbacuje segmente, UI prikazuje ⏸ PAUZA
  K->>UI: SPACE
  UI->>M: recordResume() → POST /api/record/resume → 200 (needNewPeriod_=true → p001/)
  K->>UI: ↑/↓ promena kanala (SEQ-2)
  Note over PVR: writeLiveSegment() otvara novi Period p002/ u istom snimku

  K->>UI: R
  UI->>M: recordStop() → POST /api/record/stop
  API->>PVR: recordStop() → finishRecording("user")
  PVR->>STO: atomicWrite(recording.json, status="done")
  API-->>M: 200 {recording_id, name, location}
  PVR-)API: EventBus REC_STATUS {state="stopped", reason="user"}
  API-)UI: SSE → otvori SaveDialog

  alt ENTER ili "Sačuvaj"
    K->>UI: unosi naziv i lokaciju
    UI->>M: recordSave(id, name, location)
    M->>API: POST /api/record/save {recording_id, name, location}
    API->>STO: resolveInternalPath(location) (weakly_canonical)
    alt interna putanja i slobodan naziv
      API->>STO: fs::rename (ili copy+remove) + saveMeta()
      API-->>M: 200 {recording_id, name}
    else naziv zauzet
      API-->>M: 409 NAME_EXISTS
    else eksterna putanja
      API-->>M: 400 EXTERNAL_PATH
    end
  else ESC
    Note over UI: zatvara dijalog — snimak ostaje pod podrazumevanim nazivom
  else "Odustani" + ConfirmDialog ENTER
    UI->>M: remove(recording_id) → DELETE /api/recordings/{id}
    API->>PVR: remove(id, owner)
    PVR->>STO: fs::remove_all(meta.dir)
    PVR->>CRY: deleteKeyTable(recording_id)
    API-->>M: 200 → toast "Snimak je odbačen"
  end
```

Slika za slajd: [`diagrams/seq_SEQ-4.png`](./diagrams/seq_SEQ-4.png) ([`.svg`](./diagrams/seq_SEQ-4.svg)).

---

## 8. SEQ-5 — Lista i reprodukcija snimka (online/offline) i greške ključa

Lista (`P`) prikazuje isključivo snimke trenutnog vlasnika. Reprodukcija radi potpuno offline: `playbackManifest()` generiše `<Representation>` po metapodacima svakog perioda (`video_rep`, `width`, `height`, `bandwidth`), dok svaki `.m4s` segment dešifruje `SystemCryptoPal::decryptRecordingSegment()` u RAM-u. Pri grešci ključa `:8091` vraća HTTP `403`, a `PvrControl` emituje jedan SSE `KEY_ERROR`.

Sledljivost: `UC-06`; `REQ-37`–`43`, `REQ-76`; `TR-SW-23`–`26`, `TR-SW-43`, `TR-SW-50`; `TC-28`–`33`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI Recordings / PlaybackScreen
  participant M as UI Model
  participant PL as UI Player (Shaka 5.3.6)
  participant API as MW WebControlApi
  participant PVR as MW PvrControl
  participant LMS as MW LocalMediaStream
  participant CRY as PAL SystemCryptoPal
  participant STO as PAL StoragePal / files

  K->>UI: P
  UI->>M: recordings()
  M->>API: GET /api/recordings
  API->>PVR: list(currentUser())
  PVR->>STO: scanRecordings() → čita recording.json (samo owner)
  API-->>M: 200 {recordings} (radi online i offline)
  M-->>UI: prikaz liste snimaka

  K->>UI: ENTER → meni → Play
  UI->>M: play(recording_id)
  M->>API: POST /api/recordings/{id}/play {request_id}
  API->>PVR: openPlayback(id, owner)
  alt snimak ne postoji ili pripada drugom vlasniku
    API-->>M: 404 NOT_FOUND
  else snimak se trenutno snima
    API-->>M: 409 RECORDING_ACTIVE
  else spreman
    API-->>M: 200 {manifest, duration_s, name}
    M-->>UI: otvori PlaybackScreen
    UI->>PL: load(http://127.0.0.1:8091/media/playback/{id}/manifest.mpd, 0)
    PL->>LMS: GET /media/playback/{id}/manifest.mpd
    LMS->>PVR: playbackManifest(id) (statički Multi-Period MPD)
    LMS-->>PL: 200 MPD + p00x/init-{video,audio}.mp4

    loop svaki traženi segment (period p00x, localIndex)
      PL->>LMS: GET /media/playback/{id}/p00x/{video,audio}/NNNNNN.m4s
      LMS->>PVR: playbackSegment(id, p00x, track, localIndex)
      PVR->>STO: files::readFile(enkriptovani .m4s)
      PVR->>CRY: decryptRecordingSegment(id, globalIndex, data)
      CRY->>STO: readFile(sys_mem/keys/{id}.keys.json)
      alt OK (ključ validan i moof/mdat prepoznat)
        CRY-->>PVR: DecryptStatus::Ok (dešifrovano u RAM-u)
        PVR-->>LMS: {200, plain fMP4}
        LMS-->>PL: 200 segment
      else .keys.json ili opseg nedostaje
        CRY-->>PVR: ERR_KEY_MISSING
        PVR-)API: EventBus KEY_ERROR {recording_id, code="ERR_KEY_MISSING"} (1× po sesiji)
        LMS-->>PL: 403 Forbidden
        API-)UI: SSE KEY_ERROR → PlaybackScreen.showKeyError() (player.unload)
      else JSON oštećen ili moof/mdat ne prolazi
        CRY-->>PVR: ERR_KEY_INVALID
        PVR-)API: EventBus KEY_ERROR {recording_id, code="ERR_KEY_INVALID"}
        LMS-->>PL: 403 Forbidden
        API-)UI: SSE KEY_ERROR → ista poruka greške korisniku
      end
    end
  end

  K->>UI: ← ili → (ponavljanje na 250 ms pri držanju)
  UI->>PL: video.currentTime = t ∓ 5 s
  PL->>LMS: GET segment koji sadrži ciljnu poziciju (GOP 2 s)
  K->>UI: ESC (ili kraj snimka ended)
  UI->>PL: unload() → app.resumeLive()
  UI-->>UI: povratak u RecordingsScreen (pozicija se ne pamti)
```

Slika za slajd: [`diagrams/seq_SEQ-5.png`](./diagrams/seq_SEQ-5.png) ([`.svg`](./diagrams/seq_SEQ-5.svg)).

---

## 9. SEQ-6 — Zakazano snimanje i produženje *(proširenje)*

Validacija svih `5` pravila pri dodavanju (`POST /api/schedule`, uključujući datume preko ponoći), sekundni nadzor u `Reminder::run()`, podsetnik `60 s` pre početka (`SCHEDULE_REMINDER` + `POST /api/schedule/{id}/decision`), razrešenje sukoba sa ručnim snimanjem, podsetnik `60 s` pre kraja (`SCHEDULE_END_REMINDER`) ili ručno iz liste (`● snima se`) za produženje (`POST /api/schedule/{id}/extend`) i evidencija propuštenog termina.

Sledljivost: `UC-05`; `REQ-62`–`71`; `TR-SW-34`, `TR-SW-35`, `TR-SW-42`, `TR-SW-46`; `TC-43`–`47`, `TC-55`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI Settings / Dijalozi
  participant M as UI Model
  participant API as MW WebControlApi
  participant REM as MW Reminder
  participant REC as MW Receiver
  participant PVR as MW PvrControl
  participant STO as PAL StoragePal

  K->>UI: Settings → Recordings → Zakaži snimanje, ENTER
  UI->>M: scheduleAdd({channel_id, start, end, name, location})
  M->>API: POST /api/schedule
  API->>REM: add(owner, channel, start, end, name, location)
  REM->>STO: resolveInternalPath(location) + freeMegabytes() ≥ 500 MB
  REM->>REM: provera formata, start > now, end > start, nema preklapanja
  alt svih 5 pravila ispunjeno
    REM->>STO: atomicWrite(state/schedule.json)
    API-->>M: 201 {schedule_item}
  else neko pravilo prekršeno
    API-->>M: 400 SCHEDULE_INVALID {reason}
  end

  loop Reminder::run() svake 1 s
    alt vlasnik prijavljen i now >= start - 60 s
      REM-)API: EventBus SCHEDULE_REMINDER {schedule_id, seconds_left}
      API-)UI: SSE SCHEDULE_REMINDER → prikaži ReminderDialog preko svih ekrana
      alt korisnik izabere "Pređi" (POST /api/schedule/{id}/decision {action:"switch"})
        UI->>API: POST /api/schedule/{id}/decision {"action":"switch"}
        API->>REM: decide(id, owner, "switch")
        REM->>REC: startScheduled(item)
      else korisnik izabere "Otkaži" ili ESC
        UI->>API: POST /api/schedule/{id}/decision {"action":"cancel"}
        API->>REM: cancel(id, owner) → state="cancelled", atomicWrite()
      else isteklo 60 s i now >= start (bez odgovora)
        REM->>REC: startScheduled(item)
      end
      opt startScheduled(item) pokrenut
        opt ručno snimanje u toku
          REC->>PVR: stop("schedule") (čuva prethodni ručni snimak)
        end
        REC->>REC: LiveReceiver::zap(ch, 0) + Setup::updateSettings(last_channel)
        REC->>PVR: start(owner, ch, program, location, name)
        opt Produženje tokom snimanja ili 60 s pre kraja (REQ-65)
          alt 60 s pre kraja (ako nije ručno zaustavljen)
            REM-)API: EventBus SCHEDULE_END_REMINDER {end, seconds_left 60}
            API-)UI: SSE SCHEDULE_END_REMINDER → ExtendDialog (+15/+30/+60 ili HH:MM)
          else Ručno iz Zakazana snimanja (● snima se → ENTER)
            K->>UI: izabere ● snima se → ExtendDialog (manual)
          end
          opt korisnik potvrdi produženje (ENTER)
            UI->>M: scheduleExtend(id, end)
            M->>API: POST /api/schedule/{id}/extend {end}
            API->>REM: extend(id, owner, end)
            alt nema preklapanja i active
              REM->>STO: novi end, endReminded=false, atomicWrite()
              API-->>M: 200 ažuriran termin (ponavlja 60 s podsetnik)
            else preklapanje ili već završeno
              API-->>M: 400 SCHEDULE_INVALID / 409 NOT_RECORDING
            end
          end
        end
        Note over REM: kada now >= end (eventualno produženi)
        REM->>REC: stopScheduled(item)
        opt activeRecordingId() == scheduledRecordingId_ (nije ručno prekinut na R, A-48)
          REC->>PVR: stop("schedule_end")
        end
      end
    else vlasnik nije prijavljen ili je uređaj bio ugašen
      REM->>STO: state="missed", atomicWrite(schedule.json)
      Note over API,M: pri sledećem GET /api/session → missed_schedules (jednokratno obaveštenje)
    end
  end
```

Slika za slajd: [`diagrams/seq_SEQ-6.png`](./diagrams/seq_SEQ-6.png) ([`.svg`](./diagrams/seq_SEQ-6.svg)).

---

## 10. SEQ-7 — Osvežavanje liste kanala tokom rada (`yt_dl.py` + `CHANNELS_UPDATED`)

Operater dodaje kanal alatom `scripts/yt_dl.py` (koji generiše poravnatu ABR lestvicu `v1080–v360`, `TR-SW-47`); head-end ga učitava preko `POST /admin/reload` bez prekida postojećih kanala i ključeva, a `Receiver::refreshChannels()` osvežava `ServiceControl`, `channels_cache.json`, `EpgControl` i emituje SSE `CHANNELS_UPDATED` ka UI-ju.

Sledljivost: `UC-09`; `REQ-72`; `TR-SW-04`, `TR-SW-07`, `TR-SW-14`, `TR-SW-31`, `TR-SW-47`; `TC-51`.

```mermaid
sequenceDiagram
  autonumber
  actor O as Operater head-end-a
  participant YT as Alat yt_dl.py
  participant HE as Head-end (headend.py)
  participant API as MW WebControlApi
  participant REC as MW Receiver
  participant MODS as ServiceControl / EpgControl / Setup
  participant M as UI Model
  participant UI as UI App / Screens

  O->>YT: yt_dl.py --url IZVOR --name NAZIV
  YT->>YT: yt-dlp + FFmpeg ABR lestvica v1080–v360 (GOP 2 s) + AAC 48 kHz
  YT->>HE: atomično upiši headend/media/chN + channels.json
  YT->>HE: POST /admin/reload
  HE-->>YT: 200 {reloaded=true, channels, missing} (postojeći ključevi nepromenjeni)
  YT->>API: POST /api/channels/refresh
  API->>REC: refreshChannels()
  REC->>HE: GET /api/v1/services (Bearer token)
  HE-->>REC: 200 {channels (sa novim kanalom)}
  REC->>MODS: setChannels() + saveChannelCache() + epg_.refreshNow()
  REC-)API: EventBus CHANNELS_UPDATED {channels, from_cache=false}
  API-)M: SSE CHANNELS_UPDATED
  M-->>UI: ažuriraj state.channels, zadrži aktivni kanal i snimanje
  API-->>YT: 200 {channels, from_cache}
  opt prijemnik ugašen ili niko nije prijavljen (401)
    Note over YT,API: kanal ostaje na head-end-u i pojavljuje se pri sledećem GET /api/channels
  end
  Note over HE,UI: zap na novi kanal i snimanje nastavljaju kao SEQ-2 i SEQ-4
```

Slika za slajd: [`diagrams/seq_SEQ-7.png`](./diagrams/seq_SEQ-7.png) ([`.svg`](./diagrams/seq_SEQ-7.svg)).

---

## 11. SEQ-8 — Adaptive streaming (ABR): pad, oporavak kvaliteta i ručna granica

Kvalitet bira centralizovani `AbrController` u C++ middleware-u (Shaka čita sa `127.0.0.1:8091` pa ima `abr.enabled = false`): meri brzinu preuzimanja svakog segmenta sa head-end-a (`2,5 s` timeout za video iznad najnižeg nivoa), pri padu zbog mreže odmah obara nivo, emituje `QUALITY_CHANGED (network)` i aktivira donje obaveštenje na `3000 ms`, dok PVR po potrebi otvara nov `Period`. Oporavak je oprezan (`3` uzastopna stabilna segmenta, bez obaveštenja), a izbor iz `Settings → Video → Kvalitet slike` postavlja gornju granicu (`capHeight`).

Sledljivost: `UC-02` A-Q1–A-Q3, `UC-08`; `REQ-14`, `REQ-55`, `REQ-73`–`REQ-76`; `TR-SW-40`, `TR-SW-47`–`TR-SW-50`; `TC-40`, `TC-52`–`TC-54`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI (LiveScreen + Player abr=off)
  participant M as UI Model
  participant API as MW API (:8090 / :8091)
  participant RX as MW LiveReceiver + AbrController
  participant PVR as MW PvrControl
  participant HE as Head-end (LinkShaper)

  RX->>HE: GET /live/ch/v1080/n.m4s
  HE-->>RX: 200 segment (EWMA merenje bajtovi/vreme)
  Note over HE: Mreža slabi (demo POST /admin/bandwidth)
  RX->>HE: GET /live/ch/v1080/n+1.m4s (timeout 2,5 s)
  HE--xRX: istek 2,5 s (delimično preuzeti bajtovi = uzorak)
  Note over RX: AbrController::choose() → hitan pad na v360
  RX-)API: EventBus QUALITY_CHANGED {height 360, auto true, reason "network"}
  API-)M: SSE QUALITY_CHANGED
  M-->>UI: Player.setVideoHeight(360) → selectVariantTrack(false)
  Note over UI: Banner "360p · Auto" + donje obaveštenje 3000 ms
  RX->>HE: GET /live/ch/v360/n+1.m4s
  HE-->>RX: 200 segment v360
  UI->>API: GET :8091 /media/live/ch/v1080/n+1.m4s (preostali zahtev)
  API-->>UI: 404 → plejer odmah preuzima v360/n+1.m4s (200)
  opt Snimanje u toku
    RX-)PVR: onLiveSegment(v360)
    Note over PVR: Otvara nov Period p00x (init-video 360p, rep/w/h/bitrate)
  end
  Note over HE: Mreža se oporavlja
  loop 3 uzastopna brza segmenta (procena ≥ 1,3× sledećeg nivoa)
    RX->>HE: GET /live/ch/v360/k.m4s
    HE-->>RX: 200 brz segment
  end
  RX-)API: SSE QUALITY_CHANGED {v540, reason "recovered"} (bez obaveštenja)
  K->>UI: Settings → Video → Kvalitet slike → 720p
  UI->>API: PUT /api/settings {"video":{"quality":"720"}}
  API->>RX: Receiver::applyQualitySetting → AbrController::setCapHeight(720)
  RX-)API: SSE QUALITY_CHANGED {label, reason "manual"} (uklj. Auto/ručno na istom nivou)
```

Slika za slajd: [`diagrams/seq_SEQ-8.png`](./diagrams/seq_SEQ-8.png) ([`.svg`](./diagrams/seq_SEQ-8.svg)).

---

## 12. ST-1 — Stanja aplikacije (`Router` stek, ekrani i tasteri)

Stek ruter (`router.js`) šalje tastere isključivo gornjem ekranu (`ESC` zatvara tačno jedan nivo). `SCHEDULE_REMINDER` otvara `ReminderDialog`, a `SCHEDULE_END_REMINDER` otvara `ExtendDialog` iznad aktivnog stanja, dok je iz `Neispravna_sesija` dozvoljen pristup podešavanjima (`S`) za odjavu i snimcima (`P`) za offline reprodukciju (`live.js`).

Sledljivost: `REQ-01`–`22`, `REQ-33`–`71`, `REQ-74`, `REQ-75`; `TR-SW-36`–`43`, `TR-SW-46`, `TR-SW-49`.

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Provera_sesije
  Provera_sesije --> Login : logged_in = false
  Provera_sesije --> LiveTV : token važi
  Provera_sesije --> Neispravna_sesija : session_invalid = true
  Neispravna_sesija --> Settings : S (Log Out)
  Neispravna_sesija --> Lista_snimaka : P
  Login --> LiveTV : ENTER (200)
  Login --> Login : 400/401/503

  state LiveTV {
    direction LR
    [*] --> Gledanje
    Gledanje --> No_Signal : SIGNAL_LOST
    No_Signal --> Gledanje : SIGNAL_RESTORED
  }

  LiveTV --> Lista_kanala : L
  Lista_kanala --> LiveTV : ENTER / ESC / L
  LiveTV --> EPG_grid : G
  EPG_grid --> LiveTV : ENTER / ESC / G

  LiveTV --> Dijalog_cuvanja : REC stopped (user)
  Dijalog_cuvanja --> LiveTV : Save / ESC
  Dijalog_cuvanja --> Potvrda_odbacivanja : Odustani
  Potvrda_odbacivanja --> Dijalog_cuvanja : ESC
  Potvrda_odbacivanja --> LiveTV : ENTER (DELETE)

  LiveTV --> Settings : S
  state Settings {
    direction LR
    [*] --> Kategorije
    Kategorije --> Video : → / ENTER (Kvalitet slike)
    Video --> Kategorije : ESC
    Kategorije --> Audio : → / ENTER
    Audio --> Kategorije : ESC
    Kategorije --> Recordings_kat : → / ENTER
    Recordings_kat --> Kategorije : ESC
    Kategorije --> Potvrda_odjave : Log Out
    Potvrda_odjave --> Kategorije : ESC
    Recordings_kat --> Zakazi_termin : Zakaži
    Zakazi_termin --> Recordings_kat : ENTER / ESC
    Recordings_kat --> Zakazana_lista : Termini
    Zakazana_lista --> Recordings_kat : ESC
    Zakazana_lista --> Extend_dijalog : ENTER (snima se)
    Extend_dijalog --> Zakazana_lista : ENTER / ESC
  }
  Settings --> LiveTV : ESC / S (Kategorije)
  Potvrda_odjave --> Login : ENTER (logout)
  Recordings_kat --> Lista_snimaka : Lista snimaka

  LiveTV --> Lista_snimaka : P
  Lista_snimaka --> LiveTV : ESC
  Lista_snimaka --> Drop_down : ENTER
  Drop_down --> Lista_snimaka : ESC
  Drop_down --> Reprodukcija : Play
  Drop_down --> Copy_dijalog : Copy
  Drop_down --> Cut_dijalog : Cut
  Drop_down --> Potvrda_brisanja : Delete
  Copy_dijalog --> Lista_snimaka : ENTER / ESC
  Cut_dijalog --> Lista_snimaka : ENTER / ESC
  Potvrda_brisanja --> Lista_snimaka : ENTER / ESC

  state Reprodukcija {
    direction LR
    [*] --> Pusta
    Pusta --> Pauza : SPACE
    Pauza --> Pusta : SPACE
    Pusta --> Greska_kljuca : KEY_ERROR
  }
  Reprodukcija --> Lista_snimaka : ESC / ended

  note right of LiveTV
    Gledanje: ↑ ↓ · cifre · + - · M · I · R · SPACE
    QUALITY_CHANGED: banner + 3 s donje obaveštenje
    No Signal: ↑ ↓ · cifre · + - · M · S · P
    SCHEDULE_REMINDER otvara ReminderDialog iznad svega
    SCHEDULE_END_REMINDER otvara ExtendDialog iznad svega
  end note
  note right of Reprodukcija
    ← → (±5 s, 250 ms) · + - · M rade u Pusta i Pauza
  end note
```

Slika za slajd: [`diagrams/state_ST-1.png`](./diagrams/state_ST-1.png) ([`.svg`](./diagrams/state_ST-1.svg)).

---

## 13. ST-2 — Stanja snimanja (`PvrControl::RecState`)

Usklađeno sa `enum class RecState { Idle, Recording, Paused, NoSignal }` u `middleware/src/mw/pvr_control.h` i prelazima `onSignalLost()`, `onSignalRestored()`, `pause()`, `resume()` i `finishRecording()`.

Sledljivost: `REQ-26`–`35`, `REQ-46`, `REQ-68`–`70`, `REQ-76`; `TR-SW-15`–`22`, `TR-SW-35`, `TR-SW-42`, `TR-SW-50`.

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Idle
  Idle --> Aktivno_snimanje : start()

  state Aktivno_snimanje {
    direction LR
    [*] --> Recording
    Recording --> Paused : pause() [SPACE]
    Paused --> Recording : resume() [SPACE, p00x]
    Recording --> NoSignal : onSignalLost()
    NoSignal --> Recording : onSignalRestored() [p00x]
    NoSignal --> Paused : pause() [SPACE]
  }

  Aktivno_snimanje --> Idle : finishRecording()

  note right of Aktivno_snimanje
    U Recording: promena kanala, ABR kvaliteta ili key_id otvara novi Period/unos.
    U NoSignal: slateLoop() na 2 s piše SIGNAL LOST (key_id=0).
    U Paused: onLiveSegment() odbacuje segmente.
  end note
  note left of Idle
    start() (R / zakazani) zahteva ≥500 MB (inače 507, zauzet → 409).
    Pri reason="user" UI otvara SaveDialog:
    sačuvaj (POST save), ESC (ostaje podrazumevano)
    ili Odustani + potvrda (DELETE snimak i keys.json).
  end note
```

Slika za slajd: [`diagrams/state_ST-2.png`](./diagrams/state_ST-2.png) ([`.svg`](./diagrams/state_ST-2.svg)).

---

## 14. ST-3 — Stanja Live signala (`LiveReceiver::LiveState`)

Usklađeno sa `enum class LiveState { Idle, Starting, Playing, NoSignalNetwork, NoSignalWrongKey }` u `middleware/src/mw/live_receiver.h`. `LiveReceiver` se ne zaustavlja pri reprodukciji snimka (`Play`), jer snimanje može teći u pozadini (`Q-66`), već isključivo pri odjavi (`Receiver::logout()` → `live_.stop()`).

Sledljivost: `REQ-03`–`07`, `REQ-28`, `REQ-45`, `REQ-46`, `REQ-73`–`75`; `TR-SW-06`–`12`, `TR-SW-48`, `TR-SW-49`.

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Idle
  Idle --> Aktivna_sesija : zap()

  state Aktivna_sesija {
    direction LR
    [*] --> Starting
    Starting --> Playing : segment OK
    Starting --> NoSignalNetwork : bez signala > 5 s
    Starting --> NoSignalWrongKey : moof/mdat greška
    Playing --> NoSignalNetwork : mreža > 5 s
    NoSignalNetwork --> Playing : retry 0,5 s OK
    Playing --> NoSignalWrongKey : ključ greška
    NoSignalWrongKey --> Playing : key 2 s OK
    NoSignalNetwork --> Starting : zap()
    NoSignalWrongKey --> Starting : zap()
    Playing --> Starting : zap()
  }

  Aktivna_sesija --> Idle : Log Out

  note right of Aktivna_sesija
    Starting → Playing emituje ZAP_READY {manifest, quality}.
    U Playing: AbrController menja {rep} (QUALITY_CHANGED) bez prekida toka.
    Playing → NoSignal* emituje SIGNAL_LOST, povratak SIGNAL_RESTORED {quality}.
    Svaki zap() gasi staru Session.running zastavicu i briše ključeve.
  end note
```

Slika za slajd: [`diagrams/state_ST-3.png`](./diagrams/state_ST-3.png) ([`.svg`](./diagrams/state_ST-3.svg)).

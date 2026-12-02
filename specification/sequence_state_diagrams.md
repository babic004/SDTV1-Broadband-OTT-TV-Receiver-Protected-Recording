# Grupa 7 — O03 — Broadband OTT TV prijemnik: Zaštićeno snimanje

**Dokument:** UML sekvencijalni dijagrami i dijagrami stanja (*Specifikacija dizajna, Faza 5*)  
**Oznaka projekta:** O03 | **Grupa:** G7 (Grupa 7)  
**Članovi tima:** Obradović Duško (RA 40/2023), Stevanović Siniša (RA 58/2023), Babić Nikola (RA 94/2023)  
**Datum:** 02.12.2026. | **Verzija:** 1.4

---

## 1. Svrha i konvencije

Dokument zatvara Fazu 5 (dizajn) pre implementacije. Predavanja 5–7 traže sekvence „na nivou API poziva” za middleware i aplikaciju, a instrukcije dijagram stanja za operacije koje zavise od stanja. Uz [architecture_design.md](./architecture_design.md) (blok dijagram) i [dataflow_signal_path.md](./dataflow_signal_path.md) (putanje signala), ovim su pokrivene sve četiri vrste dijagrama.

* **Učesnici i pozivi** su isti kao u [interfaces.md](./interfaces.md): REST rute (`/api/…`), SSE događaji, head-end API (`/api/v1/…`, `/live/…`) i PAL interfejsi (`I_SystemCryptoPAL`, `I_StoragePAL`). Prefiks u nazivu učesnika označava sloj: **UI** = aplikacija, **MW** = middleware, **PAL** = glue/platforma.
* Puna strelica = poziv; isprekidana = odgovor; strelica sa otvorenim vrhom = asinhrono (događaj, SSE).
* Izvori su u folderu [`diagrams/`](./diagrams/) (`seq_SEQ-n.md`, `state_ST-n.md`), uz `.png` i `.svg` za slajdove.

| ID | Dijagram | Sledljivost |
| :--- | :--- | :--- |
| SEQ-1 | Pokretanje, prijava, lista kanala i EPG | `UC-01`; `REQ-01`, `REQ-02`, `REQ-03`, `REQ-07`; `TR-SW-01`–`TR-SW-03`, `TR-SW-09` |
| SEQ-2 | Promena kanala: debounce, otkazivanje, ključ i pokretanje Live-a | `UC-02`; `REQ-03`, `REQ-08`, `REQ-09`, `REQ-13`; `TR-SW-05`–`TR-SW-08`, `TR-SW-25` |
| SEQ-3 | Rotacija ključa, prekid mreže i pogrešan ključ | `UC-01` A3; `REQ-04`, `REQ-06`; `TR-SW-07`, `TR-SW-09`, `TR-SW-13`; `TC-04`, `TC-06`, `TC-49` |
| SEQ-4 | Ručno zaštićeno snimanje: start, pauza, promena kanala, stop i čuvanje | `UC-04`; `REQ-20`–`REQ-27`; `TR-SW-10`–`TR-SW-15`, `TR-SW-19`, `TR-SW-23`; `TC-20`–`TC-27`, `TC-50` |
| SEQ-5 | Lista i reprodukcija snimka sa tri scenarija ključa | `UC-06`; `REQ-28`–`REQ-33`; `TR-SW-16`–`TR-SW-18`; `TC-28`–`TC-33` |
| SEQ-6 | Zakazano snimanje (proširenje) | `UC-05`; `REQ-43`–`REQ-47`, `REQ-50`; `TR-SW-28`; `TC-43`–`TC-47`, `TC-55` |
| SEQ-8 | Adaptive streaming: pad i oporavak kvaliteta, ručni izbor (proširenje) | `UC-02` A-Q1–A-Q3, `UC-08`; `REQ-14`, `REQ-40`, `REQ-49`; `TR-SW-13`, `TR-SW-30`; `TC-52`–`TC-54` |
| SEQ-7 | Dodavanje kanala tokom rada (proširenje) | `UC-09`; `REQ-48`; `TR-SW-24`, `TR-SW-29`; `TC-51` |
| ST-1 | Stanja aplikacije (ekrani i tasteri) | `REQ-19` i svi UI zahtevi; `TR-SW-26` |
| ST-2 | Stanja snimanja (PVR Control) | `REQ-20`–`REQ-26`; `TR-SW-10`–`TR-SW-15`, `TR-SW-23` |
| ST-3 | Stanja Live signala (Player & Route Manager) | `REQ-03`–`REQ-06`; `TR-SW-06`, `TR-SW-07`, `TR-SW-09` |

---

## 2. SEQ-1 — Pokretanje, prijava, lista kanala i EPG

Prva prijava i automatska prijava sa sačuvanim tokenom; tri ishoda `GET SERVICES` (uspeh, `401`, bez mreže uz keš liste od 30 min). EPG se preuzima asinhrono, za sve kanale i 24 h.

Sledljivost: `UC-01`; `REQ-01`, `REQ-02`, `REQ-03`, `REQ-07`; `TR-SW-01`–`TR-SW-03`, `TR-SW-09`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI Presenter
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant SET as MW Setup
  participant OC as MW I_OttMiddlewareClient
  participant SC as MW Service Control
  participant EPG as MW EPG Control
  participant STO as PAL I_StoragePAL
  participant HE as Head-end

  P->>M: init()
  M->>API: GET /api/session
  API->>SET: loadSession()
  SET->>STO: read(state/session.token)
  alt token ne postoji
    STO-->>SET: ENOENT
    API-->>M: 200 logged_in=false
    M-->>P: prikaži Login ekran
    K->>P: korisničko ime + lozinka, ENTER
    P->>M: login(u, p)
    M->>API: POST /api/auth/login {username, password}
    API->>SET: login(u, p)
    SET->>OC: login(u, p)
    OC->>HE: POST /api/v1/auth/login
    alt ispravni podaci
      HE-->>OC: 200 {token}
      OC-->>SET: token
      SET->>STO: atomicWrite(session.token, 0600)
    else pogrešni podaci
      HE-->>OC: 401 INVALID_CREDENTIALS
      API-->>M: 401
      M-->>P: "Pogrešni podaci, pokušajte ponovo"
    else nema odgovora 5 s
      OC-->>SET: timeout
      API-->>M: 503 NO_SIGNAL
      M-->>P: "No Signal"
    end
  else token postoji
    STO-->>SET: token
  end
  SET->>OC: getServices(token)
  OC->>HE: GET /api/v1/services (Bearer token)
  alt 200
    HE-->>OC: {channels}
    OC-->>SC: setChannelList(channels)
    SC->>STO: atomicWrite(channels_cache.json)
    SC-)EPG: refresh()
    EPG-)OC: getEpg()
    OC-)HE: GET /api/v1/epg (svi kanali, 24 h)
    API-->>M: 200 {user, online=true}
  else 401 (nevažeći sačuvani token)
    API-->>M: 401
    M-->>P: "Neispravni login podaci"
  else mreža nedostupna
    SC->>STO: read(channels_cache.json) — važi 30 min
    API-->>M: 200 {user, online=false}
    M-->>P: Live TV "No Signal", snimci dostupni offline
  end
  M->>API: GET /api/settings
  API-->>M: {last_channel, volume, mute}
  M->>API: POST /api/zap {request_id, channel_id=last_channel}
  Note over M,API: nastavak: SEQ-2
```

Slika za slajd: [`diagrams/seq_SEQ-1.png`](./diagrams/seq_SEQ-1.png)

## 3. SEQ-2 — Promena kanala: debounce, otkazivanje, ključ i pokretanje Live-a

UI odmah ažurira OSD, a `POST /api/zap` šalje tek posle 500 ms tišine. `request_id` otkazuje starije zahteve. Ključ se uvek ponovo traži (nema keširanja između kanala). `Stream RX` je *Producer*, dekripcija je *Consumer*; Shaka Player dobija samo lokalni MPD.

Sledljivost: `UC-02`; `REQ-03`, `REQ-08`, `REQ-09`, `REQ-13`; `TR-SW-05`–`TR-SW-08`, `TR-SW-25`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI ZapperPresenter
  participant M as UI Model
  participant SH as Shaka Player MSE
  participant API as MW I_WebControlAPI
  participant SC as MW Service Control
  participant PRM as MW Player and Route Mgr
  participant OC as MW I_OttMiddlewareClient
  participant RX as MW Stream RX
  participant CRY as PAL I_SystemCryptoPAL
  participant LMS as MW I_LocalMediaStream
  participant HE as Head-end

  K->>P: ↑ (kanal 2)
  P->>P: OSD broj i naziv, start tajmer 500 ms
  K->>P: ↑ (kanal 3) pre isteka 500 ms
  P->>P: OSD ažuriran, tajmer ponovo 500 ms
  Note over P: istekao debounce 500 ms
  P->>M: zap(ch3)
  M->>M: request_id = 3
  M->>API: POST /api/zap {request_id 3, channel_id ch3}
  API->>SC: changeChannel(ch3, 3)
  SC->>SC: otkaži zahteve sa request_id manjim od 3
  API-->>M: 202 {request_id 3}
  SC->>PRM: startLive(ch3)
  PRM->>RX: stop()
  PRM->>CRY: clearLiveKeys()
  alt kriptovan kanal (CH1–CH3)
    PRM->>OC: getChannelKey(ch3)
    OC->>HE: GET /api/v1/channels/ch3/key
    HE-->>OC: {current, next}
    OC-->>PRM: ključevi (hex)
    PRM->>CRY: setLiveKeys(current, next)
  else CH4 nekriptovan
    PRM->>PRM: pass-through, bez ključa
  end
  PRM->>RX: start(/live/ch3/manifest.mpd)
  RX->>HE: GET manifest.mpd
  HE-->>RX: dinamički MPD
  RX->>LMS: publishMpd(ch3, BaseURL = 127.0.0.1:8091)
  loop svaki segment (2 s, 3 unapred)
    RX->>HE: GET /live/ch3/video/n.m4s i audio/n.m4s
    HE-->>RX: segment + X-Key-Id
    RX->>CRY: decryptLive(segment, key_id)
    CRY-->>RX: dešifrovan fMP4, moof/mdat OK
    RX->>LMS: put(ch3, n, segment)
  end
  PRM-)API: event ZAP_READY {request_id 3, manifest}
  API-)M: SSE ZAP_READY
  M->>M: request_id 3 je najnoviji
  M->>SH: load(http://127.0.0.1:8091/media/live/ch3/manifest.mpd)
  SH->>LMS: GET manifest i segmenti
  LMS-->>SH: dešifrovani segmenti
  SH-->>K: slika i zvuk
  M->>API: GET /api/epg?channel_id=ch3
  API-->>M: {now, next}
  M-->>P: Info Banner 5 s
```

Slika za slajd: [`diagrams/seq_SEQ-2.png`](./diagrams/seq_SEQ-2.png)

## 4. SEQ-3 — Rotacija ključa, prekid mreže i pogrešan ključ

**A:** rotacija bez čekanja (keširani sledeći ključ). **B:** prekid mreže — „No Signal” posle 5 s, pokušaj na 0,5 s, povratak na live. **C:** pogrešan ključ — provera `moof`/`mdat`, „No Signal”, ponovni `GET CHANNEL KEY` na 2 s. Tokom snimanja se u oba slučaja upisuje „SIGNAL LOST” sa `key_id = 0`.

Sledljivost: `UC-01` A3; `REQ-04`, `REQ-06`; `TR-SW-07`, `TR-SW-09`, `TR-SW-13`; `TC-04`, `TC-06`, `TC-49`.

```mermaid
sequenceDiagram
  autonumber
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant PRM as MW Player and Route Mgr
  participant RX as MW Stream RX
  participant CRY as PAL I_SystemCryptoPAL
  participant PVR as MW PVR Control
  participant OC as MW I_OttMiddlewareClient
  participant HE as Head-end

  rect rgba(219,234,254,0.5)
  Note over RX,HE: A — redovna rotacija ključa (svakih 16 s)
  HE-->>RX: segment n, X-Key-Id = next.key_id
  RX->>PRM: keyChanged(next.key_id)
  PRM->>CRY: promote(next) — odmah, bez čekanja
  RX->>CRY: decryptLive(segment) OK
  opt snimanje aktivno
    PRM-)PVR: keyChanged(channel, key)
  end
  PRM-)OC: getChannelKey(ch) — novi sledeći ključ
  OC->>HE: GET /api/v1/channels/ch/key
  HE-->>OC: {current, next}
  OC-->>PRM: setLiveKeys(current, next)
  end

  rect rgba(254,226,226,0.5)
  Note over RX,HE: B — prekid mreže (npr. POST /admin/outage)
  RX->>HE: GET segment
  HE-->>RX: 503 / nema odgovora
  Note over RX: nema validnog segmenta duže od 5 s
  RX->>PRM: signalLost(network)
  PRM-)API: SIGNAL_LOST {reason network}
  API-)M: SSE SIGNAL_LOST, prikaži "No Signal"
  opt snimanje aktivno
    PRM-)PVR: signalLost()
    PVR->>PVR: upisuje SIGNAL LOST segmente, key_id 0
  end
  loop na svakih 0,5 s
    RX->>HE: GET manifest.mpd
    HE-->>RX: 503
  end
  HE-->>RX: 200 MPD (mreža vraćena)
  RX->>HE: GET poslednji (live) segment
  HE-->>RX: segment, X-Key-Id
  alt key_id nije trenutni ni sledeći
    PRM->>OC: getChannelKey(ch)
    OC->>HE: GET /api/v1/channels/ch/key
    HE-->>OC: {current, next}
    OC-->>PRM: ključevi
  end
  RX->>CRY: decryptLive(segment)
  CRY-->>RX: OK, moof/mdat prepoznat
  Note over RX: stariji nedešifrovani segmenti se preskaču, signal ide live
  PRM-)API: SIGNAL_RESTORED
  API-)M: SSE SIGNAL_RESTORED, ukloni "No Signal"
  opt snimanje aktivno
    PRM-)PVR: signalRestored(key)
    PVR->>CRY: appendKeyEntry(novi opseg)
  end
  end

  rect rgba(254,243,199,0.5)
  Note over RX,HE: C — pogrešan ključ (POST /admin/corrupt-key)
  OC->>HE: GET /api/v1/channels/ch/key
  HE-->>OC: pokvareni current i next
  RX->>CRY: decryptLive(segment)
  CRY-->>RX: moof/mdat NIJE prepoznat
  PRM-)API: SIGNAL_LOST {reason wrong_key}
  API-)M: SSE SIGNAL_LOST, prikaži "No Signal"
  Note over PVR: snimanje: SIGNAL LOST segmenti, key_id 0, pogrešan ključ se ne upisuje
  loop na svakih 2 s
    PRM->>OC: getChannelKey(ch)
    OC->>HE: GET /api/v1/channels/ch/key
  end
  HE-->>OC: ispravni ključevi (opcija isključena)
  RX->>CRY: decryptLive(segment) OK
  PRM-)API: SIGNAL_RESTORED
  API-)M: SSE SIGNAL_RESTORED
  end
```

Slika za slajd: [`diagrams/seq_SEQ-3.png`](./diagrams/seq_SEQ-3.png)

## 5. SEQ-4 — Ručno zaštićeno snimanje: start, pauza, promena kanala, stop i čuvanje

`R` odmah pokreće snimanje u podrazumevani direktorijum. Segmenti se upisuju enkriptovani uz `fsync`; CH4 se šifruje lokalno (`key_id < 0`). Pauza, promena kanala i nastavak otvaraju novi Period. Dijalog za naziv se otvara tek pri zaustavljanju; iz njega se snimak može i odbaciti (`Odustani` + potvrda = isto brisanje kao `Delete`).

Sledljivost: `UC-04`; `REQ-20`–`REQ-27`; `TR-SW-10`–`TR-SW-15`, `TR-SW-19`, `TR-SW-23`; `TC-20`–`TC-27`, `TC-50`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI Presenter
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant PVR as MW PVR Control i Writer
  participant RX as MW Stream RX
  participant CRY as PAL I_SystemCryptoPAL
  participant STO as PAL I_StoragePAL

  K->>P: R
  P->>M: recordStart()
  M->>API: POST /api/record/start {request_id}
  API->>PVR: start(channel, owner)
  PVR->>STO: freeBytes()
  alt manje od 500 MB
    API-->>M: 507 LOW_SPACE
    M-->>P: poruka o prostoru
  else dovoljno prostora
    PVR->>STO: mkdir(recordings/YYYY:MM:DD_HH:MM_Kanal/p000)
    PVR->>CRY: createKeyTable(recording_id, owner)
    PVR->>RX: attachPvrQueue()
    API-->>M: 202
    PVR-)API: REC_STATUS recording
    API-)M: SSE REC_STATUS, prikaži ● REC
  end
  loop svaki segment
    RX->>PVR: pvrQueue.push(enkriptovan segment, key_id)
    alt kriptovan kanal
      PVR->>STO: appendDurable(segment) + fsync
    else CH4 nekriptovan
      PVR->>CRY: encryptLocal(segment, lokalni ključ, key_id manji od 0)
      PVR->>STO: appendDurable(segment) + fsync
    end
    opt promena key_id
      PVR->>CRY: closeKeyEntry() + appendKeyEntry(channel, key_id, key_hex)
    end
    PVR->>STO: freeBytes()
    opt manje od 500 MB
      PVR->>PVR: stop() — automatski
      PVR-)API: REC_DISK_LOW
    end
  end
  K->>P: SPACE
  M->>API: POST /api/record/pause
  PVR->>PVR: odbacuje segmente, ⏸ PAUZA
  K->>P: SPACE
  M->>API: POST /api/record/resume
  PVR->>STO: mkdir(novi Period p001)
  PVR->>CRY: appendKeyEntry(...) — CH4 dobija novi lokalni ključ
  K->>P: ↓ promena kanala (SEQ-2)
  PVR->>STO: mkdir(novi Period p002)
  PVR->>CRY: closeKeyEntry() + appendKeyEntry(novi kanal)
  K->>P: R
  M->>API: POST /api/record/stop
  PVR->>RX: detachPvrQueue()
  PVR->>CRY: closeKeyEntry()
  PVR->>STO: atomicWrite(recording.json)
  PVR-)API: REC_STATUS stopped
  API-)M: SSE REC_STATUS stopped
  M-->>P: dijalog za naziv i lokaciju
  alt ENTER ili Sačuvaj
    K->>P: naziv, lokacija
    M->>API: POST /api/record/save {recording_id, name, location}
    API->>STO: resolveInternalPath(location) — realpath unutar data_root
    alt interna, naziv slobodan
      STO->>STO: rename(dir)
      API-->>M: 200, potvrda
    else naziv postoji
      API-->>M: 409 NAME_EXISTS, dijalog ostaje
    else eksterna putanja
      API-->>M: 400 EXTERNAL_PATH, dijalog ostaje
    end
  else ESC
    M-->>P: zatvori, snimak ostaje pod podrazumevanim nazivom
  else Odustani, potvrda ENTER
    M->>API: DELETE /api/recordings/{recording_id}
    API->>PVR: remove(recording_id, owner)
    PVR->>STO: ukloni direktorijum snimka i recording.json
    PVR->>CRY: deleteKeyTable(recording_id)
    API-->>M: 200, poruka "Snimak je odbačen"
  end
```

Slika za slajd: [`diagrams/seq_SEQ-4.png`](./diagrams/seq_SEQ-4.png)

## 6. SEQ-5 — Lista i reprodukcija snimka sa tri scenarija ključa

Reprodukcija radi offline. Svaki segment prolazi kroz sistemsku funkciju za dekriptovanje, koja jedina čita `.keys.json`. Ishodi: ispravan ključ, `ERR_KEY_MISSING`, `ERR_KEY_INVALID`. Skok je tačno ±5 s.

Sledljivost: `UC-06`; `REQ-28`–`REQ-33`; `TR-SW-16`–`TR-SW-18`; `TC-28`–`TC-33`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI RecordingsPresenter
  participant M as UI Model
  participant SH as Shaka Player MSE
  participant API as MW I_WebControlAPI
  participant PVR as MW PVR Control i Reader
  participant LMS as MW I_LocalMediaStream
  participant CRY as PAL I_SystemCryptoPAL
  participant STO as PAL I_StoragePAL

  K->>P: P
  M->>API: GET /api/recordings
  API->>PVR: list(owner)
  PVR->>STO: čita recording.json (samo snimci vlasnika)
  API-->>M: {recordings}
  M-->>P: lista snimaka (radi i offline)
  K->>P: ENTER, drop-down, Play
  M->>API: POST /api/recordings/{id}/play {request_id}
  API->>PVR: openPlayback(id, owner)
  alt snimak se trenutno snima
    API-->>M: 409 RECORDING_ACTIVE
  else
    PVR->>LMS: publishMpd(id, multi-Period MPD)
    API-->>M: 200 {manifest}
    M->>SH: load(http://127.0.0.1:8091/media/playback/id/manifest.mpd)
    loop svaki potreban segment k
      SH->>LMS: GET p00x/video/k.m4s
      LMS->>PVR: readSegment(id, k)
      PVR->>STO: read(enkriptovan segment)
      PVR->>CRY: decryptRecordingSegment(id, k)
      CRY->>STO: read(sys_mem/keys/id.keys.json)
      alt ispravan ključ
        CRY-->>PVR: dešifrovan segment, moof/mdat OK
        PVR-->>LMS: segment
        LMS-->>SH: 200 segment
      else .keys.json ne postoji
        CRY-->>PVR: ERR_KEY_MISSING
        LMS-->>SH: greška
        PVR-)API: KEY_ERROR
        API-)M: SSE KEY_ERROR
        M-->>P: "Ključ nedostaje ili je neispravan! Reprodukcija nije moguća."
      else ključ ne odgovara (provera ne prolazi)
        CRY-->>PVR: ERR_KEY_INVALID
        PVR-)API: KEY_ERROR
        API-)M: SSE KEY_ERROR, ista poruka
      end
    end
  end
  K->>P: ← ili →
  P->>SH: currentTime = t ∓ 5 s
  SH->>LMS: GET segment koji sadrži t ∓ 5 s
  Note over SH: dekodiranje od I-frejma tog segmenta (GOP 2 s)
  K->>P: ESC (ili kraj snimka)
  P->>SH: unload()
  M-->>P: povratak na listu snimaka
```

Slika za slajd: [`diagrams/seq_SEQ-5.png`](./diagrams/seq_SEQ-5.png)

## 7. SEQ-6 — Zakazano snimanje (proširenje)

Validacija pet pravila, upozorenje 60 s pre početka preko svakog ekrana, automatski prelazak i snimanje, propušten termin kada vlasnik nije prijavljen.

Sledljivost: `UC-05`; `REQ-43`–`REQ-47`, `REQ-50`; `TR-SW-28`; `TC-43`–`TC-47`, `TC-55`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant M as UI Model i Presenter
  participant API as MW I_WebControlAPI
  participant REM as MW Reminder Scheduler
  participant SC as MW Service Control
  participant PVR as MW PVR Control
  participant STO as PAL I_StoragePAL

  K->>M: Settings, Recordings, Zakaži snimanje, ENTER
  M->>API: POST /api/schedule {channel_id, start, end, name, location}
  API->>REM: add(termin)
  REM->>REM: validacija: budućnost, kraj posle početka, nema preklapanja
  REM->>STO: freeBytes() ≥ 500 MB, resolveInternalPath(location)
  alt ispravno
    REM->>STO: atomicWrite(schedule.json)
    API-->>M: 201
  else neispravno
    API-->>M: 400 SCHEDULE_INVALID {razlog}
  end
  Note over REM: tajmer: početak minus 60 s
  alt vlasnik prijavljen
    REM-)API: SCHEDULE_REMINDER {seconds_left 60}
    API-)M: SSE SCHEDULE_REMINDER, dijalog Pređi ili Otkaži
    alt Pređi ili isteklo 60 s
      REM->>SC: changeChannel(channel_id)
      REM->>PVR: start(channel_id, owner, name, location)
      Note over REM: kraj termina minus 60 s (REQ-50)
      REM-)API: SCHEDULE_END_REMINDER {end, seconds_left 60}
      API-)M: SSE, dijalog Produži +15 / +30 / +60 min ili tačno vreme
      opt korisnik produži
        M->>API: POST /api/schedule/{id}/extend {end}
        alt nema preklapanja
          API-->>M: 200 novi kraj, upozorenje ponovo pred novi kraj
        else preklapa se sa sledećim terminom
          API-->>M: 400 SCHEDULE_INVALID, dijalog ostaje
        end
      end
      Note over REM: na kraju termina (eventualno produženog)
      REM->>PVR: stop() + čuvanje pod zadatim nazivom
    else Otkaži (ESC)
      REM->>STO: ukloni termin
    end
  else vlasnik nije prijavljen ili uređaj ugašen
    REM->>STO: označi termin kao propušten
    Note over REM,M: pri sledećoj prijavi vlasnika obaveštenje o propuštenom snimanju
  end
```

Slika za slajd: [`diagrams/seq_SEQ-6.png`](./diagrams/seq_SEQ-6.png)

## 8. ST-1 — Stanja aplikacije (ekrani i tasteri)

Model za `KeyRouter`: u svakom stanju su definisani tasteri i prelazi; `ESC` je uvek korak nazad za tačno jedan nivo. `SCHEDULE_REMINDER` i `SCHEDULE_END_REMINDER` otvaraju dijalog preko svakog stanja.

Sledljivost: `REQ-19` i svi UI zahtevi; `TR-SW-26`.

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Provera_sesije
  Provera_sesije --> Login : nema tokena
  Provera_sesije --> LiveTV : token važi
  Provera_sesije --> Neispravna_sesija : 401
  Neispravna_sesija --> Settings : S → Log Out
  Login --> LiveTV : ENTER, 200
  Login --> Login : 401 "Pogrešni podaci"

  state LiveTV {
    direction TB
    [*] --> Gledanje
    Gledanje --> No_Signal : SSE SIGNAL_LOST
    No_Signal --> Gledanje : SSE SIGNAL_RESTORED
    Gledanje --> Gledanje : ↑ ↓ / cifre / numpad + - / M / I / R / SPACE
    No_Signal --> No_Signal : ↑ ↓ / cifre (zap dozvoljen)
  }

  LiveTV --> Lista_kanala : L
  Lista_kanala --> LiveTV : ENTER (zap) / ESC / L
  LiveTV --> EPG_grid : G
  EPG_grid --> LiveTV : ENTER (zap) / ESC / G
  LiveTV --> Dijalog_cuvanja : R (zaustavljanje snimanja)
  Dijalog_cuvanja --> LiveTV : ENTER / Sačuvaj (200) / ESC
  Dijalog_cuvanja --> Potvrda_odbacivanja : Odustani
  Potvrda_odbacivanja --> Dijalog_cuvanja : ESC
  Potvrda_odbacivanja --> LiveTV : ENTER (DELETE 200)
  Dijalog_cuvanja --> Dijalog_cuvanja : 409 / 400 poruka

  LiveTV --> Settings : S
  state Settings {
    direction LR
    [*] --> Kategorije
    Kategorije --> Video : ENTER
    Kategorije --> Audio : ENTER
    Kategorije --> Recordings : ENTER
    Video --> Kategorije : ESC
    Audio --> Kategorije : ESC
    Recordings --> Kategorije : ESC
    Kategorije --> Potvrda_odjave : Log Out
    Potvrda_odjave --> Kategorije : ESC
    Kategorije --> Kategorije : M (Mute, globalni taster)
  }
  Settings --> LiveTV : ESC (iz Kategorije)
  Potvrda_odjave --> Login : ENTER
  Recordings --> Lista_snimaka : Prikaži listu

  LiveTV --> Lista_snimaka : P
  Lista_snimaka --> LiveTV : ESC
  Lista_snimaka --> Drop_down : ENTER
  Drop_down --> Lista_snimaka : ESC
  Drop_down --> Reprodukcija : Play (200)
  Drop_down --> Copy_dijalog : Copy
  Drop_down --> Cut_dijalog : Cut
  Drop_down --> Potvrda_brisanja : Delete
  Copy_dijalog --> Lista_snimaka : ENTER (OP_DONE) / ESC
  Cut_dijalog --> Lista_snimaka : ENTER (OP_DONE) / ESC
  Potvrda_brisanja --> Lista_snimaka : ENTER / ESC

  state Reprodukcija {
    [*] --> Pusta
    Pusta --> Pauza : SPACE
    Pauza --> Pusta : SPACE
    Pusta --> Pusta : ← → (±5 s)
    Pusta --> Greska_kljuca : SSE KEY_ERROR
  }
  Reprodukcija --> Lista_snimaka : ESC / kraj snimka
  Greska_kljuca --> Lista_snimaka : ESC

  note right of LiveTV
    SCHEDULE_REMINDER otvara dijalog
    "Pređi / Otkaži" preko svakog stanja.
    SCHEDULE_END_REMINDER otvara dijalog
    "Produži" preko svakog stanja.
    ESC je uvek korak nazad za tačno jedan nivo.
  end note
```

Slika za slajd: [`diagrams/state_ST-1.png`](./diagrams/state_ST-1.png)

## 9. ST-2 — Stanja snimanja (PVR Control)

Svaki prelaz koji menja kanal, ključ ili prekida tok otvara novi Period i novi unos u `.keys.json`.

Sledljivost: `REQ-20`–`REQ-26`; `TR-SW-10`–`TR-SW-15`, `TR-SW-23`.

```mermaid
stateDiagram-v2
  direction LR
  [*] --> Idle
  Idle --> Recording : R / zakazani termin [slobodno ≥ 500 MB, signal postoji]
  Idle --> Idle : R pri "No Signal" → odbijeno
  Recording --> Paused : SPACE
  Paused --> Recording : SPACE (novi Period, novi unos u keys.json)
  Recording --> NoSignal_Recording : SIGNAL_LOST (mreža ili pogrešan ključ)
  NoSignal_Recording --> Recording : SIGNAL_RESTORED (novi Period, novi unos)
  Recording --> Recording : promena kanala, key_id ili kvaliteta slike (novi Period / novi unos)
  Recording --> Stopping : R / kraj termina / manje od 500 MB
  Paused --> Stopping : R
  NoSignal_Recording --> Stopping : R / manje od 500 MB
  Stopping --> AwaitSave : closeKeyEntry, recording.json
  AwaitSave --> Idle : ENTER (save) / ESC (podrazumevani naziv)
  AwaitSave --> Idle : Odustani + potvrda (delete snimka i keys.json)

  note right of NoSignal_Recording
    upisuje se SIGNAL LOST segment
    unos u keys.json: key_id 0, nulti ključ
  end note
  note right of Paused
    segmenti se odbacuju
  end note
```

Slika za slajd: [`diagrams/state_ST-2.png`](./diagrams/state_ST-2.png)

## 10. ST-3 — Stanja Live signala (Player & Route Manager)

Dva odvojena „No Signal” stanja sa različitim ponovnim pokušajima (0,5 s za mrežu, 2 s za ključ); zap je dozvoljen iz oba.

Sledljivost: `REQ-03`–`REQ-06`; `TR-SW-06`, `TR-SW-07`, `TR-SW-09`.

```mermaid
stateDiagram-v2
  direction LR
  [*] --> Idle
  Idle --> Starting : zap(channel)
  Starting --> Playing : prvi segment dešifrovan, moof/mdat OK → ZAP_READY
  Starting --> NoSignal_Network : nema odgovora 5 s
  Playing --> Playing : X-Key-Id = next (promote, pa GET key)
  Playing --> NoSignal_Network : nema validnog segmenta > 5 s → SIGNAL_LOST
  Playing --> NoSignal_WrongKey : provera moof/mdat ne prolazi → SIGNAL_LOST
  Starting --> NoSignal_WrongKey : provera ne prolazi
  NoSignal_Network --> NoSignal_Network : pokušaj na 0,5 s
  NoSignal_WrongKey --> NoSignal_WrongKey : GET key na 2 s
  NoSignal_Network --> Playing : poslednji segment dešifrovan → SIGNAL_RESTORED (live)
  NoSignal_WrongKey --> Playing : ispravan ključ → SIGNAL_RESTORED
  Playing --> Starting : zap(novi kanal)
  NoSignal_Network --> Starting : zap (dozvoljen)
  NoSignal_WrongKey --> Starting : zap (dozvoljen)
  Playing --> Idle : Log Out / Play snimka (Live se ne prikazuje)
```

Slika za slajd: [`diagrams/state_ST-3.png`](./diagrams/state_ST-3.png)

## 11. SEQ-7 — Dodavanje kanala tokom rada (proširenje)

Operater dodaje kanal alatom `yt_dl.py`; head-end ga učitava bez prekida postojećih kanala i ključeva, a prijemnik dobija novu listu kanala bez ponovnog pokretanja (SSE `CHANNELS_UPDATED`). Ako obaveštenje ne stigne, kanal se pojavljuje pri sledećem `GET /api/channels`.

Sledljivost: `UC-09`; `REQ-48`; `TR-SW-24`, `TR-SW-29`; `TC-51`.

```mermaid
sequenceDiagram
  autonumber
  actor O as Operater head-end-a
  participant YT as Alat yt_dl.py
  participant HE as Head-end OTT MW i DASH
  participant API as MW I_WebControlAPI
  participant SVC as MW Service Control i EPG Control
  participant M as UI Model
  participant P as UI Presenter

  O->>YT: yt_dl.py --url IZVOR --name NAZIV
  YT->>YT: yt-dlp preuzimanje (najviše 1080p)
  YT->>YT: FFmpeg 1920x1080, 25 fps, GOP 2 s, AAC 48 kHz, DASH segmenti 2 s (staging)
  YT->>HE: atomično: media/channel_id + unos u channels.json
  YT->>HE: POST /admin/reload
  HE-->>YT: 200 {channels, missing} — postojeći kanali i ključevi rade dalje
  YT->>API: POST /api/channels/refresh
  API->>SVC: refreshChannels()
  SVC->>HE: GET /api/v1/services (token)
  HE-->>SVC: lista sa novim kanalom
  SVC->>HE: GET /api/v1/epg
  SVC-)API: CHANNELS_UPDATED
  API-)M: SSE CHANNELS_UPDATED {channels, from_cache}
  M-->>P: zameni listu, zadrži tekući kanal, osveži otvorenu listu kanala
  API-->>YT: 200 {channels}
  opt prijemnik nije pokrenut ili niko nije prijavljen (401)
    Note over YT,API: kanal ostaje na head-end-u, a prijemnik ga dobija pri sledećem GET /api/channels
  end
  Note over HE,P: zap na novi kanal i snimanje dalje idu kao SEQ-2 i SEQ-4
```

Slika za slajd: [`diagrams/seq_SEQ-7.png`](./diagrams/seq_SEQ-7.png)

## 12. SEQ-8 — Adaptive streaming: pad i oporavak kvaliteta, ručni izbor (proširenje)

Kvalitet bira middleware (`AbrController`): meri preuzimanje svakog segmenta, na slabijoj mreži odmah spušta kvalitet i javlja UI-ju (`QUALITY_CHANGED`), a Shaka (sa isključenim sopstvenim ABR-om) prelazi na isti kvalitet na granici segmenta. Oporavak je postepen; ručni izbor iz Podešavanja je gornja granica.

Sledljivost: `UC-02` A-Q1–A-Q3, `UC-08`; `REQ-14`, `REQ-40`, `REQ-49`; `TR-SW-13`, `TR-SW-30`; `TC-52`–`TC-54`.

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI Presenter i Shaka
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant RX as MW Stream RX i AbrController
  participant PVR as MW PVR Control
  participant HE as Head-end

  RX->>HE: GET /live/ch/v1080/n.m4s
  HE-->>RX: segment (merenje: bajtovi / vreme)
  Note over HE: mreža oslabi (demo POST /admin/bandwidth)
  RX->>HE: GET /live/ch/v1080/n+1.m4s
  HE--xRX: istek posle 2,5 s (delimično preuzeto = merenje)
  RX->>RX: procena ispod 1080p i 720p, izbor v360
  RX-)API: QUALITY_CHANGED v360, reason network
  API-)M: SSE QUALITY_CHANGED
  M-->>P: selectVariantTrack 360p, obaveštenje odozdo 3 s
  RX->>HE: GET /live/ch/v360/n+1.m4s
  HE-->>RX: segment
  P->>RX: GET /media/live/ch/v1080/n+1.m4s (stari kvalitet)
  RX-->>P: 404, plejer ponavlja u 360p
  P->>RX: GET /media/live/ch/v360/n+1.m4s
  RX-->>P: dešifrovan segment
  opt snimanje u toku
    RX->>PVR: segment 360p
    PVR->>PVR: novi Period (init, rezolucija, bitrate)
  end
  Note over HE: mreža se oporavi
  loop 3 uzastopna brza segmenta
    RX->>HE: GET /live/ch/v360/k.m4s
  end
  RX-)API: QUALITY_CHANGED v540, reason recovered (bez obaveštenja)
  K->>P: S, Video, Kvalitet slike 720p
  M->>API: PUT /api/settings video.quality 720
  API->>RX: gornja granica 720p
  RX-)API: QUALITY_CHANGED, reason manual
```

Slika za slajd: [`diagrams/seq_SEQ-8.png`](./diagrams/seq_SEQ-8.png)

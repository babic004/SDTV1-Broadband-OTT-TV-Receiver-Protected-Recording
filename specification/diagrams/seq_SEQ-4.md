# SEQ-4 — Ručno zaštićeno snimanje: start, pauza, promena kanala, stop i čuvanje

`R` odmah pokreće snimanje u podrazumevani direktorijum. Segmenti se upisuju enkriptovani uz `fsync`; CH4 se šifruje lokalno (`key_id < 0`). Pauza, promena kanala i nastavak otvaraju novi Period. Dijalog za naziv se otvara tek pri zaustavljanju; iz njega se snimak može i odbaciti (`Odustani` + potvrda = isto brisanje kao `Delete`).  
Sledljivost: `UC-04`; `REQ-20`–`REQ-27`; `TR-SW-10`–`TR-SW-15`, `TR-SW-19`, `TR-SW-23`; `TC-20`–`TC-27`, `TC-50`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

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

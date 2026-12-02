# SEQ-6 — Zakazano snimanje (proširenje)

Validacija pet pravila, upozorenje 60 s pre početka preko svakog ekrana, automatski prelazak i snimanje, propušten termin kada vlasnik nije prijavljen.  
Sledljivost: `UC-05`; `REQ-43`–`REQ-47`, `REQ-50`; `TR-SW-28`; `TC-43`–`TC-47`, `TC-55`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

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

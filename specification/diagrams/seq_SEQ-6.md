# SEQ-6 — Zakazano snimanje (proširenje)

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as UI Settings / ReminderDialog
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
        Note over REM: kada now >= end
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

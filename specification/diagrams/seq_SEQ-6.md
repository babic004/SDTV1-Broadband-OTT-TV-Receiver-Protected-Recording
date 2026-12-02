# SEQ-6 — Zakazano snimanje i produženje (proširenje)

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

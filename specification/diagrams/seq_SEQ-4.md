# SEQ-4 — Ručno zaštićeno snimanje: start, pauza, zap, stop i čuvanje/odbacivanje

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

# SEQ-5 — Lista i reprodukcija snimka (online/offline) i greške ključa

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

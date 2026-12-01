# SEQ-5 — Lista i reprodukcija snimka sa tri scenarija ključa

Reprodukcija radi offline. Svaki segment prolazi kroz sistemsku funkciju za dekriptovanje, koja jedina čita `.keys.json`. Ishodi: ispravan ključ, `ERR_KEY_MISSING`, `ERR_KEY_INVALID`. Skok je tačno ±5 s.  
Sledljivost: `UC-06`; `REQ-28`–`REQ-33`; `TR-SW-16`–`TR-SW-18`; `TC-28`–`TC-33`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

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

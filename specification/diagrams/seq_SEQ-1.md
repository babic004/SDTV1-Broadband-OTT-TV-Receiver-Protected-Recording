# SEQ-1 — Pokretanje, prijava, lista kanala i EPG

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

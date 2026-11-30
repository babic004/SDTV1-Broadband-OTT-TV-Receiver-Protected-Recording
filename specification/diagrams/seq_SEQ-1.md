# SEQ-1 — Pokretanje, prijava, lista kanala i EPG

Prva prijava i automatska prijava sa sačuvanim tokenom; tri ishoda `GET SERVICES` (uspeh, `401`, bez mreže uz keš liste od 30 min). EPG se preuzima asinhrono, za sve kanale i 24 h.  
Sledljivost: `UC-01`; `REQ-01`, `REQ-02`, `REQ-03`, `REQ-07`; `TR-SW-01`–`TR-SW-03`, `TR-SW-09`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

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

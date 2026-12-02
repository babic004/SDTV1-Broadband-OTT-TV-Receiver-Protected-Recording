# Objedinjeni UML dijagram sekvence (v2.2)

```mermaid
%%{init: {"sequence": {"diagramMarginX": 12, "diagramMarginY": 12, "actorMargin": 26, "messageMargin": 24, "boxMargin": 8, "noteMargin": 8, "mirrorActors": true, "useMaxWidth": false}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "13px"}}}%%
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant UI as Web UI<br/>+ Shaka
  participant API as MW API<br/>:8090 / :8091
  participant MW as Receiver · EPG<br/>Reminder · Setup
  participant RX as LiveReceiver<br/>+ AbrController
  participant PVR as PvrControl<br/>+ CryptoPal
  participant HE as Head-end<br/>+ LinkShaper

  rect rgb(239, 246, 255)
    Note over K,HE: Faza 1 — Prijava, servisi, EPG i osvežavanje kanala (UC-01, UC-09)
    UI->>API: GET /api/session (logged_in false)
    K->>UI: username, password + ENTER
    UI->>API: POST /api/auth/login
    API->>HE: POST /api/v1/auth/login → 200 access_token
    Note over MW: Setup snima session.token (0600)
    MW->>HE: GET /services + GET /epg (30 min / 60 s retry)
    HE-->>MW: lista kanala + 24 h EPG
    UI->>API: GET /api/events (SSE pretplata)
    opt Operater dodaje kanal (yt_dl.py + POST /admin/reload)
      API->>HE: POST /api/channels/refresh → osveži servise i EPG
      API-->>UI: SSE CHANNELS_UPDATED
    end
  end

  rect rgb(240, 253, 244)
    Note over K,HE: Faza 2 — Zap, ključ, rotacija i No Signal oporavak (UC-02, UC-01 A3)
    K->>UI: ↑/↓ / broj / Lista / EPG (500 ms debounce)
    UI->>API: POST /api/zap {channel_id, request_id} → 202
    MW->>RX: gasi staru Session.running, pokreće novu nit
    RX->>HE: GET /live/{ch}/manifest.mpd + init-{rep}.mp4
    opt Zaštićeni kanal (CH1–CH3)
      RX->>HE: GET /api/v1/channels/{ch}/key → {current, next}
    end
    RX->>HE: GET /live/{ch}/{rep}/{n}.m4s (zaglavlje X-Key-Id)
    RX->>PVR: decryptLive() + provera moof/mdat
    API-->>UI: SSE ZAP_READY {request_id, manifest, quality}
    UI->>API: GET :8091 /media/live/{ch}/manifest.mpd + .m4s (Shaka abr=off)
    alt Rotacija ključa (X-Key-Id == next)
      RX->>HE: promoviše nextKey, dovlači novi next ključ
    else Prekid mreže (>5 s) ili neispravan ključ (corrupt-key)
      API-->>UI: SSE SIGNAL_LOST
      RX->>HE: retry 0,5 s (mreža) / GET key svake 2 s (ključ)
      API-->>UI: SSE SIGNAL_RESTORED {quality}
    end
  end

  rect rgb(255, 247, 237)
    Note over K,HE: Faza 3 — Adaptive Streaming ABR: pad mreže, oporavak i ručna granica (UC-02 A-Q1–Q3, UC-08)
    HE-->>RX: LinkShaper (/admin/bandwidth) usporava .m4s
    Note over RX: timeout 2,5 s / EWMA pad → bira niži {rep}
    API-->>UI: SSE QUALITY_CHANGED {height, auto true, reason "network"}
    Note over UI: selectVariantTrack(false) + Banner + donje obaveštenje 3000 ms
    opt Oporavak (3 stabilna) ili Settings → Video → Kvalitet slike
      K->>UI: Settings → Auto / 1080p / 720p / 540p / 360p
      UI->>API: PUT /api/settings {video.quality}
      MW->>RX: setCapHeight() → SSE QUALITY_CHANGED {reason "manual"}
    end
  end

  rect rgb(245, 243, 255)
    Note over K,HE: Faza 4 — Zaštićeno snimanje (ručno/zakazano), Multi-Period i Cut/Copy (UC-04, UC-05, UC-07)
    alt Ručno (R) ili zakazano (Reminder -60 s SCHEDULE_REMINDER)
      API->>PVR: start() — provera ≥500 MB (inače 507) + kreira .keys.json
    end
    loop Tokom snimanja (Live reprodukcija ostaje neprekinuta)
      RX->>PVR: enkr. segment → pvrQueue(16) → writer_ fsync (CH4 lokalni ključ)
      Note over PVR: Zap, pauza (SPACE), promena ABR ili NoSignal (slate 2 s) → Period p00x, ispod 60 min → REC_SPACE_LOW
    end
    opt Produženje zakazanog (-60 s SCHEDULE_END_REMINDER ili lista snima se)
      UI->>API: POST /api/schedule/{id}/extend {end}
      API-->>UI: 200 novi kraj (ili 400 preklapanje)
    end
    K->>UI: R stop (ili istek zakazanog termina)
    API-->>UI: SSE REC_STOPPED → SaveDialog (save ili Potvrda_odbacivanja DELETE)
    opt Naknadna obrada (P → Meni: Copy / Cut)
      UI->>API: POST /api/recordings/{id}/{copy|cut} → 202
      Note over PVR: klonira/skraćuje pakete i .keys.json bez dekripcije
      API-->>UI: SSE OP_DONE
    end
  end

  rect rgb(254, 242, 242)
    Note over K,HE: Faza 5 — Offline reprodukcija, greška ključa i odjava (UC-06, UC-08)
    K->>UI: P → izaberi snimak → Play
    UI->>API: POST /api/recordings/{id}/play → :8091 /media/playback/{id}/*
    API->>PVR: decryptRecordingSegment(.keys.json, bez head-end-a)
    alt Ispravan .keys.json
      PVR-->>UI: 200 dešifrovani fMP4 (←/→ ±5 s, SPACE pauza)
    else ERR_KEY_MISSING / ERR_KEY_INVALID
      PVR-->>API: HTTP 403 + once KEY_ERROR
      API-->>UI: SSE KEY_ERROR → gasi plejer i poruka o grešci ključa
    end
    K->>UI: Settings → Log Out → POTVRDI
    UI->>API: POST /api/auth/logout → gasi RX i briše session.token
  end
```

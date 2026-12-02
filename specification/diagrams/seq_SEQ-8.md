# SEQ-8 — Adaptive streaming: pad i oporavak kvaliteta, ručni izbor (proširenje)

Kvalitet bira middleware (`AbrController`): meri preuzimanje svakog segmenta, na slabijoj mreži odmah spušta kvalitet i javlja UI-ju (`QUALITY_CHANGED`), a Shaka (sa isključenim sopstvenim ABR-om) prelazi na isti kvalitet na granici segmenta. Oporavak je postepen; ručni izbor iz Podešavanja je gornja granica.
Sledljivost: `UC-02` A-Q1–A-Q3, `UC-08`; `REQ-14`, `REQ-40`, `REQ-49`; `TR-SW-13`, `TR-SW-30`; `TC-52`–`TC-54`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
sequenceDiagram
  autonumber
  actor K as Korisnik
  participant P as UI Presenter i Shaka
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant RX as MW Stream RX i AbrController
  participant PVR as MW PVR Control
  participant HE as Head-end

  RX->>HE: GET /live/ch/v1080/n.m4s
  HE-->>RX: segment (merenje: bajtovi / vreme)
  Note over HE: mreža oslabi (demo POST /admin/bandwidth)
  RX->>HE: GET /live/ch/v1080/n+1.m4s
  HE--xRX: istek posle 2,5 s (delimično preuzeto = merenje)
  RX->>RX: procena ispod 1080p i 720p, izbor v360
  RX-)API: QUALITY_CHANGED v360, reason network
  API-)M: SSE QUALITY_CHANGED
  M-->>P: selectVariantTrack 360p, obaveštenje odozdo 3 s
  RX->>HE: GET /live/ch/v360/n+1.m4s
  HE-->>RX: segment
  P->>RX: GET /media/live/ch/v1080/n+1.m4s (stari kvalitet)
  RX-->>P: 404, plejer ponavlja u 360p
  P->>RX: GET /media/live/ch/v360/n+1.m4s
  RX-->>P: dešifrovan segment
  opt snimanje u toku
    RX->>PVR: segment 360p
    PVR->>PVR: novi Period (init, rezolucija, bitrate)
  end
  Note over HE: mreža se oporavi
  loop 3 uzastopna brza segmenta
    RX->>HE: GET /live/ch/v360/k.m4s
  end
  RX-)API: QUALITY_CHANGED v540, reason recovered (bez obaveštenja)
  K->>P: S, Video, Kvalitet slike 720p
  M->>API: PUT /api/settings video.quality 720
  API->>RX: gornja granica 720p
  RX-)API: QUALITY_CHANGED, reason manual
```

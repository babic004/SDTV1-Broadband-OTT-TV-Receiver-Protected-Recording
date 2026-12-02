# SEQ-3 — Rotacija ključa, prekid mreže i pogrešan ključ

```mermaid
sequenceDiagram
  autonumber
  participant M as UI Model
  participant API as MW WebControlApi
  participant RX as MW LiveReceiver
  participant CRY as PAL SystemCryptoPal
  participant PVR as MW PvrControl (writer_ / slate_)
  participant OC as MW OttClient
  participant HE as Head-end

  rect rgba(219,234,254,0.5)
  Note over RX,HE: A — redovna rotacija ključa (na 16 s / 8 segmenata)
  HE-->>RX: segment n, zaglavlje X-Key-Id = next.key_id
  RX->>RX: keyFor(): promoviše nextKey → currentKey (bez čekanja)
  RX->>CRY: decryptLive(segment, currentKey) → OK
  RX-)PVR: onLiveSegment(LiveSegment sa novim key) [ako snimanje traje]
  RX->>OC: refreshKeys(): GET /api/v1/channels/{ch}/key
  HE-->>OC: 200 {current, novi next}
  end

  rect rgba(254,226,226,0.5)
  Note over RX,HE: B — prekid mreže (POST /admin/outage)
  RX->>OC: GET segment n
  HE-->>RX: 503 / timeout (nema validnog segmenta > 5 s)
  RX->>RX: setState(NoSignalNetwork)
  RX-)API: EventBus SIGNAL_LOST {reason="network"}
  API-)M: SSE SIGNAL_LOST → "No Signal"
  opt snimanje aktivno
    RX-)PVR: onSignalLost() → RecState::NoSignal
    PVR->>PVR: slateLoop() na 2 s: sidx strip, tfdt/mfhd, key_id = 0 ("SIGNAL LOST")
  end
  loop na svakih 500 ms (liveEdge)
    RX->>OC: GET live segment
    HE-->>RX: 503
  end
  HE-->>RX: 200 (mreža vraćena, liveEdge)
  opt X-Key-Id nije u sesiji
    RX->>OC: GET /api/v1/channels/{ch}/key → {current, next}
  end
  RX->>CRY: decryptLive(segment) → OK (moof/mdat prepoznat)
  Note over RX: nedešifrovani zaostali segmenti se preskaču (uvek live)
  RX-)API: EventBus SIGNAL_RESTORED {manifest, quality}
  API-)M: SSE SIGNAL_RESTORED → ukloni "No Signal", osveži kvalitet
  opt snimanje aktivno
    RX-)PVR: onSignalRestored() → novi Period p00x na sledećem segmentu
  end
  end

  rect rgba(254,243,199,0.5)
  Note over RX,HE: C — pogrešan ključ (POST /admin/corrupt-key)
  OC-->>RX: pokvareni current i next
  RX->>CRY: decryptLive(segment, key)
  CRY-->>RX: nullopt (moof/mdat NIJE prepoznat)
  RX-)API: EventBus SIGNAL_LOST {reason="wrong_key"}
  API-)M: SSE SIGNAL_LOST → "No Signal"
  opt snimanje aktivno
    RX-)PVR: onSignalLost() → "SIGNAL LOST" (key_id=0, pogrešan ključ SE NE UPISUJE)
  end
  loop na svakih 2 s
    RX->>OC: refreshKeys() → GET /api/v1/channels/{ch}/key
    RX->>OC: fetchSegment(liveEdge)
  end
  HE-->>RX: ispravan ključ → decryptLive() OK
  RX-)API: EventBus SIGNAL_RESTORED {manifest, quality}
  API-)M: SSE SIGNAL_RESTORED (+ onSignalRestored ka PVR-u)
  end
```

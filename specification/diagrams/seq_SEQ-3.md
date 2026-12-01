# SEQ-3 — Rotacija ključa, prekid mreže i pogrešan ključ

**A:** rotacija bez čekanja (keširani sledeći ključ). **B:** prekid mreže — „No Signal” posle 5 s, pokušaj na 0,5 s, povratak na live. **C:** pogrešan ključ — provera `moof`/`mdat`, „No Signal”, ponovni `GET CHANNEL KEY` na 2 s. Tokom snimanja se u oba slučaja upisuje „SIGNAL LOST” sa `key_id = 0`.  
Sledljivost: `UC-01` A3; `REQ-04`, `REQ-06`; `TR-SW-07`, `TR-SW-09`, `TR-SW-13`; `TC-04`, `TC-06`, `TC-49`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
sequenceDiagram
  autonumber
  participant M as UI Model
  participant API as MW I_WebControlAPI
  participant PRM as MW Player and Route Mgr
  participant RX as MW Stream RX
  participant CRY as PAL I_SystemCryptoPAL
  participant PVR as MW PVR Control
  participant OC as MW I_OttMiddlewareClient
  participant HE as Head-end

  rect rgba(219,234,254,0.5)
  Note over RX,HE: A — redovna rotacija ključa (svakih 16 s)
  HE-->>RX: segment n, X-Key-Id = next.key_id
  RX->>PRM: keyChanged(next.key_id)
  PRM->>CRY: promote(next) — odmah, bez čekanja
  RX->>CRY: decryptLive(segment) OK
  opt snimanje aktivno
    PRM-)PVR: keyChanged(channel, key)
  end
  PRM-)OC: getChannelKey(ch) — novi sledeći ključ
  OC->>HE: GET /api/v1/channels/ch/key
  HE-->>OC: {current, next}
  OC-->>PRM: setLiveKeys(current, next)
  end

  rect rgba(254,226,226,0.5)
  Note over RX,HE: B — prekid mreže (npr. POST /admin/outage)
  RX->>HE: GET segment
  HE-->>RX: 503 / nema odgovora
  Note over RX: nema validnog segmenta duže od 5 s
  RX->>PRM: signalLost(network)
  PRM-)API: SIGNAL_LOST {reason network}
  API-)M: SSE SIGNAL_LOST, prikaži "No Signal"
  opt snimanje aktivno
    PRM-)PVR: signalLost()
    PVR->>PVR: upisuje SIGNAL LOST segmente, key_id 0
  end
  loop na svakih 0,5 s
    RX->>HE: GET manifest.mpd
    HE-->>RX: 503
  end
  HE-->>RX: 200 MPD (mreža vraćena)
  RX->>HE: GET poslednji (live) segment
  HE-->>RX: segment, X-Key-Id
  alt key_id nije trenutni ni sledeći
    PRM->>OC: getChannelKey(ch)
    OC->>HE: GET /api/v1/channels/ch/key
    HE-->>OC: {current, next}
    OC-->>PRM: ključevi
  end
  RX->>CRY: decryptLive(segment)
  CRY-->>RX: OK, moof/mdat prepoznat
  Note over RX: stariji nedešifrovani segmenti se preskaču, signal ide live
  PRM-)API: SIGNAL_RESTORED
  API-)M: SSE SIGNAL_RESTORED, ukloni "No Signal"
  opt snimanje aktivno
    PRM-)PVR: signalRestored(key)
    PVR->>CRY: appendKeyEntry(novi opseg)
  end
  end

  rect rgba(254,243,199,0.5)
  Note over RX,HE: C — pogrešan ključ (POST /admin/corrupt-key)
  OC->>HE: GET /api/v1/channels/ch/key
  HE-->>OC: pokvareni current i next
  RX->>CRY: decryptLive(segment)
  CRY-->>RX: moof/mdat NIJE prepoznat
  PRM-)API: SIGNAL_LOST {reason wrong_key}
  API-)M: SSE SIGNAL_LOST, prikaži "No Signal"
  Note over PVR: snimanje: SIGNAL LOST segmenti, key_id 0, pogrešan ključ se ne upisuje
  loop na svakih 2 s
    PRM->>OC: getChannelKey(ch)
    OC->>HE: GET /api/v1/channels/ch/key
  end
  HE-->>OC: ispravni ključevi (opcija isključena)
  RX->>CRY: decryptLive(segment) OK
  PRM-)API: SIGNAL_RESTORED
  API-)M: SSE SIGNAL_RESTORED
  end
```

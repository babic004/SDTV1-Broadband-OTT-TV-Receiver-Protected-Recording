# ST-2 — Stanja snimanja (PvrControl::RecState)

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Idle
  Idle --> Aktivno_snimanje : start()

  state Aktivno_snimanje {
    direction LR
    [*] --> Recording
    Recording --> Paused : pause() [SPACE]
    Paused --> Recording : resume() [SPACE, p00x]
    Recording --> NoSignal : onSignalLost()
    NoSignal --> Recording : onSignalRestored() [p00x]
    NoSignal --> Paused : pause() [SPACE]
  }

  Aktivno_snimanje --> Idle : finishRecording()

  note right of Aktivno_snimanje
    U Recording: promena kanala, ABR kvaliteta ili key_id otvara novi Period/unos.
    U NoSignal: slateLoop() na 2 s piše SIGNAL LOST (key_id=0).
    U Paused: onLiveSegment() odbacuje segmente.
  end note
  note left of Idle
    start() (R / zakazani) zahteva ≥500 MB (inače 507, zauzet → 409).
    Pri reason="user" UI otvara SaveDialog:
    sačuvaj (POST save), ESC (ostaje podrazumevano)
    ili Odustani + potvrda (DELETE snimak i keys.json).
  end note
```

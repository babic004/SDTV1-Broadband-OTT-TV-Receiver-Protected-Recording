# ST-2 — Stanja snimanja (PVR Control)

Svaki prelaz koji menja kanal, ključ ili prekida tok otvara novi Period i novi unos u `.keys.json`.  
Sledljivost: `REQ-20`–`REQ-26`; `TR-SW-10`–`TR-SW-15`, `TR-SW-23`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
stateDiagram-v2
  direction LR
  [*] --> Idle
  Idle --> Recording : R / zakazani termin [slobodno ≥ 500 MB, signal postoji]
  Idle --> Idle : R pri "No Signal" → odbijeno
  Recording --> Paused : SPACE
  Paused --> Recording : SPACE (novi Period, novi unos u keys.json)
  Recording --> NoSignal_Recording : SIGNAL_LOST (mreža ili pogrešan ključ)
  NoSignal_Recording --> Recording : SIGNAL_RESTORED (novi Period, novi unos)
  Recording --> Recording : promena kanala, key_id ili kvaliteta slike (novi Period / novi unos)
  Recording --> Stopping : R / kraj termina / manje od 500 MB
  Paused --> Stopping : R
  NoSignal_Recording --> Stopping : R / manje od 500 MB
  Stopping --> AwaitSave : closeKeyEntry, recording.json
  AwaitSave --> Idle : ENTER (save) / ESC (podrazumevani naziv)
  AwaitSave --> Idle : Odustani + potvrda (delete snimka i keys.json)

  note right of NoSignal_Recording
    upisuje se SIGNAL LOST segment
    unos u keys.json: key_id 0, nulti ključ
  end note
  note right of Paused
    segmenti se odbacuju
  end note
```

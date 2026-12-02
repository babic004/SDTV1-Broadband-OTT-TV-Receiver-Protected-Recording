# ST-3 — Stanja Live signala (LiveReceiver::LiveState)

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Idle
  Idle --> Aktivna_sesija : zap()

  state Aktivna_sesija {
    direction LR
    [*] --> Starting
    Starting --> Playing : segment OK
    Starting --> NoSignalNetwork : bez signala > 5 s
    Starting --> NoSignalWrongKey : moof/mdat greška
    Playing --> NoSignalNetwork : mreža > 5 s
    NoSignalNetwork --> Playing : retry 0,5 s OK
    Playing --> NoSignalWrongKey : ključ greška
    NoSignalWrongKey --> Playing : key 2 s OK
    NoSignalNetwork --> Starting : zap()
    NoSignalWrongKey --> Starting : zap()
    Playing --> Starting : zap()
  }

  Aktivna_sesija --> Idle : Log Out

  note right of Aktivna_sesija
    Starting → Playing emituje ZAP_READY {manifest, quality}.
    U Playing: AbrController menja {rep} (QUALITY_CHANGED) bez prekida toka.
    Playing → NoSignal* emituje SIGNAL_LOST, povratak SIGNAL_RESTORED {quality}.
    Svaki zap() gasi staru Session.running zastavicu i briše ključeve.
  end note
```

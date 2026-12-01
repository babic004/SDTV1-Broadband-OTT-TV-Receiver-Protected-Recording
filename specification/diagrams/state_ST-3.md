# ST-3 — Stanja Live signala (Player & Route Manager)

Dva odvojena „No Signal” stanja sa različitim ponovnim pokušajima (0,5 s za mrežu, 2 s za ključ); zap je dozvoljen iz oba.  
Sledljivost: `REQ-03`–`REQ-06`; `TR-SW-06`, `TR-SW-07`, `TR-SW-09`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
stateDiagram-v2
  direction LR
  [*] --> Idle
  Idle --> Starting : zap(channel)
  Starting --> Playing : prvi segment dešifrovan, moof/mdat OK → ZAP_READY
  Starting --> NoSignal_Network : nema odgovora 5 s
  Playing --> Playing : X-Key-Id = next (promote, pa GET key)
  Playing --> NoSignal_Network : nema validnog segmenta > 5 s → SIGNAL_LOST
  Playing --> NoSignal_WrongKey : provera moof/mdat ne prolazi → SIGNAL_LOST
  Starting --> NoSignal_WrongKey : provera ne prolazi
  NoSignal_Network --> NoSignal_Network : pokušaj na 0,5 s
  NoSignal_WrongKey --> NoSignal_WrongKey : GET key na 2 s
  NoSignal_Network --> Playing : poslednji segment dešifrovan → SIGNAL_RESTORED (live)
  NoSignal_WrongKey --> Playing : ispravan ključ → SIGNAL_RESTORED
  Playing --> Starting : zap(novi kanal)
  NoSignal_Network --> Starting : zap (dozvoljen)
  NoSignal_WrongKey --> Starting : zap (dozvoljen)
  Playing --> Idle : Log Out / Play snimka (Live se ne prikazuje)
```

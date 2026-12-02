# ST-1 — Stanja aplikacije (ekrani i tasteri)

Model za `KeyRouter`: u svakom stanju su definisani tasteri i prelazi; `ESC` je uvek korak nazad za tačno jedan nivo. `SCHEDULE_REMINDER` i `SCHEDULE_END_REMINDER` otvaraju dijalog preko svakog stanja.  
Sledljivost: `REQ-19` i svi UI zahtevi; `TR-SW-26`. Opis: [sequence_state_diagrams.md](../sequence_state_diagrams.md).

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Provera_sesije
  Provera_sesije --> Login : nema tokena
  Provera_sesije --> LiveTV : token važi
  Provera_sesije --> Neispravna_sesija : 401
  Neispravna_sesija --> Settings : S → Log Out
  Login --> LiveTV : ENTER, 200
  Login --> Login : 401 "Pogrešni podaci"

  state LiveTV {
    direction TB
    [*] --> Gledanje
    Gledanje --> No_Signal : SSE SIGNAL_LOST
    No_Signal --> Gledanje : SSE SIGNAL_RESTORED
    Gledanje --> Gledanje : ↑ ↓ / cifre / numpad + - / M / I / R / SPACE
    No_Signal --> No_Signal : ↑ ↓ / cifre (zap dozvoljen)
  }

  LiveTV --> Lista_kanala : L
  Lista_kanala --> LiveTV : ENTER (zap) / ESC / L
  LiveTV --> EPG_grid : G
  EPG_grid --> LiveTV : ENTER (zap) / ESC / G
  LiveTV --> Dijalog_cuvanja : R (zaustavljanje snimanja)
  Dijalog_cuvanja --> LiveTV : ENTER / Sačuvaj (200) / ESC
  Dijalog_cuvanja --> Potvrda_odbacivanja : Odustani
  Potvrda_odbacivanja --> Dijalog_cuvanja : ESC
  Potvrda_odbacivanja --> LiveTV : ENTER (DELETE 200)
  Dijalog_cuvanja --> Dijalog_cuvanja : 409 / 400 poruka

  LiveTV --> Settings : S
  state Settings {
    direction LR
    [*] --> Kategorije
    Kategorije --> Video : ENTER
    Kategorije --> Audio : ENTER
    Kategorije --> Recordings : ENTER
    Video --> Kategorije : ESC
    Audio --> Kategorije : ESC
    Recordings --> Kategorije : ESC
    Kategorije --> Potvrda_odjave : Log Out
    Potvrda_odjave --> Kategorije : ESC
    Kategorije --> Kategorije : M (Mute, globalni taster)
  }
  Settings --> LiveTV : ESC (iz Kategorije)
  Potvrda_odjave --> Login : ENTER
  Recordings --> Lista_snimaka : Prikaži listu

  LiveTV --> Lista_snimaka : P
  Lista_snimaka --> LiveTV : ESC
  Lista_snimaka --> Drop_down : ENTER
  Drop_down --> Lista_snimaka : ESC
  Drop_down --> Reprodukcija : Play (200)
  Drop_down --> Copy_dijalog : Copy
  Drop_down --> Cut_dijalog : Cut
  Drop_down --> Potvrda_brisanja : Delete
  Copy_dijalog --> Lista_snimaka : ENTER (OP_DONE) / ESC
  Cut_dijalog --> Lista_snimaka : ENTER (OP_DONE) / ESC
  Potvrda_brisanja --> Lista_snimaka : ENTER / ESC

  state Reprodukcija {
    [*] --> Pusta
    Pusta --> Pauza : SPACE
    Pauza --> Pusta : SPACE
    Pusta --> Pusta : ← → (±5 s)
    Pusta --> Greska_kljuca : SSE KEY_ERROR
  }
  Reprodukcija --> Lista_snimaka : ESC / kraj snimka
  Greska_kljuca --> Lista_snimaka : ESC

  note right of LiveTV
    SCHEDULE_REMINDER otvara dijalog
    "Pređi / Otkaži" preko svakog stanja.
    SCHEDULE_END_REMINDER otvara dijalog
    "Produži" preko svakog stanja.
    ESC je uvek korak nazad za tačno jedan nivo.
  end note
```

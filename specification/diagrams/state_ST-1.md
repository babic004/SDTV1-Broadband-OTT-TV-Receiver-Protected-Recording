# ST-1 — Stanja aplikacije (Router stek, ekrani i tasteri)

```mermaid
stateDiagram-v2
  direction TB
  [*] --> Provera_sesije
  Provera_sesije --> Login : logged_in = false
  Provera_sesije --> LiveTV : token važi
  Provera_sesije --> Neispravna_sesija : session_invalid = true
  Neispravna_sesija --> Settings : S (Log Out)
  Neispravna_sesija --> Lista_snimaka : P
  Login --> LiveTV : ENTER (200)
  Login --> Login : 400/401/503

  state LiveTV {
    direction LR
    [*] --> Gledanje
    Gledanje --> No_Signal : SIGNAL_LOST
    No_Signal --> Gledanje : SIGNAL_RESTORED
  }

  LiveTV --> Lista_kanala : L
  Lista_kanala --> LiveTV : ENTER / ESC / L
  LiveTV --> EPG_grid : G
  EPG_grid --> LiveTV : ENTER / ESC / G

  LiveTV --> Dijalog_cuvanja : REC stopped (user)
  Dijalog_cuvanja --> LiveTV : Save / ESC
  Dijalog_cuvanja --> Potvrda_odbacivanja : Odustani
  Potvrda_odbacivanja --> Dijalog_cuvanja : ESC
  Potvrda_odbacivanja --> LiveTV : ENTER (DELETE)

  LiveTV --> Settings : S
  state Settings {
    direction LR
    [*] --> Kategorije
    Kategorije --> Video : → / ENTER (Kvalitet slike)
    Video --> Kategorije : ESC
    Kategorije --> Audio : → / ENTER
    Audio --> Kategorije : ESC
    Kategorije --> Recordings_kat : → / ENTER
    Recordings_kat --> Kategorije : ESC
    Kategorije --> Potvrda_odjave : Log Out
    Potvrda_odjave --> Kategorije : ESC
    Recordings_kat --> Zakazi_termin : Zakaži
    Zakazi_termin --> Recordings_kat : ENTER / ESC
    Recordings_kat --> Zakazana_lista : Termini
    Zakazana_lista --> Recordings_kat : ESC
    Zakazana_lista --> Extend_dijalog : ENTER (snima se)
    Extend_dijalog --> Zakazana_lista : ENTER / ESC
  }
  Settings --> LiveTV : ESC / S (Kategorije)
  Potvrda_odjave --> Login : ENTER (logout)
  Recordings_kat --> Lista_snimaka : Lista snimaka

  LiveTV --> Lista_snimaka : P
  Lista_snimaka --> LiveTV : ESC
  Lista_snimaka --> Drop_down : ENTER
  Drop_down --> Lista_snimaka : ESC
  Drop_down --> Reprodukcija : Play
  Drop_down --> Copy_dijalog : Copy
  Drop_down --> Cut_dijalog : Cut
  Drop_down --> Potvrda_brisanja : Delete
  Copy_dijalog --> Lista_snimaka : ENTER / ESC
  Cut_dijalog --> Lista_snimaka : ENTER / ESC
  Potvrda_brisanja --> Lista_snimaka : ENTER / ESC

  state Reprodukcija {
    direction LR
    [*] --> Pusta
    Pusta --> Pauza : SPACE
    Pauza --> Pusta : SPACE
    Pusta --> Greska_kljuca : KEY_ERROR
  }
  Reprodukcija --> Lista_snimaka : ESC / ended

  note right of LiveTV
    Gledanje: ↑ ↓ · cifre · + - · M · I · R · SPACE
    QUALITY_CHANGED: banner + 3 s donje obaveštenje
    No Signal: ↑ ↓ · cifre · + - · M · S · P
    SCHEDULE_REMINDER otvara ReminderDialog iznad svega
    SCHEDULE_END_REMINDER otvara ExtendDialog iznad svega
  end note
  note right of Reprodukcija
    ← → (±5 s, 250 ms) · + - · M rade u Pusta i Pauza
  end note
```

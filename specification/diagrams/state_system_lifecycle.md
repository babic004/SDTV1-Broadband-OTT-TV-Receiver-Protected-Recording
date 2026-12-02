# Objedinjeni dijagram stanja sistema (v2.2)

```mermaid
%%{init: {"state": {"dividerMargin": 12, "padding": 10, "fontSize": 13}, "themeVariables": {"fontFamily": "Ubuntu, Noto Sans, DejaVu Sans, sans-serif", "fontSize": "13px"}}}%%
stateDiagram-v2
  direction LR

  state "1. Aplikacija — Router stek (web/js/router.js)" as UI_Router {
    direction LR
    [*] --> Provera_sesije
    Provera_sesije --> Login : logged_in=false
    Provera_sesije --> LiveTV : token važi
    Provera_sesije --> Neispr_sesija : session_invalid
    Neispr_sesija --> Settings : S
    Neispr_sesija --> Lista_snimaka : P
    Login --> LiveTV : ENTER

    state LiveTV {
      direction LR
      [*] --> Gledanje
      Gledanje --> No_Signal : SIGNAL_LOST
      No_Signal --> Gledanje : SIGNAL_RESTORED
    }

    LiveTV --> Lista_EPG : L / G
    Lista_EPG --> LiveTV : ENTER / ESC
    LiveTV --> Save_dlg : REC stop
    Save_dlg --> LiveTV : Save / ESC
    Save_dlg --> Potvrda_odb : Odustani
    Potvrda_odb --> Save_dlg : ESC
    Potvrda_odb --> LiveTV : ENTER

    LiveTV --> Settings : S
    state Settings {
      direction LR
      [*] --> Kategorije
      Kategorije --> Podmeni : ENTER / →
      Podmeni --> Kategorije : ESC
      Podmeni --> ExtendDialog : ENTER (snima se)
      ExtendDialog --> Podmeni : ENTER / ESC
    }
    Settings --> LiveTV : ESC / S
    Settings --> Potvrda_odj : Log Out (ESC nazad)
    Potvrda_odj --> Login : ENTER
    Podmeni --> Lista_snimaka : Snimci

    LiveTV --> Lista_snimaka : P
    Lista_snimaka --> LiveTV : ESC
    Lista_snimaka --> Meni_snimka : ENTER
    Meni_snimka --> Lista_snimaka : ESC / OK
    Meni_snimka --> Reprodukcija : Play

    state Reprodukcija {
      direction LR
      [*] --> Pusta
      Pusta --> Pauza : SPACE
      Pauza --> Pusta : SPACE
      Pusta --> Greska_klj : KEY_ERROR
    }
    Reprodukcija --> Lista_snimaka : ESC / ended
  }

  state "2–3. Pozadinske C++ MW mašine (LiveReceiver + PvrControl)" as MW_FSM {
    direction TB

    state "2. Live signal i ABR (LiveReceiver::LiveState)" as Live_FSM {
      direction LR
      [*] --> L_Idle
      L_Idle --> L_Akt : zap()
      state L_Akt {
        direction LR
        [*] --> Starting
        Starting --> Playing : ZAP_READY
        Starting --> NoSigNet : mreža >5s
        Starting --> NoSigKey : moof/mdat
        Playing --> NoSigNet : mreža >5s
        NoSigNet --> Playing : 0,5s OK
        Playing --> NoSigKey : ključ
        NoSigKey --> Playing : 2s OK
        Playing --> Starting : zap()
        NoSigNet --> Starting : zap()
        NoSigKey --> Starting : zap()
      }
      L_Akt --> L_Idle : Log Out
    }

    state "3. Snimanje (PvrControl::RecState)" as Pvr_FSM {
      direction LR
      [*] --> P_Idle
      P_Idle --> P_Akt : start() ≥500 MB
      state P_Akt {
        direction LR
        [*] --> Recording
        Recording --> Paused : SPACE
        Paused --> Recording : SPACE (p00x)
        Recording --> Rec_NoSig : SIGNAL_LOST
        Rec_NoSig --> Recording : RESTORED (p00x)
        Rec_NoSig --> Paused : SPACE
      }
      P_Akt --> P_Idle : finish()
    }
  }
```

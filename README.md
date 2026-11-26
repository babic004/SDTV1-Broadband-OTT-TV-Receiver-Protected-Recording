# Broadband OTT TV Receiver with Protected Recording

## O projektu

Projekat obuhvata razvoj softverskog Broadband OTT TV prijemnika sa podrškom za zaštićeno snimanje i reprodukciju televizijskog sadržaja. Radi se u okviru predmeta **Softver u digitalnoj televiziji**.

Visokonivovski izbor je Linux + Web. Planirane mogućnosti sistema obuhvataju reprodukciju TV programa uživo, pregled kanala i elektronskog programskog vodiča, kontrolu zvuka, snimanje sadržaja i zaštitu snimaka šifrovanjem.

Repozitorijum trenutno sadrži specifikaciju i projektne beleške. Implementacioni kod i detaljna arhitektonska dokumentacija još nisu u repozitorijumu.

## Organizacija repozitorijuma

```text
.
├── specification/       # Zahtevi, korisničke priče i prateća dokumentacija
├── tests/                # Rezervisano za automatizovane testove
├── scripts/              # Rezervisano za pomoćne skripte
├── AI_CONTEXT_G7.md      # Sažetak projektnog konteksta za nastavak rada
├── open-questions.md     # Otvorena projektna pitanja
├── TODO.txt              # Lista zadataka
├── .env.example          # Primer konfiguracije bez tajni
├── .gitignore
├── LICENSE
└── README.md
```

### `specification/`

Sadrži dokumente koji definišu zahteve i opseg sistema:

- `HLR.md` – zahtevi visokog nivoa.
- `FR.md` – funkcionalni zahtevi.
- `NFR.md` – nefunkcionalni zahtevi.
- `TR-SW.md` – tehnički i softverski zahtevi.
- `user-stories.md` i `user_story_G7.md` – korisničke priče.
- `traceability-matrix.md` – veza između zahteva i njihovih izvora/provera.
- `assumptions.md` – trenutno prihvaćene pretpostavke.

`AI_CONTEXT_G7.md` i `open-questions.md` su u korenu kako bi projektni kontekst i nerešena pitanja bili lako dostupni.

### `tests/` i `scripts/`

Ovi folderi su trenutno prazni. Sadrže `.gitkeep` fajlove kako bi ostali vidljivi u Git-u i na GitHub-u. Testovi i pomoćne skripte mogu se dodati kada počne implementacija.

## Trenutni obim repozitorijuma

U repozitorijumu trenutno nema `src/`, `architecture/` ni `deploy/` foldera. Zato još nema implementacije aplikacije, detaljnih arhitektonskih dijagrama niti konfiguracije za instalaciju. Ako budu potrebni, dodaju se kao zasebne celine uz prateću dokumentaciju.

Detaljne tehnologije, interfejsi, protokoli i način implementacije ostaju otvoreni dok se ne definišu kroz projektne zahteve i odluke.

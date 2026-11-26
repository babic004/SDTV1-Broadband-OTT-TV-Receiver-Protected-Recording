# Instrukcije za izradu projekata

**Dodatak projektnim uputstvima za predmet Softver u digitalnoj televiziji**

LLM alati mogu pomoći pri razumevanju zadatka, projektovanju, programiranju i testiranju. Student ili tim ostaje odgovoran za tehničke odluke i ispravnost rezultata. Na odbrani treba objasniti kako rešenje radi, zašto je tako projektovano i kojim dokazima je provereno.

Ovaj vodič daje smernice za rad, bez propisivanja gotove arhitekture. Merodavni su dodeljeni projektni zadatak i opšta uputstva za nastavu i ocenjivanje.

---

## 1. Od zahteva do arhitekture

**Redosled rada:** `slučaj upotrebe → zahtevi → specifikacija dizajna → implementacione iteracije → provera`

### Najpre definišite šta sistem treba da radi

Opišite korisnika, cilj, ulaze, izlaze i granice sistema. Ciljeve koje korisnik ima u radu sa rešenjem treba detaljno definisati (*user stories*). Zatim definišite zahteve, najpre visokog nivoa, koji sadrže:

1. zahteve koji proizilaze iz korisničkih ciljeva;
2. zahteve koji proizilaze od razgraničenja sistema;
3. zahteve koji proizilaze iz osnovnih tehničkih ograničenja (okruženje za razvoj i izvršavanje).

Zatim detaljno raspišite funkcionalne zahteve. Razdvojite obavezne funkcionalnosti od mogućih proširenja. Svakom važnom zahtevu dodelite oznaku, npr. `REQ-01`, i navedite kako ćete proveriti njegovo ispunjenje.

Izbegavajte zahteve poput „sistem treba da bude brz i pouzdan”. Navedite konkretnu operaciju, očekivani ishod i, gde je potrebno, merljiv kriterijum. Razmotrite ponašanje kada ulazna datoteka nedostaje, podaci nisu ispravni ili korisnik promeni izbor pre završetka prethodne operacije.

U okviru definisanja zahteva treba definisati i osnovne tehničke postulate i zahteve arhitekture i interfejsa (npr. koji se formati i standardi koriste, koji tip putanje signala, kako je softver raslojen, koji ključni interfejsi postoje i šta oni rade, koji osnovni moduli treba da budu razgraničeni, koji se dizajn šablon koristi za ponašanje ključnih delova, npr. *Model-View-Presenter* za aplikaciju i sl.).

> **Napomena:** LLM može pomoći da otkrijete nejasnoće. Ne treba da samostalno izmisli nedostajuće zahteve i predstavi ih kao deo zadatka.

### Zatim definišite kako ćete zahteve ostvariti

Specifikacija dizajna treba da poveže funkcionalne zahteve sa softverskim blokovima, interfejsima, stanjima i putanjama signala, razrađeno do nivoa detalja tako da se definišu svi potrebni moduli, njihovi interfejsi, stanja i tok interakcije. Koristite arhitekturne principe sa predavanja:

* **Slojevita arhitektura:** jasno razdvojite odgovornosti aplikacije, aplikativnog sloja (sa fokusom na DTV middleware) i platformskog sloja. Označite šta implementirate, šta preuzimate iz dostupnih biblioteka i šta simulirate. Monolitna aplikacija takođe treba da ima jasne unutrašnje slojeve.
* **Putanja signala i producer–consumer dizajn šablon:** pokažite kuda prolaze medijski podaci a kuda metapodaci, ko ih proizvodi i troši i ko upravlja baferima i resursima.
* **Asinhrone komande i događaji:** razlikujte prihvatanje zahteva od njegovog završetka. Razmotrite callback funkcije, greške, otkazivanje i isteke vremenskih kontrola.
* **Prilagođavanje platformi kroz interfejse:** objasnite kako izdvajate platformske zavisnosti od logike koju želite da zadržite prenosivom.

Ovi principi obrađeni su u lekcijama sa predavanja, posebno u modulima 5–7. Arhitekturni dijagram dopunite UML dijagramima sekvence ključnih operacija. Za operacije koje zavise od trenutnog stanja koristite dijagram stanja ili tabelu prelaza.

Naziv dizajn šablona nije dovoljan: objasnite koji problem rešava i gde se vidi u vašem rešenju. Dijagrami treba da odgovaraju stvarnim modulima i pozivima.

U sklopu dizajn specifikacije treba definisati i plan provere (*test specification*). Svaki test treba da bude povezan za funkcionalni zahtev koji se ispituje i da se definišu početni uslovi, koraci i očekivani rezultat koji treba da bude merljiv.

*Za individualni projekat isti postupak završava se detaljnom specifikacijom i planom provere; implementacija nije obavezna.*

---

## 2. Okruženja, biblioteke i alati: početne smernice

Razdvojite razvojno okruženje, u kome uređujete i prevodite kod, od izvršnog okruženja, u kome demonstrirate rad sistema. Sledeći predlozi služe kao polazne tačke. Izbor treba uskladiti sa zadatkom i obrazložiti.

### Mogući alati i načini organizacije rešenja

| Varijanta | Mogući razvojni alati | Smernice za izvršno okruženje |
| :--- | :--- | :--- |
| **Linux Monolit** | Linux/Ubuntu, C ili C++, GCC/Clang, CMake, debugger. | Jedna aplikacija sa razdvojenim odgovornostima. Za grafiku razmotrite DirectFB iz nastavnog materijala ili drugo dozvoljeno rešenje. Za reprodukciju može se razmotriti ugrađena biblioteka poput `libmpv`. |
| **Linux + Web** | Linux alati za native deo; HTML/CSS/JavaScript i razvojni alati pregledača za UI. | Definišite komunikacioni interfejs između web aplikacije i native funkcionalnosti. Za video razmotrite format pogodan za pregledač; npr. `hls.js` podržava HLS u kompatibilnim pregledačima. |
| **Android TV + TIF** | Android Studio ili SDK alati, odgovarajući JDK i Gradle, Kotlin/Java; NDK/CMake kada postoji native deo. | Android TV okruženje sa potrebnim TIF komponentama i TV aplikacijom. Za reprodukciju razmotrite Media3 ExoPlayer, uz proveru formata i stvarne podrške dekodera. |

Linux okruženje može biti fizički računar ili odgovarajuća virtuelna mašina. Android razvoj može biti zasnovan na lokalnom Android TV emulatoru. Rano proverite hardversku akceleraciju i dostupnost potrebnog izvršnog okruženja (Android Emulator dokumentacija).

Za implementaciju u skladu sa TIF proverite konkretan sistemski image, TV aplikaciju, TV Provider i mogućnost registracije svog ulaza. TIF ima posebne platformske pretpostavke i ograničenja (TIF dokumentacija).

### Korisni zajednički alati

* **Git:** male, pregledne izmene i povratak na prethodno ispravno stanje.
* **FFmpeg/ffprobe:** priprema i nezavisna inspekcija test-medija. `ffprobe` može prikazati podatke o kontejneru i medijskim tokovima.
* **Automatizovano pokretanje testova:** npr. `CTest` za CMake projekte, uz odgovarajuće test-alate za druge delove sistema.
* **Logovi i debugger:** razlikovanje greške u aplikaciji, komunikaciji, reprodukciji ili konfiguraciji okruženja.

> **Napomena:** Biblioteka za reprodukciju može preuzeti dekodiranje i prikaz, ali njena upotreba ne dokazuje da ste implementirali parsiranje metapodataka, skeniranje ili druge funkcionalnosti koje zadatak traži od vas.

---

## 3. Kako organizovati rad sa LLM-om

### Dajte modelu stabilan kontekst

U projektu održavajte kratak opis cilja, zahteve, aktuelni dizajn, komande za pokretanje i poznata ograničenja. Navedite izabrano okruženje, važne verzije i arhitekturne odluke. Ako alat može da čita projekat, uputite ga na konkretne datoteke. Pri novoj sesiji tražite da najpre proveri trenutno stanje. Nemojte se oslanjati isključivo na istoriju razgovora.

### Razdvojite analizu, projektovanje i implementaciju

**Primer početnog upita:**
> Pročitaj projektni zadatak. Izdvoji nejasnoće, granice sistema i pretpostavke. Predloži proverljive zahteve. Za sada nemoj pisati kod.

**Primer upita za dizajn:**
> Na osnovu ovih zahteva uporedi dve moguće arhitekture. Koristi principe sa predavanja. Objasni granice slojeva, interfejse, asinhrone događaje i upravljanje resursima. Navedi rizike i odluke koje treba da donesemo.

**Primer upita za jednu iteraciju:**
> Implementiraj samo `[konkretna funkcionalnost]` prema zahtevima `[oznake]` i dogovorenim interfejsima. Navedi datoteke koje menjaš, način provere i ograničenja. Ne proširuj obim bez obrazloženja.

### Radite u malim, proverljivim koracima

Najpre proverite rizične pretpostavke: da li se projekat prevodi, okruženje pokreće, interfejs može pozvati i test-medij reprodukovati. Zatim postepeno povezujte funkcionalnosti u celinu:

1. Odredite mali cilj i kriterijum završetka.
2. Pregledajte predloženu izmenu pre prihvatanja.
3. Prevedite i pokrenite relevantne testove.
4. Proverite ponašanje u izvršnom okruženju.
5. Sačuvajte ispravnu verziju i ažurirajte dokumentaciju.

Kod pristupa poznatog kao *vibe coding* posebno pazite da brzina generisanja ne zameni razumevanje. Kada se pojavi greška, modelu dajte tačnu komandu, poruku greške, očekivano ponašanje i relevantan log. Tražite dijagnozu pre veće prepravke.

Ne menjajte zahtev samo da bi trenutna implementacija ili test prošli. Proveravajte sumnjive API-je u dokumentaciji verzije koju stvarno koristite.

U timu delite zahteve i ugovore interfejsa. Tri paralelna razgovora sa LLM-om ne smeju proizvesti tri neusklađene arhitekture. Nakon završetka veće celine ili iteracije generišite takozvanu *handover* arhivu sa kojom se bez nedoumica može nastaviti rad u novom kontekstu ili u potpuno drugačijem LLM okruženju.

---

## 4. Formalizujte proveru i sačuvajte dokaze

Plan testiranja treba kreirati u sklopu definisanja zahteva i on se može dopunjavati kroz iteracije. Za svaki važan test navedite:

`oznaku testa → zahtev koji proverava → preduslove i ulaz → korake → očekivani rezultat → stvarni rezultat i dokaz`

Razlikujte:
* **jedinične testove** pojedinačnih funkcija i modula;
* **integracione testove** međusobnog rada komponenti;
* **testove prihvatanja** korisničkih scenarija u ciljnom okruženju.

Pored normalnog rada, proverite neispravne ili nepotpune ulaze, neuspešne operacije i ponovljene promene korisničkog izbora. Tamo gde postoje asinhroni pozivi proverite šta se dešava ako novi zahtev stigne pre završetka prethodne operacije.

Očekivani rezultat izvodite iz zahteva i poznatih test-podataka. Test koji je LLM generisao zajedno sa implementacijom može ponoviti istu pogrešnu pretpostavku; zato koristite i nezavisnu proveru gde je dostupna.

Jasno razlikujte: **uspešno**, **neuspešno**, **nije izvršeno** i **nije moguće proveriti**. Uspešno prevođenje nije dokaz funkcionalne ispravnosti. Prikazana lista kanala nije dokaz reprodukcije, a reprodukcija jednog fajla nije dokaz ispravnog otkrivanja svih servisa.

Za ponovljivost sačuvajte verzije, komande, identitet test-podataka i relevantne rezultate. Pred demonstraciju pripremite provereni scenario koji se može ponoviti bez dodatnog podešavanja.

---

## 5. Tehnologije, biblioteke i API-ji prema vrsti zadatka

Pregled dopunjuje kratke smernice za izbor okruženja. Navedene tehnologije su mogući izbori, a ne spisak biblioteka koje sve treba uključiti. Birajte prema zahtevima zadatka i objasnite ulogu izabrane komponente u arhitekturi. Imena API-ja služe kao polazne tačke za istraživanje zvanične dokumentacije; tačne potpise i dostupnost proverite za korišćenu verziju.

Razvoj i izvršavanje nisu isto: editor i LLM mogu raditi na Windows računaru, dok se Linux aplikacija izvršava u Linux okruženju, a Android APK na odgovarajućem Android TV sistemu. Za individualni projekat ovaj pregled služi za obrazlaganje projektovanog rešenja; ne uvodi obavezu implementacije.

### Zajedničko za sve varijante

| Oblast / uloga | Tehnologije i biblioteke | API-ji i pojmovi za istraživanje | Napomena za izbor i proveru |
| :--- | :--- | :--- | :--- |
| **Specifikacija i dizajn** | Markdown ili dokument, UML/Mermaid, Git. | Oznake zahteva; blok-dijagram, sekvencni dijagram i dijagram stanja; pregled izmena. | Održavajte vezu između zahteva, interfejsa, koda i testova. Dijagrami treba da prikazuju vaše rešenje. |
| **Prenosiva DTV logika** | C/C++ prema zadatku; standardna biblioteka i sopstveni moduli. | Čitanje datoteka, TS paketi, PID, PAT/PMT/SDT/EIT; javni interfejsi modula i povratni kodovi. | Odvojite parsiranje i model servisa od UI-ja i konkretnog playera. Gotov player nije dokaz sopstvene implementacije parsera. |
| **Test-mediji i nezavisna provera** | `ffprobe`; FFmpeg za pripremu test-sadržaja; TSDuck za streaming i DVB Inspector za pregled TS datoteka. | `ffprobe -show_programs -show_streams`; programi, tokovi, kodeci i vremenske oznake. | Zabeležite poreklo, kontrolnu sumu i očekivani sadržaj uzorka. Razlikujte sintetički uzorak od stvarnog snimka multipleksa. |
| **Prevođenje i testiranje** | CMake/CTest za native deo; Git; debugger i logovi. | `CTest`; jedinični, integracioni i testovi prihvatanja; alati za proveru memorije gde su dostupni. | Testove vezujte za zahteve. Odvojite grešku funkcionalnosti od problema izvršnog okruženja. |

### Linux Monolit

| Oblast / uloga | Tehnologije i biblioteke | API-ji i pojmovi za istraživanje | Napomena za izbor i proveru |
| :--- | :--- | :--- | :--- |
| **Razvoj i izvršavanje** | Linux/Ubuntu; GCC ili Clang, CMake; fizički računar ili VM. | Native izvršna datoteka, biblioteke za povezivanje, procesi i niti. | Proverite da izabrani grafički i audio izlaz rade u konkretnom Linux okruženju. |
| **Grafika i korisnički unos** | DirectFB iz nastavnog materijala, ako je izabran ili zahtevan zadatkom. | `DirectFBInit`, `DirectFBCreate`, `IDirectFBSurface`, `IDirectFBEventBuffer`. | Grafika i ulazni događaji su odvojeni od dekodiranja videa. Dostupni DirectFB backend i verzija zavise od instalacije. |
| **Reprodukcija** | `libmpv`; moguća alternativa je GStreamer. | `libmpv`: `mpv_create`, `mpv_initialize`, `mpv_command_async`, `mpv_wait_event`; render API po potrebi. | Izaberite jedan playback pristup. Upravljanje playerom i uklapanje njegovog video izlaza u grafiku zahtevaju proveru kompatibilnosti. |
| **Saradnja modula i resursi** | Pozivi funkcija unutar procesa; POSIX niti i sinhronizacija ako su potrebne. | `pthread_create`, mutex/condition variable; red poruka, callback i otkazivanje operacije. | Monolit ne znači jedna funkcija ili jedna nit. Definišite vlasnika playera, bafera i stanja; ne blokirajte obradu unosa. |

### Linux + Web

| Oblast / uloga | Tehnologije i biblioteke | API-ji i pojmovi za istraživanje | Napomena za izbor i proveru |
| :--- | :--- | :--- | :--- |
| **Korisnički interfejs** | HTML, CSS i JavaScript; savremeni pregledač i DevTools. | DOM, `addEventListener`, `KeyboardEvent`, prikaz stanja. | UI prosleđuje korisničke namere i prikazuje rezultate. TS parsiranje i upravljanje uređajem ne treba automatski prebaciti u UI. |
| **Komande i metapodaci** | Lokalni servis sa HTTP/JSON interfejsom; Fetch API. | `fetch`, `Request`/`Response`, JSON; WebSocket ako su potrebni dvosmerni događaji. | Dogovorite format zahteva, odgovora i grešaka; obradite asinhroni redosled. Vodite računa o origin/CORS pravilima. |
| **Alternativni native most** | Ekstenzija pregledača i Chrome Native Messaging, ako birate taj model. | `chrome.runtime.connectNative`, native host manifest, poruke u definisanom formatu. | Ovo je API ekstenzije, ne obične web stranice. Ne mora se koristiti zajedno sa lokalnim HTTP servisom. |
| **Video u pregledaču** | HTML `<video>`; HLS i `hls.js` u podržanim pregledačima. | `HTMLMediaElement`; Media Source Extensions, događaji playera. | Proverite kontejner i kodeke. Ne pretpostavljajte da pregledač neposredno reprodukuje proizvoljan DVB multipleks. |
| **Priprema i posluživanje medija** | FFmpeg i mali HTTP server; pomoćni servis može biti u Python-u ili Node.js-u, ako je dozvoljeno. | HLS playlist i segmenti; putanje, URL-ovi i životni ciklus medijske sesije. | Transkodiranje koristite samo kada je potrebno. Web komandni interfejs i tok video podataka imaju različite uloge; razdvojite ih u dizajnu. |
| **Integracija i dijagnostika** | DevTools: Console i Network; native logovi, debugger; automatizacija UI-ja po potrebi. | HTTP statusi, logovi zahteva i događaja, identitet aktivne operacije. | Prvo proverite servis bez UI-ja, zatim komunikaciju i ceo scenario. Python/Node pomoćni server ne određuje jezik DTV middleware-a. |

### Android TV + TIF

| Oblast / uloga | Tehnologije i biblioteke | API-ji i pojmovi za istraživanje | Napomena za izbor i proveru |
| :--- | :--- | :--- | :--- |
| **Razvoj i prevođenje** | Android Studio ili komandni SDK alati, Kotlin/Java, JDK i Gradle; NDK/CMake za C/C++. | `assembleDebug`, APK, ABI; `externalNativeBuild` kada se koristi NDK. | Uskladite verzije alata. Android native kod prevodi NDK; običan Linux build nije Android biblioteka. |
| **Izvršno okruženje** | Android TV emulator. | ADB; sistemske feature deklaracije, `TvInputManager`, TV Provider i TV aplikacija. | Običan telefon nije zamena za provereno TV okruženje. Proverite image, registraciju ulaza, dozvole i stvarnu dostupnost TV komponenti. |
| **TV ulaz i sesija** | `TvInputService` / `Session`, sistemska TV aplikacija. | `onCreateSession`, `onTune`, `onSetSurface`, `onSetStreamVolume`, `onRelease`. | TIF `onTune` predstavlja zahtev za aktiviranje servisa, ne nužno RF podešavanje. Ispravno obradite `Surface` i životni ciklus sesije. |
| **Kanali i programski podaci** | `TvContract`, TV Provider i `ContentResolver`. | `TvContract.Channels`, `TvContract.Programs`; `query`, `insert`, `update`. | Povežite stabilni identitet servisa sa Android redom kanala. Ponovna sinhronizacija ne treba da pravi duplikate. |
| **Dekodiranje i prikaz** | Media3 ExoPlayer, `Surface` koji dostavlja TIF. | `ExoPlayer.Builder`, `setMediaItem`, `prepare`, `setVideoSurface`, događaj prvog prikazanog frejma. | Podrška kontejneru nije isto što i podrška konkretnom kodeku. `notifyVideoAvailable` vezujte za stvaran prikaz, ne samo uspešan poziv `onTune`. |
| **Veza sa native middleware-om** | JNI i Android NDK, kada postoji C/C++ deo. | `System.loadLibrary`, JNI funkcije, prenos podataka i native handle objekti. | JNI je most između slojeva. Odredite vlasništvo nad memorijom, niti i redosled oslobađanja resursa. |
| **Instalacija i provera** | ADB, Logcat, Android test-alati i native testovi. | `adb install -r`, `adb logcat`, `dumpsys tv_input` gde je dostupan. | Registracija ulaza, publikovanje kanala i stvarna reprodukcija su odvojene provere. Sačuvajte logove i verziju sistemskog image-a. |
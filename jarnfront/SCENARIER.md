# Skapa ett eget krig

Ett scenario beskriver ett enskilt slag. Flera scenarier kan ingå i samma fälttåg. Använd en textfil i UTF-8 med ändelsen .front. En fil kan köras direkt som argument till jarnfront. Du kan ange upp till fyra filer. Därutöver finns en plats för kartverkstadens egen karta.

## 1. Ett litet exempel

Kopiera blocket till dalen.front och kör `jarnfront dalen.front`.

~~~text
front 1 6 6 3
title Dalen
brief Håll byn i mitten och evakuera befolkningen vid C2.
map 7 5
.F.^.F.
...^...
.--T--.
..F.F..
.^...^.
side 0 A3 Väster
side 1 G3 Öster
site D3 2 Torget
village C2
type f foot 3 1 6 2 4 Vakt
type b gun 2 2 5 1 3 Bågskyttar
unit 0 f B3
unit 0 b A2
unit 1 f F3
unit 1 b G4
~~~

## 2. Filformat

- Första raden anger formatversion 1, rundgräns 1–60, depåns räckvidd 1–40 och engångspoäng per by 0–50.
- title och brief anger rubrik och uppdrag. Håll dem korta, helst under 30 respektive 115 tecken.
- map anger bredd 3–18 och höjd 3–14. Sedan följer exakt angivet antal rader och tecken. Använd A1 för övre vänstra rutan. Rad 2, 4 och följande jämna rader är förskjutna åt höger.
- side anger sida 0 eller 1, depåruta och namn. Sida 0 börjar. Vid solospel styr datorn sida 1.
- site anger ruta, poäng per hel runda 1–20 och namn. Minst ett mål krävs. village anger en ruta för evakuering. Depåer, mål och byar behöver varsin ruta.
- type anger valfritt unikt id, roll, rörelsepoäng 1–12, räckvidd 1–8, anfall 1–15, försvar 0–10, ammunition 1–30 och visningsnamn. Definiera typen före första användning.
- unit anger sida, typ-id och koordinat. Varje sida behöver minst ett förband. Högst 60 totalt. Ett förband per ruta. Landväg krävs mellan alla depåer, enheter och mål. Kartkontrollen tar inte hänsyn till en enskild typs hastighet.
- ambusher har samma format som unit och ersätter motsvarande rad. Det placerar ett förband på sida 1 i bakhåll tills den sidan börjar sin första tur. Endast foot eller scout i skog eller bebyggelse kan markeras. Exemplet `ambusher 1 i F3` från Dimdalen gäller en infanterityp med id i.
- Tomrader och rader som börjar med # utanför kartan ignoreras.

| Tecken | Terräng | Kostnad | Skydd |
| --- | --- | --- | --- |
| . | Öppen mark | 1 | 0 |
| - | Väg | 1 | 0 |
| = | Bro | 1 | 0 |
| F | Skog | 2, pansar 3 | 2 |
| ^ | Höjd | 2 | 1 |
| T | Bebyggelse | 1 | 2 |
| ~ | Vatten | Oframkomligt | 0 |

## 3. Skapa olika epoker

Grundrollerna styr beteendet. Namn och numeriska värden väljer du per scenario. Rollen foot får +1 vid anfall mot bebyggelse. armor går långsammare i skog. scout kan fortsätta genom fiendens kontrollzon. gun kan skjuta på avstånd, halverar terräng- och skyddsbonusen, får ingen moteld som försvarare och kan inte skjuta efter förflyttning. En bågskytt med rollen gun visas med samma symbol som ett artilleriförband. Alla typer använder samma abstrakta ammunitionssystem.

För att byta tidsperiod kan du göra en kopia av Rönnhed och ändra typer, sidor, platser och uppdrag. En annan karta kräver ingen omkompilering. Nya rörelsesätt, flyg, sjöstrid och andra segerregler kräver i dag ändringar i motorn.

## 4. Kontrollera balansen

Kör `./sim min.front` från den byggda källkatalogen. Resultatet visar poäng efter varje sidbyte, kartnamn, vinnarsida (2 betyder oavgjort) och antal order. Två identiska körningar ger samma resultat. Växla båda sidornas nummer på side och unit för att byta startordning. Flytta eventuella förberedda bakhåll till den nya försvararen. Kontrollera om spelaren får flera rimliga öppningar, om båda sidor kan nå ett mål innan det avgörs och om ett enskilt förband alltid dominerar. Provspela även själv.

## 5. Egna fälttåg

Kopiera katalogen `campaign` i källkoden eller `/usr/share/jarnfront/campaign` från Debianpaketet. Lägg 2–12 filer med ändelsen .front i den egna katalogen. Använd tvåsiffriga nummer i filnamnen. Spelet sorterar filerna i bokstavsordning. Starta med `jarnfront --campaign-dir "$HOME/min-kampanj"`.

Varje karta måste ha exakt samma kombinationer av sida, kärnförbandsnummer och roll. Efter första slaget måste det också finnas minst ett lokalt förband per sida. Det garanterar att nästa slag går att spela även efter en total förlust av kärnförbanden. Placering och typnamn får ändras. De positioner som tillhör förlorade förband lämnas tomma.

~~~text
leader 0 steady Liv Berg
leader 1 mentor Nils Falk
unit 0 i B3
profile B3 1 65 6
~~~

Raderna förutsätter att typen i redan finns. Ange profile direkt efter unit eller ambusher på samma ruta. Skriv ruta, förbandsnummer 0–999, moral 0–100 och erfarenhet 0–99. Exemplet skapar kärnförband 1 med 65 moral och veteranstatus. Noll anger ett lokalt förband. Utan profil startar förbandet som lokalt med 80 moral och noll erfarenhet. Efter första slaget tar överlevande kärnförband med sig sina värden från föregående slag.

Befäl anges med leader, sida, egenskap och namn. Välj steady, mentor eller logistics. Fälttågets befälsval gäller för hela serien och har företräde framför kartornas egna namn och egenskaper. Redigera förbandsprofiler och fälttågsordning i textfiler. Den grafiska kartverkstaden arbetar med fristående slag.

## 6. Städer, byar och sjukhus i 0.4

Varje T ger 600 invånare, tre mat och tre vatten. Inom två rutor från en depå finns ett sjukhus. En by markerad med village får i stället 200 invånare, två mat, två vatten och inget sjukhus, även om den står på T. Ange egna värden i en textfil efter kartan. Här är två rader från Vadstället.

~~~text
district B3 840 2 2 1
district D4 180 2 1 0
~~~

Ange koordinat, invånare (1–50 000), mat (0–6), vatten (0–6) och sjukhus (1 för ja, 0 för nej). Rutan måste vara en by eller T. En ort kan bara ha en sådan rad. Kartverkstaden bevarar värdena så länge orten finns kvar. Ett mål på en bro ger inga poäng medan bron är förstörd. I egna fälttåg behöver samma politiska sida behålla sitt nummer på alla kartor.

# Från Open Panzer till en fristående motor

## 1. Iakttagelser i originalprojektet

Genomgången gäller [edtau/openpanzer, 65dcb0f](https://github.com/edtau/openpanzer/tree/65dcb0f54cf5f21a986f2be1a487e8b742b2c213). I [js/ai.js](https://github.com/edtau/openpanzer/blob/65dcb0f54cf5f21a986f2be1a487e8b742b2c213/js/ai.js) är updateObjectives och performMove tomma. I performAttack nollställs jämförelsen av förluster och träffar för varje kandidat. En senare kandidat kan därför ersätta ett bättre val. [js/game.js](https://github.com/edtau/openpanzer/blob/65dcb0f54cf5f21a986f2be1a487e8b742b2c213/js/game.js) kopplar AI:n till lokala datorspelare.

[Spelreglerna](https://github.com/edtau/openpanzer/blob/65dcb0f54cf5f21a986f2be1a487e8b742b2c213/js/gamerules.js) innehåller redan rörelsekostnader, kontrollzoner, underhåll och stridsberäkningar. [Scenarioladdaren](https://github.com/edtau/openpanzer/blob/65dcb0f54cf5f21a986f2be1a487e8b742b2c213/js/scenarioloader.js) läser XML med synkron XMLHttpRequest och [sparfunktionen](https://github.com/edtau/openpanzer/blob/65dcb0f54cf5f21a986f2be1a487e8b742b2c213/js/gamestate.js) använder localStorage. Originalet kunde redan köras i en webbläsare på Linux. En fristående motor förenklar automatiska partier, egna kartor och installation som skrivbordsprogram.

## 2. Beslut i Järnfront

Järnfront använder nyskriven C++17 med SDL2 för inmatning och fönster och Cairo för ritning. Verktygen kunde byggas och testas på Debian 13 amd64 i arbetsmiljön. Rust fanns inte förinstallerat. Inga prestandajämförelser mellan språken har gjorts. KLART OS anger Debian 13 amd64 med labwc och Wayland i sitt [projekt](https://github.com/edtau/dev-klart-os). Spelet är fristående från distributionens ISO.

| Del | Ansvar | Nytta |
| --- | --- | --- |
| Scenario | Läser, validerar och skriver filer | Kartor och förband kan bytas utan att bygga om programmet |
| Game | Tillåtna order, strid, kontroll och poäng | Samma regler för dator, människa och simulering |
| Game::think | Beräknar kostnad till mål och värderar möjliga handlingar | Kan säkra mål, understödja anfall, evakuera och välja skydd |
| Session | Logg av order med deterministisk återuppspelning | Ångra, spara och kontrollera att partier går att återskapa |
| App, Board och kartverkstad | SDL2, koordinater, gränssnitt och redigering | Motorn kan också köras utan grafik |

Den aktiva sidan väljer en gång per förband mellan att stå kvar eller flytta. Därefter kan förbandet anfalla, evakuera, ta skydd, spana eller förbereda bakhåll beroende på roll och terräng. Dijkstras algoritm hittar billigaste tillåtna väg. Fiendens kontrollzon stoppar vanlig rörelse. Försörjning räknas separat som antal rutor från depån. Ett förband som håller en hotad ruta kan hålla förbindelsen öppen.

Träffar är förutsägbara. Styrkeförluster minskar anfallsvärdet, terrängen påverkar försvaret och två angränsande förband ger flankbonus. Moteld från en överlevande, beväpnad försvarare inom räckvidd beräknas efter träffen. Samma funktion används för förhandsvisning och verkställande.

## 3. Siktregler i version 0.2

Båda sidor har en egen bild av slagfältet med synliga rutor, förbandsobservationer och händelser. Appen och datorns beslutsfunktion använder Game::observed. En osedd enhet deltar inte i planering, riskvärdering eller försörjningsprognoser. Motorn kontrollerar verkliga förhållanden när ordern utförs. Kartans terräng, depåer, målens ägare, poäng och genomförda evakueringar är offentliga. Kartverkstaden visar scenariots utgångsläge. Sparfilen innehåller hela scenariot och orderhistoriken.

Vid rörelse uppdateras sikten efter varje steg. I en fiendezon stannar vanliga förband. Ett ännu dolt bakhåll avslutar även en spanares rörelse. Vid flera möjliga bakhåll skjuter det första förbandet i scenarioordningen. Sikt mellan två hexagoner räknas längs en linje mellan deras mittpunkter, med en bestämd avrundningsregel vid kanter. Se [sight.cpp](src/sight.cpp).

[Tester av krigsdimma](tests/fog.cpp) jämför bland annat två kartor där enda skillnaden är en osedd fiendes placering. De kontrollerar identiska pixlar, rörelsekostnader, beräknad försörjning och första AI-order. De prövar även utgångna observationer, indirekt eld, bakhåll, ångra och sparfiler. Dessa prov täcker ett urval av spelsituationer.

## 4. Balansprov

Programmet balance varierar fyra förbands placeringar och spelar varje giltig uppställning med båda turordningarna. Vinnaren redovisas med den ursprungliga sidans nummer. Dimdalen är en separat övningskarta som testas med och utan spaning och ingår inte i serien.

| Karta | Uppställningar | Partier | Sida 0 vann | Sida 1 vann | Oavgjort |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Sundets broar](tests/01-sund.csv) | 210 | 420 | 303 | 99 | 18 |
| [Gränspasset](tests/02-pass.csv) | 144 | 288 | 162 | 126 | 0 |
| [Slaget vid Rönnhed](tests/03-hed.csv) | 144 | 288 | 137 | 151 | 0 |

I en tidig 0.2-körning vann Västra kåren 337 av 420 partier på brokartan. När AI:n lät spanare agera före artilleriets omgruppering sjönk siffran till 303. I slutversionen är kartan fortfarande snedfördelad. I Gränspasset vann sidan som började bara 42 av 288 gånger. Se därför även på turordning när en karta ändras. Båda sidor använder samma deterministiska AI. Resultaten mäter inte en spelares vinstchans.

## 5. Prioritering för fortsatt utveckling

1. **Moral och reträtt.** Pröva om pressade förband kan retirera och omringade förband ge upp. Mät hur ofta utplåning avgör ett slag trots en stor poängledning för den förlorande sidan.
2. **Kampanjer.** Koppla flera filer med villkor för seger, reträtt och evakuering. Spara erfarna kärnförband, skador och förstärkningsbudget. Verifiera med ett trestegsfälttåg där nederlag leder vidare.
3. **Fler uppdrag.** Inför fördröjningsstrid, eskort till utgångspunkt och överlevnad som egna segerregler. I dag är evakuering en enskild order på byns ruta.
4. **Regelpaket per epok.** Separera sikt, vapenverkan och förflyttning från de fyra grundrollerna. Lägg till individuella symboler, sjö- och luftlager, väder och större kartor först när regelpaketen klarar regressionstesterna.
5. **Vidare portning.** Prioritera de delar av originalets kampanjflöde och utrustningssystem som behövs. Originalets sparfiler, XML-kartor, grafik, musik, förbandsdatabas och kampanjer ingår inte. Ingen automatisk konvertering har gjorts.

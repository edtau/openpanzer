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

Den aktiva sidan väljer en gång per förband mellan att stå kvar eller flytta. Därefter kan förbandet anfalla, evakuera eller ta skydd. Dijkstras algoritm hittar billigaste tillåtna väg. Fiendens kontrollzon stoppar vanlig rörelse. Försörjning räknas separat som antal rutor från depån. Ett förband som håller en hotad ruta kan hålla förbindelsen öppen.

Träffar är förutsägbara. Styrkeförluster minskar anfallsvärdet, terrängen påverkar försvaret och två angränsande förband ger flankbonus. Moteld från en överlevande, beväpnad försvarare inom räckvidd beräknas efter träffen. Samma funktion används för förhandsvisning och verkställande.

## 3. Balansprov

Programmet balance varierar fyra förbands placeringar per karta och kör varje giltig uppställning med båda turordningarna. Det är samma deterministiska AI i varje match. Vinnaren redovisas med den ursprungliga sidans nummer även när startordningen växlar.

| Slutversion | Uppställningar | Partier | Sida 0 vann | Sida 1 vann |
| --- | ---: | ---: | ---: | ---: |
| Sundets broar | 210 | 420 | 303 | 117 |
| Gränspasset | 144 | 288 | 144 | 144 |
| Slaget vid Rönnhed | 144 | 288 | 90 | 198 |

I ursprungliga Gränspasset vann Nordarmén 288 av 288. Två försvarare fick anfall 7 och försvar 4 i stället för 6 respektive 2. Det utjämnade serien. I standarduppställningen vann Dalvakten fortfarande med båda turordningarna. Gränspasset är därför ett bra första försvarsscenario. I Sundets broar vann Östra kåren båda standardpartierna trots att den sidan vann färre matcher över alla varianter. I Rönnhed vann den som började i de två standardpartierna.

Serien är ett sätt att hitta snedfördelningar i just dessa uppställningar. Den mäter inte en spelares vinstchans. AI:n har full information, bedömer en order åt gången och kan göra svaga långsiktiga val. Kartornas balans behöver också provas av människor.

## 4. Prioritering för fortsatt utveckling

1. **Spaning och dold information.** Låt AI och spelare se samma upptäckta enheter. Spara senast kända position och observationsrunda. Begränsa ångra när en ny fiende upptäcks.
2. **Kampanjer.** Koppla flera filer med villkor för seger, reträtt och evakuering. Spara erfarna kärnförband, skador och förstärkningsbudget. Verifiera med ett trestegsfälttåg där nederlag leder vidare.
3. **Fler uppdrag.** Inför fördröjningsstrid, eskort till utgångspunkt och överlevnad som egna segerregler. I dag är evakuering en enskild order på byns ruta.
4. **Regelpaket per epok.** Separera sikt, vapenverkan och förflyttning från de fyra grundrollerna. Lägg till individuella symboler, sjö- och luftlager, väder och större kartor först när regelpaketen klarar regressionstesterna.
5. **Vidare portning.** Prioritera de delar av originalets kampanjflöde och utrustningssystem som behövs. Originalets sparfiler, XML-kartor, grafik, musik, förbandsdatabas och kampanjer ingår inte. Ingen automatisk konvertering har gjorts.

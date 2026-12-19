# Järnfront 0.4.0

Ett fristående turbaserat strategispel och en motor för två sidor. Svenskt gränssnitt, lokala sparfiler och inga nätanrop. De fyra fristående slagen och de tre slagen i fälttåget Västerleden är påhittade. Alla regler och all grafik i denna version är nyskrivna.

## 1. Starta på KLART OS

Paketet är byggt för Debian 13 på amd64. Kör i katalogen med paketet.

~~~sh
sudo apt install ./jarnfront_0.4.0-1_amd64.deb
jarnfront
~~~

Paketet installerar en vanlig programgenväg med namnet Järnfront, en ikon, fyra scenarier och ett fälttåg. Det ändrar inga inställningar i KLART OS. Om beroenden saknas behöver apt tillgång till en paketkälla. När spelet är installerat fungerar det utan internet. Avinstallera med `sudo apt remove jarnfront`. Personliga filer ligger kvar.

Samma kommando uppgraderar version 0.1, 0.2 eller 0.3. Äldre sparpartier behåller sina regler. JF1 har öppen karta och JF2 har krigsdimma. JF3 har moral och erfarenhet. Nya partier använder JF4 med civilbefolkning och politiska följder. Ett fälttåg sparas i formatet JFC1 med alla kartor och tidigare order.

På en annan Linuxdistribution för x86-64 kan du prova det fristående arkivet. Packa upp det och kör `./jarnfront --campaign` i katalogen. Det kräver en kompatibel glibc (bygget gjordes på Debian 13), libstdc++, SDL2, Cairo och DejaVu Sans. Vid äldre systembibliotek kan du bygga från källkod enligt avsnitt 4.

## 2. Spela Västerleden

Tryck **M → Fälttåg → Starta fälttåget** eller kör `jarnfront --campaign`. Klicka på befälens namn innan start för att välja deras egenskaper. Den blå sidan börjar. Välj tvåspelarläge i M-menyn före start för att turas om vid samma dator.

| Slag | Rundor | Uppgift |
| --- | ---: | --- |
| Vadstället | 4 | Håll övergången vid E3 och kvarnen vid E5. Evakuera byn vid D4. |
| Signalhöjden | 5 | Kontrollera höjden vid F4 och posteringen i söder. |
| Den sista hamnen | 7 | Säkra kajen, stationen och magasinet innan rundorna tar slut. |

**Tryck P** för att se egna förband, moral, erfarenhet, reträtter och fångar. Kärnförband har nummer med #. De behåller styrka och erfarenhet mellan slagen, fyller på ammunition och återhämtar 20 moral, högst 100. Utslagna och tillfångatagna kärnförband försvinner för resten av fälttåget. Lokala förband hör till en enda karta.

Öppna slagrapporten när slaget är slut. Klicka på **Fortsätt till nästa slag** även efter ett nederlag. Varje seger ger två fälttågspoäng. Vid oavgjort får båda en poäng. Slagets kartpoäng avgör enbart det enskilda slaget. Rapporten visar slutresultatet efter sista slaget.

**Spara med F5** utanför rapporten och ladda med F9. Spelet har en gemensam sparplats för fälttåg och fristående slag. Att spara ett nytt parti ersätter det gamla. Ingen automatisk sparning sker.

### Civilrapport och följder för fälttåget

**Prova i Vadstället.** Välj infanteriet på B3 och tryck **C**. Välj Hjälp för att fylla sjukhusets förråd. Ångra med U om du i stället vill använda infanteriet för att ta vadet. Välj ett förband på eller intill en plats för att ge en civil order. Varje insats avslutar förbandets tur och kostar en förnödenhet. Båda sidor ser läget i orterna och flyktinggruppernas positioner.

| Order | Effekt |
| --- | --- |
| Hjälp | Vid låga förråd eller vårdbehov får orten upp till tre mat och tre vatten, högst sex av vardera. Upp till 25 invånare får vård. Lokalt stöd ökar med 20 och anseendet med två. |
| Laga | Bygg upp en ort eller bro ett steg. Ger 15 i lokalt stöd och två i anseende. |
| Vårda | Ett sjukhus i drift återställer upp till tre styrka hos det valda förbandet. Det förbrukar ett vatten. |
| Bostad | Vid den egna depån får upp till 250 människor från tidigare slag bostad. Ger tre i anseende. |

**Mat och vatten.** Efter varje hel runda konsumerar oskadade orter en mat på udda rundor och ett vatten utom var tredje runda. Skadade orter förbrukar båda varje runda. När något tar slut sjunker stödet för båda sidor med fem och upp till en fjärdedel av invånarna flyr. Sjukhus med fungerande försörjning behandlar upp till 40 invånare per runda. Siffran för vårdbehov ingår i antalet boende.

**Skador.** Ett anfall eller bakhåll mot ett förband i en ort eller på en bro kan ge ett skadesteg. Moteld ger inget ytterligare skadesteg. ! visar skada och × förstörd plats. Vid två skador stänger sjukhuset och bebyggelsens terrängskydd är borta. En förstörd bro ger inga målpoäng och stoppar rörelse in på rutan, reträtt dit, försörjning och flyktinggrupper. Förband som redan står där får lämna bron. H markerar sjukhus och › visar antal människor på väg.

**Flyktingströmmar.** E på en markerad by ger kartpoäng direkt. Gruppen går sedan mot din depå. När den kommer fram får du fyra i anseende. Grupper som flyr vid skada eller brist väljer depån med kortast hexavstånd, blå vid lika avstånd. De följer kortaste öppna landväg upp till två rutor per runda oberoende av förband. Saknas en väg väntar gruppen. C → Flyktingströmmar visar läget. Grupper som är kvar när slaget slutar hamnar i läger vid nästa slags depåer.

**Lokalt stöd och politik.** Anfall mot bebodda orter sänker angriparens lokala stöd med 25. Vid högst 25 stoppar partisaner den sidans underhåll genom orten, markerat P. Anfall som skadar bebodda orter kostar fem i anseende, därefter ett per anfall i ruinerna. Skador på broar och tomma orter kostar två. Anseendet följer med och ändrar nästa kartas startstöd från 50 med högst 25 åt vardera hållet. Varje kvarvarande skadesteg binder en av båda sidors fem förnödenheter i nästa slag. Minst två blir kvar.

**Slutresultat.** Minst tio mer i anseende än motståndaren ger tre extra fälttågspoäng en enda gång, efter sista slaget. Du kan alltså vinna två av tre slag och ändå förlora med 4–5. Fristående slag avgörs som tidigare. P visar resultatet.

### Moral och befäl

- Moral är 0–100. Vid mindre än 45 förlorar förbandet en anfallspoäng. Vid 20 eller lägre råder panik. Förbandet får då ta skydd eller röra sig högst två steg och kan inte ta mål.
- En träff som orsakar panik kan tvinga fram reträtt till en tom angränsande landruta utanför fiendens kontroll. Om förbandet saknar en sådan väg och har en fiende intill sig kapitulerar det. Fångar redovisas i återstående styrkepoäng. De är inte individuella personer.
- Avskurna förband förlorar moral i början av sin tur. Försörjda förband återhämtar sig. F ger åtta moral direkt. K samlar ett valt förband en gång per egen tur utan att förbruka dess ordinarie order.
- Vid sex erfarenhetspoäng blir förbandet veteran. Veteraner får en extra anfallspoäng och förlorar mindre moral vid beskjutning.

| Blått befäl | Rött befäl | Effekt |
| --- | --- | --- |
| Liv Berg | Olle Vik | K ger 35 moral i stället för 25 |
| Noor Lind | Nils Falk | En extra erfarenhetspoäng per stridshändelse som ger erfarenhet |
| Elsa Sjö | Asta Holm | Halverad grundförlust av moral vid isolering |

### Fristående slag

**Prova Dimdalen.** Tryck M, välj Dimdalen och flytta pansaret från B3 till E3. Infanteriet i skogen vid F3 avbryter förflyttningen med ett bakhåll. Starta om samma karta. Välj nu spanarna på B4 och tryck R före förflyttningen. Du ser skytten vid F3 och kan nå vägskälet med full styrka. Det kostar spanarnas återstående order den turen.

**Standardkartan.** Du spelar blå i Sundets broar. Ditt pansar på C3 är valt. Klicka på F3 för att ta Norrbron. Välj **Ta skydd**. Markera spanarna på C6, flytta till F5 och välj **Evakuera**. Du får fyra poäng direkt. Behåll ett förband i närheten av bron om du vill förhindra att motståndaren tar tillbaka den. Artilleri som flyttar får vänta till nästa tur med att skjuta.

- Gröna siffror visar förflyttningskostnad. Peka på en ruta för att visa vägen.
- Röd ram visar ett möjligt anfall. Håll pekaren över målet för att se direkt skada före eventuell reträtt eller kapitulation och klicka för att genomföra ordern.
- En gul linje över brickan visar skydd. Ett utropstecken upptill visar tom ammunition, ett nedtill visar låg moral. En stjärna nedtill visar veteranstatus.
- En stjärna är ett poängmål. Färgen anger ägare. Mål byter ägare när ett förband går in på rutan. En tom plats behåller sin ägare.
- En grön plusmarkering är en by som kan evakueras en gång av endera sidan.
- När båda spelat får varje sida poäng för sina mål. Flest poäng vid rundgränsen vinner. Lika poäng ger oavgjort. En sida vinner omedelbart om motståndaren förlorar sitt sista förband.

| Tangent | Funktion |
| --- | --- |
| F1, Esc | Öppna regler, stäng dialog |
| M | Byt scenario, byt speltyp inför nytt parti eller öppna kartverkstaden |
| K, P | Samla ett förband eller visa rapporten |
| Tab | Välj nästa tillgängliga förband |
| F, E | Ta skydd eller evakuera byn på din ruta |
| V | Visa valt förbands sikt. Peka för att kontrollera en ruta och tryck V igen för order |
| R | Spana med spanare eller ryttare. Ger två extra rutors sikt till nästa egna tur |
| B | Förbered bakhåll i skog eller bebyggelse med infanteri eller spanare |
| S | Växla försörjningsprognos baserad på synliga förband |
| U | Ångra senaste order under pågående tur eller senaste kartändring |
| Enter | Avsluta turen, även om några förband har order kvar |
| F5, F9 | Spara eller läsa in ett parti |

Tryck M och klicka på knappen för spelläge tills det står **Två spelare vid samma dator**. Välj sedan slag. Mellan turerna döljs kartan tills nästa spelare trycker Enter. Avsluta genom att stänga fönstret. Spara med F5 först. Spelet sparar inte automatiskt.

### Sikt och bakhåll

Mörka rutor är utanför sikt. Terräng och mål är offentliga. Ett frågetecken anger en observation från högst två rundor tillbaka. Pekaren visar typ och senaste observationsrunda. Sikt saknas bakom skog, höjder och bebyggelse. Höjder ger en extra ruta i räckvidd för observation. Förband ser normalt två rutor, spanare fyra.

Ett bakhåll kräver ammunition och att inga motståndare står intill. Bakhållet gäller till nästa egna tur. Skytten får ett enda överraskningsskott mot ett förband som går in på en grannruta medan skytten är dold. Träffen kostar 1–4 styrka och avslutar förbandets tur. Spanare upptäcker bakhåll inom två rutor och under aktiv spaning i hela sitt synfält. Alla ser angränsande förband.

Gröna vägar är prognoser. En tidigare okänd fiende kan stoppa förflyttningen. Artilleri får skjuta mot mål observerade av andra. Direkteld kräver dessutom fri sikt. U kan inte återta en order som gav mer sikt, upptäckte ett nytt förband eller utlöste ett bakhåll. Aktiv spaning är alltid låst. F1 öppnar också en särskild sida med siktregler.

## 3. Bygg egna slag

Starta ett fristående slag, öppna M och välj **Redigera aktiv karta**. Du får en kopia av scenariots utgångsläge. Placera terräng, depåer, förband, byar och mål. Klicka flera gånger med målverktyget för att ändra poäng. Med knappen **Placera eller ta bort bakhåll** kan du markera rött infanteri eller röda spanare i skog eller bebyggelse. Välj **Spara och provspela**. Felaktiga placeringar eller avskurna mål stoppar exporten.

Spelet har en redigerbar kartplats och en sparplats. Varje ny export ersätter föregående egen karta. Gör en kopia under nytt namn för att behålla flera slag. Normalt ligger filerna i `~/.local/state/jarnfront/`. Om XDG_STATE_HOME har satts används dess underkatalog jarnfront. Sparfilen parti.jf innehåller även kartan som partiet startade med.

~~~sh
cp "${XDG_STATE_HOME:-$HOME/.local/state}/jarnfront/egen.front" "$HOME/mitt-slag.front"
jarnfront "$HOME/mitt-slag.front"
~~~

För egna epoker, kartstorlekar och förband, läs [SCENARIER.md](SCENARIER.md). Se [ANALYS.md](ANALYS.md) för spelanalys, balans och återstående arbete.

## 4. Bygga från källkod

~~~sh
sudo apt install build-essential libsdl2-dev libcairo2-dev fonts-dejavu-core
make clean
make
make test
./jarnfront
make deb
~~~

Kompilatorn väljer systemets utvecklingshuvuden om de är installerade. Den här förhandsversionens amd64-bygge använde de lokala ABI-deklarationerna i src/platform.hpp och distributionens dynamiska bibliotek. Makefile använder GNU-ld och Linux. Motorn i src/engine.cpp, src/civilians.cpp, src/sight.cpp, src/scenario.cpp, src/morale.cpp, src/campaign.cpp och src/ai.cpp behöver bara C++17 och standardbiblioteket. Den kan köras helt utan fönster.

~~~sh
make sim balance series-test
./series-test
./sim scenarios/*.front
TRACE=1 ./sim scenarios/01-sund.front
./balance scenarios/02-pass.front > pass.csv
./jarnfront --screenshot karta.png
~~~

Balansprogrammet är en testfixtur för de tre första kartorna och förutsätter deras förbandsordning. Använd sim för andra kartor. Tester för gränssnitt och spelregler ligger i tests/check.cpp, tests/fog.cpp, tests/civilians.cpp och tests/campaign.cpp. Debianpaketet innehåller även källkod under /usr/share/doc/jarnfront.

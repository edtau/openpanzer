# Järnfront 0.2.0

Ett fristående turbaserat strategispel och en motor för två sidor. Svenskt gränssnitt, lokala sparfiler och inga nätanrop. De fyra slagen är påhittade. Alla regler och all grafik i denna version är nyskrivna.

## 1. Starta på KLART OS

Paketet är byggt för Debian 13 på amd64. Kör i katalogen med paketet.

~~~sh
sudo apt install ./jarnfront_0.2.0-1_amd64.deb
jarnfront
~~~

Paketet installerar en vanlig programgenväg med namnet Järnfront, en ikon och fyra scenarier. Det ändrar inga inställningar i KLART OS. Om beroenden saknas behöver apt tillgång till en paketkälla. När spelet är installerat fungerar det utan internet. Avinstallera med `sudo apt remove jarnfront`. Personliga filer ligger kvar.

Om du redan har 0.1 uppgraderar samma kommando paketet. Sparpartier i det tidigare formatet JF1 laddas med öppna kartor och äldre rörelseregler. Nya partier får krigsdimma och sparas i formatet JF2.

## 2. Första matchen

**Prova Dimdalen.** Tryck M, välj Dimdalen och flytta pansaret från B3 till E3. Infanteriet i skogen vid F3 avbryter förflyttningen med ett bakhåll. Starta om samma karta. Välj nu spanarna på B4 och tryck R före förflyttningen. Du ser skytten vid F3 och kan nå vägskälet med full styrka. Det kostar spanarnas återstående order den turen.

**Standardkartan.** Du spelar blå i Sundets broar. Ditt pansar på C3 är valt. Klicka på F3 för att ta Norrbron. Välj **Ta skydd**. Markera spanarna på C6, flytta till F5 och välj **Evakuera**. Du får fyra poäng direkt. Behåll ett förband i närheten av bron om du vill förhindra att motståndaren tar tillbaka den. Artilleri som flyttar får vänta till nästa tur med att skjuta.

- Gröna siffror visar förflyttningskostnad. Peka på en ruta för att visa vägen.
- Röd ram visar ett möjligt anfall. Håll pekaren över målet för att se exakta förluster och klicka för att genomföra ordern.
- En gul linje över brickan visar skydd. Ett utropstecken visar tom ammunition.
- En stjärna är ett poängmål. Färgen anger ägare. Mål byter ägare när ett förband går in på rutan. En tom plats behåller sin ägare.
- En grön plusmarkering är en by som kan evakueras en gång av endera sidan.
- När båda spelat får varje sida poäng för sina mål. Flest poäng vid rundgränsen vinner. Lika poäng ger oavgjort. En sida vinner omedelbart om motståndaren förlorar sitt sista förband.

| Tangent | Funktion |
| --- | --- |
| F1, Esc | Öppna regler, stäng dialog |
| M | Byt scenario, byt speltyp inför nytt parti eller öppna kartverkstaden |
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

Öppna M och välj **Redigera aktiv karta**. Du får en kopia av scenariots utgångsläge. Placera terräng, depåer, förband, byar och mål. Klicka flera gånger med målverktyget för att ändra poäng. Med knappen **Placera eller ta bort bakhåll** kan du markera rött infanteri eller röda spanare i skog eller bebyggelse. Välj **Spara och provspela**. Felaktiga placeringar eller avskurna mål stoppar exporten.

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

Kompilatorn väljer systemets utvecklingshuvuden om de är installerade. Den här förhandsversionens amd64-bygge använde de lokala ABI-deklarationerna i src/platform.hpp och distributionens dynamiska bibliotek. Makefile använder GNU-ld och Linux. Motorn i src/engine.cpp, src/sight.cpp, src/scenario.cpp och src/ai.cpp behöver bara C++17 och standardbiblioteket. Den kan köras helt utan fönster.

~~~sh
make sim balance
./sim scenarios/*.front
TRACE=1 ./sim scenarios/01-sund.front
./balance scenarios/02-pass.front > pass.csv
./jarnfront --screenshot karta.png
~~~

Balansprogrammet är en testfixtur för de tre första kartorna och förutsätter deras förbandsordning. Använd sim för andra kartor. Tester för gränssnitt och spelregler ligger i tests/check.cpp och tests/fog.cpp. Debianpaketet innehåller även källkod under /usr/share/doc/jarnfront.

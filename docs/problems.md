---
layout: page
title: Napotkane problemy
permalink: /problems/
---

Pierwotna analiza ryzyka koncentrowała się na sprzęcie, magistrali I²C, architekturze ESP32-C6 (RISC-V), dostawach oraz warunkach środowiskowych. W trakcie prac integracyjnych i testów pojawiły się jednak dodatkowe wyzwania po stronie oprogramowania, interfejsu i sprzętu.

## Odbiór ramek z PMS7003 i dobór czasu rozgrzewania
* **Problem:** Początkowo odczyt z czujnika pyłów był wywoływany bez wystarczającego czasu na rozruch wentylatora oraz bez ciągłego opróżniania bufora UART, przez co brakowało aktualnych ramek. Zgodnie z notą katalogową Plantower, stabilny pomiar laserowy wymaga co najmniej 30 s pracy wentylatora.
* **Rozwiązanie:** Wprowadzono aktywne odbieranie i parsowanie ramek podczas całego okna rozgrzewania (`WARMUP_5V_MS = 30000` w `config.h`) oraz pobieranie ostatniej poprawnej sumy kontrolnej tuż przed wyłączeniem szyny 5 V.

## Rozjazd osi czasu i nakładanie serii po wybudzeniu w tryb Wi-Fi
* **Problem:** Po wybudzeniu stacji w tryb Wi-Fi licznik `uptimeMs()` startował od zera dla bieżącego cyklu, podczas gdy pomiary wczytane z karty SD posiadały znaczniki czasu z poprzednich cykli, co powodowało nakładanie się serii na wykresie w panelu.
* **Rozwiązanie:** Wykresy przełączono na rysowanie chronologiczne po próbkach z osią czasu opartą o RTC DS3231 (lub numer próbki przy braku zegara), dodano statystyki (`Min`, `Śr`, `Max`), klikalne karty czujników oraz usprawniono konsolę logów (`/api/logs`).

## Zarządzanie danymi i brak kontroli cyklu pracy z poziomu użytkownika
* **Problem:** Automatyczne czyszczenie historii przy każdym resecie utrudniało pracę z danymi, a brak zdalnych opcji w panelu wymuszał ręczną ingerencję w kod lub wyjmowanie karty SD.
* **Rozwiązanie:** Dodano pobieranie pliku `/dane.csv` przez HTTP (`/api/csv`), przycisk czyszczenia danych w panelu (`/api/clear`), zapis interwału wybudzania (`sleepSec`) w `Preferences` z poziomu telefonu oraz tryb uśpienia stacji (`sleepSec = 0`, wybudzanie wyłącznie przyciskiem) wraz z podglądem napięcia i stanu naładowania baterii.

## Niedoszacowanie listy zakupowej i konieczność modyfikacji BOM
* **Problem:** W pierwotnym zamówieniu:
    - Nie uwzględniono hermetycznej puszki instalacyjnej na elektronikę ani dławnicy kablowej.
    - Nie dodano metalowego przycisku wandaloodpornego.
    - Zakupiono tranzystory P-MOSFET w miniaturowej obudowie SMD SOT-23 bez adapterów i zabrakło tranzystora N-MOSFET do sterowania bramką.
    - Płytka stykowa 400 otworów okazała się za mała na wszystkie połączenia.
    - Wtyk koszyka bateryjnego nie pasował do gniazda JST-PH 2.0 mm na płytce FireBeetle 2.
* **Rozwiązanie:** Brakujące elementy (puszkę IP65, przycisk z LED, N-MOSFET, adaptery SOT-23 do DIP, płytkę 830 pól, wtyk JST-PH 2.0 mm) dokupiono prywatnie. Mosfety przylutowano do adapterów goldpin.

## Nadmierny pobór prądu i architektura szyn zasilania
* **Problem:** Zasilanie czujników 5 V i przetwornicy step-up ze stabilizatora 3.3 V mikrokontrolera powodowało spadki napięcia i przeciążenie stabilizatora płytki (sygnalizowane miganiem diody zasilania). Dodatkowo sama przetwornica Pololu pobierała prąd jałowy w uśpieniu.
* **Rozwiązanie:** Zastosowano równoległe zasilanie płytki FireBeetle i przetwornicy step-up Pololu bezpośrednio z pakietu ogniw 18650. Klucz kaskadowy N-P MOSFET umieszczono **przed wejściem przetwornicy Pololu**, co całkowicie odcina jej prąd jałowy w trybie deep sleep.

## Konstrukcja klatki na czujniki i szczelność
* **Problem:** Klatka drukowana w 3D z tworzywa ASA została uproszczona w celu eliminacji trudnych nawisów w druku FDM (poziome lamele zamiast ukośnych daszków). Szczelina montażowa pod panelem górnym stwarza ryzyko wnikania zacinającego deszczu. Ponadto ładowanie baterii i dostęp do karty microSD wymagają otwarcia puszki elektroniki poprzez odkręcenie 4 śrub.
* **Rozwiązanie:** Zewnętrzne powierzchnie ASA zabezpieczono lakierem bezbarwnym UV, a czujnik BME280 odizolowano termicznie od grzałek czujników gazowych.

## Specyfika czujnika ozonu MQ131-H
* **Problem:** Zastosowany półprzewodnikowy czujnik ozonu Winsen MQ131 w wersji High Concentration ma zakres pomiarowy 10–1000 ppm O₃, podczas gdy stężenia tła atmosferycznego wynoszą ułamki ppm.
* **Rozwiązanie:** Wynik O₃ w panelu i pliku CSV jest traktowany jako wskaźnik jakościowo-trendowy. Sygnał analogowy jest skalowany przez symetryczny dzielnik 47 kΩ + 47 kΩ i odczytywany na wejściu ADC (GPIO 1).

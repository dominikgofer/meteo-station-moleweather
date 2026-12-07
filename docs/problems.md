---
layout: page
title: Napotkane problemy
permalink: /problems/
---

Pierwotna analiza ryzyka koncentrowała się na sprzęcie, magistrali I²C, architekturze ESP32-C6 (RISC-V), dostawach oraz warunkach środowiskowych. W trakcie prac integracyjnych i testów pojawiły się jednak dodatkowe problemy po stronie oprogramowania i interfejsu, których nie ujęto wcześniej.

## Odbiór ramek z PMS7003 i dobór czasu rozgrzewania
* **Problem:** Początkowo odczyt z czujnika pyłów był wywoływany bez wystarczającego czasu na rozruch wentylatora oraz bez opróżniania bufora UART na bieżąco, przez co brakowało aktualnych ramek.
* **Rozwiązanie:** Wprowadzono aktywne odbieranie ramek podczas okna rozgrzewania (`WARMUP_5V_MS` w `config.h`) i pobieranie ostatniej poprawnej ramki, z możliwością skrócenia tego czasu (np. do 10–15 s) w zależności od priorytetu między żywotnością baterii a stabilnością odczytu.

## Rozjazd osi czasu i podwójne wykresy po wybudzeniu w tryb Wi-Fi
* **Problem:** Po wybudzeniu stacji w tryb Wi-Fi licznik `uptimeMs()` startował od zera, podczas gdy pomiary wczytane z karty SD miały znaczniki czasu z poprzednich cykli, co powodowało nakładanie się serii na wykresie.
* **Rozwiązanie:** Wykresy przełączono na rysowanie chronologiczne po próbkach z osią czasu (RTC / numer próbki), dodano statystyki (`Min`, `Śr`, `Max`), klikalne karty czujników, usprawniono konsolę logów (`/api/logs`) oraz usunięto nieużywaną sondę temperatury.

## Zarządzanie danymi i brak kontroli cyklu pracy z poziomu użytkownika
* **Problem:** Automatyczne czyszczenie historii przy każdym resecie utrudniało pracę z danymi, a brak zdalnych opcji w panelu wymuszał ręczną ingerencję w kod lub kartę SD.
* **Rozwiązanie:** Dodano pobieranie pliku `/dane.csv` przez HTTP, ręczny przycisk czyszczenia danych w panelu, zapis interwału wybudzania (`sleepSec`) w `Preferences` z poziomu telefonu oraz tryb „wyłączenia” stacji (`sleepSec = 0`, budzenie wyłącznie przyciskiem) wraz z podglądem napięcia i szacowanego naładowania ogniwa.


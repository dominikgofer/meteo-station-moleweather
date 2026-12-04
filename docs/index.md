---
layout: home
title: Strona główna
---

MoleWeather to przenośna stacja meteorologiczna i monitorująca jakość powietrza. Budzi się według timera, wykonuje pomiar, dopisuje jeden wiersz do pliku CSV na karcie microSD i wraca do deep sleep. Przycisk uruchamia punkt dostępowy Wi-Fi z panelem na żywo dostępnym z telefonu.

Ta strona opisuje to, co **faktycznie robi** firmware z katalogu [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main). Tam, gdzie starsze notatki w `docs/` są sprzeczne z kodem, obowiązuje kod. Lista znanych rozbieżności: [Status dokumentacji]({{ '/docs-status/' | relative_url }}).

## Co mierzy

| Wielkość | Czujnik | Jednostka (CSV / UI) | Uwagi |
|---|---|---|---|
| Temperatura powietrza | BME280 | °C | Odczyt tuż po włączeniu szyny 3.3 V, zanim grzałki czujników gazów nagrzeją obudowę. |
| Wilgotność względna | BME280 | % | |
| Ciśnienie | BME280 | hPa | CSV zawiera też wysokość wyliczoną z ciśnienia (ciśnienie odniesienia 1013,25 hPa). |
| PM1.0 / PM2.5 / PM10 | Plantower PMS7003 | µg/m³ | Wartości „atmospheric environment” z czujnika. |
| Ozon (O₃) | Winsen MQ131 (wersja high concentration) | ppm | Analogowy czujnik półprzewodnikowy, wynik przybliżony. Zob. [ograniczenia kalibracji]({{ '/firmware/#gas-sensors' | relative_url }}). |
| Dwutlenek azotu (NO₂) | DFRobot SEN0574 (MEMS) | ppm | Analogowy, wynik przybliżony. |
| Pozycja | moduł GPS na UART | szer., dł., wysokość, liczba satelitów | Wiersz bez fixa zapisuje `Brak_Fixu`. |
| Czas | RTC DS3231 | `RRRR-MM-DD GG:MM:SS` | Gdy RTC nie działa, zapisywane jest `Uptime_<ms>ms`. |
| Bateria | dzielnik napięcia na płytce | V, % | Pokazywana w panelu; steruje też blokadą przy rozładowaniu. |

## Jak to działa w skrócie

```
wybudzenie timerem (domyślnie co 15 min)
  -> szyna 3.3 V ON -> natychmiastowy odczyt BME280
  -> szyna 5 V ON   -> 30 s rozgrzewania (PMS7003, MQ131), w tym czasie GPS jest odpytywany
  -> odczyt PM, O3, NO2 -> szyna 5 V OFF
  -> odczyt GPS, dopisanie wiersza do /dane.csv na karcie SD
  -> obie szyny OFF -> deep sleep

wciśnięcie przycisku (w dowolnym momencie)
  -> tylko 3.3 V, punkt dostępowy Wi-Fi + panel WWW, pomiar na żywo co 5 s
  -> ponowne wciśnięcie -> deep sleep
```

Szczegóły: [Firmware]({{ '/firmware/' | relative_url }}). Podłączenie i szyny zasilania: [Sprzęt]({{ '/hardware/' | relative_url }}). Endpointy HTTP i format CSV: [Interfejs WWW i dane]({{ '/web-interface/' | relative_url }}).

## Czego firmware nie implementuje

Poniższe elementy pojawiają się w notatkach lub schemacie, ale kod ich nie używa:

- Sonda temperatury DS18B20. `readProbe()` jest pustą funkcją, więc pole `PROBE_TEMP` w JSON-ie to zawsze `null`.
- Czujnik światła BH1750.
- Moduł GSM, wysyłka danych na serwer i konfiguracja pobierana z serwera. Stacja nie ma łącza do internetu; dane wychodzą przez punkt dostępowy Wi-Fi albo z karty SD.
- Jakakolwiek kompensacja temperaturowa czujników gazów.

## Struktura repozytorium

| Ścieżka | Zawartość |
|---|---|
| [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main) | Firmware (szkic Arduino dla ESP32-C6). Źródło prawdy. |
| [`code/*.ino`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code) | Osobne szkice testowe pojedynczych modułów (NO₂, PMS7003, GPS, RTC, SD, Wi-Fi, BME280). Nie są częścią produktu. |
| [`schematics/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/schematics) | Schemat w tscircuit. Starszy niż obecne połączenia; zob. [Status dokumentacji]({{ '/docs-status/' | relative_url }}). |
| [`docs/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/docs) | Notatki badawcze, protokoły spotkań, lista zakupów oraz ta strona. |

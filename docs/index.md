---
layout: home
title: Strona główna
---

MoleWeather to przenośna stacja meteorologiczna i monitorująca jakość powietrza oparta na mikrokontrolerze DFRobot FireBeetle 2 ESP32-C6. Urządzenie pracuje autonomicznie: budzi się cyklicznie z trybu głębokiego uśpienia (*deep sleep*), załącza zasilanie czujników, wykonuje pomiary, rejestruje rekord w pliku CSV na karcie microSD i powraca do uśpienia. Wciśnięcie wandaloodpornego przycisku uruchamia punkt dostępowy Wi-Fi z responsywnym panelem WWW dostępnym z poziomu telefonu lub komputera.

Firmware stacji znajduje się w katalogu [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main).

---

## Mierzone parametry środowiskowe

| Wielkość fizyczna | Czujnik | Jednostka (CSV / UI) | Uwagi i specyfika pomiaru |
|---|---|:---:|---|
| **Temperatura powietrza** | Bosch BME280 | °C | Odczyt natychmiast po włączeniu szyny 3.3 V, zanim grzałki czujników gazów nagrzeją wnętrze klatki |
| **Wilgotność względna** | Bosch BME280 | % | Zakres 0–100% RH |
| **Ciśnienie atmosferyczne** | Bosch BME280 | hPa | Plik CSV zawiera również wysokość wyliczoną barometrycznie ($p_0 = 1013,25\text{ hPa}$) |
| **Pył zawieszony PM1.0 / PM2.5 / PM10** | Plantower PMS7003 | µg/m³ | Laserowy pomiar rozproszenia światła; szyna 5 V załączana na 30 s rozgrzewania |
| **Ozon (O₃)** | Winsen MQ131-H | ppm | Czujnik półprzewodnikowy (High Concentration, 10–1000 ppm) z dzielnikiem 1:1; wskaźnik trendu jakościowego |
| **Dwutlenek azotu (NO₂)** | DFRobot SEN0574 | ppm | Czujnik MEMS GM-102B (0.1–10 ppm); wskaźnik jakościowy |
| **Pozycja i wysokość GPS** | Digilent Pmod GPS | szer., dł., m n.p.m., satelity | Odbiornik MediaTek UART (9600 bps); przy braku fixa zapisywany jest stan `Brak_Fixu` |
| **Czas rzeczywisty** | Maxim DS3231 RTC | `RRRR-MM-DD GG:MM:SS` | Precyzyjny zegar czasu rzeczywistego z podtrzymaniem bateryjnym; bez RTC: `Uptime_<ms>ms` |
| **Napięcie baterii** | Dzielnik 1:1 na płytce | V, % | Sprzętowy dzielnik na GPIO 0; steruje blokadą podnapięciową przy $\le 3,25\text{ V}$ |

---

## Cykl pracy i architektura zasilania

```
Wybudzenie timerem (domyślnie co 15 min):
  -> Szyna 3.3 V ON  -> 250 ms stabilizacji -> natychmiastowy odczyt BME280
  -> Szyna 5.0 V ON  -> 30 s rozgrzewania (PMS7003, MQ131-H), w tle odbiór GPS
  -> Odczyt PM, O3, NO2 -> szyna 5.0 V OFF
  -> Odczyt GPS, dopisanie wiersza do /dane.csv na karcie microSD
  -> Szyna 3.3 V OFF -> deep sleep (pobór prądu rzędu uA)

Wciśnięcie przycisku na obudowie (w dowolnym momencie):
  -> Szyna 3.3 V ON, szyna 5.0 V OFF
  -> Punkt dostępowy Wi-Fi (SSID: ognistyzuczek) + serwer WWW na porcie 80
  -> Pomiar na żywo co 5 s (BME280, NO2, GPS) i rejestracja na SD
  -> Ponowne wciśnięcie przycisku lub kliknięcie w panelu -> powrót do deep sleep
```

Szczegółowy opis implementacji: [Firmware]({{ '/firmware/' | relative_url }}). Schemat elektryczny i klucze MOSFET: [Sprzęt]({{ '/hardware/' | relative_url }}) oraz [Schemat połączeń]({{ '/wiring/' | relative_url }}). REST API i format danych: [Interfejs WWW i dane]({{ '/web-interface/' | relative_url }}). Protokół odbioru: [Protokół odbioru stacji]({{ '/acceptance-protocol/' | relative_url }}).

---

## Struktura repozytorium

| Ścieżka | Zawartość |
|---|---|
| [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main) | Kompletny firmware stacji (szkic Arduino dla DFRobot FireBeetle 2 ESP32-C6) wraz z profilem `sketch.yaml`. |
| [`code/*.ino`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code) | Samodzielne szkice testowe pojedynczych modułów (BME280, RTC, PMS7003, GPS, SD, Wi-Fi). |
| [`docs/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/docs) | Kompletna dokumentacja techniczna, zestawienie materiałowe (BOM), protokoły spotkań i wyniki testów. |
| [`schematics/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/schematics) | Wczesny projekt schematu w tscircuit (archiwalny). Aktualny schemat opisano na podstronie [Schemat połączeń]({{ '/wiring/' | relative_url }}). |

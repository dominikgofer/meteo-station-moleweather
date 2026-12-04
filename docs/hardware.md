---
layout: page
title: Sprzęt
permalink: /hardware/
---

Opis na podstawie [`code/main/config.h`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/code/main/config.h) i `sensors.cpp`. Schemat w katalogu `schematics/` pokazuje starszy układ (ESP32-C6-DevKitC, PMS5003, BH1750, DS18B20) i **nie odpowiada** obecnym połączeniom. Aktualne diagramy są na stronie [Schemat połączeń]({{ '/wiring/' | relative_url }}).

## Moduły

| Moduł | Rola | Szyna | Interfejs |
|---|---|---|---|
| FireBeetle 2 ESP32-C6 | Mikrokontroler, ładowanie ogniwa, dzielnik napięcia baterii na GPIO 0 | – | – |
| BME280 | Temperatura, wilgotność, ciśnienie (adres I²C `0x76`) | 3.3 V | I²C |
| DS3231 | Zegar czasu rzeczywistego | 3.3 V | I²C |
| Czytnik microSD | Zapis `/dane.csv` | 3.3 V | SPI |
| Moduł GPS (Pmod) | Pozycja, wysokość, liczba satelitów (9600 bps) | 3.3 V | UART (`Serial0`) |
| DFRobot SEN0574 (NO₂, MEMS) | Wyjście analogowe | 3.3 V | ADC |
| Plantower PMS7003 | PM1.0 / PM2.5 / PM10 (9600 bps) | 5 V | UART (`Serial1`) |
| Winsen MQ131-H (O₃) | Wyjście analogowe przez dzielnik 1:1 | 5 V | ADC |
| Przetwornica Pololu step-up 5 V | Zasilanie szyny 5 V z ogniwa | – | – |
| Przycisk z podświetleniem | Start/stop trybu Wi-Fi | – | GPIO |

## Przypisanie pinów

Numery to numery GPIO płytki, jak w `config.h`.

| Funkcja | GPIO |
|---|---|
| I²C SDA / SCL | 19 / 20 |
| SD: CS / MOSI / MISO / SCK | 18 / 22 / 23 / 21 |
| PMS7003: RX / TX (strona ESP32) | 5 / 4 |
| GPS: RX / TX (strona ESP32) | 17 / 16 |
| Napięcie baterii (ADC) | 0 |
| O₃ (ADC) | 1 |
| NO₂ (ADC) | 2 |
| Przycisk Wi-Fi (druga nóżka do GND, `INPUT_PULLUP`) | 3 |
| Sterowanie szyną 5 V (`MOSFET_5V_PIN`) | 6 |
| Sterowanie szyną 3.3 V (`MOSFET_3V3_PIN`) | 7 |
| Podświetlenie przycisku | 8 |

## Szyny zasilania

Stacja ma dwie szyny przełączane tranzystorami MOSFET. Dzięki temu w deep sleep czujniki, karta SD i przetwornica nie pobierają prądu.

| Szyna | Sterowanie | Stan aktywny | Zasila |
|---|---|---|---|
| 3.3 V | P-MOSFET na GPIO 7 | `LOW` = włączona | BME280, DS3231, microSD, GPS, NO₂ |
| 5 V | N-MOSFET → P-MOSFET na GPIO 6 | `HIGH` = włączona | PMS7003, MQ131 (O₃) |

Kolejność przy włączaniu i wyłączaniu (z `main.ino`):

1. Włączenie 3.3 V → 250 ms stabilizacji → start I²C, BME280, RTC, GPS i karty SD.
2. Włączenie 5 V → 150 ms stabilizacji przetwornicy → start `Serial1` dla PMS7003.
3. Przed wyłączeniem szyny firmware najpierw zamyka interfejsy i przestawia ich piny w stan wysokiej impedancji bez pull-upów, żeby nie podawać napięcia pasożytniczego na wyłączone układy.
4. Przed deep sleep stany pinów sterujących są blokowane (`gpio_hold_en`), więc obie szyny pozostają wyłączone.

W trybie Wi-Fi szyna 5 V jest **zawsze wyłączona**. Skutek: pomiary na żywo mają PM i O₃ puste (`null` w JSON, `Brak` w CSV), a BME280, NO₂ i GPS działają.

## Bateria

- Napięcie to średnia z 16 odczytów `analogReadMilliVolts` na GPIO 0, pomnożona przez 2 (fabryczny dzielnik 1:1 na płytce).
- Procent: liniowo od 3,25 V (0 %) do 4,20 V (100 %).
- Poniżej 0,5 V firmware uznaje, że ogniwa nie ma (praca z USB), i nie blokuje płytki.
- Szczegóły blokady przy rozładowaniu: [Firmware]({{ '/firmware/#ochrona-ogniwa' | relative_url }}).

Stację zasilają ogniwa Li-ion (lista zakupów: koszyk i ogniwa 18650 Samsung INR18650-35E). Komentarze w kodzie nazywają je Li-Po, ale zakresy napięć w firmware (3,25–4,20 V) pasują do ogniwa Li-ion.

## Obudowa

Zgodnie z notatkami projektowymi obudowa jest drukowana w 3D z ASA, w formie klatki Stevensona z komorą czujników (wentylowaną) i szczelną komorą elektroniki. To opis zamierzeń z [analizy obudowy](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/enclosure_and_materials_analysis.md); kod ani konfiguracja tego nie weryfikują.

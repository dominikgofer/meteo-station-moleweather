---
layout: page
title: Schemat połączeń
permalink: /wiring/
---

Diagramy narysowano na podstawie [`code/main/config.h`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/code/main/config.h), `main.ino` i `sensors.cpp`, a nie na podstawie oględzin gotowego egzemplarza. Starszy schemat z katalogu `schematics/` (ESP32-C6-DevKitC, PMS5003, BH1750, DS18B20) **nie odpowiada** obecnemu układowi.

## Sygnały

Niebieskie moduły są zasilane z szyny 3.3 V, pomarańczowe z szyny 5 V. Szare to elementy sterujące. Przy liniach podano numery GPIO płytki.

<img src="{{ '/assets/wiring.svg' | relative_url }}" alt="Schemat połączeń sygnałowych: FireBeetle 2 ESP32-C6 z modułami na szynie 3.3 V i 5 V" style="width:100%">

| Połączenie | GPIO |
|---|---|
| I²C SDA / SCL (BME280 `0x76`, DS3231) | 19 / 20 |
| SD: CS / MOSI / MISO / SCK | 18 / 22 / 23 / 21 |
| PMS7003: RX / TX (strona ESP32) | 5 / 4 |
| GPS: RX / TX (strona ESP32) | 17 / 16 |
| Bateria (ADC) | 0 |
| O₃, MQ131-H (ADC, dzielnik 1:1) | 1 |
| NO₂, SEN0574 (ADC) | 2 |
| Przycisk Wi-Fi (do GND, `INPUT_PULLUP`) | 3 |
| Sterowanie szyną 5 V | 6 |
| Sterowanie szyną 3.3 V | 7 |
| Podświetlenie przycisku (`LOW` = świeci) | 8 |

## Zasilanie

Dwie szyny są przełączane tranzystorami MOSFET sterowanymi z GPIO 6 i 7. W deep sleep obie są wyłączone.

<img src="{{ '/assets/power.svg' | relative_url }}" alt="Schemat zasilania: ogniwo, regulator 3.3 V płytki, przetwornica Pololu step-up, dwa przełączniki MOSFET i szyny" style="width:100%">

| Szyna | Sterowanie | Stan włączenia | Zasila |
|---|---|---|---|
| 3.3 V | P-MOSFET, GPIO 7 | `LOW` | BME280, DS3231, microSD, GPS, SEN0574 |
| 5 V | N-MOSFET → P-MOSFET, GPIO 6 | `HIGH` | PMS7003, MQ131-H |

## Czego kod nie rozstrzyga

- Kod nie mówi, czy przełącznik szyny 5 V stoi przed, czy za przetwornicą Pololu U3V40F5. Na diagramie przetwornica jest zasilana bezpośrednio z ogniwa, a przełącznik leży za nią. Trzeba to sprawdzić na egzemplarzu.
- Liczba i połączenie ogniw (lista zakupów: dwa ogniwa 18650 w koszyku) nie wynikają z kodu.
- Kod nie opisuje elementów pasywnych poza dzielnikiem 1:1 dla O₃ (rezystory podciągające I²C, kondensatory, bezpieczniki).

Opis modułów i szczegóły kolejności włączania szyn: [Sprzęt]({{ '/hardware/' | relative_url }}).

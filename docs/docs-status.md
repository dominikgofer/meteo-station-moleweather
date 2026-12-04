---
layout: page
title: Status dokumentacji
permalink: /docs-status/
---

Notatki w `docs/` powstawały od października 2026, zanim firmware przyjął obecną postać. Poniżej porównanie z kodem w `code/main/` (stan na commit `d604e51`). **Obowiązuje kod.**

Dokumenty, które opisują system inaczej niż kod, zostały przeniesione do [`docs/outdated/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/docs/outdated). Ich treść nie została zmieniona.

## Przeniesione do `docs/outdated/`

| Dokument | Co mówi | Co robi kod |
|---|---|---|
| [`sensors.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/sensors.md), §6 | Ozon: DFRobot SEN0321, elektrochemiczny, I²C; MQ131 odrzucony | Ozon: **MQ131-H**, analogowy, szyna 5 V, ADC GPIO 1 przez dzielnik 1:1 |
| `sensors.md`, §8 | NO₂ przez zewnętrzny ADS1115; wewnętrzny ADC odrzucony | NO₂ czytany **wewnętrznym ADC** ESP32-C6 (GPIO 2, 20 próbek uśrednionych); ADS1115 nie występuje w kodzie |
| `sensors.md`, §2 i §5 | BH1750 (światło) i DS18B20 (sonda zewnętrzna) | Brak obsługi obu. `readProbe()` jest pustą funkcją |
| `sensors.md`, §4 i mapa interfejsów | Pin SET PMS7003 i MOSFET sterowany z GPIO | PMS7003 zasilany całą szyną 5 V przełączaną MOSFET-ami (GPIO 6); pin SET nie jest używany |
| [`oxides_sensors.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/oxides_sensors.md) | SEN0321 (O₃, I²C), ADS1115, 2N7000 przy SEN0574 | Te same rozbieżności co `sensors.md` |
| [`remote-config.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/remote-config.md) | Moduł GSM wysyła dane (POST) i pobiera konfigurację (GET); konfiguracja na karcie SD | Brak GSM i brak komunikacji z serwerem. Interwał jest w pamięci nieulotnej (`Preferences`), ustawia się go z panelu Wi-Fi |
| [`connectivity-issues.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/connectivity-issues.md) | Komendy AT, kolejka zaległych danych do wysłania | Nic z tego nie ma w kodzie. Zapis na SD jest, ale nie ma kolejki ani wysyłki |
| [`hardware_res.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/hardware_res.md) | Płytka LilyGo T-SIM7000G/T-SIM7080G z GSM i wbudowanym GPS; BH1750 | FireBeetle 2 ESP32-C6, bez GSM, GPS jako osobny moduł, bez BH1750 |
| [`Analiza_ryzyka.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/Analiza_ryzyka.md) | Na I²C: BME280, DS3231, SEN0321, SEN0574; DS18B20; czujnik NO₂ „SEN0571”; Wi-Fi poza zakresem | Na I²C są tylko BME280 i DS3231. NO₂ to SEN0574 (analogowy). Wi-Fi jest głównym sposobem odbioru danych |
| [`esp32_setup_research.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/esp32_setup_research.md), [`rpi_setup_research.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/outdated/rpi_setup_research.md) | Wcześniejsze badania; już wcześniej oznaczone jako nieaktualne | Nie porównywane z kodem |

## Usunięte fragmenty

- [`enclosure_and_materials_analysis.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/enclosure_and_materials_analysis.md), §4: punkt o tym, że kod ma wyłączać pomiar PM poniżej −20 °C. W kodzie nie ma takiego warunku.
- [`microcontroller_comparison.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/microcontroller_comparison.md), §3: „Wybór ostateczny: ESP32 (DevKit / WROOM-32)” z listą bibliotek (BH1750, PMS5003). Płytka to FireBeetle 2 ESP32-C6, a BH1750 nie jest używany.

Poprzednia wersja obu plików jest w historii gita.

## Zostawione mimo różnic

Te pliki są zapisem wymagań, zakupów lub historii, a nie opisem kodu, więc nie zostały ruszone:

- [`spec.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/spec.md): wymaga pomiaru poziomu światła, którego firmware nie wykonuje.
- [`shopping_list.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/shopping_list.md) i `shopping_list_table.md`: zawierają SEN0321 i DS18B20, a nie zawierają MQ131. Odnośniki w `shopping_list_table.md` prowadzą do stałego commita `d24e449`, więc nadal działają.
- [`feedback_summary.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/feedback_summary.md) i protokoły w `meeting-minutes/`: zapis dyskusji z danego dnia, w tym o starej wersji z GSM i płytce LilyGo.
- `schematics/`: schemat w tscircuit pokazuje starszy układ (ESP32-C6-DevKitC, PMS5003, BH1750, DS18B20, 2N7000 w masie PMS, inne piny). Aktualny układ: [Schemat połączeń]({{ '/wiring/' | relative_url }}) i [Sprzęt]({{ '/hardware/' | relative_url }}).

## Zgodne z kodem

- [`meeting-minutes/27-11-2026.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/meeting-minutes/27-11-2026.md): deep sleep, blokada pinów, odczyt baterii, panel WWW, pobieranie CSV, interwał w `Preferences`.
- [`meeting-minutes/19-11-2026.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/meeting-minutes/19-11-2026.md): MQ131 zasilany z 5 V wymaga dzielnika napięcia przed ADC.
- [`wifi_bluetooth_comparison.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/wifi_bluetooth_comparison.md): Wi-Fi jako punkt dostępowy włączany przyciskiem.
- [`microcontroller_comparison.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/microcontroller_comparison.md) §1–2 i [`coating-research.md`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/docs/coating-research.md): uzasadnienia niezależne od kodu.

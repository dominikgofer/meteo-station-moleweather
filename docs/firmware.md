---
layout: page
title: Firmware
permalink: /firmware/
---

Firmware to szkic Arduino w [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main) dla płytki FireBeetle 2 ESP32-C6.

| Plik | Odpowiedzialność |
|---|---|
| `main.ino` | Start, cykl pomiarowy, tryb Wi-Fi, deep sleep, ochrona baterii |
| `config.h` | Wszystkie stałe: piny, czasy, progi baterii, parametry kalibracji, dane punktu dostępowego |
| `sensors.cpp/.h` | Obsługa BME280, DS3231, PMS7003, GPS, czujników gazów i baterii |
| `sd_logger.cpp/.h` | Zapis i odczyt `/dane.csv` na karcie SD |
| `web_server.cpp/.h`, `web_ui.h` | Punkt dostępowy, API HTTP i strona panelu osadzona w pamięci programu |
| `logger.cpp/.h` | Bufor logów (32 linie po 160 znaków) udostępniany przez `/api/logs` |
| `types.h` | Struktura `Reading` i lista metryk |

Biblioteki: Adafruit BME280 (z Adafruit Unified Sensor), RTClib, PMS, TinyGPSPlus oraz moduły rdzenia Arduino-ESP32 (`WiFi`, `WebServer`, `SD`, `SPI`, `Preferences`).

## Start (`setup()`)

1. Zwolnienie blokad pinów po deep sleep i ustawienie pinów sterujących: obie szyny wyłączone, podświetlenie wyłączone, przycisk z pull-upem.
2. Jeśli to zimny start (brak przyczyny wybudzenia), zerowane są liczniki w pamięci RTC i losowany jest nowy identyfikator uruchomienia (`bootId`).
3. **Sprawdzenie baterii.** Jeśli jest krytycznie niska, stacja od razu przechodzi w uśpienie bez timera ([ochrona ogniwa](#ochrona-ogniwa)).
4. Wczytanie interwałów z pamięci nieulotnej (`Preferences`, przestrzeń `meteo`): `sleepSec` (domyślnie 900 s) i `wifiMs` (domyślnie 5000 ms).
5. Wybór trybu:
   - wybudzenie przyciskiem albo przycisk wciśnięty przy starcie → **tryb Wi-Fi**;
   - `sleepSec == 0` (stacja „wyłączona” z panelu) → natychmiast z powrotem deep sleep;
   - w pozostałych przypadkach (zimny start lub timer) → **cykl pomiarowy**.

Stan zachowywany w pamięci RTC między cyklami: licznik uruchomień, numer sekwencyjny pomiaru, `bootId`, flaga „długie czekanie na GPS” i flaga blokady baterii.

## Cykl pomiarowy

| Krok | Co się dzieje | Czas |
|---|---|---|
| 1 | Włączenie 3.3 V i **natychmiastowy odczyt BME280**, zanim grzałki gazów podniosą temperaturę wewnątrz obudowy | ~250 ms stabilizacji |
| 2 | Włączenie 5 V i rozgrzewanie PMS7003 oraz MQ131; w tym czasie ramki PMS i GPS są na bieżąco odbierane | `WARMUP_5V_MS` = 30 s |
| 3 | Odczyt PM, O₃ i NO₂, po czym **od razu wyłączenie szyny 5 V** | chwilę |
| 4 | Tylko po wyjściu z trybu Wi-Fi: jeśli nie ma fixa GPS, czekanie na niego do `GPS_FIRST_FIX_TIMEOUT_MS` (60 s liczone od początku cyklu) albo do uzyskania fixa | do 60 s |
| 5 | Odczyt GPS, zapis wiersza na SD, wyłączenie obu szyn, deep sleep | – |

Interwał między cyklami to `sleepSec` (domyślnie `SLEEP_INTERVAL_MIN` = 15 min). W trakcie czekania (kroki 2 i 4) co 10 ms sprawdzany jest przycisk, a co 1 s bateria.

Odczyt PM jest brany z ostatniej ramki odebranej od PMS7003; jeśli żadna nie dotarła w czasie rozgrzewania, PM zostaje puste.

## Tryb Wi-Fi

Wejście: wybudzenie przyciskiem z deep sleep, przycisk trzymany przy starcie albo przycisk wciśnięty co najmniej 40 ms w trakcie trwającego cyklu pomiarowego (cykl zostaje wtedy przerwany).

1. Szyna 5 V zostaje wyłączona, 3.3 V włączona.
2. Z karty SD wczytywane jest do 120 ostatnich wierszy (`HISTORY_SIZE`) do bufora w RAM i na tej podstawie ustalany jest numer sekwencyjny.
3. Startuje punkt dostępowy (SSID `ognistyzuczek`, kanał 6, maks. 4 klientów, adres `192.168.4.1`, WPA2; hasło jest w `config.h`) i serwer HTTP na porcie 80.
4. Podświetlenie przycisku zostaje włączone.
5. W pętli `loop()`: obsługa HTTP, odbiór GPS, sprawdzanie baterii co 5 s oraz **pomiar na żywo co `wifiMs` (domyślnie 5 s)**. Każdy taki pomiar trafia też do pliku CSV na SD.

Pomiar na żywo obejmuje BME280, NO₂ i GPS. PM i O₃ są puste, bo ich szyna 5 V jest wyłączona.

Wyjście: ponowne wciśnięcie przycisku (z odbiciem 40 ms) albo przycisk „Wyłącz stację” w panelu. Po wyjściu przyciskiem ustawiana jest flaga, dzięki której pierwszy pomiar timerowy poczeka dłużej na fix GPS.

`wifiMs` jest odczytywany z pamięci nieulotnej, ale panel i API **nie mają** sposobu, żeby go zmienić; w praktyce obowiązuje wartość domyślna 5000 ms.

## Ochrona ogniwa {#ochrona-ogniwa}

| Stała | Wartość | Znaczenie |
|---|---|---|
| `BATTERY_CRITICAL_V` | 3,25 V | Poniżej lub równo → blokada |
| `BATTERY_RECOVER_V` | 3,45 V | Dopiero od tego napięcia blokada jest zdejmowana (histereza) |
| `BATTERY_PRESENT_MIN_V` | 0,50 V | Poniżej uznajemy, że ogniwa nie ma (zasilanie z USB), i niczego nie blokujemy |

W blokadzie stacja wyłącza obie szyny i punkt dostępowy, wyłącza **wszystkie** źródła wybudzenia i zostawia tylko przycisk. Timer nie budzi stacji. Po naciśnięciu przycisku `setup()` ponownie mierzy napięcie i jeśli nadal jest poniżej 3,45 V, stacja natychmiast zasypia.

Napięcie jest sprawdzane przy starcie, co 1 s w trakcie cyklu i co 5 s w trybie Wi-Fi.

## Przeliczanie czujników gazowych {#gas-sensors}

Oba czujniki (MQ131 dla O₃, SEN0574 dla NO₂) mają wyjście analogowe. Firmware uśrednia 20 odczytów ADC (12 bitów, tłumienie 11 dB, `analogReadMilliVolts`), przelicza napięcie na pinie na napięcie czujnika (O₃ ma dzielnik 1:1, więc ×2) i oblicza stosunek Rs/R0:

```
Rs/R0 = V0 · (Vcc − Vs) / (Vs · (Vcc − V0))
ppm   = ppm_przy_2xR0 · (Rs/R0 − 1) ^ wykładnik
```

gdzie `V0` to napięcie czujnika w czystym powietrzu. Wynik jest ograniczany do zakresu czujnika, a dla `Rs/R0 ≤ 1,02` (strefa martwa szumu ADC) wynosi 0.

| Parametr | O₃ (MQ131-H) | NO₂ (SEN0574) |
|---|---|---|
| Zasilanie `Vcc` | 5,0 V | 3,3 V |
| Dzielnik przed ADC | ×2 | ×1 |
| `V0` w czystym powietrzu | 1,31 V | 2,55 V |
| ppm przy Rs/R0 = 2 | 200 | 3 |
| Wykładnik krzywej | 1,50 | 1,30 |
| Zakres (ograniczenie wyniku) | 1000 ppm | 10 ppm |

Co to oznacza dla interpretacji wyników:

- Wartości `V0` w `config.h` są oznaczone w komentarzu jako do wpisania po pomiarze w czystym powietrzu. Zmiana `V0` bezpośrednio przesuwa wyniki.
- Krzywa to uproszczone przybliżenie dwoma punktami z not katalogowych (Rs/R0 = 1 → 0 ppm, Rs/R0 = 2 → wartość z tabeli), a nie kalibracja względem wzorca.
- Wersja MQ131 użyta w kodzie jest opisana jako „High Concentration: 10–1000 ppm”. Ozon w powietrzu zewnętrznym występuje w ułamkach ppm, więc te odczyty należy traktować jako wskaźnik trendu, a nie pomiar stężenia.
- Nie ma kompensacji temperatury ani wilgotności.

## Konfiguracja w `config.h`

| Stała | Wartość domyślna | Efekt |
|---|---|---|
| `SLEEP_INTERVAL_MIN` | 15 | Domyślny odstęp między pomiarami; nadpisywany wartością zapisaną z panelu |
| `WARMUP_5V_MS` | 30000 | Czas rozgrzewania PMS7003 i MQ131 |
| `GPS_FIRST_FIX_TIMEOUT_MS` | 60000 | Maks. czekanie na fix po wyjściu z trybu Wi-Fi |
| `WIFI_SAMPLE_INTERVAL_MS` | 5000 | Odstęp pomiarów na żywo w trybie Wi-Fi |
| `HISTORY_SIZE` | 120 | Liczba pomiarów w buforze RAM dla panelu |
| `FORCE_RTC_SYNC` | `false` | `true` ustawia RTC na czas kompilacji przy każdym starcie |
| `DEBUG_ENABLED` | `true` | Włącza bufor logów i endpoint `/api/logs` |
| `DEBUG_USB` | `false` | Logi na porcie szeregowym USB (wyłączone) |
| `USE_MOCK_DATA` | `false` | Flaga pokazywana w JSON; nie zmienia zachowania czujników |

Jeśli DS3231 straci zasilanie (`lostPower()`), jest ustawiany na czas kompilacji szkicu, czyli na lokalny czas komputera, na którym zbudowano firmware.

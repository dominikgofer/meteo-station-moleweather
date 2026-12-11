---
layout: page
title: Interfejs WWW
permalink: /web-interface/
---

## Połączenie z panelem

1. Wciśnij przycisk Wi-Fi na stacji (zaświeci się pierścień LED wokół przycisku).
2. Połącz telefon lub laptop z siecią bezprzewodową `ognistyzuczek` (zabezpieczenie WPA2, hasło domyślne `123456789` zdefiniowane w [`config.h`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/code/main/config.h)). Stacja obsługuje jednocześnie do 4 klientów.
3. Otwórz w przeglądarce adres `http://192.168.4.1`. Sieć stacji nie ma dostępu do internetu — cały panel WWW (HTML, CSS, JS, ikony SVG) jest wbudowany bezpośrednio w pamięć Flash mikrokontrolera (`web_ui.h`).
4. Aby zakończyć sesję i powrócić do pomiarów automatycznych, wciśnij ponownie fizyczny przycisk na obudowie lub kliknij przycisk „Wyłącz stację” / „Przejdź w uśpienie” w panelu.

---

## Funkcjonalności panelu użytkownika

- **Kafelki pomiarowe:** Prezentują ostatnią poprawną wartość dla każdej metryki: Temperatura powietrza, Wilgotność, Ciśnienie atmosferyczne, PM1.0, PM2.5, PM10, Ozon (O₃) oraz Dwutlenek azotu (NO₂). Kliknięcie dowolnego kafelka przełącza aktywny wykres.
- **Wykresy i statystyki:** Rysowanie chronologiczne serii pomiarowej z osiami czasu oraz wyliczaniem wartości skrajnych i średnich (**Min / Śr / Max**) z bufora historii do 120 pomiarów.
- **Pasek stanu urządzenia:** Prezentuje poziom naładowania akumulatora (% oraz napięcie w woltach), czas od ostatniego pomiaru oraz stan połączenia z serwerem HTTP (odświeżanie co 2 s).
- **Pozycja GPS:** Współrzędne geograficzne (szerokość, długość), wysokość n.p.m. oraz liczba namierzonych satelitów (lub status „Brak fixa GPS”).
- **Narzędzia konfiguracyjne:**
  - Zmiana interwału wybudzania w trybie autonomicznym (od 1 do 1440 minut), zapisywana w pamięci nieulotnej `Preferences`.
  - Pobranie pełnego pliku `/dane.csv` bezpośrednio do pamięci telefonu/komputera.
  - Ręczne wyczyszczenie historii i pliku CSV na karcie SD.
  - Wyłączenie stacji (przejście w nieskończony deep sleep z wybudzeniem tylko przyciskiem).
- **Konsola logów diagnostycznych:** Podgląd ostatnich 32 linii komunikatów systemowych z bufora RAM wraz z funkcją kopiowania do schowka.

---

## Endpointy HTTP REST API

| Metoda | Ścieżka | Opis działania | Kody odpowiedzi |
|---|---|---|:---:|
| `GET` | `/` | Zwraca stronę panelu użytkownika (`web_ui.h`) z nagłówkiem `Cache-Control: no-store` | 200 |
| `GET` | `/api/data?boot=<id>&after=<n>` | Zwraca stan stacji oraz pomiary o identyfikatorze `id > after`. W przypadku niezgodności `bootId` zwraca pełną historię RAM (do 120 próbek). | 200 |
| `GET` | `/api/logs` | Zwraca bufor logów tekstowych `debugPrint()` jako `text/plain`. | 200 / 404 (gdy `!DEBUG_ENABLED`) |
| `POST` | `/api/settings?sleepMin=<min>` | Zapisuje nowy interwał wybudzania w `Preferences` (zakres 1–1440 min; wartość 0 wyłącza timer). | 200 / 400 (brak parametru) |
| `GET` | `/api/csv` | Strumieniuje zawartość pliku `/dane.csv` z karty microSD jako załącznik do pobrania. | 200 / 404 (brak pliku/karty) |
| `POST` | `/api/clear` | Czyści plik `/dane.csv` (zapisuje nowy nagłówek), zeruje historię w RAM i generuje nowy `bootId`. | 200 / 500 (błąd SD) |
| `POST` | `/api/poweroff` | Zapisuje interwał 0 s i usypia stację bez timera (wybudzenie wyłącznie przyciskiem). | 200 |

### Format odpowiedzi `/api/data` (JSON)

```json
{
  "boot": "a1b2c3d4",
  "mock": false,
  "debug": true,
  "sampleMs": 5000,
  "sleepSec": 900,
  "sleepMin": 15,
  "wifiSec": 5,
  "capacity": 120,
  "uptimeMs": 123456,
  "freeHeap": 150000,
  "clients": 1,
  "batV": 3.92,
  "batPct": 74,
  "rows": [
    {
      "id": 42,
      "ms": 120000,
      "utc": 1796400000,
      "v": [21.40, 48.20, 1008.30, null, 12, 18, 25, 0.04, 0.012],
      "lat": 50.061234,
      "lon": 19.937456,
      "alt": 215.40,
      "fix": true,
      "sats": 7
    }
  ]
}
```

Kolejność indeksów w tablicy `v`:
- `v[0]`: Temperatura powietrza BME280 (°C)
- `v[1]`: Wilgotność względna BME280 (%)
- `v[2]`: Ciśnienie atmosferyczne BME280 (hPa)
- `v[3]`: Sonda zewnętrzna (zawsze `null` — niezaimplementowana)
- `v[4]`: PM1.0 Plantower PMS7003 (µg/m³)
- `v[5]`: PM2.5 Plantower PMS7003 (µg/m³)
- `v[6]`: PM10 Plantower PMS7003 (µg/m³)
- `v[7]`: Ozon Winsen MQ131-H (ppm)
- `v[8]`: Dwutlenek azotu DFRobot SEN0574 (ppm)

---

## Format pliku `dane.csv` na karcie microSD

Plik rejestru zapisywany jest w głównym katalogu karty jako `/dane.csv` z separatorem średnika (`;`).

### Dokładny nagłówek kolumn
```
Data_Czas;Temperatura_C;Cisnienie_hPa;WysokoscBME_m;Wilgotnosc_%;PM1_0_ug3;PM2_5_ug3;PM10_0_ug3;O3_ppm;NO2_ppm;Szer_Geogr;Dlug_Geogr;Satelity;WysokoscGPS_m
```

### Reguły formatowania i obsługa stanów niepełnych danych

| Kolumna | Format przy poprawnym odczycie | Wartość przy braku danych / błędzie | Uwagi interpretacyjne |
|---|---|:---:|---|
| `Data_Czas` | `RRRR-MM-DD GG:MM:SS` (z DS3231) | `Uptime_<ms>ms` | Czas z RTC. Bez RTC podawany jest czas pracy od startu bieżącego wybudzenia. |
| `Temperatura_C` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `0.00` | Błąd odczytu magistrali I²C BME280 |
| `Cisnienie_hPa` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `0.00` | Błąd odczytu magistrali I²C BME280 |
| `WysokoscBME_m` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `0.00` | Wyliczana z ciśnienia względem $$p_0 = 1013,25\text{ hPa}$$ |
| `Wilgotnosc_%` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `0.00` | Błąd odczytu magistrali I²C BME280 |
| `PM1_0_ug3` | Liczba całkowita | `Brak` | Brak ramki PMS7003 lub wyłączona szyna 5 V (tryb Wi-Fi) |
| `PM2_5_ug3` | Liczba całkowita | `Brak` | Brak ramki PMS7003 lub wyłączona szyna 5 V (tryb Wi-Fi) |
| `PM10_0_ug3` | Liczba całkowita | `Brak` | Brak ramki PMS7003 lub wyłączona szyna 5 V (tryb Wi-Fi) |
| `O3_ppm` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `Brak` | Wyłączona szyna 5 V (tryb Wi-Fi) lub błąd ADC |
| `NO2_ppm` | Liczba zmiennoprzecinkowa (3 m. po przecinku) | `0.000` | Wartość 0.000 oznacza stężenie w strefie martwej ($$R_s/R_0 \le 1,02$$) |
| `Szer_Geogr` | Format dziesiętny (6 m. po przecinku) | `Brak_Fixu` | Brak aktualnego fixa GPS (wiek pozycji > 10 s) |
| `Dlug_Geogr` | Format dziesiętny (6 m. po przecinku) | `Brak_Fixu` | Brak aktualnego fixa GPS (wiek pozycji > 10 s) |
| `Satelity` | Liczba całkowita | `0` | Liczba satelitów może być > 0 nawet przy braku pełnego fixa 3D |
| `WysokoscGPS_m` | Liczba zmiennoprzecinkowa (2 m. po przecinku) | `Brak_Fixu` | Wysokość n.p.m. z odbiornika GPS |

---

## Szczegóły zachowania danych i przypadki brzegowe

1. **Rzeczywisty interwał między rekordami:**
   Wartość `sleepSec` (domyślnie 900 s = 15 minut) to czas spędzony w **głębokim uśpieniu** (*deep sleep*). Całkowity czas między kolejnymi wierszami w pliku CSV wynosi:

   $$T_{\text{cyklu}} = \text{sleepSec} + 0,25\text{ s (stabilizacja 3.3V)} + 30,0\text{ s (rozgrzewanie 5V)} + T_{\text{I/O}}$$

   czyli około **15 minut i 31 sekund** (lub dłużej, jeśli po wyjściu z trybu Wi-Fi aktywowało się oczekiwanie na pierwszy fix GPS do 60 s).
2. **Konwencja czasu i strefa czasowa RTC:**
   Zegar DS3231 podczas synchronizacji przyjmuje czas lokalny komputera kompilującego. W pliku CSV zapisywany jest dokładny ciąg tekstowy `Data_Czas`. Przy braku zasilania RTC lub wyjętej baterii pastylkowej znacznik czasu ma postać `Uptime_<ms>ms`.
3. **Pomiary na żywo w trybie Wi-Fi:**
   Podczas aktywnego punktu dostępowego szyna 5 V jest wyłączona ze względów bilansu prądowego. Pomiary na żywo (generowane co 5 s) rejestrują w pliku CSV wartości `Brak` w kolumnach PM oraz O₃, podczas gdy BME280, NO₂ i GPS mierzą na bieżąco.
4. **Brak karty microSD lub błąd zapisu:**
   W przypadku braku lub uszkodzenia karty microSD tryb Wi-Fi nadal działa poprawnie — pomiary na żywo są buforowane w pamięci RAM mikrokontrolera i wyświetlane na wykresach w przeglądarce.

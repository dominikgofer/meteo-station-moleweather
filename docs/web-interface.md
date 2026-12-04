---
layout: page
title: Interfejs WWW i dane
permalink: /web-interface/
---

## Połączenie z panelem

1. Wciśnij przycisk Wi-Fi na stacji (zapali się jego podświetlenie).
2. Połącz telefon z siecią `ognistyzuczek` (WPA2, hasło w [`config.h`](https://github.com/dominikgofer/meteo-station-moleweather/blob/main/code/main/config.h)). Stacja przyjmuje maksymalnie 4 klientów.
3. Otwórz `http://192.168.4.1`. Sieć nie ma dostępu do internetu, więc strona nie ładuje niczego z zewnątrz: cały panel jest wbudowany w firmware.
4. Aby wyjść, wciśnij przycisk jeszcze raz albo użyj „Wyłącz stację” w panelu.

## Co pokazuje panel

- Kafelki z ostatnią poprawną wartością: temperatura, wilgotność, ciśnienie, PM1.0, PM2.5, PM10, O₃, NO₂. Kliknięcie kafelka zmienia wykres.
- Wykres wybranego parametru z osią czasu (z RTC, a bez RTC z czasu pracy) oraz statystykami Min / Śr / Max z bufora do 120 pomiarów.
- Pasek stanu: bateria (% i V), wiek ostatniego pomiaru, informacja o utracie połączenia. Panel odświeża dane co 2 s.
- Pozycja GPS: współrzędne, wysokość i liczba satelitów albo „Brak fixa GPS”.
- Zarządzanie: ustawienie interwału pomiarów bez Wi-Fi (1–1440 min), pobranie CSV, wyczyszczenie danych, wyłączenie stacji.
- Konsola logów (sekcja debug, widoczna gdy `DEBUG_ENABLED`): ostatnie 32 linie logu, kopiowanie do schowka.

Kafelki nie obejmują czujnika `PROBE_TEMP`: nie jest zaimplementowany.

## Endpointy HTTP

| Metoda | Ścieżka | Opis |
|---|---|---|
| GET | `/` | Strona panelu (`Cache-Control: no-store`) |
| GET | `/api/data?boot=<id>&after=<n>` | Stan stacji i pomiary o `id` większym niż `after`. Jeśli `boot` nie zgadza się z aktualnym `bootId`, zwracana jest cała historia. |
| GET | `/api/logs` | Bufor logów jako tekst; 404, gdy `DEBUG_ENABLED` jest wyłączone |
| POST | `/api/settings?sleepMin=<min>` | Zapisuje interwał w pamięci nieulotnej. Wartości powyżej 1440 są obcinane do 1440. Akceptowany jest też `sleepSec` (ograniczany do 60–86400 s). Wartość 0 wyłącza stację. Brak obu parametrów → 400. |
| GET | `/api/csv` | Pobranie `/dane.csv` z karty SD (404 bez pliku) |
| POST | `/api/clear` | Czyści `/dane.csv` (zostaje sam nagłówek), historię w RAM i licznik, generuje nowy `bootId` |
| POST | `/api/poweroff` | Zapisuje interwał 0 i usypia stację bez timera; obudzić ją może tylko przycisk |

Zmieniony interwał obowiązuje od najbliższego uśpienia; nie ma osobnego endpointu na interwał pomiarów na żywo.

### Odpowiedź `/api/data`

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
      "v": [21.4, 48.2, 1008.3, null, null, null, null, null, 0.012],
      "lat": 50.061234,
      "lon": 19.937456,
      "alt": 215.4,
      "fix": true,
      "sats": 7
    }
  ]
}
```

Tablica `v` ma stałą kolejność indeksów:

| Indeks | Metryka | Jednostka |
|---:|---|---|
| 0 | `AIR_TEMP` | °C |
| 1 | `HUMIDITY` | % |
| 2 | `PRESSURE` | hPa |
| 3 | `PROBE_TEMP` | zawsze `null` (nie zaimplementowane) |
| 4 | `PM1` | µg/m³ |
| 5 | `PM25` | µg/m³ |
| 6 | `PM10` | µg/m³ |
| 7 | `O3` | ppm |
| 8 | `NO2` | ppm |

Brak wartości to `null`. `utc` równe 0 oznacza brak RTC. Przykładowe wartości powyżej są ilustracyjne.

## Plik `dane.csv` na karcie SD

Plik `/dane.csv`, separator `;`, jeden wiersz na pomiar, nagłówek dokładnie:

```
Data_Czas;Temperatura_C;Cisnienie_hPa;WysokoscBME_m;Wilgotnosc_%;PM1_0_ug3;PM2_5_ug3;PM10_0_ug3;O3_ppm;NO2_ppm;Szer_Geogr;Dlug_Geogr;Satelity;WysokoscGPS_m
```

| Kolumna | Format | Gdy brak danych |
|---|---|---|
| `Data_Czas` | `RRRR-MM-DD GG:MM:SS` z DS3231 | `Uptime_<ms>ms` |
| `Temperatura_C`, `Cisnienie_hPa`, `Wilgotnosc_%` | 2 miejsca po przecinku | **`0.00`** |
| `WysokoscBME_m` | 2 miejsca; z ciśnienia i 1013,25 hPa | `0.00` |
| `PM1_0_ug3`, `PM2_5_ug3`, `PM10_0_ug3` | liczba całkowita | `Brak` |
| `O3_ppm` | 2 miejsca | `Brak` |
| `NO2_ppm` | 3 miejsca | **`0.000`** |
| `Szer_Geogr`, `Dlug_Geogr` | 6 miejsc | `Brak_Fixu` |
| `Satelity` | liczba całkowita | `0` |
| `WysokoscGPS_m` | 2 miejsca | `Brak_Fixu` |

Przy analizie danych trzeba pamiętać o dwóch rzeczach:

- Dla temperatury, ciśnienia, wilgotności i NO₂ brak odczytu jest zapisywany jako zero, nie jako `Brak`. Zero jest więc nieodróżnialne od prawdziwego wyniku (dla NO₂ zero jest też poprawnym wynikiem w strefie martwej).
- Do tego samego pliku trafiają zarówno pomiary timerowe (z PM i O₃), jak i pomiary na żywo z trybu Wi-Fi (co 5 s, bez PM i O₃). Długa sesja Wi-Fi dodaje do pliku wiele wierszy z `Brak` w kolumnach PM i O₃.

Przy wejściu w tryb Wi-Fi firmware czyta cały plik i do bufora RAM bierze ostatnie 120 wierszy.

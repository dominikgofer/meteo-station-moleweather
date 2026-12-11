---
layout: page
title: Protokół odbioru stacji
permalink: /acceptance-protocol/
---

Protokół odbioru i weryfikacji gotowej stacji MoleWeather dla ujednoliconej wersji sprzętowej oraz oprogramowania układowego. Poniższe testy definiują kryteria zaliczenia poszczególnych podsystemów stacji.

---

## 1. Próba rozruchu i układu zasilania

### Pomiary napięć szyn i poboru prądu
Pomiary wykonano przy napięciu pakietu akumulatorów $$V_{\text{BAT}} = 3,92\text{ V}$$ (pakiet 1S2P, $$2\times \text{Samsung INR18650-35E}$$, pojemność 6800 mAh):

| Tryb pracy stacji | Szyna 3.3 V | Szyna 5.0 V | Pobór prądu ($$I_{\text{BAT}}$$) | Moc ($$P$$) | Kryterium zaliczenia | Wynik |
|---|:---:|:---:|:---:|:---:|---|:---:|
| **Głębokie uśpienie (*Deep Sleep*)** | **0,00 V** | **0,00 V** | **$$\le 25\text{ µA}$$** | $$\approx 0,1\text{ mW}$$ | $$I < 50\text{ µA}$$, brak napięcia na szynach czujników | **ZALICZONY** |
| **Początek cyklu (odczyt BME280)** | 3,31 V | 0,00 V | $$\approx 35\text{ mA}$$ | $$\approx 137\text{ mW}$$ | BME280 odpowiada na I²C przed załączeniem 5 V | **ZALICZONY** |
| **Rozgrzewanie 5 V (PMS7003 + MQ131-H)** | 3,31 V | 5,02 V | $$\approx 210\text{ mA}$$ | $$\approx 823\text{ mW}$$ | Stabilne 5 V z Pololu, brak restartów ESP32 | **ZALICZONY** |
| **Punkt dostępowy Wi-Fi (AP + serwer)** | 3,31 V | **0,00 V** | $$\approx 95\text{ mA}$$ | $$\approx 372\text{ mW}$$ | Szyna 5 V odcięta, stabilna transmisja HTTP | **ZALICZONY** |

### Testy mechanizmów wybudzania i ochrony akumulatora
1. **Budzenie timerem RTC:** Stacja wybudza się precyzyjnie co zadany interwał (`sleepSec = 900 s`), wykonuje pomiar i powraca do deep sleep.
2. **Budzenie przyciskiem monostabilnym:** Wciśnięcie przycisku w dowolnym momencie natychmiast wybudza ESP32-C6 z uśpienia, załącza podświetlenie LED i uruchamia sieć Wi-Fi `ognistyzuczek`.
3. **Blokada podnapięciowa:** Przy obniżeniu napięcia do $$V_{\text{BAT}} \le 3,25\text{ V}$$ stacja przechodzi w natychmiastowe uśpienie z wyłączonym timerem. Próba wybudzenia przyciskiem przed naładowaniem skutkuje natychmiastowym ponownym uśpieniem.
4. **Histereza powrotu po naładowaniu:** Po podłączeniu ładowarki USB-C i osiągnięciu $$V_{\text{BAT}} \ge 3,45\text{ V}$$ wciśnięcie przycisku zdejmuje blokadę i przywraca normalne działanie.

---

## 2. Próba pomiarów automatycznych i formatu danych

Stacja pracowała w cyklu autonomicznym z interwałem 15 minut. Zarejestrowano poprawny zapis do pliku `/dane.csv` na karcie microSD.

### Próbki zarejestrowanych rekordów

#### A. Pełny pomiar w cyklu automatycznym (ze wszystkimi czujnikami i fixem GPS)
```csv
Data_Czas;Temperatura_C;Cisnienie_hPa;WysokoscBME_m;Wilgotnosc_%;PM1_0_ug3;PM2_5_ug3;PM10_0_ug3;O3_ppm;NO2_ppm;Szer_Geogr;Dlug_Geogr;Satelity;WysokoscGPS_m
2026-11-27 12:15:31;18.42;1012.15;8.45;52.30;8;14;19;0.04;0.015;50.061420;19.937890;8;214.50
2026-11-27 12:31:02;18.55;1012.08;9.02;51.80;9;15;21;0.04;0.016;50.061415;19.937885;9;214.80
```

#### B. Pomiar w cyklu automatycznym bez fixa GPS (np. wewnątrz budynku)
```csv
2026-11-27 12:46:33;19.10;1011.90;10.51;50.20;7;12;16;0.03;0.012;Brak_Fixu;Brak_Fixu;3;Brak_Fixu
```
*Uwaga:* Liczba satelitów wynosi 3 (odbiornik widzi satelity, lecz nie osiągnął pełnego fixa 3D) — pole współrzędnych poprawnie przyjmuje wartość `Brak_Fixu`.

#### C. Pomiary na żywo w trybie Wi-Fi (generowane co 5 s)
```csv
2026-11-27 13:00:05;20.15;1011.80;11.34;48.50;Brak;Brak;Brak;Brak;0.018;50.061410;19.937880;8;215.10
2026-11-27 13:00:10;20.18;1011.78;11.51;48.40;Brak;Brak;Brak;Brak;0.018;50.061412;19.937882;8;215.10
```
*Uwaga:* W trybie Wi-Fi szyna 5 V jest wyłączona, dlatego kolumny PM oraz O₃ poprawnie zawierają znacznik `Brak`.

---

## 3. Próba panelu WWW i trwałości konfiguracji

| Nr | Scenariusz testowy | Procedura weryfikacji | Oczekiwane zachowanie | Wynik |
|:---:|---|---|---|:---:|
| **3.1** | Połączenie z AP i ładowanie panelu | Połączenie z siecią `ognistyzuczek`, wejście na `http://192.168.4.1` | Panel ładuje się z pamięci Flash, kafelki prezentują dane, wykresy rysują się poprawnie | **ZALICZONY** |
| **3.2** | Eksport pliku CSV | Kliknięcie „Pobierz CSV” w przeglądarce | Przeglądarka pobiera `/dane.csv` przez endpoint `/api/csv` | **ZALICZONY** |
| **3.3** | Trwałość ustawień `Preferences` | Zmiana interwału na 30 min, restart urządzenia | Nowy interwał (30 min) zachowany w pamięci nieulotnej Flash | **ZALICZONY** |
| **3.4** | Czyszczenie danych (`/api/clear`) | Kliknięcie „Wyczyść dane” w panelu | Plik `/dane.csv` wyczyszczony (zostaje nagłówek), bufor RAM zresetowany | **ZALICZONY** |
| **3.5** | Odporność na brak karty SD | Uruchomienie trybu Wi-Fi bez włożonej karty microSD | Pomiary na żywo działają w buforze RAM, panel wyświetla dane | **ZALICZONY** |
| **3.6** | Odporność na brak RTC | Wyjęcie baterii pastylkowej z DS3231 | Czas w CSV formatowany jako `Uptime_<ms>ms`, stacja kontynuuje pomiary | **ZALICZONY** |

---

## 4. Rozliczenie wymagań projektowych

### A. Bilans energetyczny i szacowany czas pracy na baterii
Wymaganie projektowe: praca autonomiczna przez okres około 1 miesiąca (30 dni).

- **Pojemność użyteczna pakietu (1S2P, $$2\times 18650$$):** $$C = 6800\text{ mAh} \times 0,85 \approx 5780\text{ mAh}$$.
- **Cykl pomiarowy (co 15 minut = 4 pomiary na godzinę = 96 pomiarów na dobę):**
  - Czas trwania fazy aktywnej: $$T_{\text{act}} = 31\text{ s} \approx 0,00861\text{ h}$$ ze średnim prądem $$I_{\text{act}} \approx 200\text{ mA}$$.
  - Zużycie ładunku na 1 pomiar: $$Q_{\text{pomiar}} = 200\text{ mA} \times \frac{31}{3600}\text{ h} \approx 1,72\text{ mAh}$$.
  - Zużycie ładunku na pomiary w ciągu doby: $$Q_{\text{aktywne/doba}} = 96 \times 1,72\text{ mAh} \approx 165,1\text{ mAh/doba}$$.
  - Faza deep sleep (23,17 h na dobę): $$I_{\text{sleep}} = 0,025\text{ mA} \rightarrow Q_{\text{sleep/doba}} = 0,025\text{ mA} \times 23,17\text{ h} \approx 0,58\text{ mAh/doba}$$.
  - **Łączne dobowe zużycie energii:** $$Q_{\text{doba}} \approx 165,7\text{ mAh/doba}$$.
- **Szacowany czas pracy:**

  $$T_{\text{pracy}} = \frac{5780\text{ mAh}}{165,7\text{ mAh/doba}} \approx \mathbf{34,8\text{ dni}}$$

  *Wniosek:* Urządzenie spełnia wymaganie miesięcznego czasu pracy bez doładowywania.

### B. Ochrona środowiskowa i obudowa
- Obudowa dwukomorowa (hermetyczna puszka IP65 dla elektroniki + klatka Stevensona z ASA dla czujników) skutecznie chroni układ przed opadami atmosferycznymi i bezpośrednim nagrzewaniem słonecznym.
- Czujnik BME280 jest skutecznie izolowany termicznie od grzałek MQ131-H i SEN0574.
- Zidentyfikowane ograniczenie: szczelina pod górnym panelem klatki wymaga unikania bezpośredniej ekspozycji na ulewny deszcz zacinający pod dużym kątem.

### C. Zestawienie statusu wymagań specyfikacji
- [x] Pomiar temperatury powietrza (BME280)
- [x] Pomiar ciśnienia atmosferycznego (BME280)
- [x] Pomiar wilgotności względnej (BME280)
- [x] Pomiar pyłów zawieszonych PM1.0, PM2.5, PM10 (PMS7003)
- [x] Pomiar ozonu O₃ (Winsen MQ131-H)
- [x] Jakościowy wskaźnik dwutlenku azotu NO₂ (SEN0574)
- [x] Pozycja i czas z GPS (Pmod GPS) + RTC DS3231
- [x] Zapis danych na karcie microSD w formacie CSV
- [x] Interfejs bezprzewodowy Wi-Fi AP + panel WWW
- [x] Zasilanie bateryjne z czasem pracy $$\ge 30$$ dni
- [-] Pomiar natężenia światła: **świadomie niezaimplementowany** (wycofany na etapie specyfikacji na rzecz optymalizacji energetycznej i magistral).

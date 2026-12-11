---
layout: page
title: Firmware
permalink: /firmware/
---

Oprogramowanie układowe stacji MoleWeather to szkic Arduino znajdujący się w katalogu [`code/main/`](https://github.com/dominikgofer/meteo-station-moleweather/tree/main/code/main), przeznaczony dla mikrokontrolera DFRobot FireBeetle 2 ESP32-C6 (architektura RISC-V).

## Struktura kodu źródłowego

| Plik | Odpowiedzialność |
|---|---|
| `main.ino` | Główna pętla startowa `setup()`/`loop()`, sekwencjonowanie cyklu pomiarowego, tryb Wi-Fi AP, głębokie uśpienie (*deep sleep*), ochrona podnapięciowa baterii |
| `config.h` | Wszystkie stałe konfiguracyjne: przypisania pinów GPIO, czasy rozgrzewania i uśpienia, progi baterii, współczynniki czujników gazowych, parametry Wi-Fi AP |
| `sensors.cpp/.h` | Obsługa BME280, RTC DS3231, PMS7003, modułu GPS, przeliczanie napięć z ADC dla O₃, NO₂ i baterii |
| `sd_logger.cpp/.h` | Inicjalizacja magistrali SPI, formatowanie nagłówków, zapis i odczyt rekordów `/dane.csv` na karcie microSD |
| `web_server.cpp/.h` | Konfiguracja punktu dostępowego Wi-Fi, obsługa endpointów REST API HTTP (`/api/data`, `/api/logs`, `/api/settings`, `/api/csv`, `/api/clear`, `/api/poweroff`) |
| `web_ui.h` | Kompletna strona panelu użytkownika HTML/CSS/JavaScript osadzona w pamięci Flash (`PROGMEM`), wykresy SVG, statystyki, konsola logów |
| `logger.cpp/.h` | Kołowy bufor logów diagnostycznych w pamięci RAM (32 linie po 160 znaków) udostępniany przez `/api/logs` |
| `types.h` | Definicja struktury `Reading` oraz wyliczenia metryk pomiarowych |

---

## Środowisko i powtarzalna kompilacja

Aby uzyskać w pełni odtwarzaną kompilację firmware:

### 1. Wymagane narzędzia
- **Arduino IDE** (wersja 2.3.0 lub nowsza) lub **Arduino CLI** (wersja 1.0.0+)
- **Pakiet płytki:** `esp32 by Espressif Systems` (sprawdzona i zalecana wersja: **3.0.7** lub 2.0.17)

### 2. Ustawienia płytki w menu Narzędzia (Tools)
- **Płytka (Board):** `DFRobot FireBeetle 2 ESP32-C6` (lub `ESP32C6 Dev Module`)
- **USB CDC On Boot:** `Enabled`
- **Flash Size:** `4MB (32Mb)`
- **Partition Scheme:** `Default 4MB with spiffs` (lub `Minimal SPIFFS`)
- **CPU Frequency:** `160MHz`
- **Upload Speed:** `921600` (lub `460800` przy niestabilnym kablu USB)

### 3. Wymagane biblioteki zewnętrzne

| Biblioteka | Autor / Repozytorium | Wersja | Uwagi / Zależności |
|---|---|:---:|---|
| **Adafruit BME280 Library** | Adafruit | 2.2.4 | Wymaga zależności: **Adafruit Unified Sensor** (1.1.14) oraz **Adafruit BusIO** (1.16.1) |
| **RTClib** | Adafruit | 2.1.4 | Obsługa układu DS3231 przez magistralę I²C |
| **PMS Library** | Fu-Hsi Kung ([fu-hsi/PMS](https://github.com/fu-hsi/PMS)) | 1.1.0 | Parsowanie ramek UART czujnika pyłu Plantower |
| **TinyGPSPlus** | Mikal Hart ([mikalhart/TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus)) | 1.0.3 | Parsowanie zdań NMEA z odbiornika GPS |
| **Rdzeń ESP32** | Espressif Systems | wbudowane | `WiFi`, `WebServer`, `SD`, `SPI`, `Preferences`, `driver/gpio.h`, `driver/rtc_io.h` |

### 4. Profil Arduino CLI (`sketch.yaml`)
W katalogu `code/main/` znajduje się gotowy plik konfiguracyjny `sketch.yaml`:
```yaml
default_profile: esp32c6
profiles:
  esp32c6:
    fqbn: esp32:esp32:dfrobot_firebeetle2_esp32c6
    platforms:
      - platform: esp32:esp32 (3.0.7)
    libraries:
      - Adafruit BME280 Library (2.2.4)
      - Adafruit Unified Sensor (1.1.14)
      - Adafruit BusIO (1.16.1)
      - RTClib (2.1.4)
      - PMS Library (1.1.0)
      - TinyGPSPlus (1.0.3)
```
Kompilacja i wgranie przez CLI:
```bash
arduino-cli compile --profile esp32c6 code/main
arduino-cli upload -p /dev/ttyACM0 --profile esp32c6 code/main
```

---

## Procedura pierwszego uruchomienia (Krok po kroku)

1. **Przygotowanie karty microSD:** Sformatuj kartę pamięci (np. GoodRAM 16 GB Class 10) w systemie plików **FAT32** z domyślnym rozmiarem klastra. Umieść kartę w gnieździe czytnika.
2. **Bateria RTC:** Upewnij się, że w koszyku modułu DS3231 znajduje się sprawna bateria podtrzymująca (CR2032 lub ML1220/LIR2032).
3. **Ustawienie czasu zegara RTC:**
   - Otwórz plik `code/main/config.h` i zmień tymczasowo flagę:
     ```cpp
     inline constexpr bool FORCE_RTC_SYNC = true;
     ```
   - Skompiluj i wgraj program do płytki. Po uruchomieniu zegar DS3231 zostanie zsynchronizowany z czasem systemowym komputera w momencie kompilacji.
   - Przestaw flagę z powrotem na `FORCE_RTC_SYNC = false` i wgraj szkic ponownie, aby nie nadpisywać czasu przy kolejnych restartach.
4. **Wgrywanie i tryb bootloadera:**
   - Podłącz płytkę kablem USB-C do komputera. Wybierz odpowiedni port szeregowy.
   - Jeśli programator zgłosi błąd połączenia (*Failed to connect to ESP32-C6*): wciśnij i przytrzymaj przycisk **BOOT** na płytce, wciśnij krótko przycisk **RST**, po czym zwolnij **BOOT**. Płytka przejdzie w tryb programowania ROM bootloadera.
5. **Testowanie na zasilaniu USB vs pakiet bateryjny:**
   - *Start na samym kablu USB:* Napięcie baterii na GPIO 0 wynosi < 0,50 V. Firmware automatycznie wykrywa brak akumulatora i pomija procedurę blokady podnapięciowej. Pamiętaj: przetwornica 5 V i czujniki PMS7003/MQ131 nie zadziałają bez podłączonego pakietu akumulatorów na wejściu klucza.
   - *Start z pakietem 1S2P Li-ion:* Po włączeniu zasilania stacja wykonuje pełny cykl pomiarowy (włączenie 3.3V $$\rightarrow$$ natychmiastowy odczyt BME280 $$\rightarrow$$ włączenie 5V $$\rightarrow$$ 30 s rozgrzewania PMS/O₃/NO₂/GPS $$\rightarrow$$ zapis rekordu do `/dane.csv` $$\rightarrow$$ odcięcie szyn $$\rightarrow$$ przejście w deep sleep na 15 min).
6. **Wybudzenie ze stanu wyłączenia (`sleepSec = 0`):**
   - Jeśli stacja została wyłączona z poziomu panelu (ustawiony interwał 0 s), timer uśpienia nie jest aktywny.
   - Aby przywrócić pracę: wciśnij fizyczny przycisk na obudowie $$\rightarrow$$ stacja uruchomi punkt dostępowy Wi-Fi $$\rightarrow$$ połącz się z siecią `ognistyzuczek` $$\rightarrow$$ w panelu pod `http://192.168.4.1` ustaw interwał (np. 15 minut) i kliknij „Zapisz”.

---

## Szkice testowe i diagnostyka

W katalogu `code/` znajdują się samodzielne szkice testowe pojedynczych modułów. Należy pamiętać o różnicach w przypisaniach pinów względem finalnego firmware:

* **Czytnik SD (`code/SD_Test.ino`):** Wczesny szkic testowy używał pinów SPI 19/20. W gotowej stacji czytnik podłączony jest pod **CS: 18, MOSI: 22, MISO: 23, SCK: 21**.
* **Moduł GPS (`code/PmodGPS.ino`):** Wczesny szkic używał `Serial1` na pinach 4/5. W finalnym firmware GPS obsługiwany jest przez **`Serial0` na pinach RX: 17, TX: 16**, aby zwolnić port `Serial1` dla czujnika pyłu PMS7003 (piny 5/4).
* **System logowania:**
  - Funkcja `debugPrint()` zapisuje komunikaty do kołowego bufora RAM (32 wpisy), który można przeglądać w panelu WWW lub przez endpoint `/api/logs`. Bufor RAM jest czyszczony po każdym cyklu deep sleep.
  - Włączenie flagi `DEBUG_USB = true` w `config.h` powoduje równoległe przesyłanie logów przez wbudowany port szeregowy USB CDC (przydatne podczas pracy diagnostycznej na biurku).

---

## Przeliczanie czujników gazowych i stabilizacja

### 1. Procedura wyznaczania napięcia bazowego $$V_0$$
Wartości $$V_0$$ określają napięcie czujnika w czystym powietrzu atmosferycznym:
* **$$V_0 = 1,31\text{ V}$$ dla O₃ (MQ131-H):** Zmierzone po wygrzaniu czujnika w czystym powietrzu otoczenia przy zasilaniu 5.0 V (napięcie sensora po uwzględnieniu dzielnika 1:1, czyli $$2 \times V_{\text{pin}}$$).
* **$$V_0 = 2,55\text{ V}$$ dla NO₂ (SEN0574):** Zmierzone po ustabilizowaniu grzałki MEMS w czystym powietrzu przy zasilaniu 3.3 V.

### 2. Wygrzewanie wstępne (*burn-in*) vs stabilizacja cykliczna
* **Wygrzewanie wstępne nowego sensora:** Zgodnie z dokumentacją Winsen, czujnik MQ131 wymaga ponad 48 godzin ciągłego wygrzewania grzałki przed pierwszym użyciem pomiarowym. Czujnik DFRobot SEN0574 wymaga min. 5 minut wstępnej stabilizacji.
* **Stabilizacja w cyklu uśpienia:** W standardowym cyklu stacja załącza szynę 5 V na **30 sekund** (`WARMUP_5V_MS = 30000`). W tym czasie grzałka osiąga stabilną temperaturę pracy, a wentylator PMS7003 uzyskuje stabilny, laminarny przepływ powietrza w komorze laserowej (zgodnie z zaleceniem Plantower $$\ge 30\text{ s}$$).

### 3. Krzywe czułości i interpretacja jednostki `ppm`
Firmware wylicza rezystancję sensora i przybliża stężenie gazu wzorami:

$$\frac{R_s}{R_0} = \frac{V_0 \cdot (V_{cc} - V_s)}{V_s \cdot (V_{cc} - V_0)}$$

$$\text{ppm} = \text{ppm}_{\text{przy } 2\times R_0} \cdot \left(\frac{R_s}{R_0} - 1\right)^{\text{wykładnik}}$$


* **Ozon (MQ131-H):** Przyjęto $$R_s/R_0 = 2$$ przy 200 ppm oraz wykładnik 1.50 na podstawie charakterystyki czujnika wysokich stężeń (10–1000 ppm). W czystym powietrzu zewnętrznym odczyty służą jako wskaźnik trendu jakościowego.
* **Dwutlenek azotu (SEN0574 / GM-102B):** Przyjęto $$R_s/R_0 = 2$$ przy 3 ppm oraz wykładnik 1.30 (zakres 0.1–10 ppm).
* **Strefa martwa:** Dla $$R_s/R_0 \le 1,02$$ firmware zwraca wartość 0.00 ppm, eliminując szum kwantyzacji przetwornika ADC.

---

## Ochrona ogniwa akumulatora {#ochrona-ogniwa}

| Parametr w `config.h` | Wartość | Znaczenie i reakcja systemu |
|---|:---:|---|
| `BATTERY_CRITICAL_V` | **3,25 V** | Napięcie krytycznego rozładowania. Przy $$\le 3,25\text{ V}$$ stacja natychmiast odcina obie szyny zasilania, wyłącza Wi-Fi i przechodzi w uśpienie bez timera. |
| `BATTERY_RECOVER_V` | **3,45 V** | Próg histerezy powrotu. Dopiero po naładowaniu pakietu powyżej 3,45 V i wciśnięciu przycisku blokada zostaje zdjęta. |
| `BATTERY_PRESENT_MIN_V` | **0,50 V** | Próg detekcji obecności baterii. Poniżej 0,50 V firmware przyjmuje zasilanie z USB bez ogniwa i nie aktywuje blokady. |

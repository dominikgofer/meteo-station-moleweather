# MoleWeather — Przenośna stacja meteorologiczna i jakości powietrza

[![Dokumentacja projektu](https://img.shields.io/badge/docs-GitHub%20Pages-blue.svg)](https://dominikgofer.github.io/meteo-station-moleweather/)
[![Platforma](https://img.shields.io/badge/platform-ESP32--C6%20RISC--V-green.svg)](https://www.espressif.com/en/products/socs/esp32-c6)
[![Framework](https://img.shields.io/badge/framework-Arduino-teal.svg)](https://www.arduino.cc/)

**MoleWeather** to autonomiczna, przenośna stacja meteorologiczna oraz monitorująca jakość powietrza, oparta na mikrokontrolerze **DFRobot FireBeetle 2 ESP32-C6** (architektura RISC-V).

Urządzenie wykonuje cykliczne pomiary środowiskowe w energooszczędnym trybie głębokiego uśpienia (*deep sleep*), zapisuje dane w formacie CSV na karcie microSD, a wciśnięcie fizycznego przycisku wandaloodpornego uruchamia lokalny punkt dostępowy Wi-Fi z responsywnym panelem WWW.

---

## 🌤️ Mierzone wielkości

* **Meteorologia:** Temperatura powietrza (°C), wilgotność względna (%), ciśnienie atmosferyczne (hPa), wysokość barometryczna (m n.p.m.) — czujnik **Bosch BME280**.
* **Pyły zawieszone:** PM1.0, PM2.5, PM10 (µg/m³) — laserowy miernik **Plantower PMS7003**.
* **Zanieczyszczenia gazowe:**
  * Ozon (O₃, ppm) — półprzewodnikowy sensor **Winsen MQ131-H** (High Concentration).
  * Dwutlenek azotu (NO₂, ppm) — czujnik **DFRobot SEN0574** (MEMS GM-102B).
* **Pozycjonowanie i czas:** Współrzędne geograficzne i wysokość GPS (**Digilent Pmod GPS**) oraz precyzyjny czas rzeczywisty z podtrzymaniem bateryjnym (**Maxim DS3231 RTC**).
* **Diagnostyka zasilania:** Napięcie i procent naładowania pakietu akumulatorów Li-ion.

---

## ⚡ Architektura sprzętowa i zasilanie

* **Zasilanie:** Pakiet 1S2P $2\times \text{Li-ion 18650 Samsung INR18650-35E}$ (łączna pojemność ~6800 mAh, napięcie 3,25–4,20 V) z wbudowaną ładowarką USB-C.
* **Przełączane szyny zasilania:**
  * **Szyna 3.3 V (P-MOSFET, GPIO 7):** BME280, RTC DS3231, czytnik microSD, Pmod GPS, SEN0574.
  * **Szyna 5.0 V (N-P MOSFET, GPIO 6):** Przetwornica step-up Pololu U3V40F5 $\rightarrow$ PMS7003, MQ131-H. Klucz odcina prąd *przed* przetwornicą, redukując prąd jałowy w deep sleep do $\le 25\text{ µA}$.
* **Czas pracy:** Szacowany czas autonomicznej pracy przy pomiarach co 15 minut wynosi ponad **34 dni**.

---

## 🚀 Szybki start i kompilacja firmware

Kod źródłowy znajduje się w katalogu [`code/main/`](code/main/).

### Wymagania:
* **Arduino IDE 2.3+** lub **Arduino CLI**
* Pakiet płytki **esp32 by Espressif Systems** (wersja **3.0.7**)
* Biblioteki: `Adafruit BME280 Library`, `Adafruit Unified Sensor`, `Adafruit BusIO`, `RTClib`, `PMS Library` (fu-hsi), `TinyGPSPlus`.

### Kompilacja przez Arduino CLI:
```bash
# Kompilacja z wykorzystaniem dołączonego profilu sketch.yaml
arduino-cli compile --profile esp32c6 code/main

# Wgranie programu do płytki
arduino-cli upload -p /dev/ttyACM0 --profile esp32c6 code/main
```

---

## 📚 Pełna dokumentacja projektu

Kompletna dokumentacja techniczna dostępna jest na stronie [GitHub Pages](https://dominikgofer.github.io/meteo-station-moleweather/) oraz bezpośrednio w repozytorium:

| Dokument | Tematyka |
|---|---|
| [`docs/index.md`](docs/index.md) | Strona główna dokumentacji i przegląd funkcji stacji |
| [`docs/hardware.md`](docs/hardware.md) | Szczegółowy opis modułów, pinoutu fizycznego i architektury zasilania |
| [`docs/wiring.md`](docs/wiring.md) | Schemat połączeń elektrycznych, kluczy MOSFET i magistral I²C/SPI/UART |
| [`docs/firmware.md`](docs/firmware.md) | Opis kodu, procedury pierwszego uruchomienia, profilu CLI i kalibracji |
| [`docs/web-interface.md`](docs/web-interface.md) | Instrukcja panelu WWW, endpointy REST API i specyfikacja formatu CSV |
| [`docs/shopping_list.md`](docs/shopping_list.md) | Zestawienie materiałowe (BOM), wykaz części uczelnianych i prywatnych |
| [`docs/enclosure_and_materials_analysis.md`](docs/enclosure_and_materials_analysis.md) | Analiza obudowy IP65, klatki Stevensona z ASA i parametrów druku 3D |
| [`docs/problems.md`](docs/problems.md) | Zestawienie napotkanych problemów inżynierskich i ich rozwiązań |
| [`docs/acceptance-protocol.md`](docs/acceptance-protocol.md) | Protokół odbioru stacji, pomiary prądów, bilans energetyczny i testy |

---

## 👥 Autorzy i licencja

Projekt zrealizowany w ramach przedmiotu laboratoryjnego Systemy Wbudowane.
Dostępny na licencji open source.

---
layout: page
title: Sprzęt
permalink: /hardware/
---

Dokumentacja techniczna wykonanego prototypu stacji MoleWeather. Schemat w katalogu `schematics/` odnosi się do wczesnej fazy koncepcyjnej (ESP32-C6-DevKitC, PMS5003, BH1750, DS18B20) i **nie odpowiada** zrealizowanemu urządzeniu. Poniższy opis oraz strona [Schemat połączeń]({{ '/wiring/' | relative_url }}) przedstawiają fizycznie zbudowany i przetestowany układ.

## Moduły prototypu

| Moduł | Rola | Zasilanie | Interfejs / Pin ESP32-C6 | Uwagi |
|---|---|---|---|---|
| **DFRobot FireBeetle 2 ESP32-C6** | Główny mikrokontroler (RISC-V 160 MHz), zintegrowana ładowarka Li-ion, przetwornik ADC | Złącze BAT (3,25–4,20 V) / USB-C | – | Dzielnik napięcia baterii 1:1 na GPIO 0 |
| **Bosch BME280** | Temperatura, wilgotność względna, ciśnienie atmosferyczne | Szyna 3.3 V | I²C (SDA: GPIO 19, SCL: GPIO 20), adres `0x76` | Odczytywany natychmiast po włączeniu szyny 3.3 V |
| **Maxim DS3231** | Precyzyjny zegar czasu rzeczywistego (RTC) z baterią podtrzymującą | Szyna 3.3 V | I²C (SDA: GPIO 19, SCL: GPIO 20), adres `0x68` | Bateria pastylkowa CR2032/ML1220 podtrzymuje czas |
| **Czytnik kart microSD** | Rejestracja pomiarów do pliku `/dane.csv` | Szyna 3.3 V | SPI (CS: 18, MOSI: 22, MISO: 23, SCK: 21) | Zasilany bezpośrednio z przełączanej szyny 3.3 V |
| **Digilent Pmod GPS** | Odbiornik GPS (MediaTek MT3329 / MTK3339, 9600 bps) | Szyna 3.3 V | UART (`Serial0`, RX: GPIO 17, TX: GPIO 16) | Antena ceramiczna skierowana ku górze |
| **DFRobot SEN0574** | Czujnik dwutlenku azotu (NO₂, MEMS GM-102B) | Szyna 3.3 V | Wyjście analogowe (GPIO 2, ADC1 CH2) | Zasilanie 3.3 V bez dodatkowego dzielnika |
| **Plantower PMS7003** | Laserowy miernik cząstek stałych PM1.0, PM2.5, PM10 | Szyna 5 V | UART (`Serial1`, RX: GPIO 5, TX: GPIO 4) | Adapter 8-pin 1.25 mm na goldpiny 2.54 mm; linie SET/RESET podciągnięte wewnętrznie |
| **Winsen MQ131-H** | Półprzewodnikowy czujnik ozonu (O₃, wersja High Concentration) | Szyna 5 V | Wyjście analogowe przez dzielnik 1:1 (GPIO 1, ADC1 CH1) | Grzałka i sensor zasilane z 5 V; dzielnik 47 kΩ + 47 kΩ |
| **Pololu U3V40F5** | Przetwornica step-up 5 V (do 4 A) | Z ogniwa przez klucz N-P | – | Załączana kluczem MOSFET na wejściu (GPIO 6) |
| **Przycisk wandaloodporny** | Wybudzanie stacji i załączanie punktu dostępowego Wi-Fi | Szyna 3.3 V (podświetlenie) | GPIO 3 (`INPUT_PULLUP`), GPIO 8 (LED, `LOW` = świeci) | Metalowy przycisk monostabilny 16 mm z pierścieniem LED |

---

## Tabela przypisania pinów i fizycznych złączy

Poniższa tabela stanowi jednoznaczne przełożenie fizycznych wyprowadzeń modułów na oznaczenia nadrukowane na płytce FireBeetle 2 ESP32-C6 oraz odpowiadające im numery GPIO mikrokontrolera.

> **Ważna uwaga dotycząca oznaczeń magistrali SPI na płytce FireBeetle 2 ESP32-C6:**  
> W fabrycznym pinoucie płytki DFRobot opisy jedwabnodruku (silkscreen) różnią się od standardowych przypisań sprzętowych ESP32-C6. Aby czytnik SD działał poprawnie z biblioteką `SD.h` i zdefiniowanymi w firmware pinami:
> - Pin **SCK czytnika SD** łączy się z pinem oznaczonym na płytce jako **MISO (GPIO 21)**.
> - Pin **MISO czytnika SD** łączy się z pinem oznaczonym na płytce jako **SCK (GPIO 23)**.
> - Pin **MOSI czytnika SD** łączy się z pinem oznaczonym na płytce jako **MOSI (GPIO 22)**.
> - Pin **CS czytnika SD** łączy się z pinem oznaczonym na płytce jako **D18 (GPIO 18)**.

| Moduł i pin modułu | Oznaczenie na FireBeetle 2 | Numer GPIO ESP32-C6 | Kierunek / Interfejs | Szyna zasilania | Uwagi elektryczne |
|---|---|---|---|---|---|
| **Bateria (fabryczny dzielnik)** | `VBAT_DIV` (wewn.) | **GPIO 0** | Wejście analogowe (ADC1_CH0) | – | Sprzętowy dzielnik 1:1 na płytce (napięcie pinu × 2) |
| **MQ131-H (O₃) AOUT** | `A1 / D1` | **GPIO 1** | Wejście analogowe (ADC1_CH1) | Szyna 5 V | Przez dzielnik 47 kΩ + 47 kΩ (napięcie pinu × 2) |
| **SEN0574 (NO₂) AOUT** | `A2 / D2` | **GPIO 2** | Wejście analogowe (ADC1_CH2) | Szyna 3.3 V | Bezpośrednie wejście 0–3,3 V |
| **Przycisk Wi-Fi (styk NO)** | `D3` | **GPIO 3** | Wejście cyfrowe (`INPUT_PULLUP`) | – | Druga nóżka przycisku podłączona do wspólnej masy GND |
| **PMS7003 TXD** | `D5` | **GPIO 5** | Wejście UART (`Serial1` RX) | Szyna 5 V | Logika 3,3 V czujnika PMS7003 bezpieczna dla ESP32 |
| **PMS7003 RXD** | `D4` | **GPIO 4** | Wyjście UART (`Serial1` TX) | Szyna 5 V | Do pinu RXD adaptera PMS7003 |
| **Klucz 5 V (bramka N-MOSFET)** | `D6` | **GPIO 6** | Wyjście cyfrowe (`OUTPUT`) | – | Rezystor pull-down 100 kΩ do GND; `HIGH` = zasilanie 5 V ON |
| **Klucz 3.3 V (bramka P-MOSFET)** | `D7` | **GPIO 7** | Wyjście cyfrowe (`OUTPUT`) | – | Rezystor pull-up 100 kΩ do 3.3 V; `LOW` = zasilanie 3.3 V ON |
| **Podświetlenie LED przycisku** | `D8` | **GPIO 8** | Wyjście cyfrowe (`OUTPUT`) | Szyna 3.3 V | Katoda LED przez rezystor 220 Ω do pinu; `LOW` = LED świeci |
| **Pmod GPS TXD** | `D17` | **GPIO 17** | Wejście UART (`Serial0` RX) | Szyna 3.3 V | Odbiór ramek NMEA (9600 bps) |
| **Pmod GPS RXD** | `D16` | **GPIO 16** | Wyjście UART (`Serial0` TX) | Szyna 3.3 V | Konfiguracja odbiornika GPS |
| **microSD CS** | `D18` | **GPIO 18** | Wyjście SPI (Chip Select) | Szyna 3.3 V | Domyślnie `HIGH`, aktywny `LOW` |
| **I²C SDA (BME280, DS3231)** | `SDA / D19` | **GPIO 19** | Dwukierunkowy I²C | Szyna 3.3 V | Podciąganie na płytkach czujników (4,7 kΩ) |
| **I²C SCL (BME280, DS3231)** | `SCL / D20` | **GPIO 20** | Wyjście zegara I²C | Szyna 3.3 V | Podciąganie na płytkach czujników (4,7 kΩ) |
| **microSD SCK** | `MISO` (opis DFRobot!) | **GPIO 21** | Wyjście zegara SPI | Szyna 3.3 V | Zegar magistrali SPI |
| **microSD MOSI** | `MOSI` | **GPIO 22** | Wyjście SPI (Master Out) | Szyna 3.3 V | Linia danych do karty SD |
| **microSD MISO** | `SCK` (opis DFRobot!) | **GPIO 23** | Wejście SPI (Master In) | Szyna 3.3 V | Linia danych z karty SD |

---

## Architektura zasilania i klucze MOSFET

Stacja została zaprojektowana z myślą o minimalizacji prądu spoczynkowego w trybie głębokiego uśpienia (*deep sleep*). Zastosowano dwie niezależnie przełączane szyny zasilania:

```
                                  +-----------------------+
                                  | Pakiet 1S2P Li-Ion    |
                                  | 2x 18650 (6800 mAh)   |
                                  | 3,25 V - 4,20 V       |
                                  +-----------+-----------+
                                              |
                     +------------------------+------------------------+
                     |                                                 |
                     v (złącze JST-PH 2.0)                             v
       +----------------------------+                     +---------------------------+
       | FireBeetle 2 ESP32-C6      |                     | Klucz N->P MOSFET         |
       | - Ładowarka TP4056 (USB-C) |                     | (GPIO 6: HIGH = ON)       |
       | - LDO 3.3 V mikrokontrolera|                     +-------------+-------------+
       +--------------+-------------+                                   |
                      | 3.3V                                            v
                      v                                   +---------------------------+
       +----------------------------+                     | Przetwornica step-up      |
       | Klucz P-MOSFET             |                     | Pololu U3V40F5 (5 V)      |
       | (GPIO 7: LOW = ON)         |                     +-------------+-------------+
       +--------------+-------------+                                   |
                      |                                                 |
                      v                                                 v
         [Szyna przełączana 3.3 V]                          [Szyna przełączana 5 V]
          - BME280                                           - Plantower PMS7003
          - DS3231 RTC                                       - Winsen MQ131-H (O₃)
          - Czytnik microSD
          - Digilent Pmod GPS
          - DFRobot SEN0574 (NO₂)
```

### Klucz szyny 3.3 V (GPIO 7)
- **Element wykonawczy:** Tranzystor P-MOSFET (SOT-23 na adapterze DIP, np. SI2301 / IRLML6402 o niskim $R_{DS(on)}$ i napięciu załączania $V_{GS(th)} \approx -0.9\text{ V}$).
- **Sterowanie:** Źródło (Source) podłączone do wyjścia 3.3 V płytki FireBeetle, Dren (Drain) zasila szynę 3.3 V czujników. Bramka (Gate) podciągnięta rezystorem 100 kΩ do 3.3 V (aby szyna pozostała wyłączona w trakcie resetu i stanu Hi-Z pinu) oraz połączona z GPIO 7.
- **Logika:** `LOW` = szyna włączona, `HIGH` = szyna wyłączona.

### Klucz szyny 5 V (GPIO 6) — odcięcie przed przetwornicą Pololu
- **Elementy wykonawcze:** Układ kaskadowy N-MOSFET (np. 2N7002 / BSS138) sterujący bramką P-MOSFET-a mocy.
- **Lokalizacja klucza:** Klucz znajduje się **pomiędzy dodatnim biegunem ogniwa Li-ion a wejściem VIN przetwornicy Pololu U3V40F5**.
- **Uzasadnienie konstrukcyjne:** Przetwornice podwyższające step-up pobierają prąd jałowy rzędu kilkuset mikroamperów do kilku miliamperów nawet bez obciążenia na wyjściu. Odcięcie dopływu prądu bezpośrednio z baterii do przetwornicy redukuje prąd jałowy całego toru 5 V w trybie deep sleep do zera.
- **Sterowanie:** Bramka N-MOSFET-a podłączona do GPIO 6 z rezystorem pull-down 100 kΩ do masy. Załączenie stanu `HIGH` na GPIO 6 otwiera N-MOSFET, który ściąga bramkę P-MOSFET-a do masy, podając pełne napięcie baterii na wejście Pololu. Wyjście przetwornicy (5.0 V) zasila czujniki PMS7003 i MQ131-H.
- **Logika:** `HIGH` = szyna włączona, `LOW` = szyna wyłączona.

### Sekwencja zasilania i zabezpieczenie przed prądem pasożytniczym
1. **Włączenie 3.3 V:** GPIO 7 ustawione na `LOW` $\rightarrow$ odczekanie 250 ms na ustabilizowanie napięcia i pojemności odsprzęgających $\rightarrow$ inicjalizacja magistrali I²C, BME280, RTC DS3231, GPS i karty microSD.
2. **Włączenie 5 V:** GPIO 6 ustawione na `HIGH` $\rightarrow$ odczekanie 150 ms na start przetwornicy Pololu $\rightarrow$ inicjalizacja portu `Serial1` dla PMS7003.
3. **Wyłączenie szyn:** Przed zdjęciem zasilania firmware najpierw zamyka interfejsy programowe (`endSD()`, `endSensors3V3()`, `endSensors5V()`) i konfiguruje piny GPIO w tryb wysokiej impedancji (`INPUT` bez rezystorów podciągających). Zapobiega to zjawisku zasilania pasożytniczego wyłączonych układów scalonych przez diody zabezpieczające pinów wejściowych (ESD protection diodes).
4. **Przejście w Deep Sleep:** Stany pinów sterujących (GPIO 6 = `LOW`, GPIO 7 = `HIGH`, GPIO 8 = `HIGH`) są zamrażane za pomocą `gpio_hold_en()`. Dzięki temu szyny pozostają pewnie odcięte przez cały okres uśpienia.

---

## Pakiet akumulatorów i zasilanie

- **Ogniwa:** 2× Li-ion 18650 Samsung INR18650-35E (pojemność znamionowa 3400–3500 mAh na ogniwo).
- **Konfiguracja:** Połączenie równoległe (1S2P), łączna pojemność znamionowa **6800–7000 mAh**, napięcie nominalne 3,7 V, zakres napięć roboczych **3,25 V – 4,20 V**.
- **Koszyk:** Koszyk na 2 ogniwa 18650 z przewodami dolutowanymi równolegle, zakończony wtykiem **JST-PH 2.0 mm (2-pin)**.
- **Polaryzacja wtyku JST:** Przewód czerwony = dodatni biegun pakietu (`BAT +`), przewód czarny = masa (`GND`).
- **Ładowanie:** Odbywa się przez wbudowany kontroler ładowania na płytce FireBeetle 2 ESP32-C6 po podłączeniu kabla USB-C (prąd ładowania ~500–1000 mA). Dioda na płytce sygnalizuje stan ładowania.
- **Monitorowanie napięcia:**
  - Napięcie baterii jest mierzone przez sprzętowy dzielnik napięcia 1:1 na wejściu GPIO 0 (średnia z 16 próbek `analogReadMilliVolts` pomnożona przez 2).
  - Poziom procentowy wyliczany jest liniowo w zakresie od 3,25 V (0%) do 4,20 V (100%).
  - Przy zasilaniu wyłącznie z portu USB bez podłączonego akumulatora napięcie na GPIO 0 spada poniżej 0,50 V. Firmware interpretuje to jako tryb serwisowy USB i nie aktywuje blokady rozładowania.

---

## Obudowa i konstrukcja mechaniczna

Stacja posiada dwukomorową konstrukcję chroniącą wrażliwe moduły przed wilgocią i zapewniającą optymalne warunki pomiarowe:

1. **Szczelna komora elektroniki:** Zewnętrzna hermetyczna puszka instalacyjna z tworzywa sztucznego o stopniu ochrony IP65/IP67, zamykana na 4 śruby ze zintegrowaną uszczelką gumową. Mieści płytkę FireBeetle 2, pakiet akumulatorów 18650, przetwornicę Pololu, płytkę montażową z kluczami MOSFET, czytnik kart microSD, moduł RTC DS3231 oraz odbiornik GPS z anteną ceramiczną skierowaną ku górnej ściance.
2. **Wentylowana klatka Stevensona:** Drukowana w 3D z białego tworzywa **ASA (Acrylonitrile Styrene Acrylate)** odpornego na promieniowanie UV i wysokie temperatury. Zawiera komorę czujników środowiskowych: BME280, PMS7003, MQ131-H oraz SEN0574.
3. **Wiązka łącząca:** Wielożyłowy kabel sterowniczy wyprowadzony z komory elektroniki przez skręcaną dławnicę kablową PG7/PG9 z uszczelką dławiącą.
4. **Rozmieszczenie termiczne:** Czujnik temperatury i wilgotności BME280 jest umieszczony w dolnej strefie klatki, z dala od grzałek czujników MQ131-H i SEN0574, co zapobiega zafałszowaniu odczytów temperatury powietrza.

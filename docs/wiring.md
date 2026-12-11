---
layout: page
title: Schemat połączeń
permalink: /wiring/
---

Dokumentacja połączeń elektrycznych, szyn zasilania oraz przypisania sygnałów w zbudowanym egzemplarzu stacji MoleWeather. Starszy schemat z katalogu `schematics/` (ESP32-C6-DevKitC, PMS5003, BH1750, DS18B20) odnosi się do wczesnej koncepcji i **nie odpowiada** obecnemu układowi.

## Sygnały i magistrale komunikacyjne

Niebieskie moduły są zasilane z przełączanej szyny 3.3 V, pomarańczowe z przełączanej szyny 5 V, a szare to elementy sterujące i zasilające.

<img src="{{ '/assets/wiring.svg' | relative_url }}" alt="Schemat połączeń sygnałowych: FireBeetle 2 ESP32-C6 z modułami na szynie 3.3 V i 5 V" style="width:100%">

### Tabela fizycznych połączeń

| Magistrala / Funkcja | Wyprowadzenie modułu | Oznaczenie FireBeetle 2 | GPIO ESP32-C6 | Logika / Uwagi |
|---|---|---|---|---|
| **I²C** | BME280 SDA, DS3231 SDA | `SDA / D19` | **GPIO 19** | 3.3 V, adresy BME280: `0x76`, DS3231: `0x68` |
| **I²C** | BME280 SCL, DS3231 SCL | `SCL / D20` | **GPIO 20** | Zegar I²C, podciąganie 4,7 kΩ do szyny 3.3 V |
| **SPI (microSD)** | microSD CS | `D18` | **GPIO 18** | Chip Select, aktywny stan niski |
| **SPI (microSD)** | microSD MOSI | `MOSI` | **GPIO 22** | Dane z ESP32 do karty SD |
| **SPI (microSD)** | microSD MISO | `SCK` *(opis płytki!)* | **GPIO 23** | Dane z karty SD do ESP32 |
| **SPI (microSD)** | microSD SCK | `MISO` *(opis płytki!)* | **GPIO 21** | Zegar SPI |
| **UART PMS7003** | PMS7003 TXD | `D5` | **GPIO 5** | RX mikrokontrolera (`Serial1`), 9600 bps |
| **UART PMS7003** | PMS7003 RXD | `D4` | **GPIO 4** | TX mikrokontrolera (`Serial1`), 9600 bps |
| **UART GPS** | Pmod GPS TXD | `D17` | **GPIO 17** | RX mikrokontrolera (`Serial0`), 9600 bps NMEA |
| **UART GPS** | Pmod GPS RXD | `D16` | **GPIO 16** | TX mikrokontrolera (`Serial0`), 9600 bps |
| **ADC Bateria** | Dzielnik wewnętrzny | `VBAT_DIV` | **GPIO 0** | Sprzętowy dzielnik 1:1 na płytce FireBeetle (odczyt × 2) |
| **ADC O₃ (MQ131-H)** | Wyjście analogowe AOUT | `A1 / D1` | **GPIO 1** | Dzielnik rezystancyjny 47 kΩ + 47 kΩ (odczyt × 2) |
| **ADC NO₂ (SEN0574)** | Wyjście analogowe AOUT | `A2 / D2` | **GPIO 2** | Bezpośredni odczyt 0–3,3 V |
| **Przycisk Wi-Fi** | Styk zwierny (NO) | `D3` | **GPIO 3** | Druga nóżka do GND; programowy pull-up |
| **Klucz szyny 5 V** | Bramka N-MOSFET | `D6` | **GPIO 6** | `HIGH` = zasilanie 5 V ON; pull-down 100 kΩ do GND |
| **Klucz szyny 3.3 V** | Bramka P-MOSFET | `D7` | **GPIO 7** | `LOW` = zasilanie 3.3 V ON; pull-up 100 kΩ do 3.3 V |
| **Podświetlenie LED** | Katoda LED przycisku | `D8` | **GPIO 8** | Rezystor 220 Ω; `LOW` = LED świeci |

---

## Architektura zasilania

W trybie głębokiego uśpienia (*deep sleep*) obie szyny zasilania czujników są całkowicie odłączone, co zapobiega rozładowywaniu akumulatora przez prądy jałowe czujników i przetwornicy.

<img src="{{ '/assets/power.svg' | relative_url }}" alt="Schemat zasilania: ogniwo, regulator 3.3 V płytki, przetwornica Pololu step-up, dwa przełączniki MOSFET i szyny" style="width:100%">

### Szczegóły obwodów kluczy zasilania

1. **Szyna przełączana 3.3 V:**
   - **Element:** Tranzystor P-MOSFET (SOT-23 na adapterze goldpin, np. SI2301 / IRLML6402).
   - **Źródło (S):** Wyjście stabilizatora 3.3 V na płytce FireBeetle 2.
   - **Dren (D):** Zasilanie czujników BME280, DS3231, czytnika microSD, Pmod GPS i DFRobot SEN0574.
   - **Bramka (G):** Podłączona do GPIO 7 oraz przez rezystor podciągający 100 kΩ do szyny 3.3 V.
   - **Sterowanie:** Stan `LOW` załącza szynę, `HIGH` odcina zasilanie.

2. **Szyna przełączana 5.0 V:**
   - **Elementy:** Kaskada N-MOSFET (2N7002 / BSS138) sterujący tranzystorem P-MOSFET mocy.
   - **Lokalizacja klucza:** Pomiędzy biegunem dodatnim pakietu 1S2P Li-ion (3,25–4,20 V) a wejściem VIN przetwornicy Pololu U3V40F5.
   - **Uzasadnienie:** Odcięcie prądu przed przetwornicą eliminuje jej prąd spoczynkowy (*quiescent current*) podczas deep sleep.
   - **Sterowanie:** Bramka N-MOSFET-a połączona z GPIO 6 i rezystorem pull-down 100 kΩ do masy. Stan `HIGH` na GPIO 6 otwiera N-MOSFET, który ściąga bramkę P-MOSFET-a do masy i podaje zasilanie na przetwornicę Pololu.
   - **Wyjście Pololu:** Stabilizowane napięcie 5.0 V zasila czujnik pyłu Plantower PMS7003 oraz grzałkę i układ pomiarowy Winsen MQ131-H.

3. **Dzielnik pomiarowy czujnika ozonu MQ131-H:**
   - Czujnik MQ131-H zasilany jest napięciem 5 V, przez co jego wyjście analogowe generuje sygnał w przedziale 0–5 V.
   - Pomiędzy pin AOUT czujnika a masę włączono dzielnik napięcia złożony z dwóch rezystorów **47 kΩ + 47 kΩ** (stosunek 1:1).
   - Punkt środkowy dzielnika podłączono do wejścia przetwornika analogowo-cyfrowego **GPIO 1 (ADC1_CH1)**. Napięcie na pinie wynosi połowę napięcia sensora ($0\text{--}2,5\text{ V}$), co jest w pełni bezpieczne dla wejścia ESP32-C6. Firmware automatycznie mnoży odczyt z pinu przez 2 (`O3_DIVIDER_RATIO = 2.0f`).

4. **Wspólna masa (GND):**
   - Wszystkie moduły, płytka mikrokontrolera, przetwornica Pololu, pakiet ogniw oraz obwody MOSFET dzielą wspólną, jednolitą masę odniesienia.

Opis modułów i zachowanie stacji w poszczególnych fazach cyklu: [Sprzęt]({{ '/hardware/' | relative_url }}) oraz [Firmware]({{ '/firmware/' | relative_url }}).

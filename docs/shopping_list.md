# Zestawienie materiałowe (BOM) i lista zakupów

Niniejszy dokument przedstawia pełne zestawienie komponentów (BOM) faktycznie zamontowanych w wykonanym prototypie stacji MoleWeather, wraz z podziałem na elementy sfinansowane w ramach budżetu zajęć laboratoryjnych oraz elementy dokupione prywatnie przez zespół w trakcie integracji.

---

## 1. Wykaz komponentów zamontowanych w prototypie (Final BOM)

| Lp. | Komponent / Oznaczenie | Model / Specyfikacja | Ilość | Szyna / Interfejs | Źródło zakupu |
|:---:|---|---|:---:|---|---|
| **1** | Mikrokontroler IoT | **DFRobot FireBeetle 2 ESP32-C6** (DFR1075, RISC-V 160 MHz, ładowarka Li-ion) | 1 szt. | Złącze BAT (3.7 V) / USB-C | Zamówienie uczelniane |
| **2** | Czujnik T / RH / P | **Bosch BME280** (moduł z regulatorem i pull-up I²C) | 1 szt. | Szyna 3.3 V / I²C (`0x76`) | Zamówienie uczelniane |
| **3** | Zegar czasu rzeczywistego | **Maxim DS3231** (moduł RTC I²C z baterią podtrzymującą) | 1 szt. | Szyna 3.3 V / I²C (`0x68`) | Zamówienie uczelniane |
| **4** | Laserowy czujnik pyłu zawieszonego | **Plantower PMS7003** (PM1.0, PM2.5, PM10) + adapter 8-pin na goldpin 2.54 mm | 1 szt. | Szyna 5.0 V / UART (`Serial1`, 9600 bps) | Zamówienie uczelniane |
| **5** | Półprzewodnikowy czujnik ozonu | **Winsen MQ131-H** (wersja High Concentration: 10–1000 ppm O₃) | 1 szt. | Szyna 5.0 V / ADC (GPIO 1, dzielnik 1:1) | Zakup prywatny |
| **6** | Czujnik dwutlenku azotu | **DFRobot SEN0574** (czujnik MEMS GM-102B: 0.1–10 ppm NO₂) | 1 szt. | Szyna 3.3 V / ADC (GPIO 2) | Zamówienie uczelniane |
| **7** | Moduł odbiornika GPS | **Digilent Pmod GPS** (odbiornik MediaTek MT3329 / MTK3339) | 1 szt. | Szyna 3.3 V / UART (`Serial0`, 9600 bps) | Zasoby pracowni (dr Moroń) |
| **8** | Czytnik kart microSD | **Moduł SPI microSD** (przetestowany i zasilany stabilnym 3.3 V) | 1 szt. | Szyna 3.3 V / SPI | Zamówienie uczelniane |
| **9** | Karta pamięci microSD | **GoodRAM All-in-One 16 GB Class 10** (format FAT32) | 1 szt. | Złącze czytnika microSD | Zamówienie uczelniane |
| **10** | Przetwornica step-up 5 V | **Pololu U3V40F5** (step-up 5 V, wydajność do 4 A) | 1 szt. | Zasilana z ogniwa przez klucz N-P | Zamówienie uczelniane |
| **11** | Ogniwa akumulatorowe | **Samsung INR18650-35E** (Li-ion 3.7 V, 3400–3500 mAh) | 2 szt. | Pakiet równoległy 1S2P (~6800 mAh) | Zamówienie uczelniane |
| **12** | Koszyk bateryjny | Koszyk na 2 akumulatory 18650 z dolutowanymi przewodami równoległymi | 1 szt. | Wyprowadzenie do złącza JST i klucza 5 V | Zamówienie uczelniane |
| **13** | Złącze zasilania baterii | Wtyk **JST-PH 2.0 mm 2-pin** z przewodami (czerwony +, czarny -) | 1 szt. | Złącze BAT płytki FireBeetle | Zakup prywatny |
| **14** | Tranzystory P-MOSFET | **SI2301 / IRLML6402** (obudowa SOT-23, logic-level P-channel) | 2 szt. | Klucz 3.3 V (GPIO 7) i klucz 5 V (Pololu) | Zamówienie uczelniane + prywatne |
| **15** | Tranzystor N-MOSFET | **2N7002 / BSS138** (logic-level N-channel) | 1 szt. | Sterowanie bramką klucza 5 V (GPIO 6) | Zakup prywatny |
| **16** | Płytki adaptera SOT-23 | Adaptery SMD SOT-23 na raster 2.54 mm (DIP) | 2 szt. | Montaż tranzystorów MOSFET na płytce stykowej | Zakup prywatny |
| **17** | Rezystory bierne | Zestaw rezystorów węglowych 1/4 W: 100 kΩ (pull-up/down), 47 kΩ (dzielnik O₃), 220 Ω (LED) | 6 szt. | Obwody sterowania, pomiaru i LED | Zamówienie uczelniane + prywatne |
| **18** | Przycisk wybudzania / Wi-Fi | Przycisk wandaloodporny monostabilny metalowy 16 mm z podświetleniem LED | 1 szt. | GPIO 3 (styk NO), GPIO 8 (katoda LED) | Zakup prywatny |
| **19** | Płytka prototypowa | Płytka stykowa 830 pól (duża) / płytka uniwersalna do montażu kluczy | 1 szt. | Montaż magistrali zasilania i kluczy | Zakup prywatny |
| **20** | Przewody połączeniowe | Zestaw przewodów połączeniowych M-M oraz F-M (10–20 cm) | 1 kpl. | Połączenia wewnętrzne modułów | Zamówienie uczelniane |
| **21** | Obudowa elektroniki | Hermetyczna puszka instalacyjna IP65 z 4 śrubami i uszczelką gumową | 1 szt. | Komora elektroniki i zasilania | Zakup prywatny |
| **22** | Dławnica kablowa | Skręcana dławnica kablowa PG7/PG9 z uszczelką | 1 szt. | Szczelny przepust kabla między komorami | Zakup prywatny |
| **23** | Klatka na czujniki | Druk 3D z tworzywa **ASA** (Acrylonitrile Styrene Acrylate, kolor biały) | 1 kpl. | Zewnętrzna wentylowana klatka Stevensona | Druk we własnym zakresie |
| **24** | Wkładki gwintowane i śruby | Mosiężne wkładki gwintowane M3 wprasowywane na gorąco + śruby M3 | 1 kpl. | Mocowanie paneli klatki czujników | Zakup prywatny |

---

## 2. Rozliczenie zmian względem pierwotnej listy zakupowej

W trakcie realizacji projektu pierwotna lista zamówień została zrewidowana ze względów technicznych, rynkowych oraz konstrukcyjnych:

1. **Czujnik ozonu:**
   - *Pierwotnie planowano:* Elektrochemiczny czujnik DFRobot SEN0321 (I²C, Gravity).
   - *Wdrożono:* Półprzewodnikowy czujnik Winsen MQ131-H (High Concentration) zasilany z szyny 5 V, odczytywany przez przetwornik ADC z symetrycznym dzielnikiem 47 kΩ + 47 kΩ. Zmiana podyktowana była dostępnością oraz wymogami budżetowymi.
2. **Sonda temperatury DS18B20:**
   - *Pierwotnie planowano:* Wodoodporna sonda przewodowa DS18B20 na magistralę 1-Wire.
   - *Decyzja:* Zrezygnowano z montażu zewnętrznej sondy, ponieważ czujnik BME280 zapewnia precyzyjny pomiar temperatury powietrza w klatce Stevensona przy niższym skomplikowaniu okablowania i kodu.
3. **Brakujące elementy mechaniczne i montażowe dokupione prywatnie:**
   - Szczelna puszka instalacyjna IP65 na elektronikę oraz dławnica kablowa PG7/PG9.
   - Wandaloodporny przycisk metalowy z pierścieniem LED (16 mm, IP67).
   - N-MOSFET (2N7002/BSS138) oraz adaptery SMD SOT-23 do DIP (niezbędne do zrealizowania klucza kaskadowego szyny 5 V).
   - Właściwy wtyk JST-PH 2.0 mm (pierwotny koszyk z linku Botland posiadał wtyk o innym rastrze, który nie pasował do gniazda na płytce FireBeetle 2).
   - Większa płytka prototypowa umożliwiająca czytelne rozmieszczenie połączeń mas, szyn zasilania i kluczy tranzystorowych.

---

## 3. Zasilanie czytnika microSD

W specyfikacji handlowej modułu czytnika kart microSD często pojawia się zakres zasilania 4,5–5,5 V (z uwagi na wbudowany stabilizator LDO 3.3 V obniżający napięcie 5 V do poziomu natywnego karty SD). W zbudowanym prototypie czytnik microSD podłączony jest bezpośrednio do **przełączanej szyny 3.3 V**. Moduł z kartą GoodRAM 16 GB Class 10 FAT32 działa w pełni stabilnie przy zasilaniu 3.3 V, a poziomy logiczne magistrali SPI odpowiadają bezpośrednio poziomom logicznym ESP32-C6 (3.3 V), co eliminuje konieczność stosowania translatorów poziomów napięć.

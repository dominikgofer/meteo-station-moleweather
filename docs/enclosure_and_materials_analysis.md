# Analiza obudowy meteorologicznej, materiałów oraz konstrukcji prototypu

## 1. Architektura dwukomorowa

Do budowy stacji MoleWeather zastosowano koncepcję **dwukomorowej obudowy rozdzielonej**, łączącej hermetyczną komorę elektroniki z wentylowaną **klatką Stevensona** (Stevenson screen) dla czujników środowiskowych:

```
+------------------------------------------+
|       SZCZELNA KOMORA ELEKTRONIKI        |
|  - Puszka instalacyjna IP65 (4 śruby)    |
|  - FireBeetle 2 ESP32-C6                 |
|  - Pakiet 1S2P 2x 18650 Li-ion           |
|  - Przetwornica Pololu U3V40F5           |
|  - Płytka kluczy MOSFET (3.3 V i 5 V)    |
|  - Czytnik microSD + Karta 16 GB         |
|  - Moduł RTC DS3231                      |
|  - Odbiornik Pmod GPS (antena ku górze)  |
+--------------------+---------------------+
                     |
                     | Dławnica kablowa PG7/PG9
                     | + Wielożyłowy kabel sterowniczy
                     |
+--------------------+---------------------+
|        WENTYLOWANA KLATKA STEVENSONA     |
|  - Druk 3D z tworzywa ASA                |
|  - Ożebrowane ścianki wentylacyjne       |
|                                          |
|   [GÓRA]  Grzałki: MQ131-H, SEN0574      |
|           Przepływ pyłów: PMS7003        |
|                                          |
|   [DÓŁ]   Czujnik T/RH/P: BME280         |
|           (izolowany od ciepła grzałek)  |
+------------------------------------------+
```

---

## 2. Dobór polimeru i parametry druku 3D

Do wykonania klatki Stevensona wybrano **tworzywo ASA (Acrylonitrile Styrene Acrylate)** w kolorze białym:

* **Odporność na UV i warunki atmosferyczne:** W przeciwieństwie do PLA i ABS, ASA zawiera elastomer akrylowy zamiast polibutadienu, co zapewnia pełną odporność na promieniowanie UV — materiał nie żółknie, nie kreduje i nie traci elastyczności po wielomiesięcznej ekspozycji na słońce.
* **Odporność termiczna:** Temperatura ugięcia pod obciążeniem (HDT) wynosi ~95°C, co zapobiega odkształceniom na bezpośrednim słońcu.
* **Kolor biały:** Maksymalizuje albedo konstrukcji, odbijając promieniowanie słoneczne i chroniąc wnętrze przed przegrzewaniem radiacyjnym.
* **Parametry slicera:**
  - Temperatura dyszy: 245–250°C
  - Temperatura stołu roboczego: 95–100°C (zamknięta komora drukarki)
  - Liczba obrysów (perimeters): min. 4
  - Wypełnienie: 20% (wzór gyroidalny dla równomiernej sztywności)
  - Wysokość warstwy: 0.20 mm
* **Zabezpieczenie powierzchniowe:** Zewnętrzne powierzchnie wydruku zabezpieczono warstwą bezbarwnego lakieru akrylowego odpornego na UV (*Dupli-Color*), co zamyka mikroskopijne pory między warstwami i nadaje właściwości hydrofobowe.

---

## 3. Szczegóły montażowe wykonanego prototypu

1. **Komora elektroniki:**
   - Standardowa puszka instalacyjna z tworzywa ABS/poliwęglanu o stopniu ochrony IP65, z uszczelką gumową w rowku pokrywy, zamykana na 4 śruby ze stali nierdzewnej.
   - Płytka FireBeetle, przetwornica Pololu i obwody kluczy MOSFET zamocowane na płytce bazowej.
   - Moduł GPS zamontowany tuż pod pokrywą z anteną ceramiczną skierowaną pionowo ku górze.
   - Złącze ładowania USB-C oraz karta microSD znajdują się wewnątrz puszki — dostęp serwisowy wymaga odkręcenia 4 śrub pokrywy.

2. **Klatka Stevensona i montaż czujników:**
   - Panele klatki połączone są za pomocą śrub M3 wkręcanych w **mosiężne wkładki gwintowane M3** (heat-set inserts), wprasowane termicznie w gniazda po ich wcześniejszym rozwierceniu do średnicy 4.2 mm.
   - Ścianki klatki posiadają poziome żebra wentylacyjne umożliwiające swobodny przepływ powietrza.
   - **Rozmieszczenie termiczne:** Czujnik BME280 zamontowano w najniższym punkcie komory. Czujniki z wbudowanymi grzałkami (MQ131-H, SEN0574) umieszczono w górnej części klatki, dzięki czemu ciepło konwekcyjne uchodzi przez górne szczeliny, nie wpływając na odczyt temperatury i wilgotności BME280.
   - Czujnik laserowy PMS7003 zamontowano poziomo, zapewniając bezpośredni dostęp powietrza do wlotu i wylotu wentylatora.

3. **Przepust kablowy:**
   - Połączenie elektryczne pomiędzy puszką a klatką zrealizowano elastycznym kablem wielożyłowym, wprowadzonym do komory elektroniki przez skręcaną dławnicę kablową **PG7 / PG9** z neoprenową uszczelką zaciskową.

---

## 4. Ograniczenia konstrukcyjne i podatności środowiskowe

* **Uproszczenie geometrii żaluzji:** Z powodu ograniczeń druku 3D FDM bez podpór rozpuszczalnych, żebra klatki wykonano jako proste poziome lamele zamiast ukośnych daszków o profilu załamanym. Przy silnym wietrze z ukośnym deszczem krople wody mogą przedostawać się do komory czujników.
* **Szczelina pod górnym panelem:** Górna pokrywa klatki nie zachodzi głęboko na ścianki boczne, co przy intensywnych opadach stanowi potencjalną drogę wnikania wody.
* **Sprawdzone warunki pracy:** Prototyp przeszedł pomyślnie testy terenowe w temperaturach od 0°C do +22°C przy wilgotności względnej powietrza do 85% (w warunkach braku bezpośredniego zacinającego deszczu).

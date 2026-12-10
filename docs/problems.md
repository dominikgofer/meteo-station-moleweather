---
layout: page
title: Napotkane problemy
permalink: /problems/
---

Pierwotna analiza ryzyka koncentrowała się na sprzęcie, magistrali I²C, architekturze ESP32-C6 (RISC-V), dostawach oraz warunkach środowiskowych. W trakcie prac integracyjnych i testów pojawiły się jednak dodatkowe problemy po stronie oprogramowania, interfejsu i sprzętu, których nie ujęto wcześniej.

## Odbiór ramek z PMS7003 i dobór czasu rozgrzewania
* **Problem:** Początkowo odczyt z czujnika pyłów był wywoływany bez wystarczającego czasu na rozruch wentylatora oraz bez opróżniania bufora UART na bieżąco, przez co brakowało aktualnych ramek.
* **Rozwiązanie:** Wprowadzono aktywne odbieranie ramek podczas okna rozgrzewania (`WARMUP_5V_MS` w `config.h`) i pobieranie ostatniej poprawnej ramki, z możliwością skrócenia tego czasu (np. do 10–15 s) w zależności od priorytetu między żywotnością baterii a stabilnością odczytu.

## Rozjazd osi czasu i podwójne wykresy po wybudzeniu w tryb Wi-Fi
* **Problem:** Po wybudzeniu stacji w tryb Wi-Fi licznik `uptimeMs()` startował od zera, podczas gdy pomiary wczytane z karty SD miały znaczniki czasu z poprzednich cykli, co powodowało nakładanie się serii na wykresie.
* **Rozwiązanie:** Wykresy przełączono na rysowanie chronologiczne po próbkach z osią czasu (RTC / numer próbki), dodano statystyki (`Min`, `Śr`, `Max`), klikalne karty czujników, usprawniono konsolę logów (`/api/logs`) oraz usunięto nieużywaną sondę temperatury.

## Zarządzanie danymi i brak kontroli cyklu pracy z poziomu użytkownika
* **Problem:** Automatyczne czyszczenie historii przy każdym resecie utrudniało pracę z danymi, a brak zdalnych opcji w panelu wymuszał ręczną ingerencję w kod lub kartę SD.
* **Rozwiązanie:** Dodano pobieranie pliku `/dane.csv` przez HTTP, ręczny przycisk czyszczenia danych w panelu, zapis interwału wybudzania (`sleepSec`) w `Preferences` z poziomu telefonu oraz tryb „wyłączenia” stacji (`sleepSec = 0`, budzenie wyłącznie przyciskiem) wraz z podglądem napięcia i szacowanego naładowania ogniwa.

## Niekompletna i niezweryfikowana lista zakupowa
* **Problem:** W wyniku pośpiesznego przygotowania listy zakupowej, popełniono błędy:
    - Nie uwzględniono na liście obudowy wodoszczelnej na elektronikę.
    - Nie dodano do listy przycisku wandaloodpornego.
    - Na liście znalazły się trzy mosfety typu P, a zabrakło mosfetu typu N.
    - Płytka stykowa dodana do listy okazała się być zbyt mała.
    - Zakupione mosfety typu P to mosfety w obudowie SMD SOT23, w związku z czym potrzebują adaptera na goldpiny.
* **Rozwiązanie:** Brakujące komponenty zostały dokupione prywatnie. Mosfety typu P oraz goldpiny zostały przylutowane do adapterów.

## Możliwe nadmierne obciążenie stabilizatora napięcia na płytce FireBeetle 2
* **Problem:** Możliwy pobór prądu przy początkowo zaplanowanej architekturze urządzenia nie został dokładnie oszacowany, oraz nie wzięto pod uwagę poboru prądu związanego z uruchomionym trybem Acces Point. W efekcie zasilanie wszystkich czujników i przetwornicy z szyny 3.3V powodowało, że podczas zasilania płytki kablem USB, uruchomienie wszystkich czujników powodowało nieregularne miganie diody na płytce sygnalizujące przekroczenie bezpiecznego z punktu widzenia stabilizatora lub zasilania natężenia prądu.
* **Rozwiązanie:** W ostatecznej architekturze zakładającej zasilanie ogniwami 18650, płytka FireBeetle 2 oraz przetwornica step-up są zasilane równolegle. Dzięki temu największe natężenie prądu związane z zasilaniem czujników napięciem 5V, występuje w osobnym obwodzie zasilającym przetwornicę. Aby nadal możliwe było włączanie i wyłączanie czujników w celu oszczędnego gospodarowania energią, zastosowano klucz N-P, który pozwala na sterowanie przepływem prądu bezpośrednio z ogniwa do przetwornicy, bez ryzyka uszkodzenia mikrokontrolera zbyt wysokim napięciem. Aby zrealizować taki plan połączeń, do uprzednio przygotowanego koszyka na ogniwa dolutowano przewody tak, aby możliwe było równoległe zasilanie przetwornicy.

## Niewykorzystanie wszystkich komponentów
* **Problem:** Początkowo zakupiona sonda mierząca temperaturę, nie została ostatecznie wykorzystana w urządzeniu. Zdecydowano, że czujnik temperatury BME280 jest wystarczający.

## Nieoptymalny sposób wykonania obudowy dla urządzenia
* **Problem:** W związku z brakiem synchronizacji czasowej i jednolitego planu dotyczącego dwóch części opakowania (szczelnej obudowy i klatki na czujniki), sposób opakowania urządzenia nie jest optymalny (wykorzystanie kabla sterowniczego zamiast bezpośredniego połączenia czujników z płytką stykową). Dodatkowo, za błąd można uznać fakt, że ładowanie urządzenia wymaga odkręcenia czterech śrub i dostania się do szczelnej obudowy na elektronikę. Poza tym, zgodnie z informacją przekazaną wraz z odbiorem wydrukowanej klatki na czujniki, wtopienie gwintów w konstrukcję klatki wymagało rozwiercenia otworów.

## Konkstrukcja klatki na czujniki
* **Problem:** Klatka na czujniki nie jest w pełni optymalnie skonkstruowana. Wymagane uproszczenie pierwotnego modelu spowodowało, że ściany boczne nie posiadają ukośnych daszków, które służą do powstrzymywania opadów atmosferycznych od dostania się do środka. Dodatkowo, panel górny nie nachodzi na panele dwóch ścian bocznych, co oznacza, że szczeliną między tymi panelami woda może dostawać się do środka.

## Nieodpowiedni czujnik ozonu
* **Problem:** Czujnik ozonu (metalowy MQ131) ma zakres działania między 10ppm a 1000ppm, co oznacza, że minimalna wartość wykryta przez czujnik jest 200 razy większa od granicznej wartości bezpiecznej (zgodnie z WHO).
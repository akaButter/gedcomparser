# GedcomParser

**GedcomParser** to konsolowa aplikacja w języku C++23 z interaktywnym interfejsem tekstowym (TUI) służąca do wczytywania, przeglądania i analizy danych genealogicznych zapisanych w standardowym formacie **GEDCOM** (`.ged`).

Projekt łączy algorytmy grafowe, analizę statystyczną dat historycznych oraz nowoczesne mechanizmy standardu C++23.

---

## Główne funkcjonalności

* **Parser plików GEDCOM:** Wczytywanie rekordów osób (`INDI`) oraz rodzin (`FAM`), obsługa kodowania UTF-8 (w tym plików z nagłówkiem BOM) oraz niepełnych dat historycznych (np. `ABT 1820`).
* **Interaktywny interfejs terminalowy (FTXUI):**
  * Ekran wczytywania pliku z walidacją ścieżki i raportowaniem błędów.
  * Wyszukiwarka osób filtrująca wyniki w czasie rzeczywistym po imieniu, nazwisku lub identyfikatorze.
  * Podgląd szczegółowych danych biograficznych oraz powiązań rodzinnych (`FAMC`, `FAMS`).
* **Analiza grafowa i demograficzna (moduły analityczne):**
  * Reprezentacja drzewa genealogicznego jako grafu skierowanego (`Boost.Graph`).
  * Obliczanie współczynnika inbredu (**COI – Coefficient of Inbreeding**).
  * Statystyki długości życia z użyciem `std::chrono`, liczby dzieci w rodzinach oraz najczęstszych imion i nazwisk w drzewie.
  * Wykazywanie stopnia pokrewieństwie wraz z ścieżką z grafu pomiędzy dwoma wybranymi osobami.


---

## Wymagania i zależności

### Wymagania systemowe
* **Kompilator wspierający C++23 oraz moduły:** MSVC 19.34+ (Visual Studio 2022), GCC 14+ lub Clang 17+.
* **CMake:** wersja **3.28** lub nowsza (wymagana do natywnej obsługi `FILE_SET CXX_MODULES`).
* **Generator budowania:** Visual Studio (Windows) lub Ninja (Linux/macOS).

### Biblioteki zewnętrzne
1. **Boost (min. 1.75)** – wykorzystywany głównie moduł nagłówkowy `Boost.Graph`. Wymaga wcześniejszej instalacji w systemie.
2. **FTXUI (v5.0.0)** – biblioteka do budowy interaktywnego interfejsu w terminalu *(pobierana automatycznie przez CMake FetchContent)*.
4. **GoogleTest** – framework do testów jednostkowych *(pobierany automatycznie przez CMake FetchContent)*.

---

## Kompilacja i uruchomienie

### 1. Konfiguracja projektu (CMake)

**Windows (PowerShell / CMD):**
Wskaż ścieżkę do katalogu z biblioteką Boost za pomocą flagi `-DBOOST_ROOT` (lub `-DBOOST_INCLUDE_PATH`):
```powershell
cmake -B build -DBOOST_ROOT="C:/boost_1_92_0"
```

**Linux / macOS:**
```bash
cmake -B build -G Ninja
```
*(Przy pierwszym uruchomieniu CMake automatycznie pobierze z GitHuba biblioteki FTXUI oraz GoogleTest).*

### 2. Budowanie aplikacji
```bash
cmake --build build --config Release
```

### 3. Uruchomienie programu

**Windows:**
```powershell
.\build\Release\GedcomParser.exe
```
*(lub `.\build\Debug\GedcomParser.exe` przy kompilacji w trybie Debug)*

**Linux / macOS:**
```bash
./build/GedcomParser
```

---

## Przykładowe pliki gedcom

W folderze `/data` znajdują się 2 przykładowe pliki gedcom. Plik `simple_gedcom.ged` został stworzony przeze mnie, natomiast `royal92.ged` został zaczerpnięty z repozytorium: https://github.com/arbre-app/public-gedcoms/tree/master.

---

## Uruchamianie testów

Projekt zawiera zestaw testów jednostkowych opartych o **GoogleTest** i zintegrowanych z **CTest**. Aby je uruchomić po skompilowaniu projektu:

```bash
cd build
ctest --output-on-failure -C Debug
```

---

## Instrukcja obsługi

1. Po uruchomieniu programu na ekranie startowym wpisz ścieżkę do pliku `.ged` (domyślnie podpowiadany jest plik testowy `data/simple_gedcom.ged`) i zatwierdź przyciskiem **Wczytaj plik**.
2. W głównym widoku:
   * Użyj **myszy** lub klawiszy **Tab / Strzałki**, aby nawigować między polami.
   * Wpisz fragment imienia, nazwiska lub ID w polu **Szukaj**, aby natychmiast przefiltrować listę osób.
   * Zaznacz wybraną osobę na liście po lewej stronie, aby wyświetlić jej daty życia i powiązania rodzinne w panelu po prawej.
   * Przełączaj zakładki na górnym pasku, aby przejść do modułów statystycznych oraz analizy COI.

---

## Użyte zagadanienia z kursu ,,Podstawy Zaawansowanego C++"

* `std::expected`- wyjątki, pliki: `FamilyGraph.hpp`, `GedcomParser.hpp`
* `std::ranges` - użycie algorytmów, pliki: `FamilyGraph.cpp`, `Statistics.cpp`, pliki z UI
* `std::views` - `Statistics.cpp`, pliki z UI
* `std::chrono` - zapisywanie dat, pliki: `Person.hpp`, `GedcomParser.cpp`
* `concept` - stworzenie HistoricalPersonRecord w `Statistics.hpp`

## AI Policy

AI było użyte do zrobienia tego projektu, głównie do pisania części UI oraz debugowania.

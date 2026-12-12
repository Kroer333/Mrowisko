# Mrowisko

Projekt z przedmiotu Systemy Operacyjne - symulacja funkcjonowania mrowiska w języku C z wykorzystaniem procesów oraz mechanizmów komunikacji i synchronizacji systemu Linux.

## Założenia projektu

Symulacja przedstawia funkcjonowanie populacji mrówek robotnic, które transportują zasoby do centralnego spichlerza za pomocą trzech dwukierunkowych szybów transportowych.
Za reprodukcję populacji odpowiada królowa, natomiast zdarzenia zewnętrzne wpływające na funkcjonowanie mrowiska reprezentuje przyroda.

## Środowisko

- Język C (GNU11)
- Linux Debian
- GCC
- GNU Make
- WSL - środowisko deweloperskie
- Torus - docelowe środowisko uruchomieniowe

## Kompilacja

```bash
make
```

Usuniecie skompilowanych plików:

```bash
make clean
```

## Uruchomienie

Program aktualnie uruchamiany jest z głównego katalogu projektu.

```bash
./bin/main [M] [K] [--verbose]
```

Parametry:

| Parametr | Opis | Domyślna wartość |
|----------|------|------------------|
| M | Początkowa liczba robotnic | 3 |
| K | Początkowa pojemność spichlerza | 1 |

Opcjonalny parametr `--verbose` włącza wyświetlanie szczegółowych komunikatów robotnic w terminalu. Domyślnie wyświetlane są informacje o rozpoczęciu i zakończeniu symulacji oraz błędy. Wszystkie zdarzenia są nadal zapisywane w pliku logów.

Obowiązuje warunek K < M/2.

Maksymalna początkowa liczba robotnic zależy od dostępnych zasobów systemu operacyjnego. Program odczytuje aktualny limit procesów i wątków użytkownika za pomocą getrlimit() oraz szacuje wykorzystanie tego limitu na podstawie informacji dostępnych w katalogu /proc.
W przypadku niewystarczającej liczby dostępnych miejsc symulacja nie zostanie uruchomiona. Program obsługuje również błędy występujące podczas tworzenia procesów.

Przykładowe uruchomienie:

```bash
./bin/main 10 3
```

Symulacja może działać bezterminowo dzięki reprodukcji populacji. W celu kontrolowanego zakończenia działania należy użyć Ctrl+C lub wysłać sygnał SIGTERM do procesu głównego. Następuje wtedy zatrzymanie reprodukcji, oczekiwanie na zakończenie robotnic oraz zwolnienie zasobów IPC.

## Aktualnie zaimplementowane funkcjonalności

- Tworzenie niezależnych procesów robotnic za pomocą fork() i exec().
- Obsługa zakończenia procesów potomnych.
- Walidacja parametrów symulacji.
- Dynamiczne odczytywanie limitów procesów i wątków użytkownika.
- Indywidualne identyfikatory robotnic.
- Powtarzalny cykl transportowy robotnic.
- Losowy czas wyładunku zasobów (Di).
- Ograniczona liczba cykli transportowych (Ei).
- Rejestrowanie zdarzeń wraz z datą, godziną i PID procesu.
- Synchronizacja zapisu do wspólnego pliku logów.
- Współdzielenie stanu symulacji za pomocą pamięci dzielonej System V.
- Synchronizacja dostępu do wspólnego stanu za pomocą semaforów.
- Kontrola maksymalnej liczby robotnic przebywających w spichlerzu.
- Blokujące oczekiwanie na wolne miejsce bez aktywnego oczekiwania.
- Kontrolowane zakończenie pracy robotnicy po przekroczeniu czasu oczekiwania Tc.
- Obsługa trzech dwukierunkowych szybów transportowych.
- Kontrola kierunku ruchu i przepustowości szybów.
- Dynamiczna zmiana przepustowości szybów po ich opróżnieniu.
- Arbitraż wyboru najmniej zajętego dostępnego szybu.
- Jednoczesna rezerwacja szybu i miejsca w spichlerzu.
- Pierwszeństwo robotnic opuszczających spichlerz.
- Domyślny i szczegółowy tryb wyświetlania komunikatów.
- Osobny proces reprezentujący królową.
- Cykliczna inkubacja nowych robotnic w odstępach czasu Tink.
- Monitorowanie aktualnej populacji robotnic.
- Kontrola dostępności miejsc w komorze lęgowej.
- Komunikacja królowej z procesem głównym za pomocą kolejki komunikatów System V.
- Dynamiczne tworzenie nowych procesów robotnic podczas symulacji.
- Ponowna kontrola dostępności zasobów systemowych przed wylęgiem robotnicy.
- Obsługa zdarzeń procesów potomnych za pomocą sygnałów.
- Kontrolowane zatrzymanie reprodukcji i zakończenie symulacji.

## Reprodukcja populacji

Królowa inicjuje inkubację jednej larwy co 3 sekundy, jeżeli dostępne jest miejsce w komorze lęgowej. Pojemność komory lęgowej zależy od aktualnej pojemności mrowiska.
Przyjęto, że początkowa populacja M może przekraczać limit reprodukcji. Wylęg nowych robotnic jest możliwy wyłącznie wtedy, gdy nie spowoduje przekroczenia dwukrotności początkowego K.
Królowa przekazuje żądania reprodukcji do procesu głównego za pomocą kolejki komunikatów. Proces główny odpowiada za tworzenie robotnic i nadzorowanie ich zakończenia.

## Testy

Kod źródłowy testów znajduje się w katalogu `tests/`.

Uruchomienie wszystkich testów:

```bash
make test
```

Uruchomienie poszczególnych zestawów:

```bash
make test-szyby
make test-wspolbieznosci
make test-rozrodu
make test-kolejki
make test-reprodukcji
```

Testy sprawdzają kierunek ruchu, przepustowość, arbitraż, pierwszeństwo wyjścia, dynamiczną zmianę przepustowości, blokowanie procesów oraz ich odblokowanie po zwolnieniu szybu.
Testy obejmują również kontrolę pojemności komory lęgowej, komunikację przez kolejkę, dynamiczną reprodukcję, kontrolowane zakończenie symulacji oraz zwalnianie zasobów IPC.
Test integracyjny reprodukcji uruchamia symulację w osobnym katalogu tymczasowym i automatycznie kończy ją po wykryciu aktywności nowej robotnicy.

## Logi

Zdarzenia zapisywane są w pliku `mrowisko.log` znajdującym się w głównym katalogu projektu. Wpisy kolejnych symulacji są dopisywane do istniejącego pliku.
Współbieżny zapis zabezpieczony jest blokadą pliku z wykorzystaniem funkcji fcntl().

## Status projektu

Projekt w trakcie implementacji. Funkcjonalności rozwijane i testowane etapami.

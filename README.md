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
./bin/main [M] [K] [--verbose] [--bez-przyrody]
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
Domyślnie proces główny uruchamia również osobny proces przyrody za pomocą fork() i exec(). Przyroda generuje losowe zdarzenia co 5–10 sekund. Opcja --bez-przyrody wyłącza automatyczne zdarzenia, ułatwiając ręczne sterowanie i wykonywanie powtarzalnych testów.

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
- Osobny program reprezentujący przyrodę.
- Obsługa zdarzeń zewnętrznych przesyłanych za pomocą sygnałów.
- Dynamiczna rozbudowa mrowiska do dwukrotności początkowej pojemności.
- Wielokrotna redukcja pojemności spichlerza o 50%.
- Blokowanie nowych wejść po przekroczeniu aktualnej pojemności.
- Awaryjna ewakuacja nadmiarowych robotnic.
- Przerywanie wyładunku zasobów za pomocą mechanizmu semaforowego.
- Zamykanie poszczególnych szybów transportowych.
- Kontynuowanie rozpoczętych przejść przez zamknięte szyby.
- Zatrzymanie reprodukcji po zamknięciu wszystkich szybów.
- Odmierzanie czasu Tk od zamknięcia ostatniego wejścia.
- Kontrolowane zakończenie uwięzionych robotnic oraz królowej po Tk.

## Reprodukcja populacji

Królowa inicjuje inkubację jednej larwy co 3 sekundy, jeżeli dostępne jest miejsce w komorze lęgowej. Pojemność komory lęgowej zależy od aktualnej pojemności mrowiska.
Przyjęto, że początkowa populacja M może przekraczać limit reprodukcji. Wylęg nowych robotnic jest możliwy wyłącznie wtedy, gdy nie spowoduje przekroczenia dwukrotności początkowego K.
Królowa przekazuje żądania reprodukcji do procesu głównego za pomocą kolejki komunikatów. Proces główny odpowiada za tworzenie robotnic i nadzorowanie ich zakończenia.

## Zdarzenia przyrody

Automatyczny proces przyrody uruchamiany jest przez proces główny i zatrzymywany po zakończeniu symulacji lub zamknięciu wszystkich szybów. Niezależne, jednorazowe wywołania programu przyroda umożliwiają ręczne generowanie zdarzeń. Sygnały obsługiwane są asynchronicznie poprzez sigaction() z flagą SA_SIGINFO; oczekiwanie odbywa się przy pomocy sigsuspend().
Argumentem programu jest PID działającej symulacji oraz rodzaj zdarzenia.

```bash
./bin/przyroda PID rozbudowa
./bin/przyroda PID redukcja
./bin/przyroda PID zamknij 1
```

| Zdarzenie | Sygnał | Działanie |
|-----------|--------|-----------|
| rozbudowa | SIGUSR1 | Podwojenie aktualnej pojemności, maksymalnie do 2K
| redukcja | SIGUSR2 | Zmniejszenie aktualnej pojemności o połowę, minimum 1 |
| zamknij | SIGRTMIN | Zamknięcie wskazanego szybu |

Numer zamykanego szybu przekazywany jest wraz z sygnałem za pomocą funkcji sigqueue().
W przypadku nieparzystej pojemności jej redukcja zaokrąglana jest w dół. Nadmiarowe robotnice przerywają wyładunek i rozpoczynają ewakuację. Przerwany cykl nie jest zaliczany do liczby ukończonych cykli transportowych.
Zamknięte szyby nie przyjmują nowych robotnic, ale umożliwiają dokończenie rozpoczętych przejść.
Po zamknięciu ostatniego szybu zatrzymywana jest reprodukcja i rozpoczyna się odliczanie czasu Tk, wynoszącego 5 sekund. Po jego upłynięciu uwięzione robotnice oraz królowa kontrolowanie kończą działanie. Robotnice znajdujące się na powierzchni kończą działanie zgodnie z mechanizmem Tc.
Proces główny oczekuje na zakończenie wszystkich potomków, a następnie usuwa zasoby IPC.

## Testy

Kod źródłowy testów znajduje się w katalogu `tests/`.

Uruchomienie wszystkich testów:

```bash
make test
```

### Zestawy testowe

| Polecenie | Zakres testowania |
|---|---|
| `make test-szyby` | Synchronizacja ruchu, przepustowość, arbitraż i pierwszeństwo wyjścia. |
| `make test-spichlerza` | Kontrola pojemności, współbieżność i próby obciążeniowe. |
| `make test-reprodukcji` | Limity reprodukcji, komora lęgowa, kolejka komunikatów i wylęg robotnic. |
| `make test-pojemnosci` | Rozbudowa, redukcja pojemności i ewakuacja robotnic. |
| `make test-zamkniecia` | Zamykanie szybów, obsługa SIGRTMIN i zakończenie symulacji po czasie Tk. |
| `make test-cyklu-zycia` | Limity Ei i Tc, czasy operacji semaforowych oraz format znaczników czasu. |
| `make test-uruchomienia` | Walidacja parametrów i kontrola dostępnych zasobów systemowych. |
| `make test-podgladu` | Aktualizacja i zakończenie działania podglądu stanu mrowiska. |
| `make test-zasobow-robotnic` | Rejestr robotnic, śledzenie i odzyskiwanie zasobów. |
| `make test-awarii` | Awaria procesu robotnicy, awaryjne zatrzymanie i usuwanie zasobów IPC. |

Testy podzielono na dziesięć zestawów odpowiadających poszczególnym
mechanizmom symulacji. Powiązane scenariusze zostały połączone w celu
ograniczenia powtarzającego się kodu oraz uproszczenia uruchamiania
i interpretowania wyników testów.

Zachowano wszystkie zakresy testowania zadeklarowane w pierwotnym
opisie projektu.

Testy integracyjne wykorzystują osobne katalogi tymczasowe, dzięki
czemu nie nadpisują logów właściwej symulacji. Sprawdzają również,
zależnie od scenariusza, kody zakończenia, stan końcowy mrowiska,
pozostałe procesy i usunięcie zasobów IPC.

W przypadku niepowodzenia testu integracyjnego logi diagnostyczne
pozostają w katalogu tymczasowym.

## Logi

Zdarzenia zapisywane są w pliku `mrowisko.log` znajdującym się w głównym katalogu projektu. Wpisy kolejnych symulacji są dopisywane do istniejącego pliku.
Współbieżny zapis zabezpieczony jest blokadą pliku z wykorzystaniem funkcji fcntl().
Znaczniki czasu zdarzeń zapisywane są z dokładnością do milisekund.

## Podgląd stanu mrowiska

- `./bin/podglad SHMID` – jednorazowy odczyt stanu.
- `./bin/podglad SHMID --live` – dynamiczny, kolorowy podgląd aktualizowany co pół sekundy.

## Status projektu

Podstawowe mechanizmy funkcjonalne symulacji zostały zaimplementowane.

Projekt znajduje się na etapie testowania współbieżności, zwiększania odporności na błędy oraz przygotowywania dodatkowych funkcjonalności i dokumentacji końcowej.

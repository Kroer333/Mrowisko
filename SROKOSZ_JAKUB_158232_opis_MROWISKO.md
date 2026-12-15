# Temat 2 – Mrowisko



**Autor:** Srokosz Jakub  
**Numer albumu:** 158232  
**Przedmiot:** Systemy Operacyjne  
**Grupa:** GL05  
**Rok akademicki:** 2026/2027  
**Repozytorium:** [GitHub](https://github.com/Kroer333/Mrowisko)



## Opis projektu



Celem tego projektu jest stworzenie wieloprocesowej symulacji funkcjonowania mrowiska, uwzględniającej transport zasobów, reprodukcję populacji oraz wpływ zdarzeń zewnętrznych na funkcjonowanie kolonii. Symulacja będzie realizowana przez niezależne procesy komunikujące się ze sobą na bazie mechanizmów IPC. Szczególny nacisk zostanie położony na synchronizację procesów symulacji, kontrolę dostępu do współdzielonych zasobów symulacji oraz zapobieganie zakleszczeniom szybów.



## Parametry symulacji



|Parametr|Opis|
|-|-|
|M|Początkowa liczba aktywnych mrówek robotnic|
|K|Początkowa pojemność spichlerza|
|Tc|Maksymalny czas oczekiwania na wejście do mrowiska|
|Di|Losowy czas wyładunku zasobów przez robotnicę|
|Ei|Maksymalna liczba cykli konkretnej robotnicy|
|Tink|Odstęp czasu pomiędzy inkubacjami|
|Tk|Czas od zamknięcia ostatniego szybu do zakończenia działania|



Początkowa pojemność spichlerza musi spełniać warunek K < M/2.

Parametry symulacji będą podlegały walidacji przed rozpoczęciem jej działania.



## Procesy



### Proces główny



* Inicjalizacja parametrów symulacji.
* Tworzenie początkowej populacji robotnic.
* Uruchomienie procesu królowej i przyrody.
* Inicjalizacja mechanizmów IPC.
* Obsługa sygnałów zewnętrznych.
* Nadzorowanie zakończenia symulacji.
* Usuwanie wykorzystanych zasobów systemowych.



### Mrówka robotnica



Każda robotnica będzie reprezentowana przez jej niezależny proces.
Cykl działania robotnicy obejmuje:

* Oczekiwanie na możliwość wejścia do mrowiska.
* Przejście przez dostępny szyb transportowy.
* Wyładunek zasobów przez losowy czas Di.
* Opuszczenie mrowiska przez dostępny szyb.
* Zwiększenie licznika ukończonych cykli.



Robotnica kończy działanie po wykonaniu Ei cykli lub przekroczeniu czasu oczekiwania Tc na wejście do mrowiska.



### Królowa



Proces królowej odpowiada za reprodukcję populacji. W odstępach czasu Tink inicjowana będzie inkubacja nowych robotnic, z uwzględnieniem dostępnego miejsca w komorze lęgowej oraz obowiązujących limitów. Zakończenie działania królowej powoduje zatrzymanie reprodukcji i stopniowe zanikanie populacji.



### Przyroda



Proces przyrody odpowiada za generowanie zdarzeń wpływających na stan wewnętrzny oraz funkcjonowanie mrowiska. Zdarzenia będą przekazywane do procesu głównego za pomocą sygnałów systemowych.



## Zasady działania mrowiska



### Szyby transportowe



Mrowisko posiada trzy dwukierunkowe szyby transportowe.

* Każdy szyb umożliwia ruch wyłącznie w jednym kierunku w danym momencie.
* Zmiana kierunku jest możliwa po opuszczeniu szybu przez wszystkie znajdujące się w nim robotnice.
* Dostęp do szybów będzie synchronizowany.
* Zamknięte szyby nie będą dostępne dla kolejnych robotnic.
* Mechanizm przydzielania dostępu będzie zapobiegał zakleszczeniom.



### Spichlerz



Liczba robotnic przebywających w spichlerzu będzie ograniczona przez aktualną pojemność mrowiska. Robotnice będą oczekiwały na dostęp do spichlerza w przypadku braku wolnego miejsca, z uwzględnieniem maksymalnego czasu oczekiwania Tc.



### Reprodukcja



Tworzenie nowych robotnic będzie uzależnione od aktualnej pojemności mrowiska oraz dostępnego miejsca w komorze lęgowej. Dostęp do informacji o populacji będzie synchronizowany pomiędzy procesami.



## Obsługa sygnałów



### SIGUSR1 (rozbudowa mrowiska)



Odebranie sygnału powoduje zwiększenie aktualnej pojemności mrowiska, do maksymalnej wartości dwukrotności początkowego K.



### SIGUSR2 (redukcja pojemności)



Odebranie sygnału powoduje zmniejszenie aktualnej pojemności mrowiska o połowę (stałe 50%). W przypadku przekroczenia nowego limitu nastąpi ewakuacja nadmiarowych robotnic ze spichlerza oraz wstrzymanie nowych wejść do czasu przywrócenia dopuszczalnego poziomu zajętości. Minimalna pojemność wynosi 1.



### SIGRTMIN (zamykanie szybów transportowych)



Odebranie sygnału SIGRTMIN powoduje zamknięcie wskazanego szybu transportowego. Numer szybu (1–3) będzie przekazywany za pomocą funkcji sigqueue(), a sygnał będzie obsługiwany przy użyciu sigaction() z flagą SA\_SIGINFO.
Możliwe jest zamknięcie wszystkich trzech szybów. Po upływie czasu Tk od zamknięcia ostatniego szybu robotnice znajdujące się wewnątrz mrowiska oraz królowa zakończą działanie w sposób kontrolowany.





## Założenia techniczne



Planowane mechanizmy systemowe:

|Mechanizm|Zastosowanie|
|-|-|
|Procesy (fork, exec, wait)|Tworzenie i obsługa niezależnych procesów|
|Pamięć dzielona|Przechowywanie aktualnego stanu mrowiska|
|Semafory System V|Synchronizacja procesów i dostępu do zasobów|
|Kolejki komunikatów|Wymiana informacji pomiędzy procesami|
|Sygnały systemowe|Obsługa zdarzeń zewnętrznych|
|Operacje plikowe|Rejestrowanie przebiegu symulacji|



Program będzie uwzględniał:

* Obsługę błędów funkcji systemowych z wykorzystaniem perror() oraz errno.
* Walidację parametrów wejściowych.
* Minimalne wymagane uprawnienia do zasobów IPC.
* Unikanie aktywnego oczekiwania (busy waiting).
* Kontrolowane zakończenie procesów.
* Usuwanie zasobów IPC po zakończeniu symulacji.
* Podział kodu źródłowego na moduły.



Implementacja i testowanie będą prowadzone w środowiskach Debian, WSL oraz na serwerze Torus. Do kompilacji wykorzystany zostanie GCC oraz Make. Kod źródłowy będzie przechowywany i rozwijany w publicznym repozytorium GitHub.



## Rejestrowanie zdarzeń



Przebieg symulacji będzie zapisywany w pliku tekstowym.
Rejestrowane będą między innymi:

* Powstawanie i zakończenie działania robotnic.
* Wejścia i wyjścia ze spichlerza.
* Zmiany kierunku ruchu w szybach.
* Ukończone cykle transportowe.
* Zmiany liczebności populacji.
* Zmiany pojemności mrowiska.
* Zdarzenia generowane przez proces przyrody.
* Błędy występujące podczas symulacji.



## Elementy opcjonalne



Rozważona zostanie implementacja dynamicznej wizualizacji działania mrowiska w terminalu, wykorzystującej kolorowanie wyjścia oraz animacje przedstawiające aktualny stan symulacji.



## Planowane testy



### Synchronizacja spichlerza



Sprawdzenie, czy przy dużej liczbie robotnic nie dochodzi do przekroczenia pojemności spichlerza.



### Synchronizacja szybów



Sprawdzenie, czy robotnice nie poruszają się jednocześnie w przeciwnych kierunkach w tym samym szybie oraz czy nie występują zakleszczenia.



### Dynamiczna zmiana pojemności



Sprawdzenie poprawności rozbudowy i redukcji pojemności mrowiska, w tym ewakuacji nadmiarowych robotnic.



### Reprodukcja populacji



Sprawdzenie przestrzegania limitów podczas tworzenia nowych robotnic oraz zatrzymania reprodukcji po zakończeniu działania królowej.



### Cykl życia robotnicy



Sprawdzenie poprawności zakończenia działania robotnicy po wykonaniu Ei cykli lub przekroczeniu maksymalnego czasu oczekiwania na wejście do mrowiska.



### Zamykanie szybów



Sprawdzenie działania symulacji po zamknięciu jednego, dwóch oraz wszystkich trzech szybów transportowych.



### Zakończenie symulacji



Sprawdzenie poprawnego zakończenia wszystkich procesów oraz usunięcia wykorzystanych zasobów IPC.


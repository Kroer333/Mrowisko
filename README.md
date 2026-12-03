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
./bin/main [M] [K]
```

Parametry:

| Parametr | Opis | Domyślna wartość |
|----------|------|------------------|
| M | Początkowa liczba robotnic | 3 |
| K | Początkowa pojemność spichlerza | 1 |

Obowiązuje warunek K < M/2.
Maksymalna początkowa liczba robotnic wynosi 1000.

Przykładowe uruchomienie:

```bash
./bin/main 10 3
```

## Status projektu

Projekt w trakcie implementacji. Funkcjonalności rozwijane i testowane etapami.

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include "procesy.h"

#define MAKS_LICZBA_MROWEK 100

int wczytaj_liczbe(const char *tekst, int *wartosc) {
	char *koniec;
	errno = 0;
	long liczba = strtol(tekst, &koniec, 10);

	if (errno != 0 || koniec == tekst || *koniec != '\0') {
		return -1;
	}
	if (liczba < 1 || liczba > MAKS_LICZBA_MROWEK) {
		return -1;
	}

	*wartosc = (int)liczba;
	return 0;
}

int main(int argc, char *argv[]) {
	int M = 3;
	int wynik = EXIT_SUCCESS;

	if (argc > 2) {
		fprintf(stderr, "Uzycie: %s [M]\n", argv[0]);
		return EXIT_FAILURE;
	}
	if (argc == 2) {
		if (wczytaj_liczbe(argv[1], &M) == -1) {
			fprintf(stderr, "Niepoprawna liczba robotnic.\n");
			return EXIT_FAILURE;
		}
	}

	printf("[MAIN] Poczatkowa liczba robotnic: %d\n", M);
	printf("[MAIN] Rozpoczeto symulacje. PID: %d\n", (int)getpid());

	int utworzone = utworz_robotnice(M);
	if (utworzone != M) {
		wynik = EXIT_FAILURE;
	}
	if (oczekuj_na_robotnice(utworzone) != EXIT_SUCCESS) {
		wynik = EXIT_FAILURE;
	}

	printf("[MAIN] Zakonczono symulacje.\n");
	return wynik;
}

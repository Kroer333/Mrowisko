#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#include "pamiec.h"
#include "semafory.h"
#include "logi.h"

static int zglos_zdarzenie(StanMrowiska *stan, const char *komunikat) {
	char wpis[256];
	int dlugosc = snprintf(wpis, sizeof(wpis), "[KROLOWA] %s\n", komunikat);
	if (dlugosc < 0 || dlugosc >= (int)sizeof(wpis)) {
		fprintf(stderr, "[KROLOWA] Blad formatowania zdarzenia.\n");
		return -1;
	}
	if (stan->tryb_szczegolowy) {
		printf("%s", wpis);
	}
	return zapisz_log(wpis);
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		fprintf(stderr, "Uzycie: %s SHMID\n", argv[0]);
		return EXIT_FAILURE;
	}
	char *koniec;
	errno = 0;
	long id = strtol(argv[1], &koniec, 10);
	if (errno != 0 || koniec == argv[1] || *koniec != '\0' || id < 0 || id > INT_MAX) {
		fprintf(stderr, "[KROLOWA] Niepoprawny identyfikator pamieci.\n");
		return EXIT_FAILURE;
	}
	StanMrowiska *stan;
	if (dolacz_pamiec((int)id, &stan) == -1) {
		return EXIT_FAILURE;
	}
	int wynik = EXIT_SUCCESS;
	if (zglos_zdarzenie(stan, "Rozpoczela prace.") == -1) {
		wynik = EXIT_FAILURE;
	}
	if (wynik == EXIT_SUCCESS && oczekuj_na_koniec_krolowej(stan->id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (zglos_zdarzenie(stan, "Zakonczyla prace.") == -1) {
		wynik = EXIT_FAILURE;
	}
	if (odlacz_pamiec(stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}

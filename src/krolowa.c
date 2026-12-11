#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#include "pamiec.h"
#include "semafory.h"
#include "logi.h"
#include "rozrod.h"

#define CZAS_INKUBACJI 3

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

static int wykonaj_inkubacje(StanMrowiska *stan) {
	char komunikat[256];
	if (zablokuj_stan(stan->id_semaforow) == -1) {
		return -1;
	}
	int populacja = stan->liczba_robotnic;
	int pojemnosc = stan->K_aktualne;
	int wolne = wolne_miejsca_legowe(stan);
	int gotowe = stan->start_robotnic_zakonczony;
	if (odblokuj_stan(stan->id_semaforow) == -1) {
		return -1;
	}
	if (!gotowe) {
		return 0;
	}
	snprintf(komunikat, sizeof(komunikat), "Cykl inkubacji. Populacja: %d, pojemnosc: %d, wolne miejsca legowe: %d.", populacja, pojemnosc, wolne);
	if (zglos_zdarzenie(stan, komunikat) == -1) {
		return -1;
	}
	if (wolne == 0) {
		return zglos_zdarzenie(stan, "Brak miejsca na nowe pokolenie.");
	}
	return zglos_zdarzenie(stan, "Mozliwa inkubacja nowego pokolenia.");
}

static int pracuj_krolowa(StanMrowiska *stan) {
	while (1) {
		int wynik = oczekuj_na_koniec_krolowej(stan->id_semaforow, CZAS_INKUBACJI);
		if (wynik == -1) {
			return -1;
		}
		if (wynik == 0) {
			return 0;
		}
		if (wykonaj_inkubacje(stan) == -1) {
			return -1;
		}
	}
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
	if (wynik == EXIT_SUCCESS && pracuj_krolowa(stan) == -1) {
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

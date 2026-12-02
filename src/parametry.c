#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "parametry.h"

int wczytaj_liczbe(const char *tekst, int *wartosc){
	char *koniec;
	errno = 0;
	long liczba = strtol(tekst, &koniec, 10);

	if (errno !=0 || koniec == tekst || *koniec !='\0') {
		return -1;
	}
	if (liczba < 1 || liczba > MAKS_LICZBA_MROWEK) {
		return -1;
	}

	*wartosc = (int)liczba;
	return 0;
}

int wczytaj_parametry(int argc, char *argv[], int *M) {
	if (argc > 2) {
		fprintf(stderr, "Uzycie: %s [M]\n", argv[0]);
		return -1;
	}
	if (argc == 2) {
		if (wczytaj_liczbe(argv[1], M) == -1) {
			fprintf(stderr, "Niepoprawna liczba robotnic.\n");
			return -1;
		}
	}
	return 0;
}

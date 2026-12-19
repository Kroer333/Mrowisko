#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

#include "parametry.h"

int wczytaj_liczbe(const char *tekst, int *wartosc){
	char *koniec;
	errno = 0;
	long liczba = strtol(tekst, &koniec, 10);

	if (errno !=0 || koniec == tekst || *koniec !='\0') {
		return -1;
	}
	if (liczba < 1 || liczba > INT_MAX) {
		return -1;
	}

	*wartosc = (int)liczba;
	return 0;
}

int wczytaj_parametry(int argc, char *argv[], int *M, int *K, int *tryb_szczegolowy, int *tryb_przyrody) {
	*tryb_szczegolowy = 0;
	*tryb_przyrody = 1;

	while (argc > 1) {
		if (strcmp(argv[argc - 1], "--verbose") == 0 && !*tryb_szczegolowy) {
			*tryb_szczegolowy = 1;
			argc--;
		} else if (strcmp(argv[argc - 1], "--bez-przyrody") == 0 && *tryb_przyrody) {
			*tryb_przyrody = 0;
			argc--;
		} else {
			break;
		}
	}
	if (argc > 3) {
		fprintf(stderr, "Uzycie: %s [M] [K] [--verbose] [--bez-przyrody]\n", argv[0]);
		return -1;
	}
	if (argc >= 2 && wczytaj_liczbe(argv[1], M) == -1) {
		fprintf(stderr, "Niepoprawna liczba robotnic.\n");
		return -1;
	}
	if (argc == 3 && wczytaj_liczbe(argv[2], K) == -1) {
		fprintf(stderr, "Niepoprawna pojemnosc spichlerza.\n");
		return -1;
	}
	if (*K > (*M - 1) / 2) {
		fprintf(stderr, "Pojemnosc musi spelniac warunek K < M/2.\n");
		return -1;
	}
	return 0;
}

int wczytaj_parametry_robotnicy(int argc, char *argv[],
	int *identyfikator, int *Ei, int *id_pamieci) {
	if (argc < 2 || argc > 4) {
		fprintf(stderr, "Uzycie: %s ID [Ei] lub ID --pamiec SHMID\n",
			argv[0]);
		return -1;
	}
	*Ei = 0;
	*id_pamieci = -1;
	if (wczytaj_liczbe(argv[1], identyfikator) == -1) {
		fprintf(stderr, "Niepoprawny identyfikator robotnicy.\n");
		return -1;
	}
	if (argc == 3) {
		if (wczytaj_liczbe(argv[2], Ei) == -1) {
			fprintf(stderr, "Niepoprawny limit cykli robotnicy.\n");
			return -1;
		}
	}
	if (argc == 4) {
		if (strcmp(argv[2], "--pamiec") != 0) {
			fprintf(stderr, "Niepoprawne argumenty robotnicy.\n");
			return -1;
		}
		char *koniec;
		errno = 0;
		long liczba = strtol(argv[3], &koniec, 10);
		if (errno != 0 || koniec == argv[3] || *koniec != '\0' ||
			liczba < 0 || liczba > INT_MAX) {
			fprintf(stderr, "Niepoprawny identyfikator pamieci.\n");
			return -1;
		}
		*id_pamieci = (int)liczba;
	}
	return 0;
}

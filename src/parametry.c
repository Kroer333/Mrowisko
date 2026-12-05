#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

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

int wczytaj_parametry(int argc, char *argv[], int *M, int *K) {
	if (argc > 3) {
		fprintf(stderr, "Uzycie: %s [M] [K]\n", argv[0]);
		return -1;
	}
	if (argc >= 2) {
		if (wczytaj_liczbe(argv[1], M) == -1) {
			fprintf(stderr, "Niepoprawna liczba robotnic.\n");
			return -1;
		}
	}
	if (argc == 3) {
		if (wczytaj_liczbe(argv[2], K) == -1) {
			fprintf(stderr, "Niepoprawna pojemnosc spichlerza.\n");
			return -1;
		}
	}
	if (*K > (*M - 1) / 2) {
		fprintf(stderr, "Pojemnosc musi spelniac warunek K < M/2.\n");
		return -1;
	}
	return 0;
}

int wczytaj_parametry_robotnicy(int argc, char *argv[], int *identyfikator, int *Ei) {
	if (argc < 2 || argc > 3) {
		fprintf(stderr, "Uzycie: %s ID [Ei]\n", argv[0]);
		return -1;
	}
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
	return 0;
}

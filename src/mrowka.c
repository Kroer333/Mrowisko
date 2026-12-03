#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#include "parametry.h"

#define MIN_CZAS_WYLADUNKU 1
#define MAKS_CZAS_WYLADUNKU 5

void wykonaj_cykl(int identyfikator) {
	printf("[MROWKA %d] Transportuje zasoby.\n", identyfikator);
	sleep(1);
	printf("[MROWKA %d] Wchodzi do spichlerza.\n", identyfikator);
	sleep(1);

	int Di = MIN_CZAS_WYLADUNKU + rand() % 
		(MAKS_CZAS_WYLADUNKU - MIN_CZAS_WYLADUNKU + 1);
	printf("[MROWKA %d] Wyladowuje zasoby przez czas %d.\n", identyfikator, Di);
	sleep(Di);

	printf("[MROWKA %d] Wraca na powierzchnie.\n", identyfikator);
	sleep(1);
	printf("[MROWKA %d] Zakonczyla cykl transportowy.\n", identyfikator);
}

int main(int argc, char *argv[]) {
	int identyfikator;

	if (argc != 2) {
		fprintf(stderr, "Uzycie: %s [ID]\n", argv[0]);
		return EXIT_FAILURE;
	}
	if (wczytaj_liczbe(argv[1], &identyfikator) == -1) {
		fprintf(stderr, "Niepoprawny ID robotnicy.\n");
		return EXIT_FAILURE;
	}

	srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

	printf("[MROWKA %d] Rozpoczeto prace. PID: %d\n", identyfikator, (int)getpid());

	wykonaj_cykl(identyfikator);

	printf("[MROWKA %d] Zakonczono prace. PID: %d\n", identyfikator, (int)getpid());

	return EXIT_SUCCESS;
}

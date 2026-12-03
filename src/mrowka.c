#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "parametry.h"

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

	printf("[MROWKA %d] Rozpoczeto prace. PID: %d\n", identyfikator, (int)getpid());
	sleep(3);
	printf("[MROWKA %d] Zakonczono prace. PID: %d\n", identyfikator, (int)getpid());

	return EXIT_SUCCESS;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "parametry.h"
#include "stan.h"

int main(int argc, char *argv[]) {
	if (argc < 3 || argc > 4) {
		fprintf(stderr, "Uzycie: %s PID rozbudowa|redukcja|zamknij [NUMER]\n", argv[0]);
		return EXIT_FAILURE;
	}
	int pid;
	if (wczytaj_liczbe(argv[1], &pid) == -1 || pid <= 1) {
		fprintf(stderr, "[PRZYRODA] Niepoprawny PID.\n");
		return EXIT_FAILURE;
	}

	int wynik;
	if (strcmp(argv[2], "rozbudowa") == 0 && argc == 3) {
		wynik = kill(pid, SIGUSR1);
		if (wynik == -1) {
			perror("kill");
			return EXIT_FAILURE;
		}
	} else if (strcmp(argv[2], "redukcja") == 0 && argc == 3) {
		wynik = kill(pid, SIGUSR2);
		if (wynik == -1) {
			perror("kill");
			return EXIT_FAILURE;
		}
	} else if (strcmp(argv[2], "zamknij") == 0 && argc == 4) {
		int numer;
		if (wczytaj_liczbe(argv[3], &numer) == -1 || numer > LICZBA_SZYBOW) {
			fprintf(stderr, "[PRZYRODA] Niepoprawny numer szybu.\n");
			return EXIT_FAILURE;
		}
		union sigval argument = {.sival_int = numer};
		if (sigqueue(pid, SIGRTMIN, argument) == -1) {
			perror("sigqueue");
			return EXIT_FAILURE;
		}
	} else {
		fprintf(stderr, "[PRZYRODA] Niepoprawne zdarzenie lub liczba argumentow.\n");
		return EXIT_FAILURE;
	}
	printf("[PRZYRODA] Wyslano zdarzenie: %s.\n", argv[2]);
	return EXIT_SUCCESS;
}

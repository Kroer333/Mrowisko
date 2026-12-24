#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>

#include "rozrod.h"
#include "kolejki.h"

static int test_rozrodu(void) {
	StanMrowiska stan = {0};
	stan.K_poczatkowe = 4;
	stan.K_aktualne = 4;
	stan.liczba_robotnic = 10;

	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.start_robotnic_zakonczony = 1;
	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.liczba_robotnic = 5;
	if (wolne_miejsca_legowe(&stan) != 3) {
		return EXIT_FAILURE;
	}
	stan.liczba_larw = 1;
	if (wolne_miejsca_legowe(&stan) != 2) {
		return EXIT_FAILURE;
	}
	stan.K_aktualne = 2;
	if (wolne_miejsca_legowe(&stan) != 1) {
		return EXIT_FAILURE;
	}
	stan.liczba_larw = 2;
	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.K_aktualne = 8;
	stan.liczba_larw = 0;
	stan.liczba_robotnic = 7;
	if (wolne_miejsca_legowe(&stan) != 1) {
		return EXIT_FAILURE;
	}
	printf("[TEST] Kontrola pojemnosci komory legowej dziala poprawnie.\n");
	return EXIT_SUCCESS;
}

static int test_kolejki(void) {
	int id;
	int wynik = EXIT_FAILURE;
	if (utworz_kolejke(&id) == -1) {
		return EXIT_FAILURE;
	}
	if (odbierz_zadanie_rozrodu(id) == 1) {
		pid_t pid = fork();
		if (pid == -1) {
			perror("fork");
		} else if (pid == 0) {
			_exit(wyslij_zadanie_rozrodu(id) == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
		} else {
			int status;
			pid_t odebrany;
			do {
				odebrany = waitpid(pid, &status, 0);
			} while (odebrany == -1 && errno == EINTR);
			if (odebrany == -1) {
				perror("waitpid");
			} else if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS && odbierz_zadanie_rozrodu(id) == 0 && odbierz_zadanie_rozrodu(id) == 1) {
				wynik = EXIT_SUCCESS;
			}
		}
	}
	if (usun_kolejke(id) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (wynik == EXIT_SUCCESS) {
		printf("[TEST] Komunikacja przez kolejke dziala poprawnie.\n");
	}
	return wynik;
}

int main(void) {
	if (test_rozrodu() != EXIT_SUCCESS) return EXIT_FAILURE;
	return test_kolejki();
}

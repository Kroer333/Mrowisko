#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include "kolejki.h"

int main(void) {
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

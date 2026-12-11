#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>

#include "semafory.h"
#include "procesy.h"

int utworz_robotnice(int M, int id_pamieci) {
	int utworzone = 0;
	char pamiec[16];
	snprintf(pamiec, sizeof(pamiec), "%d", id_pamieci);
	fflush(stdout);
	for (int i = 0; i < M; i++) {
		char identyfikator[16];
		snprintf(identyfikator, sizeof(identyfikator), "%d", i + 1);
		pid_t pid = fork();
		if (pid == -1) {
			perror("fork");
			break;
		}
		if (pid == 0) {
			execl("./bin/mrowka", "mrowka", identyfikator,
				"--pamiec", pamiec, (char *)NULL);
			perror("execl");
			_exit(EXIT_FAILURE);
		}
		utworzone++;
	}
	return utworzone;
}

pid_t utworz_krolowa(int id_pamieci) {
	char pamiec[16];
	snprintf(pamiec, sizeof(pamiec), "%d", id_pamieci);
	fflush(stdout);
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		execl("./bin/krolowa", "krolowa", pamiec, (char *)NULL);
		perror("execl");
		_exit(EXIT_FAILURE);
	}
	return pid;
}

static int aktualizuj_populacje(StanMrowiska *stan, int liczba) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	stan->liczba_robotnic = liczba;
	stan->start_robotnic_zakonczony = 1;
	return odblokuj_stan(id);
}

int oczekuj_na_procesy(int utworzone, pid_t krolowa, StanMrowiska *stan, int tryb_szczegolowy) {
	int wynik = EXIT_SUCCESS;
	int koniec_krolowej = 0;
	int id_semaforow = stan->id_semaforow;

	if (aktualizuj_populacje(stan, utworzone) == -1) {
		wynik = EXIT_FAILURE;
	}
	while (utworzone > 0 || krolowa > 0) {
		if (utworzone == 0 && krolowa > 0 && !koniec_krolowej) {
			koniec_krolowej = 1;
			if (zakoncz_krolowa(id_semaforow) == -1) {
				wynik = EXIT_FAILURE;
				if (kill(krolowa, SIGTERM) == -1 && errno != ESRCH) {
					perror("kill");
					return EXIT_FAILURE;
				}
			}
		}
		int status;
		pid_t pid;
		do {
			pid = wait(&status);
		} while (pid == -1 && errno == EINTR);
		if (pid == -1) {
			perror("wait");
			return EXIT_FAILURE;
		}
		const char *nazwa = pid == krolowa ? "Krolowa" : "Mrowka";
		if (pid == krolowa) {
			krolowa = 0;
		} else {
			utworzone--;
			if (aktualizuj_populacje(stan, utworzone) == -1) {
				wynik = EXIT_FAILURE;
			}
		}
		if (WIFEXITED(status)) {
			int kod = WEXITSTATUS(status);
			if (kod != EXIT_SUCCESS) {
				fprintf(stderr, "[MAIN] %s %d zakonczyla prace z kodem %d.\n", nazwa, (int)pid, kod);
				wynik = EXIT_FAILURE;
			} else if (tryb_szczegolowy) {
				printf("[MAIN] %s %d zakonczyla prace z kodem %d.\n", nazwa, (int)pid, kod);
			}
		} else if (WIFSIGNALED(status)) {
			fprintf(stderr, "[MAIN] %s %d zostala zakonczona sygnalem %d.\n", nazwa, (int)pid, WTERMSIG(status));
			wynik = EXIT_FAILURE;
		}
	}
	return wynik;
}

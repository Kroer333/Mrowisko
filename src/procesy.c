#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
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

int oczekuj_na_robotnice(int utworzone, int tryb_szczegolowy) {
	int wynik = EXIT_SUCCESS;
	for (int i = 0; i < utworzone; i++) {
		int status;
		pid_t pid;
		do {
			pid = wait(&status);
		} while (pid == -1 && errno == EINTR);
		if (pid == -1) {
			perror("wait");
			return EXIT_FAILURE;
		}
		if (WIFEXITED(status)) {
			int kod = WEXITSTATUS(status);
			if (kod != EXIT_SUCCESS) {
				fprintf(stderr, "[MAIN] Mrowka %d zakonczyla prace z kodem %d.\n", (int)pid, kod);
				wynik = EXIT_FAILURE;
			} else if (tryb_szczegolowy) {
				printf("[MAIN] Mrowka %d zakonczyla prace z kodem %d.\n", (int)pid, kod);
			}
		} else if (WIFSIGNALED(status)) {
			fprintf(stderr, "[MAIN] Mrowka %d zostala zakonczona sygnalem %d.\n", (int)pid, WTERMSIG(status));
			wynik = EXIT_FAILURE;
		}
	}
	return wynik;
}

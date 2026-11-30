#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

int main(void) {
	int M = 3;
	int utworzone = 0;
	int wynik = EXIT_SUCCESS;
	printf("[MAIN] Rozpoczeto symulacje. PID: %d\n", (int)getpid());
	fflush(stdout);

	for (int i=0; i < M; i++) {
		pid_t pid = fork();
		if (pid == -1) {
			perror("fork");
			wynik = EXIT_FAILURE;
			break;
		}

		if (pid == 0) {
		execl ("./bin/mrowka", "mrowka", (char *)NULL);
		perror("execl");
		_exit(EXIT_FAILURE);
		}

		utworzone++;
	}

	for (int i=0; i<utworzone; i++) {
		pid_t pid;

		do {
			pid = wait(NULL);
		} while (pid == -1 && errno == EINTR);
		if (pid == -1 ) {
			perror("wait");
			wynik = EXIT_FAILURE;
			break;
		}
	}

	printf("[MAIN] Zakonczono symulacje.\n");
	return wynik;
}


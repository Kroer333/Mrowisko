#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

#define MAKS_LICZBA_MROWEK 100

int wczytaj_liczbe(const char *tekst, int *wartosc) {
	char *koniec;
	errno = 0;
	long liczba = strtol(tekst, &koniec, 10);

	if (errno !=0 || koniec == tekst || *koniec !='\0') {
		return -1;
	}

	if (liczba < 1 || liczba > MAKS_LICZBA_MROWEK) {
        	return -1;
    	}

	*wartosc = (int)liczba;
	return 0;
}


int main(int argc, char *argv[]) {
    	int M = 3;
    	int utworzone = 0;
    	int wynik = EXIT_SUCCESS;

    	if (argc > 2) {
        	fprintf(stderr, "Uzycie: %s [M]\n", argv[0]);
        	return EXIT_FAILURE;
    	}
    	if (argc == 2) {
        	if (wczytaj_liczbe(argv[1], &M) == -1) {
            		fprintf(stderr, "Niepoprawna liczba robotnic.\n");
            		return EXIT_FAILURE;
        	}
    	}
    	printf("[MAIN] Poczatkowa liczba robotnic: %d\n", M);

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

	//oczekiwanie na zakonczenie robotnic
	for (int i=0; i<utworzone; i++) {
		int status;
		pid_t pid;
		do {
			pid = wait(&status);
		} while (pid == -1 && errno == EINTR);

		if (pid == -1) {
			perror("wait");
			wynik = EXIT_FAILURE;
			break;
		}

		if (WIFEXITED(status)) {
			int kod = WEXITSTATUS(status);
			printf("[MAIN] Mrowka %d zakonczyla prace z kodem %d.\n",
			(int)pid, kod);

			if (kod != EXIT_SUCCESS) {
				wynik = EXIT_FAILURE;
			}
		} else if (WIFSIGNALED(status)) {
			printf("[MAIN] Mrowka %d zostala zakonczona sygnalem %d.\n",
               		(int)pid, WTERMSIG(status));
			wynik = EXIT_FAILURE;
		}
	}

	printf("[MAIN] Zakonczono symulacje.\n");
	return wynik;
}


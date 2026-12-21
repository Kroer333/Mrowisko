#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>

#include "parametry.h"
#include "stan.h"

static int generuj_zdarzenia(pid_t pid) {
	if (getppid() != pid) {
		fprintf(stderr, "[PRZYRODA] Tryb auto wymaga uruchomienia przez proces macierzysty.\n");
		return EXIT_FAILURE;
	}
	sigset_t maska;
	if (sigemptyset(&maska) == -1 || sigaddset(&maska, SIGTERM) == -1 || sigprocmask(SIG_UNBLOCK, &maska, NULL) == -1) {
		perror("sigprocmask");
		return EXIT_FAILURE;
	}
	struct sigaction akcja = {0};
	akcja.sa_handler = SIG_DFL;
	if (sigemptyset(&akcja.sa_mask) == -1 || sigaction(SIGTERM, &akcja, NULL) == -1) {
		perror("sigaction");
		return EXIT_FAILURE;
	}
	srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
	while (getppid() == pid) {
		int czas_ms = 5000 + rand() % 5001;
		struct timespec czas = {czas_ms / 1000, (czas_ms % 1000) * 1000000L};
		while (nanosleep(&czas, &czas) == -1) {
			if (errno == EINTR) continue;
			perror("nanosleep");
			return EXIT_FAILURE;
		}
		if (getppid() != pid) {
			break;
		}
		int zdarzenie = rand() % (2 + LICZBA_SZYBOW);
		int wynik;
		if (zdarzenie == 0) {
			wynik = kill(pid, SIGUSR1);
		} else if (zdarzenie == 1) {
			wynik = kill(pid, SIGUSR2);
		} else {
			union sigval argument = {.sival_int = zdarzenie - 1};
			wynik = sigqueue(pid, SIGRTMIN, argument);
		}
		if (wynik == -1) {
			if (errno == ESRCH && getppid() != pid) {
				break;
			}
			perror(zdarzenie < 2 ? "kill" : "sigqueue");
			return EXIT_FAILURE;
		}
	}
	return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
	if (argc < 3 || argc > 4) {
		fprintf(stderr, "Uzycie: %s PID rozbudowa|redukcja|zamknij|auto [NUMER]\n", argv[0]);
		return EXIT_FAILURE;
	}
	int pid;
	if (wczytaj_liczbe(argv[1], &pid) == -1 || pid <= 1) {
		fprintf(stderr, "[PRZYRODA] Niepoprawny PID.\n");
		return EXIT_FAILURE;
	}
	if (strcmp(argv[2], "auto") == 0 && argc == 3) {
		return generuj_zdarzenia((pid_t)pid);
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

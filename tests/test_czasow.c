#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/sem.h>
#include <sys/wait.h>

#include "semafory.h"

static int sprawdz_limit(int id, int (*oczekuj)(int, int), int argument, int czas_ms, const char *nazwa) {
	struct timespec poczatek, koniec;
	if (clock_gettime(CLOCK_MONOTONIC, &poczatek) == -1) {
		perror("clock_gettime");
		return -1;
	}
	int wynik = oczekuj(id, argument);
	if (clock_gettime(CLOCK_MONOTONIC, &koniec) == -1) {
		perror("clock_gettime");
		return -1;
	}
	long long zmierzony = (koniec.tv_sec - poczatek.tv_sec) * 1000LL + (koniec.tv_nsec - poczatek.tv_nsec) / 1000000LL;
	if (wynik != 1 || zmierzony < czas_ms - 20 || zmierzony > czas_ms + 1500) {
		fprintf(stderr, "[TEST] %s: oczekiwano %d ms, zmierzono %lld ms, wynik: %d.\n", nazwa, czas_ms, zmierzony, wynik);
		return -1;
	}
	int wartosc = semctl(id, 0, GETVAL);
	if (wartosc == -1) {
		perror("semctl");
		return -1;
	}
	if (wartosc != 1) {
		fprintf(stderr, "[TEST] Pozostala blokada semafora.\n");
		return -1;
	}
	printf("[TEST] %s: %lld ms, OK\n", nazwa, zmierzony);
	return 0;
}

static int test_czasow(int id) {
	if (ustaw_blokade_wejscia(id, 1) == -1 || ustaw_blokade_ewakuacji(id, 1) == -1) return -1;
	if (sprawdz_limit(id, zablokuj_stan_gdy_ewakuacja, 350, 350, "Di 350 ms") == -1) return -1;
	if (sprawdz_limit(id, zablokuj_stan_gdy_ewakuacja, 1250, 1250, "Di 1250 ms") == -1) return -1;
	if (sprawdz_limit(id, zablokuj_stan_gdy_wolne, 1, 1000, "Tc 1 s") == -1) return -1;
	return sprawdz_limit(id, oczekuj_na_koniec_krolowej, 1, 1000, "Tink 1 s");
}

int main(void) {
	int id;
	if (utworz_semafory(&id) == -1) return EXIT_FAILURE;
	int wynik = EXIT_FAILURE;
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
	} else if (pid == 0) {
		alarm(12);
		int kod = test_czasow(id);
		fflush(stdout);
		_exit(kod == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
	} else {
		int status;
		pid_t odebrany;
		do {
			odebrany = waitpid(pid, &status, 0);
		} while (odebrany == -1 && errno == EINTR);
		if (odebrany == -1) perror("waitpid");
		else if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS) wynik = EXIT_SUCCESS;
	}
	if (usun_semafory(id) == -1) wynik = EXIT_FAILURE;
	if (wynik != EXIT_SUCCESS) fprintf(stderr, "[TEST] Test czasow niezaliczony.\n");
	return wynik;
}

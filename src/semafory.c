#define _GNU_SOURCE
#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <time.h>

#include "semafory.h"

#ifdef _SEM_SEMUN_UNDEFINED
union semun {
	int val;
	struct semid_ds *buf;
	unsigned short *array;
	struct seminfo *__buf;
};
#endif

int utworz_semafory(int *id) {
	*id = semget(IPC_PRIVATE, 6, IPC_CREAT | 0600);
	if (*id == -1) {
		perror("semget");
		return -1;
	}
	union semun argument;
	argument.val = 1;
		if (semctl(*id, 0, SETVAL, argument) == -1 || semctl(*id, 1, SETVAL, (union semun){.val = 0}) == -1 || semctl(*id, 2, SETVAL, (union semun){.val = 0}) == -1 || semctl(*id, 3, SETVAL, (union semun){.val = 0}) == -1 || semctl(*id, 4, SETVAL, argument) == -1 || semctl(*id, 5, SETVAL, (union semun){.val = 1}) == -1) {
		perror("semctl");

		if (semctl(*id, 0, IPC_RMID) == -1) {
			perror("semctl");
		}
		return -1;
	}
	return 0;
}

int usun_semafory(int id) {
	if (semctl(id, 0, IPC_RMID) == -1) {
		perror("semctl");
		return -1;
	}
	return 0;
}

static int wykonaj_operacje(int id, short operacja) {
	struct sembuf bufor = {
		.sem_num = 0,
		.sem_op = operacja,
		.sem_flg = SEM_UNDO
	};
	int wynik;
	do {
		wynik = semop(id, &bufor, 1);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		perror("semop");
		return -1;
	}
	return 0;
}

int zablokuj_stan(int id) {
	return wykonaj_operacje(id, -1);
}

int odblokuj_stan(int id) {
	return wykonaj_operacje(id, 1);
}

static int oczekuj_z_limitem(int id, struct sembuf *operacje, size_t liczba, long long czas_ms) {
	struct timespec koniec;
	struct timespec teraz;
	struct timespec pozostalo;
	if (clock_gettime(CLOCK_MONOTONIC, &koniec) == -1) {
		perror("clock_gettime");
		return -1;
	}
	koniec.tv_sec += czas_ms / 1000;
	koniec.tv_nsec += (czas_ms % 1000) * 1000000L;
	if (koniec.tv_nsec >= 1000000000L) {
		koniec.tv_sec++;
		koniec.tv_nsec -= 1000000000L;
	}
	while (1) {
		if (clock_gettime(CLOCK_MONOTONIC, &teraz) == -1) {
			perror("clock_gettime");
			return -1;
		}
		pozostalo.tv_sec = koniec.tv_sec - teraz.tv_sec;
		pozostalo.tv_nsec = koniec.tv_nsec - teraz.tv_nsec;
		if (pozostalo.tv_nsec < 0) {
			pozostalo.tv_sec--;
			pozostalo.tv_nsec += 1000000000L;
		}
		if (pozostalo.tv_sec < 0 || (pozostalo.tv_sec == 0 && pozostalo.tv_nsec == 0)) {
			return 1;
		}
		if (semtimedop(id, operacje, liczba, &pozostalo) == 0) {
			return 0;
		}
		if (errno == EAGAIN) {
			return 1;
		}
		if (errno != EINTR) {
			perror("semtimedop");
			return -1;
		}
	}
}

int zablokuj_stan_gdy_wolne(int id, int Tc) {
	struct sembuf operacje[3] = {
		{.sem_num = 1, .sem_op = 0, .sem_flg = 0},
		{.sem_num = 2, .sem_op = 0, .sem_flg = 0},
		{.sem_num = 0, .sem_op = -1, .sem_flg = SEM_UNDO}
	};
	return oczekuj_z_limitem(id, operacje, 3, 1000LL * Tc);
}

int ustaw_blokade_wejscia(int id, int wartosc) {
	union semun argument;
	argument.val = wartosc;
	if (semctl(id, 1, SETVAL, argument) == -1) {
		perror("semctl");
		return -1;
	}
	return 0;
}

int zablokuj_stan_gdy_wyjscie(int id) {
	struct sembuf operacje[2] = {
		{.sem_num = 3, .sem_op = 0, .sem_flg = 0},
		{.sem_num = 0, .sem_op = -1, .sem_flg = SEM_UNDO}
	};
	int wynik;
	do {
		wynik = semop(id, operacje, 2);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		perror("semop");
		return -1;
	}
	return 0;
}

int ustaw_blokady_szybow(int id, int wejscie, int wyjscie) {
	union semun argument;
	argument.val = wejscie;
	if (semctl(id, 2, SETVAL, argument) == -1) {
		perror("semctl");
		return -1;
	}
	argument.val = wyjscie;
	if (semctl(id, 3, SETVAL, argument) == -1) {
		perror("semctl");
		return -1;
	}
	return 0;
}

int oczekuj_na_koniec_krolowej(int id, int Tink) {
	struct sembuf operacja = {.sem_num = 4, .sem_op = 0, .sem_flg = 0};
	return oczekuj_z_limitem(id, &operacja, 1, 1000LL * Tink);
}

int zakoncz_krolowa(int id) {
	union semun argument;
	argument.val = 0;
	if (semctl(id, 4, SETVAL, argument) == -1) {
		perror("semctl");
		return -1;
	}
	return 0;
}

int ustaw_blokade_ewakuacji(int id, int wartosc) {
	union semun argument;
	argument.val = wartosc;
	if (semctl(id, 5, SETVAL, argument) == -1) {
		perror("semctl");
		return -1;
	}
	return 0;
}

int zablokuj_stan_gdy_ewakuacja(int id, int Di_ms) {
	struct sembuf operacje[2] = {
		{.sem_num = 5, .sem_op = 0, .sem_flg = 0},
		{.sem_num = 0, .sem_op = -1, .sem_flg = SEM_UNDO}
	};
	return oczekuj_z_limitem(id, operacje, 2, Di_ms);
}

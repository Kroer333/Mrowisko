#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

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
	*id = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);
	if (*id == -1) {
		perror("semget");
		return -1;
	}
	union semun argument;
	argument.val = 1;
	if (semctl(*id, 0, SETVAL, argument) == -1) {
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

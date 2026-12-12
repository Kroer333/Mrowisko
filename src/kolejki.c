#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#include "kolejki.h"

int utworz_kolejke(int *id) {
	*id = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
	if (*id == -1) {
		perror("msgget");
		return -1;
	}
	return 0;
}

int wyslij_zadanie_rozrodu(int id) {
	KomunikatRozrodu komunikat = {
		.typ = KOMUNIKAT_ROZRODU,
		.liczba = 1
	};
	int wynik;
	do {
		wynik = msgsnd(id, &komunikat, sizeof(komunikat.liczba), IPC_NOWAIT);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		if (errno == EAGAIN) {
			return 1;
		}
		perror("msgsnd");
		return -1;
	}
	return 0;
}

int odbierz_zadanie_rozrodu(int id) {
	KomunikatRozrodu komunikat;
	ssize_t wynik;
	do {
		wynik = msgrcv(id, &komunikat, sizeof(komunikat.liczba), KOMUNIKAT_ROZRODU, IPC_NOWAIT);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		if (errno == ENOMSG) {
			return 1;
		}
		perror("msgrcv");
		return -1;
	}
	if (wynik != sizeof(komunikat.liczba) || komunikat.liczba != 1) {
		fprintf(stderr, "[KOLEJKA] Niepoprawny komunikat rozrodu.\n");
		return -1;
	}
	return 0;
}

int usun_kolejke(int id) {
	if (msgctl(id, IPC_RMID, NULL) == -1) {
		perror("msgctl");
		return -1;
	}
	return 0;
}

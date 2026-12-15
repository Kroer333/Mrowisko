#include <stdio.h>
#include "rejestr.h"

StanRobotnicy *znajdz_wolne_miejsce(StanMrowiska *stan) {
	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		if (stan->robotnice[i].pid == 0) {
			return &stan->robotnice[i];
		}
	}
	return NULL;
}

StanRobotnicy *znajdz_robotnice(StanMrowiska *stan, pid_t pid) {
	if (pid <= 0) {
		return NULL;
	}
	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		if (stan->robotnice[i].pid == pid) {
			return &stan->robotnice[i];
		}
	}
	return NULL;
}

int policz_zarejestrowane_robotnice(const StanMrowiska *stan) {
	int liczba = 0;
	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		if (stan->robotnice[i].pid > 0) {
			liczba++;
		}
	}
	return liczba;
}

int wyrejestruj_robotnice(StanMrowiska *stan, pid_t pid) {
	StanRobotnicy *robotnica = znajdz_robotnice(stan, pid);
	if (robotnica == NULL) {
		fprintf(stderr, "[REJESTR] Nie znaleziono robotnicy o PID %d.\n", (int)pid);
		return -1;
	}
	*robotnica = (StanRobotnicy){0};
	return 0;
}

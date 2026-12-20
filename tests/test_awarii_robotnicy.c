#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <limits.h>

#include "pamiec.h"
#include "semafory.h"
#include "stan.h"

static int wczytaj_id(const char *tekst, int *id) {
	char *koniec;
	errno = 0;
	long liczba = strtol(tekst, &koniec, 10);
	if (errno != 0 || koniec == tekst || *koniec != '\0' || liczba < 0 || liczba > INT_MAX) {
		return -1;
	}
	*id = (int)liczba;
	return 0;
}

int main(int argc, char *argv[]) {
	int id_pamieci, grupa;
	if (argc != 3 || wczytaj_id(argv[1], &id_pamieci) == -1 || wczytaj_id(argv[2], &grupa) == -1 || grupa <= 1) {
		return EXIT_FAILURE;
	}

	StanMrowiska *stan;
	if (dolacz_pamiec(id_pamieci, &stan) == -1) return EXIT_FAILURE;
	pid_t ofiara = 0;
	int id = stan->id_semaforow;
	for (int i = 0; i < 15 && ofiara == 0; i++) {
		if (zablokuj_stan(id) == -1) {
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}
		for (int j = 0; j < stan->liczba_miejsc_robotnic; j++) {
			StanRobotnicy *robotnica = &stan->robotnice[j];
			if (robotnica->pid <= 1 || robotnica->etap != ROBOTNICA_SPICHLERZ) continue;
			if (getpgid(robotnica->pid) != grupa) continue;
			if (kill(robotnica->pid, SIGKILL) == 0) {
				ofiara = robotnica->pid;
				break;
			}
		}
		if (odblokuj_stan(id) == -1) {
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}
		if (ofiara == 0) sleep(1);
	}
	if (odlacz_pamiec(stan) == -1 || ofiara == 0) return EXIT_FAILURE;
	printf("%d\n", (int)ofiara);
	return EXIT_SUCCESS;
}

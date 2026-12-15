#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/sem.h>

#include "pamiec.h"
#include "semafory.h"
#include "spichlerz.h"
#include "szyby.h"

static int oczekuj_na_test(void) {
	int status;
	pid_t pid;
	do {
		pid = wait(&status);
	} while (pid == -1 && errno == EINTR);
	if (pid == -1) {
		perror("wait");
		return -1;
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS ? 0 : -1;
}

static int wykonaj_cykl_testowy(StanMrowiska *stan) {
	int numer;
	int przepustowosc;
	int liczba = wejdz_do_spichlerza(stan, 8, &numer, NULL);
	if (liczba <= 0 || liczba > stan->K_aktualne || numer != 0) {
		return -1;
	}
	if (zwolnij_szyb(stan, numer, SZYB_DO_WNETRZA, &przepustowosc, NULL) == -1) {
		return -1;
	}
	numer = zajmij_szyb_wyjsciowy(stan, NULL);
	if (numer != 0) {
		return -1;
	}
	if (zwolnij_szyb(stan, numer, SZYB_NA_POWIERZCHNIE, &przepustowosc, NULL) == -1) {
		return -1;
	}
	return opusc_spichlerz(stan, NULL) >= 0 ? 0 : -1;
}

static int test_timeout(StanMrowiska *stan) {
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		alarm(12);
		int numer;
		int wynik = wejdz_do_spichlerza(stan, 2, &numer, NULL);
		_exit(wynik == SPICHLERZ_PRZEKROCZONO_CZAS ? EXIT_SUCCESS : EXIT_FAILURE);
	}
	return oczekuj_na_test();
}

static int test_odblokowania(StanMrowiska *stan) {
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		alarm(12);
		_exit(wykonaj_cykl_testowy(stan) == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
	}
	int oczekuje = 0;
	for (int i = 0; i < 4; i++) {
		int liczba = semctl(stan->id_semaforow, 2, GETZCNT);
		if (liczba == -1) {
			perror("semctl");
			break;
		}
		if (liczba > 0) {
			oczekuje = 1;
			break;
		}
		sleep(1);
	}
	int wynik = -1;
	int przepustowosc;
	if (oczekuje && zwolnij_szyb(stan, 0, SZYB_NA_POWIERZCHNIE, &przepustowosc, NULL) == 0) {
		if (opusc_spichlerz(stan, NULL) >= 0) {
			wynik = 0;
		}
	}
	if (oczekuj_na_test() == -1) {
		wynik = -1;
	}
	return wynik;
}

int main(void) {
	StanMrowiska *stan;
	int id_pamieci;
	int wynik = EXIT_FAILURE;
	if (utworz_pamiec(&id_pamieci, &stan, 5, 2) == -1) {
		return EXIT_FAILURE;
	}
	if (utworz_semafory(&stan->id_semaforow) == -1) {
		zwolnij_pamiec(id_pamieci, stan);
		return EXIT_FAILURE;
	}
	stan->szyby[1].otwarty = 0;
	stan->szyby[2].otwarty = 0;
	stan->liczba_w_spichlerzu = 1;

	if (wejdz_do_szybu(&stan->szyby[0], SZYB_NA_POWIERZCHNIE) == 0 && odswiez_blokady_szybow(stan) == 0) {
		if (test_timeout(stan) == 0 && stan->liczba_w_spichlerzu == 1 && stan->szyby[0].liczba_w_szybie == 1) {
			printf("[TEST] Blokowanie wejscia i timeout Tc: OK\n");
			if (test_odblokowania(stan) == 0) {
				printf("[TEST] Odblokowanie oczekujacego procesu: OK\n");
				if (stan->liczba_w_spichlerzu == 0 && stan->oczekujace_na_wyjscie == 0 && stan->szyby[0].liczba_w_szybie == 0 && stan->szyby[0].kierunek == SZYB_BEZ_KIERUNKU) {
					printf("[TEST] Koncowy stan zasobow: OK\n");
					wynik = EXIT_SUCCESS;
				}
			}
		}
	}
	if (usun_semafory(stan->id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (wynik != EXIT_SUCCESS) {
		fprintf(stderr, "[TEST] Test wspolbieznosci niezaliczony.\n");
	}
	return wynik;
}

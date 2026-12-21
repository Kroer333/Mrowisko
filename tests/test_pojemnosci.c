#include <stdio.h>
#include <stdlib.h>
#include <sys/sem.h>

#include "spichlerz.h"
#include "semafory.h"

static int sprawdz_stan(StanMrowiska *stan, int pojemnosc, int zajetosc, int blokada) {
	int wartosc = semctl(stan->id_semaforow, 1, GETVAL);
	if (wartosc == -1) {
		perror("semctl");
		return -1;
	}
	if (stan->K_aktualne != pojemnosc || stan->liczba_w_spichlerzu != zajetosc || wartosc != blokada) {
		return -1;
	}
	return 0;
}

static int test_rozbudowy(StanMrowiska *stan) {
	int przed, po;
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 2 || po != 4 || sprawdz_stan(stan, 4, 2, 0) == -1) {
		return -1;
	}
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 4 || po != 4 || sprawdz_stan(stan, 4, 2, 0) == -1) {
		return -1;
	}
	return 0;
}

static int test_redukcji(StanMrowiska *stan) {
	int przed, po;
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 4 || po != 2 || sprawdz_stan(stan, 2, 2, 1) == -1) {
		return -1;
	}
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 2 || po != 1 || sprawdz_stan(stan, 1, 2, 1) == -1) {
		return -1;
	}
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 1 || po != 1 || sprawdz_stan(stan, 1, 2, 1) == -1) {
		return -1;
	}
	if (opusc_spichlerz(stan, NULL) != 1 || sprawdz_stan(stan, 1, 1, 1) == -1) {
		return -1;
	}
	if (opusc_spichlerz(stan, NULL) != 0 || sprawdz_stan(stan, 1, 0, 0) == -1) {
		return -1;
	}
	return 0;
}

static int test_odbudowy(StanMrowiska *stan) {
	int przed, po;
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 1 || po != 2 || sprawdz_stan(stan, 2, 0, 0) == -1) {
		return -1;
	}
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 2 || po != 4 || sprawdz_stan(stan, 4, 0, 0) == -1) {
		return -1;
	}
	return 0;
}

int main(void) {
	StanMrowiska stan = {0};
	stan.K_poczatkowe = 2;
	stan.K_aktualne = 2;
	stan.liczba_w_spichlerzu = 2;
	int wynik = EXIT_FAILURE;
	if (utworz_semafory(&stan.id_semaforow) == -1) {
		return EXIT_FAILURE;
	}
	if (ustaw_blokade_wejscia(stan.id_semaforow, 1) == 0 && test_rozbudowy(&stan) == 0) {
		printf("[TEST] Rozbudowa mrowiska dziala poprawnie.\n");
		if (test_redukcji(&stan) == 0) {
			printf("[TEST] Redukcja pojemnosci dziala poprawnie.\n");
			if (test_odbudowy(&stan) == 0) {
				printf("[TEST] Odbudowa mrowiska dziala poprawnie.\n");
				wynik = EXIT_SUCCESS;
			}
		}
	}
	if (usun_semafory(stan.id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}


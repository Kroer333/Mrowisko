#include <stdio.h>
#include <stdlib.h>

#include "pamiec.h"
#include "rejestr.h"

static int test_rejestru(StanMrowiska *stan) {
	if (stan->liczba_miejsc_robotnic != 5 || policz_zarejestrowane_robotnice(stan) != 0) {
		return -1;
	}
	for (int i = 0; i < 5; i++) {
		StanRobotnicy *robotnica = znajdz_wolne_miejsce(stan);
		if (robotnica == NULL) {
			return -1;
		}
		robotnica->pid = 100 + i;
		robotnica->identyfikator = i + 1;
	}
	if (znajdz_wolne_miejsce(stan) != NULL || policz_zarejestrowane_robotnice(stan) != 5) {
		return -1;
	}
	printf("[TEST] Zapelnienie rejestru robotnic: OK\n");

	StanRobotnicy *robotnica = znajdz_robotnice(stan, 102);
	if (robotnica == NULL || robotnica->identyfikator != 3) {
		return -1;
	}
	if (wyrejestruj_robotnice(stan, 102) == -1 || znajdz_robotnice(stan, 102) != NULL) {
		return -1;
	}
	if (policz_zarejestrowane_robotnice(stan) != 4) {
		return -1;
	}
	printf("[TEST] Wyszukiwanie i usuwanie robotnic: OK\n");

	StanRobotnicy *wolne = znajdz_wolne_miejsce(stan);
	if (wolne != robotnica) {
		return -1;
	}
	wolne->pid = 200;
	wolne->identyfikator = 6;
	if (policz_zarejestrowane_robotnice(stan) != 5 || znajdz_robotnice(stan, 200) != wolne) {
		return -1;
	}
	printf("[TEST] Ponowne wykorzystanie miejsca: OK\n");
	return 0;
}

int main(void) {
	StanMrowiska *stan;
	int id_pamieci;
	int wynik = EXIT_FAILURE;
	if (utworz_pamiec(&id_pamieci, &stan, 5, 2) == -1) {
		return EXIT_FAILURE;
	}
	if (test_rejestru(stan) == 0) {
		wynik = EXIT_SUCCESS;
	} else {
		fprintf(stderr, "[TEST] Test rejestru niezaliczony.\n");
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}

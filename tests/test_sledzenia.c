#include <stdio.h>
#include <stdlib.h>

#include "pamiec.h"
#include "semafory.h"
#include "spichlerz.h"
#include "szyby.h"

static int test_sledzenia(StanMrowiska *stan) {
	StanRobotnicy *robotnica = &stan->robotnice[0];
	robotnica->pid = 100;
	robotnica->identyfikator = 1;
	int numer, przepustowosc;

	if (robotnica->etap != ROBOTNICA_POWIERZCHNIA) {
		return -1;
	}
	if (wejdz_do_spichlerza(stan, 1, &numer, robotnica) != 1 || robotnica->etap != ROBOTNICA_SZYB_WEJSCIOWY + numer) {
		return -1;
	}
	printf("[TEST] Sledzenie rezerwacji wejscia: OK\n");

	if (zwolnij_szyb(stan, numer, SZYB_DO_WNETRZA, &przepustowosc, robotnica) == -1 || robotnica->etap != ROBOTNICA_SPICHLERZ) {
		return -1;
	}
	if (oczekuj_na_wyladunek(stan, 0, robotnica) != 0 || robotnica->etap != ROBOTNICA_WYCHODZI) {
		return -1;
	}
	printf("[TEST] Sledzenie pobytu w spichlerzu: OK\n");

	numer = zajmij_szyb_wyjsciowy(stan, robotnica);
	if (numer < 0 || robotnica->etap != ROBOTNICA_SZYB_WYJSCIOWY + numer) {
		return -1;
	}
	if (zwolnij_szyb(stan, numer, SZYB_NA_POWIERZCHNIE, &przepustowosc, robotnica) == -1 || robotnica->etap != ROBOTNICA_WYCHODZI) {
		return -1;
	}
	if (opusc_spichlerz_po_wyjsciu(stan, robotnica) != 0 || robotnica->etap != ROBOTNICA_POWIERZCHNIA) {
		return -1;
	}
	printf("[TEST] Sledzenie zwalniania zasobow: OK\n");

	if (stan->liczba_w_spichlerzu != 0 || stan->liczba_wychodzacych != 0 || stan->oczekujace_na_wyjscie != 0) {
		return -1;
	}
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		if (stan->szyby[i].liczba_w_szybie != 0) {
			return -1;
		}
	}
	return 0;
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
	if (test_sledzenia(stan) == 0) {
		wynik = EXIT_SUCCESS;
	} else {
		fprintf(stderr, "[TEST] Test sledzenia zasobow niezaliczony.\n");
	}
	if (usun_semafory(stan->id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}

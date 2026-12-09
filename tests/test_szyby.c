#include <stdio.h>
#include <stdlib.h>
#include "szyby.h"

int main(void) {
	StanSzybu szyb = {
		.otwarty = 1,
		.przepustowosc = POCZATKOWA_PRZEPUSTOWOSC_SZYBU,
		.liczba_w_szybie = 0,
		.kierunek = SZYB_BEZ_KIERUNKU
	};
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 0 || szyb.kierunek != SZYB_DO_WNETRZA || szyb.liczba_w_szybie != 1) {
		return EXIT_FAILURE;
	}
	if (wejdz_do_szybu(&szyb, SZYB_NA_POWIERZCHNIE) != 1 || szyb.liczba_w_szybie != 1) {
		return EXIT_FAILURE;
	}
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 0 || szyb.liczba_w_szybie != 2) {
		return EXIT_FAILURE;
	}
	if (opusc_szyb(&szyb, SZYB_DO_WNETRZA) != 0 || szyb.kierunek != SZYB_DO_WNETRZA || szyb.liczba_w_szybie != 1) {
		return EXIT_FAILURE;
	}
	if (opusc_szyb(&szyb, SZYB_DO_WNETRZA) != 0 || szyb.kierunek != SZYB_BEZ_KIERUNKU || szyb.liczba_w_szybie != 0) {
		return EXIT_FAILURE;
	}
	if (wejdz_do_szybu(&szyb, SZYB_NA_POWIERZCHNIE) != 0 || szyb.kierunek != SZYB_NA_POWIERZCHNIE) {
		return EXIT_FAILURE;
	}
	szyb.otwarty = 0;
	if (wejdz_do_szybu(&szyb, SZYB_NA_POWIERZCHNIE) != 1) {
		return EXIT_FAILURE;
	}
	if (opusc_szyb(&szyb, SZYB_NA_POWIERZCHNIE) != 0 || szyb.liczba_w_szybie != 0) {
		return EXIT_FAILURE;
	}

	printf("[TEST] Kontrola kierunku szybu dziala poprawnie.\n");
	return EXIT_SUCCESS;
}

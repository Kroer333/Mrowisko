#include <stdio.h>
#include <stdlib.h>

#include "szyby.h"

static int test_przepustowosci(void) {
	StanSzybu szyb = {
		.otwarty = 1,
		.przepustowosc = 2,
		.liczba_w_szybie = 0,
		.kierunek = SZYB_BEZ_KIERUNKU
	};
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 1 || szyb.liczba_w_szybie != 2) {
		return -1;
	}

	szyb.przepustowosc = 1;
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 1) {
		return -1;
	}
	if (opusc_szyb(&szyb, SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&szyb, SZYB_DO_WNETRZA) != 1) {
		return -1;
	}
	if (opusc_szyb(&szyb, SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&szyb, SZYB_NA_POWIERZCHNIE) != 0) {
		return -1;
	}
	if (opusc_szyb(&szyb, SZYB_NA_POWIERZCHNIE) != 0 || szyb.liczba_w_szybie != 0) {
		return -1;
	}
	return 0;
}

static int test_arbitrazu(void) {
	StanMrowiska stan = {0};
	int numer;

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		stan.szyby[i].otwarty = 1;
		stan.szyby[i].przepustowosc = 2;
		stan.szyby[i].kierunek = SZYB_BEZ_KIERUNKU;
	}
	if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 0 || numer != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&stan.szyby[0], SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 0 || numer != 1) {
		return -1;
	}
	if (wejdz_do_szybu(&stan.szyby[0], SZYB_DO_WNETRZA) != 0) {
		return -1;
	}
	if (wejdz_do_szybu(&stan.szyby[1], SZYB_NA_POWIERZCHNIE) != 0) {
		return -1;
	}
	if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 0 || numer != 2) {
		return -1;
	}
	stan.szyby[2].otwarty = 0;
	if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 1 || numer != -1) {
		return -1;
	}
	if (wybierz_szyb(&stan, SZYB_NA_POWIERZCHNIE, &numer) != 0 || numer != 1) {
		return -1;
	}
	return 0;
}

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

	if (test_przepustowosci() == -1) {
		fprintf(stderr, "[TEST] Blad kontroli przepustowosci.\n");
		return EXIT_FAILURE;
	}
	printf("[TEST] Kontrola przepustowosci szybu dziala poprawnie.\n");

	if (test_arbitrazu() == -1) {
		fprintf(stderr, "[TEST] Blad arbitrazu szybow.\n");
		return EXIT_FAILURE;
	}
	printf("[TEST] Arbitraz szybow dziala poprawnie.\n");

	return EXIT_SUCCESS;
}

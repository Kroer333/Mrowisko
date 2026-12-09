#include <stdio.h>

#include "spichlerz.h"
#include "semafory.h"
#include "szyby.h"

int wejdz_do_spichlerza(StanMrowiska *stan, int Tc, int *numer) {
	int id = stan->id_semaforow;
	int wynik = zablokuj_stan_gdy_wolne(id, Tc);
	if (wynik == 1) {
		return SPICHLERZ_PRZEKROCZONO_CZAS;
	}
	if (wynik == -1) {
		return -1;
	}
	if (stan->liczba_w_spichlerzu >= stan->K_aktualne) {
		fprintf(stderr, "[SPICHLERZ] Niepoprawny stan pojemnosci.\n");
		odblokuj_stan(id);
		return -1;
	}
	if (wybierz_szyb(stan, SZYB_DO_WNETRZA, numer) != 0) {
		odblokuj_stan(id);
		return -1;
	}
	StanSzybu poprzedni = stan->szyby[*numer];
	if (wejdz_do_szybu(&stan->szyby[*numer], SZYB_DO_WNETRZA) != 0) {
		odblokuj_stan(id);
		return -1;
	}
	stan->liczba_w_spichlerzu++;
	int liczba = stan->liczba_w_spichlerzu;
	if (ustaw_blokade_wejscia(id, liczba >= stan->K_aktualne) == -1 ||
		odswiez_blokady_szybow(stan) == -1) {
		stan->liczba_w_spichlerzu--;
		stan->szyby[*numer] = poprzedni;
		ustaw_blokade_wejscia(id, stan->liczba_w_spichlerzu >= stan->K_aktualne);
		odswiez_blokady_szybow(stan);
		odblokuj_stan(id);
		return -1;
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return liczba;
}

int opusc_spichlerz(StanMrowiska *stan) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	if (stan->liczba_w_spichlerzu <= 0) {
		fprintf(stderr, "[SPICHLERZ] Niepoprawna liczba robotnic.\n");
		odblokuj_stan(id);
		return -1;
	}
	int liczba = stan->liczba_w_spichlerzu - 1;
	if (ustaw_blokade_wejscia(id, liczba >= stan->K_aktualne) == -1) {
		odblokuj_stan(id);
		return -1;
	}
	stan->liczba_w_spichlerzu = liczba;
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return liczba;
}

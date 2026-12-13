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

static int ustaw_pojemnosc_spichlerza(StanMrowiska *stan, int nowa) {
	if (ustaw_blokade_wejscia(stan->id_semaforow, stan->liczba_w_spichlerzu >= nowa) == -1) {
		return -1;
	}
	stan->K_aktualne = nowa;
	return 0;
}

int rozbuduj_spichlerz(StanMrowiska *stan, int *przed, int *po) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	*przed = stan->K_aktualne;
	int maksimum = 2 * stan->K_poczatkowe;
	int nowa = *przed < maksimum ? *przed + 1 : *przed;
	int wynik = ustaw_pojemnosc_spichlerza(stan, nowa);
	*po = stan->K_aktualne;
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

int zmniejsz_pojemnosc_spichlerza(StanMrowiska *stan, int *przed, int *po) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	*przed = stan->K_aktualne;
	int nowa = *przed > 1 ? *przed / 2 : 1;
	int wynik = ustaw_pojemnosc_spichlerza(stan, nowa);
	*po = stan->K_aktualne;
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

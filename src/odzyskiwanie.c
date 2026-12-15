#include <stdio.h>

#include "odzyskiwanie.h"
#include "rejestr.h"
#include "spichlerz.h"
#include "szyby.h"

int odtworz_rezerwacje(StanMrowiska *stan) {
	int zajetosc = 0;
	int wychodzace = 0;
	int oczekujace = 0;
	int zajetosc_szybow[LICZBA_SZYBOW] = {0};
	KierunekSzybu kierunki[LICZBA_SZYBOW] = {SZYB_BEZ_KIERUNKU};

	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		const StanRobotnicy *robotnica = &stan->robotnice[i];
		if (robotnica->pid == 0) {
			continue;
		}
		int etap = robotnica->etap;
		if (etap < ROBOTNICA_POWIERZCHNIA || etap >= ROBOTNICA_SZYB_WYJSCIOWY + LICZBA_SZYBOW) {
			fprintf(stderr, "[ODZYSKIWANIE] Niepoprawny etap robotnicy.\n");
			return -1;
		}
		if (etap == ROBOTNICA_POWIERZCHNIA) {
			continue;
		}
		zajetosc++;
		if (etap == ROBOTNICA_WYCHODZI || etap == ROBOTNICA_OCZEKUJE_NA_WYJSCIE || etap >= ROBOTNICA_SZYB_WYJSCIOWY) {
			wychodzace++;
		}
		if (etap == ROBOTNICA_OCZEKUJE_NA_WYJSCIE) {
			oczekujace++;
		}
		if (etap >= ROBOTNICA_SZYB_WEJSCIOWY) {
			KierunekSzybu kierunek = etap >= ROBOTNICA_SZYB_WYJSCIOWY ? SZYB_NA_POWIERZCHNIE : SZYB_DO_WNETRZA;
			int numer = kierunek == SZYB_DO_WNETRZA ? etap - ROBOTNICA_SZYB_WEJSCIOWY : etap - ROBOTNICA_SZYB_WYJSCIOWY;
			if (zajetosc_szybow[numer] > 0 && kierunki[numer] != kierunek) {
				fprintf(stderr, "[ODZYSKIWANIE] Sprzeczne kierunki ruchu w szybie.\n");
				return -1;
			}
			zajetosc_szybow[numer]++;
			kierunki[numer] = kierunek;
		}
	}
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		if (stan->szyby[i].przepustowosc <= 0 || zajetosc_szybow[i] > stan->szyby[i].przepustowosc) {
			fprintf(stderr, "[ODZYSKIWANIE] Niepoprawna przepustowosc szybu.\n");
			return -1;
		}
	}
	stan->liczba_w_spichlerzu = zajetosc;
	stan->liczba_wychodzacych = wychodzace;
	stan->oczekujace_na_wyjscie = oczekujace;

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		stan->szyby[i].liczba_w_szybie = zajetosc_szybow[i];
		stan->szyby[i].kierunek = kierunki[i];
	}
	if (odswiez_blokady_spichlerza(stan) == -1) {
		return -1;
	}
	return odswiez_blokady_szybow(stan);
}

int usun_zakonczona_robotnice(StanMrowiska *stan, pid_t pid, int awaria) {
	StanRobotnicy *robotnica = znajdz_robotnice(stan, pid);
	if (robotnica == NULL) {
		fprintf(stderr, "[ODZYSKIWANIE] Brak robotnicy o PID %d.\n", (int)pid);
		return -1;
	}
	int odzyskiwanie = awaria || robotnica->etap != ROBOTNICA_POWIERZCHNIA;
	if (wyrejestruj_robotnice(stan, pid) == -1) {
		return -1;
	}
	if (!odzyskiwanie) {
		return 0;
	}
	if (odtworz_rezerwacje(stan) == -1) {
		return -1;
	}
	return 1;
}

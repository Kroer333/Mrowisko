#include <stdio.h>

#include "spichlerz.h"
#include "semafory.h"
#include "szyby.h"

static int odswiez_blokade_ewakuacji(StanMrowiska *stan) {
	if (stan->koniec_po_Tk) {
		return ustaw_blokade_ewakuacji(stan->id_semaforow, 0);
	}
	int pozostajace = stan->liczba_w_spichlerzu - stan->liczba_wychodzacych;
	return ustaw_blokade_ewakuacji(stan->id_semaforow, pozostajace <= stan->K_aktualne);
}

int odswiez_blokady_spichlerza(StanMrowiska *stan) {
	if (ustaw_blokade_wejscia(stan->id_semaforow, stan->liczba_w_spichlerzu >= stan->K_aktualne) == -1) {
		return -1;
	}
	return odswiez_blokade_ewakuacji(stan);
}

int wejdz_do_spichlerza(StanMrowiska *stan, int Tc, int *numer, StanRobotnicy *robotnica) {
	int id = stan->id_semaforow;
	int wynik = zablokuj_stan_gdy_wolne(id, Tc);
	if (wynik == 1) {
		return SPICHLERZ_PRZEKROCZONO_CZAS;
	}
	if (wynik == -1) {
		return -1;
	}
	if (robotnica != NULL && robotnica->etap != ROBOTNICA_POWIERZCHNIA) {
		fprintf(stderr, "[SPICHLERZ] Robotnica posiada juz rezerwacje.\n");
		odblokuj_stan(id);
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
	if (odswiez_blokady_spichlerza(stan) == -1 || odswiez_blokady_szybow(stan) == -1) {
		stan->liczba_w_spichlerzu--;
		stan->szyby[*numer] = poprzedni;
		odswiez_blokady_spichlerza(stan);
		odswiez_blokady_szybow(stan);
		odblokuj_stan(id);
		return -1;
	}
	if (robotnica != NULL) {
		robotnica->etap = ROBOTNICA_SZYB_WEJSCIOWY + *numer;
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return liczba;
}

static int zakoncz_pobyt(StanMrowiska *stan, int zgloszone_wyjscie, StanRobotnicy *robotnica) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	int oczekiwany = zgloszone_wyjscie ? ROBOTNICA_WYCHODZI : ROBOTNICA_SPICHLERZ;
	if (robotnica != NULL && robotnica->etap != oczekiwany) {
		fprintf(stderr, "[SPICHLERZ] Niepoprawny etap robotnicy przy zwalnianiu miejsca.\n");
		odblokuj_stan(id);
		return -1;
	}
	if (stan->liczba_w_spichlerzu <= 0 ||
		(zgloszone_wyjscie && stan->liczba_wychodzacych <= 0) ||
		(!zgloszone_wyjscie && stan->liczba_w_spichlerzu <= stan->liczba_wychodzacych)) {
		fprintf(stderr, "[SPICHLERZ] Niepoprawny stan przy opuszczaniu spichlerza.\n");
		odblokuj_stan(id);
		return -1;
	}
	stan->liczba_w_spichlerzu--;
	if (zgloszone_wyjscie) {
		stan->liczba_wychodzacych--;
	}
	int liczba = stan->liczba_w_spichlerzu;
	if (odswiez_blokady_spichlerza(stan) == -1) {
		stan->liczba_w_spichlerzu++;
		if (zgloszone_wyjscie) {
			stan->liczba_wychodzacych++;
		}
		odswiez_blokady_spichlerza(stan);
		odblokuj_stan(id);
		return -1;
	}
	if (robotnica != NULL) {
		robotnica->etap = ROBOTNICA_POWIERZCHNIA;
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return liczba;
}

int opusc_spichlerz(StanMrowiska *stan, StanRobotnicy *robotnica) {
	return zakoncz_pobyt(stan, 0, robotnica);
}

int opusc_spichlerz_po_wyjsciu(StanMrowiska *stan, StanRobotnicy *robotnica) {
	return zakoncz_pobyt(stan, 1, robotnica);
}

static int ustaw_pojemnosc_spichlerza(StanMrowiska *stan, int nowa) {
	int poprzednia = stan->K_aktualne;
	stan->K_aktualne = nowa;
	if (odswiez_blokady_spichlerza(stan) == -1) {
		stan->K_aktualne = poprzednia;
		odswiez_blokady_spichlerza(stan);
		return -1;
	}
	return 0;
}

int rozbuduj_spichlerz(StanMrowiska *stan, int *przed, int *po) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	*przed = stan->K_aktualne;
	int maksimum = 2 * stan->K_poczatkowe;
	int nowa = *przed > maksimum / 2 ? maksimum : *przed * 2;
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

int oczekuj_na_wyladunek(StanMrowiska *stan, int Di_ms, StanRobotnicy *robotnica) {
	int id = stan->id_semaforow;
	int wynik = Di_ms > 0 ? zablokuj_stan_gdy_ewakuacja(id, Di_ms) : 1;
	if (wynik == -1) {
		return -1;
	}
	if (wynik == 1 && zablokuj_stan(id) == -1) {
		return -1;
	}
	if (robotnica != NULL && robotnica->etap != ROBOTNICA_SPICHLERZ) {
		fprintf(stderr, "[SPICHLERZ] Robotnica nie znajduje sie w spichlerzu.\n");
		odblokuj_stan(id);
		return -1;
	}
	if (stan->liczba_wychodzacych < 0 || stan->liczba_wychodzacych >= stan->liczba_w_spichlerzu) {
		fprintf(stderr, "[SPICHLERZ] Niepoprawny stan wychodzacych robotnic.\n");
		odblokuj_stan(id);
		return -1;
	}
	int ewakuacja = wynik == 0 && !stan->koniec_po_Tk;
	stan->liczba_wychodzacych++;
	if (odswiez_blokade_ewakuacji(stan) == -1) {
		stan->liczba_wychodzacych--;
		odswiez_blokade_ewakuacji(stan);
		odblokuj_stan(id);
		return -1;
	}
	if (robotnica != NULL) {
		robotnica->etap = ROBOTNICA_WYCHODZI;
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return ewakuacja;
}

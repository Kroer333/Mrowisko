#include <stdio.h>
#include <limits.h>

#include "szyby.h"
#include "semafory.h"

int wejdz_do_szybu(StanSzybu *szyb, KierunekSzybu kierunek) {
	if (kierunek != SZYB_DO_WNETRZA && kierunek != SZYB_NA_POWIERZCHNIE) {
		fprintf(stderr, "[SZYB] Niepoprawny kierunek ruchu.\n");
		return -1;
	}
	if (szyb->przepustowosc <= 0 || szyb->liczba_w_szybie < 0) {
		fprintf(stderr, "[SZYB] Niepoprawny stan szybu.\n");
		return -1;
	}
	if (!szyb->otwarty) {
		return 1;
	}
	if (szyb->liczba_w_szybie > 0 &&
		szyb->kierunek != kierunek) {
		return 1;
	}
	if (szyb->liczba_w_szybie >= szyb->przepustowosc) {
		return 1;
	}
	szyb->kierunek = kierunek;
	szyb->liczba_w_szybie++;
	return 0;
}

int opusc_szyb(StanSzybu *szyb, KierunekSzybu kierunek) {
	if (szyb->liczba_w_szybie <= 0 || szyb->kierunek != kierunek) {
		fprintf(stderr, "[SZYB] Niepoprawne opuszczenie szybu.\n");
		return -1;
	}
	szyb->liczba_w_szybie--;
	if (szyb->liczba_w_szybie == 0) {
		szyb->kierunek = SZYB_BEZ_KIERUNKU;
	}
	return 0;
}

int wybierz_szyb(const StanMrowiska *stan, KierunekSzybu kierunek, int *numer) {
	*numer = -1;
	if (kierunek != SZYB_DO_WNETRZA &&
		kierunek != SZYB_NA_POWIERZCHNIE) {
		fprintf(stderr, "[SZYB] Niepoprawny kierunek ruchu.\n");
		return -1;
	}
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		const StanSzybu *szyb = &stan->szyby[i];
		if (szyb->przepustowosc <= 0 ||	szyb->liczba_w_szybie < 0) {
			fprintf(stderr, "[SZYB] Niepoprawny stan szybu.\n");
			return -1;
		}
		if (!szyb->otwarty) {
			continue;
		}
		if (szyb->liczba_w_szybie >= szyb->przepustowosc) {
			continue;
		}
		if (szyb->liczba_w_szybie > 0 && szyb->kierunek != kierunek) {
			continue;
		}
		if (*numer == -1 || szyb->liczba_w_szybie < stan->szyby[*numer].liczba_w_szybie) {
			*numer = i;
		}
	}
	if (*numer == -1) {
		return 1;
	}
	return 0;
}

int odswiez_blokady_szybow(StanMrowiska *stan) {
	if (stan->koniec_po_Tk) {
		return ustaw_blokady_szybow(stan->id_semaforow, 1, 0);
	}
	int numer;
	int wejscie = wybierz_szyb(stan, SZYB_DO_WNETRZA, &numer);
	int wyjscie = wybierz_szyb(stan, SZYB_NA_POWIERZCHNIE, &numer);
	if (wejscie == -1 || wyjscie == -1) {
		return -1;
	}
	if (stan->oczekujace_na_wyjscie > 0) {
		wejscie = 1;
	}
	return ustaw_blokady_szybow(stan->id_semaforow, wejscie, wyjscie);
}

static int zmien_liczbe_oczekujacych(StanMrowiska *stan, int zmiana, StanRobotnicy *robotnica) {
	int id = stan->id_semaforow;
	int wynik = 0;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	int oczekiwany = zmiana == 1 ? ROBOTNICA_WYCHODZI : ROBOTNICA_OCZEKUJE_NA_WYJSCIE;
	if (robotnica != NULL && robotnica->etap != oczekiwany) {
		fprintf(stderr, "[SZYB] Niepoprawny etap oczekujacej robotnicy.\n");
		wynik = -1;
	} else if ((zmiana == 1 && stan->oczekujace_na_wyjscie == INT_MAX) || (zmiana == -1 && stan->oczekujace_na_wyjscie <= 0)) {
		fprintf(stderr, "[SZYB] Niepoprawna liczba oczekujacych.\n");
		wynik = -1;
	} else {
		stan->oczekujace_na_wyjscie += zmiana;
		if (odswiez_blokady_szybow(stan) == -1) {
			stan->oczekujace_na_wyjscie -= zmiana;
			odswiez_blokady_szybow(stan);
			wynik = -1;
		} else if (robotnica != NULL) {
			robotnica->etap = zmiana == 1 ? ROBOTNICA_OCZEKUJE_NA_WYJSCIE : ROBOTNICA_WYCHODZI;
		}
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

int zajmij_szyb_wyjsciowy(StanMrowiska *stan, StanRobotnicy *robotnica) {
	int id = stan->id_semaforow;
	int numer;
	int wynik = -1;
	if (zmien_liczbe_oczekujacych(stan, 1, robotnica) == -1) {
		return -1;
	}
	if (zablokuj_stan_gdy_wyjscie(id) == -1) {
		zmien_liczbe_oczekujacych(stan, -1, robotnica);
		return -1;
	}
	stan->oczekujace_na_wyjscie--;
	if (robotnica != NULL) {
		robotnica->etap = ROBOTNICA_WYCHODZI;
	}
	if (stan->koniec_po_Tk) {
		int wynik_konca = odswiez_blokady_szybow(stan);
		if (odblokuj_stan(id) == -1 || wynik_konca == -1) {
			return -1;
		}
		return SZYB_KONIEC_PO_TK;
	}
	if (wybierz_szyb(stan, SZYB_NA_POWIERZCHNIE, &numer) == 0) {
		StanSzybu poprzedni = stan->szyby[numer];
		if (wejdz_do_szybu(&stan->szyby[numer], SZYB_NA_POWIERZCHNIE) == 0) {
			if (odswiez_blokady_szybow(stan) == -1) {
				stan->szyby[numer] = poprzedni;
			} else {
				wynik = numer;
				if (robotnica != NULL) {
					robotnica->etap = ROBOTNICA_SZYB_WYJSCIOWY + numer;
				}
			}
		}
	}
	if (wynik == -1) {
		fprintf(stderr, "[SZYB] Nie udalo sie zajac szybu wyjsciowego.\n");
		odswiez_blokady_szybow(stan);
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

int zwolnij_szyb(StanMrowiska *stan, int numer, KierunekSzybu kierunek, int *nowa_przepustowosc, StanRobotnicy *robotnica) {
	*nowa_przepustowosc = 0;
	if (numer < 0 || numer >= LICZBA_SZYBOW) {
		fprintf(stderr, "[SZYB] Niepoprawny numer szybu.\n");
		return -1;
	}
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	int oczekiwany = (kierunek == SZYB_DO_WNETRZA ? ROBOTNICA_SZYB_WEJSCIOWY : ROBOTNICA_SZYB_WYJSCIOWY) + numer;
	if (robotnica != NULL && robotnica->etap != oczekiwany) {
		fprintf(stderr, "[SZYB] Robotnica nie posiada rezerwacji tego szybu.\n");
		odblokuj_stan(id);
		return -1;
	}
	StanSzybu *szyb = &stan->szyby[numer];
	int wynik = opusc_szyb(szyb, kierunek);
	if (wynik == 0) {
		if (robotnica != NULL) {
			robotnica->etap = kierunek == SZYB_DO_WNETRZA ? ROBOTNICA_SPICHLERZ : ROBOTNICA_WYCHODZI;
		}
		if (szyb->otwarty && szyb->liczba_w_szybie == 0) {
			if (szyb->przepustowosc >= MAKS_PRZEPUSTOWOSC_SZYBU) {
				szyb->przepustowosc = MIN_PRZEPUSTOWOSC_SZYBU;
			} else {
				szyb->przepustowosc++;
			}
			*nowa_przepustowosc = szyb->przepustowosc;
		}
		wynik = odswiez_blokady_szybow(stan);
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

int policz_otwarte_szyby(const StanMrowiska *stan) {
	int liczba = 0;
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		if (stan->szyby[i].otwarty) {
			liczba++;
		}
	}
	return liczba;
}

int zamknij_szyb(StanMrowiska *stan, int numer) {
	if (numer < 0 || numer >= LICZBA_SZYBOW) {
		fprintf(stderr, "[SZYB] Niepoprawny numer szybu.\n");
		return -1;
	}
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	int wynik = 0;
	if (!stan->szyby[numer].otwarty) {
		wynik = SZYB_JUZ_ZAMKNIETY;
	} else {
		stan->szyby[numer].otwarty = 0;
		if (policz_otwarte_szyby(stan) == 0) {
			stan->zamknieto_mrowisko = 1;
			wynik = SZYB_OSTATNI_ZAMKNIETY;
		}
		if (odswiez_blokady_szybow(stan) == -1) {
			stan->szyby[numer].otwarty = 1;
			stan->zamknieto_mrowisko = 0;
			odswiez_blokady_szybow(stan);
			wynik = -1;
		}
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

int uruchom_koniec_po_Tk(StanMrowiska *stan) {
	int id = stan->id_semaforow;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	if (!stan->zamknieto_mrowisko) {
		fprintf(stderr, "[SZYB] Nie zamknieto wszystkich szybow.\n");
		odblokuj_stan(id);
		return -1;
	}
	stan->koniec_po_Tk = 1;
	int wynik = odswiez_blokady_szybow(stan);
	if (ustaw_blokade_ewakuacji(id, 0) == -1) {
		wynik = -1;
	}
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	return wynik;
}

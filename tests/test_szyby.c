#include <stdio.h>
#include <stdlib.h>
#include <sys/sem.h>

#include "semafory.h"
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

static int sprawdz_blokady(int id, int oczekiwane_wejscie) {
	int wejscie = semctl(id, 2, GETVAL);
	if (wejscie == -1) {
		perror("semctl");
		return -1;
	}
	int wyjscie = semctl(id, 3, GETVAL);
	if (wyjscie == -1) {
		perror("semctl");
		return -1;
	}
	return wejscie == oczekiwane_wejscie && wyjscie == 0 ? 0 : -1;
}

static int test_pierwszenstwa_wyjscia(void) {
	StanMrowiska stan = {0};
	int wynik = -1;

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		stan.szyby[i].otwarty = 1;
		stan.szyby[i].przepustowosc = 2;
		stan.szyby[i].kierunek = SZYB_BEZ_KIERUNKU;
	}
	if (utworz_semafory(&stan.id_semaforow) == -1) {
		return -1;
	}
	if (zablokuj_stan(stan.id_semaforow) == 0) {
		stan.oczekujace_na_wyjscie = 1;

		if (odswiez_blokady_szybow(&stan) == 0 && sprawdz_blokady(stan.id_semaforow, 1) == 0) {
			stan.oczekujace_na_wyjscie = 0;

			if (odswiez_blokady_szybow(&stan) == 0 && sprawdz_blokady(stan.id_semaforow, 0) == 0) {
				wynik = 0;
			}
		}
		if (odblokuj_stan(stan.id_semaforow) == -1) {
			wynik = -1;
		}
	}
	if (usun_semafory(stan.id_semaforow) == -1) {
		wynik = -1;
	}
	return wynik;
}

static int test_dynamicznej_przepustowosci(void) {
	StanMrowiska stan = {0};
	int wynik = 0;
	int nowa_przepustowosc;
	int oczekiwane[] = {3, 1, 2};

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		stan.szyby[i].otwarty = 1;
		stan.szyby[i].przepustowosc = POCZATKOWA_PRZEPUSTOWOSC_SZYBU;
		stan.szyby[i].kierunek = SZYB_BEZ_KIERUNKU;
	}
	if (utworz_semafory(&stan.id_semaforow) == -1) {
		return -1;
	}
	for (int i = 0; i < 3; i++) {
		if (wejdz_do_szybu(&stan.szyby[0], SZYB_DO_WNETRZA) != 0 ||
			zwolnij_szyb(&stan, 0, SZYB_DO_WNETRZA, &nowa_przepustowosc, NULL) != 0 ||
			nowa_przepustowosc != oczekiwane[i] ||
			stan.szyby[0].przepustowosc != oczekiwane[i]) {
			wynik = -1;
			break;
		}
	}
	if (usun_semafory(stan.id_semaforow) == -1) {
		wynik = -1;
	}
	return wynik;
}

static int test_zamykania_szybow(void) {
	StanMrowiska stan = {0};
	int wynik = -1;
	int numer;
	int przepustowosc;

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		stan.szyby[i].otwarty = 1;
		stan.szyby[i].przepustowosc = POCZATKOWA_PRZEPUSTOWOSC_SZYBU;
		stan.szyby[i].kierunek = SZYB_BEZ_KIERUNKU;
	}
	if (utworz_semafory(&stan.id_semaforow) == -1) {
		return -1;
	}

	do {
		if (policz_otwarte_szyby(&stan) != 3) {
			break;
		}
		if (wejdz_do_szybu(&stan.szyby[0], SZYB_DO_WNETRZA) != 0) {
			break;
		}
		if (zamknij_szyb(&stan, 0) != 0 || policz_otwarte_szyby(&stan) != 2) {
			break;
		}
		if (stan.szyby[0].liczba_w_szybie != 1 || stan.szyby[0].kierunek != SZYB_DO_WNETRZA) {
			break;
		}
		if (wejdz_do_szybu(&stan.szyby[0], SZYB_DO_WNETRZA) != 1) {
			break;
		}
		if (wejdz_do_szybu(&stan.szyby[0], SZYB_NA_POWIERZCHNIE) != 1) {
			break;
		}
		if (zwolnij_szyb(&stan, 0, SZYB_DO_WNETRZA, &przepustowosc, NULL) != 0) {
			break;
		}
		if (stan.szyby[0].liczba_w_szybie != 0 || stan.szyby[0].kierunek != SZYB_BEZ_KIERUNKU) {
			break;
		}
		if (zamknij_szyb(&stan, 0) != SZYB_JUZ_ZAMKNIETY) {
			break;
		}
		if (zamknij_szyb(&stan, 1) != 0 || policz_otwarte_szyby(&stan) != 1) {
			break;
		}
		if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 0 || numer != 2) {
			break;
		}
		if (wybierz_szyb(&stan, SZYB_NA_POWIERZCHNIE, &numer) != 0 || numer != 2) {
			break;
		}
		if (zamknij_szyb(&stan, 2) != SZYB_OSTATNI_ZAMKNIETY || policz_otwarte_szyby(&stan) != 0) {
			break;
		}
		if (!stan.zamknieto_mrowisko || stan.koniec_po_Tk) {
			break;
		}
		if (wybierz_szyb(&stan, SZYB_DO_WNETRZA, &numer) != 1) {
			break;
		}
		if (wybierz_szyb(&stan, SZYB_NA_POWIERZCHNIE, &numer) != 1) {
			break;
		}
		if (uruchom_koniec_po_Tk(&stan) == -1 || !stan.koniec_po_Tk) {
			break;
		}
		if (zajmij_szyb_wyjsciowy(&stan, NULL) != SZYB_KONIEC_PO_TK) {
			break;
		}
		if (stan.oczekujace_na_wyjscie != 0) {
			break;
		}
		wynik = 0;
	} while (0);

	if (usun_semafory(stan.id_semaforow) == -1) {
		wynik = -1;
	}
	return wynik;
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
		if (test_pierwszenstwa_wyjscia() == -1) {
		fprintf(stderr, "[TEST] Blad pierwszenstwa wyjscia.\n");
		return EXIT_FAILURE;
	}
	printf("[TEST] Pierwszenstwo wyjscia dziala poprawnie.\n");
	if (test_dynamicznej_przepustowosci() == -1) {
		fprintf(stderr, "[TEST] Blad dynamicznej przepustowosci.\n");
		return EXIT_FAILURE;
	}
	printf("[TEST] Dynamiczna przepustowosc dziala poprawnie.\n");
	if (test_zamykania_szybow() == -1) {
		fprintf(stderr, "[TEST] Blad zamykania szybow.\n");
		return EXIT_FAILURE;
	}
	printf("[TEST] Zamykanie szybow dziala poprawnie.\n");

	return EXIT_SUCCESS;
}

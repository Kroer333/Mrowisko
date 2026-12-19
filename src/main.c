#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "procesy.h"
#include "parametry.h"
#include "zasoby.h"
#include "logi.h"
#include "stan.h"
#include "pamiec.h"
#include "semafory.h"
#include "kolejki.h"
#include "rejestr.h"

int main(int argc, char *argv[]) {
	int M = 3;
	int K = 1;
	int wynik = EXIT_SUCCESS;
	rlim_t limit_procesow;
	int tryb_szczegolowy;
	int tryb_przyrody;

	if (wczytaj_parametry(argc, argv, &M, &K, &tryb_szczegolowy, &tryb_przyrody) == -1) {
		return EXIT_FAILURE;
	}
	if (pobierz_limit_procesow(&limit_procesow) == -1) {
		return EXIT_FAILURE;
	}

	wyswietl_limit_procesow(limit_procesow);
	uintmax_t zajete;

	if (policz_zadania_uzytkownika(&zajete) == -1) {
		return EXIT_FAILURE;
	}
	printf("[ZASOBY] Wykorzystane miejsca: %ju\n", zajete);
	if (limit_procesow != RLIM_INFINITY) {
		uintmax_t dostepne = 0;
		if ((uintmax_t)limit_procesow > zajete) {
			dostepne = (uintmax_t)limit_procesow - zajete;
		}
		printf("[ZASOBY] Szacowane wolne miejsca: %ju\n",
			dostepne);
	}
	if (sprawdz_dostepnosc_procesow((uintmax_t)M + 1 + (uintmax_t)tryb_przyrody, limit_procesow, zajete) == -1) {
		return EXIT_FAILURE;
	}
	if (przygotuj_sygnaly_procesow() == -1) {
		return EXIT_FAILURE;
	}

	int id_pamieci;
	StanMrowiska *stan;
	if (utworz_pamiec(&id_pamieci, &stan, M, K) == -1) {
		return EXIT_FAILURE;
	}

	printf("[PAMIEC] Utworzono segment o ID: %d\n", id_pamieci);
	int id_semaforow;
	if (utworz_semafory(&id_semaforow) == -1) {
		zwolnij_pamiec(id_pamieci, stan);
		return EXIT_FAILURE;
	}
	stan->id_semaforow = id_semaforow;
	printf("[SEMAFORY] Utworzono zbior o ID: %d\n", id_semaforow);

	stan->tryb_szczegolowy = tryb_szczegolowy;
	printf("[MAIN] Tryb szczegolowy: %s\n", tryb_szczegolowy ? "TAK" : "NIE");

	printf("[MAIN] Poczatkowa liczba robotnic: %d\n", stan->M_poczatkowe);
	printf("[MAIN] Poczatkowa pojemnosc spichlerza: %d\n", stan->K_poczatkowe);
	printf("[MAIN] Aktualna pojemnosc spichlerza: %d\n", stan->K_aktualne);
	printf("[MAIN] Liczba robotnic w spichlerzu: %d\n", stan->liczba_w_spichlerzu);

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		printf("[SZYB %d] Otwarty: %d, przepustowosc: %d, zajetosc: %d, kierunek: %d\n", i + 1,	stan->szyby[i].otwarty,	stan->szyby[i].przepustowosc, stan->szyby[i].liczba_w_szybie, stan->szyby[i].kierunek);
	}

	printf("[MAIN] Rozpoczeto symulacje. PID: %d\n", (int)getpid());

	if (zapisz_log("[MAIN] Rozpoczeto symulacje.\n") == -1) {
		usun_semafory(id_semaforow);
		zwolnij_pamiec(id_pamieci, stan);
		return EXIT_FAILURE;
	}

	if (utworz_kolejke(&stan->id_kolejki) == -1) {
		usun_semafory(id_semaforow);
		zwolnij_pamiec(id_pamieci, stan);
		return EXIT_FAILURE;
	}
	printf("[KOLEJKA] Utworzono kolejke o ID: %d\n", stan->id_kolejki);

	pid_t krolowa = utworz_krolowa(id_pamieci);
	printf("[MAIN] Utworzono krolowa. PID: %d\n", (int)krolowa);

	int utworzone = utworz_robotnice(stan->M_poczatkowe, id_pamieci, stan);
	pid_t przyroda = tryb_przyrody ? -1 : 0;
	if (tryb_przyrody && utworzone == M && krolowa > 0) {
		przyroda = utworz_przyrode();
		if (przyroda > 0) {
			printf("[MAIN] Utworzono przyrode. PID: %d\n", (int)przyroda);
		}
	}

	if (utworzone != M) {
		wynik = EXIT_FAILURE;
	}
	if (oczekuj_na_procesy(utworzone, krolowa, przyroda, stan, id_pamieci, tryb_szczegolowy) != EXIT_SUCCESS) {
		wynik = EXIT_FAILURE;
	}

	printf("[MAIN] Koncowa zajetosc spichlerza: %d\n", stan->liczba_w_spichlerzu);

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		printf("[SZYB %d] Koncowa zajetosc: %d, kierunek: %d\n", i + 1, stan->szyby[i].liczba_w_szybie, stan->szyby[i].kierunek);
		if (stan->szyby[i].liczba_w_szybie != 0 || stan->szyby[i].kierunek != SZYB_BEZ_KIERUNKU) {
			fprintf(stderr, "[SZYB %d] Nie zostal poprawnie oprozniony.\n", i + 1);
			wynik = EXIT_FAILURE;
		}
	}

	printf("[MAIN] Liczba wychodzacych robotnic: %d\n", stan->liczba_wychodzacych);
	if (stan->liczba_wychodzacych != 0) {
		fprintf(stderr, "[MAIN] Niezerowy licznik wychodzacych robotnic.\n");
		wynik = EXIT_FAILURE;
	}

	printf("[MAIN] Koncowa liczba larw: %d\n", stan->liczba_larw);
	if (stan->liczba_larw != 0) {
		fprintf(stderr, "[MAIN] Niezerowy licznik larw.\n");
		wynik = EXIT_FAILURE;
	}
	printf("[MAIN] Koncowa populacja robotnic: %d\n", stan->liczba_robotnic);
	if (stan->liczba_robotnic != 0) {
		fprintf(stderr, "[MAIN] Niezerowy licznik robotnic.\n");
		wynik = EXIT_FAILURE;
	}

	if (stan->liczba_w_spichlerzu != 0) {
		fprintf(stderr, "[MAIN] Spichlerz nie zostal oprozniony.\n");
		wynik = EXIT_FAILURE;
	}

	printf("[MAIN] Oczekujace na wyjscie: %d\n", stan->oczekujace_na_wyjscie);
	if (stan->oczekujace_na_wyjscie != 0) {
		fprintf(stderr, "[MAIN] Niezerowy licznik oczekujacych na wyjscie.\n");
		wynik = EXIT_FAILURE;
	}

	int zarejestrowane = policz_zarejestrowane_robotnice(stan);
	printf("[MAIN] Koncowa liczba zarejestrowanych robotnic: %d\n", zarejestrowane);
	if (zarejestrowane != 0) {
		fprintf(stderr, "[MAIN] Rejestr robotnic nie zostal oprozniony.\n");
		wynik = EXIT_FAILURE;
	}

	printf("[MAIN] Zakonczono symulacje.\n");
	if (zapisz_log("[MAIN] Zakonczono symulacje.\n") == -1) {
		wynik = EXIT_FAILURE;
	}

	if (usun_kolejke(stan->id_kolejki) == -1) {
		wynik = EXIT_FAILURE;
	} else {
		printf("[KOLEJKA] Usunieto kolejke komunikatow.\n");
	}

	if (usun_semafory(id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	} else {
		printf("[SEMAFORY] Usunieto zbior semaforow.\n");
	}

	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	} else {
		printf("[PAMIEC] Usunieto segment pamieci dzielonej.\n");
	}

	return wynik;
}

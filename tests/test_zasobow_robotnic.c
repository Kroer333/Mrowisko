#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/sem.h>

#include "pamiec.h"
#include "semafory.h"
#include "spichlerz.h"
#include "szyby.h"
#include "rejestr.h"
#include "odzyskiwanie.h"

static int test_rejestru(StanMrowiska *stan) {
	if (stan->liczba_miejsc_robotnic != 5 || policz_zarejestrowane_robotnice(stan) != 0) {
		return -1;
	}
	for (int i = 0; i < 5; i++) {
		StanRobotnicy *robotnica = znajdz_wolne_miejsce(stan);
		if (robotnica == NULL) {
			return -1;
		}
		robotnica->pid = 100 + i;
		robotnica->identyfikator = i + 1;
	}
	if (znajdz_wolne_miejsce(stan) != NULL || policz_zarejestrowane_robotnice(stan) != 5) {
		return -1;
	}
	printf("[TEST] Zapelnienie rejestru robotnic: OK\n");

	StanRobotnicy *robotnica = znajdz_robotnice(stan, 102);
	if (robotnica == NULL || robotnica->identyfikator != 3) {
		return -1;
	}
	if (wyrejestruj_robotnice(stan, 102) == -1 || znajdz_robotnice(stan, 102) != NULL) {
		return -1;
	}
	if (policz_zarejestrowane_robotnice(stan) != 4) {
		return -1;
	}
	printf("[TEST] Wyszukiwanie i usuwanie robotnic: OK\n");

	StanRobotnicy *wolne = znajdz_wolne_miejsce(stan);
	if (wolne != robotnica) {
		return -1;
	}
	wolne->pid = 200;
	wolne->identyfikator = 6;
	if (policz_zarejestrowane_robotnice(stan) != 5 || znajdz_robotnice(stan, 200) != wolne) {
		return -1;
	}
	printf("[TEST] Ponowne wykorzystanie miejsca: OK\n");
	return 0;
}

static int uruchom_rejestr(void) {
	StanMrowiska *stan;
	int id_pamieci;
	int wynik = EXIT_FAILURE;
	if (utworz_pamiec(&id_pamieci, &stan, 5, 2) == -1) {
		return EXIT_FAILURE;
	}
	if (test_rejestru(stan) == 0) {
		wynik = EXIT_SUCCESS;
	} else {
		fprintf(stderr, "[TEST] Test rejestru niezaliczony.\n");
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}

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

static int uruchom_sledzenie(void) {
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

static int sprawdz_semafor(int id, int numer, int oczekiwana) {
	int wartosc = semctl(id, numer, GETVAL);
	if (wartosc == -1) {
		perror("semctl");
		return -1;
	}
	return wartosc == oczekiwana ? 0 : -1;
}

static int test_odzyskiwania(StanMrowiska *stan, int uszkodzenie) {
	int id = stan->id_semaforow;
	int numer, przepustowosc;
	StanRobotnicy *pozostala = &stan->robotnice[0];
	StanRobotnicy *zakonczona = &stan->robotnice[1];

	pozostala->pid = getpid();
	pozostala->identyfikator = 1;
	if (wejdz_do_spichlerza(stan, 2, &numer, pozostala) != 1) {
		return -1;
	}
	if (zwolnij_szyb(stan, numer, SZYB_DO_WNETRZA, &przepustowosc, pozostala) == -1) {
		return -1;
	}
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		odblokuj_stan(id);
		return -1;
	}
	if (pid == 0) {
		alarm(10);
		int szyb;
		if (wejdz_do_spichlerza(stan, 3, &szyb, zakonczona) != 2) {
			_exit(EXIT_FAILURE);
		}
		if (uszkodzenie) {
			if (zablokuj_stan(id) == -1) {
				_exit(EXIT_FAILURE);
			}
			stan->liczba_w_spichlerzu++;
			stan->oczekujace_na_wyjscie++;
		}
		_exit(77);
	}
	zakonczona->pid = pid;
	zakonczona->identyfikator = 2;
	zakonczona->etap = ROBOTNICA_POWIERZCHNIA;
	if (odblokuj_stan(id) == -1) {
		int status;
		while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {
		}
		return -1;
	}

	int status;
	pid_t odebrany;
	do {
		odebrany = waitpid(pid, &status, 0);
	} while (odebrany == -1 && errno == EINTR);
	if (odebrany == -1) {
		perror("waitpid");
		return -1;
	}
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 77) {
		return -1;
	}
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	int wynik = usun_zakonczona_robotnice(stan, pid, 1);
	if (odblokuj_stan(id) == -1 || wynik != 1) {
		return -1;
	}
	if (zakonczona->pid != 0 || pozostala->etap != ROBOTNICA_SPICHLERZ) {
		return -1;
	}
	if (stan->liczba_w_spichlerzu != 1 || stan->liczba_wychodzacych != 0 || stan->oczekujace_na_wyjscie != 0) {
		return -1;
	}
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		if (stan->szyby[i].liczba_w_szybie != 0 || stan->szyby[i].kierunek != SZYB_BEZ_KIERUNKU) {
			return -1;
		}
	}
	if (sprawdz_semafor(id, 1, 0) == -1 || sprawdz_semafor(id, 2, 0) == -1 || sprawdz_semafor(id, 3, 0) == -1 || sprawdz_semafor(id, 5, 1) == -1) {
		return -1;
	}
	if (opusc_spichlerz(stan, pozostala) != 0) {
		return -1;
	}
	*pozostala = (StanRobotnicy){0};
	return 0;
}

static int uruchom_odzyskiwanie(void) {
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
	if (test_odzyskiwania(stan, 0) == 0) {
		printf("[TEST] Odzyskanie zasobow po awarii robotnicy: OK\n");
		if (test_odzyskiwania(stan, 1) == 0) {
			printf("[TEST] Odtworzenie uszkodzonych licznikow: OK\n");
			wynik = EXIT_SUCCESS;
		}
	}
	if (usun_semafory(stan->id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (wynik != EXIT_SUCCESS) {
		fprintf(stderr, "[TEST] Test odzyskiwania niezaliczony.\n");
	}
	return wynik;
}

int main(void) {
	if (uruchom_rejestr() != EXIT_SUCCESS) return EXIT_FAILURE;
	if (uruchom_sledzenie() != EXIT_SUCCESS) return EXIT_FAILURE;
	return uruchom_odzyskiwanie();
}

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/sem.h>

#include "spichlerz.h"
#include "semafory.h"
#include "pamiec.h"

static int sprawdz_stan(StanMrowiska *stan, int pojemnosc, int zajetosc, int blokada) {
	int wartosc = semctl(stan->id_semaforow, 1, GETVAL);
	if (wartosc == -1) {
		perror("semctl");
		return -1;
	}
	if (stan->K_aktualne != pojemnosc || stan->liczba_w_spichlerzu != zajetosc || wartosc != blokada) {
		return -1;
	}
	return 0;
}

static int test_rozbudowy(StanMrowiska *stan) {
	int przed, po;
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 2 || po != 4 || sprawdz_stan(stan, 4, 2, 0) == -1) {
		return -1;
	}
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 4 || po != 4 || sprawdz_stan(stan, 4, 2, 0) == -1) {
		return -1;
	}
	return 0;
}

static int test_redukcji(StanMrowiska *stan) {
	int przed, po;
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 4 || po != 2 || sprawdz_stan(stan, 2, 2, 1) == -1) {
		return -1;
	}
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 2 || po != 1 || sprawdz_stan(stan, 1, 2, 1) == -1) {
		return -1;
	}
	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || przed != 1 || po != 1 || sprawdz_stan(stan, 1, 2, 1) == -1) {
		return -1;
	}
	if (opusc_spichlerz(stan, NULL) != 1 || sprawdz_stan(stan, 1, 1, 1) == -1) {
		return -1;
	}
	if (opusc_spichlerz(stan, NULL) != 0 || sprawdz_stan(stan, 1, 0, 0) == -1) {
		return -1;
	}
	return 0;
}

static int test_odbudowy(StanMrowiska *stan) {
	int przed, po;
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 1 || po != 2 || sprawdz_stan(stan, 2, 0, 0) == -1) {
		return -1;
	}
	if (rozbuduj_spichlerz(stan, &przed, &po) == -1 || przed != 2 || po != 4 || sprawdz_stan(stan, 4, 0, 0) == -1) {
		return -1;
	}
	return 0;
}

static int test_pojemnosci(void) {
	StanMrowiska stan = {0};
	stan.K_poczatkowe = 2;
	stan.K_aktualne = 2;
	stan.liczba_w_spichlerzu = 2;
	int wynik = EXIT_FAILURE;
	if (utworz_semafory(&stan.id_semaforow) == -1) {
		return EXIT_FAILURE;
	}
	if (ustaw_blokade_wejscia(stan.id_semaforow, 1) == 0 && test_rozbudowy(&stan) == 0) {
		printf("[TEST] Rozbudowa mrowiska dziala poprawnie.\n");
		if (test_redukcji(&stan) == 0) {
			printf("[TEST] Redukcja pojemnosci dziala poprawnie.\n");
			if (test_odbudowy(&stan) == 0) {
				printf("[TEST] Odbudowa mrowiska dziala poprawnie.\n");
				wynik = EXIT_SUCCESS;
			}
		}
	}
	if (usun_semafory(stan.id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	return wynik;
}


static int sprawdz_blokade(int id, int numer, int oczekiwana) {
	int wartosc = semctl(id, numer, GETVAL);
	if (wartosc == -1) {
		perror("semctl");
		return -1;
	}
	return wartosc == oczekiwana ? 0 : -1;
}

static int oczekuj_na_zablokowanie(int id) {
	for (int i = 0; i < 4; i++) {
		int oczekujace = semctl(id, 5, GETZCNT);
		if (oczekujace == -1) {
			perror("semctl");
			return -1;
		}
		if (oczekujace > 0) {
			return 0;
		}
		sleep(1);
	}
	return -1;
}

static int test_ewakuacji(StanMrowiska *stan) {
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		alarm(12);
		int wynik = oczekuj_na_wyladunek(stan, 8000, NULL);
		_exit(wynik == 1 ? EXIT_SUCCESS : EXIT_FAILURE);
	}

	int wynik = -1;
	int przed, po;
	if (oczekuj_na_zablokowanie(stan->id_semaforow) == 0) {
		if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == 0 && przed == 4 && po == 2) {
			wynik = 0;
		}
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
	if (wynik == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
		return -1;
	}
	if (stan->liczba_wychodzacych != 1 || sprawdz_blokade(stan->id_semaforow, 5, 1) == -1) {
		return -1;
	}
	printf("[TEST] Przerwanie wyladunku przez ewakuacje: OK\n");

	if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1 || po != 1) {
		return -1;
	}
	if (oczekuj_na_wyladunek(stan, 5000, NULL) != 1 || stan->liczba_wychodzacych != 2) {
		return -1;
	}
	if (oczekuj_na_wyladunek(stan, 1000, NULL) != 0 || stan->liczba_wychodzacych != 3) {
		return -1;
	}
	printf("[TEST] Kontrola liczby ewakuowanych robotnic: OK\n");

	for (int i = 2; i >= 0; i--) {
		if (opusc_spichlerz_po_wyjsciu(stan, NULL) != i || stan->liczba_wychodzacych != i) {
			return -1;
		}
		if (sprawdz_blokade(stan->id_semaforow, 1, i > 0) == -1) {
			return -1;
		}
	}
	printf("[TEST] Zwolnienie miejsc i odblokowanie wejscia: OK\n");
	return 0;
}

static int uruchom_ewakuacje(void) {
	StanMrowiska *stan;
	int id_pamieci;
	int wynik = EXIT_FAILURE;
	if (utworz_pamiec(&id_pamieci, &stan, 9, 4) == -1) {
		return EXIT_FAILURE;
	}
	if (utworz_semafory(&stan->id_semaforow) == -1) {
		zwolnij_pamiec(id_pamieci, stan);
		return EXIT_FAILURE;
	}

	stan->liczba_w_spichlerzu = 3;
	if (test_ewakuacji(stan) == 0) {
		wynik = EXIT_SUCCESS;
	}
	if (usun_semafory(stan->id_semaforow) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (zwolnij_pamiec(id_pamieci, stan) == -1) {
		wynik = EXIT_FAILURE;
	}
	if (wynik != EXIT_SUCCESS) {
		fprintf(stderr, "[TEST] Test ewakuacji niezaliczony.\n");
	}
	return wynik;
}

int main(void) {
	if (test_pojemnosci() != EXIT_SUCCESS) return EXIT_FAILURE;
	return uruchom_ewakuacje();
}

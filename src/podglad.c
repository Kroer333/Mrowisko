#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <time.h>

#include "stan.h"

static volatile sig_atomic_t koniec = 0;

static void zakoncz_podglad(int sygnal) {
	(void)sygnal;
	koniec = 1;
}

static int operacja_podgladu(int id, short operacja) {
	struct sembuf bufor = {0, operacja, SEM_UNDO | IPC_NOWAIT};
	int wynik;
	do {
		wynik = semop(id, &bufor, 1);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == 0) return 0;
	if (errno == EAGAIN) return 1;
	if (errno == EIDRM || errno == EINVAL) return 2;
	perror("semop");
	return -1;
}

static int pobierz_stan(int id, StanMrowiska *kopia) {
	struct shmid_ds informacje;
	if (shmctl(id, IPC_STAT, &informacje) == -1) {
		if (errno == EINVAL || errno == EIDRM) return 2;
		perror("shmctl");
		return -1;
	}
	if (informacje.shm_perm.mode & SHM_DEST) return 2;
	if (informacje.shm_segsz < sizeof(StanMrowiska) || informacje.shm_perm.cuid != getuid()) {
		fprintf(stderr, "Niepoprawny segment pamieci.\n");
		return -1;
	}
	StanMrowiska *stan = shmat(id, NULL, SHM_RDONLY);
	if (stan == (void *)-1) {
		if (errno == EINVAL || errno == EIDRM) return 2;
		perror("shmat");
		return -1;
	}
	int sem = stan->id_semaforow;
	int wynik = operacja_podgladu(sem, -1);
	if (wynik == 0) {
		*kopia = *stan;
		wynik = operacja_podgladu(sem, 1);
	}
	if (shmdt(stan) == -1) {
		perror("shmdt");
		return -1;
	}
	return wynik;
}

static const char *nazwa_kierunku(KierunekSzybu kierunek) {
	switch (kierunek) {
		case SZYB_DO_WNETRZA: return "DO WNETRZA";
		case SZYB_NA_POWIERZCHNIE: return "NA POWIERZCHNIE";
		default: return "BRAK RUCHU";
	}
}

static void pasek(int zajete, int pojemnosc, int kolor) {
	int wypelnione = 0;
	if (pojemnosc > 0 && zajete > 0) {
		wypelnione = zajete >= pojemnosc ? 20 : (int)(20LL * zajete / pojemnosc);
	}
	if (kolor) printf("%s", zajete >= pojemnosc ? "\033[31m" : "\033[32m");
	printf("[");
	for (int i = 0; i < 20; i++) putchar(i < wypelnione ? '#' : '.');
	printf("]");
	if (kolor) printf("\033[0m");
	printf(" %d/%d\n", zajete, pojemnosc);
}

static void wyswietl_stan(const StanMrowiska *stan, int kolor) {
	if (kolor) printf("\033[2J\033[H\033[36m");
	printf("=============== MROWISKO ===============\n\n");
	if (kolor) printf("\033[0m");

	printf("Robotnice: %d\n", stan->liczba_robotnic);
	printf("Larwy:     %d\n", stan->liczba_larw);
	printf("Spichlerz: ");
	pasek(stan->liczba_w_spichlerzu, stan->K_aktualne, kolor);
	printf("\n");
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		const StanSzybu *szyb = &stan->szyby[i];
		printf("SZYB %d    ", i + 1);
		if (kolor) printf("%s", szyb->otwarty ? "\033[32m" : "\033[31m");
		printf("%-10s", szyb->otwarty ? "OTWARTY" : "ZAMKNIETY");
		if (kolor) printf("\033[0m");
		printf(" %d/%d   %s\n", szyb->liczba_w_szybie, szyb->przepustowosc, nazwa_kierunku(szyb->kierunek));
	}
	printf("\nOczekujace na wyjscie: %d\n", stan->oczekujace_na_wyjscie);
	printf("Wychodzace robotnice:  %d\n", stan->liczba_wychodzacych);
	printf("\n========================================\n");
	fflush(stdout);
}

int main(int argc, char *argv[]) {
	if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "--live") != 0)) {
		fprintf(stderr, "Uzycie: %s SHMID [--live]\n", argv[0]);
		return EXIT_FAILURE;
	}
	char *koniec_liczby;
	errno = 0;
	long id = strtol(argv[1], &koniec_liczby, 10);
	if (errno != 0 || koniec_liczby == argv[1] || *koniec_liczby != '\0' || id < 0 || id > INT_MAX) {
		fprintf(stderr, "Niepoprawne ID pamieci.\n");
		return EXIT_FAILURE;
	}
	int na_zywo = argc == 3;
	const char *term = getenv("TERM");
	int kolor = na_zywo && isatty(STDOUT_FILENO) && term && strcmp(term, "dumb") != 0;
	struct sigaction akcja = {0};
	akcja.sa_handler = zakoncz_podglad;
	sigemptyset(&akcja.sa_mask);
	if (sigaction(SIGINT, &akcja, NULL) == -1 || sigaction(SIGTERM, &akcja, NULL) == -1) {
		perror("sigaction");
		return EXIT_FAILURE;
	}
	int byl_odczyt = 0;
	int wynik = 0;
	struct timespec odstep = {0, 500000000L};
	while (!koniec) {
		StanMrowiska kopia;
		wynik = pobierz_stan((int)id, &kopia);
		if (wynik == -1 || wynik == 2) break;
		if (wynik == 0) {
			if (kolor && !byl_odczyt) printf("\033[?1049h");
			wyswietl_stan(&kopia, kolor);
			byl_odczyt = 1;
			if (!na_zywo) break;
		}
		if (!koniec && nanosleep(&odstep, NULL) == -1 && errno != EINTR) {
			perror("nanosleep");
			wynik = -1;
			break;
		}
	}
	if (kolor && byl_odczyt) {
		printf("\033[0m\033[?1049l");
		fflush(stdout);
	}
	if (wynik == -1) {
		if (kolor && byl_odczyt) fprintf(stderr, "Blad podczas odswiezania podgladu.\n");
		return EXIT_FAILURE;
	}
	if (wynik == 2) {
		if (!byl_odczyt) {
			fprintf(stderr, "Brak aktywnej symulacji.\n");
			return EXIT_FAILURE;
		}
		printf("Symulacja zakonczyla sie.\n");
	}
	return EXIT_SUCCESS;
}

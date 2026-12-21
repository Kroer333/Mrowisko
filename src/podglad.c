#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <sys/shm.h>

#include "stan.h"
#include "pamiec.h"
#include "semafory.h"

static const char *nazwa_kierunku(KierunekSzybu kierunek) {
	switch (kierunek) {
		case SZYB_DO_WNETRZA: return "DO WNETRZA";
		case SZYB_NA_POWIERZCHNIE: return "NA POWIERZCHNIE";
		default: return "BRAK RUCHU";
	}
}

static void wyswietl_stan(const StanMrowiska *stan) {
	printf("=============== MROWISKO ===============\n\n");
	printf("Robotnice: %d\n", stan->liczba_robotnic);
	printf("Larwy:     %d\n", stan->liczba_larw);
	printf("Spichlerz: %d/%d\n\n", stan->liczba_w_spichlerzu, stan->K_aktualne);
	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		const StanSzybu *szyb = &stan->szyby[i];

		printf("SZYB %d    %-10s %d/%d   %s\n", i + 1,
			szyb->otwarty ? "OTWARTY" : "ZAMKNIETY",
			szyb->liczba_w_szybie, szyb->przepustowosc,
			nazwa_kierunku(szyb->kierunek));
	}
	printf("\nOczekujace na wyjscie: %d\n", stan->oczekujace_na_wyjscie);
	printf("Wychodzace robotnice:  %d\n", stan->liczba_wychodzacych);
	printf("\n========================================\n");
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		fprintf(stderr, "Uzycie: %s SHMID\n", argv[0]);
		return EXIT_FAILURE;
	}
	char *koniec;
	errno = 0;
	long id = strtol(argv[1], &koniec, 10);

	if (errno != 0 || koniec == argv[1] || *koniec != '\0' || id < 0 || id > INT_MAX) {
		fprintf(stderr, "Niepoprawne ID pamieci.\n");
		return EXIT_FAILURE;
	}
	struct shmid_ds informacje;
	if (shmctl((int)id, IPC_STAT, &informacje) == -1) {
		perror("shmctl");
		return EXIT_FAILURE;
	}
	if (informacje.shm_segsz < sizeof(StanMrowiska) || informacje.shm_perm.cuid != getuid()) {
		fprintf(stderr, "Niepoprawny segment pamieci.\n");
		return EXIT_FAILURE;
	}
	StanMrowiska *stan = shmat((int)id, NULL, SHM_RDONLY);
	if (stan == (void *)-1) {
		perror("shmat");
		return EXIT_FAILURE;
	}
	int id_semaforow = stan->id_semaforow;
	if (zablokuj_stan(id_semaforow) == -1) {
		odlacz_pamiec(stan);
		return EXIT_FAILURE;
	}
	StanMrowiska kopia = *stan;
	if (odblokuj_stan(id_semaforow) == -1) {
		odlacz_pamiec(stan);
		return EXIT_FAILURE;
	}
	wyswietl_stan(&kopia);
	return odlacz_pamiec(stan) == -1 ? EXIT_FAILURE : EXIT_SUCCESS;
}

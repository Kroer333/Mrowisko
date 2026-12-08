#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#include "parametry.h"
#include "logi.h"
#include "pamiec.h"
#include "semafory.h"
#include "spichlerz.h"

#define MIN_CZAS_WYLADUNKU 1
#define MAKS_CZAS_WYLADUNKU 5
#define MIN_LICZBA_CYKLI 1
#define MAKS_LICZBA_CYKLI 3
#define CZAS_OCZEKIWANIA 5

static int zglos_zdarzenie(int identyfikator, const char *komunikat) {
	char wpis[256];
	int dlugosc = snprintf(wpis, sizeof(wpis),
		"[MROWKA %d] %s\n", identyfikator, komunikat);

	if (dlugosc < 0 || dlugosc >= (int)sizeof(wpis)) {
		fprintf(stderr, "Blad formatowania zdarzenia.\n");
		return -1;
	}
	printf("%s", wpis);
	return zapisz_log(wpis);
}

static int wykonaj_pobyt(int identyfikator) {
	char komunikat[128];
	if (zglos_zdarzenie(identyfikator, "Wchodzi do spichlerza.") == -1) {
		return -1;
	}
	sleep(1);

	int Di = MIN_CZAS_WYLADUNKU + rand() %
		(MAKS_CZAS_WYLADUNKU - MIN_CZAS_WYLADUNKU + 1);

	snprintf(komunikat, sizeof(komunikat), "Wyladowuje zasoby przez %d s.", Di);
	if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
		return -1;
	}
	sleep(Di);
	if (zglos_zdarzenie(identyfikator, "Wraca na powierzchnie.") == -1) {
		return -1;
	}
	sleep(1);
	return 0;
}

int wykonaj_cykl(int identyfikator, StanMrowiska *stan) {
	char komunikat[128];
	int wynik = 0;

	if (zglos_zdarzenie(identyfikator, "Transportuje zasoby.") == -1) {
		return -1;
	}
	sleep(1);

	if (stan != NULL) {
		if (zglos_zdarzenie(identyfikator, "Oczekuje na wejscie.") == -1) {
			return -1;
		}

		int liczba = wejdz_do_spichlerza(stan, CZAS_OCZEKIWANIA);
		if (liczba == SPICHLERZ_PRZEKROCZONO_CZAS) {
			snprintf(komunikat, sizeof(komunikat), "Przekroczono czas oczekiwania Tc: %d s. Konczy prace.", CZAS_OCZEKIWANIA);
			if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
				return -1;
			}
			return 1;
		}
		if (liczba == -1) {
			return -1;
		}

		snprintf(komunikat, sizeof(komunikat), "Zajetosc po wejsciu: %d.", liczba);
		wynik = zglos_zdarzenie(identyfikator, komunikat);
	}
	if (wynik == 0) {
		wynik = wykonaj_pobyt(identyfikator);
	}
	if (stan != NULL) {
		int liczba = opusc_spichlerz(stan);
		if (liczba == -1) {
			return -1;
		}
		snprintf(komunikat, sizeof(komunikat), "Zajetosc po wyjsciu: %d.", liczba);
		if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
			return -1;
		}
	}
	if (wynik == -1) {
		return -1;
	}
	return zglos_zdarzenie(identyfikator,
		"Zakonczyla cykl transportowy.");
}

static int pracuj_robotnica(int identyfikator, int Ei, StanMrowiska *stan) {
	char komunikat[128];
	srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

	if (Ei == 0) {
		Ei = MIN_LICZBA_CYKLI + rand() %
			(MAKS_LICZBA_CYKLI - MIN_LICZBA_CYKLI + 1);
	}

	snprintf(komunikat, sizeof(komunikat),
		"Rozpoczeto prace. PID: %d, Ei: %d", (int)getpid(), Ei);
	if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
		return EXIT_FAILURE;
	}
	for (int i = 0; i < Ei; i++) {
		snprintf(komunikat, sizeof(komunikat),
			"Rozpoczyna cykl %d/%d.", i + 1, Ei);
		if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
			return EXIT_FAILURE;
		}

		int wynik_cyklu = wykonaj_cykl(identyfikator, stan);
		if (wynik_cyklu == -1) {
			return EXIT_FAILURE;
		}
		if (wynik_cyklu == 1) {
			return EXIT_SUCCESS;
		}
	}

	if (zglos_zdarzenie(identyfikator, "Osiagnieto limit cykli.") == -1) {
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
	int identyfikator;
	int Ei = 0;
	int id_pamieci = -1;
	StanMrowiska *stan = NULL;
	if (wczytaj_parametry_robotnicy(argc, argv, &identyfikator, &Ei, &id_pamieci) == -1) {
		return EXIT_FAILURE;
	}
	if (id_pamieci != -1) {
		if (dolacz_pamiec(id_pamieci, &stan) == -1) {
			return EXIT_FAILURE;
		}

		if (zablokuj_stan(stan->id_semaforow) == -1) {
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}
		int pojemnosc = stan->K_aktualne;
		if (odblokuj_stan(stan->id_semaforow) == -1) {
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}
		printf("[MROWKA %d] Dolaczono pamiec %d. Pojemnosc: %d\n", identyfikator, id_pamieci, pojemnosc);
	}
	int wynik = pracuj_robotnica(identyfikator, Ei, stan);
	if (stan != NULL) {
		if (odlacz_pamiec(stan) == -1) {
			wynik = EXIT_FAILURE;
		}
	}
	return wynik;
}

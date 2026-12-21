#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>

#include "parametry.h"
#include "logi.h"
#include "pamiec.h"
#include "semafory.h"
#include "spichlerz.h"
#include "szyby.h"
#include "rejestr.h"

#define MIN_CZAS_WYLADUNKU_MS 1000
#define MAKS_CZAS_WYLADUNKU_MS 5000
#define MIN_LICZBA_CYKLI 1
#define MAKS_LICZBA_CYKLI 3
#define CZAS_OCZEKIWANIA 5
#define CYKL_EWAKUACJA 2

static int tryb_szczegolowy = 1;

static int zglos_zdarzenie(int identyfikator, const char *komunikat) {
	char wpis[256];
	int dlugosc = snprintf(wpis, sizeof(wpis),
		"[MROWKA %d] %s\n", identyfikator, komunikat);

	if (dlugosc < 0 || dlugosc >= (int)sizeof(wpis)) {
		fprintf(stderr, "Blad formatowania zdarzenia.\n");
		return -1;
	}
	if (tryb_szczegolowy) {
		printf("%s", wpis);
	}
	return zapisz_log(wpis);
}

static int losuj_czas_ms(int minimum, int maksimum) {
	return minimum + rand() % (maksimum - minimum + 1);
}

static int odczekaj_ms(int czas_ms) {
	struct timespec czas = {czas_ms / 1000, (czas_ms % 1000) * 1000000L};
	while (nanosleep(&czas, &czas) == -1) {
		if (errno == EINTR) continue;
		perror("nanosleep");
		return -1;
	}
	return 0;
}

static int wykonaj_wyladunek(int identyfikator, StanMrowiska *stan, int *zgloszone, StanRobotnicy *robotnica) {
	char komunikat[128];
		int Di_ms = losuj_czas_ms(MIN_CZAS_WYLADUNKU_MS, MAKS_CZAS_WYLADUNKU_MS);
	snprintf(komunikat, sizeof(komunikat), "Wyladowuje zasoby przez %d.%03d s.", Di_ms / 1000, Di_ms % 1000);
	int wynik = zglos_zdarzenie(identyfikator, komunikat);

	if (stan == NULL) {
		if (wynik == -1) {
			return -1;
		}
		return odczekaj_ms(Di_ms);
	}

		int ewakuacja = oczekuj_na_wyladunek(stan, wynik == 0 ? Di_ms : 0, robotnica);
	if (ewakuacja == -1) {
		return -1;
	}
	*zgloszone = 1;
	if (wynik == -1) {
		return -1;
	}
	if (ewakuacja == 1 && zglos_zdarzenie(identyfikator, "Przerwano wyladunek. Rozpoczyna ewakuacje.") == -1) {
		return -1;
	}
	return ewakuacja;
}

static int przejdz_szyb(int identyfikator, StanMrowiska *stan, int numer, KierunekSzybu kierunek, StanRobotnicy *robotnica) {
	char komunikat[128];
	int nowa_przepustowosc;
	snprintf(komunikat, sizeof(komunikat), "Wchodzi do szybu %d, kierunek: %s.", numer + 1, kierunek == SZYB_DO_WNETRZA ? "do wnetrza" : "na powierzchnie");
	int wynik = zglos_zdarzenie(identyfikator, komunikat);
	if (odczekaj_ms(losuj_czas_ms(550, 1450)) == -1) wynik = -1;
	if (zwolnij_szyb(stan, numer, kierunek, &nowa_przepustowosc, robotnica) == -1) {
		return -1;
	}
	snprintf(komunikat, sizeof(komunikat), "Opuszcza szyb %d.", numer + 1);
	if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
		wynik = -1;
	}
	if (nowa_przepustowosc > 0) {
		snprintf(komunikat, sizeof(komunikat), "Nowa przepustowosc szybu %d: %d.", numer + 1, nowa_przepustowosc);
		if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
			wynik = -1;
		}
	}
	return wynik;
}

int wykonaj_cykl(int identyfikator, StanMrowiska *stan, StanRobotnicy *robotnica) {
	char komunikat[128];
	int wynik = 0;
	int ewakuacja = 0;
	int zgloszone = 0;
	int numer;
	if (zglos_zdarzenie(identyfikator, "Transportuje zasoby.") == -1) {
		return -1;
	}
	if (odczekaj_ms(losuj_czas_ms(400, 1400)) == -1) return -1;

	if (stan == NULL) {
		if (zglos_zdarzenie(identyfikator, "Wchodzi do spichlerza.") == -1) {
			return -1;
		}
		if (odczekaj_ms(losuj_czas_ms(550, 1450)) == -1) return -1;
		if (wykonaj_wyladunek(identyfikator, NULL, &zgloszone, NULL) == -1) {
			return -1;
		}
		if (zglos_zdarzenie(identyfikator, "Wraca na powierzchnie.") == -1) {
			return -1;
		}
		if (odczekaj_ms(losuj_czas_ms(550, 1450)) == -1) return -1;
		return zglos_zdarzenie(identyfikator, "Zakonczyla cykl transportowy.");
	}

	if (zglos_zdarzenie(identyfikator, "Oczekuje na wejscie.") == -1) {
		return -1;
	}
	int liczba = wejdz_do_spichlerza(stan, CZAS_OCZEKIWANIA, &numer, robotnica);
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
	snprintf(komunikat, sizeof(komunikat), "Zajetosc po rezerwacji miejsca: %d.", liczba);
	wynik = zglos_zdarzenie(identyfikator, komunikat);
	if (przejdz_szyb(identyfikator, stan, numer, SZYB_DO_WNETRZA, robotnica) == -1) {
		wynik = -1;
	}
	if (wynik == 0) {
		wynik = zglos_zdarzenie(identyfikator, "Wchodzi do spichlerza.");
	}
	if (wynik == 0) {
		ewakuacja = wykonaj_wyladunek(identyfikator, stan, &zgloszone, robotnica);
		if (ewakuacja == -1) {
			wynik = -1;
		}
	}
	if (!zgloszone) {
		if (oczekuj_na_wyladunek(stan, 0, robotnica) == -1) {
			wynik = -1;
		} else {
			zgloszone = 1;
		}
	}
	if (zglos_zdarzenie(identyfikator, "Oczekuje na wyjscie.") == -1) {
		wynik = -1;
	}
	numer = zajmij_szyb_wyjsciowy(stan, robotnica);
	if (numer == SZYB_KONIEC_PO_TK) {
		liczba = zgloszone ? opusc_spichlerz_po_wyjsciu(stan, robotnica) : opusc_spichlerz(stan, robotnica);
		if (liczba == -1 || wynik == -1) {
			return -1;
		}
		if (zglos_zdarzenie(identyfikator, "Uplynal czas Tk. Konczy prace wewnatrz mrowiska.") == -1) {
			return -1;
		}
		return 1;
	}
	if (numer == -1) {
		wynik = -1;
	} else if (przejdz_szyb(identyfikator, stan, numer, SZYB_NA_POWIERZCHNIE, robotnica) == -1) {
		wynik = -1;
	}

	liczba = zgloszone ? opusc_spichlerz_po_wyjsciu(stan, robotnica) : opusc_spichlerz(stan, robotnica);
	if (liczba == -1) {
		return -1;
	}
	snprintf(komunikat, sizeof(komunikat), "Zajetosc po wyjsciu: %d.", liczba);
	if (zglos_zdarzenie(identyfikator, komunikat) == -1 || wynik == -1) {
		return -1;
	}
	if (ewakuacja == 1) {
		if (zglos_zdarzenie(identyfikator, "Ewakuacja zakonczona. Cykl transportowy przerwany.") == -1) {
			return -1;
		}
		return CYKL_EWAKUACJA;
	}
	return zglos_zdarzenie(identyfikator, "Zakonczyla cykl transportowy.");
}

static int pracuj_robotnica(int identyfikator, int Ei, StanMrowiska *stan, StanRobotnicy *robotnica) {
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
	for (int i = 0; i < Ei;) {
		snprintf(komunikat, sizeof(komunikat),
			"Rozpoczyna cykl %d/%d.", i + 1, Ei);
		if (zglos_zdarzenie(identyfikator, komunikat) == -1) {
			return EXIT_FAILURE;
		}

		int wynik_cyklu = wykonaj_cykl(identyfikator, stan, robotnica);
		if (wynik_cyklu == -1) {
			return EXIT_FAILURE;
		}
		if (wynik_cyklu == 1) {
			return EXIT_SUCCESS;
		}
		if (wynik_cyklu == CYKL_EWAKUACJA) {
			continue;
		}
		i++;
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
	StanRobotnicy *robotnica = NULL;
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
		robotnica = znajdz_robotnice(stan, getpid());
		if (robotnica == NULL || robotnica->identyfikator != identyfikator) {
			fprintf(stderr, "[MROWKA %d] Brak poprawnej rejestracji.\n", identyfikator);
			odblokuj_stan(stan->id_semaforow);
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}

		int pojemnosc = stan->K_aktualne;
		tryb_szczegolowy = stan->tryb_szczegolowy;
		if (odblokuj_stan(stan->id_semaforow) == -1) {
			odlacz_pamiec(stan);
			return EXIT_FAILURE;
		}
		if (tryb_szczegolowy) {
			printf("[MROWKA %d] Dolaczono pamiec %d. Pojemnosc: %d\n", identyfikator, id_pamieci, pojemnosc);
		}
	}
	int wynik = pracuj_robotnica(identyfikator, Ei, stan, robotnica);
	if (stan != NULL) {
		if (odlacz_pamiec(stan) == -1) {
			wynik = EXIT_FAILURE;
		}
	}
	return wynik;
}

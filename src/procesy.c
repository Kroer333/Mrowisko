#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>

#include "semafory.h"
#include "procesy.h"
#include "kolejki.h"
#include "rozrod.h"
#include "zasoby.h"
#include "logi.h"
#include "spichlerz.h"
#include "szyby.h"
#include "rejestr.h"
#include "odzyskiwanie.h"

#define CZAS_ZAMKNIECIA 5

static sigset_t maska_glowna;
static sigset_t maska_potomka;
static sigset_t maska_oczekiwania;

static volatile sig_atomic_t odebrany_sygnal;
static volatile sig_atomic_t odebrany_kod;
static volatile sig_atomic_t odebrana_wartosc;

static void obsluz_sygnal(int sygnal, siginfo_t *informacje, void *kontekst) {
	(void)kontekst;
	odebrany_kod = informacje->si_code;
	odebrana_wartosc = informacje->si_code == SI_QUEUE ? informacje->si_value.sival_int : 0;
	odebrany_sygnal = sygnal;
}

int przygotuj_sygnaly_procesow(void) {
	const int sygnaly[] = {SIGCHLD, SYGNAL_ROZRODU, SIGINT, SIGTERM, SIGUSR1, SIGUSR2, SIGRTMIN, SIGALRM};
	if (sigemptyset(&maska_glowna) == -1) {
		perror("sigemptyset");
		return -1;
	}
	for (size_t i = 0; i < sizeof(sygnaly) / sizeof(sygnaly[0]); i++) {
		if (sigaddset(&maska_glowna, sygnaly[i]) == -1) {
			perror("sigaddset");
			return -1;
		}
	}
	if (sigprocmask(SIG_BLOCK, &maska_glowna, &maska_potomka) == -1) {
		perror("sigprocmask");
		return -1;
	}
	maska_oczekiwania = maska_potomka;
	for (size_t i = 0; i < sizeof(sygnaly) / sizeof(sygnaly[0]); i++) {
		if (sigdelset(&maska_oczekiwania, sygnaly[i]) == -1) {
			perror("sigdelset");
			return -1;
		}
	}
	if (sigaddset(&maska_potomka, SIGINT) == -1) {
		perror("sigaddset");
		return -1;
	}
	struct sigaction akcja = {0};
	akcja.sa_sigaction = obsluz_sygnal;
	akcja.sa_flags = SA_SIGINFO | SA_NOCLDSTOP;
	akcja.sa_mask = maska_glowna;

	for (size_t i = 0; i < sizeof(sygnaly) / sizeof(sygnaly[0]); i++) {
		if (sigaction(sygnaly[i], &akcja, NULL) == -1) {
			perror("sigaction");
			return -1;
		}
	}
	return 0;
}

static int oczekuj_na_sygnal(siginfo_t *informacje) {
	odebrany_sygnal = 0;
	while (odebrany_sygnal == 0) {
		if (sigsuspend(&maska_oczekiwania) == -1 && errno != EINTR) {
			return -1;
		}
	}
	*informacje = (siginfo_t){0};
	informacje->si_code = odebrany_kod;
	informacje->si_value.sival_int = odebrana_wartosc;
	return odebrany_sygnal;
}


static void przywroc_maske_potomka(void) {
	if (sigprocmask(SIG_SETMASK, &maska_potomka, NULL) == -1) {
		perror("sigprocmask");
		_exit(EXIT_FAILURE);
	}
}

static pid_t utworz_robotnice_pojedyncza(int numer, int id_pamieci, StanMrowiska *stan) {
	StanRobotnicy *robotnica = znajdz_wolne_miejsce(stan);
	if (robotnica == NULL) {
		fprintf(stderr, "[REJESTR] Brak wolnego miejsca dla robotnicy.\n");
		return -1;
	}
	char identyfikator[16];
	char pamiec[16];
	snprintf(identyfikator, sizeof(identyfikator), "%d", numer);
	snprintf(pamiec, sizeof(pamiec), "%d", id_pamieci);

	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		przywroc_maske_potomka();
		execl("./bin/mrowka", "mrowka", identyfikator, "--pamiec", pamiec, (char *)NULL);
		perror("execl");
		_exit(EXIT_FAILURE);
	}
	robotnica->identyfikator = numer;
	robotnica->etap = ROBOTNICA_POWIERZCHNIA;
	robotnica->pid = pid;
	return pid;
}

int utworz_robotnice(int M, int id_pamieci, StanMrowiska *stan) {
	int utworzone = 0;
	int id = stan->id_semaforow;
	fflush(stdout);
	for (int i = 0; i < M; i++) {
		if (zablokuj_stan(id) == -1) {
			break;
		}
		pid_t pid = utworz_robotnice_pojedyncza(i + 1, id_pamieci, stan);
		if (pid > 0) {
			utworzone++;
		}
		if (odblokuj_stan(id) == -1 || pid == -1) {
			break;
		}
	}
	return utworzone;
}

pid_t utworz_krolowa(int id_pamieci) {
	char pamiec[16];
	snprintf(pamiec, sizeof(pamiec), "%d", id_pamieci);
	fflush(stdout);
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		przywroc_maske_potomka();
		execl("./bin/krolowa", "krolowa", pamiec, (char *)NULL);
		perror("execl");
		_exit(EXIT_FAILURE);
	}
	return pid;
}

pid_t utworz_przyrode(void) {
	char rodzic[16];
	snprintf(rodzic, sizeof(rodzic), "%d", (int)getpid());
	fflush(stdout);
	pid_t pid = fork();
	if (pid == -1) {
		perror("fork");
		return -1;
	}
	if (pid == 0) {
		struct sigaction akcja = {0};
		akcja.sa_handler = SIG_DFL;
		if (sigemptyset(&akcja.sa_mask) == -1 || sigaction(SIGTERM, &akcja, NULL) == -1) {
			perror("sigaction");
			_exit(EXIT_FAILURE);
		}
		przywroc_maske_potomka();
		execl("./bin/przyroda", "przyroda", rodzic, "auto", (char *)NULL);
		perror("execl");
		_exit(EXIT_FAILURE);
	}
	return pid;
}

static int aktualizuj_populacje(StanMrowiska *stan, int liczba, pid_t zakonczona, int awaria) {
	int id = stan->id_semaforow;
	int wynik = 0;
	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	if (zakonczona > 0) {
		wynik = usun_zakonczona_robotnice(stan, zakonczona, awaria);
	}
	stan->liczba_robotnic = liczba;
	stan->start_robotnic_zakonczony = 1;
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	if (wynik == 1) {
		char wpis[128];
		snprintf(wpis, sizeof(wpis), "[ODZYSKIWANIE] Odzyskano zasoby po robotnicy PID %d.\n", (int)zakonczona);
		printf("%s", wpis);
		if (zapisz_log(wpis) == -1) {
			return -1;
		}
	}
	return wynik;
}

static int anuluj_inkubacje(StanMrowiska *stan) {
	if (zablokuj_stan(stan->id_semaforow) == -1) {
		return -1;
	}
	stan->liczba_larw = 0;
	return odblokuj_stan(stan->id_semaforow);
}

static int obsluz_rozrod(StanMrowiska *stan, int id_pamieci, int *utworzone, long long *nastepny) {
	int wynik = odbierz_zadanie_rozrodu(stan->id_kolejki);
	if (wynik == 1) {
		return 0;
	}
	if (wynik == -1) {
		return -1;
	}

	rlim_t limit;
	uintmax_t zajete;
	if (pobierz_limit_procesow(&limit) == -1 || policz_zadania_uzytkownika(&zajete) == -1) {
		return -1;
	}
	int dostepne = sprawdz_dostepnosc_procesow(1, limit, zajete) == 0;
	int id = stan->id_semaforow;
	fflush(stdout);

	if (zablokuj_stan(id) == -1) {
		return -1;
	}
	if (stan->liczba_larw != 1) {
		fprintf(stderr, "[ROZROD] Niepoprawna rezerwacja larwy.\n");
		odblokuj_stan(id);
		return -1;
	}
	stan->liczba_larw--;

	pid_t pid = -1;
	int numer = 0;
	if (dostepne && wolne_miejsca_legowe(stan) > 0) {
		if (*nastepny > INT_MAX) {
			fprintf(stderr, "[ROZROD] Wyczerpano identyfikatory robotnic.\n");
			odblokuj_stan(id);
			return -1;
		}
		numer = (int)*nastepny;
		pid = utworz_robotnice_pojedyncza(numer, id_pamieci, stan);
		if (pid > 0) {
			(*nastepny)++;
			(*utworzone)++;
			stan->liczba_robotnic = *utworzone;
		}
	}
	int populacja = stan->liczba_robotnic;
	if (odblokuj_stan(id) == -1) {
		return -1;
	}
	if (pid == -1) {
		return zapisz_log("[ROZROD] Anulowano wyleg robotnicy.\n");
	}

	char wpis[256];
	snprintf(wpis, sizeof(wpis), "[ROZROD] Wyleg robotnicy %d. PID: %d. Populacja: %d.\n", numer, (int)pid, populacja);
	if (stan->tryb_szczegolowy) {
		printf("%s", wpis);
	}
	return zapisz_log(wpis);
}

static int obsluz_zdarzenie_przyrody(StanMrowiska *stan, int sygnal, const siginfo_t *informacje) {
	char wpis[128];
	if (sygnal == SIGUSR1) {
		int przed, po;
		if (rozbuduj_spichlerz(stan, &przed, &po) == -1) {
			return -1;
		}
		snprintf(wpis, sizeof(wpis), "[PRZYRODA] Rozbudowa mrowiska: %d -> %d.\n", przed, po);
	} else if (sygnal == SIGUSR2) {
		int przed, po;
		if (zmniejsz_pojemnosc_spichlerza(stan, &przed, &po) == -1) {
			return -1;
		}
		snprintf(wpis, sizeof(wpis), "[PRZYRODA] Redukcja pojemnosci: %d -> %d.\n", przed, po);
	} else if (sygnal == SIGRTMIN) {
		int numer = informacje->si_value.sival_int;
		if (informacje->si_code != SI_QUEUE || numer < 1 || numer > LICZBA_SZYBOW) {
			fprintf(stderr, "[PRZYRODA] Niepoprawne zdarzenie zamkniecia szybu.\n");
			return 0;
		}
		int wynik = zamknij_szyb(stan, numer - 1);
		if (wynik == -1) {
			return -1;
		}
		if (wynik == SZYB_JUZ_ZAMKNIETY) {
			snprintf(wpis, sizeof(wpis), "[PRZYRODA] Szyb %d jest juz zamkniety.\n", numer);
		} else if (wynik == SZYB_OSTATNI_ZAMKNIETY) {
			alarm(CZAS_ZAMKNIECIA);
			snprintf(wpis, sizeof(wpis), "[PRZYRODA] Zamknieto ostatni szyb %d. Rozpoczeto odliczanie Tk: %d s.\n", numer, CZAS_ZAMKNIECIA);
		} else {
			snprintf(wpis, sizeof(wpis), "[PRZYRODA] Zamknieto szyb %d.\n", numer);
		}
	} else {
		return -1;
	}
	printf("%s", wpis);
	return zapisz_log(wpis);
}

static int zatrzymaj_potomka(pid_t pid) {
	if (pid <= 0) {
		return 0;
	}
	pid_t wynik;
	int status;
	do {
		wynik = waitpid(pid, &status, WNOHANG);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		if (errno == ECHILD) {
			return 0;
		}
		perror("waitpid");
		return -1;
	}
	if (wynik == 0 && kill(pid, SIGKILL) == -1 && errno != ESRCH) {
		perror("kill");
		return -1;
	}
	return 0;
}

static int awaryjne_zakonczenie(StanMrowiska *stan, pid_t krolowa, pid_t przyroda) {
	fprintf(stderr, "[MAIN] Rozpoczeto awaryjne zakonczenie symulacji.\n");
	alarm(0);
	if (zatrzymaj_potomka(przyroda) == -1) {
		fprintf(stderr, "[MAIN] Nie udalo sie zatrzymac przyrody.\n");
	}

	if (zatrzymaj_potomka(krolowa) == -1) {
		fprintf(stderr, "[MAIN] Nie udalo sie zatrzymac krolowej.\n");
	}
	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		if (zatrzymaj_potomka(stan->robotnice[i].pid) == -1) {
			fprintf(stderr, "[MAIN] Nie udalo sie zatrzymac robotnicy.\n");
		}
	}
	while (1) {
		pid_t pid = waitpid(-1, NULL, 0);
		if (pid > 0) {
			continue;
		}
		if (errno == EINTR) {
			continue;
		}
		if (errno != ECHILD) {
			perror("waitpid");
			return EXIT_FAILURE;
		}
		break;
	}
	for (int i = 0; i < stan->liczba_miejsc_robotnic; i++) {
		stan->robotnice[i] = (StanRobotnicy){0};
	}
	stan->liczba_robotnic = 0;
	stan->liczba_larw = 0;
	if (odtworz_rezerwacje(stan) == -1) {
		fprintf(stderr, "[MAIN] Nie udalo sie odtworzyc stanu zasobow.\n");
	}
	if (zapisz_log("[MAIN] Zakonczono symulacje awaryjnie.\n") == -1) {
		fprintf(stderr, "[MAIN] Nie udalo sie zapisac informacji o awarii.\n");
	}
	return EXIT_FAILURE;
}

int oczekuj_na_procesy(int utworzone, pid_t krolowa, pid_t przyroda, StanMrowiska *stan, int id_pamieci, int tryb_szczegolowy) {
	int wynik = EXIT_SUCCESS;
	int zatrzymanie = utworzone != stan->M_poczatkowe;
	int koniec_krolowej = 0;
	int koniec_przyrody = 0;
	long long nastepny = (long long)stan->M_poczatkowe + 1;

	if (krolowa < 0 || przyroda < 0 || utworzone != stan->M_poczatkowe) {
		return awaryjne_zakonczenie(stan, krolowa, przyroda);
	}
	if (aktualizuj_populacje(stan, utworzone, 0, 0) == -1) {
		return awaryjne_zakonczenie(stan, krolowa, przyroda);
	}

	while (utworzone > 0 || krolowa > 0 || przyroda > 0) {
		int status;
		pid_t pid;

		while (1) {
			pid = waitpid(-1, &status, WNOHANG);
			if (pid == 0) {
				break;
			}
			if (pid == -1) {
				if (errno == EINTR) {
					continue;
				}
				if (errno == ECHILD && utworzone == 0 && krolowa == 0 && przyroda == 0) {
					break;
				}
				perror("waitpid");
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
			int awaria = !WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS;
			if (pid == przyroda) {
				przyroda = 0;
				if (!koniec_przyrody || (awaria && !(WIFSIGNALED(status) && WTERMSIG(status) == SIGTERM))) {
					fprintf(stderr, "[MAIN] Przyroda zakonczyla prace niepoprawnie.\n");
					wynik = EXIT_FAILURE;
					zatrzymanie = 1;
				} else {
					printf("[MAIN] Przyroda zakonczyla prace.\n");
				}
				continue;
			}

			const char *nazwa = pid == krolowa ? "Krolowa" : "Mrowka";
			if (pid == krolowa) {
				krolowa = 0;
				if (anuluj_inkubacje(stan) == -1) {
					return awaryjne_zakonczenie(stan, krolowa, przyroda);
				}
			} else {
				utworzone--;
				int odzyskano = aktualizuj_populacje(stan, utworzone, pid, awaria);
				if (odzyskano == -1) {
					return awaryjne_zakonczenie(stan, krolowa, przyroda);
				}
				if (odzyskano == 1) {
					wynik = EXIT_FAILURE;
					zatrzymanie = 1;
				}
			}

			if (awaria) {
				fprintf(stderr, "[MAIN] %s %d zakonczyla prace niepoprawnie.\n", nazwa, (int)pid);
				wynik = EXIT_FAILURE;
				zatrzymanie = 1;
			} else if (tryb_szczegolowy) {
				printf("[MAIN] %s %d zakonczyla prace.\n", nazwa, (int)pid);
			}
		}

		if (zatrzymanie && krolowa > 0 && !koniec_krolowej && (!stan->zamknieto_mrowisko || stan->koniec_po_Tk)) {
			koniec_krolowej = 1;
			if (zakoncz_krolowa(stan->id_semaforow) == -1) {
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
		}

		if (przyroda > 0 && !koniec_przyrody && (zatrzymanie || stan->zamknieto_mrowisko || (utworzone == 0 && krolowa == 0))) {
			koniec_przyrody = 1;
			if (kill(przyroda, SIGTERM) == -1 && errno != ESRCH) {
				perror("kill");
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
		}
		if (utworzone == 0 && krolowa == 0 && przyroda == 0) {
			break;
		}
		if (!zatrzymanie && krolowa > 0) {
			if (obsluz_rozrod(stan, id_pamieci, &utworzone, &nastepny) == -1) {
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
		}

		siginfo_t informacje;
		int sygnal = oczekuj_na_sygnal(&informacje);
		if (sygnal == SIGALRM) {
			if (stan->zamknieto_mrowisko && !stan->koniec_po_Tk) {
				printf("[MAIN] Uplynal czas Tk. Konczenie pracy mrowiska.\n");
				if (zapisz_log("[MAIN] Uplynal czas Tk. Konczenie pracy mrowiska.\n") == -1) {
					wynik = EXIT_FAILURE;
				}
				if (uruchom_koniec_po_Tk(stan) == -1) {
					return awaryjne_zakonczenie(stan, krolowa, przyroda);
				}
				zatrzymanie = 1;
			}
			continue;
		}
		if (sygnal == -1) {
			if (errno == EINTR) {
				continue;
			}
			perror("sigsuspend");
			return awaryjne_zakonczenie(stan, krolowa, przyroda);
		}
		if (sygnal == SIGUSR1 || sygnal == SIGUSR2 || sygnal == SIGRTMIN) {
			if (!zatrzymanie && obsluz_zdarzenie_przyrody(stan, sygnal, &informacje) == -1) {
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
			continue;
		}

		if (sygnal == SIGINT || sygnal == SIGTERM) {
			if (zatrzymanie) {
				return awaryjne_zakonczenie(stan, krolowa, przyroda);
			}
			printf("[MAIN] Zatrzymywanie reprodukcji. Oczekiwanie na robotnice.\n");
			if (zapisz_log("[MAIN] Rozpoczeto kontrolowane zatrzymanie.\n") == -1) {
				wynik = EXIT_FAILURE;
			}
			zatrzymanie = 1;
		}
	}
	alarm(0);
	return wynik;
}

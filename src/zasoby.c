#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>

#include "zasoby.h"

int pobierz_limit_procesow(rlim_t *limit) {
	struct rlimit limity;
	if (getrlimit(RLIMIT_NPROC, &limity) == -1) {
		perror("getrlimit");
		return -1;
	}
	*limit = limity.rlim_cur;
	return 0;
}

void wyswietl_limit_procesow(rlim_t limit) {
	if (limit == RLIM_INFINITY) {
		printf("[ZASOBY] Brak limit RLIMIT_NPROC.\n");
	} else {
		printf("[ZASOBY] Limit procesow i watkow: %ju\n",
			(uintmax_t)limit);
	}
}

static int odczytaj_watki(const char *pid, uid_t uid, uintmax_t *liczba) {
	char sciezka[512];
	char wiersz[512];
	uintmax_t uid_procesu;
	uintmax_t watki;
	int znaleziono_uid = 0;
	int znaleziono_watki = 0;
	*liczba = 0;

	int dlugosc = snprintf(sciezka, sizeof(sciezka),
		"/proc/%s/status", pid);
	if (dlugosc < 0 || dlugosc >= (int)sizeof(sciezka)) {
		fprintf(stderr, "Niepoprawna sciezka procesu.\n");
		return -1;
	}

	FILE *plik = fopen(sciezka, "r");
	if (plik == NULL) {
		if (errno == ENOENT || errno == ESRCH) {
			return 0;
		}
		perror("fopen");
		return -1;
	}
	while (fgets(wiersz, sizeof(wiersz), plik) != NULL) {
		if (sscanf(wiersz, "Uid: %ju", &uid_procesu) == 1) {
			znaleziono_uid = 1;
		}
		if (sscanf(wiersz, "Threads: %ju", &watki) == 1) {
			znaleziono_watki = 1;
		}
		if (znaleziono_uid && znaleziono_watki) {
			break;
		}
	}

	if (ferror(plik)) {
		int blad = errno;
		fclose(plik);
		if (blad == ENOENT || blad == ESRCH) {
			return 0;
		}
		errno = blad;
		perror("fgets");
		return -1;
	}
	if (fclose(plik) == EOF) {
		perror("fclose");
		return -1;
	}
	if (!znaleziono_uid || !znaleziono_watki) {
		fprintf(stderr, "Niekompletny status procesu %s.\n", pid);
		return -1;
	}
	if (uid_procesu == (uintmax_t)uid) {
		*liczba = watki;
	}

	return 0;
}

int policz_zadania_uzytkownika(uintmax_t *liczba) {
	DIR *katalog = opendir("/proc");
	if (katalog == NULL) {
		perror("opendir");
		return -1;
	}

	uid_t uid = getuid();
	struct dirent *wpis;
	int wynik = 0;
	*liczba = 0;

	while (1) {
		errno = 0;
		wpis = readdir(katalog);
		if (wpis == NULL) {
			if (errno != 0) {
				perror("readdir");
				wynik = -1;
			}
			break;
		}
		if (strspn(wpis->d_name, "0123456789") !=
			strlen(wpis->d_name)) {
			continue;
		}
		uintmax_t watki;
		if (odczytaj_watki(wpis->d_name, uid, &watki) == -1) {
			wynik = -1;
			break;
		}
		*liczba += watki;
	}
	if (closedir(katalog) == -1) {
		perror("closedir");
		return -1;
	}
	return wynik;
}

int sprawdz_dostepnosc_procesow(uintmax_t wymagane, rlim_t limit, uintmax_t zajete) {
	if (limit == RLIM_INFINITY) {
		return 0;
	}
	uintmax_t dostepne = 0;
	if ((uintmax_t)limit > zajete) {
		dostepne = (uintmax_t)limit - zajete;
	}
	if (wymagane > dostepne) {
		fprintf(stderr, "[ZASOBY] Za malo wolnych miejsc: wymagane %ju, dostepne %ju.\n", wymagane, dostepne);
		return -1;
	}
	return 0;
}

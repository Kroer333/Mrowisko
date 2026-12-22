#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#include "logi.h"

static int zablokuj_log(int plik) {
	struct flock blokada = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 0
	};
	int wynik;

	do {
		wynik = fcntl(plik, F_SETLKW, &blokada);
	} while (wynik == -1 && errno == EINTR);
	if (wynik == -1) {
		perror("fcntl");
		return -1;
	}
	return 0;
}

int zapisz_log(const char *komunikat) {
	struct timespec czas;
	if (clock_gettime(CLOCK_REALTIME, &czas) == -1) {
		perror("clock_gettime");
		return -1;
	}
	struct tm *czas_lokalny = localtime(&czas.tv_sec);

	if (czas_lokalny == NULL) {
		perror("localtime");
		return -1;
	}

	char data[32];
	if (strftime(data, sizeof(data), "%Y-%m-%d %H:%M:%S",
		czas_lokalny) == 0) {
		fprintf(stderr, "Blad formatowania czasu.\n");
		return -1;
	}

	char wpis[1024];
	int dlugosc = snprintf(wpis, sizeof(wpis), "[%s.%03ld] [PID: %d] %s", data, czas.tv_nsec / 1000000L, (int)getpid(), komunikat);

	if (dlugosc < 0 || dlugosc >= (int)sizeof(wpis)) {
		fprintf(stderr, "Niepoprawna dlugosc wpisu logu.\n");
		return -1;
	}

	int plik = open("mrowisko.log", O_WRONLY | O_CREAT | O_APPEND,
		S_IRUSR | S_IWUSR);
	if (plik == -1) {
		perror("open");
		return -1;
	}

	if (zablokuj_log(plik) == -1) {
		if (close(plik) == -1) {
			perror("close");
		}
		return -1;
	}
	size_t zapisano = 0;
	int wynik = 0;

	while (zapisano < (size_t)dlugosc) {
		ssize_t liczba = write(plik, wpis + zapisano, (size_t)dlugosc - zapisano);
		if (liczba == -1 && errno == EINTR) {
			continue;
		}
		if (liczba <= 0) {
			if (liczba == 0) {
				errno = EIO;
			}
			perror("write");
			wynik = -1;
			break;
		}
		zapisano += (size_t)liczba;
	}
	if (close(plik) == -1) {
		perror("close");
		return -1;
	}
	return wynik;
}

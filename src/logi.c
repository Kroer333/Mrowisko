#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>

#include "logi.h"

int zapisz_log(const char *komunikat) {
	int plik = open("mrowisko.log", O_WRONLY | O_CREAT | O_APPEND,
		S_IRUSR | S_IWUSR);
	if (plik == -1) {
		perror("open");
		return -1;
	}

	size_t dlugosc = strlen(komunikat);
	size_t zapisano = 0;
	int wynik = 0;

	while (zapisano < dlugosc) {
		ssize_t liczba = write(plik, komunikat + zapisano,
			dlugosc - zapisano);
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

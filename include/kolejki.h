#ifndef KOLEJKI_H
#define KOLEJKI_H

#include <signal.h>

#define KOMUNIKAT_ROZRODU 1L
#define SYGNAL_ROZRODU (SIGRTMIN + 1)

typedef struct {
	long typ;
	int liczba;
} KomunikatRozrodu;

int utworz_kolejke(int *id);
int wyslij_zadanie_rozrodu(int id);
int odbierz_zadanie_rozrodu(int id);
int usun_kolejke(int id);

#endif

#ifndef KOLEJKI_H
#define KOLEJKI_H

#define KOMUNIKAT_ROZRODU 1L

typedef struct {
	long typ;
	int liczba;
} KomunikatRozrodu;

int utworz_kolejke(int *id);
int wyslij_zadanie_rozrodu(int id);
int odbierz_zadanie_rozrodu(int id);
int usun_kolejke(int id);

#endif

#ifndef SPICHLERZ_H
#define SPICHLERZ_H

#include "stan.h"

#define SPICHLERZ_PRZEKROCZONO_CZAS (-2)

int wejdz_do_spichlerza(StanMrowiska *stan, int Tc, int *numer);
int opusc_spichlerz(StanMrowiska *stan);
int rozbuduj_spichlerz(StanMrowiska *stan, int *przed, int *po);
int zmniejsz_pojemnosc_spichlerza(StanMrowiska *stan, int *przed, int *po);
int oczekuj_na_wyladunek(StanMrowiska *stan, int Di);
int opusc_spichlerz_po_wyjsciu(StanMrowiska *stan);

#endif

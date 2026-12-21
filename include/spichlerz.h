#ifndef SPICHLERZ_H
#define SPICHLERZ_H

#include "stan.h"

#define SPICHLERZ_PRZEKROCZONO_CZAS (-2)

int wejdz_do_spichlerza(StanMrowiska *stan, int Tc, int *numer, StanRobotnicy *robotnica);
int opusc_spichlerz(StanMrowiska *stan, StanRobotnicy *robotnica);
int rozbuduj_spichlerz(StanMrowiska *stan, int *przed, int *po);
int zmniejsz_pojemnosc_spichlerza(StanMrowiska *stan, int *przed, int *po);
int oczekuj_na_wyladunek(StanMrowiska *stan, int Di_ms, StanRobotnicy *robotnica);
int opusc_spichlerz_po_wyjsciu(StanMrowiska *stan, StanRobotnicy *robotnica);
int odswiez_blokady_spichlerza(StanMrowiska *stan);

#endif

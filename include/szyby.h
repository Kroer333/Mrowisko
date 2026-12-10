#ifndef SZYBY_H
#define SZYBY_H

#include "stan.h"

int wejdz_do_szybu(StanSzybu *szyb, KierunekSzybu kierunek);
int opusc_szyb(StanSzybu *szyb, KierunekSzybu kierunek);
int wybierz_szyb(const StanMrowiska *stan, KierunekSzybu kierunek, int *numer);
int odswiez_blokady_szybow(StanMrowiska *stan);
int zajmij_szyb_wyjsciowy(StanMrowiska *stan);
int zwolnij_szyb(StanMrowiska *stan, int numer, KierunekSzybu kierunek, int *nowa_przepustowosc);

#endif

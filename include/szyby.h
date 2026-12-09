#ifndef SZYBY_H
#define SZYBY_H

#include "stan.h"

int wejdz_do_szybu(StanSzybu *szyb, KierunekSzybu kierunek);
int opusc_szyb(StanSzybu *szyb, KierunekSzybu kierunek);
int wybierz_szyb(const StanMrowiska *stan, KierunekSzybu kierunek, int *numer);

#endif

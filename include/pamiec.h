#ifndef PAMIEC_H
#define PAMIEC_H

#include "stan.h"

int utworz_pamiec(int *id, StanMrowiska **stan, int M, int K);
int zwolnij_pamiec(int id, StanMrowiska *stan);
int dolacz_pamiec(int id, StanMrowiska **stan);
int odlacz_pamiec(StanMrowiska *stan);

#endif

#ifndef ODZYSKIWANIE_H
#define ODZYSKIWANIE_H

#include "stan.h"

int odtworz_rezerwacje(StanMrowiska *stan);
int usun_zakonczona_robotnice(StanMrowiska *stan, pid_t pid, int awaria);

#endif

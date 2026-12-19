#ifndef PROCESY_H
#define PROCESY_H

#include <sys/types.h>

#include "stan.h"

int przygotuj_sygnaly_procesow(void);
int utworz_robotnice(int M, int id_pamieci, StanMrowiska *stan);
pid_t utworz_krolowa(int id_pamieci);
int oczekuj_na_procesy(int utworzone, pid_t krolowa, pid_t przyroda, StanMrowiska *stan, int id_pamieci, int tryb_szczegolowy);
pid_t utworz_przyrode(void);

#endif

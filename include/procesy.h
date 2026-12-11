#ifndef PROCESY_H
#define PROCESY_H

#include <sys/types.h>

int utworz_robotnice(int M, int id_pamieci);
pid_t utworz_krolowa(int id_pamieci);
int oczekuj_na_procesy(int utworzone, pid_t krolowa, int id_semaforow, int tryb_szczegolowy);

#endif

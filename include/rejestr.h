#ifndef REJESTR_H
#define REJESTR_H

#include "stan.h"

StanRobotnicy *znajdz_wolne_miejsce(StanMrowiska *stan);
StanRobotnicy *znajdz_robotnice(StanMrowiska *stan, pid_t pid);
int policz_zarejestrowane_robotnice(const StanMrowiska *stan);
int wyrejestruj_robotnice(StanMrowiska *stan, pid_t pid);

#endif

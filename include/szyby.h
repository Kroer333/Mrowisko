#ifndef SZYBY_H
#define SZYBY_H

#include "stan.h"

#define SZYB_JUZ_ZAMKNIETY 1
#define SZYB_OSTATNI_ZAMKNIETY 2
#define SZYB_KONIEC_PO_TK -2

int wejdz_do_szybu(StanSzybu *szyb, KierunekSzybu kierunek);
int opusc_szyb(StanSzybu *szyb, KierunekSzybu kierunek);
int wybierz_szyb(const StanMrowiska *stan, KierunekSzybu kierunek, int *numer);
int odswiez_blokady_szybow(StanMrowiska *stan);
int zajmij_szyb_wyjsciowy(StanMrowiska *stan, StanRobotnicy *robotnica);
int zwolnij_szyb(StanMrowiska *stan, int numer, KierunekSzybu kierunek, int *nowa_przepustowosc, StanRobotnicy *robotnica);
int policz_otwarte_szyby(const StanMrowiska *stan);
int zamknij_szyb(StanMrowiska *stan, int numer);
int uruchom_koniec_po_Tk(StanMrowiska *stan);

#endif

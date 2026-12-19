#ifndef PARAMETRY_H
#define PARAMETRY_H

int wczytaj_liczbe(const char *tekst, int *wartosc);
int wczytaj_parametry(int argc, char *argv[], int *M, int *K, int *tryb_szczegolowy, int *tryb_przyrody);
int wczytaj_parametry_robotnicy(int argc, char *argv[], int *identyfikator, int *Ei, int *id_pamieci);

#endif

#ifndef SEMAFORY_H
#define SEMAFORY_H

int utworz_semafory(int *id);
int usun_semafory(int id);
int zablokuj_stan(int id);
int odblokuj_stan(int id);
int zablokuj_stan_gdy_wolne(int id, int Tc);
int ustaw_blokade_wejscia(int id, int wartosc);
int zablokuj_stan_gdy_wyjscie(int id);
int ustaw_blokady_szybow(int id, int wejscie, int wyjscie);
int oczekuj_na_koniec_krolowej(int id, int Tink);
int zakoncz_krolowa(int id);
int ustaw_blokade_ewakuacji(int id, int wartosc);
int zablokuj_stan_gdy_ewakuacja(int id, int Di_ms);

#endif

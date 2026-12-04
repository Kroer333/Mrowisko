#ifndef ZASOBY_H
#define ZASOBY_H

#include <sys/resource.h>
#include <stdint.h>

int pobierz_limit_procesow(rlim_t *limit);
void wyswietl_limit_procesow(rlim_t limit);
int policz_zadania_uzytkownika(uintmax_t *liczba);

#endif

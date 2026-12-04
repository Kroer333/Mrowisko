#ifndef ZASOBY_H
#define ZASOBY_H

#include <sys/resource.h>

int pobierz_limit_procesow(rlim_t *limit);
void wyswietl_limit_procesow(rlim_t limit);

#endif

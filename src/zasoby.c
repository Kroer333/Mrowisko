#include <stdio.h>
#include <stdint.h>
#include "zasoby.h"

int pobierz_limit_procesow(rlim_t *limit) {
	struct rlimit limity;
	if (getrlimit(RLIMIT_NPROC, &limity) == -1) {
		perror("getrlimit");
		return -1;
	}
	*limit = limity.rlim_cur;
	return 0;
}

void wyswietl_limit_procesow(rlim_t limit) {
	if (limit == RLIM_INFINITY) {
		printf("[ZASOBY] Brak limit RLIMIT_NPROC.\n");
	} else {
		printf("[ZASOBY] Limit procesow i watkow: %ju\n",
			(uintmax_t)limit);
	}
}

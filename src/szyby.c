#include <stdio.h>

#include "szyby.h"

int wejdz_do_szybu(StanSzybu *szyb, KierunekSzybu kierunek) {
	if (kierunek != SZYB_DO_WNETRZA && kierunek != SZYB_NA_POWIERZCHNIE) {
		fprintf(stderr, "[SZYB] Niepoprawny kierunek ruchu.\n");
		return -1;
	}
	if (szyb->przepustowosc <= 0 ||
		szyb->liczba_w_szybie < 0) {
		fprintf(stderr, "[SZYB] Niepoprawny stan szybu.\n");
		return -1;
	}
	if (!szyb->otwarty) {
		return 1;
	}
	if (szyb->liczba_w_szybie > 0 &&
		szyb->kierunek != kierunek) {
		return 1;
	}
	if (szyb->liczba_w_szybie >= szyb->przepustowosc) {
		return 1;
	}
	szyb->kierunek = kierunek;
	szyb->liczba_w_szybie++;
	return 0;
}

int opusc_szyb(StanSzybu *szyb, KierunekSzybu kierunek) {
	if (szyb->liczba_w_szybie <= 0 ||
		szyb->kierunek != kierunek) {
		fprintf(stderr, "[SZYB] Niepoprawne opuszczenie szybu.\n");
		return -1;
	}
	szyb->liczba_w_szybie--;
	if (szyb->liczba_w_szybie == 0) {
		szyb->kierunek = SZYB_BEZ_KIERUNKU;
	}
	return 0;
}

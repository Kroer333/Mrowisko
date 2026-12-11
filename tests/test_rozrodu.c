#include <stdio.h>
#include <stdlib.h>

#include "rozrod.h"

int main(void) {
	StanMrowiska stan = {0};
	stan.K_poczatkowe = 4;
	stan.K_aktualne = 4;
	stan.liczba_robotnic = 10;

	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.start_robotnic_zakonczony = 1;
	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.liczba_robotnic = 5;
	if (wolne_miejsca_legowe(&stan) != 3) {
		return EXIT_FAILURE;
	}
	stan.liczba_larw = 1;
	if (wolne_miejsca_legowe(&stan) != 2) {
		return EXIT_FAILURE;
	}
	stan.K_aktualne = 2;
	if (wolne_miejsca_legowe(&stan) != 1) {
		return EXIT_FAILURE;
	}
	stan.liczba_larw = 2;
	if (wolne_miejsca_legowe(&stan) != 0) {
		return EXIT_FAILURE;
	}
	stan.K_aktualne = 8;
	stan.liczba_larw = 0;
	stan.liczba_robotnic = 7;
	if (wolne_miejsca_legowe(&stan) != 1) {
		return EXIT_FAILURE;
	}
	printf("[TEST] Kontrola pojemnosci komory legowej dziala poprawnie.\n");
	return EXIT_SUCCESS;
}

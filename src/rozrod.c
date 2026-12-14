#include "rozrod.h"

int wolne_miejsca_legowe(const StanMrowiska *stan) {
	if (!stan->start_robotnic_zakonczony || stan->zamknieto_mrowisko) {
		return 0;
	}
	long long limit_populacji = 2LL * stan->K_poczatkowe;
	long long wolne_w_populacji = limit_populacji - stan->liczba_robotnic - stan->liczba_larw;
	int wolne_w_komorze = stan->K_aktualne - stan->liczba_larw;
	if (wolne_w_populacji <= 0 || wolne_w_komorze <= 0) {
		return 0;
	}
	if (wolne_w_populacji < wolne_w_komorze) {
		return (int)wolne_w_populacji;
	}
	return wolne_w_komorze;
}

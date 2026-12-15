#ifndef STAN_H
#define STAN_H

#include <sys/types.h>

#define LICZBA_SZYBOW 3
#define POCZATKOWA_PRZEPUSTOWOSC_SZYBU 2
#define MIN_PRZEPUSTOWOSC_SZYBU 1
#define MAKS_PRZEPUSTOWOSC_SZYBU 3

typedef enum {
	SZYB_BEZ_KIERUNKU,
	SZYB_DO_WNETRZA,
	SZYB_NA_POWIERZCHNIE
} KierunekSzybu;

typedef struct {
	int otwarty;
	int przepustowosc;
	int liczba_w_szybie;
	KierunekSzybu kierunek;
} StanSzybu;

typedef enum {
	ROBOTNICA_POWIERZCHNIA = 0,
	ROBOTNICA_SPICHLERZ,
	ROBOTNICA_WYCHODZI,
	ROBOTNICA_OCZEKUJE_NA_WYJSCIE,
	ROBOTNICA_SZYB_WEJSCIOWY,
	ROBOTNICA_SZYB_WYJSCIOWY = ROBOTNICA_SZYB_WEJSCIOWY + LICZBA_SZYBOW
} EtapRobotnicy;

typedef struct {
	pid_t pid;
	int identyfikator;
	int etap;
} StanRobotnicy;

typedef struct {
	int M_poczatkowe;
	int liczba_robotnic;
	int liczba_larw;
	int start_robotnic_zakonczony;
	int K_poczatkowe;
	int K_aktualne;
	int liczba_w_spichlerzu;
	int liczba_wychodzacych;
	int zamknieto_mrowisko;
	int koniec_po_Tk;
	int id_semaforow;
	int id_kolejki;
	int oczekujace_na_wyjscie;
	int tryb_szczegolowy;
	StanSzybu szyby[LICZBA_SZYBOW];
	int liczba_miejsc_robotnic;
	StanRobotnicy robotnice[];
} StanMrowiska;

#endif

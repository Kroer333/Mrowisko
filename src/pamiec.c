#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdint.h>

#include "pamiec.h"

int utworz_pamiec(int *id, StanMrowiska **stan, int M, int K) {
	if (M <= 0 || (size_t)M > (SIZE_MAX - sizeof(StanMrowiska)) / sizeof(StanRobotnicy)) {
		fprintf(stderr, "[PAMIEC] Niepoprawny rozmiar rejestru robotnic.\n");
		return -1;
	}
	size_t rozmiar = sizeof(StanMrowiska) + (size_t)M * sizeof(StanRobotnicy);
	*id = shmget(IPC_PRIVATE, rozmiar, IPC_CREAT | 0600);

	if (*id == -1) {
		perror("shmget");
		return -1;
	}
	void *adres = shmat(*id, NULL, 0);
	if (adres == (void *)-1) {
		perror("shmat");
		if (shmctl(*id, IPC_RMID, NULL) == -1) {
			perror("shmctl");
		}
		return -1;
	}
	*stan = adres;
	(*stan)->M_poczatkowe = M;
	(*stan)->liczba_robotnic = 0;
	(*stan)->liczba_larw = 0;
	(*stan)->start_robotnic_zakonczony = 0;
	(*stan)->K_poczatkowe = K;
	(*stan)->K_aktualne = K;
	(*stan)->liczba_w_spichlerzu = 0;
	(*stan)->liczba_wychodzacych = 0;
	(*stan)->zamknieto_mrowisko = 0;
	(*stan)->koniec_po_Tk = 0;
	(*stan)->id_semaforow = -1;
	(*stan)->id_kolejki = -1;
	(*stan)->oczekujace_na_wyjscie = 0;
	(*stan)->tryb_szczegolowy = 0;

	for (int i = 0; i < LICZBA_SZYBOW; i++) {
		(*stan)->szyby[i].otwarty = 1;
		(*stan)->szyby[i].przepustowosc = POCZATKOWA_PRZEPUSTOWOSC_SZYBU;
		(*stan)->szyby[i].liczba_w_szybie = 0;
		(*stan)->szyby[i].kierunek = SZYB_BEZ_KIERUNKU;
	}
	(*stan)->liczba_miejsc_robotnic = M;
	for (int i = 0; i < M; i++) {
		(*stan)->robotnice[i].pid = 0;
		(*stan)->robotnice[i].identyfikator = 0;
		(*stan)->robotnice[i].etap = ROBOTNICA_POWIERZCHNIA;
	}

	return 0;
}

int zwolnij_pamiec(int id, StanMrowiska *stan) {
	int wynik = 0;
	if (shmctl(id, IPC_RMID, NULL) == -1) {
		perror("shmctl");
		wynik = -1;
	}
	if (shmdt(stan) == -1) {
		perror("shmdt");
		wynik = -1;
	}
	return wynik;
}

int dolacz_pamiec(int id, StanMrowiska **stan) {
	void *adres = shmat(id, NULL, 0);
	if (adres == (void *)-1) {
		perror("shmat");
		return -1;
	}
	*stan = adres;
	return 0;
}

int odlacz_pamiec(StanMrowiska *stan) {
	if (shmdt(stan) == -1) {
		perror("shmdt");
		return -1;
	}
	return 0;
}

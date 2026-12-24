#!/bin/bash
set -euo pipefail
set +m
export LC_ALL=C

projekt=$(pwd -P)
source "$projekt/tests/pomocnicze.sh"
katalog=$(mktemp -d)
pid=""


sprzataj() {
	local kod=$?
	set +e
	if [[ -n "$pid" ]]; then
		kill -CONT "$pid" 2>/dev/null
		kill -TERM "$pid" 2>/dev/null
		for ((i = 0; i < 15; i++)); do
			kill -0 -- "-$pid" 2>/dev/null || break
			sleep 1
		done
		if kill -0 -- "-$pid" 2>/dev/null; then
			kill -KILL -- "-$pid" 2>/dev/null
			echo "[TEST] Wymuszone zatrzymanie. Sprawdz zasoby IPC." >&2
		fi
		wait "$pid" 2>/dev/null
	fi
	if [[ "$kod" -eq 0 ]]; then
		rm -rf -- "$katalog"
	else
		echo "[TEST] Logi diagnostyczne: $katalog" >&2
	fi
}

oczekuj_na_wpis() {
	local koniec=$((SECONDS + 30))
	until grep -Fq "$1" mrowisko.log 2>/dev/null; do
		kill -0 "$pid" 2>/dev/null || blad "Przedwczesne zakonczenie symulacji."
		(( SECONDS < koniec )) || blad "Brak wpisu: $1"
		sleep 0.1
	done
}


trap sprzataj EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ln -s "$projekt/bin" "$katalog/bin"
cd "$katalog"

uruchom_probe() {
	local M="$1"
	local K="$2"
	local tryb="$3"

	echo "[TEST] Proba obciazeniowa M=$M, K=$K"

	setsid stdbuf -oL -eL ./bin/main "$M" "$K" --verbose --bez-przyrody > terminal.log 2>&1 &
	pid=$!

	oczekuj_na_wpis '[KROLOWA] Rozpoczela prace.'
	oczekuj_na_wpis 'Wchodzi do spichlerza.'

	if [[ "$tryb" == "dynamiczna" ]]; then
		kill -USR1 "$pid"
		oczekuj_na_wpis '[PRZYRODA] Rozbudowa mrowiska:'

		kill -USR2 "$pid"
		oczekuj_na_wpis '[PRZYRODA] Redukcja pojemnosci:'

		./bin/przyroda "$pid" zamknij 1
		oczekuj_na_wpis '[PRZYRODA] Zamknieto szyb 1.'

		local koniec=$((SECONDS + 30))
		until awk '
			/\[PRZYRODA\] Zamknieto szyb 1\./ {zamknieto = 1}
			zamknieto && /Zakonczyla cykl transportowy\./ {ok = 1}
			END {exit !ok}
		' mrowisko.log; do
			kill -0 "$pid" 2>/dev/null || blad "Przedwczesne zakonczenie symulacji."
			(( SECONDS < koniec )) || blad "Brak cyklu po zamknieciu szybu."
			sleep 0.1
		done
	else
		oczekuj_na_wpis "Zajetosc po rezerwacji miejsca: $K."
		oczekuj_na_wpis 'Przekroczono czas oczekiwania Tc:'
		oczekuj_na_wpis 'Zakonczyla cykl transportowy.'
	fi

	kill -TERM "$pid"

	local limit=$((SECONDS + 120))
	while kill -0 "$pid" 2>/dev/null; do
		(( SECONDS < limit )) || blad "Przekroczono czas zakonczenia symulacji."
		sleep 1
	done

	wait "$pid" || blad "Niepoprawny kod zakonczenia symulacji."

	if kill -0 -- "-$pid" 2>/dev/null; then
		blad "Pozostaly procesy symulacji."
	fi
	pid=""

	awk -v m="$M" '
		match($0, /\[MROWKA [0-9]+\] Rozpoczeto prace\./) {
			id = substr($0, RSTART + 8, RLENGTH) + 0
			if (id >= 1 && id <= m) start[id]++
		}
		END {
			for (i = 1; i <= m; i++) {
				if (start[i] != 1) exit 1
			}
		}
	' mrowisko.log || blad "Niepoprawna liczba uruchomionych robotnic."

	if [[ "$tryb" == "stala" ]]; then
		awk -v k="$K" '
			/Zajetosc po rezerwacji miejsca:/ {
				zajetosc = $NF + 0
				liczba++
				if (zajetosc < 1 || zajetosc > k) blad = 1
				if (zajetosc == k) pelny = 1
			}
			END {exit (blad || liczba == 0 || !pelny) ? 1 : 0}
		' mrowisko.log || blad "Niepoprawna zajetosc spichlerza."

		echo "[TEST] Przestrzeganie pojemnosci spichlerza: OK"
	fi

	for komunikat in \
		'Koncowa populacja robotnic: 0' \
		'Koncowa liczba larw: 0' \
		'Koncowa zajetosc spichlerza: 0' \
		'Koncowa liczba zarejestrowanych robotnic: 0' \
		'Oczekujace na wyjscie: 0' \
		'Liczba wychodzacych robotnic: 0'; do

		grep -Fxq "[MAIN] $komunikat" terminal.log || blad "$komunikat"
	done

	for i in 1 2 3; do
		grep -Fxq "[SZYB $i] Koncowa zajetosc: 0, kierunek: 0" terminal.log || blad "Nieoprozniony szyb $i."
	done

	sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
	sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
	sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '

	mv terminal.log "terminal_$M.log"
	mv mrowisko.log "mrowisko_$M.log"

	echo "[TEST] Proba obciazeniowa M=$M, K=$K: OK"
}

uruchom_probe 30 5 stala
uruchom_probe 60 20 dynamiczna

echo "[TEST] Testy obciazeniowe zaliczone."

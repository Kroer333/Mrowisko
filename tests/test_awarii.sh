#!/bin/bash
set -euo pipefail
set +m
export LC_ALL=C

projekt=$(pwd -P)
source "$projekt/tests/pomocnicze.sh"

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
	local koniec=$((SECONDS + 15))
	until grep -Fq "$1" mrowisko.log 2>/dev/null; do
		kill -0 "$pid" 2>/dev/null || blad "Przedwczesne zakonczenie symulacji."
		(( SECONDS < koniec )) || blad "Brak wpisu: $1"
		sleep 0.1
	done
}

sprawdz_stan_koncowy() {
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

	echo "[TEST] Koncowy stan mrowiska: OK"

	sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
	sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
	sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '

	echo "[TEST] Usuniecie zasobow IPC: OK"
}

uruchom_probe() (
	local tryb="$1"
	local czas
	local pid_robotnicy=""
	katalog=$(mktemp -d)
	pid=""

	trap sprzataj EXIT
	trap 'exit 130' INT
	trap 'exit 143' TERM
	ln -s "$projekt/bin" "$katalog/bin"
	cd "$katalog"

	setsid stdbuf -oL -eL ./bin/main 15 7 --verbose --bez-przyrody > terminal.log 2>&1 &
	pid=$!

	if [[ "$tryb" == "robotnica" ]]; then
		oczekuj_na_wpis 'Wchodzi do spichlerza.'

		local id_pamieci
		id_pamieci=$(awk '/^\[PAMIEC\] Utworzono segment o ID:/ {print $NF; exit}' terminal.log)

		[[ "$id_pamieci" =~ ^[0-9]+$ ]] || blad "Niepoprawne ID pamieci."

		pid_robotnicy=$(timeout 20s ./bin/test_awarii_robotnicy "$id_pamieci" "$pid") || blad "Nie wymuszono awarii robotnicy."

		echo "[TEST] Wymuszono awarie robotnicy PID $pid_robotnicy."
		oczekuj_na_wpis "[ODZYSKIWANIE] Odzyskano zasoby po robotnicy PID $pid_robotnicy."
		czas=60
	else
		oczekuj_na_wpis '[KROLOWA] Rozpoczela prace.'
		oczekuj_na_wpis 'Wchodzi do spichlerza.'

		kill -TERM "$pid"
		oczekuj_na_wpis '[MAIN] Rozpoczeto kontrolowane zatrzymanie.'
		kill -TERM "$pid"
		czas=15
	fi

	local limit=$((SECONDS + czas))
	while kill -0 "$pid" 2>/dev/null; do
		(( SECONDS < limit )) || blad "Przekroczono czas zakonczenia symulacji."
		sleep 0.1
	done

	local kod=0
	wait "$pid" || kod=$?

	if kill -0 -- "-$pid" 2>/dev/null; then
		blad "Pozostaly procesy symulacji."
	fi
	pid=""

	[[ "$kod" -eq 1 ]] || blad "Niepoprawny kod zakonczenia: $kod"

	if [[ "$tryb" == "robotnica" ]]; then
		grep -Fxq "[MAIN] Mrowka $pid_robotnicy zakonczyla prace niepoprawnie." terminal.log || blad "Nie wykryto awarii robotnicy."
		echo "[TEST] Odzyskanie zasobow robotnicy: OK"
	else
		grep -Fq '[MAIN] Zakonczono symulacje awaryjnie.' mrowisko.log || blad "Brak informacji o awaryjnym zakonczeniu."
		echo "[TEST] Awaryjne zakonczenie procesow: OK"
	fi

	sprawdz_stan_koncowy
)

uruchom_probe robotnica
uruchom_probe zakonczenie

echo "[TEST] Testy sytuacji awaryjnych zaliczone."

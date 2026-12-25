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

trap sprzataj EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ln -s "$projekt/bin" "$katalog/bin"
cd "$katalog"

sprawdz_odrzucenie() {
	local kod=0
	local koniec=$((SECONDS + 10))

	while kill -0 "$pid" 2>/dev/null; do
		(( SECONDS < koniec )) || blad "Nie odrzucono symulacji."
		sleep 0.1
	done

	wait "$pid" || kod=$?

	if kill -0 -- "-$pid" 2>/dev/null; then
		blad "Pozostaly procesy symulacji."
	fi
	pid=""

	[[ "$kod" -eq 1 ]] || blad "Niepoprawny kod zakonczenia: $kod"

	if grep -Eq '^\[(PAMIEC|SEMAFORY|KOLEJKA)\] Utworzono' terminal.log; then
		blad "Utworzono IPC pomimo niepoprawnego uruchomienia."
	fi
}

sprawdz_parametry() {
	local komunikat="$1"
	shift

	setsid stdbuf -oL -eL ./bin/main "$@" > terminal.log 2>&1 &
	pid=$!

	sprawdz_odrzucenie

	grep -Fxq "$komunikat" terminal.log || blad "Niepoprawna walidacja: $*"
	echo "[TEST] Odrzucenie parametrow $*: OK"
}

sprawdz_limit() {
	local wymagane="$1"
	shift

	setsid bash -c '
		ulimit -S -u 1 || exit 125
		exec stdbuf -oL -eL ./bin/main 3 1 "$@"
	' bash "$@" > terminal.log 2>&1 &
	pid=$!

	sprawdz_odrzucenie

	grep -Fxq '[ZASOBY] Limit procesow i watkow: 1' terminal.log || blad "Nie odczytano limitu systemowego."
	grep -Fxq "[ZASOBY] Za malo wolnych miejsc: wymagane $wymagane, dostepne 0." terminal.log || blad "Niepoprawne obliczenie wymaganych zasobow."

	echo "[TEST] Limit systemowy, wymagane $wymagane procesow: OK"
}

sprawdz_parametry "Niepoprawna liczba robotnic." 0 1
sprawdz_parametry "Niepoprawna liczba robotnic." -5 1
sprawdz_parametry "Niepoprawna liczba robotnic." abc 1
sprawdz_parametry "Niepoprawna liczba robotnic." 999999999999999999999 1
sprawdz_parametry "Niepoprawna pojemnosc spichlerza." 10 0
sprawdz_parametry "Pojemnosc musi spelniac warunek K < M/2." 10 5
sprawdz_parametry "Pojemnosc musi spelniac warunek K < M/2." 3 2
sprawdz_parametry "Uzycie: ./bin/main [M] [K] [--verbose] [--bez-przyrody]" 10 3 --nieznana

sprawdz_limit 5
sprawdz_limit 4 --bez-przyrody

echo "[TEST] Testy uruchomienia symulacji zaliczone."

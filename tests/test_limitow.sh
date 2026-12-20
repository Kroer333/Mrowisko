#!/bin/bash
set -euo pipefail
set +m
export LC_ALL=C

projekt=$(pwd -P)
katalog=$(mktemp -d)
pid=""

blad() {
	echo "[TEST] BLAD: $*" >&2
	exit 1
}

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

sprawdz_ipc() {
	local id
	id=$(awk -v poczatek="$2" 'index($0, poczatek) == 1 {print $NF}' terminal.log)
	[[ "$id" =~ ^[0-9]+$ ]] || blad "Niepoprawne ID zasobu: $2"
	ipcs "$1" | awk -v id="$id" '$1 ~ /^0x/ && $2 == id {jest = 1} END {exit jest ? 1 : 0}' || blad "Zasob IPC $1 $id nadal istnieje lub nie mozna go sprawdzic."
}

trap sprzataj EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ln -s "$projekt/bin" "$katalog/bin"
cd "$katalog"

sprawdz_limit() {
	local wymagane="$1"
	local kod
	shift

	setsid bash -c '
		ulimit -S -u 1 || exit 125
		exec stdbuf -oL -eL ./bin/main 3 1 "$@"
	' bash "$@" > terminal.log 2>&1 &
	pid=$!

	local koniec=$((SECONDS + 10))
	while kill -0 "$pid" 2>/dev/null; do
		(( SECONDS < koniec )) || blad "Nie odrzucono symulacji."
		sleep 1
	done

	if wait "$pid"; then
		blad "Uruchomiono symulacje pomimo braku zasobow."
	else
		kod=$?
	fi

	if kill -0 -- "-$pid" 2>/dev/null; then
		blad "Pozostaly procesy symulacji."
	fi
	pid=""

	[[ "$kod" -eq 1 ]] || blad "Niepoprawny kod zakonczenia."

	grep -Fxq '[ZASOBY] Limit procesow i watkow: 1' terminal.log || blad "Nie odczytano limitu systemowego."

	grep -Fxq "[ZASOBY] Za malo wolnych miejsc: wymagane $wymagane, dostepne 0." terminal.log || blad "Niepoprawne obliczenie wymaganych zasobow."

	if grep -Eq '^\[(PAMIEC|SEMAFORY|KOLEJKA)\] Utworzono' terminal.log; then
		blad "Utworzono IPC pomimo braku zasobow."
	fi

	echo "[TEST] Limit systemowy, wymagane $wymagane procesow: OK"
}

sprawdz_limit 5
sprawdz_limit 4 --bez-przyrody

echo "[TEST] Test limitow systemowych zaliczony."

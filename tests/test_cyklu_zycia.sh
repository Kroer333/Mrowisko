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

echo "[TEST] Sprawdzanie limitu cykli Ei..."

timeout 30s ./bin/mrowka 1 2 > cykle_terminal.log 2>&1 || blad "Niepoprawne zakonczenie robotnicy."

[[ $(grep -Fc '[MROWKA 1] Zakonczyla cykl transportowy.' mrowisko.log) -eq 2 ]] || blad "Niepoprawna liczba cykli."

grep -Fq '[MROWKA 1] Osiagnieto limit cykli.' mrowisko.log || blad "Nie osiagnieto limitu Ei."

if grep -Evq '^\[[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{3}\] \[PID: [0-9]+\] ' mrowisko.log; then
	blad "Niepoprawny format znacznika czasu."
fi
echo "[TEST] Format czasu logow: OK"
echo "[TEST] Limit cykli Ei: OK"

mv mrowisko.log cykle.log

setsid stdbuf -oL -eL ./bin/main 15 1 --verbose --bez-przyrody > terminal.log 2>&1 &
pid=$!

echo "[TEST] Sprawdzanie czasu oczekiwania Tc..."
oczekuj_na_wpis 'Przekroczono czas oczekiwania Tc:'

kill -TERM "$pid"

limit=$((SECONDS + 60))
while kill -0 "$pid" 2>/dev/null; do
	(( SECONDS < limit )) || blad "Przekroczono czas zakonczenia symulacji."
	sleep 1
done

wait "$pid" || blad "Niepoprawny kod zakonczenia symulacji."

if kill -0 -- "-$pid" 2>/dev/null; then
	blad "Pozostaly procesy symulacji."
fi
pid=""

awk '
	match($0, /\[MROWKA [0-9]+\]/) {
		id = substr($0, RSTART, RLENGTH)

		if (/Rozpoczeto prace\./) {
			if (id in ei || $NF !~ /^[0-9]+$/ || $NF < 1) blad = 1
			ei[id] = $NF + 0
		}
		if (/Rozpoczyna cykl/) {
			if (!(id in ei) || zakonczona[id]) blad = 1
		}
		if (/Zakonczyla cykl transportowy\./) {
			if (zakonczona[id] || !(id in ei) || ++cykle[id] > ei[id]) blad = 1
		}
		if (/Osiagnieto limit cykli\./) {
			if (zakonczona[id] || !(id in ei) || cykle[id] != ei[id]) blad = 1
			zakonczona[id] = 1
		}
		if (/Przekroczono czas oczekiwania Tc:/) {
			if (zakonczona[id] || !(id in ei) || cykle[id] >= ei[id]) blad = 1
			zakonczona[id] = 1
			liczba++
		}
	}
	END {exit (blad || liczba == 0) ? 1 : 0}
' mrowisko.log || blad "Niepoprawny przebieg cyklu zycia robotnicy."

echo "[TEST] Kontrola limitow Ei i Tc podczas symulacji: OK"

sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '

echo "[TEST] Usuniecie zasobow IPC: OK"
echo "[TEST] Test cyklu zycia zaliczony."

#!/bin/bash
set -euo pipefail
set +m
export LC_ALL=C

projekt=$(pwd -P)
katalog=$(mktemp -d)
pid=""
pid_podgladu=""

blad() {
	echo "[TEST] BLAD: $*" >&2
	exit 1
}

sprzataj() {
	local kod=$?
	set +e
	if [[ -n "$pid_podgladu" ]]; then
		kill -TERM "$pid_podgladu" 2>/dev/null
		for ((i = 0; i < 30; i++)); do
			kill -0 "$pid_podgladu" 2>/dev/null || break
			sleep 0.1
		done
		if kill -0 "$pid_podgladu" 2>/dev/null; then
			kill -KILL "$pid_podgladu" 2>/dev/null
		fi
		wait "$pid_podgladu" 2>/dev/null
	fi
	if [[ -n "$pid" ]]; then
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
	local limit=$((SECONDS + 20))
	until grep -Eq "$1" "$2" 2>/dev/null; do
		kill -0 "$3" 2>/dev/null || blad "Przedwczesne zakonczenie procesu."
		(( SECONDS < limit )) || blad "Brak wpisu: $1"
		sleep 0.1
	done
}

oczekuj_na_koniec() {
	local limit=$((SECONDS + $2))
	while kill -0 "$1" 2>/dev/null; do
		(( SECONDS < limit )) || blad "Proces $1 nie zakonczyl sie."
		sleep 0.1
	done
}

sprawdz_ipc() {
	local id
	id=$(awk -v poczatek="$2" 'index($0, poczatek) == 1 {print $NF; exit}' terminal.log)
	[[ "$id" =~ ^[0-9]+$ ]] || blad "Niepoprawne ID zasobu: $2"
	ipcs "$1" | awk -v id="$id" '$1 ~ /^0x/ && $2 == id {jest = 1} END {exit jest ? 1 : 0}' || blad "Zasob IPC $1 $id nadal istnieje lub nie mozna go sprawdzic."
}

trap sprzataj EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ln -s "$projekt/bin" "$katalog/bin"
cd "$katalog"

setsid stdbuf -oL -eL ./bin/main 15 7 --bez-przyrody > terminal.log 2>&1 &
pid=$!

oczekuj_na_wpis '\[KROLOWA\] Rozpoczela prace\.' mrowisko.log "$pid"
id_pamieci=$(awk '/^\[PAMIEC\] Utworzono segment o ID:/ {print $NF; exit}' terminal.log)
[[ "$id_pamieci" =~ ^[0-9]+$ ]] || blad "Niepoprawne ID pamieci."

timeout 5s ./bin/podglad "$id_pamieci" > odczyt.log 2>&1 || blad "Nieudany pojedynczy odczyt."
[[ $(grep -Fc '=============== MROWISKO ===============' odczyt.log) -eq 1 ]] || blad "Niepoprawna liczba odczytow."
grep -Eq '^Spichlerz: \[[#.]{20}\] [0-9]+/7$' odczyt.log || blad "Niepoprawna poczatkowa pojemnosc."

./bin/podglad "$id_pamieci" --live > podglad.log 2>&1 &
pid_podgladu=$!
oczekuj_na_wpis '^Spichlerz: \[[#.]{20}\] [0-9]+/7$' podglad.log "$pid_podgladu"

kill -USR1 "$pid"
oczekuj_na_wpis '^Spichlerz: \[[#.]{20}\] [0-9]+/14$' podglad.log "$pid_podgladu"

kill -USR2 "$pid"
limit=$((SECONDS + 20))
until awk '/^Spichlerz: / && /\/14$/ {rozbudowa = 1} rozbudowa && /^Spichlerz: / && /\/7$/ {redukcja = 1} END {exit !redukcja}' podglad.log; do
	kill -0 "$pid_podgladu" 2>/dev/null || blad "Przedwczesne zakonczenie podgladu."
	(( SECONDS < limit )) || blad "Podglad nie zarejestrowal redukcji."
	sleep 0.1
done

echo "[TEST] Odczyt i aktualizacja pojemnosci: OK"

kill -TERM "$pid_podgladu"
oczekuj_na_koniec "$pid_podgladu" 5
wait "$pid_podgladu" || blad "Niepoprawne zakonczenie podgladu."
pid_podgladu=""
kill -0 "$pid" 2>/dev/null || blad "Podglad zatrzymal symulacje."
echo "[TEST] Niezalezne zakonczenie podgladu: OK"

./bin/podglad "$id_pamieci" --live > koncowy_podglad.log 2>&1 &
pid_podgladu=$!
oczekuj_na_wpis '^Spichlerz: \[[#.]{20}\] [0-9]+/7$' koncowy_podglad.log "$pid_podgladu"

kill -TERM "$pid"
oczekuj_na_koniec "$pid" 60
wait "$pid" || blad "Niepoprawne zakonczenie symulacji."
if kill -0 -- "-$pid" 2>/dev/null; then
	blad "Pozostaly procesy symulacji."
fi
pid=""

oczekuj_na_koniec "$pid_podgladu" 5
wait "$pid_podgladu" || blad "Podglad nie zakonczyl sie poprawnie."
pid_podgladu=""
grep -Fxq 'Symulacja zakonczyla sie.' koncowy_podglad.log || blad "Nie wykryto konca symulacji."
if grep -q $'\033' odczyt.log podglad.log koncowy_podglad.log; then
	blad "Sekwencje terminala w przekierowanym wyjsciu."
fi

sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '

if timeout 5s ./bin/podglad "$id_pamieci" > nieaktywny.log 2>&1; then
	blad "Podglad zaakceptowal usuniety segment."
fi
grep -Fxq 'Brak aktywnej symulacji.' nieaktywny.log || blad "Brak informacji o usunietym segmencie."

echo "[TEST] Zakonczenie podgladu i usuniecie zasobow IPC: OK"
echo "[TEST] Test podgladu zaliczony."

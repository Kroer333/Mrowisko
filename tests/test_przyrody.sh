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
	local koniec=$((SECONDS + 20))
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

setsid stdbuf -oL -eL ./bin/main 15 7 --verbose > terminal.log 2>&1 &
pid=$!

echo "[TEST] Oczekiwanie na zdarzenie przyrody..."
oczekuj_na_wpis '[PRZYRODA]'

pid_przyrody=$(awk '/^\[MAIN\] Utworzono przyrode\. PID: / {print $NF; exit}' terminal.log)

[[ "$pid_przyrody" =~ ^[0-9]+$ ]] || blad "Niepoprawny PID przyrody."

ps -p "$pid_przyrody" -o ppid=,comm= | awk -v rodzic="$pid" '
	$1 == rodzic && $2 == "przyroda" {ok = 1}
	END {exit !ok}
' || blad "Niepoprawny proces przyrody."

echo "[TEST] Utworzenie procesu przyrody: OK"
echo "[TEST] Automatyczne zdarzenie przyrody: OK"

kill -TERM "$pid"

limit=$((SECONDS + 45))
while kill -0 "$pid" 2>/dev/null; do
	(( SECONDS < limit )) || blad "Symulacja nie zakonczyla sie."
	sleep 1
done

wait "$pid" || blad "Niepoprawny kod zakonczenia symulacji."

if kill -0 -- "-$pid" 2>/dev/null; then
	blad "Pozostaly procesy symulacji."
fi
pid=""

grep -Fxq '[MAIN] Przyroda zakonczyla prace.' terminal.log || blad "Brak poprawnego zakonczenia przyrody."

echo "[TEST] Zakonczenie procesu przyrody: OK"

sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '

echo "[TEST] Usuniecie zasobow IPC: OK"
echo "[TEST] Test przyrody zaliczony."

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
		kill -TERM "$pid" 2>/dev/null
		for ((i = 0; i < 10; i++)); do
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

sprawdz_ipc() {
	local id
	id=$(awk -v poczatek="$2" 'index($0, poczatek) == 1 {print $NF}' terminal.log)
	[[ "$id" =~ ^[0-9]+$ ]] || blad "Brak poprawnego ID zasobu: $2"
	ipcs "$1" | awk -v id="$id" '$1 ~ /^0x/ && $2 == id {jest = 1} END {exit jest ? 1 : 0}' || blad "Zasob IPC $1 $id nadal istnieje lub nie mozna go sprawdzic."
}

trap sprzataj EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ln -s "$projekt/bin" "$katalog/bin"
cd "$katalog"

setsid stdbuf -oL -eL ./bin/main 5 2 --bez-przyrody > terminal.log 2>&1 &
pid=$!

echo "[TEST] Oczekiwanie na nowe robotnice..."
koniec=$((SECONDS + 60))
until grep -Eq '\[ROZROD\] Wyleg robotnicy ([6-9]|[1-9][0-9]+)\.' mrowisko.log 2>/dev/null && grep -Eq '\[MROWKA ([6-9]|[1-9][0-9]+)\]' mrowisko.log; do
	kill -0 "$pid" 2>/dev/null || blad "Symulacja zakonczyla sie przed wylegiem."
	(( SECONDS < koniec )) || blad "Nie wykryto nowej robotnicy."
	sleep 1
done
echo "[TEST] Wyleg i uruchomienie nowej robotnicy: OK"

kill -TERM "$pid"
koniec=$((SECONDS + 60))
while kill -0 "$pid" 2>/dev/null; do
	(( SECONDS < koniec )) || blad "Przekroczono czas zatrzymania symulacji."
	sleep 1
done
wait "$pid" || blad "Niepoprawny kod zakonczenia symulacji."
if kill -0 -- "-$pid" 2>/dev/null; then
	blad "Pozostaly procesy symulacji."
fi
pid=""

grep -Fq '[MAIN] Rozpoczeto kontrolowane zatrzymanie.' mrowisko.log || blad "Brak kontrolowanego zatrzymania."
awk '
	/\[MAIN\] Rozpoczeto kontrolowane zatrzymanie/ {stop = 1}
	/\[ROZROD\] Wyleg robotnicy/ {if (stop || $NF + 0 > 4 || $NF + 0 < 1) blad = 1}
	END {exit blad ? 1 : 0}
' mrowisko.log || blad "Przekroczono limit populacji lub rozrod po zatrzymaniu."
echo "[TEST] Limit rozrodu i zatrzymanie reprodukcji: OK"

for komunikat in 'Koncowa populacja robotnic: 0' 'Koncowa liczba larw: 0' 'Koncowa zajetosc spichlerza: 0' 'Oczekujace na wyjscie: 0'; do
	grep -Fxq "[MAIN] $komunikat" terminal.log || blad "$komunikat"
done
for i in 1 2 3; do
	grep -Fxq "[SZYB $i] Koncowa zajetosc: 0, kierunek: 0" terminal.log || blad "Nieoprozniony szyb $i."
done
echo "[TEST] Kontrolowane zakonczenie i stan koncowy: OK"

sprawdz_ipc -m '[PAMIEC] Utworzono segment o ID: '
sprawdz_ipc -s '[SEMAFORY] Utworzono zbior o ID: '
sprawdz_ipc -q '[KOLEJKA] Utworzono kolejke o ID: '
echo "[TEST] Usuniecie zasobow IPC: OK"

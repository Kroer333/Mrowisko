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

setsid stdbuf -oL -eL ./bin/main 15 7 --verbose > terminal.log 2>&1 &
pid=$!

echo "[TEST] Oczekiwanie na rozpoczecie symulacji..."
oczekuj_na_wpis '[KROLOWA] Rozpoczela prace.'
oczekuj_na_wpis 'Wchodzi do spichlerza.'

./bin/przyroda "$pid" zamknij 1
oczekuj_na_wpis '[PRZYRODA] Zamknieto szyb 1.'

./bin/przyroda "$pid" zamknij 1
oczekuj_na_wpis '[PRZYRODA] Szyb 1 jest juz zamkniety.'

./bin/przyroda "$pid" zamknij 2
oczekuj_na_wpis '[PRZYRODA] Zamknieto szyb 2.'

kill -0 "$pid" 2>/dev/null || blad "Symulacja zakonczyla sie po zamknieciu dwoch szybow."
echo "[TEST] Zamykanie pojedynczych szybow: OK"

./bin/przyroda "$pid" zamknij 3
oczekuj_na_wpis '[PRZYRODA] Zamknieto ostatni szyb 3. Rozpoczeto odliczanie Tk: 5 s.'
oczekuj_na_wpis '[MAIN] Uplynal czas Tk. Konczenie pracy mrowiska.'

poczatek=$(awk '/Rozpoczeto odliczanie Tk:/ {print substr($0, 2, 19); exit}' mrowisko.log)
koniec=$(awk '/\[MAIN\] Uplynal czas Tk/ {print substr($0, 2, 19); exit}' mrowisko.log)
czas_poczatku=$(date -d "$poczatek" +%s)
czas_konca=$(date -d "$koniec" +%s)

(( czas_konca - czas_poczatku >= 5 )) || blad "Tk zakonczyl sie przedwczesnie."
echo "[TEST] Odliczanie czasu Tk: OK"

limit=$((SECONDS + 30))
while kill -0 "$pid" 2>/dev/null; do
	(( SECONDS < limit )) || blad "Symulacja nie zakonczyla sie po Tk."
	sleep 1
done

wait "$pid" || blad "Niepoprawny kod zakonczenia symulacji."
if kill -0 -- "-$pid" 2>/dev/null; then
	blad "Pozostaly procesy symulacji."
fi
pid=""

grep -Fq 'Uplynal czas Tk. Konczy prace wewnatrz mrowiska.' mrowisko.log || blad "Brak zakonczenia uwiezionych robotnic."
grep -Fq '[KROLOWA] Zakonczyla prace.' mrowisko.log || blad "Brak zakonczenia krolowej."

awk '
	/Rozpoczeto odliczanie Tk:/ {zamknieto = 1}
	/\[MAIN\] Uplynal czas Tk/ {uplynal = 1}
	/\[ROZROD\] Wyleg robotnicy/ {if (zamknieto) blad = 1}
	/\[KROLOWA\] Zakonczyla prace/ {if (!uplynal) blad = 1}
	/Konczy prace wewnatrz mrowiska/ {if (!uplynal) blad = 1}
	END {exit blad ? 1 : 0}
' mrowisko.log || blad "Niepoprawna kolejnosc zdarzen."

echo "[TEST] Zakonczenie robotnic i krolowej: OK"

for komunikat in \
	'Koncowa populacja robotnic: 0' \
	'Koncowa liczba larw: 0' \
	'Koncowa zajetosc spichlerza: 0' \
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
echo "[TEST] Test zamkniecia mrowiska zaliczony."

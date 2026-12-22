CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g -Iinclude

all: bin/main bin/mrowka bin/krolowa bin/przyroda bin/podglad

#program glowny
bin/main: \
	src/main.c \
	src/procesy.c \
	src/parametry.c \
	src/zasoby.c \
	src/logi.c \
	src/pamiec.c \
	src/semafory.c \
	src/kolejki.c \
	src/rozrod.c \
	src/spichlerz.c \
	src/szyby.c \
	src/rejestr.c \
	src/odzyskiwanie.c \
	include/procesy.h \
	include/parametry.h \
	include/zasoby.h \
	include/logi.h \
	include/stan.h \
	include/pamiec.h \
	include/semafory.h \
	include/kolejki.h \
	include/rozrod.h \
	include/spichlerz.h \
	include/szyby.h \
	include/rejestr.h \
	include/odzyskiwanie.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

#robotnica
bin/mrowka: \
	src/mrowka.c \
	src/parametry.c \
	src/logi.c \
	src/pamiec.c \
	src/semafory.c \
	src/spichlerz.c \
	src/szyby.c \
	src/rejestr.c \
	include/parametry.h \
	include/logi.h \
	include/pamiec.h \
	include/stan.h \
	include/semafory.h \
	include/spichlerz.h \
	include/szyby.h \
	include/rejestr.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

#krolowa
bin/krolowa: \
	src/krolowa.c \
	src/pamiec.c \
	src/semafory.c \
	src/logi.c \
	src/rozrod.c \
	src/kolejki.c \
	include/pamiec.h \
	include/semafory.h \
	include/logi.h \
	include/stan.h \
	include/rozrod.h \
	include/kolejki.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

#przyroda
bin/przyroda: \
	src/przyroda.c \
	src/parametry.c \
	include/parametry.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

#podglad stanu mrowiska
bin/podglad: \
	src/podglad.c \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

#testy szybow
bin/test_szyby: \
	tests/test_szyby.c \
	src/szyby.c \
	src/semafory.c \
	include/szyby.h \
	include/stan.h \
	include/semafory.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-szyby: bin/test_szyby
	./bin/test_szyby

#testy wspolbieznosci
bin/test_wspolbieznosci: \
	tests/test_wspolbieznosci.c \
	src/pamiec.c \
	src/semafory.c \
	src/spichlerz.c \
	src/szyby.c \
	include/pamiec.h \
	include/semafory.h \
	include/spichlerz.h \
	include/szyby.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-wspolbieznosci: bin/test_wspolbieznosci
	./bin/test_wspolbieznosci

#testy rozrodu
bin/test_rozrodu: \
	tests/test_rozrodu.c \
	src/rozrod.c \
	include/rozrod.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-rozrodu: bin/test_rozrodu
	./bin/test_rozrodu

#testy kolejek
bin/test_kolejki: \
	tests/test_kolejki.c \
	src/kolejki.c \
	include/kolejki.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-kolejki: bin/test_kolejki
	./bin/test_kolejki

#testy reprodukcji
test-reprodukcji: all
	bash tests/test_reprodukcji.sh

#testy pojemnosci
bin/test_pojemnosci: \
	tests/test_pojemnosci.c \
	src/spichlerz.c \
	src/szyby.c \
	src/semafory.c \
	include/spichlerz.h \
	include/szyby.h \
	include/semafory.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-pojemnosci: bin/test_pojemnosci
	./bin/test_pojemnosci

#testy ewakuacji
bin/test_ewakuacji: \
	tests/test_ewakuacji.c \
	src/pamiec.c \
	src/semafory.c \
	src/spichlerz.c \
	src/szyby.c \
	include/pamiec.h \
	include/semafory.h \
	include/spichlerz.h \
	include/szyby.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-ewakuacji: bin/test_ewakuacji
	./bin/test_ewakuacji

#testy zamkniecia
test-zamkniecia: all
	bash tests/test_zamkniecia.sh

test-sygnalow: all
	bash tests/test_zamkniecia.sh --seria

#testy rejestru robotnic
bin/test_rejestru: \
	tests/test_rejestru.c \
	src/rejestr.c \
	src/pamiec.c \
	include/rejestr.h \
	include/pamiec.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-rejestru: bin/test_rejestru
	./bin/test_rejestru

#testy sledzenia zasobow robotnic
bin/test_sledzenia: \
	tests/test_sledzenia.c \
	src/pamiec.c \
	src/semafory.c \
	src/spichlerz.c \
	src/szyby.c \
	include/pamiec.h \
	include/semafory.h \
	include/spichlerz.h \
	include/szyby.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-sledzenia: bin/test_sledzenia
	./bin/test_sledzenia

#testy odzyskiwania zasobow
bin/test_odzyskiwania: \
	tests/test_odzyskiwania.c \
	src/odzyskiwanie.c \
	src/rejestr.c \
	src/pamiec.c \
	src/semafory.c \
	src/spichlerz.c \
	src/szyby.c \
	include/odzyskiwanie.h \
	include/rejestr.h \
	include/pamiec.h \
	include/semafory.h \
	include/spichlerz.h \
	include/szyby.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-odzyskiwania: bin/test_odzyskiwania
	./bin/test_odzyskiwania

#test awaryjnego zakonczenia
test-awaryjnego-zakonczenia: all
	bash tests/test_awaryjnego_zakonczenia.sh

#test przyrody
test-przyrody: all
	bash tests/test_przyrody.sh

#test cyklu mrowki
test-cyklu-zycia: all
	bash tests/test_cyklu_zycia.sh

#test limitow systemowych
test-limitow: all
	bash tests/test_limitow.sh

#test awarii robotnicy
bin/test_awarii_robotnicy: \
	tests/test_awarii_robotnicy.c \
	src/pamiec.c \
	src/semafory.c \
	include/pamiec.h \
	include/semafory.h \
	include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-awarii-robotnicy: all bin/test_awarii_robotnicy
	bash tests/test_awarii_robotnicy.sh

#testy obciazeniowe
test-obciazenia: all
	bash tests/test_obciazenia.sh

#test podgladu
test-podgladu: all
	bash tests/test_podgladu.sh

#testy czasow
bin/test_czasow: \
	tests/test_czasow.c \
	src/semafory.c \
	include/semafory.h
	mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-czasow: bin/test_czasow
	./bin/test_czasow

#uruchomienie wszystkich testow
test: \
	test-szyby \
	test-wspolbieznosci \
	test-rozrodu \
	test-kolejki \
	test-reprodukcji \
	test-pojemnosci \
	test-ewakuacji \
	test-zamkniecia \
	test-sygnalow \
	test-rejestru \
	test-sledzenia \
	test-odzyskiwania \
	test-awaryjnego-zakonczenia \
	test-przyrody \
	test-cyklu-zycia \
	test-limitow \
	test-awarii-robotnicy \
	test-obciazenia \
	test-podgladu \
	test-czasow

clean:
	rm -rf bin

.PHONY: \
	all \
	clean \
	test \
	test-szyby \
	test-wspolbieznosci \
	test-rozrodu \
	test-kolejki \
	test-reprodukcji \
	test-pojemnosci \
	test-ewakuacji \
	test-zamkniecia \
	test-sygnalow \
	test-rejestru \
	test-sledzenia \
	test-odzyskiwania \
	test-awaryjnego-zakonczenia \
	test-przyrody \
	test-cyklu-zycia \
	test-limitow \
	test-awarii-robotnicy \
	test-obciazenia \
	test-podgladu \
	test-czasow

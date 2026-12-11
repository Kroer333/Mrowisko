CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g -Iinclude

all: bin/main bin/mrowka bin/krolowa

bin/main: src/main.c src/procesy.c src/parametry.c src/zasoby.c src/logi.c src/pamiec.c src/semafory.c include/procesy.h include/parametry.h include/zasoby.h include/logi.h include/stan.h include/pamiec.h include/semafory.h
	mkdir -p bin
	$(CC) $(CFLAGS) src/main.c src/procesy.c src/parametry.c src/zasoby.c src/logi.c src/pamiec.c src/semafory.c -o bin/main

bin/mrowka: src/mrowka.c src/parametry.c src/logi.c src/pamiec.c src/semafory.c src/spichlerz.c src/szyby.c include/parametry.h include/logi.h include/pamiec.h include/stan.h include/semafory.h include/spichlerz.h include/szyby.h
	mkdir -p bin
	$(CC) $(CFLAGS) src/mrowka.c src/parametry.c src/logi.c src/pamiec.c src/semafory.c src/spichlerz.c src/szyby.c -o bin/mrowka

bin/krolowa: src/krolowa.c src/pamiec.c src/semafory.c src/logi.c src/rozrod.c include/pamiec.h include/semafory.h include/logi.h include/stan.h include/rozrod.h
	mkdir -p bin
	$(CC) $(CFLAGS) src/krolowa.c src/pamiec.c src/semafory.c src/logi.c src/rozrod.c -o bin/krolowa

bin/test_szyby: tests/test_szyby.c src/szyby.c src/semafory.c include/szyby.h include/stan.h include/semafory.h
	mkdir -p bin
	$(CC) $(CFLAGS) tests/test_szyby.c src/szyby.c src/semafory.c -o bin/test_szyby

test-szyby: bin/test_szyby
	./bin/test_szyby

bin/test_wspolbieznosci: tests/test_wspolbieznosci.c src/pamiec.c src/semafory.c src/spichlerz.c src/szyby.c include/pamiec.h include/semafory.h include/spichlerz.h include/szyby.h include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) tests/test_wspolbieznosci.c src/pamiec.c src/semafory.c src/spichlerz.c src/szyby.c -o bin/test_wspolbieznosci

test-wspolbieznosci: bin/test_wspolbieznosci
	./bin/test_wspolbieznosci

bin/test_rozrodu: tests/test_rozrodu.c src/rozrod.c include/rozrod.h include/stan.h
	mkdir -p bin
	$(CC) $(CFLAGS) tests/test_rozrodu.c src/rozrod.c -o bin/test_rozrodu

test-rozrodu: bin/test_rozrodu
	./bin/test_rozrodu

test: test-szyby test-wspolbieznosci test-rozrodu

clean:
	rm -rf bin

.PHONY: all clean test-szyby test-wspolbieznosci test-rozrodu test

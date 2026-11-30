CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g

all: bin/main bin/mrowka

bin/main: src/main.c
	mkdir -p bin
	$(CC) $(CFLAGS) src/main.c -o bin/main

bin/mrowka: src/mrowka.c
	mkdir -p bin
	$(CC) $(CFLAGS) src/mrowka.c -o bin/mrowka

clean:
	rm -rf bin

.PHONY: all clean

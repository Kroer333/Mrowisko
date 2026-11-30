CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g

all: bin/main

bin/main: src/main.c
	mkdir -p bin
	$(CC) $(CFLAGS) src/main.c -o bin/main

clean:
	rm -rf bin

.PHONY: all clean

CC = gcc
CPPFLAGS = -Iinclude
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -pthread
LDLIBS = -pthread

main.out: main.c src/array.c src/threads.c include/array.h include/threads.h
	$(CC) $(CPPFLAGS) $(CFLAGS) main.c src/array.c src/threads.c $(LDLIBS) -o $@

.PHONY: all clean
all: main.out
clean:
	rm -f main.out

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
LDLIBS = -pthread -lrt

all: main child

main: main.c shared.h
	$(CC) $(CFLAGS) main.c -o main $(LDLIBS)

child: child.c shared.h
	$(CC) $(CFLAGS) child.c -o child $(LDLIBS)

clean:
	rm -f main child

.PHONY: all clean

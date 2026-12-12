CC ?= cc
CPPFLAGS += -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic
COMMON = size_classes.c buddy.c

capstone: main.c benchmark.c capacity.c $(COMMON) allocator.h
	$(CC) $(CPPFLAGS) $(CFLAGS) main.c benchmark.c capacity.c $(COMMON) -o $@

allocator-test: test.c $(COMMON) allocator.h
	$(CC) $(CPPFLAGS) $(CFLAGS) test.c $(COMMON) -o $@

.PHONY: test
test: allocator-test capstone
	./allocator-test
	./capstone demo
	./capstone bench

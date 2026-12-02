CFLAGS ?= -Wall -Wextra -std=c11
HEADERS = include/common.h include/lib.h

.PHONY: all clean
all: libimpl1.so libimpl2.so linked runtime

libimpl%.so: src/lib%.c include/lib.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(LDFLAGS) -shared -fPIC -o $@ $<

linked: src/main1.c src/common.c $(HEADERS) libimpl1.so
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(LDFLAGS) -o $@ src/main1.c src/common.c -L. -limpl1 -Wl,-rpath,'$$ORIGIN'

runtime: src/main2.c src/common.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(LDFLAGS) -o $@ src/main2.c src/common.c -ldl

clean:
	$(RM) libimpl1.so libimpl2.so linked runtime

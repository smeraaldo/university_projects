CC       = gcc
CPPFLAGS =
CFLAGS   = -Wall -Wextra -Wno-implicit-fallthrough -std=gnu17 -fPIC -O2
LDFLAGS  = -shared -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=reallocarray -Wl,--wrap=free -Wl,--wrap=strdup -Wl,--wrap=strndup
.PHONY: all clean

all: test

nand.o: nand.c nand.h
memory_tests.o: memory_tests.c memory_tests.h
nand_example.o: nand_example.c memory_tests.h nand.h

libnand.so: nand.o memory_tests.o
	$(CC) $(LDFLAGS) -o $@ $^

test: nand_example.o libnand.so
	$(CC) -L. -o $@ $< -lnand

clean:
	rm -rf test *.so *.o

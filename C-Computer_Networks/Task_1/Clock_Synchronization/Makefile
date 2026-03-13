CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=gnu17
LDFLAGS =

.PHONY: all clean

TARGETS = peer-time-sync

all: $(TARGETS)

peer-time-sync: peer-time-sync.o err.o common.o

# To są zależności wygenerowane automatycznie za pomocą polecenia `gcc -MM *.c`.
common.o: common.c err.h common.h
err.o: err.c err.h
peer-time-sync.o: peer-time-sync.c err.h common.h

clean:
	rm -f $(TARGETS) *.o *~

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=gnu17
LDFLAGS =

.PHONY: all clean

TARGETS = approx-client approx-server

all: $(TARGETS)

approx-client: approx-client.o err.o common.o
approx-server: approx-server.o err.o common.o

# To są zależności wygenerowane automatycznie za pomocą polecenia `gcc -MM *.c`.
common.o: common.c err.h common.h
err.o: err.c err.h
approx-client.o: approx-client.c err.h common.h
approx-server.o: approx-server.c err.h common.h

clean:
	rm -f $(TARGETS) *.o *~

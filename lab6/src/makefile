CC = gcc
AR = ar
CFLAGS = -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread

.PHONY: clean

all: server client

bibl.o: bibl.c bibl.h
	$(CC) $(CFLAGS) -c bibl.c -o bibl.o

libbibl.a: bibl.o
	$(AR) rcs libbibl.a bibl.o

server: server.c bibl.h libbibl.a
	$(CC) $(CFLAGS) server.c -o server -L. -lbibl $(LDFLAGS)

client: client.c bibl.h libbibl.a
	$(CC) $(CFLAGS) client.c -o client -L. -lbibl $(LDFLAGS)

clean:
	rm -f server client bibl.o libbibl.a
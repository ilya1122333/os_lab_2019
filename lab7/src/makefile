CC = gcc
CFLAGS = -Wall -Wextra

TARGETS = tcpclient tcpserver udpclient udpserver

.PHONY: all tcp udp clean

all: $(TARGETS)

tcp: tcpclient tcpserver

udp: udpclient udpserver

tcpclient: tcpclient.c
	$(CC) $(CFLAGS) tcpclient.c -o tcpclient

tcpserver: tcpserver.c
	$(CC) $(CFLAGS) tcpserver.c -o tcpserver

udpclient: udpclient.c
	$(CC) $(CFLAGS) udpclient.c -o udpclient

udpserver: udpserver.c
	$(CC) $(CFLAGS) udpserver.c -o udpserver

clean:
	rm -f $(TARGETS)
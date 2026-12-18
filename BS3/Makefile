CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic

.PHONY: all clean

all: server client

server: server.c ipc.h message.h
	$(CC) $(CFLAGS) server.c -o server

client: client.c ipc.h message.h
	$(CC) $(CFLAGS) client.c -o client

clean:
	rm -f server client
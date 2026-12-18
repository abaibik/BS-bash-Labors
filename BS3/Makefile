CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic
LDLIBS = -lrt

HEADERS = ipc.h message.h mq_ipc.h

.PHONY: all clean

all: server client

server: server.c $(HEADERS)
	$(CC) $(CFLAGS) server.c -o server $(LDLIBS)

client: client.c $(HEADERS)
	$(CC) $(CFLAGS) client.c -o client $(LDLIBS)

clean:
	rm -f server client
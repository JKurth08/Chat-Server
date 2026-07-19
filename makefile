CC = gcc
CFLAGS = -Wall -Wextra

all: server client

debug: CFLAGS += -DDEBUG -g
debug: server client

server: server.c server.h proto.h Arena.c Arena.h
		$(CC) $(CFLAGS) server.c Arena.c -o server

client: client.c client.h proto.h
		$(CC) $(CFLAGS) client.c -o client

clean:
		rm -f server client

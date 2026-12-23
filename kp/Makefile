CC = gcc
CFLAGS = -std=gnu99 -Wall -Wextra -Iinclude

all: server client

server: src/server.c include/shared.h
	$(CC) $(CFLAGS) -o server src/server.c -pthread

client: src/client.c include/shared.h
	$(CC) $(CFLAGS) -o client src/client.c -pthread

clean:
	rm -f server client server.map history.log
CC      = gcc
CFLAGS  = -Wall -O2 -pthread

all: chat_server chat_client

chat_server: chat_server.c
	$(CC) $(CFLAGS) -o $@ $<

chat_client: chat_client.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f chat_server chat_client

.PHONY: all clean

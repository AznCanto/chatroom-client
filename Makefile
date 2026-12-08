
CC = clang
CFLAGS = -Wall -Wextra
GTK = $(shell pkg-config --cflags --libs gtk4)

all:
	$(CC) $(CFLAGS) main.c -o chatroom-client $(GTK)

run: all
	./chatroom-client

clean:
	rm -f chatroom-client

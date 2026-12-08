
CC = clang
CFLAGS = -Wall -Wextra -std=c11
GTKFLAGS = $(shell pkg-config --cflags --libs gtk4)

TARGET = chatroom-client
SOURCES = src/main.c src/gui.c src/network.c

all:
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(GTKFLAGS)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)

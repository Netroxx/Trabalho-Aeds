all: hotel

CC ?= gcc
CFLAGS += -O2 -Wall -Wextra

hotel: main.c
	$(CC) $(CFLAGS) main.c -o hotel

clean:
	rm -f hotel hotel.exe

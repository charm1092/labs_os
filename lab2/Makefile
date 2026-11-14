CC = cc
CFLAGS = -O3 -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS = -D_DARWIN_C_SOURCE -D_DEFAULT_SOURCE
THREAD_FLAGS = -pthread

.PHONY: all clean

all: main

main: main.c Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) -o $@ $<

clean:
	rm -f main

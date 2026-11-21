CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -pthread
LDLIBS = -pthread

# На Linux shm_open исторически находится в librt; на macOS её нет.
ifeq ($(shell uname -s),Linux)
LDLIBS += -lrt
endif

.PHONY: all clean test

all: parent child

parent: parent.c utils.c utils.h shared.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o parent parent.c utils.c $(LDLIBS)

child: child.c utils.c utils.h shared.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o child child.c utils.c $(LDLIBS)

test: all
	python3 test.py

clean:
	rm -f parent child

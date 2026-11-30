CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2

.PHONY: all clean

all: libvariant1.so libvariant2.so program1 program2

# -fPIC позволяет загрузить код по любому адресу, -shared создаёт .so.
libvariant1.so: libvariant1.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared libvariant1.c -o $@

libvariant2.so: libvariant2.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared libvariant2.c -o $@

# -L. указывает папку при линковке. $ORIGIN означает папку программы при запуске.
program1: program1.c command.c command.h contracts.h libvariant1.so
	$(CC) $(CFLAGS) program1.c command.c -o $@ -L. -lvariant1 -Wl,-rpath,'$$ORIGIN'

# program2 линкуется с системным интерфейсом загрузки через -ldl.
program2: program2.c command.c command.h contracts.h
	$(CC) $(CFLAGS) program2.c command.c -o $@ -ldl

clean:
	rm -f libvariant1.so libvariant2.so program1 program2

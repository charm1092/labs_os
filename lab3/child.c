#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <stdlib.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <errno.h>
#include "utils.h"
#include "shared.h"

static int shm_fd = -1;
static SharedData *shared = MAP_FAILED;
static sem_t *sem_data = SEM_FAILED;
static sem_t *sem_free = SEM_FAILED;

static void cleanup(void) {
    if (sem_data != SEM_FAILED && sem_close(sem_data) < 0) {
        print_error("child: sem_close data");
    }
    if (sem_free != SEM_FAILED && sem_close(sem_free) < 0) {
        print_error("child: sem_close free");
    }
    if (shared != MAP_FAILED && munmap(shared, sizeof(SharedData)) < 0) {
        print_error("child: munmap");
    }
    if (shm_fd >= 0 && close(shm_fd) < 0) {
        print_error("child: close shared memory");
    }
}

static void send_result(int value, int finished) {
    while (sem_wait(sem_free) < 0) {
        if (errno != EINTR) {
            print_error("child: sem_wait free");
            exit(1);
        }
    }
    shared->result = value;
    shared->finished = finished;
    if (sem_post(sem_data) < 0) {
        print_error("child: sem_post data");
        exit(1);
    }
}

int line = 1;
int count = 0;
int result = 0;
int in_num = 0;
int neg = 0;
int digits = 0;
long long cur = 0;

void line_error(const char *msg) {
    print_str(STDERR_FILENO, "child: ");
    print_str(STDERR_FILENO, msg);
    print_str(STDERR_FILENO, " in line ");
    print_int(STDERR_FILENO, line);
    print_str(STDERR_FILENO, "\n");
}

void end_number(void) {
    if (!in_num) {
        return;
    }
    if (digits == 0) {
        line_error("bad number");
        exit(EXIT_BAD_INPUT);
    }

    long long value = cur;
    if (neg) {
        value = -cur;
    }
    if (value > INT_MAX || value < INT_MIN) {
        line_error("number does not fit in int");
        exit(EXIT_BAD_INPUT);
    }

    if (count == 0) {
        result = (int)value;
    } else {
        if (value == 0) {
            line_error("division by zero");
            exit(EXIT_DIV_ZERO);
        }
        if (result == INT_MIN && value == -1) {
            line_error("overflow");
            exit(EXIT_BAD_INPUT);
        }
        result = result / (int)value;
    }
    count = 1;

    in_num = 0;
    neg = 0;
    digits = 0;
    cur = 0;
}

void end_line(void) {
    end_number();
    if (count > 0) {
        send_result(result, 0);
    }
    count = 0;
    line++;
}

void process_char(char c) {
    if (c >= '0' && c <= '9') {
        in_num = 1;
        cur = cur * 10 + (c - '0');
        digits++;
        if (cur > 2147483648LL) {
            line_error("number does not fit in int");
            exit(EXIT_BAD_INPUT);
        }
    } else if (c == '-') {
        if (in_num) {
            line_error("bad number");
            exit(EXIT_BAD_INPUT);
        }
        in_num = 1;
        neg = 1;
    } else if (c == ' ' || c == '\t' || c == '\r') {
        end_number();
    } else if (c == '\n') {
        end_line();
    } else {
        line_error("unexpected symbol");
        exit(EXIT_BAD_INPUT);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        print_str(STDERR_FILENO, "Usage: child /shm_name /sem_data /sem_free\n");
        return 1;
    }
    if (atexit(cleanup) != 0) {
        print_str(STDERR_FILENO, "child: cannot register cleanup\n");
        return 1;
    }
    shm_fd = shm_open(argv[1], O_RDWR, 0);
    if (shm_fd < 0) {
        print_error("child: shm_open");
        return 1;
    }
    shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE,
                  MAP_SHARED, shm_fd, 0);
    if (shared == MAP_FAILED) {
        print_error("child: mmap");
        return 1;
    }
    sem_data = sem_open(argv[2], 0);
    if (sem_data == SEM_FAILED) {
        print_error("child: sem_open data");
        return 1;
    }
    sem_free = sem_open(argv[3], 0);
    if (sem_free == SEM_FAILED) {
        print_error("child: sem_open free");
        return 1;
    }

    char buf[1024];
    ssize_t n;

    while (1) {
        n = read(STDIN_FILENO, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            print_error("child: read");
            exit(1);
        }
        if (n == 0) {
            break;
        }
        for (ssize_t i = 0; i < n; i++) {
            process_char(buf[i]);
        }
    }

    if (in_num || count > 0) {
        end_line();
    }

    send_result(0, 1);
    return 0;
}

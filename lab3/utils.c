#include <unistd.h>
#include <errno.h>
#include <string.h>
#include "utils.h"

int write_all(int fd, const char *buf, int n) {
    int done = 0;
    while (done < n) {
        ssize_t w = write(fd, buf + done, n - done);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (w == 0) {
            errno = EIO;
            return -1;
        }
        done += (int)w;
    }
    return 0;
}

int str_len(const char *s) {
    int n = 0;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

int print_str(int fd, const char *s) {
    return write_all(fd, s, str_len(s));
}

int int_to_str(char *out, int x) {
    char buf[12];
    int i = 0;
    int neg = 0;
    long long v = x;

    if (v == 0) {
        out[0] = '0';
        out[1] = '\0';
        return 1;
    }
    if (v < 0) {
        neg = 1;
        v = -v;
    }
    while (v > 0) {
        buf[i] = v % 10 + '0';
        v = v / 10;
        i++;
    }
    if (neg) {
        buf[i] = '-';
        i++;
    }
    for (int j = 0; j < i; j++) {
        out[j] = buf[i - 1 - j];
    }
    out[i] = '\0';
    return i;
}

int print_int(int fd, int x) {
    char buf[12];
    int len = int_to_str(buf, x);
    return write_all(fd, buf, len);
}

void print_error(const char *msg) {
    int err = errno;
    print_str(STDERR_FILENO, msg);
    print_str(STDERR_FILENO, ": ");
    print_str(STDERR_FILENO, strerror(err));
    print_str(STDERR_FILENO, "\n");
}

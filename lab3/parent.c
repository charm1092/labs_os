#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <signal.h>
#include <errno.h>
#include <time.h>
#include "utils.h"
#include "shared.h"

static int wait_result(sem_t *sem_data, pid_t pid, int *status, int *reaped) {
    while (1) {
        if (sem_trywait(sem_data) == 0) {
            return 1;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno != EAGAIN) {
            print_error("parent: sem_trywait");
            return -1;
        }

        if (*reaped) {
            return 0;
        }
        pid_t r = waitpid(pid, status, WNOHANG);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            print_error("parent: waitpid");
            return -1;
        }
        if (r == pid) {
            *reaped = 1;
            continue;
        }

        struct timespec pause = {0, 1000000};
        if (nanosleep(&pause, NULL) < 0 && errno != EINTR) {
            print_error("parent: nanosleep");
            return -1;
        }
    }
}

int main(void) {
    char filename[256];
    int len = 0;
    char c;

    print_str(STDOUT_FILENO, "Enter file name: ");
    while (1) {
        ssize_t r = read(STDIN_FILENO, &c, 1);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            print_error("parent: read");
            return 1;
        }
        if (r == 0 || c == '\n') {
            break;
        }
        if (len >= 255) {
            print_str(STDERR_FILENO, "parent: file name is too long\n");
            return 1;
        }
        filename[len++] = c;
    }
    filename[len] = '\0';
    if (len == 0) {
        print_str(STDERR_FILENO, "parent: empty file name\n");
        return 1;
    }

    int file = open(filename, O_RDONLY);
    if (file < 0) {
        print_error(filename);
        return 1;
    }

    char shm_name[32] = "/lab3_shm_";
    char data_name[32] = "/lab3_data_";
    char free_name[32] = "/lab3_free_";
    int_to_str(shm_name + str_len(shm_name), (int)getpid());
    int_to_str(data_name + str_len(data_name), (int)getpid());
    int_to_str(free_name + str_len(free_name), (int)getpid());

    int shm_fd = -1;
    SharedData *shared = MAP_FAILED;
    sem_t *sem_data = SEM_FAILED;
    sem_t *sem_free = SEM_FAILED;
    pid_t pid = -1;
    int status = 0;
    int reaped = 0;
    int code = 1;

    do {
        if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
            print_error("parent: signal");
            break;
        }

        shm_fd = shm_open(shm_name, O_CREAT | O_EXCL | O_RDWR, 0600);
        if (shm_fd < 0) {
            print_error("parent: shm_open");
            break;
        }
        if (ftruncate(shm_fd, (off_t)sizeof(SharedData)) < 0) {
            print_error("parent: ftruncate");
            break;
        }
        shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE,
                      MAP_SHARED, shm_fd, 0);
        if (shared == MAP_FAILED) {
            print_error("parent: mmap");
            break;
        }
        shared->result = 0;
        shared->finished = 0;

        sem_data = sem_open(data_name, O_CREAT | O_EXCL, 0600, 0);
        if (sem_data == SEM_FAILED) {
            print_error("parent: sem_open data");
            break;
        }
        sem_free = sem_open(free_name, O_CREAT | O_EXCL, 0600, 1);
        if (sem_free == SEM_FAILED) {
            print_error("parent: sem_open free");
            break;
        }

        pid = fork();
        if (pid < 0) {
            print_error("parent: fork");
            break;
        }
        if (pid == 0) {
            if (file != STDIN_FILENO) {
                if (dup2(file, STDIN_FILENO) < 0) {
                    print_error("child: dup2 stdin");
                    _exit(1);
                }
                close(file);
            }
            close(shm_fd);
            execl("./child", "child", shm_name, data_name, free_name, (char *)NULL);
            print_error("child: execl ./child");
            _exit(1);
        }
        close(file);
        file = -1;

        int failed = 0;
        while (1) {
            int r = wait_result(sem_data, pid, &status, &reaped);
            if (r < 0) {
                failed = 1;
                break;
            }
            if (r == 0) {
                break;
            }

            int result = shared->result;
            int finished = shared->finished;
            if (sem_post(sem_free) < 0) {
                print_error("parent: sem_post free");
                failed = 1;
                break;
            }
            if (finished) {
                break;
            }
            if (print_int(STDOUT_FILENO, result) < 0 ||
                print_str(STDOUT_FILENO, "\n") < 0) {
                print_error("parent: write");
                failed = 1;
                break;
            }
        }

        if (failed) {
            break;
        }

        if (!reaped) {
            while (waitpid(pid, &status, 0) < 0) {
                if (errno != EINTR) {
                    print_error("parent: waitpid");
                    failed = 1;
                    break;
                }
            }
            if (failed) {
                break;
            }
            reaped = 1;
        }
        if (WIFEXITED(status)) {
            code = WEXITSTATUS(status);
            if (code == EXIT_DIV_ZERO) {
                print_str(STDERR_FILENO, "parent: child found division by zero, exiting\n");
            } else if (code != 0) {
                print_str(STDERR_FILENO, "parent: child exited with code ");
                print_int(STDERR_FILENO, code);
                print_str(STDERR_FILENO, "\n");
            }
        } else if (WIFSIGNALED(status)) {
            print_str(STDERR_FILENO, "parent: child killed by signal ");
            print_int(STDERR_FILENO, WTERMSIG(status));
            print_str(STDERR_FILENO, "\n");
        }
    } while (0);

    if (pid > 0 && !reaped) {
        if (kill(pid, SIGTERM) < 0 && errno != ESRCH) {
            print_error("parent: kill");
        }
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR) {
                print_error("parent: waitpid cleanup");
                break;
            }
        }
    }
    if (file >= 0 && close(file) < 0) {
        print_error("parent: close input");
        code = 1;
    }
    if (sem_data != SEM_FAILED) {
        if (sem_close(sem_data) < 0) {
            print_error("parent: sem_close data");
            code = 1;
        }
        if (sem_unlink(data_name) < 0) {
            print_error("parent: sem_unlink data");
            code = 1;
        }
    }
    if (sem_free != SEM_FAILED) {
        if (sem_close(sem_free) < 0) {
            print_error("parent: sem_close free");
            code = 1;
        }
        if (sem_unlink(free_name) < 0) {
            print_error("parent: sem_unlink free");
            code = 1;
        }
    }
    if (shared != MAP_FAILED && munmap(shared, sizeof(SharedData)) < 0) {
        print_error("parent: munmap");
        code = 1;
    }
    if (shm_fd >= 0) {
        if (close(shm_fd) < 0) {
            print_error("parent: close shared memory");
            code = 1;
        }
        if (shm_unlink(shm_name) < 0) {
            print_error("parent: shm_unlink");
            code = 1;
        }
    }
    return code;
}

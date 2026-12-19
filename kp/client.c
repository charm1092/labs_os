#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <sys/select.h>
#include "shared.h"

static SharedData *shared;
static sem_t *ready;
static sem_t *reply;
static sem_t *lock;
static char login[32];
static int player_id = -1;
static volatile sig_atomic_t running = 1;

static void stop_client(int sig) {
    (void)sig;
    running = 0;
}

static int wait_sem(sem_t *sem) {
    int result;
    do {
        result = sem_wait(sem);
    } while (result == -1 && errno == EINTR);
    return result;
}

static int send_command(enum Command command, char *argument) {
    if (wait_sem(lock) == -1) {
        perror("sem_wait lock");
        return -1;
    }

    int result = -1;
    SharedData response;

    do {
        if (!shared->running) {
            puts("Сервер остановлен");
            break;
        }
        shared->command = command;
        strcpy(shared->login, login);
        strcpy(shared->argument, argument);

        if (sem_post(ready) == -1 || wait_sem(reply) == -1) {
            perror("Ошибка обмена");
            break;
        }
        if (!shared->running) {
            puts("Сервер остановлен");
            break;
        }

        // После освобождения lock другой клиент может перезаписать ответ.
        response = *shared;
        result = response.ok;
    } while (0);

    if (sem_post(lock) == -1) {
        perror("sem_post lock");
        return -1;
    }
    if (result == -1) {
        return -1;
    }

    if (command == LOGIN && result == 1) {
        player_id = response.player_id;
    }
    if (command == CHECK_INVITE && result == 1) {
        strcpy(argument, response.argument);
    }
    puts(response.answer);
    if ((command == SHOW_FIELDS || command == SHOOT) && result == 1) {
        puts("Твоё поле");
        print_field(&response.own, 0);
        puts("Поле соперника");
        print_field(&response.enemy, 1);
        if (!response.finished) {
            puts(response.my_turn ? "Твой ход" : "Ход соперника");
        }
    }
    return result;
}

static int refresh_fields(void) {
    // Если идёт другой запрос, проверим флаг на следующей итерации.
    if (sem_trywait(lock) == -1) {
        if (errno == EAGAIN || errno == EINTR) {
            return 0;
        }
        perror("sem_trywait lock");
        return -1;
    }
    int changed = shared->changed[player_id];
    int online = shared->running;
    if (sem_post(lock) == -1) {
        perror("sem_post lock");
        return -1;
    }
    if (!online) {
        return -1;
    }
    if (!changed) {
        return 0;
    }

    // К этому моменту lock освобождён: send_command захватит его сама.
    putchar('\n');
    if (send_command(SHOW_FIELDS, "") == -1) {
        return -1;
    }
    return 1;
}

static int read_line(const char *prompt, char *text) {
    int length = 0;
    int too_long = 0;
    printf("%s", prompt);
    fflush(stdout);

    while (running) {
        if (player_id != -1) {
            int updated = refresh_fields();
            if (updated == -1) {
                return 0;
            }
            if (updated == 1) {
                printf("%s", prompt);
                fflush(stdout);
            }
        }

        fd_set input;
        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);
        struct timeval timeout = {0, 200000};  // Через 200 мс снова проверим поле.
        int ready_count = select(STDIN_FILENO + 1, &input, NULL, NULL, &timeout);
        if (ready_count == 0 || (ready_count == -1 && errno == EINTR)) {
            continue;
        }
        if (ready_count == -1) {
            perror("select");
            return 0;
        }

        char ch;
        ssize_t count = read(STDIN_FILENO, &ch, 1);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count < 0 || (count == 0 && length == 0)) {
            return 0;
        }
        if (count == 1 && ch != '\n') {
            if (length < 31) {
                text[length++] = ch;
            } else {
                too_long = 1;
            }
            continue;
        }

        text[length] = '\0';
        if (!too_long && strspn(text, " \t") != (size_t)length) {
            return 1;
        }
        puts(too_long ? "Слишком длинная строка. Максимум 31 байт"
                      : "Введи непустую строку");
        length = 0;
        too_long = 0;
        printf("%s", prompt);
        fflush(stdout);
    }
    return 0;
}

static int menu(void) {
    char choice[32];
    char argument[32];

    printf("Добро пожаловать, %s!\n", login);
    while (running) {
        puts("\n1. Создать игру");
        puts("2. Присоединиться к игре");
        puts("3. Пригласить игрока");
        puts("4. Выйти");
        puts("5. Проверить приглашение");
        puts("6. Показать поля и чей ход");
        puts("7. Выстрелить");

        if (!read_line("Выбери действие: ", choice)) {
            break;
        }
        if (strlen(choice) != 1 || choice[0] < '1' || choice[0] > '7') {
            puts("Выбери пункт от 1 до 7");
            continue;
        }

        enum Command command = choice[0] - '0';
        argument[0] = '\0';
        if (command == LOGOUT) {
            break;
        }
        if (command == CREATE_GAME || command == JOIN_GAME) {
            if (!read_line("Имя игры: ", argument)) {
                break;
            }
        }
        if (command == INVITE && !read_line("Логин игрока: ", argument)) {
            break;
        }

        if (command == SHOOT &&
            !read_line("Клетка (A1-J10): ", argument)) {
            break;
        }

        int result = send_command(command, argument);
        if (result == -1) {
            return 1;
        }
        if (command == CHECK_INVITE && result == 1) {
            if (!read_line("1. Принять  2. Отклонить: ", choice)) {
                break;
            }
            if (strcmp(choice, "1") == 0) {
                command = ACCEPT;
            } else if (strcmp(choice, "2") == 0) {
                command = DECLINE;
            } else {
                puts("Приглашение осталось открытым");
                continue;
            }
            if (send_command(command, argument) == -1) {
                return 1;
            }
        }
        
    }

    return send_command(LOGOUT, "") == 1 ? 0 : 1;
}

int main(void) {
    int status = 1;
    ready = SEM_FAILED;
    reply = SEM_FAILED;
    lock = SEM_FAILED;

    struct sigaction action = {0};
    action.sa_handler = stop_client;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);

    if (!read_line("Введи логин: ", login)) {
        return 1;
    }

    int fd = shm_open(SHM_NAME, O_RDWR, 0);
    if (fd == -1) {
        perror("shm_open");
        return 1;
    }
    shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE,
                  MAP_SHARED, fd, 0);
    close(fd);
    if (shared == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    do {
        ready = sem_open(SEM_READY, 0);
        if (ready == SEM_FAILED) {
            perror("sem_open ready");
            break;
        }
        reply = sem_open(SEM_REPLY, 0);
        if (reply == SEM_FAILED) {
            perror("sem_open reply");
            break;
        }
        lock = sem_open(SEM_LOCK, 0);
        if (lock == SEM_FAILED) {
            perror("sem_open lock");
            break;
        }

        if (send_command(LOGIN, "") == 1) {
            status = menu();
        }
    } while (0);

    if (lock != SEM_FAILED) {
        sem_close(lock);
    }
    if (reply != SEM_FAILED) {
        sem_close(reply);
    }
    if (ready != SEM_FAILED) {
        sem_close(ready);
    }
    munmap(shared, sizeof *shared);
    return status;
}

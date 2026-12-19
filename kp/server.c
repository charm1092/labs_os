#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <string.h>
#include <signal.h>
#include "shared.h"
#include "game.h"
#include <stdlib.h>
#include <time.h>
#include <ctype.h>

typedef struct {
    char name[32];
    int host;
    int guest;
    int invited;
    int turn;
    int winner;
    Field host_field;
    Field guest_field;
} Game;

static char players[MAX_PLAYERS][32];
static Game games[MAX_GAMES];

static volatile sig_atomic_t running = 1;

static void stop_server(int sig) {
    (void)sig;
    running = 0;
}

static int find_player(const char *login) {
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (strcmp(players[i], login) == 0) {
            return i;
        }
    }
    return -1;
}

// Пустое имя означает свободное место в массиве.
static Game *find_game(const char *name) {
    for (int i = 0; i < MAX_GAMES; i++) {
        if (strcmp(games[i].name, name) == 0) {
            return &games[i];
        }
    }
    return NULL;
}

static Game *player_game(int id) {
    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].name[0] && (games[i].host == id || games[i].guest == id)) {
            return &games[i];
        }
    }
    return NULL;
}

static void clear_invites(int id) {
    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].name[0] && games[i].invited == id) {
            games[i].invited = -1;
        }
    }
}

static int answer(SharedData *shared, int ok, const char *text) {
    strcpy(shared->answer, text);
    return ok;
}

static void copy_fields(SharedData *shared, const Game *game, int id) {
    const Field *enemy = (id == game->host) ? &game->guest_field : &game->host_field;
    shared->changed[id] = 0;
    shared->own = (id == game->host) ? game->host_field : game->guest_field;
    init_field(&shared->enemy);
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            Cell cell = enemy->cells[y][x];
            if (cell == HIT || cell == MISS) {
                shared->enemy.cells[y][x] = cell;
            }
        }
    }
    shared->finished = game->winner != -1;
    shared->my_turn = !shared->finished && game->turn == id;
}

static int play(SharedData *shared, Game *game, int id) {
    if (game == NULL || game->guest == -1) {
        return answer(shared, 0, "Для игры нужны два участника");
    }

    if (shared->command == SHOW_FIELDS) {
        copy_fields(shared, game, id);
        if (game->winner == -1) {
            return answer(shared, 1, "Текущая партия");
        }
        return answer(shared, 1, game->winner == id ? "Ты победил!" : "Ты проиграл");
    }

    if (game->winner != -1) {
        return answer(shared, 0, "Партия уже закончилась");
    }
    if (game->turn != id) {
        return answer(shared, 0, "Сейчас ход соперника");
    }

    const char *coord = shared->argument;
    int x = toupper((unsigned char)coord[0]) - 'A';
    int y;
    if (strlen(coord) == 2 && coord[1] >= '1' && coord[1] <= '9') {
        y = coord[1] - '1';
    } else if (strlen(coord) == 3 && strcmp(coord + 1, "10") == 0) {
        y = 9;
    } else {
        return answer(shared, 0, "Введи клетку от A1 до J10");
    }
    if (x < 0 || x >= SIZE || y >= SIZE) {
        return answer(shared, 0, "Введи клетку от A1 до J10");
    }

    int other = (id == game->host) ? game->guest : game->host;
    Field *enemy = (id == game->host) ? &game->guest_field : &game->host_field;
    if (!shoot(enemy, x, y)) {
        return answer(shared, 0, "Ты уже стрелял в эту клетку");
    }

    shared->changed[other] = 1;
    int hit = enemy->cells[y][x] == HIT;
    if (enemy->remaining == 0) {
        game->winner = id;
    } else if (!hit) {
        game->turn = other;
    }

    copy_fields(shared, game, id);
    if (game->winner == id) {
        return answer(shared, 1, "Ты победил!");
    }
    return answer(shared, 1, hit ? "Попадание!" : "Промах");
}

static int handle_command(SharedData *shared) {
    int id = find_player(shared->login);

    if (shared->command == LOGIN) {
        if (id != -1) {
            return answer(shared, 0, "Логин занят");
        }

        id = find_player("");
        if (id == -1) {
            return answer(shared, 0, "Сервер заполнен");
        }

        strcpy(players[id], shared->login);
        shared->player_id = id;
        shared->changed[id] = 0;
        printf("Подключился %s\n", players[id]);
        return answer(shared, 1, "Вход выполнен");
    }

    if (id == -1) {
        return answer(shared, 0, "Игрок не найден");
    }

    Game *game = player_game(id);
    switch (shared->command) {
        case CREATE_GAME:
            if (game != NULL) {
                return answer(shared, 0, "Ты уже в партии");
            }
            if (find_game(shared->argument) != NULL) {
                return answer(shared, 0, "Имя партии занято");
            }
            game = find_game("");
            if (game == NULL) {
                return answer(shared, 0, "Нет свободных мест для новой партии");
            }
            init_field(&game->host_field);
            init_field(&game->guest_field);
            if (!place_ships(&game->host_field) || !place_ships(&game->guest_field)) {
                return answer(shared, 0, "Не удалось расставить корабли");
            }

            strcpy(game->name, shared->argument);
            game->host = id;
            game->guest = -1;
            game->invited = -1;
            game->turn = -1;
            game->winner = -1;
            clear_invites(id);
            return answer(shared, 1, "Партия создана");

        case JOIN_GAME:
        case ACCEPT:
            if (game != NULL) {
                return answer(shared, 0, "Ты уже в партии");
            }
            game = find_game(shared->argument);
            if (game == NULL) {
                return answer(shared, 0, "Партия не найдена");
            }
            if (shared->command == ACCEPT && game->invited != id) {
                return answer(shared, 0, "Приглашение уже недействительно");
            }
            if (game->guest != -1) {
                return answer(shared, 0, "В партии уже два игрока");
            }
            game->guest = id;
            game->turn = game->host;
            game->invited = -1;
            clear_invites(id);
            shared->changed[game->host] = 1;
            shared->changed[game->guest] = 1;
            printf("Партия %s: %s и %s\n", game->name, players[game->host], players[id]);
            return answer(shared, 1, "Ты присоединился к партии");

        case INVITE: {
            if (game == NULL || id != game->host) {
                return answer(shared, 0, "Сначала создай партию");
            }
            if (game->guest != -1) {
                return answer(shared, 0, "В партии уже два игрока");
            }
            int other = find_player(shared->argument);
            if (other == -1) {
                return answer(shared, 0, "Такого игрока нет на сервере");
            }
            if (other == id) {
                return answer(shared, 0, "Нельзя пригласить себя");
            }
            if (player_game(other) != NULL) {
                return answer(shared, 0, "Игрок уже в партии");
            }
            game->invited = other;
            return answer(shared, 1, "Приглашение отправлено");
        }

        case CHECK_INVITE:
            for (int i = 0; i < MAX_GAMES; i++) {
                if (games[i].name[0] && games[i].invited == id) {
                    strcpy(shared->argument, games[i].name);
                    snprintf(shared->answer, sizeof shared->answer,
                             "%s приглашает тебя в партию %s", players[games[i].host], games[i].name);
                    return 1;
                }
            }
            return answer(shared, 0, "Приглашений нет");

        case DECLINE:
            game = find_game(shared->argument);
            if (game == NULL || game->invited != id) {
                return answer(shared, 0, "Приглашение уже недействительно");
            }
            game->invited = -1;
            return answer(shared, 1, "Приглашение отклонено");

        case LOGOUT:
            printf("Вышел %s\n", players[id]);
            players[id][0] = '\0';
            clear_invites(id);
            if (game != NULL) {
                shared->changed[game->host] = 0;
                if (game->guest != -1) {
                    shared->changed[game->guest] = 0;
                }
                *game = (Game){0};
            }
            return answer(shared, 1, "Выход выполнен");

        case SHOW_FIELDS:
        case SHOOT:
            return play(shared, game, id);
        default:
            return answer(shared, 0, "Неизвестная команда");
    }
}

int main(void) {
    srand(time(NULL));
    int status = 1;
    SharedData *shared = MAP_FAILED;
    sem_t *ready = SEM_FAILED;
    sem_t *reply = SEM_FAILED;
    sem_t *lock = SEM_FAILED;

    struct sigaction action = {0};
    action.sa_handler = stop_server;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);

    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (shm_fd < 0) {
        perror("shm_open");
        return 1;
    }

    do {
        if (ftruncate(shm_fd, sizeof *shared) < 0) {
            perror("ftruncate");
            break;
        }

        shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE,
                      MAP_SHARED, shm_fd, 0);
        if (shared == MAP_FAILED) {
            perror("mmap");
            break;
        }

        ready = sem_open(SEM_READY, O_CREAT | O_EXCL, 0600, 0);
        if (ready == SEM_FAILED) {
            perror("sem_open ready");
            break;
        }
        reply = sem_open(SEM_REPLY, O_CREAT | O_EXCL, 0600, 0);
        if (reply == SEM_FAILED) {
            perror("sem_open reply");
            break;
        }
        shared->running = 1;
        lock = sem_open(SEM_LOCK, O_CREAT | O_EXCL, 0600, 1);
        if (lock == SEM_FAILED) {
            perror("sem_open lock");
            break;
        }

        puts("Сервер запущен. Для остановки нажми Ctrl+C");
        fflush(stdout);

        status = 0;
        while (running) {
            if (sem_wait(ready) == -1) {
                if (!running) {
                    break;
                }
                perror("sem_wait ready");
                status = 1;
                break;
            }
            shared->ok = handle_command(shared);
            fflush(stdout);
            if (sem_post(reply) == -1) {
                perror("sem_post reply");
                status = 1;
                break;
            }
        }
    } while (0);

    if (lock != SEM_FAILED) {
        shared->running = 0;
        sem_post(reply);
        sem_close(lock);
        sem_unlink(SEM_LOCK);
    }
    if (reply != SEM_FAILED) {
        sem_close(reply);
        sem_unlink(SEM_REPLY);
    }
    if (ready != SEM_FAILED) {
        sem_close(ready);
        sem_unlink(SEM_READY);
    }
    if (shared != MAP_FAILED) {
        munmap(shared, sizeof *shared);
    }
    close(shm_fd);
    shm_unlink(SHM_NAME);
    return status;
}

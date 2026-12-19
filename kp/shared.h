#ifndef SHARED_H
#define SHARED_H
#include "game.h"

#define SHM_NAME "/bship_shm"
#define SEM_READY "/bship_ready"
#define SEM_REPLY "/bship_reply"
#define SEM_LOCK "/bship_lock"
#define MAX_GAMES 8
#define MAX_PLAYERS (2 * MAX_GAMES)

enum Command {
    LOGIN = 0,
    CREATE_GAME = 1,
    JOIN_GAME = 2,
    INVITE = 3,
    LOGOUT = 4,
    CHECK_INVITE = 5,
    SHOW_FIELDS = 6,
    SHOOT = 7,
    ACCEPT,
    DECLINE
};

typedef struct {
    enum Command command;
    char login[32];
    char argument[32];
    int ok;
    char answer[128];
    int running;
    Field own;
    Field enemy;
    int my_turn;
    int finished;
    int player_id;
    int changed[MAX_PLAYERS];
} SharedData;

#endif

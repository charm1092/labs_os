#ifndef GAME_H
#define GAME_H

#define SIZE 10
typedef enum {
    EMPTY,
    SHIP,
    HIT,
    MISS
} Cell;

typedef enum {
    HORIZONTAL,
    VERTICAL
} Direction;

typedef struct
{
    Cell cells[SIZE][SIZE];
    int remaining;
} Field;

void init_field(Field *field);
void print_field(const Field *field, int is_enemy);
int place_ship(Field *field, int x, int y, int length, Direction direction);
int can_place(const Field *field, int x, int y, int lenght, Direction direction);
int place_ships(Field *field);
int shoot(Field *field, int x, int y);

#endif
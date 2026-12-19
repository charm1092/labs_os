#include "game.h"
#include <stdio.h>
#include <stdlib.h>

void init_field(Field *field) {
    for (int i = 0; i < SIZE; i++)
    {
        for (int j = 0; j < SIZE; j++)
        {
            field->cells[i][j] = EMPTY;
        }
        
    }
    field->remaining = 0;
}

void print_field(const Field *field, int is_enemy) {
    printf("   A B C D E F G H I J\n");
    for (int i = 0; i < SIZE; i++)
    {
        printf("%2d ", i+1);
        for (int j = 0; j < SIZE; j++)
        {
            switch (field->cells[i][j])
            {
            case EMPTY:
                printf(". ");
                break;
            case SHIP:
                if (is_enemy == 1){
                    printf(". ");
                } else {
                    printf("# ");
                }
                break;
            case HIT:
                printf("X ");
                break;
            case MISS:
                printf("o ");
                break;
            }
        }
        
        printf("\n");
    }
    
}

int can_place(const Field *field, int x, int y,
              int length, Direction direction) {

    if (length < 1 || length > 4 ||
        x < 0 || x >= SIZE || y < 0 || y >= SIZE) {
        return 0;
    }

    for (int i = 0; i < length; i++) {
        int cx = x;
        int cy = y;

        if (direction == HORIZONTAL) {
            cx += i;
        } else {
            cy += i;
        }

        if (cx >= SIZE || cy >= SIZE) {
            return 0;
        }

        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int nx = cx + dx;
                int ny = cy + dy;

                if (nx < 0 || nx >= SIZE ||
                    ny < 0 || ny >= SIZE) {
                    continue;
                }

                if (field->cells[ny][nx] != EMPTY) {
                    return 0;
                }
            }
        }
    }

    return 1;
}

int place_ship(Field *field, int x, int y, int length, Direction direction) {
    if (!can_place(field, x, y, length, direction)) {
        return 0;
    }

    for (int i = 0; i < length; i++) {
        if (direction == HORIZONTAL) {
            field->cells[y][x+i] = SHIP;
        } else {
            field->cells[y+i][x] = SHIP;
        }
    }
   
    field->remaining += length;
    return 1;
}

int place_ships(Field *field) {
    int ships[] = {4, 3, 3, 2, 2, 2, 1, 1, 1, 1};

    for (int i = 0; i < 10; i++) {
        int placed = 0;

        for (int attempt = 0; attempt < 1000 && !placed; attempt++) {
            int x = rand() % SIZE;
            int y = rand() % SIZE;
            Direction direction = rand() % 2;

            placed = place_ship(field, x, y, ships[i], direction);
        }

        if (!placed) {
            init_field(field);
            return 0;
        }
    }
    
    return 1;
}

int shoot(Field *field, int x, int y) {
    if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) {
        return 0;
    }
    
    if (field->cells[y][x] == SHIP) {
        field->cells[y][x] = HIT;
        field->remaining--;
        return 1;
    } else if (field->cells[y][x] == EMPTY) {
        field->cells[y][x] = MISS;
        return 1;
    }    
    return 0;
    
}
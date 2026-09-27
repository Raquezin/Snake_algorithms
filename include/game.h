#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#include "circular_queue.h"

enum { CELL_EMPTY, CELL_SNAKE, CELL_APPLE };

typedef enum { MOVE_OK, MOVE_ATE, MOVE_WON, MOVE_DIED } MoveResult;

typedef struct {
    int t[ROWS][COLUMNS];
    Queue s;
    point apple;
    char direction;
    int steps_without_eating;
} GameState;

void game_init(GameState *state);
MoveResult move_snake(GameState *state);
bool game_over(const GameState *state, MoveResult result);
point snake_head(const GameState *state);
point snake_tail(const GameState *state);
void show_table(const GameState *state);

#endif

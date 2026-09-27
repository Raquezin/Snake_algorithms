#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"

point snake_head(const GameState *state) {
    return get_tail(&(state->s));
}

point snake_tail(const GameState *state) {
    return get_head(&(state->s));
}

static bool generate_apple(GameState *state) {
    point free_spots[MAX_SIZE];
    int count = 0;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            if (state->t[i][j] == CELL_EMPTY) {
                free_spots[count] = (point){i, j};
                count++;
            }
        }
    }

    if (count == 0) return false;

    int num = rand() % count;
    state->apple = free_spots[num];
    state->t[state->apple.x][state->apple.y] = CELL_APPLE;
    return true;
}

void game_init(GameState *state) {
    srand(time(NULL));
    memset(state, 0, sizeof(GameState));
    state->s = (Queue){ .front = -1, .rear = -1 };
    state->direction = 'd';

    int x = ROWS / 2;
    int y = COLUMNS / 2;
    push(&(state->s), (point){x, y});
    state->t[x][y] = CELL_SNAKE;
    generate_apple(state);
}

MoveResult move_snake(GameState *state) {
    point head = snake_head(state);
    point tail = snake_tail(state);

    switch (state->direction) {
        case 'w': head.x--; break;
        case 'd': head.y++; break;
        case 's': head.x++; break;
        case 'a': head.y--; break;
        default: return MOVE_OK;
    }

    if (0 > head.x || ROWS - 1 < head.x || 0 > head.y || COLUMNS - 1 < head.y) return MOVE_DIED;

    bool moves_into_tail = head.x == tail.x && head.y == tail.y;
    if (state->t[head.x][head.y] == CELL_SNAKE && !moves_into_tail) return MOVE_DIED;

    bool eats_apple = head.x == state->apple.x && head.y == state->apple.y;
    if (!eats_apple) {
        state->t[tail.x][tail.y] = CELL_EMPTY;
        pop(&(state->s));
    }

    state->t[head.x][head.y] = CELL_SNAKE;
    push(&(state->s), head);

    if (!eats_apple) {
        state->steps_without_eating++;
        return MOVE_OK;
    }

    state->steps_without_eating = 0;
    if (!generate_apple(state)) return MOVE_WON;
    return MOVE_ATE;
}

bool game_over(const GameState *state, MoveResult result) {
    if (result == MOVE_WON) {
        printf("You win\n");
        return true;
    }
    if (result == MOVE_DIED) {
        printf("You die (length %d)\n", get_size(&(state->s)));
        return true;
    }
    return false;
}

void show_table(const GameState *state) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) printf("%d ", state->t[i][j]);
        printf("\n");
    }
}

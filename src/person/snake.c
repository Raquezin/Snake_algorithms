#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "circular_queue.h"

typedef struct {
    int t[ROWS][COLUMNS];
    point free_spots[MAX_SIZE];
    Queue s;
    point apple;
    char direction;
} GameState;

void show_table(GameState *state) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) printf("%d ", state->t[i][j]);
        printf("\n");
    }
}

void generate_apple(GameState *state) {
    int count = 0;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            if (state->t[i][j] == 0) {
                state->free_spots[count] = (point){i, j};
                count++;
            }
        }
    }

    if (count == 0) {
        printf("You win");
        exit(1);
    }

    // random numbers between 0 and count
    int num = rand() % count;
    state->apple.x = state->free_spots[num].x;
    state->apple.y = state->free_spots[num].y;
    state->t[state->apple.x][state->apple.y] = 2;
}

void move_snake(GameState *state) {
    point head = get_tail(&(state->s));
    point tail = get_head(&(state->s));

    system("clear");
    switch (state->direction) {
        case 'w': head.x--; break;
        case 'd': head.y++; break;
        case 's': head.x++; break;
        case 'a': head.y--; break;
        default: return;
    }

    if (head.x != state->apple.x || head.y != state->apple.y) {
        state->t[tail.x][tail.y] = 0;
        pop(&(state->s));
    } else {
        generate_apple(state);
        state->t[state->apple.x][state->apple.y] = 2;
    }

    if (0 > head.x || ROWS - 1 < head.x || 0 > head.y || COLUMNS - 1 < head.y){
        printf("You die");
        exit(1);
    } else if(state->t[head.x][head.y] == 1) {
        printf("You die");
        exit(1);
    }
    state->t[head.x][head.y] = 1;
    push(&(state->s), head);
}

int main() {
    srand(time(NULL));
    GameState state = {
        {0},
        {{0, 0}},
        { { {0,0} }, -1, -1},
        {0, 0},
        '\0'
    };
    GameState *pstate = &state;

    // start condition
    int x = ROWS / 2;
    int y = COLUMNS / 2;
    push(&(pstate->s), (point){x,y}); pstate->t[x][y] = 1;
    generate_apple(pstate);

    // main loop
    while(1) {
        show_table(pstate);
        scanf("%c", &(state.direction));
        move_snake(pstate);
    }
    return 0;
}

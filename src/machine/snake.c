#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include "circular_queue.h"

typedef struct {
    int t[ROWS][COLUMNS];
    Queue s;
    point free_spots[MAX_SIZE];
    point path[MAX_SIZE];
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

int bfs(GameState *state, point s, point d) {
    static point vecinos[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    Queue cola = { { {0,0} }, -1, -1};
    Queue *pcola = &cola;
    int visitados[ROWS][COLUMNS] = {0};
    point padre[ROWS][COLUMNS];

    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            padre[i][j].x = -1;
            padre[i][j].y = -1;
        }
    }

    visitados[s.x][s.y] = 1;
    push(pcola, s);

    while (!isEmpty(pcola)) {
        point current = get_head(pcola);
        pop(pcola);

        if (current.x == d.x && current.y == d.y) break;

        for (int i = 0; i < 4; i++) {
            point vecino = {current.x + vecinos[i].x, current.y + vecinos[i].y};
            if (0 > vecino.x || ROWS - 1 < vecino.x || 0 > vecino.y || COLUMNS - 1 < vecino.y) continue;

            if (vecino.x == d.x && vecino.y == d.y);
            else if (state->t[vecino.x][vecino.y] == 1) continue;
            else if (visitados[vecino.x][vecino.y] == 1) continue;

            visitados[vecino.x][vecino.y] = 1;
            padre[vecino.x][vecino.y] = current;
            push(pcola, vecino);
        }
    }

    if (padre[d.x][d.y].x == -1 && padre[d.x][d.y].y == -1) {
        printf("No existe un camino libre.\n");
        return 0;
    }

    int count = 0;
    point current = d;

    while (!(current.x == -1 && current.y == -1)) {
        state->path[count++] = current;
        current = padre[current.x][current.y];
    }

    if (count < 2) {
        printf("count < 2\n");
        return 0;
    }

    return count;
}

void longest_path(GameState *state) {

}

void make_movement(point from, point to, GameState *state) {
    point res  = { to.x - from.x, to.y - from.y };
    if (res.x == -1 && res.y == 0) state->direction = 'w';
    else if (res.x == 1 && res.y == 0) state->direction = 's';
    else if (res.x == 0 && res.y == -1) state->direction = 'a';
    else if (res.x == 0 && res.y == 1) state->direction = 'd';
    move_snake(state);
}

void main_algorithm(GameState *state){
    while (1) {
        system("clear");
        show_table(state);
        int result = bfs(state, get_tail(&(state->s)), state->apple);
        if (result) {
            GameState copy;
            memcpy(&copy, state, sizeof(GameState));
            for (int i = result - 1; i > 0; i--) {
                point from = state->path[i];
                point to = state->path[i-1];
                make_movement(from, to, &copy);
            } 

            int life = bfs(&copy, get_tail(&(copy.s)), get_head(&(copy.s)));
            if (life) {
                make_movement(state->path[result - 1], state->path[result - 2], state);
            } else {
                printf("You will die\n");
                sleep(2);
                exit(1);
            }
        } else {
            move_snake(state);
        }
        // sleep(1);
        usleep(100000);
    }
}

int main() {
    srand(time(NULL));
    GameState state = {
        {0},
        { { {0,0} }, -1, -1},
        {{0, 0}},
        {{0, 0}},
        {0, 0},
        '\0'
    };
    GameState *pstate = &state;

    // start condition
    int x = ROWS / 2;
    int y = COLUMNS / 2;
    push(&(pstate->s), (point){x,y}); pstate->t[x][y] = 1;
    generate_apple(pstate);

    main_algorithm(pstate);
    return 0;
}

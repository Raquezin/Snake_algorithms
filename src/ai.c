#include <string.h>
#include "ai.h"

#define DETOUR_MAX_NODES 4
#define STUCK_LIMIT (4 * MAX_SIZE)

static const point vecinos[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

static bool same_point(point a, point b) {
    return a.x == b.x && a.y == b.y;
}

static bool inside_board(point p) {
    return 0 <= p.x && p.x < ROWS && 0 <= p.y && p.y < COLUMNS;
}

static char direction_between(point from, point to) {
    point res = { to.x - from.x, to.y - from.y };
    if (res.x == -1 && res.y == 0) return 'w';
    if (res.x == 1 && res.y == 0) return 's';
    if (res.x == 0 && res.y == -1) return 'a';
    return 'd';
}

static bool is_free(const GameState *state, const bool in_path[ROWS][COLUMNS], point p) {
    return inside_board(p) && state->t[p.x][p.y] != CELL_SNAKE && !in_path[p.x][p.y];
}

static bool leaves_lonely_cell(const GameState *state, const bool in_path[ROWS][COLUMNS], point cell, point target) {
    for (int i = 0; i < 4; i++) {
        point vecino = {cell.x + vecinos[i].x, cell.y + vecinos[i].y};
        if (same_point(vecino, target)) continue;
        if (!is_free(state, in_path, vecino)) continue;

        int free_neighbours = 0;
        for (int j = 0; j < 4; j++) {
            point next = {vecino.x + vecinos[j].x, vecino.y + vecinos[j].y};
            if (same_point(next, cell)) continue;
            if (is_free(state, in_path, next)) free_neighbours++;
        }
        if (free_neighbours == 0) return true;
    }
    return false;
}

static void mark_chain(bool in_path[ROWS][COLUMNS], point padre[ROWS][COLUMNS], point from, bool value) {
    for (point p = from; p.x != -1; p = padre[p.x][p.y]) in_path[p.x][p.y] = value;
}

typedef enum { CHECK_NOTHING, CHECK_FIRST_STEP, CHECK_WHOLE_PATH } LonelyCheck;

static int bfs(const GameState *state, point s, point d, point path[MAX_SIZE], LonelyCheck lonely_check) {
    Queue cola = { .front = -1, .rear = -1 };
    bool visitados[ROWS][COLUMNS] = {{false}};
    bool in_path[ROWS][COLUMNS] = {{false}};
    point padre[ROWS][COLUMNS];

    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) padre[i][j] = (point){-1, -1};
    }

    visitados[s.x][s.y] = true;
    push(&cola, s);

    while (!isEmpty(&cola)) {
        point current = get_head(&cola);
        pop(&cola);

        if (same_point(current, d)) break;

        bool check = lonely_check == CHECK_WHOLE_PATH ||
                     (lonely_check == CHECK_FIRST_STEP && same_point(current, s));

        if (check) mark_chain(in_path, padre, current, true);

        for (int i = 0; i < 4; i++) {
            point vecino = {current.x + vecinos[i].x, current.y + vecinos[i].y};
            if (!inside_board(vecino)) continue;
            if (visitados[vecino.x][vecino.y]) continue;
            if (!same_point(vecino, d) && state->t[vecino.x][vecino.y] == CELL_SNAKE) continue;
            if (check && leaves_lonely_cell(state, in_path, vecino, d)) continue;

            visitados[vecino.x][vecino.y] = true;
            padre[vecino.x][vecino.y] = current;
            push(&cola, vecino);
        }

        if (check) mark_chain(in_path, padre, current, false);
    }

    if (padre[d.x][d.y].x == -1) return 0;

    int count = 0;
    point current = d;
    while (current.x != -1) {
        path[count++] = current;
        current = padre[current.x][current.y];
    }
    return count;
}

typedef struct {
    const GameState *state;
    bool in_path[ROWS][COLUMNS];
    point target;
    point current[DETOUR_MAX_NODES];
    int current_len;
    point best[DETOUR_MAX_NODES];
    int best_len;
} Detour;

static void search_longest_detour(Detour *d) {
    point from = d->current[d->current_len - 1];

    for (int i = 0; i < 4; i++) {
        point next = {from.x + vecinos[i].x, from.y + vecinos[i].y};

        if (same_point(next, d->target)) {
            if (d->current_len + 1 > d->best_len) {
                memcpy(d->best, d->current, d->current_len * sizeof(point));
                d->best[d->current_len] = next;
                d->best_len = d->current_len + 1;
            }
            continue;
        }

        if (d->current_len + 2 > DETOUR_MAX_NODES) continue;
        if (!inside_board(next)) continue;
        if (d->state->t[next.x][next.y] == CELL_SNAKE) continue;
        if (d->in_path[next.x][next.y]) continue;

        d->in_path[next.x][next.y] = true;
        d->current[d->current_len++] = next;
        search_longest_detour(d);
        d->current_len--;
        d->in_path[next.x][next.y] = false;
    }
}

static int longest_path(const GameState *state, point path[MAX_SIZE], int len) {
    Detour d = { .state = state };
    for (int i = 0; i < len; i++) d.in_path[path[i].x][path[i].y] = true;

    int i = 0;
    while (i + 1 < len) {
        d.target = path[i + 1];
        d.current[0] = path[i];
        d.current_len = 1;
        d.best_len = 2;
        search_longest_detour(&d);

        if (d.best_len == 2) {
            i++;
            continue;
        }

        int extra = d.best_len - 2;
        memmove(&path[i + 1 + extra], &path[i + 1], (len - i - 1) * sizeof(point));
        for (int k = 1; k <= extra; k++) {
            path[i + k] = d.best[k];
            d.in_path[d.best[k].x][d.best[k].y] = true;
        }
        len += extra;
    }
    return len;
}

static bool path_is_safe(const GameState *state, const point path[MAX_SIZE], int len) {
    GameState copy = *state;
    for (int i = len - 1; i > 0; i--) {
        copy.direction = direction_between(path[i], path[i - 1]);
        MoveResult result = move_snake(&copy);
        if (result == MOVE_WON) return true;
        if (result == MOVE_DIED) return false;
    }

    point path_to_tail[MAX_SIZE];
    return bfs(&copy, snake_head(&copy), snake_tail(&copy), path_to_tail, CHECK_NOTHING) > 0;
}

char next_direction(const GameState *state) {
    point path[MAX_SIZE];
    point head = snake_head(state);
    point tail = snake_tail(state);

    int len = bfs(state, head, state->apple, path, CHECK_WHOLE_PATH);
    if (len == 0 || !path_is_safe(state, path, len)) {
        len = bfs(state, head, tail, path, CHECK_WHOLE_PATH);
        if (len == 0) len = bfs(state, head, tail, path, CHECK_FIRST_STEP);
        if (len == 0) len = bfs(state, head, tail, path, CHECK_NOTHING);
        len = longest_path(state, path, len);
    }

    if (len == 0) return state->direction;
    return direction_between(path[len - 1], path[len - 2]);
}

bool snake_is_stuck(const GameState *state) {
    return state->steps_without_eating > STUCK_LIMIT;
}

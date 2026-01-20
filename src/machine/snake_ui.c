#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>
#include "circular_queue.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

/* ---------- Definición de Colores ---------- */
const SDL_Color COLOR_BACKGROUND = { 45,  52,  71, 255 }; // #2d3447
const SDL_Color COLOR_GRID       = { 62,  69,  86, 255 }; // #3e4556
const SDL_Color COLOR_SNAKE      = { 95, 205, 150, 255 }; // #5FCD96
const SDL_Color COLOR_APPLE      = { 229, 75,  75, 255 }; // #E54B4B

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

typedef struct {
    int t[ROWS][COLUMNS];
    point free_spots[MAX_SIZE];
    Queue s;
    point apple;
    char direction;
    Uint32 last_move;
    bool has_turned;
    SDL_Texture *game_texture;
} GameState;

void generate_apple(int t[ROWS][COLUMNS], point *apple, point fs[MAX_SIZE]) {
    int count = 0;
    for (int i = 0; i < ROWS; ++i)
        for (int j = 0; j < COLUMNS; ++j)
            if (t[i][j] == 0) { fs[count] = (point){i,j}; ++count; }

    if (count == 0) { printf("You win\n"); exit(0); }

    int num = rand() % count;
    apple->x = fs[num].x;
    apple->y = fs[num].y;
    t[apple->x][apple->y] = 2;
}

void move_snake(char move, Queue *s, int t[ROWS][COLUMNS], point *apple, point fs[MAX_SIZE]) {
    point head = get_tail(s);
    point tail = get_head(s);

    switch (move) {
        case 'w': head.x--; break;
        case 'd': head.y++; break;
        case 's': head.x++; break;
        case 'a': head.y--; break;
        default: return;
    }

    if (head.x == apple->x && head.y == apple->y) {
        generate_apple(t, apple, fs);
    } else {
        t[tail.x][tail.y] = 0;
        pop(s);
    }

    if (head.x < 0 || head.x >= ROWS || head.y < 0 || head.y >= COLUMNS) {
        printf("%d\n", get_size(s));
        printf("You die (wall)\n"); exit(0);
    }
    if (t[head.x][head.y] == 1) {
        printf("%d\n", get_size(s));
        printf("You die (self)\n"); exit(0);
    }

    t[head.x][head.y] = 1;
    push(s, head);
}

/* ---------- BFS adaptado: calcula la siguiente dirección óptima (primer paso del camino más corto) ---------- */
void bfs_set_direction(GameState *state) {
    point s = get_tail(&(state->s)); // cabeza actual
    point d = state->apple;          // destino = manzana
    static point vecinos[4] = {{1,0},{0,1},{-1,0},{0,-1}};
    Queue cola = { { {0,0} }, -1, -1};
    Queue *pcola = &cola;
    int visitados[ROWS][COLUMNS] = {0};
    point padre[ROWS][COLUMNS];

    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLUMNS; j++)
            padre[i][j] = (point){-1, -1};

    visitados[s.x][s.y] = 1;
    push(pcola, s);

    while (!isEmpty(pcola)) {
        point current = get_head(pcola);
        pop(pcola);

        if (current.x == d.x && current.y == d.y) break;

        for (int i = 0; i < 4; i++) {
            point vecino = {current.x + vecinos[i].x, current.y + vecinos[i].y};
            if (vecino.x < 0 || vecino.x >= ROWS || vecino.y < 0 || vecino.y >= COLUMNS) continue;
            if (state->t[vecino.x][vecino.y] == 1) continue; // ocupado por la serpiente
            if (visitados[vecino.x][vecino.y]) continue;

            visitados[vecino.x][vecino.y] = 1;
            padre[vecino.x][vecino.y] = current;
            push(pcola, vecino);
        }
    }

    // si no hay camino hacia la manzana, no cambiamos la direccion aquí (se intentará otra lógica fuera)
    if (padre[d.x][d.y].x == -1) return;

    // reconstruir camino inverso desde d hasta s
    point path[MAX_SIZE];
    int count = 0;
    point cur = d;
    while (!(cur.x == -1 && cur.y == -1)) {
        path[count++] = cur;
        cur = padre[cur.x][cur.y];
    }

    // path[count-1] debe ser la cabeza s, path[count-2] el siguiente paso hacia la manzana
    if (count < 2) return;

    point from = path[count - 1]; // cabeza
    point to   = path[count - 2]; // siguiente celda en el camino hacia la manzana
    point res  = { to.x - from.x, to.y - from.y };

    if (res.x == -1 && res.y == 0) state->direction = 'w';
    else if (res.x == 1 && res.y == 0) state->direction = 's';
    else if (res.x == 0 && res.y == -1) state->direction = 'a';
    else if (res.x == 0 && res.y == 1) state->direction = 'd';
}

/* ---------- Funciones de Renderizado ---------- */

void draw_cell(SDL_Renderer *renderer, int row, int col, SDL_Color color) {
    int grid_area_width = WIDTH - 2 * PADDING;
    int grid_area_height = HEIGHT - 2 * PADDING;
    float cell_w = (float)grid_area_width / COLUMNS;
    float cell_h = (float)grid_area_height / ROWS;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_FRect rf = {
        (float)(PADDING + col * cell_w + 1),
        (float)(PADDING + row * cell_h + 1),
        (float)(cell_w - 2),
        (float)(cell_h - 2)
    };
    SDL_RenderFillRect(renderer, &rf);
}

void init_game_texture(GameState *state) {
    SDL_SetRenderTarget(renderer, state->game_texture);

    SDL_SetRenderDrawColor(renderer, COLOR_BACKGROUND.r, COLOR_BACKGROUND.g, COLOR_BACKGROUND.b, COLOR_BACKGROUND.a);
    SDL_RenderClear(renderer);

    int grid_area_width = WIDTH - 2 * PADDING;
    int grid_area_height = HEIGHT - 2 * PADDING;
    float cell_w = (float)grid_area_width / COLUMNS;
    float cell_h = (float)grid_area_height / ROWS;

    SDL_SetRenderDrawColor(renderer, COLOR_GRID.r, COLOR_GRID.g, COLOR_GRID.b, COLOR_GRID.a);
    for (int i = 0; i <= COLUMNS; ++i) {
        SDL_RenderLine(renderer, PADDING + i * cell_w, PADDING, PADDING + i * cell_w, PADDING + grid_area_height);
    }
    for (int i = 0; i <= ROWS; ++i) {
        SDL_RenderLine(renderer, PADDING, PADDING + i * cell_h, PADDING + grid_area_width, PADDING + i * cell_h);
    }

    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLUMNS; ++j) {
            if (state->t[i][j] == 1) {
                 draw_cell(renderer, i, j, COLOR_SNAKE);
            } else if (state->t[i][j] == 2) {
                 draw_cell(renderer, i, j, COLOR_APPLE);
            }
        }
    }

    SDL_SetRenderTarget(renderer, NULL);
}

/* ---------- SDL callbacks ---------- */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    SDL_SetAppMetadata("Snake", "1.0", "snake");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("snake_game", WIDTH, HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    GameState *state = (GameState*)SDL_malloc(sizeof(GameState));
    if (!state) return SDL_APP_FAILURE;
    *appstate = state;

    srand((unsigned)time(NULL));
    for (int i = 0; i < ROWS; ++i)
        for (int j = 0; j < COLUMNS; ++j)
            state->t[i][j] = 0;

    state->s = (Queue){{{0,0}}, -1, -1};
    int x = ROWS / 2;
    int y = COLUMNS / 2;
    push(&state->s, (point){x,y});
    state->t[x][y] = 1;

    generate_apple(state->t, &state->apple, state->free_spots);

    state->direction = 'd';
    state->last_move = SDL_GetTicks();
    state->has_turned = false;

    state->game_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                                            SDL_TEXTUREACCESS_TARGET, WIDTH, HEIGHT);
    if (!state->game_texture) {
         SDL_Log("Couldn't create texture: %s", SDL_GetError());
         return SDL_APP_FAILURE;
    }

    init_game_texture(state);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    GameState *state = (GameState*)appstate;
    if (!event) return SDL_APP_CONTINUE;

    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;

    /*
    if (event->type == SDL_EVENT_KEY_DOWN) {
        if (state->has_turned) {
            return SDL_APP_CONTINUE;
        }

        SDL_Keycode k = event->key.key;
        char new_dir = state->direction;

        if (k == SDLK_UP) new_dir = 'w';
        else if (k == SDLK_DOWN) new_dir = 's';
        else if (k == SDLK_LEFT) new_dir = 'a';
        else if (k == SDLK_RIGHT) new_dir = 'd';

        if (!((state->direction == 'w' && new_dir == 's') ||
              (state->direction == 's' && new_dir == 'w') ||
              (state->direction == 'a' && new_dir == 'd') ||
              (state->direction == 'd' && new_dir == 'a'))) {
            if (new_dir != state->direction) {
                state->direction = new_dir;
                state->has_turned = true;
            }
        }
    }
    */
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    GameState *state = (GameState*)appstate;
    if (!renderer || !state) return SDL_APP_CONTINUE;

    Uint32 now = SDL_GetTicks();
    if (now - state->last_move > TIMER) {
        state->has_turned = false;
        bfs_set_direction(state);
        point old_tail = get_head(&state->s);
        point old_apple_pos = state->apple;

        move_snake(state->direction, &state->s, state->t, &state->apple, state->free_spots);
        state->last_move = now;

        point new_head = get_tail(&state->s);

        SDL_SetRenderTarget(renderer, state->game_texture);

        draw_cell(renderer, new_head.x, new_head.y, COLOR_SNAKE);

        if (new_head.x == old_apple_pos.x && new_head.y == old_apple_pos.y) {
            draw_cell(renderer, state->apple.x, state->apple.y, COLOR_APPLE);
        } else {
            draw_cell(renderer, old_tail.x, old_tail.y, COLOR_BACKGROUND);
        }

        SDL_SetRenderTarget(renderer, NULL);
    }

    SDL_RenderTexture(renderer, state->game_texture, NULL, NULL);
    SDL_RenderPresent(renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    GameState *state = (GameState*)appstate;
    if (state) {
        if (state->game_texture) {
            SDL_DestroyTexture(state->game_texture);
        }
        SDL_free(state);
    }
    if (renderer) { SDL_DestroyRenderer(renderer); renderer = NULL; }
    if (window) { SDL_DestroyWindow(window); window = NULL; }
    SDL_Quit();
}

/* ---------- main: entrar con callbacks ---------- */
int main(int argc, char *argv[]) {
    return SDL_EnterAppMainCallbacks(argc, argv, SDL_AppInit, SDL_AppIterate, SDL_AppEvent, SDL_AppQuit);
}

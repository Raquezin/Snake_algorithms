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

void draw_connection(SDL_Renderer *renderer, point p1, point p2, SDL_Color color) {
    int grid_area_width = WIDTH - 2 * PADDING;
    int grid_area_height = HEIGHT - 2 * PADDING;
    float cell_w = (float)grid_area_width / COLUMNS;
    float cell_h = (float)grid_area_height / ROWS;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

    SDL_FRect r;
    // La conexión es horizontal
    if (p1.x == p2.x) {
        r.x = (float)(PADDING + fmin(p1.y, p2.y) * cell_w + cell_w/2);
        r.y = (float)(PADDING + p1.x * cell_h + 4); // +4 y -8 para hacerla más delgada
        r.w = cell_w;
        r.h = cell_h - 8;
    } else if (p1.y == p2.y) {
        r.x = (float)(PADDING + p1.y * cell_w + 4);
        r.y = (float)(PADDING + fmin(p1.x, p2.x) * cell_h + cell_h/2);
        r.w = cell_w - 8;
        r.h = cell_h;
    }
    else {
        return;
    }

    SDL_RenderFillRect(renderer, &r);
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

    draw_cell(renderer, state->apple.x, state->apple.y, COLOR_APPLE);

    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLUMNS; ++j) {
            if (state->t[i][j] == 1) {
                 draw_cell(renderer, i, j, COLOR_SNAKE);
            }
        }
    }

    if (get_size(&state->s) > 1) {
        for (int i = state->s.front; i != state->s.rear; i = (i + 1) % MAX_SIZE) {
            point current = state->s.queue[i];
            point next = state->s.queue[(i + 1) % MAX_SIZE];
            draw_connection(renderer, current, next, COLOR_SNAKE);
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
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    GameState *state = (GameState*)appstate;
    if (!renderer || !state) return SDL_APP_CONTINUE;

    Uint32 now = SDL_GetTicks();
    if (now - state->last_move > TIMER) {
        state->has_turned = false;

        point old_head = get_tail(&state->s);
        point old_tail = get_head(&state->s);
        point old_apple_pos = state->apple;
        bool ate_apple = false;

        // Necesitamos al vecino de la cola ANTES de que la cola se mueva
        point old_tail_neighbor = old_tail;
        if (get_size(&state->s) > 1) {
            old_tail_neighbor = state->s.queue[(state->s.front + 1) % MAX_SIZE];
        }

        move_snake(state->direction, &state->s, state->t, &state->apple, state->free_spots);
        state->last_move = now;

        point new_head = get_tail(&state->s);
        if (new_head.x == old_apple_pos.x && new_head.y == old_apple_pos.y) {
            ate_apple = true;
        }

        SDL_SetRenderTarget(renderer, state->game_texture);

        // --- DIBUJAR LA NUEVA CABEZA (Esta parte estaba bien) ---
        draw_cell(renderer, new_head.x, new_head.y, COLOR_SNAKE);
        if (get_size(&state->s) > 1) {
             draw_connection(renderer, old_head, new_head, COLOR_SNAKE);
        }

        // --- MANEJAR LA COLA Y LA MANZANA ---
        if (ate_apple) {
            draw_cell(renderer, state->apple.x, state->apple.y, COLOR_APPLE);
        } else {
            draw_connection(renderer, old_tail, old_tail_neighbor, COLOR_BACKGROUND);
            draw_cell(renderer, old_tail.x, old_tail.y, COLOR_BACKGROUND);
            if (get_size(&state->s) > 0) {
                draw_cell(renderer, old_tail_neighbor.x, old_tail_neighbor.y, COLOR_SNAKE);
            }
            if (get_size(&state->s) > 1) {
                point new_tail = get_head(&state->s);
                point segment_after_new_tail = state->s.queue[(state->s.front + 1) % MAX_SIZE];
                draw_connection(renderer, new_tail, segment_after_new_tail, COLOR_SNAKE);
            }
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

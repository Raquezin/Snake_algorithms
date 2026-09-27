#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "ai.h"
#include "game.h"
#include "sdl_game.h"

const SDL_Color COLOR_BACKGROUND = { 45,  52,  71, 255 };
const SDL_Color COLOR_GRID       = { 62,  69,  86, 255 };
const SDL_Color COLOR_TAIL       = { 40, 120,  95, 255 };
const SDL_Color COLOR_SNAKE      = { 95, 205, 150, 255 };
const SDL_Color COLOR_HEAD       = { 170, 240, 200, 255 };
const SDL_Color COLOR_APPLE      = { 229, 75,  75, 255 };

#define GRID_AREA_WIDTH (WIDTH - 2 * PADDING)
#define GRID_AREA_HEIGHT (HEIGHT - 2 * PADDING)
#define CELL_W ((float)GRID_AREA_WIDTH / COLUMNS)
#define CELL_H ((float)GRID_AREA_HEIGHT / ROWS)
#define GAP (SDL_min(CELL_W, CELL_H) * 0.15f)

typedef struct {
    GameState game;
    Uint64 last_move;
    bool has_turned;
} App;

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

static void set_color(SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

static SDL_Color lerp_color(SDL_Color a, SDL_Color b, float t) {
    return (SDL_Color){
        (Uint8)(a.r + (b.r - a.r) * t),
        (Uint8)(a.g + (b.g - a.g) * t),
        (Uint8)(a.b + (b.b - a.b) * t),
        255,
    };
}

static void draw_cell(point p, SDL_Color color) {
    SDL_FRect r;
    r.x = PADDING + p.y * CELL_W + GAP;
    r.y = PADDING + p.x * CELL_H + GAP;
    r.w = CELL_W - 2 * GAP;
    r.h = CELL_H - 2 * GAP;

    set_color(color);
    SDL_RenderFillRect(renderer, &r);
}

static void draw_connection(point p1, point p2, SDL_Color color) {
    SDL_FRect r;
    if (p1.x == p2.x) {
        r.x = PADDING + SDL_min(p1.y, p2.y) * CELL_W + CELL_W / 2;
        r.y = PADDING + p1.x * CELL_H + GAP;
        r.w = CELL_W;
        r.h = CELL_H - 2 * GAP;
    } else {
        r.x = PADDING + p1.y * CELL_W + GAP;
        r.y = PADDING + SDL_min(p1.x, p2.x) * CELL_H + CELL_H / 2;
        r.w = CELL_W - 2 * GAP;
        r.h = CELL_H;
    }

    set_color(color);
    SDL_RenderFillRect(renderer, &r);
}

static void draw_game(const GameState *game) {
    set_color(COLOR_BACKGROUND);
    SDL_RenderClear(renderer);

    set_color(COLOR_GRID);
    for (int i = 0; i <= COLUMNS; i++) {
        SDL_RenderLine(renderer, PADDING + i * CELL_W, PADDING, PADDING + i * CELL_W, PADDING + GRID_AREA_HEIGHT);
    }
    for (int i = 0; i <= ROWS; i++) {
        SDL_RenderLine(renderer, PADDING, PADDING + i * CELL_H, PADDING + GRID_AREA_WIDTH, PADDING + i * CELL_H);
    }

    draw_cell(game->apple, COLOR_APPLE);

    const Queue *s = &(game->s);
    int length = get_size(s);
    for (int i = s->front, k = 0; i != s->rear; i = (i + 1) % MAX_SIZE, k++) {
        point current = s->queue[i];
        point next = s->queue[(i + 1) % MAX_SIZE];
        SDL_Color color = lerp_color(COLOR_TAIL, COLOR_SNAKE, (float)k / length);
        draw_cell(current, color);
        draw_connection(current, next, color);
    }
    draw_cell(s->queue[s->rear], COLOR_HEAD);

    SDL_RenderPresent(renderer);
}

static char key_to_direction(SDL_Keycode k) {
    switch (k) {
        case SDLK_UP: return 'w';
        case SDLK_DOWN: return 's';
        case SDLK_LEFT: return 'a';
        case SDLK_RIGHT: return 'd';
        default: return '\0';
    }
}

static bool is_opposite(char a, char b) {
    return (a == 'w' && b == 's') ||
           (a == 's' && b == 'w') ||
           (a == 'a' && b == 'd') ||
           (a == 'd' && b == 'a');
}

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

    App *app = SDL_calloc(1, sizeof(App));
    if (!app) return SDL_APP_FAILURE;
    *appstate = app;

    game_init(&(app->game));
    app->last_move = SDL_GetTicks();
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    App *app = appstate;

    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    if (event->type != SDL_EVENT_KEY_DOWN) return SDL_APP_CONTINUE;
    if (sdl_autopilot || app->has_turned) return SDL_APP_CONTINUE;

    char new_dir = key_to_direction(event->key.key);
    if (new_dir == '\0') return SDL_APP_CONTINUE;
    if (new_dir == app->game.direction) return SDL_APP_CONTINUE;
    if (is_opposite(new_dir, app->game.direction)) return SDL_APP_CONTINUE;

    app->game.direction = new_dir;
    app->has_turned = true;
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    App *app = appstate;

    Uint64 now = SDL_GetTicks();
    if (now - app->last_move > TIMER) {
        app->last_move = now;
        app->has_turned = false;

        if (sdl_autopilot) app->game.direction = next_direction(&(app->game));

        MoveResult result = move_snake(&(app->game));
        if (sdl_autopilot && snake_is_stuck(&(app->game))) result = MOVE_DIED;
        if (game_over(&(app->game), result)) return SDL_APP_SUCCESS;
    }

    draw_game(&(app->game));
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    SDL_free(appstate);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

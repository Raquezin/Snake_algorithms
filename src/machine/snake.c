#include <stdlib.h>
#include <unistd.h>
#include "ai.h"
#include "game.h"

int main() {
    GameState state;
    game_init(&state);

    MoveResult result = MOVE_OK;
    while (1) {
        system("clear");
        show_table(&state);
        if (game_over(&state, result)) break;

        state.direction = next_direction(&state);
        result = move_snake(&state);
        if (snake_is_stuck(&state)) result = MOVE_DIED;
        usleep(100000);
    }
    return 0;
}

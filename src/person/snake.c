#include <stdio.h>
#include <stdlib.h>
#include "game.h"

int main() {
    GameState state;
    game_init(&state);

    MoveResult result = MOVE_OK;
    while (1) {
        system("clear");
        show_table(&state);
        if (game_over(&state, result)) break;

        if (scanf(" %c", &(state.direction)) != 1) break;
        result = move_snake(&state);
    }
    return 0;
}

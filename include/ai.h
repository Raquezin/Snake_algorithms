#ifndef AI_H
#define AI_H

#include "game.h"

char next_direction(const GameState *state);
bool snake_is_stuck(const GameState *state);

#endif

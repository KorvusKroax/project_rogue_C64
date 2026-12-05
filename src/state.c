#include "state.h"

#include <string.h>

#pragma bss(game_state)
struct GameState game;
#pragma bss(bss)

struct Options options;

void reset_game_state(uint32_t seed)
{
    memset(&game, 0, sizeof(game));
    game.seed = seed;
}

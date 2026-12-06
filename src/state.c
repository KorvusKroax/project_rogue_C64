#include "state.h"

#include <string.h>

#pragma bss(game_state)
struct GameState game;
#pragma bss(bss)

// ideiglenes, a névbekérésig (M10-05): a név rögzített
struct Options options = {
    OPTION_TOMBSTONE, INVENTORY_CLEAR, "Player",
    #ifdef HAS_SAVE_AND_RESTORE
        "rogue.sav"
    #endif
};

void reset_game_state(uint32_t seed)
{
    memset(&game, 0, sizeof(game));
    game.seed = seed;
}

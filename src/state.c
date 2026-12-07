#include "state.h"

#include <string.h>

#pragma bss(game_state)
struct GameState game;
#pragma bss(bss)

// a név alapértéke a „rogue”, a címképernyő névbekérése írja át
struct Options options = {
    OPTION_TOMBSTONE, INVENTORY_CLEAR, "rogue", "slime-mold",
    #ifdef HAS_SAVE_AND_RESTORE
        "rogue.sav"
    #endif
};

void reset_game_state(uint32_t seed)
{
    memset(&game, 0, sizeof(game));
    game.seed = seed;
}

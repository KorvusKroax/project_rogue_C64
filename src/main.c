#include <stdbool.h>

#include "platform/disk.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "platform/startup_code.h"
#include "game.h"
#include "rng.h"
#include "state.h"

#ifdef DEVMODE
    #include "dev/dev.h"
#endif

int main(void)
{
    hide_basic_rom();
    platform_init();
    rng_init();

    #ifdef HAS_SAVE_AND_RESTORE
        options.disk_device = get_game_device();
    #endif

    #ifdef DEVMODE
        // a fejlesztői buildben nincs címképernyő (10.9): az első játék seedje az indítóképernyőé, a többié a hardveres időzítőkből
        reset_game_state(calculate_seed());
        #ifdef DEV_SEED
            game.seed = DEV_SEED;
        #endif

        dev_run_start_screen();
        uint32_t seed = game.seed;
    #endif

    screen_clear();
    set_screen_colors(0, 0, 15);

    // ideiglenes: a ranglista (M10-03) és a címképernyő (M10-05) elkészültéig a játék közvetlenül indul, és a vége (halál,
    // győzelem, kilépés) után billentyűre újra, új seeddel
    while (true) {
        #ifdef DEVMODE
            prepare_new_game(seed);
        #else
            load_screen_module(TITLE_MODULE_FILE_NAME);
            prepare_new_game(calculate_seed());
        #endif
        run_game();
        #ifdef DEVMODE
            seed = calculate_seed();
        #endif
    }
}

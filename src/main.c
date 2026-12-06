#include <stdbool.h>

#include "platform/disk.h"
#include "platform/platform.h"
#include "platform/screen.h"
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

    reset_game_state(calculate_seed());

    #ifdef DEVMODE
        #ifdef DEV_SEED
            game.seed = DEV_SEED;
        #endif

        dev_run_start_screen();
    #endif

    screen_clear();
    set_screen_colors(0, 0, 15);

    // ideiglenes: a ranglista (M10-03) és a címképernyő (M10-05) elkészültéig a játék közvetlenül indul, és a vége (halál,
    // győzelem, kilépés) után billentyűre újra; a death és a victory a játékállapot helyére töltődött, ezért a következő játék
    // nullázott állapottal és új seeddel indul
    while (true) {
        run_game();
        reset_game_state(calculate_seed());
    }
}

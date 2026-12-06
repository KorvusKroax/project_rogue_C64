#include <stdbool.h>
#include <stddef.h>

#include "platform/disk.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "platform/startup_code.h"
#include "game.h"
#include "message.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "title_screen.h"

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

    // a játék vége (halál, győzelem, kilépés) után ideiglenesen, a ranglistáig (M10-03) billentyűre a címképernyő jön, a fejlesztői
    // buildben új játék, új seeddel
    while (true) {
        #ifdef DEVMODE
            prepare_new_game(seed);
        #else
            load_screen_module(TITLE_MODULE_FILE_NAME);
            // ideiglenes: az R a mentett játék betöltésével jön (M10-05), addig a menü újra megjelenik
            while (show_title_menu() != TITLE_CHOICE_NEW_GAME) {}
            // a seed a név bekérése után a hardveres időzítőkből (10.6); a szöveg a szintgenerálás végéig látszik (run_game)
            uint32_t seed = calculate_seed();
            message_format(text_hello, options.player_name, NULL, 0);
            prepare_new_game(seed);
        #endif
        run_game();
        #ifdef DEVMODE
            seed = calculate_seed();
        #endif
    }
}

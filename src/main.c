#include <stdbool.h>
#include <stddef.h>

#include "platform/disk.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "platform/startup_code.h"
#include "game.h"
#include "message.h"
#include "options_file.h"
#include "options_menu.h"
#include "player.h"
#include "rng.h"
#include "save.h"
#include "state.h"
#include "text_list.h"
#include "texts.h"
#include "title_screen.h"

#ifdef DEVMODE
    #include "dev/dev.h"
#endif

int main(void)
{
    hide_basic_rom();
    platform_init();

    #ifdef HAS_SAVE_AND_RESTORE
        options.disk_device = get_game_device();
    #endif
    #ifdef HAS_OPTIONS_MENU
        // a szövegek betöltése után, amíg a játék lemeze biztosan bent van (10.7)
        load_options_file();
    #endif

    #ifdef DEVMODE
        // a fejlesztői buildben nincs címképernyő (10.9): az első játék seedje az indítóképernyőé, a többié a hardveres időzítőkből
        reset_game_state(calculate_seed());
        #ifdef DEV_SEED
            game.seed = DEV_SEED;
        #endif

        dev_run_start_screen();
        uint32_t seed = game.seed;
        screen_clear();
    #else
        load_screen_module(TITLE_MODULE_FILE_NAME);
    #endif

    // a játék vége után a title betöltése, és a halál, a győzelem és a kilépés után szóközre a címképernyő (10.10); a fejlesztői
    // buildben szóközre új játék, új seeddel
    while (true) {
        #ifdef DEVMODE
            prepare_new_game(seed);
            run_game();
            wait_for_space_on_bottom_row();
            seed = calculate_seed();
        #else
            uint8_t choice = show_title_menu();
            if (choice == TITLE_CHOICE_OPTIONS) {
                // a title a memóriában marad, utána újra a címképernyő (10.10); ESC után a mentés kérdése elmarad
                if (show_options_menu()) {
                    ask_to_save_options_file();
                }
                continue;
            }
            bool is_game_played = choice == TITLE_CHOICE_NEW_GAME;
            if (is_game_played) {
                // a seed a név bekérése után a hardveres időzítőkből (10.6); a szöveg a szintgenerálás végéig látszik (run_game)
                uint32_t seed = calculate_seed();
                message_format(text_hello, options.player_name, NULL, 0);
                prepare_new_game(seed);
                run_game();
            } else if (restore_game()) {
                is_game_played = true;
                continue_game();
            }
            // a halál, a győzelem és a kilépés után a sírkő, az eladási lista vagy a kilépés sora a betöltés alatt is látszik, és utána
            // szóközre vár; a mentés után és ha a betöltés elmaradt (ESC, hiba: a beolvasás a title-t felülírhatta, 10.10) a
            // képernyő üres, és utána rögtön a címképernyő jön
            bool is_waiting_after_game = is_game_played && !has_player_saved();
            if (!is_waiting_after_game) {
                screen_clear();
            }
            load_screen_module(TITLE_MODULE_FILE_NAME);
            message_forget_bar();
            if (is_waiting_after_game) {
                wait_after_game();
            }
        #endif
    }
}

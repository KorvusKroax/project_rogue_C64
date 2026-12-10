#include "robot.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../game.h"
#include "../player.h"
#include "../state.h"

#define ROBOT_GAME_COUNT  50                    // ennyi játék, mindegyik a saját seedjével
#define ROBOT_FIRST_SEED  1UL                   // az első játék seedje; a többié eggyel-eggyel nagyobb

// a robot az invariáns-hibánál a seedet az előjeles put_int-tel írja ki
#if ROBOT_FIRST_SEED + ROBOT_GAME_COUNT - 1 > 2147483647UL
    #error "a seed túl nagy a kiíráshoz"
#endif

// a kezdő mélységek körbe, a játék sorszáma szerint, és mindegyikhez a játékos kezdő tapasztalati szintje: a mélyebb szinteken a
// játékos erősebben indul, hogy ne haljon meg rögtön (a HP-t a szintlépés dobja hozzá, mint a játékban)
static const uint8_t start_levels[] = { 1, 1, 10, 26, 40 };
static const uint8_t start_experience_levels[] = { 1, 1, 8, 13, 16 };

#define START_LEVEL_COUNT  (sizeof(start_levels) / sizeof(start_levels[0]))

#if EXPERIENCE_LEVEL_MAX < 16
    #error "a kezdő tapasztalati szint nagyobb a legnagyobbnál"
#endif

// a robotprogram: a játék, amelyet egy robot játszik; VICE-ben warp módban; ESC-re a folyó játék a kilépéssel véget ér, és nem jön
// több; az eredményt a kilépési kód jelzi
int main(void)
{
    init_test_program();

    uint8_t played_count = 0;
    uint32_t total_turns = 0;
    uint8_t deepest_level = 0;

    while (played_count < ROBOT_GAME_COUNT && !is_robot_stopped) {
        uint32_t seed = ROBOT_FIRST_SEED + played_count;
        uint8_t start_index = played_count % START_LEVEL_COUNT;

        prepare_new_game(seed);
        game.dungeon_level = start_levels[start_index];
        game.max_level = start_levels[start_index];
        uint8_t experience_level = start_experience_levels[start_index];
        if (experience_level > 1) {
            // a szint küszöbe az előző szint indexén
            game.player.experience = experience_thresholds[experience_level - 2];
            update_experience_level();
        }

        start_robot(seed);
        run_game();

        played_count++;
        total_turns += robot_turn_count;
        if (robot_deepest_level > deepest_level) {
            deepest_level = robot_deepest_level;
        }
    }

    screen_clear();
    set_screen_cursor(0, 0);
    put_text("Robot games: ");
    put_int(played_count, 0);
    put_text("/");
    put_int(ROBOT_GAME_COUNT, 0);
    if (is_robot_stopped) {
        put_text(" STOP");
    }
    move_screen_cursor_to_next_row();
    put_text("turns: ");
    put_int(total_turns, 0);
    put_text(", deepest level: ");
    put_int(deepest_level, 0);

    end_test_program(true);
}

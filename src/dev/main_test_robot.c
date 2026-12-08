#include "robot.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../game.h"

#define ROBOT_GAME_COUNT  12                    // ideiglenes: a viselkedés kipróbálásához

static uint16_t command_counts[ROBOT_GAME_COUNT];
static uint8_t deepest_levels[ROBOT_GAME_COUNT];

// a robotprogram: a játék, amelyet egy robot játszik; VICE-ben warp módban; ESC-re leáll; az eredményt a kilépési kód jelzi
int main(void)
{
    init_test_program();

    for (uint8_t game_index = 0; game_index < ROBOT_GAME_COUNT; game_index++) {
        uint32_t seed = game_index + 1;
        prepare_new_game(seed);
        start_robot(seed);
        run_game();
        command_counts[game_index] = robot_command_count;
        deepest_levels[game_index] = robot_deepest_level;
    }

    screen_clear();
    set_screen_cursor(0, 0);
    for (uint8_t game_index = 0; game_index < ROBOT_GAME_COUNT; game_index++) {
        put_int(game_index + 1, 0);
        put_text(": depth ");
        put_int(deepest_levels[game_index], 0);
        put_text(", commands ");
        put_int(command_counts[game_index], 0);
        move_screen_cursor_to_next_row();
    }

    end_test_program(true);
}

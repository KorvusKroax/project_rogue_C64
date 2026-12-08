#include "robot.h"
#include "test_runner.h"

#include "../game.h"

#define ROBOT_SEED  1UL                         // a játék seedje

// a robotprogram: a játék, amelyet egy robot játszik; VICE-ben warp módban; ESC-re leáll; az eredményt a kilépési kód jelzi
int main(void)
{
    init_test_program();

    prepare_new_game(ROBOT_SEED);
    start_robot(ROBOT_SEED);
    run_game();

    end_test_program(true);
}

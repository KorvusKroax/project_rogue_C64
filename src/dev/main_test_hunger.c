#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../message.h"

#define STARVATION_TEST_SEED_COUNT  20          // ennyi maggal: ha a halál után ájulás jönne, valamelyiknél előjönne
#define EAT_FOOD_TEST_SEED_COUNT    20          // ennyi maggal: az evés étele a tartományán belül változik

static const struct DevTest hunger_tests[] = {
    { "HUNGER-NEW-GAME", test_hunger_new_game, 1 },
    { "HUNGER-LIMITS", test_hunger_limits, 1 },
    { "HUNGER-STOMACH", test_hunger_stomach, 1 },
    { "HUNGER-RINGS", test_hunger_rings, 1 },
    { "HUNGER-INTERRUPT", test_hunger_interrupt, 1 },
    { "BATTLE-FLUSH", test_battle_flush, 1 },
    { "HUNGER-FAINT", test_hunger_faint, 1 },
    { "STARVATION", test_starvation, STARVATION_TEST_SEED_COUNT },
    { "HUNGER-TURN", test_hunger_turn, 1 },
    { "EAT-ITEM", test_eat_item, 1 },
    { "EAT-FOOD", test_eat_food, EAT_FOOD_TEST_SEED_COUNT },
    { "EAT-TASTE", test_eat_taste, 1 },
    { "REGEN-SLOW", test_regeneration_slow, 1 },
    { "REGEN-FAST", test_regeneration_fast, 1 },
    { "REGEN-RINGS", test_regeneration_rings, 1 },
    { "REGEN-RESET", test_regeneration_reset, 1 },
    { "WANDER-START", test_wander_start, 1 },
    { "WANDER-COUNTDOWN", test_wander_countdown, 1 },
    { "WANDER-FREQUENCY", test_wander_frequency, 1 },
    { "WANDER-FULL", test_wander_full, 1 },
    { "WANDER-MONSTER", test_wander_monster, 1 },
    { "WANDER-DETECTION", test_wander_detection, 1 },
    { "WANDER-PLAYER-ROOM", test_wander_player_room, 1 },
    { "WANDER-MAZE", test_wander_maze, 1 },
    { "WANDER-NO-SPACE", test_wander_no_space, 1 },
    { "RING-SEARCHING", test_ring_searching, 1 },
    { "RING-TELEPORTATION", test_ring_teleportation, 1 },
};

int main(void)
{
    init_test_program();

    // az üzenetsáv sorait az éhség, az evés és a támadások üzenetei használják; a teli sáv nem vár szóközre
    set_message_more_wait(false);
    set_screen_cursor(0, MESSAGE_ROW + MESSAGE_ROW_COUNT);
    put_text("Hunger tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(hunger_tests, TEST_COUNT(hunger_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

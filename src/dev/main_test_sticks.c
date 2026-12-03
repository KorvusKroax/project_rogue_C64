#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../message.h"

static const struct DevTest stick_tests[] = {
    { "ZAP", test_zap_item, 1 },
    { "LIGHT", test_light_stick, 1 },
    { "MONSTER-PATH", test_stick_monster_path, 1 },
    { "MONSTER-STICKS", test_stick_monster_effects, 1 },
    { "STICK-FLYTRAP", test_stick_flytrap, 1 },
    { "MAGIC-MISSILE", test_magic_missile, 1 },
    { "BOLT-BOUNCE", test_bolt_bounce, 1 },
    { "BOLT-PLAYER", test_bolt_player, 1 },
    { "BOLT-MONSTER", test_bolt_monster, 1 },
    { "DRAIN-LIFE", test_drain_life, 1 },
    { "DRAGON-FLAME", test_dragon_flame, 1 },
    { "DRAGON-ROUND", test_dragon_round, 1 },
};

int main(void)
{
    init_test_program();

    // az üzenetsáv sorait a pálcák üzenetei használják; a teli sáv nem vár szóközre
    set_message_more_wait(false);
    set_screen_cursor(0, MESSAGE_ROW + MESSAGE_ROW_COUNT);
    put_text("Stick tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(stick_tests, TEST_COUNT(stick_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

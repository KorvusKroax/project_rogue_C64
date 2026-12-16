#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../message.h"

static const struct DevTest trap_tests[] = {
    { "TRAP-REVEAL", test_trap_reveal, 1 },
    { "TRAP-LEVITATION", test_trap_levitation, 1 },
    { "TRAP-EFFECTS", test_trap_effects, 1 },
    { "ARROW-TRAP", test_arrow_trap, 1 },
    { "DART-TRAP", test_dart_trap, 1 },
    { "TRAP-ARMOR", test_trap_armor, 1 },
    { "TRAP-IDENTIFY", test_trap_identify, 1 },
    { "TRAP-SEARCH", test_trap_search, 1 },
    { "LEVEL-CHANGE", test_level_change, 1 },
};

int main(void)
{
    init_test_program();

    // az üzenetsáv sorait a csapdák üzenetei használják; a teli sáv nem vár szóközre
    set_message_more_wait(false);
    set_screen_cursor(0, MESSAGE_ROW + MESSAGE_ROW_COUNT);
    put_text("Trap tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(trap_tests, TEST_COUNT(trap_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

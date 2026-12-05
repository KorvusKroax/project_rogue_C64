#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"

static const struct DevTest endings_tests[] = {
    { "END-DEATH MODULE", test_death_module, 1 },
};

int main(void)
{
    init_test_program();

    put_text("Ending tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(endings_tests, TEST_COUNT(endings_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

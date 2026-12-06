#include "tests.h"
#include "test_runner.h"

#include "../platform/disk.h"
#include "../platform/screen.h"
#include "../message.h"
#include "../state.h"

static const struct DevTest save_tests[] = {
    { "SAVE-ESCAPE", test_save_escape, 1 },
    { "SAVE-NEW FILE", test_save_new_file, 1 },
    // a fájlt a SAVE-NEW FILE hozza létre
    { "SAVE-OVERWRITE", test_save_overwrite, 1 },
    { "SAVE-NO DEVICE", test_save_device_not_present, 1 },
};

int main(void)
{
    init_test_program();
    set_message_more_wait(false);
    // a játékban a main.c állítja be
    options.disk_device = get_game_device();

    put_text("Save tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(save_tests, TEST_COUNT(save_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

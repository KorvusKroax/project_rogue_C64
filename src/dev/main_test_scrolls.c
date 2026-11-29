#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../message.h"

static const struct DevTest scroll_tests[] = {
    { "SCROLL-READ", test_read_item, 1 },
    { "SCROLL-LOOK", test_read_look, 1 },
    { "SCROLL-IDENTIFY", test_scroll_identification, 1 },
    { "SCROLL-MESSAGES", test_scroll_messages, 1 },
    { "HOLD-MONSTER", test_hold_monster, 1 },
    { "ENCHANT-SCROLLS", test_enchant_scrolls, 1 },
    { "MAGIC-MAPPING", test_magic_mapping, 1 },
    { "IDENTIFY-SCROLLS", test_identify_scrolls, 1 },
    { "TELEPORT", test_teleport, 1 },
    { "SCARE-PICKUP", test_scare_monster_pickup, 1 },
    { "SCARE-FLOOR", test_scare_monster_floor, 1 },
    { "SCARE-DEST", test_scare_monster_destination, 1 },
    { "CREATE-MONSTER", test_create_monster, 1 },
    { "FOOD-DETECTION", test_food_detection, 1 },
    { "HALLU-COLORS", test_hallucinated_colors, 1 },
    { "CONFUSION-HIT", test_monster_confusion_hit, 1 },
};

int main(void)
{
    init_test_program();

    // az üzenetsáv sorait a tekercsek üzenetei használják; a teli sáv nem vár szóközre
    set_message_more_wait(false);
    set_screen_cursor(0, MESSAGE_ROW + MESSAGE_ROW_COUNT);
    put_text("Scroll tests:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(scroll_tests, TEST_COUNT(scroll_tests));
    if (!all_ok) {
        put_failed_test_names("Test failed: ");
    }

    end_test_program(all_ok);
}

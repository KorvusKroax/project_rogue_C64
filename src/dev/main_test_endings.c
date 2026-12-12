#include "tests.h"
#include "test_runner.h"

#include "../platform/screen.h"

static const struct DevTest endings_tests[] = {
    { "END-GOLD AFTER DEATH", test_gold_after_death, 1 },
    { "END-DEATH MODULE", test_death_module, 1 },
    { "END-TOMBSTONE", test_tombstone, TOMBSTONE_CASE_COUNT },
    { "END-KILLED BY LINE", test_killed_by_line, KILLED_BY_CASE_COUNT },
    { "END-WIN AT FIRST LEVEL", test_win_at_first_level, 1 },
    { "END-QUIT", test_quit, 1 },
    { "END-GAME RESULT", test_game_result, 1 },
    { "END-MESSAGE BAR", test_forget_message_bar, 1 },
    // a victory előtt: a térképrétegeket kitölti
    { "END-NEW GAME", test_new_game_preparation, 1 },
    // a victory betöltése után: a következők a modult használják
    { "END-VICTORY MODULE", test_victory_module, 1 },
    { "END-ITEM WORTH", test_item_worth, ITEM_WORTH_CASE_COUNT },
    { "END-SALE LIST", test_sale_list, 1 },
    // a title a victory helyére töltődik
    { "TITLE-MENU", test_title_menu, 1 },
    // a title betöltése után
    { "TITLE-NAME", test_title_name, 1 },
    { "TITLE-AFTER GAME", test_title_after_game, 1 },
    { "OPTIONS-MENU", test_options_menu, 1 },
    { "HELP", test_help, 1 },
    { "IDENTIFY-SYMBOL", test_identify_symbol, 1 },
    { "SCORES-INSERTION", test_score_insertion, SCORE_INSERTION_CASE_COUNT },
    { "SCORES-LIST", test_score_list, 1 },
    { "SCORES-AFTER GAME", test_scores_after_game, 1 },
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

#include "tests.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../platform/screen_module.h"
#include "../death_screen.h"
#include "../player.h"
#include "../state.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

// a fő régió egy változója, amelyet a betöltés nem írhat felül
#define MAIN_REGION_MARKER  0xa5

#define TOMBSTONE_TOP_ROW      8
#define TOMBSTONE_TOP_TEXT     "              __________"
#define TOMBSTONE_NAME_ROW     14
#define TOMBSTONE_GOLD_ROW     15
#define TOMBSTONE_ARTICLE_ROW  16
#define TOMBSTONE_KILLER_ROW   17
#define KILLED_BY_ROW          22

#define LONG_PLAYER_NAME       "Abcdefghijklmno"
#define SHORT_PLAYER_NAME      "Bo"

struct TombstoneCase {
    uint8_t     death_cause;
    uint32_t    gold;
    const char *player_name;
    const char *name_row;       // a 14. sor
    const char *gold_row;       // a 15. sor
    const char *article_row;    // a 16. sor
    const char *killer_row;     // a 17. sor
};

static const struct TombstoneCase tombstone_cases[TOMBSTONE_CASE_COUNT] = {
    { 'B', 1000, LONG_PLAYER_NAME,
      "         | Abcdefghijklmno  |",
      "         |     1000 Au      |",
      "         |   killed by a    |",
      "         |       bat        |" },
    { 'A', 0, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       0 Au       |",
      "         |   killed by an   |",
      "         |     aquator      |" },
    { 'F', 1234567890, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |  1234567890 Au   |",
      "         |   killed by a    |",
      "         |  venus flytrap   |" },
    { DEATH_CAUSE_STARVATION, 9, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       9 Au       |",
      "         |   killed by      |",
      "         |    starvation    |" },
    { DEATH_CAUSE_HYPOTHERMIA, 9, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       9 Au       |",
      "         |   killed by      |",
      "         |   hypothermia    |" },
    { DEATH_CAUSE_ARROW, 9, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       9 Au       |",
      "         |   killed by an   |",
      "         |      arrow       |" },
    { DEATH_CAUSE_BOLT, 9, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       9 Au       |",
      "         |   killed by a    |",
      "         |       bolt       |" },
    { DEATH_CAUSE_DART, 9, SHORT_PLAYER_NAME,
      "         |        Bo        |",
      "         |       9 Au       |",
      "         |   killed by a    |",
      "         |       dart       |" },
};

struct KilledByCase {
    uint8_t     death_cause;
    uint32_t    gold;
    const char *first_row;      // a 22. sor
    const char *second_row;     // a 23. sor
};

static const struct KilledByCase killed_by_cases[KILLED_BY_CASE_COUNT] = {
    { 'B', 25, "Killed by a bat with 25 gold", "" },
    { 'I', 1234567890, "Killed by an ice monster with 1234567890", "gold" },
    { 'F', 123456, "Killed by a venus flytrap with 123456", "gold" },
    { DEATH_CAUSE_STARVATION, 0, "Killed by starvation with 0 gold", "" },
    { DEATH_CAUSE_HYPOTHERMIA, 7, "Killed by hypothermia with 7 gold", "" },
    { DEATH_CAUSE_ARROW, 7, "Killed by an arrow with 7 gold", "" },
};

static volatile uint8_t main_region_marker;
static bool is_death_module_loaded;

// a sor a text, utána a sor végéig üres
static bool is_screen_row(uint8_t row, const char *text)
{
    uint8_t x = 0;
    for (; *text; x++, text++) {
        if (get_screen_character(x, row) != *text) return false;
    }
    for (; x < SCREEN_WIDTH; x++) {
        if (get_screen_character(x, row) != ' ') return false;
    }
    return true;
}

static bool is_screen_row_starting_with(uint8_t row, const char *text)
{
    for (uint8_t x = 0; *text; x++, text++) {
        if (get_screen_character(x, row) != *text) return false;
    }
    return true;
}

// a betöltés lassú, ezért a tesztprogram csak egyszer tölti be; a modul a helyén marad, mert a tesztek nem írják a játékállapotot
static void load_death_module_once(void)
{
    if (!is_death_module_loaded) {
        load_screen_module(DEATH_MODULE_FILE_NAME);
        is_death_module_loaded = true;
    }
}

static void show_death_screen_with_options(uint8_t flags, const char *player_name, uint8_t death_cause, uint32_t gold)
{
    struct Options saved_options = options;
    options.flags = flags;
    strcpy(options.player_name, player_name);
    show_death_screen(death_cause, gold);
    options = saved_options;
}

int test_gold_after_death(uint16_t i)
{
    game.gold = 1234;
    bool ok = calculate_gold_after_death() == 1111;
    game.gold = 9;
    ok = ok && calculate_gold_after_death() == 9;
    game.gold = 4000000000;
    ok = ok && calculate_gold_after_death() == 3600000000;
    game.gold = 0;
    return ok && calculate_gold_after_death() == 0 && game.gold == 0;
}

int test_death_module(uint16_t i)
{
    main_region_marker = MAIN_REGION_MARKER;
    save_test_program_screen();

    load_screen_module(DEATH_MODULE_FILE_NAME);
    is_death_module_loaded = true;
    show_death_screen_with_options(OPTION_TOMBSTONE, SHORT_PLAYER_NAME, 'B', 0);
    bool is_drawn = is_screen_row_starting_with(TOMBSTONE_TOP_ROW, TOMBSTONE_TOP_TEXT);
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    // ha a raszter-IRQ nem fut, itt megáll, és a tesztprogram nem ér véget
    wait_for_next_frame();

    restore_test_program_screen();
    return is_drawn && is_kernal_out && main_region_marker == MAIN_REGION_MARKER;
}

int test_tombstone(uint16_t i)
{
    const struct TombstoneCase *test_case = &tombstone_cases[i];
    save_test_program_screen();
    load_death_module_once();

    show_death_screen_with_options(OPTION_TOMBSTONE, test_case->player_name, test_case->death_cause, test_case->gold);
    bool ok = is_screen_row(0, "") && is_screen_row(TOMBSTONE_TOP_ROW, TOMBSTONE_TOP_TEXT) &&
        is_screen_row(TOMBSTONE_NAME_ROW, test_case->name_row) && is_screen_row(TOMBSTONE_GOLD_ROW, test_case->gold_row) &&
        is_screen_row(TOMBSTONE_ARTICLE_ROW, test_case->article_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW, test_case->killer_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 1, "         |                  |") &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 3, "________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______") &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 4, "");

    restore_test_program_screen();
    return ok;
}

int test_killed_by_line(uint16_t i)
{
    const struct KilledByCase *test_case = &killed_by_cases[i];
    save_test_program_screen();
    load_death_module_once();

    show_death_screen_with_options(0, SHORT_PLAYER_NAME, test_case->death_cause, test_case->gold);
    bool ok = is_screen_row(TOMBSTONE_TOP_ROW, "") && is_screen_row(KILLED_BY_ROW - 1, "") &&
        is_screen_row(KILLED_BY_ROW, test_case->first_row) && is_screen_row(KILLED_BY_ROW + 1, test_case->second_row) &&
        is_screen_row(KILLED_BY_ROW + 2, "");

    restore_test_program_screen();
    return ok;
}

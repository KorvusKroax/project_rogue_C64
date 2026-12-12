#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/disk.h"
#include "../platform/key.h"
#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../platform/screen_module.h"
#include "../death_screen.h"
#include "../game.h"
#include "../help.h"
#include "../identify.h"
#include "../item_names.h"
#include "../items.h"
#include "../level.h"
#include "../map.h"
#include "../message.h"
#include "../options_menu.h"
#include "../pack.h"
#include "../player.h"
#include "../sale.h"
#include "../score_file.h"
#include "../scores.h"
#include "../state.h"
#include "../texts.h"
#include "../title_screen.h"
#include "../victory_screen.h"
#include "../view.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

// a fő régió egy változója, amelyet a betöltés nem írhat felül
#define MAIN_REGION_MARKER  0xa5

#define TOMBSTONE_TOP_ROW      4
#define TOMBSTONE_TOP_TEXT     "              __________"
#define TOMBSTONE_EMPTY_TEXT   "         |                  |"
#define TOMBSTONE_NAME_ROW     11
#define TOMBSTONE_GOLD_ROW     14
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

// a győzelmi képernyő inverz sávja: a felirat az üres soraival, a „Congratulations…” két sora középre igazítva; utána
// üres sor és a szöveg a képernyő aljáig
#define VICTORY_FIRST_LETTER_ROW    1
#define VICTORY_FIRST_LETTER_TEXT   "           @   @"
#define VICTORY_WORD_GAP_ROW        8
#define VICTORY_BANNER_END_ROW      16
#define VICTORY_LAST_INVERSE_ROW    18
#define VICTORY_LAST_INVERSE_TEXT   "          to the light of day!"
#define VICTORY_FIRST_PLAIN_ROW     19
#define VICTORY_LAST_ROW_TEXT       "admitted to the Fighters' Guild."
#define INVERSE                     0x80

// a játékállapot-blokk térkép előtti része, amelyet a victory betöltése nem írhat felül
#define STAIRS_Y_MARKER             0x5a

#define WIN_TEST_X                  10
#define WIN_TEST_Y                  (MAP_TOP_ROW + 5)

#define QUIT_TEST_GOLD              1234567
#define QUIT_TEST_LINE              "You quit with 1234567 gold pieces"
#define QUIT_KEY_ESCAPE             "\033"

// az új játék előtti tartalom két mintája: a térkép előtti rész összege mindkettőből ugyanaz, ha az előkészítés mindent kitölt
#define NEW_GAME_TEST_FILL          0xa5
#define NEW_GAME_TEST_OTHER_FILL    0x5a
#define NEW_GAME_TEST_SEED          12345
#define NEW_GAME_PACK_ITEM_COUNT    5           // a kezdőfelszerelés: étel, gyűrűs ing, buzogány, rövid íj, nyílköteg

#define TITLE_SCREEN_TITLE_ROW      7
#define TITLE_SCREEN_TITLE_TEXT     " Rogue: Exploring the Dungeons of Doom"
#define TITLE_SCREEN_VERSION_ROW    9
#define TITLE_SCREEN_VERSION_TEXT   "    (c64 version 1.0 of rogue 5.4.4)"
#define TITLE_SCREEN_MENU_ROW       13
#define TITLE_SCREEN_NEW_GAME_TEXT  "         N  new game"
#define TITLE_SCREEN_RESTORE_TEXT   "         R  restore saved game"
#define TITLE_SCREEN_SCORES_TEXT    "         S  top ten scores"
#define TITLE_SCORES_TEST_FILE_NAME "rogue.scr"
#define TITLE_SCREEN_OPTIONS_TEXT   "         O  options"
#define TITLE_SCREEN_HELP_TEXT      "         ?  help"
#define TITLE_NAME_TOO_LONG_KEYS    "nabcdefghijklmnopq\r"  // 17 betű
#define TITLE_NAME_LONGEST          "abcdefghijklmno"       // PLAYER_NAME_LENGTH_MAX betű

#define WORTH_TEST_GOLD             100         // az eladás előtti arany
#define TEST_RING_STONE             4           // a text_ring_stones 4. köve 300-at ér
#define SALE_TEST_GOLD              850

struct WorthCase {
    uint8_t  type;
    uint8_t  which;
    uint8_t  count;
    int8_t   property;              // fegyvernél a találati bónusz, páncélnál a védelem, gyűrűnél a mod, pálcánál a töltés
    int8_t   damage_bonus;          // fegyvernél
    bool     is_known;              // a tárgy (ITEM_KNOWN), és a típusa is azonosított
    uint16_t worth;
};

static const struct WorthCase worth_cases[ITEM_WORTH_CASE_COUNT] = {
    { ITEM_TYPE_FOOD, 0, 3, 0, 0, false, 6 },
    { ITEM_TYPE_WEAPON, WEAPON_MACE, 1, 1, 2, false, 80 },            // 8 · (3 · 3 + 1)
    { ITEM_TYPE_WEAPON, WEAPON_ARROW, 25, 0, 0, false, 25 },
    { ITEM_TYPE_WEAPON, WEAPON_DAGGER, 1, -3, -1, false, 0 },         // 3 · (3 · −4 + 1) < 0
    { ITEM_TYPE_ARMOR, ARMOR_RING_MAIL, 1, 6, 0, false, 335 },        // 25 + 100 · (9 − 6) + 10 · (7 − 6)
    { ITEM_TYPE_ARMOR, ARMOR_LEATHER, 1, 10, 0, false, 0 },           // 20 + 100 · (9 − 10) + 10 · (8 − 10) < 0
    { ITEM_TYPE_SCROLL, SCROLL_MAGIC_MAPPING, 2, 0, 0, false, 150 },  // 150 · 2 / 2
    { ITEM_TYPE_SCROLL, SCROLL_MAGIC_MAPPING, 2, 0, 0, true, 300 },
    { ITEM_TYPE_POTION, POTION_RAISE_LEVEL, 1, 0, 0, false, 125 },    // 250 / 2
    { ITEM_TYPE_RING, RING_PROTECTION, 1, 2, 0, false, 450 },         // (400 + 300 + 100 · 2) / 2
    { ITEM_TYPE_RING, RING_PROTECTION, 1, 2, 0, true, 900 },
    { ITEM_TYPE_RING, RING_PROTECTION, 1, -1, 0, false, 5 },          // 10 / 2
    { ITEM_TYPE_RING, RING_SEARCHING, 1, 0, 0, true, 720 },           // 420 + 300
    { ITEM_TYPE_STICK, STICK_LIGHT, 1, 5, 0, false, 175 },            // (250 + 20 · 5) / 2
    { ITEM_TYPE_STICK, STICK_LIGHT, 1, 5, 0, true, 350 },
    { ITEM_TYPE_AMULET, 0, 1, 0, 0, false, 1000 },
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

// a sor a text, utána a sor végéig szóköz, mind inverzen
static bool is_inverse_screen_row(uint8_t row, const char *text)
{
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        char character = ' ';
        if (*text) {
            character = *text;
            text++;
        }
        if (get_screen_character(x, row) != (character | INVERSE)) return false;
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
    bool ok = is_screen_row(TOMBSTONE_TOP_ROW - 1, "") && is_screen_row(TOMBSTONE_TOP_ROW, TOMBSTONE_TOP_TEXT) &&
        is_screen_row(TOMBSTONE_NAME_ROW - 1, TOMBSTONE_EMPTY_TEXT) && is_screen_row(TOMBSTONE_NAME_ROW, test_case->name_row) &&
        is_screen_row(TOMBSTONE_NAME_ROW + 1, TOMBSTONE_EMPTY_TEXT) && is_screen_row(TOMBSTONE_NAME_ROW + 2, TOMBSTONE_EMPTY_TEXT) &&
        is_screen_row(TOMBSTONE_GOLD_ROW, test_case->gold_row) && is_screen_row(TOMBSTONE_GOLD_ROW + 1, TOMBSTONE_EMPTY_TEXT) &&
        is_screen_row(TOMBSTONE_ARTICLE_ROW, test_case->article_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW, test_case->killer_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 1, TOMBSTONE_EMPTY_TEXT) &&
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

int test_win_at_first_level(uint16_t i)
{
    save_test_program_screen();
    reset_game_state(0);
    init_player();
    init_item_names();
    clear_item_table();
    clear_map();
    game.dungeon_level = 1;
    game.player.x = WIN_TEST_X;
    game.player.y = WIN_TEST_Y;
    set_map_character(WIN_TEST_X, WIN_TEST_Y, CHAR_STAIRS);

    go_up_stairs();
    bool ok = !has_player_won() && game.dungeon_level == 1;
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
    go_up_stairs();
    ok = ok && has_player_won() && game.dungeon_level == 1;

    init_player();
    restore_test_program_screen();
    return ok;
}

// a kérdés után ESC-re és más billentyűre nincs kilépés, `y`-ra van
static bool ask_to_quit_with_key(const char *key)
{
    set_test_keys(key);
    ask_to_quit();
    set_test_keys(NULL);
    return has_player_quit();
}

int test_quit(uint16_t i)
{
    save_test_program_screen();
    reset_game_state(0);
    init_player();
    clear_map();
    game.gold = QUIT_TEST_GOLD;

    bool ok = !ask_to_quit_with_key(QUIT_KEY_ESCAPE) && !ask_to_quit_with_key("n") && !ask_to_quit_with_key("Y") &&
        ask_to_quit_with_key("y");
    show_quit_line();
    ok = ok && is_screen_row(0, "") && is_screen_row(SCREEN_HEIGHT - 3, "") && is_screen_row(SCREEN_HEIGHT - 2, QUIT_TEST_LINE) &&
        is_screen_row(SCREEN_HEIGHT - 1, "") && game.gold == QUIT_TEST_GOLD;

    init_player();
    restore_test_program_screen();
    return ok;
}

// a game_result a játékállapotból
static bool is_game_result(uint8_t reason, uint32_t score, uint8_t level, uint8_t death_cause)
{
    record_game_result();
    return game_result.reason == reason && game_result.score == score && game_result.level == level &&
        game_result.death_cause == death_cause;
}

// a játék kezdőállapota a megadott mélységgel és arannyal, a legmélyebb szint ennél mélyebb
static void prepare_game_result_test(uint32_t gold)
{
    reset_game_state(0);
    init_player();
    init_item_names();
    clear_item_table();
    game.dungeon_level = 7;
    game.max_level = 26;
    game.gold = gold;
}

int test_game_result(uint16_t i)
{
    save_test_program_screen();

    // halál: a levonás utáni arany, az aktuális szint, a halálok; amulettel a „killed with Amulet” ok
    prepare_game_result_test(1234);
    kill_player('T');
    bool ok = is_game_result(SCORE_REASON_KILLED, 1111, 7, 'T');
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
    ok = ok && is_game_result(SCORE_REASON_KILLED_WITH_AMULET, 1111, 7, 'T');

    // kilépés: az arany levonás nélkül, az aktuális szint, amulettel is
    prepare_game_result_test(1234);
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
    ok = ok && ask_to_quit_with_key("y") && is_game_result(SCORE_REASON_QUIT, 1234, 7, 0);

    // győzelem: az arany, a legmélyebb szint
    prepare_game_result_test(5000);
    game.dungeon_level = 1;
    win_game();
    ok = ok && is_game_result(SCORE_REASON_WINNER, 5000, 26, 0);

    init_player();
    restore_test_program_screen();
    return ok;
}

// a blokk fill-lel kitöltve, utána új játék; a térkép előtti rész bájtjainak összege, a nyílköteg kötegazonosítója nélkül, mert az
// a blokkon kívüli számlálóból jön (items.c), így két új játékban más
static uint16_t prepare_new_game_over(uint8_t fill)
{
    memset(&game, fill, sizeof(game));
    prepare_new_game(NEW_GAME_TEST_SEED);

    const uint8_t *bytes = (const uint8_t *)&game;
    uint16_t sum = 0;
    for (uint16_t offset = 0; offset < offsetof(struct GameState, map_characters); offset++) {
        sum += bytes[offset];
    }
    uint8_t arrows = find_pack_item_by_letter(FIRST_PACK_LETTER + NEW_GAME_PACK_ITEM_COUNT - 1);
    return sum - get_item(arrows)->group;
}

int test_new_game_preparation(uint16_t i)
{
    uint16_t other_sum = prepare_new_game_over(NEW_GAME_TEST_OTHER_FILL);
    uint16_t sum = prepare_new_game_over(NEW_GAME_TEST_FILL);
    bool ok = sum == other_sum;

    // a térképrétegek és ami utánuk van, érintetlen: ott fut a title
    const uint8_t *bytes = (const uint8_t *)&game;
    for (uint16_t offset = offsetof(struct GameState, map_characters); offset < sizeof(game); offset++) {
        if (bytes[offset] != NEW_GAME_TEST_FILL) {
            ok = false;
        }
    }

    ok = ok && game.dungeon_level == 1 && game.max_level == 1 && game.levels_without_food == 0 && game.monster_count == 0 &&
        game.first_floor_item == NO_ITEM && game.gold == 0 && game.player.hit_points == INITIAL_HIT_POINTS && !is_player_dead();
    ok = ok && find_pack_item_by_letter(FIRST_PACK_LETTER + NEW_GAME_PACK_ITEM_COUNT - 1) != NO_ITEM &&
        find_pack_item_by_letter(FIRST_PACK_LETTER + NEW_GAME_PACK_ITEM_COUNT) == NO_ITEM;
    return ok;
}

int test_victory_module(uint16_t i)
{
    main_region_marker = MAIN_REGION_MARKER;
    game.stairs_y = STAIRS_Y_MARKER;
    game.has_seen_stairs = true;
    save_test_program_screen();

    load_screen_module(VICTORY_MODULE_FILE_NAME);
    set_test_keys(" ");
    show_victory_screen();
    set_test_keys(NULL);
    bool is_drawn = is_inverse_screen_row(0, "") && is_inverse_screen_row(VICTORY_FIRST_LETTER_ROW, VICTORY_FIRST_LETTER_TEXT) &&
        is_inverse_screen_row(VICTORY_WORD_GAP_ROW, "") && is_inverse_screen_row(VICTORY_BANNER_END_ROW, "") &&
        is_inverse_screen_row(VICTORY_LAST_INVERSE_ROW, VICTORY_LAST_INVERSE_TEXT) &&
        is_screen_row(VICTORY_FIRST_PLAIN_ROW, "") && is_screen_row(SCREEN_HEIGHT - 1, VICTORY_LAST_ROW_TEXT);
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    // ha a raszter-IRQ nem fut, itt megáll, és a tesztprogram nem ér véget
    wait_for_next_frame();

    restore_test_program_screen();
    return is_drawn && is_kernal_out && main_region_marker == MAIN_REGION_MARKER && game.stairs_y == STAIRS_Y_MARKER &&
        game.has_seen_stairs;
}

int test_item_worth(uint16_t i)
{
    const struct WorthCase *test_case = &worth_cases[i];
    init_item_names();
    clear_item_table();
    uint8_t index = create_item(test_case->type, test_case->which);
    struct Item *item = get_item(index);
    item->count = test_case->count;
    item->flags = test_case->is_known ? ITEM_KNOWN : 0;
    switch (test_case->type) {
        case ITEM_TYPE_WEAPON:
            item->properties.weapon.hit_bonus = test_case->property;
            item->properties.weapon.damage_bonus = test_case->damage_bonus;
            break;
        case ITEM_TYPE_ARMOR:
            item->properties.armor_class = test_case->property;
            break;
        case ITEM_TYPE_RING:
            item->properties.ring_modifier = test_case->property;
            game.ring_stones[test_case->which] = TEST_RING_STONE;
            break;
        case ITEM_TYPE_STICK:
            item->properties.charges = test_case->property;
            break;
    }
    uint8_t *knowledge = get_type_knowledge(test_case->type);
    if (knowledge != NULL) {
        knowledge[test_case->which] = test_case->is_known ? SUBTYPE_IDENTIFIED : SUBTYPE_UNKNOWN;
    }
    add_item_to_pack(index);
    game.gold = WORTH_TEST_GOLD;

    sell_pack_items();
    return game.gold == WORTH_TEST_GOLD + test_case->worth && (item->flags & ITEM_KNOWN) &&
        (knowledge == NULL || knowledge[test_case->which] == SUBTYPE_IDENTIFIED);
}

int test_sale_list(uint16_t i)
{
    save_test_program_screen();
    init_item_names();
    clear_item_table();
    uint8_t food = create_item(ITEM_TYPE_FOOD, 0);
    get_item(food)->count = 3;
    add_item_to_pack(food);
    uint8_t mace = create_item(ITEM_TYPE_WEAPON, WEAPON_MACE);
    struct Item *item = get_item(mace);
    item->flags = 0;
    item->properties.weapon.hit_bonus = 1;
    item->properties.weapon.damage_bonus = 1;
    add_item_to_pack(mace);
    // a kézben tartott fegyver neve után sincs utótag
    game.wielded_item = mace;
    game.gold = SALE_TEST_GOLD;

    // az utolsó oldalon nem vár, a 24. sor üres
    sell_pack_items();
    show_sale_list();
    game.wielded_item = NO_ITEM;
    bool ok = is_screen_row(0, "   Worth  Item") && is_screen_row(1, "a)     6  3 rations of food") &&
        is_screen_row(2, "b)    56  a +1,+1 mace") && is_screen_row(3, "     850  Gold Pieces") && is_screen_row(4, "") &&
        is_screen_row(SCREEN_HEIGHT - 1, "") && game.gold == SALE_TEST_GOLD + 6 + 56;

    restore_test_program_screen();
    return ok;
}

int test_title_menu(uint16_t i)
{
    main_region_marker = MAIN_REGION_MARKER;
    save_test_program_screen();

    load_screen_module(TITLE_MODULE_FILE_NAME);
    draw_title_screen();
    bool ok = is_screen_row(TITLE_SCREEN_TITLE_ROW - 1, "") && is_screen_row(TITLE_SCREEN_TITLE_ROW, TITLE_SCREEN_TITLE_TEXT) &&
        is_screen_row(TITLE_SCREEN_TITLE_ROW + 1, "") && is_screen_row(TITLE_SCREEN_VERSION_ROW, TITLE_SCREEN_VERSION_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW - 1, "") && is_screen_row(TITLE_SCREEN_MENU_ROW, TITLE_SCREEN_NEW_GAME_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 1, TITLE_SCREEN_RESTORE_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 2, TITLE_SCREEN_SCORES_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 3, TITLE_SCREEN_OPTIONS_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 4, TITLE_SCREEN_HELP_TEXT) && is_screen_row(TITLE_SCREEN_MENU_ROW + 5, "");

    // más leütés nem választ, a nagybetű is jó; a választás után a képernyő üres
    set_test_keys("xR");
    ok = ok && show_title_menu() == TITLE_CHOICE_RESTORE && is_screen_row(TITLE_SCREEN_TITLE_ROW, "") &&
        is_screen_row(TITLE_SCREEN_MENU_ROW, "");
    set_test_keys("an\r");                 // az `n` után a név bekérése: RETURN-re a név marad
    ok = ok && show_title_menu() == TITLE_CHOICE_NEW_GAME;
    set_test_keys("O");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && is_screen_row(TITLE_SCREEN_MENU_ROW, "");
    // a `?` a súgó (egy billentyű, utána szóköz), és utána újra a címképernyő
    set_test_keys("?h O");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && read_key() == 0;
    // a teljes súgó után ESC-re nincs várakozás
    set_test_keys("?*\x1bO");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && read_key() == 0;
    // az `S` a ranglista: sérült fájlnál az üzenet után szóköz, a lista után szóköz, és utána újra a címképernyő
    uint8_t device = options.disk_device;
    options.disk_device = get_game_device();
    delete_file(TITLE_SCORES_TEST_FILE_NAME, options.disk_device);
    open_sequential_file_for_writing(TITLE_SCORES_TEST_FILE_NAME, options.disk_device);
    static const char damaged[] = { SCORE_FILE_FORMAT_VERSION + 1, 0 };
    write_file(damaged, sizeof(damaged));
    close_sequential_file();
    clear_last_message();
    set_test_keys("S  O");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && read_key() == 0;
    set_test_keys(NULL);
    message_clear();
    repeat_last_message();
    ok = ok && is_message_bar_text("Score file is damaged.");
    message_clear();
    delete_file(TITLE_SCORES_TEST_FILE_NAME, options.disk_device);
    options.disk_device = device;
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    // ha a raszter-IRQ nem fut, itt megáll, és a tesztprogram nem ér véget
    wait_for_next_frame();

    restore_test_program_screen();
    return ok && is_kernal_out && main_region_marker == MAIN_REGION_MARKER;
}

// a show_title_menu a megadott leütésekkel új játékot választ, és utána a név a várt
static bool is_name_asked(const char *keys, const char *expected_name)
{
    set_test_keys(keys);
    bool is_chosen = show_title_menu() == TITLE_CHOICE_NEW_GAME;
    set_test_keys(NULL);
    return strcmp(options.player_name, expected_name) == 0 && is_chosen;
}

int test_title_name(uint16_t i)
{
    save_test_program_screen();
    char player_name[PLAYER_NAME_SIZE];
    strcpy(player_name, options.player_name);

    strcpy(options.player_name, "rogue");
    bool ok = is_name_asked("n\r", "rogue");                // RETURN-re a név marad
    ok = is_name_asked("nBo\r", "Bo") && ok;                // a beírt név a helyére kerül
    ok = is_name_asked("nx\x7f\r", "Bo") && ok;             // a beírtat letörölve a név marad
    ok = is_name_asked("nZed\x1bn\r", "Bo") && ok;          // ESC után újra a menü, a név nem változik
    ok = is_name_asked(TITLE_NAME_TOO_LONG_KEYS, TITLE_NAME_LONGEST) && ok;
    // utána a képernyő üres
    ok = is_screen_row(MESSAGE_ROW, "") && is_screen_row(TITLE_SCREEN_MENU_ROW, "") && ok;

    strcpy(options.player_name, player_name);
    restore_test_program_screen();
    return ok;
}

// a beállítások menüje a keys leütéseivel, utána a 0..OPTIONS_MENU_ROW_COUNT - 1. sor a rows sorai, alattuk üres sor, a 24. sorban
// TEXT_PRESS_SPACE
static bool is_options_menu_shown(const char *keys, const char *const *rows)
{
    set_test_keys(keys);
    show_options_menu();
    bool is_space_waited = read_key() == 0;
    set_test_keys(NULL);

    bool ok = is_space_waited && is_screen_row(OPTIONS_MENU_ROW_COUNT, "") && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);
    for (uint8_t row = 0; row < OPTIONS_MENU_ROW_COUNT; row++) {
        ok = ok && is_screen_row(row, rows[row]);
    }
    return ok;
}

static const char *const default_options_rows[OPTIONS_MENU_ROW_COUNT] = {
    "Flush typeahead: False",
    "Jump to end of run: False",
    "Follow corridors: False",
    "Tombstone at death: True",
    "Inventory style: Clear",
    "Name: rogue",
    "Fruit: slime-mold",
    "Save file: rogue.sav",
    "Disk device: 8",
};

static const char *const changed_options_rows[OPTIONS_MENU_ROW_COUNT] = {
    "Flush typeahead: True",
    "Jump to end of run: False",
    "Follow corridors: False",
    "Tombstone at death: False",
    "Inventory style: Slow",
    "Name: Bo",
    "Fruit: kiwi",
    "Save file: ab",
    "Disk device: 8",
};

// a sorok bejárása (lásd lent):
// - flush: `-` az első soron marad, `t`: True
// - jump: más betű nem állít, `T`: True; a passgo sorában `-`: vissza, `f`: False
// - passgo: RETURN: marad; tombstone: `f`: False; inven: `O`: Overwrite
// - name: `-` első leütésként: vissza, az inven-nél `s`: Slow; utána a beírt név; fruit: a beírt név
// - file: a `:` nem írható be
// - device: a 12 nem egység, a régi marad
#define OPTIONS_MENU_TEST_KEYS  "-txT-f\rfO-sBo\rkiwi\ra:b\r12\r "

int test_options_menu(uint16_t i)
{
    save_test_program_screen();
    struct Options saved_options;
    memcpy(&saved_options, &options, sizeof(options));
    options.flags = OPTION_TOMBSTONE;
    options.inventory_style = INVENTORY_CLEAR;
    strcpy(options.player_name, "rogue");
    strcpy(options.fruit_name, "slime-mold");
    strcpy(options.save_file_name, "rogue.sav");
    options.disk_device = 8;

    // ESC az első soron: semmi nem változik
    bool ok = is_options_menu_shown("\x1b ", default_options_rows) && options.flags == OPTION_TOMBSTONE;

    ok = ok && is_options_menu_shown(OPTIONS_MENU_TEST_KEYS, changed_options_rows) && options.flags == OPTION_FLUSH &&
        options.inventory_style == INVENTORY_SLOW && strcmp(options.player_name, "Bo") == 0 && strcmp(options.fruit_name, "kiwi") == 0 &&
        strcmp(options.save_file_name, "ab") == 0 && options.disk_device == 8;

    // a mezőben ESC-re a név marad, és a menü véget ér; a device 10 lesz
    set_test_keys("\r\r\r\r\rZed\x1b ");
    show_options_menu();
    set_test_keys(NULL);
    ok = ok && strcmp(options.player_name, "Bo") == 0;
    set_test_keys("\r\r\r\r\r\r\r\r10\r ");
    show_options_menu();
    set_test_keys(NULL);
    ok = ok && options.disk_device == 10 && is_screen_row(OPTIONS_MENU_ROW_COUNT - 1, "Disk device: 10");

    memcpy(&options, &saved_options, sizeof(options));
    restore_test_program_screen();
    return ok;
}

// a súgó az üres sávval (mint a címképernyőn) és a keys leütéseivel; igaz, ha a teljes súgó jött
static bool show_help_with_keys(const char *keys)
{
    message_clear();
    set_test_keys(keys);
    return show_help();
}

// a súgó a key leütésével: utána az üzenetsávban a text, és nem vár (a 24. sor üres, nincs több leütés)
static bool is_key_help_shown(const char *key, const char *text)
{
    bool is_full_help = show_help_with_keys(key);
    bool is_nothing_waited = read_key() == 0;
    set_test_keys(NULL);
    return !is_full_help && is_nothing_waited && is_message_bar_text(text) && is_screen_row(SCREEN_HEIGHT - 1, "");
}

#define HELP_SCREEN_SIZE  (SCREEN_WIDTH * SCREEN_HEIGHT)

// a képernyő a copy-ba, illetve egyezik-e vele
static void copy_help_test_screen(uint8_t *copy)
{
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            copy[y * SCREEN_WIDTH + x] = get_screen_character(x, y);
        }
    }
}

static bool is_help_test_screen_equal(const uint8_t *copy)
{
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            if (copy[y * SCREEN_WIDTH + x] != get_screen_character(x, y)) return false;
        }
    }
    return true;
}

int test_help(uint16_t i)
{
    static uint8_t game_screen[HELP_SCREEN_SIZE];

    save_test_program_screen();
    screen_clear();

    bool ok = is_key_help_shown("h", "h       left");
    ok = is_key_help_shown("f", "f<dir>  fight till death or near death") && ok;
    ok = is_key_help_shown("\x10", "^P      repeat last message") && ok;
    ok = is_key_help_shown("\x1b", "STOP    cancel command") && ok;
    ok = is_key_help_shown("H", "H       run left") && ok;
    ok = is_key_help_shown("\x0e", "^N      run down & right until adjacent") && ok;
    ok = is_key_help_shown("x", "Unknown character 'x'.") && ok;
    ok = is_key_help_shown("X", "Unknown character 'X'.") && ok;
    ok = is_key_help_shown("D", "D       recall what's been discovered") && ok;
    ok = is_key_help_shown("\x01", "Unknown character '^A'.") && ok;
    // a nézőablak billentyűi (CRSR ⇔, CLR/HOME) nem válaszok, a kérdés a következő leütésre vár
    ok = is_key_help_shown("\x1d\x9d\x93x", "Unknown character 'x'.") && ok;

    // a teljes súgó: ESC-re az első oldal után vége
    bool is_full_help = show_help_with_keys("*\x1b");
    bool is_escaped = read_key() == 0;
    set_test_keys(NULL);
    ok = ok && is_full_help && is_escaped && is_screen_row(0, "?       prints help") &&
        is_screen_row(10, "        <SHIFT><dir>: run that way") && is_screen_row(12, "f<dir>  fight till death or near death") &&
        is_screen_row(22, "i       inventory") && is_screen_row(SCREEN_HEIGHT - 2, "") &&
        is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    // szóközre a második oldal, az utolsó szóközre vége
    is_full_help = show_help_with_keys("*  ");
    bool is_ended = read_key() == 0;
    set_test_keys(NULL);
    ok = ok && is_full_help && is_ended && is_screen_row(0, "q       quaff potion") &&
        is_screen_row(15, "o       examine/set options") && is_screen_row(16, "^P      repeat last message") &&
        is_screen_row(17, "STOP    cancel command") && is_screen_row(20, "F<dir>  fight till either of you dies") &&
        is_screen_row(21, "") && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    // a játék `?` parancsa: a teljes súgó után a játék képernyője visszaáll (a térkép a látott térképből, a státuszsor), egy billentyű
    // sora után a sávban marad
    close_temporary_window();
    copy_help_test_screen(game_screen);
    set_test_keys("*\x1b");
    execute_help_command();
    bool is_escaped_in_game = read_key() == 0;
    set_test_keys(NULL);
    ok = ok && is_escaped_in_game && is_help_test_screen_equal(game_screen);
    set_test_keys("l");
    execute_help_command();
    set_test_keys(NULL);
    ok = ok && is_message_bar_text("l       right");
    message_clear();

    restore_test_program_screen();
    return ok;
}

// a jel magyarázata (`/`) a keys leütéseivel: igaz, ha a leütések mind elfogytak, és utána az üzenetsávban a text, NULL-ra üres a sáv
static bool is_symbol_identified(const char *keys, const char *text)
{
    message_clear();
    set_test_keys(keys);
    execute_identify_symbol_command();
    bool is_nothing_waited = read_key() == 0;
    set_test_keys(NULL);
    return is_nothing_waited && (text ? is_message_bar_text(text) : is_message_bar_empty());
}

// az ismert jelek (4.2.6) és a válaszuk, azonos sorrendben
static const char identify_test_symbols[] = "|-*%+.@#^!?:) ],=/";
static const char *const identify_test_answers[] = {
    "'|': wall of a room.", "'-': wall of a room.", "'*': gold.", "'%': a staircase.", "'+': door.", "'.': room floor.", "'@': you.",
    "'#': passage.", "'^': trap.", "'!': potion.", "'?': scroll.", "':': food.", "')': weapon.", "' ': solid rock.", "']': armor.",
    "',': the Amulet of Yendor.", "'=': ring.", "'/': wand or staff.",
};

static_assert(sizeof(identify_test_symbols) - 1 == sizeof(identify_test_answers) / sizeof(identify_test_answers[0]),
              "a jel magyarázatának tesztjében a jelek és a válaszok száma nem egyezik");

int test_identify_symbol(uint16_t i)
{
    save_test_program_screen();
    screen_clear();

    bool ok = true;
    for (uint8_t index = 0; index < sizeof(identify_test_symbols) - 1; index++) {
        char keys[] = { identify_test_symbols[index], 0 };
        ok = is_symbol_identified(keys, identify_test_answers[index]) && ok;
    }

    // a nagybetűre a szörny neve, a két szélén is; a szomszédos jel és a kisbetű ismeretlen
    ok = is_symbol_identified("A", "'A': aquator.") && ok;
    ok = is_symbol_identified("K", "'K': kestrel.") && ok;
    ok = is_symbol_identified("Z", "'Z': zombie.") && ok;
    ok = is_symbol_identified("[", "'[': unknown character.") && ok;
    ok = is_symbol_identified("k", "'k': unknown character.") && ok;

    // a mágia-észlelés jele is ismeretlen; a vezérlőkód ^ + betűként
    ok = is_symbol_identified("$", "'$': unknown character.") && ok;
    ok = is_symbol_identified("\r", "'^M': unknown character.") && ok;

    // ESC-re nincs válasz, a sáv üres
    ok = is_symbol_identified("\033", NULL) && ok;

    // a nézőablak billentyűi (CRSR ⇔, CLR/HOME) nem válaszok, a kérdés a következő leütésre vár
    ok = is_symbol_identified("\x1d\x9d\x93%", "'%': a staircase.") && ok;

    message_clear();
    restore_test_program_screen();
    return ok;
}

int test_title_after_game(uint16_t i)
{
    save_test_program_screen();
    screen_clear();

    // a pufferben váró leütés elvész, a nem szóköz nem lép tovább: utána nincs több leütés
    put_key_into_buffer('a');
    set_test_keys("x ");
    wait_after_game();
    bool is_space_waited = read_key() == 0;
    set_test_keys(NULL);
    bool ok = is_space_waited && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE) && is_screen_row(SCREEN_HEIGHT - 2, "");

    restore_test_program_screen();
    return ok;
}


// a ranglista szabályai (scores.c); a listák szövegként: bejegyzésenként „pontszám név ok”, vesszővel elválasztva; az ok K
// (killed), Q (quit), W (winner) vagy A (killed with amulet)
#define FULL_TEST_SCORES  "100 a K,90 b K,80 c K,70 d K,60 e K,50 f K,40 g K,30 h K,20 i K,10 j K"

struct ScoreInsertionCase {
    const char *before;                         // a lista a beszúrás előtt
    const char *entry;                          // az új bejegyzés
    const char *after;                          // a lista utána
    uint8_t     index;                          // az insert_score_entry eredménye
};

static const struct ScoreInsertionCase score_insertion_cases[SCORE_INSERTION_CASE_COUNT] = {
    // üres listára
    { "", "50 a K", "50 a K", 0 },
    // a 0 pontszám soha
    { "", "0 a W", "", NO_SCORE_ENTRY },
    // csökkenő sorrend, középre
    { "90 a K,50 b K", "70 c K", "90 a K,70 c K,50 b K", 1 },
    // a 3 bájtos pontszám minden bájtja számít
    { "70000 a K,65536 b K", "65537 c K", "70000 a K,65537 c K,65536 b K", 1 },
    // az ugyanannyi pontosak mögé
    { "70 a K,70 b K,50 c K", "70 d K", "70 a K,70 b K,70 d K,50 c K", 2 },
    // nem tele listán a legkisebb is felkerül, a végére
    { "90 a K", "1 b K", "90 a K,1 b K", 1 },
    // tele listán a legkisebbnél kisebb és a vele egyenlő nem
    { FULL_TEST_SCORES, "5 z K", FULL_TEST_SCORES, NO_SCORE_ENTRY },
    { FULL_TEST_SCORES, "10 z K", FULL_TEST_SCORES, NO_SCORE_ENTRY },
    // tele listán a nagyobb felkerül, az utolsó kiesik
    { FULL_TEST_SCORES, "55 z K", "100 a K,90 b K,80 c K,70 d K,60 e K,55 z K,50 f K,40 g K,30 h K,20 i K", 5 },
    // a név legalább ugyanannyi pontos nem-győztese mellé az új nem-győztes nem kerül fel (mindhárom nem-győztes ok)
    { "50 a Q", "50 a K", "50 a Q", NO_SCORE_ENTRY },
    { "50 a A", "40 a Q", "50 a A", NO_SCORE_ENTRY },
    // ha az új jobb, a név régi nem-győztese esik ki, a lista nem bővül
    { "30 a Q,20 b K", "40 a A", "40 a A,20 b K", 0 },
    // tele listán is a név régi bejegyzése esik ki, nem az utolsó
    { FULL_TEST_SCORES, "95 e Q", "100 a K,95 e Q,90 b K,80 c K,70 d K,50 f K,40 g K,30 h K,20 i K,10 j K", 1 },
    // győzelmek korlátlanul, a névtől függetlenül
    { "100 a W,50 a W", "70 a W", "100 a W,70 a W,50 a W", 1 },
    // győzelemnél a név nem-győztese megmarad
    { "50 a K", "70 a W", "70 a W,50 a K", 0 },
    // a név győzelme nem számít a nem-győztesnél
    { "70 a W", "50 a Q", "70 a W,50 a Q", 1 },
    // a név pontos egyezés: a kis- és nagybetű különbözik
    { "50 bob K", "40 Bob K", "50 bob K,40 Bob K", 1 },
};

// egy bejegyzés a szövegből; a vessző utánra mutat, vagy a szöveg végére
static const char *parse_test_score_entry(const char *text, struct ScoreEntry *entry)
{
    static const char reasons[SCORE_REASON_COUNT + 1] = "KQWA";

    memset(entry, 0, sizeof(*entry));
    uint32_t score = 0;
    while (*text != ' ') {
        score = score * 10 + (*text++ - '0');
    }
    entry->score[0] = (uint8_t)score;
    entry->score[1] = (uint8_t)(score >> 8);
    entry->score[2] = (uint8_t)(score >> 16);
    text++;
    uint8_t length = 0;
    while (*text != ' ') {
        entry->name[length++] = *text++;
    }
    text++;
    entry->reason = strchr(reasons, *text++) - reasons;
    if (*text == ',') {
        text++;
    }
    return text;
}

static void set_test_scores(struct ScoreFile *list, const char *text)
{
    memset(list, 0, sizeof(*list));
    while (*text != 0) {
        text = parse_test_score_entry(text, &list->entries[list->count]);
        list->count++;
    }
}

static struct ScoreFile expected_scores;

// bájtonként, mert a memcmp egy feltételben az Oscar64-gyel hibás kódot adott (README, Oscar64-hibák)
static bool are_scores_expected(void)
{
    const uint8_t *actual = (const uint8_t *)scores.entries;
    const uint8_t *expected = (const uint8_t *)expected_scores.entries;
    for (uint16_t position = 0; position < expected_scores.count * sizeof(struct ScoreEntry); position++) {
        if (actual[position] != expected[position]) return false;
    }
    return scores.count == expected_scores.count;
}

int test_score_insertion(uint16_t i)
{
    const struct ScoreInsertionCase *insertion = &score_insertion_cases[i];
    struct ScoreEntry entry;

    set_test_scores(&scores, insertion->before);
    parse_test_score_entry(insertion->entry, &entry);
    set_test_scores(&expected_scores, insertion->after);
    uint8_t index = insert_score_entry(&entry);
    return index == insertion->index && are_scores_expected();
}

// a ranglista kiírása (scores.c)
#define SCORE_TEST_PAGE_BREAK_HIGHLIGHT  8      // a 2. oldal középső bejegyzése

// a sor a text (az elején a folytatósor behúzásával), utána a sor végéig szóköz; kiemelve a szöveg a inverse_column. oszloptól
// a végéig inverz, előtte és utána normál
static bool is_score_screen_row(uint8_t row, const char *text, bool is_highlighted, uint8_t inverse_column)
{
    uint8_t length = strlen(text);
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        uint8_t expected = x < length ? text[x] : ' ';
        if (is_highlighted && x >= inverse_column && x < length) {
            expected |= INVERSE;
        }
        if (get_screen_character(x, row) != expected) return false;
    }
    return true;
}

static void set_test_score_entry(uint8_t index, uint32_t score, const char *name, uint8_t reason, uint8_t level, uint8_t death_cause)
{
    struct ScoreEntry *entry = &scores.entries[index];
    memset(entry, 0, sizeof(*entry));
    entry->score[0] = (uint8_t)score;
    entry->score[1] = (uint8_t)(score >> 8);
    entry->score[2] = (uint8_t)(score >> 16);
    strcpy(entry->name, name);
    entry->reason = reason;
    entry->level = level;
    entry->death_cause = death_cause;
}

// a 3 soros bejegyzés: a leghosszabb név és ok, a legnagyobb pontszám és szint, hosszú szörnynév
static void set_long_test_score_entry(uint8_t index, const char *name)
{
    set_test_score_entry(index, 0xffffffUL, name, SCORE_REASON_KILLED_WITH_AMULET, DUNGEON_LEVEL_MAX, 'F');
}

// a ranglista a keys leütéseivel; igaz, ha mindet elhasználta
static bool show_scores_with_keys(const char *keys, uint8_t highlighted_index)
{
    set_test_keys(keys);
    show_scores(highlighted_index);
    bool are_keys_used = read_key() == 0;
    set_test_keys(NULL);
    return are_keys_used;
}

int test_score_list(uint16_t i)
{
    save_test_program_screen();

    // egy oldal: a kiemelt 3 soros bejegyzés, a két soros halálok névelővel, a rövid sor, a pontosan 40 karakteres sor, névelő
    // nélküli és „an” névelős halálok, a bolt
    scores.count = 7;
    set_long_test_score_entry(0, "abcdefghijklmno");
    set_test_score_entry(1, 1210, "alice", SCORE_REASON_KILLED, 14, 'T');
    set_test_score_entry(2, 302, "bob", SCORE_REASON_QUIT, 3, 0);
    set_test_score_entry(3, 100, "cy", SCORE_REASON_WINNER, 26, 0);
    set_test_score_entry(4, 50, "dave", SCORE_REASON_KILLED, 5, DEATH_CAUSE_STARVATION);
    set_test_score_entry(5, 20, "eve", SCORE_REASON_KILLED, 2, 'O');
    set_test_score_entry(6, 10, "f", SCORE_REASON_KILLED, 1, DEATH_CAUSE_BOLT);
    bool ok = show_scores_with_keys(" ", 0);
    ok = ok && is_screen_row(0, "Top Ten Rogueists:") && is_screen_row(1, "   Score Name");
    ok = ok && is_score_screen_row(2, " 1 16777215 abcdefghijklmno: killed with", true, 0);
    ok = ok && is_score_screen_row(3, "         Amulet on level 254 by a venus", true, SCORE_CONTINUATION_INDENT);
    ok = ok && is_score_screen_row(4, "         flytrap.", true, SCORE_CONTINUATION_INDENT);
    ok = ok && is_screen_row(5, " 2  1210 alice: killed on level 14 by a") && is_screen_row(6, "         troll.");
    ok = ok && is_screen_row(7, " 3   302 bob: quit on level 3.");
    ok = ok && is_screen_row(8, " 4   100 cy: A total winner on level 26.");
    ok = ok && is_screen_row(9, " 5    50 dave: killed on level 5 by") && is_screen_row(10, "         starvation.");
    ok = ok && is_screen_row(11, " 6    20 eve: killed on level 2 by an") && is_screen_row(12, "         orc.");
    ok = ok && is_screen_row(13, " 7    10 f: killed on level 1 by a bolt.");
    ok = ok && is_screen_row(14, "") && is_screen_row(SCREEN_HEIGHT - 2, "") && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    // két oldal: 10 db 3 soros bejegyzés; az első oldalon a fejléc után 7 fér el, a 8. nem törik ketté, a második oldal a 0. sortól
    static char name[] = "abcdefghijklmn0";
    scores.count = SCORE_ENTRY_COUNT_MAX;
    for (uint8_t index = 0; index < SCORE_ENTRY_COUNT_MAX; index++) {
        name[PLAYER_NAME_LENGTH_MAX - 1] = '0' + index;
        set_long_test_score_entry(index, name);
    }
    ok = show_scores_with_keys("  ", SCORE_TEST_PAGE_BREAK_HIGHLIGHT) && ok;
    ok = ok && is_score_screen_row(0, " 8 16777215 abcdefghijklmn7: killed with", false, 0);
    ok = ok && is_score_screen_row(2, "         flytrap.", false, 0);
    ok = ok && is_score_screen_row(3, " 9 16777215 abcdefghijklmn8: killed with", true, 0);
    ok = ok && is_score_screen_row(4, "         Amulet on level 254 by a venus", true, SCORE_CONTINUATION_INDENT);
    ok = ok && is_score_screen_row(6, "10 16777215 abcdefghijklmn9: killed with", false, 0);
    ok = ok && is_screen_row(8, "         flytrap.") && is_screen_row(9, "") && is_screen_row(SCREEN_HEIGHT - 2, "");
    ok = ok && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    restore_test_program_screen();
    return ok;
}

int test_forget_message_bar(uint16_t i)
{
    save_test_program_screen();
    screen_clear();
    message_clear();

    // két soros üzenet után a térkép első sora a sáv alatt van; a látott térkép helyén most más adat
    message("this message is long enough to take the second row of the message bar");
    bool ok = get_screen_character(0, 1) != ' ';
    memset(game.seen_map, 'X', sizeof(game.seen_map[0]));
    message_forget_bar();
    ok = ok && get_screen_character(0, 1) != ' ';
    // a törlés és a következő üzenet nem rajzolja vissza a térképet
    screen_clear();
    message_clear();
    message("short");
    ok = ok && is_screen_row(0, "Short.") && is_screen_row(1, "");

    message_clear();
    restore_test_program_screen();
    return ok;
}

// a ranglista a játék vége után
#define AFTER_GAME_TEST_FILE_NAME  "rogue.scr"
#define AFTER_GAME_TEST_PLAYER     "tester"
#define AFTER_GAME_TEST_ABSENT_DEVICE  9

static void set_test_game_result(uint32_t score, uint8_t reason, uint8_t level, uint8_t death_cause)
{
    game_result.score = score;
    game_result.reason = reason;
    game_result.level = level;
    game_result.death_cause = death_cause;
}

// a show_scores_after_game a keys leütéseivel; igaz, ha mindet elhasználta
static bool show_scores_after_game_with_keys(const char *keys)
{
    set_test_keys(keys);
    show_scores_after_game();
    bool are_keys_used = read_key() == 0;
    set_test_keys(NULL);
    return are_keys_used;
}

int test_scores_after_game(uint16_t i)
{
    save_test_program_screen();
    struct Options saved_options = options;
    strcpy(options.player_name, AFTER_GAME_TEST_PLAYER);
    options.disk_device = get_game_device();
    delete_file(AFTER_GAME_TEST_FILE_NAME, options.disk_device);
    message_clear();

    // fájl nélkül: a bejegyzés kiemelve, a fájl létrejön
    set_test_game_result(1234, SCORE_REASON_KILLED, 7, 'T');
    bool ok = show_scores_after_game_with_keys(" ");
    ok = ok && is_screen_row(0, "Top Ten Rogueists:");
    ok = ok && is_score_screen_row(2, " 1  1234 tester: killed on level 7 by a", true, 0);
    ok = ok && is_score_screen_row(3, "         troll.", true, SCORE_CONTINUATION_INDENT);
    ok = ok && is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);
    ok = read_score_file() == SCORE_FILE_READ && scores.count == 1 && ok;

    // meglévő fájl: az új bejegyzés a régi mögé, kiemelve, a fájl két bejegyzéssel íródik vissza
    scores.count = 0;
    set_test_score_entry(0, 5000, "al", SCORE_REASON_WINNER, 26, 0);
    scores.count = 1;
    write_score_file();
    set_test_game_result(100, SCORE_REASON_QUIT, 3, 0);
    ok = show_scores_after_game_with_keys(" ") && ok;
    ok = ok && is_score_screen_row(2, " 1  5000 al: A total winner on level 26.", false, 0);
    ok = ok && is_score_screen_row(3, " 2   100 tester: quit on level 3.", true, 0);
    ok = read_score_file() == SCORE_FILE_READ && scores.count == 2 && ok;

    // a 0 pontszám nem kerül fel, és a fájl nem íródik
    delete_file(AFTER_GAME_TEST_FILE_NAME, options.disk_device);
    set_test_game_result(0, SCORE_REASON_QUIT, 1, 0);
    ok = show_scores_after_game_with_keys(" ") && ok;
    ok = ok && is_screen_row(1, "   Score Name") && is_screen_row(2, "");
    message_clear();
    ok = read_score_file() == SCORE_FILE_MISSING && ok;

    // a legnagyobb pontszám fölött a SCORE_MAX
    set_test_game_result(SCORE_MAX + 6, SCORE_REASON_WINNER, 26, 0);
    ok = show_scores_after_game_with_keys(" ") && ok;
    ok = read_score_file() == SCORE_FILE_READ && get_score_entry_score(&scores.entries[0]) == SCORE_MAX && ok;

    // sérült fájl: az üzenet után szóközre vár, utána a lista a bejegyzéssel; a fájl nem íródik vissza
    delete_file(AFTER_GAME_TEST_FILE_NAME, options.disk_device);
    open_sequential_file_for_writing(AFTER_GAME_TEST_FILE_NAME, options.disk_device);
    static const char damaged[] = { SCORE_FILE_FORMAT_VERSION + 1, 0 };
    write_file(damaged, sizeof(damaged));
    close_sequential_file();
    message_clear();
    clear_last_message();
    set_test_game_result(100, SCORE_REASON_QUIT, 3, 0);
    ok = show_scores_after_game_with_keys("  ") && ok;
    ok = ok && is_score_screen_row(2, " 1   100 tester: quit on level 3.", true, 0);
    message_clear();
    repeat_last_message();
    ok = ok && is_message_bar_text("Score file is damaged.");
    message_clear();
    ok = read_score_file() == SCORE_FILE_DAMAGED && ok;

    // kikapcsolt egység: a hiba után szóközre vár, utána a lista a bejegyzéssel
    message_clear();
    clear_last_message();
    options.disk_device = AFTER_GAME_TEST_ABSENT_DEVICE;
    ok = show_scores_after_game_with_keys("  ") && ok;
    ok = ok && is_score_screen_row(2, " 1   100 tester: quit on level 3.", true, 0);
    message_clear();
    repeat_last_message();
    ok = ok && is_message_bar_text("Disk error: device not present.");
    options.disk_device = get_game_device();

    // a beolvasás sikerül, az írás nem: a hiba után szóközre vár, utána a lista; a régi fájl megmarad
    message_clear();
    clear_last_message();
    scores.count = 0;
    set_test_score_entry(0, 5000, "al", SCORE_REASON_WINNER, 26, 0);
    scores.count = 1;
    write_score_file();
    set_score_file_write_device(AFTER_GAME_TEST_ABSENT_DEVICE);
    ok = show_scores_after_game_with_keys("  ") && ok;
    set_score_file_write_device(0);
    ok = ok && is_score_screen_row(3, " 2   100 tester: quit on level 3.", true, 0);
    message_clear();
    repeat_last_message();
    ok = ok && is_message_bar_text("Disk error: device not present.");
    message_clear();
    ok = read_score_file() == SCORE_FILE_READ && scores.count == 1 && ok;

    message_clear();
    delete_file(AFTER_GAME_TEST_FILE_NAME, options.disk_device);
    options = saved_options;
    restore_test_program_screen();
    return ok;
}

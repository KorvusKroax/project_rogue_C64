#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <c64/cia.h>
#include <c64/vic.h>

#include "../platform/charset.h"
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
#include "../state.h"
#include "../texts.h"
#include "../title_picture.h"
#include "../title_screen.h"
#include "../victory_screen.h"
#include "../view.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

// a fő régió egy változója, amelyet a betöltés nem írhat felül
#define MAIN_REGION_MARKER  0xa5

#define TOMBSTONE_TOP_ROW      8
#define TOMBSTONE_TOP_TEXT     "              __________"
#define TOMBSTONE_SLOPE_TEXT   "         /                  \\"     // a név fölött
#define TOMBSTONE_EMPTY_TEXT   "         |                  |"
#define TOMBSTONE_NAME_ROW     14
#define TOMBSTONE_GOLD_ROW     15
#define TOMBSTONE_ARTICLE_ROW  16
#define TOMBSTONE_KILLER_ROW   17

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

#define TITLE_SCREEN_MENU_ROW       12          // fölötte a kép (1-9. sor) és két üres sor
#define TITLE_SCREEN_NEW_GAME_TEXT  "         N - New game"
#define TITLE_SCREEN_RESTORE_TEXT   "         R - Restore saved game"
#define TITLE_SCREEN_OPTIONS_TEXT   "         O - Options"
#define TITLE_SCREEN_HELP_TEXT      "         ? - Help"
#define TITLE_SCREEN_CREDITS_ROW    18          // az utolsó sora közvetlenül a verziószám fölött
#define TITLE_SCREEN_REWRITE_TEXT   " A Commodore 64 rewrite of Rogue 5.4.4"
#define TITLE_SCREEN_AUTHOR_TEXT    "            by K" TEXT_ACUTE_A "roly Bal" TEXT_ACUTE_A "zs"
#define TITLE_SCREEN_ORIGINAL_TEXT  "Original game (C) 1980-1983, 1985, 1999"
#define TITLE_SCREEN_AUTHORS_TEXT   "       by Michael Toy, Ken Arnold"
#define TITLE_SCREEN_LAST_NAME_TEXT "           and Glenn Wichman"
#define TITLE_SCREEN_VERSION_TEXT   "                                    v1.0"
#define TITLE_NAME_TOO_LONG_KEYS    "nabcdefghijklmnopq\r"  // 17 betű
#define TITLE_NAME_LONGEST          "abcdefghijklmno"       // PLAYER_NAME_LENGTH_MAX betű

// a címképernyő képe (title_picture.h): a színmátrix bájtjai (a felső négy bit a világító, az alsó a sötét pontok színe), és egy-egy
// raszter-sor a kép 5. és a menü első karaktersorában (a 0. karaktersor az 51. raszter-soron kezdődik)
#define TITLE_PICTURE_COLORS        (TEXT_COLOR << 4 | BACKGROUND_COLOR)
#define TITLE_HIDDEN_ROW_COLORS     (BACKGROUND_COLOR << 4 | BACKGROUND_COLOR)
#define TITLE_PICTURE_TEST_LINE     (51 + 5 * 8)
#define TITLE_TEXT_TEST_LINE        (51 + TITLE_SCREEN_MENU_ROW * 8)
#define KERNAL_IRQ_VECTOR           (*(void **)0x0314)
#define COLOR_RAM                   ((volatile uint8_t *)0xd800)
#define COLOR_MASK                  0x0f        // a színmemória felső négy bitje olvasáskor véletlen
#define VIC_BANK_MASK               0x03        // a $DD00 alsó két bitje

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

static void show_death_screen_with_name(const char *player_name, uint8_t death_cause, uint32_t gold)
{
    char saved_name[PLAYER_NAME_SIZE];
    strcpy(saved_name, options.player_name);
    strcpy(options.player_name, player_name);
    show_death_screen(death_cause, gold);
    strcpy(options.player_name, saved_name);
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
    show_death_screen_with_name(SHORT_PLAYER_NAME, 'B', 0);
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

    show_death_screen_with_name(test_case->player_name, test_case->death_cause, test_case->gold);
    bool ok = is_screen_row(TOMBSTONE_TOP_ROW - 1, "") && is_screen_row(TOMBSTONE_TOP_ROW, TOMBSTONE_TOP_TEXT) &&
        is_screen_row(TOMBSTONE_NAME_ROW - 1, TOMBSTONE_SLOPE_TEXT) && is_screen_row(TOMBSTONE_NAME_ROW, test_case->name_row) &&
        is_screen_row(TOMBSTONE_GOLD_ROW, test_case->gold_row) &&
        is_screen_row(TOMBSTONE_ARTICLE_ROW, test_case->article_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW, test_case->killer_row) &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 1, TOMBSTONE_EMPTY_TEXT) &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 3, "________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______") &&
        is_screen_row(TOMBSTONE_KILLER_ROW + 4, "");

    restore_test_program_screen();
    return ok;
}

int test_death_announcement(uint16_t i)
{
    save_test_program_screen();
    reset_game_state(0);
    init_player();
    clear_map();
    screen_clear();
    message_clear();

    // a kör üzenete után; a --More-- csak szóközre megy tovább, utána a sírkő
    kill_player('B');
    message("the bat bites");
    set_test_keys("x ");
    finish_game_with_death();
    bool are_keys_used = read_key() == 0;
    set_test_keys(NULL);
    bool ok = are_keys_used && is_screen_row(TOMBSTONE_TOP_ROW, TOMBSTONE_TOP_TEXT);
    // a halál üzenete a CTRL-P-vel jön vissza
    message_forget_bar();
    repeat_last_message();
    ok = ok && is_message_bar_text("You die...");
    message_clear();

    init_player();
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

int test_victory_announcement(uint16_t i)
{
    save_test_program_screen();
    clear_map();
    screen_clear();
    message_clear();
    init_item_names();
    clear_item_table();
    uint8_t food = create_item(ITEM_TYPE_FOOD, 0);
    get_item(food)->count = 3;
    add_item_to_pack(food);
    game.gold = SALE_TEST_GOLD;

    // a kör üzenete után; a --More-- csak szóközre megy tovább, utána a győzelmi képernyő (szóközre vár) és az eladási lista
    message("the bat bites");
    set_test_keys("x  ");
    finish_game_with_victory();
    bool are_keys_used = read_key() == 0;
    set_test_keys(NULL);
    bool ok = are_keys_used && is_screen_row(0, "   Worth  Item") && is_screen_row(1, "a)     6  3 rations of food") &&
        is_screen_row(2, "     850  Gold Pieces") && game.gold == SALE_TEST_GOLD + 6;
    // a győzelem üzenete a CTRL-P-vel jön vissza
    message_forget_bar();
    repeat_last_message();
    ok = ok && is_message_bar_text("You climb out into the daylight...");
    message_clear();

    restore_test_program_screen();
    return ok;
}

// a kibontott kép ellenőrzőösszege, mint a pack_title_picture.py-é (title_picture.h)
static uint16_t calculate_title_picture_checksum(void)
{
    uint8_t total = 0;
    uint8_t total_of_totals = 0;
    for (const uint8_t *byte = (const uint8_t *)TITLE_PICTURE_START; byte != (const uint8_t *)TITLE_PICTURE_END; byte++) {
        total += *byte;
        total_of_totals += total;
    }
    return (uint16_t)total_of_totals << 8 | total;
}

// a kép látszik: kibontva, a színmátrix 0. sora fekete (a bitkép ott a fő régió vége), a képé a szöveg színe, a megszakítás a képé, és
// a kép sorában bitképmód van, a menü sorában szöveges
static bool is_title_picture_shown(void *game_interrupt_vector)
{
    const volatile uint8_t *matrix = (const volatile uint8_t *)TITLE_PICTURE_MATRIX_ADDRESS;
    while (vic.raster != TITLE_PICTURE_TEST_LINE) {}
    bool is_bitmap_in_picture = (vic.ctrl1 & VIC_CTRL1_BMM) != 0;
    while (vic.raster != TITLE_TEXT_TEST_LINE) {}
    bool is_text_below_picture = (vic.ctrl1 & VIC_CTRL1_BMM) == 0;

    return calculate_title_picture_checksum() == title_picture_checksum &&
        matrix[TITLE_PICTURE_FIRST_ROW * SCREEN_WIDTH - 1] == TITLE_HIDDEN_ROW_COLORS &&
        matrix[TITLE_PICTURE_FIRST_ROW * SCREEN_WIDTH] == TITLE_PICTURE_COLORS &&
        matrix[TITLE_PICTURE_END_ROW * SCREEN_WIDTH - 1] == TITLE_PICTURE_COLORS &&
        KERNAL_IRQ_VECTOR != game_interrupt_vector && is_bitmap_in_picture && is_text_below_picture;
}

// a kép nem látszik: a VIC a szöveges képernyőt mutatja, ugyanúgy, mint a kép előtt, a megszakítás a játéké, és a kép utolsó
// sorának színmemóriája a szövegé
static bool is_title_picture_hidden(void *game_interrupt_vector, uint8_t memory_pointers, uint8_t bank_bits)
{
    return (vic.ctrl1 & VIC_CTRL1_BMM) == 0 && vic.memptr == memory_pointers && (cia2.pra & VIC_BANK_MASK) == bank_bits &&
        KERNAL_IRQ_VECTOR == game_interrupt_vector &&
        (COLOR_RAM[TITLE_PICTURE_END_ROW * SCREEN_WIDTH - 1] & COLOR_MASK) == TEXT_COLOR;
}

int test_title_menu(uint16_t i)
{
    main_region_marker = MAIN_REGION_MARKER;
    save_test_program_screen();
    void *game_interrupt_vector = KERNAL_IRQ_VECTOR;
    uint8_t memory_pointers = vic.memptr;
    uint8_t bank_bits = cia2.pra & VIC_BANK_MASK;

    load_screen_module(TITLE_MODULE_FILE_NAME);
    bool is_loading_shown = is_screen_row(SCREEN_HEIGHT - 1, "loading...");
    draw_title_screen();
    // a kép sorai és alattuk két sor a szöveges képernyőn üres
    bool ok = is_loading_shown;
    for (uint8_t row = 0; row < TITLE_SCREEN_MENU_ROW; row++) {
        ok = ok && is_screen_row(row, "");
    }
    ok = ok && is_title_picture_shown(game_interrupt_vector) && is_screen_row(TITLE_SCREEN_MENU_ROW, TITLE_SCREEN_NEW_GAME_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 1, TITLE_SCREEN_RESTORE_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 2, TITLE_SCREEN_OPTIONS_TEXT) &&
        is_screen_row(TITLE_SCREEN_MENU_ROW + 3, TITLE_SCREEN_HELP_TEXT) && is_screen_row(TITLE_SCREEN_MENU_ROW + 4, "") &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW - 1, "") && is_screen_row(TITLE_SCREEN_CREDITS_ROW, TITLE_SCREEN_REWRITE_TEXT) &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW + 1, TITLE_SCREEN_AUTHOR_TEXT) && is_screen_row(TITLE_SCREEN_CREDITS_ROW + 2, "") &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW + 3, TITLE_SCREEN_ORIGINAL_TEXT) &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW + 4, TITLE_SCREEN_AUTHORS_TEXT) &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW + 5, TITLE_SCREEN_LAST_NAME_TEXT) &&
        is_screen_row(SCREEN_HEIGHT - 1, TITLE_SCREEN_VERSION_TEXT);

    // más leütés (az `S` sem) nem választ, a nagybetű is jó; a választás után a képernyő üres, és a kép sem látszik
    set_test_keys("xSsR");
    ok = ok && show_title_menu() == TITLE_CHOICE_RESTORE && is_screen_row(TITLE_SCREEN_MENU_ROW, "") &&
        is_screen_row(TITLE_SCREEN_CREDITS_ROW, "") && is_title_picture_hidden(game_interrupt_vector, memory_pointers, bank_bits);
    set_test_keys("an\r");                 // az `n` után a név bekérése: RETURN-re a név marad
    ok = ok && show_title_menu() == TITLE_CHOICE_NEW_GAME && is_title_picture_hidden(game_interrupt_vector, memory_pointers, bank_bits);
    set_test_keys("O");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && is_screen_row(TITLE_SCREEN_MENU_ROW, "") &&
        is_title_picture_hidden(game_interrupt_vector, memory_pointers, bank_bits);
    // a `?` rögtön a teljes súgó (két oldal, szóközre tovább), és utána újra a címképernyő
    set_test_keys("?  O");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && read_key() == 0;
    // ESC-re az első oldal után vége
    set_test_keys("?\x1bO");
    ok = ok && show_title_menu() == TITLE_CHOICE_OPTIONS && read_key() == 0 &&
        is_title_picture_hidden(game_interrupt_vector, memory_pointers, bank_bits);
    set_test_keys(NULL);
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

    strcpy(options.player_name, "Player");
    bool ok = is_name_asked("n\r", "Player");               // RETURN-re a név marad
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

#define GAME_SCREEN_SIZE  (SCREEN_WIDTH * SCREEN_HEIGHT)

// a képernyő a játék egy parancsa (`o`, `?`) előtt: utána ugyanennek kell látszania
static uint8_t game_screen[GAME_SCREEN_SIZE];

// a képernyő a game_screen-be, illetve egyezik-e vele
static void copy_game_screen(void)
{
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            game_screen[y * SCREEN_WIDTH + x] = get_screen_character(x, y);
        }
    }
}

static bool is_game_screen_restored(void)
{
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            if (game_screen[y * SCREEN_WIDTH + x] != get_screen_character(x, y)) return false;
        }
    }
    return true;
}

// a beállítások menüje a keys leütéseivel: minden leütés elfogy (a menü után nem vár), a menü az utolsó sor után ért-e véget
// (is_completed; hamis: ESC-re), utána a 0..OPTIONS_MENU_ROW_COUNT - 1. sor a rows sorai, alattuk és a 24. sorban üres sor
static bool is_options_menu_shown(const char *keys, bool is_completed, const char *const *rows)
{
    set_test_keys(keys);
    bool is_menu_completed = show_options_menu();
    bool are_keys_used = read_key() == 0;
    set_test_keys(NULL);

    bool ok = are_keys_used && is_menu_completed == is_completed && is_screen_row(OPTIONS_MENU_ROW_COUNT, "") &&
        is_screen_row(SCREEN_HEIGHT - 1, "");
    for (uint8_t row = 0; row < OPTIONS_MENU_ROW_COUNT; row++) {
        ok = ok && is_screen_row(row, rows[row]);
    }
    return ok;
}

static const char *const default_options_rows[OPTIONS_MENU_ROW_COUNT] = {
    "Jump to end of run: False",
    "Follow corridors: False",
    "Inventory style: Clear",
    "Name: Player",
    "Fruit: slime-mold",
    "Save file: rogue.sav",
    "Disk device: 8",
};

static const char *const changed_options_rows[OPTIONS_MENU_ROW_COUNT] = {
    "Jump to end of run: False",
    "Follow corridors: True",
    "Inventory style: Slow",
    "Name: Bo",
    "Fruit: kiwi",
    "Save file: ab",
    "Disk device: 8",
};

// a sorok bejárása (lásd lent):
// - jump: `-` az első soron marad, más betű nem állít, `T`: True; a passgo sorában `-`: vissza, `f`: False
// - passgo: `t`: True; inven: `O`: Overwrite
// - name: `-` első leütésként: vissza, az inven-nél `s`: Slow; utána a beírt név; fruit: a beírt név
// - file: a `:` nem írható be
// - device: a 12 nem egység, a régi marad
#define OPTIONS_MENU_TEST_KEYS  "-xT-ftO-sBo\rkiwi\ra:b\r12\r"

int test_options_menu(uint16_t i)
{
    save_test_program_screen();
    struct Options saved_options;
    memcpy(&saved_options, &options, sizeof(options));
    options.flags = 0;
    options.inventory_style = INVENTORY_CLEAR;
    strcpy(options.player_name, "Player");
    strcpy(options.fruit_name, "slime-mold");
    strcpy(options.save_file_name, "rogue.sav");
    options.disk_device = 8;

    // ESC az első soron: semmi nem változik
    bool ok = is_options_menu_shown("\x1b", false, default_options_rows) && options.flags == 0;

    ok = ok && is_options_menu_shown(OPTIONS_MENU_TEST_KEYS, true, changed_options_rows) && options.flags == OPTION_FOLLOW_PASSAGES &&
        options.inventory_style == INVENTORY_SLOW && strcmp(options.player_name, "Bo") == 0 && strcmp(options.fruit_name, "kiwi") == 0 &&
        strcmp(options.save_file_name, "ab") == 0 && options.disk_device == 8;

    // a mezőben ESC-re a név marad, és a menü véget ér; a device 10 lesz
    set_test_keys("\r\r\rZed\x1b");
    ok = !show_options_menu() && ok;
    set_test_keys(NULL);
    ok = ok && strcmp(options.player_name, "Bo") == 0;
    set_test_keys("\r\r\r\r\r\r10\r");
    ok = show_options_menu() && ok;
    set_test_keys(NULL);
    ok = ok && options.disk_device == 10 && is_screen_row(OPTIONS_MENU_ROW_COUNT - 1, "Disk device: 10");

    // a játék `o` parancsa: ESC-re és az utolsó sor után is várakozás nélkül (az utána leütött szóköz megmarad) visszaáll a játék
    // képernyője (a térkép a látott térképből, a státuszsor), és a megváltoztatott beállítás érvényes
    options.inventory_style = INVENTORY_CLEAR;
    close_temporary_window();
    copy_game_screen();
    set_test_keys("\r\rs\x1b ");
    execute_options_command();
    bool is_space_left_after_escape = read_key() == ' ';
    set_test_keys(NULL);
    ok = ok && is_space_left_after_escape && options.inventory_style == INVENTORY_SLOW && is_game_screen_restored();
    set_test_keys("\r\r\r\r\r\r\r ");
    execute_options_command();
    bool is_space_left_after_last_row = read_key() == ' ';
    set_test_keys(NULL);
    ok = ok && is_space_left_after_last_row && is_game_screen_restored();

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

int test_help(uint16_t i)
{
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
        is_screen_row(10, "        <SHIFT><dir>: run that way") && is_screen_row(12, "        <CRSR>: scroll (SHIFT: left)") &&
        is_screen_row(13, "        <HOME>: view back to you") && is_screen_row(14, "f<dir>  fight till death or near death") &&
        is_screen_row(22, ".       rest for a turn") && is_screen_row(SCREEN_HEIGHT - 2, "") &&
        is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    // szóközre a második oldal, az utolsó szóközre vége; az oldal tele van
    is_full_help = show_help_with_keys("*  ");
    bool is_ended = read_key() == 0;
    set_test_keys(NULL);
    ok = ok && is_full_help && is_ended && is_screen_row(0, ",       pick something up") &&
        is_screen_row(2, "q       quaff potion") && is_screen_row(17, "o       set options (not saved to disk)") &&
        is_screen_row(18, "^P      repeat last message") && is_screen_row(19, "STOP    cancel command") &&
        is_screen_row(22, "F<dir>  fight till either of you dies") && is_screen_row(SCREEN_HEIGHT - 2, "") &&
        is_screen_row(SCREEN_HEIGHT - 1, TEXT_PRESS_SPACE);

    // a játék `?` parancsa: a teljes súgó után a játék képernyője visszaáll (a térkép a látott térképből, a státuszsor), egy billentyű
    // sora után a sávban marad
    close_temporary_window();
    copy_game_screen();
    set_test_keys("*\x1b");
    execute_help_command();
    bool is_escaped_in_game = read_key() == 0;
    set_test_keys(NULL);
    ok = ok && is_escaped_in_game && is_game_screen_restored();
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

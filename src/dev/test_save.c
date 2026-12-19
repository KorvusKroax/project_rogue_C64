#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <c64/memmap.h>

#include "../platform/disk.h"
#include "../platform/key.h"
#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../options_file.h"
#include "../player.h"
#include "../rng.h"
#include "../save.h"
#include "../state.h"
#include "../texts.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

#define SAVE_TEST_FILE_NAME     "savetest"
#define SAVE_TEST_TYPED_KEYS    "N\rsa:v*e,t?e=s@t\r"  // „n”, üres név, majd a név a tiltott jelekkel: ezek nem kerülnek bele
#define SAVE_TEST_HEADER_SIZE   11
#define SAVE_TEST_ABSENT_DEVICE 9
#define SAVE_TEST_MISSING_NAME  "nosuchsave"
#define SAVE_TEST_NAMES_SIZE    (PLAYER_NAME_SIZE + FRUIT_NAME_SIZE)                  // a játékos neve és a gyümölcs neve
#define SAVE_TEST_DATA_SIZE     (SAVE_TEST_NAMES_SIZE + sizeof(game))                 // a két blokk kibontva
#define SAVE_TEST_FILE_SIZE     (SAVE_TEST_HEADER_SIZE + SAVE_TEST_DATA_SIZE + 2)
#define SAVE_TEST_ROLL_COUNT    4
#define SAVE_TEST_RUN_COUNT     9

// a 10.7 szerint, a játék kódjától függetlenül
static const char save_test_obscuring_key[] = "rogue 5.4.4 c64";

// a futások hossza a fill_save_test_state-ben: egy bájt, pár, a darabszám határa (2 + 255) körül és több darabra osztva
static const uint16_t save_test_run_lengths[SAVE_TEST_RUN_COUNT] = { 1, 2, 3, 4, 256, 257, 258, 259, 600 };

// a játékállapot-blokk egyforma bájtok futásaiból, a save_test_run_lengths hosszaival körbe; a szomszédos futások értéke más
static void fill_save_test_state(uint8_t seed)
{
    uint8_t *bytes = (uint8_t *)&game;
    uint8_t value = seed;
    uint8_t run = 0;
    uint16_t run_left = save_test_run_lengths[0];
    for (uint16_t position = 0; position < sizeof(game); position++) {
        bytes[position] = value;
        run_left--;
        if (run_left == 0) {
            value++;
            run = run == SAVE_TEST_RUN_COUNT - 1 ? 0 : run + 1;
            run_left = save_test_run_lengths[run];
        }
    }
}

// a set_test_keys leütéseivel; igaz, ha a mentés sikerült; a játékállapot-blokk nem változik
static bool save_game_with_keys(const char *keys)
{
    clear_game_end();
    set_test_keys(keys);
    save_game();
    set_test_keys(NULL);
    return has_player_saved();
}

static bool is_test_file_missing(const char *name)
{
    bool is_opened = open_sequential_file_for_reading(name, options.disk_device);
    close_sequential_file();
    return !is_opened && is_file_not_found();
}

// a játékállapot-blokk és a mentésfájl másolata az összevetéshez és a fájl módosításához; a teszt állapotaival a tömörített fájl
// nem hosszabb a kibontottnál
static uint8_t state_copy[sizeof(game)];
static uint8_t file_copy[SAVE_TEST_FILE_SIZE];

// a teszt előtti beállítások: a teszt végén visszaállnak
static struct Options options_before_test;

// a mentésfájl a file_copy-ba; a hossza, ha belefért, különben 0
static uint16_t read_test_file(void)
{
    bool ok = open_sequential_file_for_reading(SAVE_TEST_FILE_NAME, options.disk_device);
    uint16_t size = ok ? read_file((char *)file_copy, sizeof(file_copy)) : 0;
    ok = ok && is_file_end_reached();
    ok = close_sequential_file() && ok;
    return ok ? size : 0;
}

// a visszafejtés és az összeg állása (10.7) a blokkok között is folytatódik
static uint16_t checked_sum;
static uint8_t checked_previous_byte;
static uint8_t checked_key_position;
static uint16_t checked_position;               // a file_copy következő bájtja
static uint16_t checked_file_size;              // az is_save_file_valid után: a fájl hossza

// a file_copy következő bájtja visszafejtve; az elrejtett bájt közben az összeghez adódik
static uint8_t get_checked_byte(void)
{
    uint8_t obscured_byte = file_copy[checked_position];
    checked_position++;
    uint8_t byte = obscured_byte ^ (uint8_t)save_test_obscuring_key[checked_key_position] ^ checked_previous_byte;
    checked_previous_byte = obscured_byte;
    checked_key_position++;
    if (checked_key_position == sizeof(save_test_obscuring_key) - 1) {
        checked_key_position = 0;
    }
    checked_sum += obscured_byte;
    return byte;
}

// a file_copy következő része visszafejtve és kibontva (10.7: egy futás első bájtja után ugyanaz a bájt, utána a további egyforma
// bájtok száma) éppen az expected size bájtja; a fájl végén túl nem olvas
// a blokkok külön hívással, mert egy közös, a helytől függő kifejezéssel (pozíció < az első blokk mérete ? első : második blokk) az
// Oscar64 hibás kódot fordított: az első blokk ágát elhagyta
static bool is_packed_block_in_file(const uint8_t *expected, uint16_t size)
{
    bool is_run_started = false;
    uint8_t run_value = 0;
    while (size > 0) {
        if (checked_position >= checked_file_size) return false;
        uint8_t value = get_checked_byte();
        if (value != *expected) return false;
        expected++;
        size--;
        if (is_run_started && value == run_value) {
            if (checked_position >= checked_file_size) return false;
            uint8_t count = get_checked_byte();
            if (count > size) return false;
            while (count > 0) {
                if (*expected != value) return false;
                expected++;
                size--;
                count--;
            }
            is_run_started = false;
        } else {
            is_run_started = true;
            run_value = value;
        }
    }
    return true;
}

// a mentésfájl a 10.7 szerint: az azonosító, a formátumverzió és a kibontott hossz; visszafejtve és kibontva éppen a játékos neve és
// a gyümölcs neve egy blokkban, és a játékállapot-blokk bájtjai; az összeg; utána a fájl vége; a fájl hossza a checked_file_size-ba
// kerül
static bool is_save_file_valid(void)
{
    static const uint8_t expected_header[SAVE_TEST_HEADER_SIZE] = {
        'R', 'O', 'G', 'U', 'E', '6', '4', 0, SAVE_FORMAT_VERSION,
        (uint8_t)SAVE_TEST_DATA_SIZE, (uint8_t)(SAVE_TEST_DATA_SIZE >> 8)
    };

    // bájtonként, mert a memcmp-pel itt az Oscar64 hibás kódot fordított: az egyező azonosító után az egész feltétel hamis lett
    checked_file_size = read_test_file();
    bool ok = checked_file_size >= SAVE_TEST_HEADER_SIZE;
    for (uint8_t position = 0; position < SAVE_TEST_HEADER_SIZE; position++) {
        if (file_copy[position] != expected_header[position]) {
            ok = false;
        }
    }

    checked_sum = 0;
    checked_previous_byte = 0;
    checked_key_position = 0;
    checked_position = SAVE_TEST_HEADER_SIZE;
    ok = ok && is_packed_block_in_file((const uint8_t *)options.player_name, SAVE_TEST_NAMES_SIZE);
    ok = ok && is_packed_block_in_file((const uint8_t *)&game, sizeof(game));

    ok = ok && checked_position + 2 == checked_file_size && file_copy[checked_position] == (uint8_t)checked_sum &&
        file_copy[checked_position + 1] == (uint8_t)(checked_sum >> 8);
    return ok;
}

// érvényes játékállapot két szörnnyel és mintával a térkép rétegeiben; a TILE_MONSTER bitet csak a szörnyek mezője kapja
static void prepare_save_test_game(uint32_t seed)
{
    reset_game_state(seed);
    init_player();
    game.dungeon_level = 1;
    uint8_t *characters = &game.map_characters[0][0];
    uint8_t *flags = &game.map_flags[0][0];
    uint8_t *seen = &game.seen_map[0][0];
    for (uint16_t position = 0; position < sizeof(game.map_flags); position++) {
        characters[position] = '.' + (uint8_t)(position % 5);
        flags[position] = (uint8_t)(position * 7) & ~TILE_MONSTER;
        seen[position] = ' ' + (uint8_t)(position % 3);
    }
    create_monster('B', 10, MAP_TOP_ROW + 3);
    create_monster('K', 30, MAP_TOP_ROW + 8);
    game.player.x = 20;
    game.player.y = MAP_TOP_ROW + 5;
}

static void copy_game_state(void)
{
    memcpy(state_copy, &game, sizeof(game));
}

// bájtonként, mert a memcmp egy feltételben az Oscar64-gyel hibás kódot adott (README, Oscar64-hibák)
static bool is_game_state_copied(void)
{
    const uint8_t *bytes = (const uint8_t *)&game;
    for (uint16_t position = 0; position < sizeof(game); position++) {
        if (bytes[position] != state_copy[position]) return false;
    }
    return true;
}

static void clear_bottom_row(void)
{
    set_screen_cursor(0, SCREEN_HEIGHT - 1);
    clear_to_row_end();
}

// a képernyő utolsó sora a text, utána a sor végéig szóköz; utána a sor üres, hogy a következő eset ne lássa
static bool is_bottom_row_text(const char *text)
{
    bool is_text = true;
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        char expected = *text ? *text++ : ' ';
        if (get_screen_character(x, SCREEN_HEIGHT - 1) != expected) {
            is_text = false;
        }
    }
    clear_bottom_row();
    return is_text;
}

static bool are_test_keys_used;                 // a restore_game_with_keys után: a betöltés minden leütést elhasznált

static bool restore_game_with_keys(const char *keys)
{
    set_test_keys(keys);
    bool is_restored = restore_game();
    are_test_keys_used = read_key() == 0;
    set_test_keys(NULL);
    return is_restored;
}

// a file_copy első size bájtja a mentésfájl helyére
static bool write_test_file(uint16_t size)
{
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);
    open_sequential_file_for_writing(SAVE_TEST_FILE_NAME, options.disk_device);
    write_file((const char *)file_copy, size);
    return close_sequential_file();
}

// a lemezművelet után a KERNAL ki van lapozva ($01 = $35), és a raszter-IRQ fut (vele a billentyűzet olvasása is)
static bool is_platform_running_after_disk(void)
{
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    uint8_t frame = frame_count;
    wait_for_next_frame();
    return is_kernal_out && frame_count != frame;
}

int test_save_escape(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    static const char escape[] = { KEY_ESCAPE, 0 };
    static const char wrong_key_then_escape[] = { 'x', KEY_ESCAPE, 0 };
    static const char no_then_escape[] = { 'n', KEY_ESCAPE, 0 };

    bool is_escaped = !save_game_with_keys(escape) && is_message_bar_empty();
    bool is_wrong_key_answered = !save_game_with_keys(wrong_key_then_escape);
    repeat_last_message();
    is_wrong_key_answered = is_wrong_key_answered && is_message_bar_text("Please answer Y or N.");
    message_clear();
    bool is_name_escaped = !save_game_with_keys(no_then_escape) && is_message_bar_empty();

    bool ok = is_escaped && is_wrong_key_answered && is_name_escaped && is_test_file_missing(SAVE_TEST_FILE_NAME) &&
        strcmp(options.save_file_name, SAVE_TEST_FILE_NAME) == 0 && MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;

    restore_test_program_screen();
    return ok;
}

int test_save_new_file(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, "other");
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    fill_save_test_state(1);
    bool is_saved = save_game_with_keys(SAVE_TEST_TYPED_KEYS);
    bool is_named = strcmp(options.save_file_name, SAVE_TEST_FILE_NAME) == 0;
    bool is_status_cleared = is_message_bar_empty();
    bool is_platform_running = is_platform_running_after_disk();
    // a futásokkal teli állapot tömörítve a kibontott hossz tizedénél is rövidebb
    bool is_valid = is_save_file_valid() && checked_file_size < SAVE_TEST_FILE_SIZE / 10;

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_saved && is_named && is_status_cleared && is_platform_running && is_valid;
}

int test_save_overwrite(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);

    static const char escape_after_retry[] = { 'y', 'x', 'n', KEY_ESCAPE, 0 };
    static const char escape_at_overwrite[] = { 'y', KEY_ESCAPE, 0 };

    // a létező fájlnál: rossz billentyű, „n”-re vissza az első kérdéshez, ott ESC; a fájl megmarad
    fill_save_test_state(2);
    bool is_kept = !save_game_with_keys(escape_after_retry) && !is_test_file_missing(SAVE_TEST_FILE_NAME);
    is_kept = !save_game_with_keys(escape_at_overwrite) && is_kept && !is_test_file_missing(SAVE_TEST_FILE_NAME);

    bool is_overwritten = save_game_with_keys("YY") && is_save_file_valid();

    bool is_deleted = delete_file(SAVE_TEST_FILE_NAME, options.disk_device) && is_test_file_missing(SAVE_TEST_FILE_NAME);

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_kept && is_overwritten && is_deleted;
}

int test_save_device_not_present(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    uint8_t device = options.disk_device;
    options.disk_device = SAVE_TEST_ABSENT_DEVICE;

    // a játék folytatható: az állapot változatlan, és a játék nem ért véget
    prepare_save_test_game(4);
    copy_game_state();
    bool is_refused = !save_game_with_keys("y") && is_message_bar_text("Disk error: device not present.");
    message_clear();
    bool is_game_kept = is_game_state_copied() && !has_game_ended_by_command();
    bool is_platform_running = is_platform_running_after_disk();

    options.disk_device = device;
    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_refused && is_game_kept && is_platform_running;
}

int test_rebuild_monster_tile_flags(uint16_t i)
{
    prepare_save_test_game(1);
    memcpy(state_copy, game.map_flags, sizeof(game.map_flags));

    remove_map_flags_everywhere(TILE_MONSTER);
    bool is_removed = !(get_map_flags(10, MAP_TOP_ROW + 3) & TILE_MONSTER) && !(get_map_flags(30, MAP_TOP_ROW + 8) & TILE_MONSTER);
    rebuild_monster_tile_flags();

    const uint8_t *flags = &game.map_flags[0][0];
    bool is_rebuilt = true;
    for (uint16_t position = 0; position < sizeof(game.map_flags); position++) {
        if (flags[position] != state_copy[position]) {
            is_rebuilt = false;
        }
    }

    reset_game_state(0);
    init_player();
    return is_removed && is_rebuilt;
}

int test_restore_escape_and_missing(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    strcpy(options.player_name, "before");

    // ESC-re nem vár: a szóköz megmarad, és a 24. sor üres; a hiba után csak szóközre megy tovább, és utána is a 24. sorban
    // TEXT_PRESS_SPACE (a képernyőt a hívó törli)
    static const char escape_then_space[] = { KEY_ESCAPE, ' ', 0 };
    clear_bottom_row();
    bool is_escaped = !restore_game_with_keys(escape_then_space) && !are_test_keys_used && is_message_bar_empty() &&
        is_bottom_row_text("");
    bool is_missing = !restore_game_with_keys("n" SAVE_TEST_MISSING_NAME "\rx ") && are_test_keys_used &&
        is_message_bar_text("Disk error: 62, FILE NOT FOUND.") && is_bottom_row_text(TEXT_PRESS_SPACE);
    message_clear();

    bool is_unchanged = strcmp(options.save_file_name, SAVE_TEST_FILE_NAME) == 0 && strcmp(options.player_name, "before") == 0;
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_escaped && is_missing && is_unchanged && is_kernal_out;
}

int test_restore(uint16_t i)
{
    save_test_program_screen();
    memcpy(&options_before_test, &options, sizeof(options));
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    strcpy(options.player_name, "saved");
    strcpy(options.fruit_name, "kiwi");
    options.flags = OPTION_JUMP_TO_RUN_END;
    options.inventory_style = INVENTORY_SLOW;
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    prepare_save_test_game(12345);
    copy_game_state();
    bool is_saved = save_game_with_keys("y");

    uint16_t rolls[SAVE_TEST_ROLL_COUNT];
    for (uint8_t roll = 0; roll < SAVE_TEST_ROLL_COUNT; roll++) {
        rolls[roll] = RN();
    }

    // egy másik állapot és más beállítások, és a blokkon kívül a játék vége, futás és egy üzenet
    prepare_save_test_game(999);
    strcpy(options.player_name, "other");
    strcpy(options.fruit_name, "plum");
    strcpy(options.save_file_name, "other");
    options.flags = OPTION_FOLLOW_PASSAGES;
    options.inventory_style = INVENTORY_OVERWRITE;
    win_game();
    end_game_after_save();
    kill_player(DEATH_CAUSE_ARROW);
    start_running(1, 0, false);
    message("before restore");

    bool is_restored = restore_game_with_keys("n" SAVE_TEST_FILE_NAME "\r");
    bool is_message_shown = is_message_bar_text("File name: savetest.");
    bool is_state_restored = is_game_state_copied();
    // a beállítások közül csak a két név jön a mentésből, a file a betöltött fájl neve, a többi a mostani marad
    bool are_options_restored = strcmp(options.player_name, "saved") == 0 && strcmp(options.fruit_name, "kiwi") == 0 &&
        strcmp(options.save_file_name, SAVE_TEST_FILE_NAME) == 0 && options.flags == OPTION_FOLLOW_PASSAGES &&
        options.inventory_style == INVENTORY_OVERWRITE;
    bool is_outside_state_reset = !has_game_ended_by_command() && !has_player_won() && !has_player_saved() && !is_player_dead() &&
        !is_running();
    message_clear();
    repeat_last_message();
    is_outside_state_reset = is_outside_state_reset && is_message_bar_text("File name: savetest.");
    bool are_rolls_same = true;
    for (uint8_t roll = 0; roll < SAVE_TEST_ROLL_COUNT; roll++) {
        if (RN() != rolls[roll]) {
            are_rolls_same = false;
        }
    }
    // az első parancs előtt a törlés eredménye: a parancs leütése megmarad, és a második hívás már nem vár
    set_test_keys("x");
    bool is_restore_finished = finish_restore() && !has_game_ended_by_command() && read_key() == 'x' && finish_restore();
    set_test_keys(NULL);
    bool is_deleted = is_test_file_missing(SAVE_TEST_FILE_NAME);
    bool is_platform_running = is_platform_running_after_disk();
    message_clear();

    reset_game_state(0);
    init_player();
    memcpy(&options, &options_before_test, sizeof(options));
    restore_test_program_screen();
    return is_saved && is_restored && is_message_shown && is_state_restored && are_options_restored && is_outside_state_reset &&
        are_rolls_same &&
        is_restore_finished && is_deleted && is_platform_running;
}

int test_restore_out_of_date(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    strcpy(options.player_name, "saved");
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    prepare_save_test_game(2);
    uint16_t size = save_game_with_keys("y") ? read_test_file() : 0;
    bool is_prepared = size != 0;
    strcpy(options.player_name, "kept");

    // egy bájt a fájl közepén
    file_copy[size / 2] ^= 0x01;
    is_prepared = write_test_file(size) && is_prepared;
    bool is_changed_refused = !restore_game_with_keys("y ") && is_message_bar_text("Sorry, saved game is out of date.") &&
        are_test_keys_used && is_bottom_row_text(TEXT_PRESS_SPACE);
    message_clear();

    // a fájl fele
    file_copy[size / 2] ^= 0x01;
    is_prepared = write_test_file(size / 2) && is_prepared;
    bool is_short_refused = !restore_game_with_keys("y ") && is_message_bar_text("Sorry, saved game is out of date.") &&
        are_test_keys_used && is_bottom_row_text(TEXT_PRESS_SPACE);
    message_clear();

    bool is_kept = strcmp(options.player_name, "kept") == 0 && !is_test_file_missing(SAVE_TEST_FILE_NAME);
    bool is_deleted = delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_prepared && is_changed_refused && is_short_refused && is_kept && is_deleted;
}

int test_restore_dead_player(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    prepare_save_test_game(3);
    game.player.hit_points = 0;
    bool is_saved = save_game_with_keys("y");

    bool is_refused = !restore_game_with_keys("y ") && is_message_bar_text("\"He's dead, Jim\".") &&
        are_test_keys_used && is_bottom_row_text(TEXT_PRESS_SPACE);
    message_clear();
    bool is_deleted = is_test_file_missing(SAVE_TEST_FILE_NAME);

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_saved && is_refused && is_deleted;
}

int test_restore_delete_failed(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    delete_file(SAVE_TEST_FILE_NAME, options.disk_device);

    prepare_save_test_game(5);
    bool is_saved = save_game_with_keys("y");
    bool is_restored = restore_game_with_keys("y");

    // a hibás törlés: a betöltés függő törlését egy hiányzó egységen kezdett törlés váltja fel (a függő előbb befejeződik); utána az
    // első parancs leütése, és a hiba után a szóköz
    start_deleting_file(SAVE_TEST_FILE_NAME, SAVE_TEST_ABSENT_DEVICE);
    clear_bottom_row();
    set_test_keys("x ");
    bool is_refused = !finish_restore() && has_player_saved() && has_game_ended_by_command() &&
        is_message_bar_text("File name: savetest. Disk error: device not present.") && read_key() == 0 &&
        is_bottom_row_text(TEXT_PRESS_SPACE);
    set_test_keys(NULL);
    message_clear();
    bool is_finished = finish_restore();
    bool is_platform_running = is_platform_running_after_disk();

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_saved && is_restored && is_refused && is_finished && is_platform_running;
}

int test_restore_device_not_present(uint16_t i)
{
    save_test_program_screen();
    strcpy(options.save_file_name, SAVE_TEST_FILE_NAME);
    strcpy(options.player_name, "kept");
    uint8_t device = options.disk_device;
    options.disk_device = SAVE_TEST_ABSENT_DEVICE;

    bool is_refused = !restore_game_with_keys("y ") && is_message_bar_text("Disk error: device not present.") &&
        are_test_keys_used && is_bottom_row_text(TEXT_PRESS_SPACE);
    message_clear();
    bool is_unchanged = strcmp(options.player_name, "kept") == 0 && strcmp(options.save_file_name, SAVE_TEST_FILE_NAME) == 0 &&
        options.disk_device == SAVE_TEST_ABSENT_DEVICE;
    bool is_platform_running = is_platform_running_after_disk();

    options.disk_device = device;
    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_refused && is_unchanged && is_platform_running;
}


// a beállításfájl (options_file.c)
#define OPTIONS_TEST_FILE_NAME  "rogue.cfg"
#define OPTIONS_TEST_FILE_SIZE  (1 + sizeof(options))
#define OPTIONS_TEST_MENU_ROW   "Jump to end of run: True"     // a menü első sora a kérdés előtt: a kérdés nem törli

static struct Options options_copy;

// próbaértékek, a név a megadott; a device a játék egysége, mert a beolvasás csak 8..11-et fogad el
static void set_test_options(const char *name)
{
    options.flags = OPTION_JUMP_TO_RUN_END | OPTION_FOLLOW_PASSAGES;
    options.inventory_style = INVENTORY_OVERWRITE;
    strcpy(options.player_name, name);
    strcpy(options.fruit_name, "mango");
    strcpy(options.save_file_name, "cfgtest");
    options.disk_device = get_game_device();
}

static bool are_options_copied(void)
{
    const uint8_t *actual = (const uint8_t *)&options;
    const uint8_t *expected = (const uint8_t *)&options_copy;
    for (uint8_t position = 0; position < sizeof(options); position++) {
        if (actual[position] != expected[position]) return false;
    }
    return true;
}

// a kérdés a menü alatt: a menü első sora a 0. sorban (az üzenetsáv sorában), a 24. sor üres
static void ask_to_save_options_file_with_keys(const char *keys)
{
    screen_clear();
    set_screen_cursor(0, MESSAGE_ROW);
    put_text(OPTIONS_TEST_MENU_ROW);
    set_test_keys(keys);
    ask_to_save_options_file();
    set_test_keys(NULL);
}

int test_options_file(uint16_t i)
{
    save_test_program_screen();
    memcpy(&options_before_test, &options, sizeof(options));

    // rossz billentyű után `y`: mentés; a menü sora marad, a 24. sorban „saving...”, és a beolvasás visszahozza a mentett
    // beállításokat
    set_test_options("first");
    memcpy(&options_copy, &options, sizeof(options));
    ask_to_save_options_file_with_keys("xy");
    bool ok = is_screen_row(MESSAGE_ROW, OPTIONS_TEST_MENU_ROW) && is_bottom_row_text("saving...");
    set_test_options("changed");
    options.flags = 0;
    load_options_file();
    ok = are_options_copied() && ok;

    // `n`-re és ESC-re nincs mentés, a kérdés a 24. sorban marad, a nagybetű is jó
    strcpy(options.player_name, "second");
    ask_to_save_options_file_with_keys("N");
    ok = is_screen_row(MESSAGE_ROW, OPTIONS_TEST_MENU_ROW) && is_bottom_row_text("save options to disk?") && ok;
    ask_to_save_options_file_with_keys("\x1b");
    ok = is_bottom_row_text("save options to disk?") && ok;
    load_options_file();
    ok = are_options_copied() && ok;
    ok = is_platform_running_after_disk() && ok;

    delete_file(OPTIONS_TEST_FILE_NAME, get_game_device());
    memcpy(&options, &options_before_test, sizeof(options));
    restore_test_program_screen();
    return ok;
}

// a file_copy első size bájtja a beállításfájl helyére
static void write_options_test_file(uint16_t size)
{
    delete_file(OPTIONS_TEST_FILE_NAME, get_game_device());
    open_sequential_file_for_writing(OPTIONS_TEST_FILE_NAME, get_game_device());
    write_file((const char *)file_copy, size);
    close_sequential_file();
}

int test_options_file_invalid(uint16_t i)
{
    memcpy(&options_before_test, &options, sizeof(options));

    // hibátlan fájl a próbaértékekkel, a 0. eset ezt olvassa be, a többi elrontja
    set_test_options("valid");
    file_copy[0] = OPTIONS_FILE_FORMAT_VERSION;
    memcpy(file_copy + 1, &options, sizeof(options));
    struct Options *file_options = (struct Options *)(file_copy + 1);
    uint16_t size = OPTIONS_TEST_FILE_SIZE;
    switch (i) {
        case 1:
            file_copy[0]++;
            break;
        case 2:
            size--;
            break;
        case 3:
            file_copy[size] = 0;
            size++;
            break;
        case 4:
            memset(file_options->player_name, 'a', PLAYER_NAME_SIZE);
            break;
        case 5:
            file_options->inventory_style = INVENTORY_STYLE_COUNT;
            break;
        case 6:
            file_options->disk_device = FIRST_DISK_DEVICE - 1;
            break;
    }
    if (i == OPTIONS_FILE_INVALID_CASE_COUNT - 1) {
        delete_file(OPTIONS_TEST_FILE_NAME, get_game_device());
    } else {
        write_options_test_file(size);
    }

    set_test_options("kept");
    load_options_file();
    bool ok = i == 0 ? strcmp(options.player_name, "valid") == 0 : strcmp(options.player_name, "kept") == 0;

    delete_file(OPTIONS_TEST_FILE_NAME, get_game_device());
    memcpy(&options, &options_before_test, sizeof(options));
    return ok;
}

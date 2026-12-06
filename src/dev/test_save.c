#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <c64/memmap.h>

#include "../platform/disk.h"
#include "../platform/key.h"
#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../message.h"
#include "../player.h"
#include "../save.h"
#include "../state.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

#define SAVE_TEST_FILE_NAME     "savetest"
#define SAVE_TEST_TYPED_KEYS    "N\rsa:v*e,t?e=s@t\r"  // „n”, üres név, majd a név a tiltott jelekkel: ezek nem kerülnek bele
#define SAVE_TEST_HEADER_SIZE   11
#define SAVE_TEST_CHUNK_SIZE    64
#define SAVE_TEST_ABSENT_DEVICE 9

// a 10.7 szerint, a játék kódjától függetlenül
static const char save_test_obscuring_key[] = "rogue 5.4.4 c64";

static void fill_save_test_state(uint8_t seed)
{
    uint8_t *bytes = (uint8_t *)&game;
    for (uint16_t position = 0; position < sizeof(game); position++) {
        bytes[position] = (uint8_t)(position * 7) + seed;
    }
}

// a set_test_keys leütéseivel; igaz, ha a mentés sikerült
static bool save_game_with_keys(const char *keys)
{
    init_player();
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

// a visszafejtés és az összeg állása (10.7) a beállításblokk és a játékállapot-blokk között is folytatódik
static uint16_t checked_sum;
static uint8_t checked_previous_byte;
static uint8_t checked_key_position;
static char check_buffer[SAVE_TEST_CHUNK_SIZE];

// a nyitott mentésfájl következő size bájtja visszafejtve éppen az expected bájtjai; közben az összeghez adódnak
// a két blokk külön hívással, mert egy közös, a helytől függő kifejezéssel (pozíció < sizeof(options) ? options : game) az Oscar64
// hibás kódot fordított: a beállításblokk ágát elhagyta
static bool is_obscured_block_in_file(const uint8_t *expected, uint16_t size)
{
    bool ok = true;
    while (size > 0) {
        uint8_t count = size < SAVE_TEST_CHUNK_SIZE ? size : SAVE_TEST_CHUNK_SIZE;
        if (read_file(check_buffer, count) != count) return false;
        for (uint8_t index = 0; index < count; index++) {
            uint8_t byte = (uint8_t)check_buffer[index] ^ (uint8_t)save_test_obscuring_key[checked_key_position] ^ checked_previous_byte;
            checked_previous_byte = check_buffer[index];
            checked_key_position++;
            if (checked_key_position == sizeof(save_test_obscuring_key) - 1) {
                checked_key_position = 0;
            }
            if (byte != expected[index]) {
                ok = false;
            }
            checked_sum += byte;
        }
        expected += count;
        size -= count;
    }
    return ok;
}

// a mentésfájl a 10.7 szerint: az azonosító, a formátumverzió és a hossz; visszafejtve éppen a beállításblokk és a játékállapot-blokk
// bájtjai; az összeg; utána a fájl vége
static bool is_save_file_valid(const char *name)
{
    static const uint8_t expected_header[SAVE_TEST_HEADER_SIZE] = {
        'R', 'O', 'G', 'U', 'E', '6', '4', 0, SAVE_FORMAT_VERSION,
        (uint8_t)(sizeof(options) + sizeof(game)), (uint8_t)((sizeof(options) + sizeof(game)) >> 8)
    };

    // bájtonként, mert a memcmp-pel itt az Oscar64 hibás kódot fordított: az egyező azonosító után az egész feltétel hamis lett
    bool ok = open_sequential_file_for_reading(name, options.disk_device);
    ok = ok && read_file(check_buffer, SAVE_TEST_HEADER_SIZE) == SAVE_TEST_HEADER_SIZE;
    for (uint8_t position = 0; position < SAVE_TEST_HEADER_SIZE; position++) {
        if ((uint8_t)check_buffer[position] != expected_header[position]) {
            ok = false;
        }
    }

    checked_sum = 0;
    checked_previous_byte = 0;
    checked_key_position = 0;
    ok = ok && is_obscured_block_in_file((const uint8_t *)&options, sizeof(options));
    ok = ok && is_obscured_block_in_file((const uint8_t *)&game, sizeof(game));

    ok = ok && read_file(check_buffer, 2) == 2 && is_file_end_reached() && (uint8_t)check_buffer[0] == (uint8_t)checked_sum &&
        (uint8_t)check_buffer[1] == (uint8_t)(checked_sum >> 8);
    return close_sequential_file() && ok;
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
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    bool is_valid = is_save_file_valid(SAVE_TEST_FILE_NAME);

    reset_game_state(0);
    init_player();
    restore_test_program_screen();
    return is_saved && is_named && is_status_cleared && is_kernal_out && is_valid;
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

    bool is_overwritten = save_game_with_keys("YY") && is_save_file_valid(SAVE_TEST_FILE_NAME);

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

    bool is_refused = !save_game_with_keys("y") && is_message_bar_text("Disk error: device not present.");
    message_clear();
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    uint8_t frame = frame_count;
    wait_for_next_frame();

    options.disk_device = device;
    restore_test_program_screen();
    return is_refused && is_kernal_out && frame_count != frame;
}

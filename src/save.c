#include "save.h"

#ifdef HAS_SAVE_AND_RESTORE

#include <stddef.h>
#include <string.h>

#include "platform/disk.h"
#include "platform/key.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "explore.h"
#include "game.h"
#include "input.h"
#include "message.h"
#include "monsters.h"
#include "player.h"
#include "status.h"
#include "text_list.h"
#include "texts.h"
#include "view.h"

#define SAVE_FILE_ID              "ROGUE64"     // a mentésfájl eleje, a lezáró nullával együtt (10.7)
#define OBSCURING_KEY_LENGTH      (sizeof(obscuring_key) - 1)
#define WRITE_CHUNK_SIZE          64            // ennyi bájt egy write_file-lal: bájtonként a kimenet kiválasztása lassú volna
#define DISK_STATUS_LENGTH_MAX    15            // a „saving...”, „restoring...” állapotjelzés legfeljebb ennyi karakter

struct SaveFileHeader {
    char     id[sizeof(SAVE_FILE_ID)];
    uint8_t  format_version;                    // SAVE_FORMAT_VERSION
    uint16_t data_size;                         // a beállításblokk és a játékállapot-blokk együtt, alacsony bájt előbb
};

// a mentésfájl fejléce, ahogy ez a verzió írja, és ahogy a betöltés elvárja
static const struct SaveFileHeader header = { SAVE_FILE_ID, SAVE_FORMAT_VERSION, sizeof(options) + sizeof(game) };

// az elrejtés kulcsa (10.7); a fő régióban, mert az írás és az olvasás alatt a KERNAL be van lapozva, így a texts szakasz nem
// olvasható
static const char obscuring_key[] = "rogue 5.4.4 c64";

// a buffers szakaszban ($C400-$C7FF, platform.c)
#pragma bss(buffers)
static char write_chunk[WRITE_CHUNK_SIZE];
// a betöltött beállításblokk; csak sikeres betöltés után kerül az options helyére, így hibánál a beállítások nem változnak
static struct Options restored_options;
#pragma bss(bss)

// az elrejtés és az összeg (10.7: az elrejtett bájtokból, így bármely egy bájt megváltozása megváltoztatja) állása a beállításblokk
// és a játékállapot-blokk között is folytatódik
static uint16_t checksum;
static uint8_t previous_obscured_byte;
static uint8_t key_position;

// a kérdés, amíg `y`, `n` (a nagybetű is jó) vagy ESC nem jön; más leütésre „please answer Y or N”, és újra a kérdés; a válasz
// kisbetűvel vagy KEY_ESCAPE; utána a sáv üres
static uint8_t ask_yes_or_no(const char *question, const char *first_text)
{
    while (true) {
        message_prompt_format(question, first_text);
        uint8_t code = wait_for_key_and_clear_message();
        if (code == 'Y' || code == 'N') {
            code += 'a' - 'A';
        }
        if (code == 'y' || code == 'n' || code == KEY_ESCAPE) return code;
        message(text_please_answer_y_or_n);
    }
}

static void report_disk_error(void)
{
    message_format(text_disk_error, get_disk_error_text(), NULL, 0);
}

// a szöveg a show_disk_status-nak a fő régióba másolva, mert a ROM-ok alatti szövegek a lemezművelet alatt nem olvashatók
static void show_disk_status_text(const char *text)
{
    char status[DISK_STATUS_LENGTH_MAX + 1];
    copy_text(status, text, DISK_STATUS_LENGTH_MAX);
    show_disk_status(status);
}

// a mentés és a betöltés első kérdése (4.2.5): `y`-ra a file opció neve, `n`-re a bekért név (üresre újra a bekérés); üres file
// opciónál rögtön a bekérés; hamis ESC-re
static bool ask_save_file_name(const char *question, char *name)
{
    uint8_t answer = 'n';
    if (options.save_file_name[0] != 0) {
        answer = ask_yes_or_no(question, options.save_file_name);
    }
    if (answer == KEY_ESCAPE) return false;

    if (answer == 'y') {
        strcpy(name, options.save_file_name);
        return true;
    }
    do {
        if (!ask_file_name(name)) return false;
    } while (name[0] == 0);
    return true;
}

// a mentésfájl nevének kiválasztása a kérdésekkel (4.2.5): a létező fájl felülírásra törlődik, és a név a file opcióba kerül; hamis,
// ha a mentés elmarad (ESC, vagy lemezhiba, amelynek üzenete ekkor kiíródott)
static bool choose_save_file(void)
{
    char name[SAVE_FILE_NAME_SIZE];

    while (true) {
        if (!ask_save_file_name(text_save_file, name)) return false;

        // a hiányzó fájl (62) nem hiba
        bool does_exist = open_sequential_file_for_reading(name, options.disk_device);
        close_sequential_file();
        if (!does_exist && !is_file_not_found()) {
            report_disk_error();
            return false;
        }

        if (does_exist) {
            uint8_t answer = ask_yes_or_no(text_file_exists, NULL);
            if (answer == KEY_ESCAPE) return false;
            if (answer == 'n') continue;
            if (!delete_file(name, options.disk_device)) {
                report_disk_error();
                return false;
            }
        }

        strcpy(options.save_file_name, name);
        return true;
    }
}

static void start_obscuring(void)
{
    checksum = 0;
    previous_obscured_byte = 0;
    key_position = 0;
}

// a kulcs következő bájtja (10.7: key[i mod hossz])
static uint8_t get_next_key_byte(void)
{
    uint8_t key_byte = obscuring_key[key_position];
    key_position++;
    if (key_position == OBSCURING_KEY_LENGTH) {
        key_position = 0;
    }
    return key_byte;
}

// elrejtve (10.7: c[i] = b[i] XOR key[i mod hossz] XOR c[i - 1]) a nyitott fájlba, az elrejtett bájtok közben az összeghez adva
static void write_obscured(const char *data, uint16_t size)
{
    while (size > 0) {
        uint8_t count = size < WRITE_CHUNK_SIZE ? size : WRITE_CHUNK_SIZE;
        for (uint8_t position = 0; position < count; position++) {
            previous_obscured_byte ^= data[position] ^ get_next_key_byte();
            write_chunk[position] = previous_obscured_byte;
            checksum += previous_obscured_byte;
        }
        write_file(write_chunk, count);
        data += count;
        size -= count;
    }
}

// a nyitott fájl következő size bájtja visszafejtve (b[i] = c[i] XOR key[i mod hossz] XOR c[i - 1]) a data helyére, az elrejtett
// bájtok közben az összeghez adva; igaz, ha mind beolvasódott
static bool read_obscured(char *data, uint16_t size)
{
    if (read_file(data, size) != size) return false;

    for (uint16_t position = 0; position < size; position++) {
        uint8_t obscured_byte = data[position];
        data[position] = obscured_byte ^ get_next_key_byte() ^ previous_obscured_byte;
        previous_obscured_byte = obscured_byte;
        checksum += obscured_byte;
    }
    return true;
}

void save_game(void)
{
    if (!choose_save_file()) return;

    show_disk_status_text(text_saving);
    start_obscuring();

    // a megnyitás és az írás hibája a lezáráskor derül ki; hiba után a write_file nem ír
    bool is_opened = open_sequential_file_for_writing(options.save_file_name, options.disk_device);
    write_file((const char *)&header, sizeof(header));
    write_obscured((const char *)&options, sizeof(options));
    write_obscured((const char *)&game, sizeof(game));
    write_file((const char *)&checksum, sizeof(checksum));
    bool is_saved = close_sequential_file();
    show_disk_status("");

    if (!is_saved) {
        report_disk_error();
        // a félig írt fájl ne maradjon a lemezen; ha a megnyitás nem sikerült, nincs mit törölni
        if (is_opened) {
            delete_file(options.save_file_name, options.disk_device);
        }
        return;
    }

    end_game_after_save();
}

// a nyitott mentésfájl a 10.7 szerint: a fejléc ennek a verziónak a fejléce, utána a két blokk (a beállításblokk a
// restored_options-be, a játékállapot-blokk a helyére), az összeg egyezik, és a fájl véget ér
static bool read_save_file(void)
{
    struct SaveFileHeader read_header;
    if (read_file((char *)&read_header, sizeof(read_header)) != sizeof(read_header)) return false;

    // bájtonként, mert a memcmp egy feltételben az Oscar64-gyel hibás kódot adott (README, Oscar64-hibák)
    const uint8_t *expected = (const uint8_t *)&header;
    const uint8_t *actual = (const uint8_t *)&read_header;
    for (uint8_t position = 0; position < sizeof(header); position++) {
        if (actual[position] != expected[position]) return false;
    }

    start_obscuring();
    if (!read_obscured((char *)&restored_options, sizeof(restored_options))) return false;
    if (!read_obscured((char *)&game, sizeof(game))) return false;

    uint16_t read_checksum;
    if (read_file((char *)&read_checksum, sizeof(read_checksum)) != sizeof(read_checksum)) return false;
    return read_checksum == checksum && is_file_end_reached();
}

// a betöltés hibája után az üzenet a sávban marad, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár, mert utána a címképernyő jön;
// a --More-- nem jó, mert az a státuszsort is kirajzolná, a játékállapot-blokk pedig érvénytelen lehet; a felirat utána törlődik,
// mert a title újratöltése alatt nem vár
static bool stop_restore_after_error(void)
{
    wait_for_space_on_bottom_row();
    set_screen_cursor(0, SCREEN_HEIGHT - 1);
    clear_to_row_end();
    return false;
}

bool restore_game(void)
{
    char name[SAVE_FILE_NAME_SIZE];
    if (!ask_save_file_name(text_restore_file, name)) return false;

    show_disk_status_text(text_restoring);
    bool is_opened = open_sequential_file_for_reading(name, options.disk_device);
    bool is_valid = is_opened && read_save_file();
    bool is_read = close_sequential_file();
    show_disk_status("");

    // a lemezhiba (pl. a hiányzó fájl) előbb, mert utána a beolvasott rész sem érvényes
    if (!is_read) {
        report_disk_error();
        return stop_restore_after_error();
    }
    if (!is_valid) {
        message(text_saved_game_out_of_date);
        return stop_restore_after_error();
    }

    // a lemezegység a mostani marad: a fájl erről töltődött be, és erről törlődik
    restored_options.disk_device = options.disk_device;
    options = restored_options;
    strcpy(options.save_file_name, name);
    rebuild_monster_tile_flags();

    // a „halott”-ellenőrzés előtt, mint az eredetiben; ha nem törölhető, a betöltés elmarad, mint az eredetiben
    if (!delete_file(name, options.disk_device)) {
        report_disk_error();
        return stop_restore_after_error();
    }
    if (game.player.hit_points <= 0) {
        message(text_hes_dead_jim);
        return stop_restore_after_error();
    }

    // a játékállapot-blokkon kívüli állapot új
    clear_game_end();
    reset_command_state();
    clear_last_message();

    screen_clear();
    message_clear();
    center_view_window(game.player.x);
    draw_status();
    forget_previous_position();
    message_format(text_restored_file_name, name, NULL, 0);
    return true;
}

#endif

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
#define DISK_CHUNK_SIZE           64            // ennyi bájt egy write_file-lal, illetve read_file-lal: bájtonként a csatorna kiválasztása lassú volna
#define DISK_STATUS_LENGTH_MAX    15            // a „saving...”, „restoring...” állapotjelzés legfeljebb ennyi karakter

// a beállítások közül a mentésbe csak a karakterhez tartozó két név kerül (4.2.5), egy blokkban, a player_name elejétől
#define SAVED_NAMES_SIZE          (PLAYER_NAME_SIZE + FRUIT_NAME_SIZE)
static_assert(offsetof(struct Options, fruit_name) == offsetof(struct Options, player_name) + PLAYER_NAME_SIZE,
              "a mentett két név nem áll egymás után az Options-ben");

struct SaveFileHeader {
    char     id[sizeof(SAVE_FILE_ID)];
    uint8_t  format_version;                    // SAVE_FORMAT_VERSION
    uint16_t data_size;                         // a két blokk együtt, kibontva, alacsony bájt előbb
};

// a mentésfájl fejléce, ahogy ez a verzió írja, és ahogy a betöltés elvárja
static const struct SaveFileHeader header = { SAVE_FILE_ID, SAVE_FORMAT_VERSION, SAVED_NAMES_SIZE + sizeof(game) };

// az elrejtés kulcsa (10.7); a fő régióban, mert az írás és az olvasás alatt a KERNAL be van lapozva, így a texts szakasz nem
// olvasható
static const char obscuring_key[] = "rogue 5.4.4 c64";

// a buffers szakaszban ($C400-$C7FF, platform.c)
#pragma bss(buffers)
static char disk_chunk[DISK_CHUNK_SIZE];
// a betöltött két név; csak sikeres betöltés után kerül az options-be, így hibánál a beállítások nem változnak
static char restored_names[SAVED_NAMES_SIZE];
#pragma bss(bss)

// az elrejtés és az összeg (10.7: az elrejtett bájtokból, így bármely egy bájt megváltozása megváltoztatja) állása a blokkok között
// is folytatódik
static uint16_t checksum;
static uint8_t previous_obscured_byte;
static uint8_t key_position;
static uint8_t chunk_position;                  // írásnál a disk_chunk foglalt bájtjainak száma, olvasásnál a következő bájt helye
static uint8_t chunk_size;                      // olvasásnál a disk_chunk-ba utoljára beolvasott bájtok száma
static bool is_file_short;                      // olvasásnál a fájl a vártnál korábban ért véget, vagy hiba volt
static bool is_restore_unfinished;              // a betöltés után a mentésfájl törlésének eredménye még nincs kiolvasva

static void report_disk_error(void)
{
    message_format(text_disk_error, get_disk_error_text(), NULL, 0);
}

// a szöveg a show_disk_status-nak a fő régióba másolva, mert a ROM-ok alatti szövegek a lemezművelet alatt nem olvashatók
static void show_disk_status_text(uint8_t row, const char *text)
{
    char status[DISK_STATUS_LENGTH_MAX + 1];
    copy_text(status, text, DISK_STATUS_LENGTH_MAX);
    show_disk_status(row, status);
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
    chunk_position = 0;
    chunk_size = 0;
    is_file_short = false;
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

// elrejtve (10.7: c[i] = b[i] XOR key[i mod hossz] XOR c[i - 1]) a disk_chunk-ba, közben az összeghez adva; a megtelt disk_chunk a
// nyitott fájlba íródik, a maradékát a mentés írja ki
static void write_obscured_byte(uint8_t byte)
{
    previous_obscured_byte ^= byte ^ get_next_key_byte();
    disk_chunk[chunk_position] = previous_obscured_byte;
    checksum += previous_obscured_byte;
    chunk_position++;
    if (chunk_position == DISK_CHUNK_SIZE) {
        write_file(disk_chunk, DISK_CHUNK_SIZE);
        chunk_position = 0;
    }
}

// futáshossz-kódolással (10.7): egyforma bájtok futásából legfeljebb 2 + UINT8_MAX egy darabban; az egy bájtos futás maga a bájt,
// a hosszabb kétszer a bájt, utána a további egyforma bájtok száma; a futás nem nyúlik át a blokk végén
static void write_packed(const uint8_t *data, uint16_t size)
{
    const uint8_t *end = data + size;
    while (data != end) {
        uint8_t value = *data;
        data++;
        write_obscured_byte(value);
        if (data != end && *data == value) {
            data++;
            write_obscured_byte(value);
            uint8_t count = 0;
            while (data != end && *data == value && count != UINT8_MAX) {
                data++;
                count++;
            }
            write_obscured_byte(count);
        }
    }
}

// a nyitott fájl következő bájtja a disk_chunk-on át, amely darabonként töltődik; ha a fájl véget ért, vagy hiba volt, 0, és az
// is_file_short igaz
static uint8_t read_file_byte(void)
{
    if (chunk_position == chunk_size) {
        chunk_size = read_file(disk_chunk, DISK_CHUNK_SIZE);
        chunk_position = 0;
        if (chunk_size == 0) {
            is_file_short = true;
            return 0;
        }
    }
    uint8_t byte = disk_chunk[chunk_position];
    chunk_position++;
    return byte;
}

// a nyitott fájl következő bájtja visszafejtve (b[i] = c[i] XOR key[i mod hossz] XOR c[i - 1]), az elrejtett bájt közben az
// összeghez adva
static uint8_t read_obscured_byte(void)
{
    uint8_t obscured_byte = read_file_byte();
    uint8_t byte = obscured_byte ^ get_next_key_byte() ^ previous_obscured_byte;
    previous_obscured_byte = obscured_byte;
    checksum += obscured_byte;
    return byte;
}

// a write_packed kódolásának kibontása a data size bájtjába: ha egy futás első bájtja után ugyanaz a bájt jön, utána a további
// egyforma bájtok száma; hamis, ha a fájl rövidebb, vagy egy futás túlnyúlna a blokkon
static bool read_packed(uint8_t *data, uint16_t size)
{
    const uint8_t *end = data + size;
    bool is_run_started = false;                // az előző bájt egy futás első bájtja volt
    uint8_t run_value = 0;
    while (data != end) {
        uint8_t value = read_obscured_byte();
        *data = value;
        data++;
        if (is_run_started && value == run_value) {
            uint8_t count = read_obscured_byte();
            while (count > 0) {
                if (data == end) return false;
                *data = value;
                data++;
                count--;
            }
            is_run_started = false;
        } else {
            is_run_started = true;
            run_value = value;
        }
    }
    return !is_file_short;
}

void save_game(void)
{
    if (!choose_save_file()) return;

    show_disk_status_text(DISK_STATUS_TOP_ROW, text_saving);
    start_obscuring();

    // a megnyitás és az írás hibája a lezáráskor derül ki; hiba után a write_file nem ír
    bool is_opened = open_sequential_file_for_writing(options.save_file_name, options.disk_device);
    write_file((const char *)&header, sizeof(header));
    write_packed((const uint8_t *)options.player_name, SAVED_NAMES_SIZE);
    write_packed((const uint8_t *)&game, sizeof(game));
    write_file(disk_chunk, chunk_position);
    write_file((const char *)&checksum, sizeof(checksum));
    bool is_saved = close_sequential_file();
    show_disk_status(DISK_STATUS_TOP_ROW, "");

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

// a nyitott mentésfájl a 10.7 szerint: a fejléc ennek a verziónak a fejléce, utána a két blokk kibontva (a két név a
// restored_names-be, a játékállapot-blokk a helyére), az összeg egyezik, és a fájl véget ér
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
    if (!read_packed((uint8_t *)restored_names, SAVED_NAMES_SIZE)) return false;
    if (!read_packed((uint8_t *)&game, sizeof(game))) return false;

    // az összeg a disk_chunk-ban is lehet már
    uint16_t read_checksum = read_file_byte();
    read_checksum |= (uint16_t)read_file_byte() << 8;
    if (is_file_short || read_checksum != checksum) return false;
    return chunk_position == chunk_size && is_file_end_reached();
}

// a betöltés hibája után az üzenet a sávban marad, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár, mert utána a címképernyő jön;
// a --More-- nem jó, mert az a státuszsort is kirajzolná, a játékállapot-blokk pedig érvénytelen lehet
static bool stop_restore_after_error(void)
{
    wait_for_space_on_bottom_row();
    return false;
}

bool restore_game(void)
{
    char name[SAVE_FILE_NAME_SIZE];
    if (!ask_save_file_name(text_restore_file, name)) return false;

    // a felirat utána is marad: a hibát jelző TEXT_PRESS_SPACE, illetve a játék képernyője váltja fel
    show_disk_status_text(DISK_STATUS_BOTTOM_ROW, text_restoring);
    bool is_opened = open_sequential_file_for_reading(name, options.disk_device);
    bool is_valid = is_opened && read_save_file();
    bool is_read = close_sequential_file();

    // a lemezhiba (pl. a hiányzó fájl) előbb, mert utána a beolvasott rész sem érvényes
    if (!is_read) {
        report_disk_error();
        return stop_restore_after_error();
    }
    if (!is_valid) {
        message(text_saved_game_out_of_date);
        return stop_restore_after_error();
    }

    // a többi beállítás a mostani marad (4.2.5)
    memcpy(options.player_name, restored_names, SAVED_NAMES_SIZE);
    strcpy(options.save_file_name, name);
    rebuild_monster_tile_flags();

    // a „halott”-ellenőrzés előtt, mint az eredetiben; ha nem törölhető, a betöltés elmarad, mint az eredetiben; a meghajtó a
    // háttérben töröl, az eredménye halott játékosnál itt, egyébként az első parancs előtt (finish_restore) derül ki
    start_deleting_file(name, options.disk_device);
    if (game.player.hit_points <= 0) {
        if (finish_deleting_file()) {
            message(text_hes_dead_jim);
        } else {
            report_disk_error();
        }
        return stop_restore_after_error();
    }
    is_restore_unfinished = true;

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

bool finish_restore(void)
{
    if (!is_restore_unfinished) return true;
    is_restore_unfinished = false;

    // addig a meghajtó a háttérben töröl; a leütés a parancsé marad
    wait_for_key_press();
    if (finish_deleting_file()) return true;

    // a parancs leütése ne vegye el a szóközt
    flush_key_buffer();
    report_disk_error();
    stop_restore_after_error();
    end_game_after_save();
    return false;
}

#endif

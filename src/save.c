#include "save.h"

#ifdef HAS_SAVE_AND_RESTORE

#include <stddef.h>
#include <string.h>

#include "platform/disk.h"
#include "platform/key.h"
#include "platform/platform.h"
#include "input.h"
#include "message.h"
#include "player.h"
#include "texts.h"

#define SAVE_FILE_ID              "ROGUE64"     // a mentésfájl eleje, a lezáró nullával együtt (10.7)
#define OBSCURING_KEY_LENGTH      (sizeof(obscuring_key) - 1)
#define WRITE_CHUNK_SIZE          64            // ennyi bájt egy write_file-lal: bájtonként a kimenet kiválasztása lassú volna
#define DISK_STATUS_LENGTH_MAX    15            // a „saving...” állapotjelzés legfeljebb ennyi karakter

struct SaveFileHeader {
    char     id[sizeof(SAVE_FILE_ID)];
    uint8_t  format_version;                    // SAVE_FORMAT_VERSION
    uint16_t data_size;                         // a beállításblokk és a játékállapot-blokk együtt, alacsony bájt előbb
};

// az elrejtés kulcsa (10.7); a fő régióban, mert az írás alatt a KERNAL be van lapozva, így a texts szakasz nem olvasható
static const char obscuring_key[] = "rogue 5.4.4 c64";

// a buffers szakaszban ($C400-$C7FF, platform.c)
#pragma bss(buffers)
static char write_chunk[WRITE_CHUNK_SIZE];
#pragma bss(bss)

// az elrejtés és az összeg állása a beállításblokk és a játékállapot-blokk között is folytatódik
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

// a mentésfájl nevének kiválasztása a kérdésekkel (4.2.5): a létező fájl felülírásra törlődik, és a név a file opcióba kerül; hamis,
// ha a mentés elmarad (ESC, vagy lemezhiba, amelynek üzenete ekkor kiíródott)
static bool choose_save_file(void)
{
    char name[SAVE_FILE_NAME_SIZE];

    while (true) {
        uint8_t answer = 'n';
        if (options.save_file_name[0] != 0) {
            answer = ask_yes_or_no(text_save_file, options.save_file_name);
        }
        if (answer == KEY_ESCAPE) return false;

        if (answer == 'y') {
            strcpy(name, options.save_file_name);
        } else {
            do {
                if (!ask_file_name(name)) return false;
            } while (name[0] == 0);
        }

        // a hiányzó fájl (62) nem hiba
        bool does_exist = open_sequential_file_for_reading(name, options.disk_device);
        close_sequential_file();
        if (!does_exist && !is_file_not_found()) {
            report_disk_error();
            return false;
        }

        if (does_exist) {
            answer = ask_yes_or_no(text_file_exists, NULL);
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

// elrejtve (10.7: c[i] = b[i] XOR key[i mod hossz] XOR c[i - 1]) a nyitott fájlba, közben az összeghez adva
static void write_obscured(const char *data, uint16_t size)
{
    while (size > 0) {
        uint8_t count = size < WRITE_CHUNK_SIZE ? size : WRITE_CHUNK_SIZE;
        for (uint8_t position = 0; position < count; position++) {
            uint8_t byte = data[position];
            checksum += byte;
            previous_obscured_byte ^= byte ^ obscuring_key[key_position];
            write_chunk[position] = previous_obscured_byte;
            key_position++;
            if (key_position == OBSCURING_KEY_LENGTH) {
                key_position = 0;
            }
        }
        write_file(write_chunk, count);
        data += count;
        size -= count;
    }
}

void save_game(void)
{
    if (!choose_save_file()) return;

    char status[DISK_STATUS_LENGTH_MAX + 1];
    copy_text(status, text_saving, DISK_STATUS_LENGTH_MAX);
    show_disk_status(status);

    static const struct SaveFileHeader header = { SAVE_FILE_ID, SAVE_FORMAT_VERSION, sizeof(options) + sizeof(game) };
    checksum = 0;
    previous_obscured_byte = 0;
    key_position = 0;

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

#endif

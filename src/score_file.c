#include "score_file.h"

#ifdef HAS_SCORES

#include <stddef.h>

#include "platform/disk.h"
#include "platform/platform.h"
#include "platform/screen_module.h"
#include "message.h"
#include "monsters.h"
#include "player.h"
#include "texts.h"

#define SCORE_FILE_NAME  "rogue.scr"
#define SCORE_FILE_DAMAGED_TEXT  "score file is damaged"

// a fájl eleje: a formátumverzió és a bejegyzések száma
#define SCORE_FILE_HEADER_SIZE  offsetof(struct ScoreFile, entries)

// a ranglista csak a címképernyőről és a játék vége után kell, ezért a játékban a scores fájlban van (screen_module.h); a
// tesztprogramokban a fő régióban
#ifdef DEVMODE
    #define SCORE_FILE_CODE  code
    #define SCORE_FILE_DATA  data
    #define SCORE_FILE_BSS   bss
#else
    #define SCORE_FILE_CODE  scores_code
    #define SCORE_FILE_DATA  scores_data
    #define SCORE_FILE_BSS   scores_bss
#endif

#pragma code(SCORE_FILE_CODE)
#pragma data(SCORE_FILE_DATA)
#pragma bss(SCORE_FILE_BSS)

struct ScoreFile scores;

#ifdef DEVMODE
    static uint8_t write_device_override = 0;

    void set_score_file_write_device(uint8_t device)
    {
        write_device_override = device;
    }
#endif

// a bejegyzés mezői érvényesek: a név nullával lezárt, az ok és a halálok ismert
static bool is_score_entry_valid(const struct ScoreEntry *entry)
{
    bool is_name_terminated = false;
    for (uint8_t position = 0; position < PLAYER_NAME_SIZE; position++) {
        if (entry->name[position] == 0) {
            is_name_terminated = true;
        }
    }
    uint8_t cause = entry->death_cause;
    bool is_cause_known = cause < DEATH_CAUSE_COUNT || (cause >= 'A' && cause < 'A' + MONSTER_TYPE_COUNT);
    return is_name_terminated && entry->reason < SCORE_REASON_COUNT && is_cause_known;
}

// a nyitott fájl a scores-ba; igaz, ha a 10.7 szerint nem sérült
static bool read_score_entries(void)
{
    if (read_file((char *)&scores, SCORE_FILE_HEADER_SIZE) != SCORE_FILE_HEADER_SIZE) return false;
    if (scores.format_version != SCORE_FILE_FORMAT_VERSION || scores.count > SCORE_ENTRY_COUNT_MAX) return false;

    uint16_t size = scores.count * sizeof(struct ScoreEntry);
    if (read_file((char *)scores.entries, size) != size) return false;
    // mutatóval, mert a bejegyzés indexelése szorzórutint hívna
    const struct ScoreEntry *entry = scores.entries;
    for (uint8_t index = 0; index < scores.count; index++) {
        if (!is_score_entry_valid(entry)) return false;
        entry++;
    }
    return true;
}

uint8_t read_score_file(void)
{
    show_disk_status("reading scores...");
    bool is_opened = open_sequential_file_for_reading(SCORE_FILE_NAME, options.disk_device);
    bool is_valid = is_opened && read_score_entries();
    bool is_read = close_sequential_file();
    show_disk_status("");

    uint8_t result = SCORE_FILE_READ;
    // a lemezhiba előbb, mert utána a beolvasott rész sem érvényes
    if (!is_read) {
        result = is_file_not_found() ? SCORE_FILE_MISSING : SCORE_FILE_DISK_ERROR;
    } else if (!is_valid) {
        result = SCORE_FILE_DAMAGED;
    }
    if (result != SCORE_FILE_READ) {
        scores.count = 0;
    }
    // a hiányzó fájl nem hiba (10.7)
    if (result == SCORE_FILE_DISK_ERROR) {
        message_format(text_disk_error, get_disk_error_text(), NULL, 0);
    } else if (result == SCORE_FILE_DAMAGED) {
        message(SCORE_FILE_DAMAGED_TEXT);
    }
    return result;
}

bool write_score_file(void)
{
    show_disk_status("saving scores...");
    scores.format_version = SCORE_FILE_FORMAT_VERSION;

    // a felülírás előtt a régi fájl törlése (10.7); a hiányzó fájl nem hiba; a megnyitás és az írás hibája a lezáráskor derül ki
    uint8_t device = options.disk_device;
    #ifdef DEVMODE
        if (write_device_override != 0) {
            device = write_device_override;
        }
    #endif
    bool is_opened = false;
    bool is_written = delete_file(SCORE_FILE_NAME, device);
    if (is_written) {
        is_opened = open_sequential_file_for_writing(SCORE_FILE_NAME, device);
        write_file((const char *)&scores, SCORE_FILE_HEADER_SIZE + scores.count * sizeof(struct ScoreEntry));
        is_written = close_sequential_file();
    }
    // az állapotjelzés sora az üzenetsávé is, ezért az üzenet előtt törlődik
    show_disk_status("");
    if (!is_written) {
        message_format(text_disk_error, get_disk_error_text(), NULL, 0);
        // a félig írt fájl ne maradjon a lemezen
        if (is_opened) {
            delete_file(SCORE_FILE_NAME, device);
        }
    }
    return is_written;
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#endif

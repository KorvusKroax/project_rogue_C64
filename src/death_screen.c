#include "death_screen.h"

#include <stdbool.h>
#include <string.h>

#include "combat.h"
#include "message.h"
#include "num.h"
#include "player.h"
#include "state.h"
#include "texts.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"

#pragma code(death_code)
#pragma data(death_data)
#pragma bss(death_bss)

#define TOMBSTONE_TOP_ROW         4
#define TOMBSTONE_ROW_COUNT       17
#define TOMBSTONE_CENTER_COLUMN   19            // a név, az arany és a halálok e köré igazítva
#define TOMBSTONE_NAME_ROW        11            // fölötte egy, alatta két üres sor
#define TOMBSTONE_GOLD_ROW        14            // alatta egy üres sor
#define TOMBSTONE_ARTICLE_ROW     16            // a „killed by a” sora
#define TOMBSTONE_ARTICLE_COLUMN  23            // a „killed by a” névelője; magánhangzó előtt utána jön az „n”
#define TOMBSTONE_KILLER_ROW      17

#define KILLED_BY_ROW             22            // sírkő nélkül; ami nem fér el, szóhatáron a következő sorban folytatódik

#define KILLER_NAME_SIZE          MONSTER_NAME_TEXT_SIZE    // a leghosszabb szörnynév is elfér, a halálokok rövidebbek
#define GOLD_UNIT_TEXT            " Au"

#define KILLED_BY_TEXT            "Killed by "
#define KILLED_BY_ARTICLE_TEXT        "a "
#define KILLED_BY_VOWEL_ARTICLE_TEXT  "an "     // magánhangzó előtt; a hosszabbik névelő
#define KILLED_BY_GOLD_TEXT       " with "
#define KILLED_BY_GOLD_UNIT_TEXT  " gold"
#define KILLED_BY_TEXT_SIZE       (sizeof(KILLED_BY_TEXT) - 1 + sizeof(KILLED_BY_VOWEL_ARTICLE_TEXT) - 1 + KILLER_NAME_SIZE - 1 + \
                                   sizeof(KILLED_BY_GOLD_TEXT) - 1 + FORMAT_WIDTH_MAX + sizeof(KILLED_BY_GOLD_UNIT_TEXT))

static char killer_name[KILLER_NAME_SIZE];
static char text[KILLED_BY_TEXT_SIZE];          // a kiírandó sor összeállítása; a sírkő aranysora is elfér benne

#if TOMBSTONE_ARTICLE_ROW - TOMBSTONE_TOP_ROW != 12
    #error "a TOMBSTONE_ARTICLE_ROW nem a tombstone_rows „killed by a” sora"
#endif
#if TOMBSTONE_TOP_ROW + TOMBSTONE_ROW_COUNT > SCREEN_HEIGHT
    #error "a sírkő nem fér el a képernyőn"
#endif

static const char *const tombstone_rows[TOMBSTONE_ROW_COUNT] = {
    "              __________",
    "             /          \\",
    "            /    REST    \\",
    "           /      IN      \\",
    "          /     PEACE      \\",
    "         /                  \\",
    "         |                  |",
    "         |                  |",
    "         |                  |",
    "         |                  |",
    "         |                  |",
    "         |                  |",
    "         |   killed by a    |",
    "         |                  |",
    "         |                  |",
    "        *|     *  *  *      | *",
    "________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",
};

// éhhalálnál és fagyásnál nincs névelő
static bool has_article(uint8_t death_cause)
{
    return death_cause != DEATH_CAUSE_STARVATION && death_cause != DEATH_CAUSE_HYPOTHERMIA;
}

static bool is_vowel(char character)
{
    return character == 'a' || character == 'e' || character == 'i' || character == 'o' || character == 'u';
}

// a halálok neve névelő nélkül a killer_name-be
static void copy_killer_name(uint8_t death_cause)
{
    if (death_cause < DEATH_CAUSE_COUNT) {
        copy_text_from_table(killer_name, text_death_causes, death_cause, KILLER_NAME_SIZE - 1);
    } else {
        copy_text_from_table(killer_name, text_monster_names, death_cause - 'A', KILLER_NAME_SIZE - 1);
    }
}

// a source a destination végére; az új végre mutat
static char *append_text(char *destination, const char *source)
{
    while (*source) {
        *destination++ = *source++;
    }
    *destination = 0;
    return destination;
}

static void put_centered_text(uint8_t row, const char *centered_text)
{
    set_screen_cursor(TOMBSTONE_CENTER_COLUMN - (strlen(centered_text) + 1) / 2, row);
    put_text(centered_text);
}

static void draw_tombstone(uint8_t death_cause, uint32_t gold)
{
    for (uint8_t row = 0; row < TOMBSTONE_ROW_COUNT; row++) {
        set_screen_cursor(0, TOMBSTONE_TOP_ROW + row);
        put_text(tombstone_rows[row]);
    }

    put_centered_text(TOMBSTONE_NAME_ROW, options.player_name);

    append_text(text + format_int(text, gold, 0), GOLD_UNIT_TEXT);
    put_centered_text(TOMBSTONE_GOLD_ROW, text);

    copy_killer_name(death_cause);
    put_centered_text(TOMBSTONE_KILLER_ROW, killer_name);
    if (!has_article(death_cause)) {
        put_screen_character(TOMBSTONE_ARTICLE_COLUMN, TOMBSTONE_ARTICLE_ROW, ' ');
    } else if (is_vowel(killer_name[0])) {
        put_screen_character(TOMBSTONE_ARTICLE_COLUMN + 1, TOMBSTONE_ARTICLE_ROW, 'n');
    }
}

static void draw_killed_by_line(uint8_t death_cause, uint32_t gold)
{
    copy_killer_name(death_cause);

    char *end = append_text(text, KILLED_BY_TEXT);
    if (has_article(death_cause)) {
        end = append_text(end, is_vowel(killer_name[0]) ? KILLED_BY_VOWEL_ARTICLE_TEXT : KILLED_BY_ARTICLE_TEXT);
    }
    end = append_text(end, killer_name);
    end = append_text(end, KILLED_BY_GOLD_TEXT);
    append_text(end + format_int(end, gold, 0), KILLED_BY_GOLD_UNIT_TEXT);

    // a szöveg legfeljebb két sor: az első sor a sor szélességéig, szóhatáron vágva, a törés szóköze nem kerül ki
    uint8_t first_row_length = calculate_message_chars_fitting_row(text, SCREEN_WIDTH);
    char *rest = text + first_row_length;
    char rest_first_character = *rest;
    *rest = 0;
    set_screen_cursor(0, KILLED_BY_ROW);
    put_text(text);
    if (rest_first_character) {
        *rest = rest_first_character;
        if (*rest == ' ') {
            rest++;
        }
        set_screen_cursor(0, KILLED_BY_ROW + 1);
        put_text(rest);
    }
}

void show_death_screen(uint8_t death_cause, uint32_t gold)
{
    screen_clear();
    if (options.flags & OPTION_TOMBSTONE) {
        draw_tombstone(death_cause, gold);
    } else {
        draw_killed_by_line(death_cause, gold);
    }
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

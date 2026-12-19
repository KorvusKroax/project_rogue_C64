#include "death_screen.h"

#include <stdbool.h>
#include <string.h>

#include "combat.h"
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

#define TOMBSTONE_TOP_ROW         8
#define TOMBSTONE_ROW_COUNT       13
#define TOMBSTONE_CENTER_COLUMN   19            // a név, az arany és a halálok e köré igazítva
#define TOMBSTONE_NAME_ROW        14
#define TOMBSTONE_GOLD_ROW        15
#define TOMBSTONE_ARTICLE_ROW     16            // a „killed by a” sora
#define TOMBSTONE_ARTICLE_COLUMN  23            // a „killed by a” névelője; magánhangzó előtt utána jön az „n”
#define TOMBSTONE_KILLER_ROW      17

#define KILLER_NAME_SIZE          MONSTER_NAME_TEXT_SIZE    // a leghosszabb szörnynév is elfér, a halálokok rövidebbek
#define GOLD_UNIT_TEXT            " Au"

static char killer_name[KILLER_NAME_SIZE];
static char gold_text[FORMAT_WIDTH_MAX + sizeof(GOLD_UNIT_TEXT)];   // a sírkő aranysora

#if TOMBSTONE_ARTICLE_ROW - TOMBSTONE_TOP_ROW != 8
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

    append_text(gold_text + format_int(gold_text, gold, 0), GOLD_UNIT_TEXT);
    put_centered_text(TOMBSTONE_GOLD_ROW, gold_text);

    copy_killer_name(death_cause);
    put_centered_text(TOMBSTONE_KILLER_ROW, killer_name);
    if (!has_article(death_cause)) {
        put_screen_character(TOMBSTONE_ARTICLE_COLUMN, TOMBSTONE_ARTICLE_ROW, ' ');
    } else if (is_vowel(killer_name[0])) {
        put_screen_character(TOMBSTONE_ARTICLE_COLUMN + 1, TOMBSTONE_ARTICLE_ROW, 'n');
    }
}

void show_death_screen(uint8_t death_cause, uint32_t gold)
{
    screen_clear();
    draw_tombstone(death_cause, gold);
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

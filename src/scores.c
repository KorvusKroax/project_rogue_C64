#include "scores.h"

#ifdef HAS_SCORES

#include <stdbool.h>
#include <string.h>

#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "combat.h"
#include "game.h"
#include "message.h"
#include "num.h"
#include "player.h"
#include "text_list.h"
#include "texts.h"

// a ranglista csak a címképernyőről és a játék vége után kell, ezért a játékban a scores fájlban van (screen_module.h); a
// tesztprogramokban a fő régióban
#ifdef DEVMODE
    #define SCORES_CODE  code
    #define SCORES_DATA  data
    #define SCORES_BSS   bss
#else
    #define SCORES_CODE  scores_code
    #define SCORES_DATA  scores_data
    #define SCORES_BSS   scores_bss
#endif

#pragma code(SCORES_CODE)
#pragma data(SCORES_DATA)
#pragma bss(SCORES_BSS)

#define SCORES_TITLE_TEXT      "Top Ten Rogueists:"
#define SCORES_HEADER_TEXT     "   Score Name"
#define SCORES_HEADER_ROW_COUNT  2
#define SCORES_PAGE_ROW_COUNT  (SCREEN_HEIGHT - 1)  // a képernyő utolsó sora a TEXT_PRESS_SPACE-é
#define SCORE_RANK_WIDTH       2
#define SCORE_WIDTH            5
#define SCORE_NAME_GAP_TEXT    ": "
#define SCORE_LEVEL_TEXT       " on level "
#define SCORE_KILLER_TEXT      " by "
#define SCORE_ARTICLE_TEXT        "a "
#define SCORE_VOWEL_ARTICLE_TEXT  "an "         // magánhangzó előtt; a hosszabbik névelő
#define SCORE_END_TEXT         "."
#define SCORE_REASON_LENGTH_MAX  18             // a leghosszabb ok: „killed with Amulet”
#define SCORE_DIGITS_MAX       8                // a 3 bájtos pontszám legfeljebb 8 jegyű
#define SCORE_LEVEL_DIGITS_MAX 3
#define KILLER_NAME_SIZE       MONSTER_NAME_TEXT_SIZE   // a leghosszabb szörnynév is elfér, a halálokok rövidebbek

// a bejegyzés szövege: egy bejegyzés legfeljebb 3 sor (4.3)
#define SCORE_ROW_SIZE  (SCORE_RANK_WIDTH + 1 + SCORE_DIGITS_MAX + 1 + PLAYER_NAME_LENGTH_MAX + sizeof(SCORE_NAME_GAP_TEXT) - 1 + \
                         SCORE_REASON_LENGTH_MAX + sizeof(SCORE_LEVEL_TEXT) - 1 + SCORE_LEVEL_DIGITS_MAX + \
                         sizeof(SCORE_KILLER_TEXT) - 1 + sizeof(SCORE_VOWEL_ARTICLE_TEXT) - 1 + KILLER_NAME_SIZE - 1 + \
                         sizeof(SCORE_END_TEXT))

#if SCORES_HEADER_ROW_COUNT + 3 > SCORES_PAGE_ROW_COUNT
    #error "a fejléc és egy 3 soros bejegyzés nem fér el egy oldalon"
#endif

static const char *const score_reason_texts[SCORE_REASON_COUNT] = {
    "killed",
    "quit",
    "A total winner",
    "killed with Amulet",
};

static char score_row[SCORE_ROW_SIZE];
static char killer_name[KILLER_NAME_SIZE];
static struct ScoreEntry new_entry;

uint32_t get_score_entry_score(const struct ScoreEntry *entry)
{
    return entry->score[0] | ((uint32_t)entry->score[1] << 8) | ((uint32_t)entry->score[2] << 16);
}

// a két név azonos; saját ciklussal, mert a könyvtári strcmp a fő régióba kerülne (screen_module.h)
static bool is_same_name(const char *name, const char *other_name)
{
    while (*name == *other_name) {
        if (*name == 0) return true;
        name++;
        other_name++;
    }
    return false;
}

// a név nem-győztes bejegyzésének indexe, vagy NO_SCORE_ENTRY
static uint8_t find_non_winner_entry(const char *name)
{
    // mutatóval, mert a bejegyzés indexelése szorzórutint hívna
    const struct ScoreEntry *entry = scores.entries;
    for (uint8_t index = 0; index < scores.count; index++) {
        if (entry->reason != SCORE_REASON_WINNER && is_same_name(entry->name, name)) return index;
        entry++;
    }
    return NO_SCORE_ENTRY;
}

uint8_t insert_score_entry(const struct ScoreEntry *entry)
{
    uint32_t score = get_score_entry_score(entry);
    if (score == 0) return NO_SCORE_ENTRY;

    // a kieső bejegyzés: a név régi nem-győztese, vagy tele listánál az utolsó; különben a lista bővül
    uint8_t removed = NO_SCORE_ENTRY;
    if (entry->reason != SCORE_REASON_WINNER) {
        removed = find_non_winner_entry(entry->name);
        if (removed != NO_SCORE_ENTRY && get_score_entry_score(&scores.entries[removed]) >= score) return NO_SCORE_ENTRY;
    }

    // az ugyanannyi pontos meglévők mögé
    uint8_t position = 0;
    const struct ScoreEntry *existing = scores.entries;
    while (position < scores.count && get_score_entry_score(existing) >= score) {
        position++;
        existing++;
    }

    if (removed == NO_SCORE_ENTRY) {
        if (scores.count < SCORE_ENTRY_COUNT_MAX) {
            removed = scores.count;
            scores.count++;
        } else {
            if (position == SCORE_ENTRY_COUNT_MAX) return NO_SCORE_ENTRY;
            removed = SCORE_ENTRY_COUNT_MAX - 1;
        }
    }

    // a név régi bejegyzése kevesebb pontos, ezért az új helye mögött van: a köztük lévők egy hellyel lejjebb kerülnek
    struct ScoreEntry *inserted = &scores.entries[position];
    memmove(inserted + 1, inserted, (removed - position) * sizeof(struct ScoreEntry));
    *inserted = *entry;
    return position;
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

static bool is_vowel(char character)
{
    return character == 'a' || character == 'e' || character == 'i' || character == 'o' || character == 'u';
}

// „ by <halálok>”: szörnynél és az arrow, bolt, dart okoknál névelővel, éhhalálnál és fagyásnál anélkül (4.3)
static char *append_killer(char *end, uint8_t death_cause)
{
    bool has_article = true;
    if (death_cause < DEATH_CAUSE_COUNT) {
        copy_text_from_table(killer_name, text_death_causes, death_cause, KILLER_NAME_SIZE - 1);
        has_article = death_cause != DEATH_CAUSE_STARVATION && death_cause != DEATH_CAUSE_HYPOTHERMIA;
    } else {
        copy_text_from_table(killer_name, text_monster_names, death_cause - 'A', KILLER_NAME_SIZE - 1);
    }

    end = append_text(end, SCORE_KILLER_TEXT);
    if (has_article) {
        end = append_text(end, is_vowel(killer_name[0]) ? SCORE_VOWEL_ARTICLE_TEXT : SCORE_ARTICLE_TEXT);
    }
    return append_text(end, killer_name);
}

// a bejegyzés szövege a score_row-ba (4.3): „%2d %5d %s: %s on level %d”, halálnál „ by <halálok>”, és „.”
static void format_score_row(uint8_t index, const struct ScoreEntry *entry)
{
    char *end = score_row;
    end += format_int(end, index + 1, SCORE_RANK_WIDTH);
    *end++ = ' ';
    end += format_int(end, get_score_entry_score(entry), SCORE_WIDTH);
    *end++ = ' ';
    end = append_text(end, entry->name);
    end = append_text(end, SCORE_NAME_GAP_TEXT);
    end = append_text(end, score_reason_texts[entry->reason]);
    end = append_text(end, SCORE_LEVEL_TEXT);
    end += format_int(end, entry->level, 0);
    if (entry->reason == SCORE_REASON_KILLED || entry->reason == SCORE_REASON_KILLED_WITH_AMULET) {
        end = append_killer(end, entry->death_cause);
    }
    append_text(end, SCORE_END_TEXT);
}

// a score_row tördelt sorai a y. sortól, ha is_drawn, különben csak a számuk; kiemelve a sorok szövege inverz, a behúzás nem;
// a sorok számát adja
static uint8_t draw_score_row(uint8_t y, bool is_drawn, bool is_highlighted)
{
    uint8_t inverse = is_highlighted ? 0x80 : 0;
    const char *text = score_row;
    uint8_t column = 0;
    uint8_t row_count = 0;
    while (true) {
        uint8_t length = calculate_message_chars_fitting_row(text, SCREEN_WIDTH - column);
        if (is_drawn) {
            for (uint8_t position = 0; position < length; position++) {
                put_screen_character(column + position, y + row_count, text[position] | inverse);
            }
        }
        row_count++;
        text += length;
        // a törés szóköze nem kerül a következő sor elejére
        if (*text == ' ') {
            text++;
        }
        if (*text == 0) return row_count;
        column = SCORE_CONTINUATION_INDENT;
    }
}

void show_scores(uint8_t highlighted_index)
{
    screen_clear();
    set_screen_cursor(0, 0);
    put_text(SCORES_TITLE_TEXT);
    set_screen_cursor(0, 1);
    put_text(SCORES_HEADER_TEXT);

    uint8_t y = SCORES_HEADER_ROW_COUNT;
    const struct ScoreEntry *entry = scores.entries;
    for (uint8_t index = 0; index < scores.count; index++) {
        format_score_row(index, entry);
        uint8_t row_count = draw_score_row(0, false, false);
        if (y + row_count > SCORES_PAGE_ROW_COUNT) {
            wait_for_space_on_bottom_row();
            screen_clear();
            y = 0;
        }
        draw_score_row(y, true, index == highlighted_index);
        y += row_count;
        entry++;
    }
    wait_for_space_on_bottom_row();
}

// a beolvasás; hibánál (a hiányzó fájl nem az, 10.7) az üzenet után szóközre vár; igaz, ha a lista visszaírható
static bool read_scores_and_report(void)
{
    uint8_t result = read_score_file();
    if (result == SCORE_FILE_DAMAGED || result == SCORE_FILE_DISK_ERROR) {
        wait_for_space_on_bottom_row();
        return false;
    }
    return true;
}

void show_saved_scores(void)
{
    read_scores_and_report();
    show_scores(NO_SCORE_ENTRY);
}

void show_scores_after_game(void)
{
    // hibás beolvasás után a lemezen lévő régi lista nem vész el
    bool is_writable = read_scores_and_report();

    uint32_t score = game_result.score < SCORE_MAX ? game_result.score : SCORE_MAX;
    new_entry.score[0] = (uint8_t)score;
    new_entry.score[1] = (uint8_t)(score >> 8);
    new_entry.score[2] = (uint8_t)(score >> 16);
    strcpy(new_entry.name, options.player_name);
    new_entry.reason = game_result.reason;
    new_entry.level = game_result.level;
    new_entry.death_cause = game_result.death_cause;
    uint8_t index = insert_score_entry(&new_entry);

    if (index != NO_SCORE_ENTRY && is_writable && !write_score_file()) {
        wait_for_space_on_bottom_row();
    }
    show_scores(index);
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#endif

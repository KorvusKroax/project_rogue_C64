#include "scores.h"

#ifdef HAS_SCORES

#include <stdbool.h>
#include <string.h>

#include "platform/screen_module.h"

// a ranglista csak a címképernyőről és a játék vége után kell, ezért a játékban a title fájlban van; a tesztprogramokban a fő
// régióban
#ifdef DEVMODE
    #define SCORES_CODE  code
    #define SCORES_DATA  data
#else
    #define SCORES_CODE  title_code
    #define SCORES_DATA  title_data
#endif

#pragma code(SCORES_CODE)
#pragma data(SCORES_DATA)

uint32_t get_score_entry_score(const struct ScoreEntry *entry)
{
    return entry->score[0] | ((uint32_t)entry->score[1] << 8) | ((uint32_t)entry->score[2] << 16);
}

// a név nem-győztes bejegyzésének indexe, vagy NO_SCORE_ENTRY
static uint8_t find_non_winner_entry(const char *name)
{
    // mutatóval, mert a bejegyzés indexelése szorzórutint hívna
    const struct ScoreEntry *entry = scores.entries;
    for (uint8_t index = 0; index < scores.count; index++) {
        if (entry->reason != SCORE_REASON_WINNER) {
            // külön utasításban, mert a beépített memcmp egy feltételláncban az Oscar64-gyel hibás kódot adott (README,
            // Oscar64-hibák), és a strcmp is beépített
            bool is_same_name = strcmp(entry->name, name) == 0;
            if (is_same_name) return index;
        }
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

#pragma code(code)
#pragma data(data)

#endif

#ifndef SCORE_FILE_H
#define SCORE_FILE_H

#include <stdbool.h>
#include <stdint.h>

#include "state.h"

// a ranglista fájlja (rogue.scr, 4.3, 10.7) a device opció egységén; csak a játékban és a tesztprogramokban van (HAS_SCORES)
#ifdef HAS_SCORES

// a fájl formátumverziója (10.7): eggyel nő minden olyan változásnál, amely után egy régi fájlból hibás lista lenne: a ScoreEntry
// elrendezése (a méretét adó konstansok is), vagy egy mező értékeinek jelentése (az okok, a halálok-kódok, player.h)
#define SCORE_FILE_FORMAT_VERSION  1

#define SCORE_ENTRY_COUNT_MAX  10               // top 10
#define SCORE_MAX              0xffffffUL       // a 3 bájtos pontszám legnagyobb értéke

// a bejegyzés oka
#define SCORE_REASON_KILLED              0
#define SCORE_REASON_QUIT                1
#define SCORE_REASON_WINNER              2
#define SCORE_REASON_KILLED_WITH_AMULET  3
#define SCORE_REASON_COUNT               4

// egy bejegyzés, a fájlbeli elrendezésben (10.7)
struct ScoreEntry {
    uint8_t score[3];                           // a pontszám, alacsony bájt előbb
    char    name[PLAYER_NAME_SIZE];             // nullával lezárva
    uint8_t reason;                             // SCORE_REASON_
    uint8_t level;                              // győzelemnél a max_level, egyébként az aktuális
    uint8_t death_cause;                        // mint a get_death_cause (player.h); ha nem halál, 0
};

// a fájl tartalma, a fájlbeli elrendezésben: a format_version-t az írás tölti ki, az entries első count eleme érvényes
struct ScoreFile {
    uint8_t           format_version;           // SCORE_FILE_FORMAT_VERSION
    uint8_t           count;                    // 0..SCORE_ENTRY_COUNT_MAX
    struct ScoreEntry entries[SCORE_ENTRY_COUNT_MAX];
};

// a ranglista; a játékban a scores fájlban van (screen_module.h), a tesztprogramokban a fő régióban
extern struct ScoreFile scores;

// a beolvasás eredménye
#define SCORE_FILE_READ        0                // beolvasva
#define SCORE_FILE_MISSING     1                // nincs fájl: üres lista, visszaírható (a fájl létrejön)
#define SCORE_FILE_DAMAGED     2                // sérült fájl: üres lista, nem írható vissza
#define SCORE_FILE_DISK_ERROR  3                // lemezhiba (get_disk_error_text): üres lista, nem írható vissza

// a fájl a scores-ba; közben a 0. sorban „reading scores...”, utána a sor üres; a fájl sérült, ha ismeretlen a verziója, 10-nél
// több bejegyzést jelez, rövidebb a jelzett bejegyzésszámnál, vagy egy bejegyzésben nullával le nem zárt név, ismeretlen ok vagy
// halálok van (10.7); a sávban lemezhibánál „disk error: …”, sérült fájlnál „score file is damaged”, a hiányzó fájlnál semmi;
// SCORE_FILE_ értéket ad
uint8_t read_score_file(void);

// a scores a fájlba, a régi fájl előbb törlődik (10.7); közben a 0. sorban „saving scores...”, utána a sor üres; lemezhibánál a
// sávban „disk error: …” (a félig írt fájl törlése előtt, mert az a hiba szövegét felülírja), a fájl törlődik, és hamis
bool write_score_file(void);

#ifdef DEVMODE
    // a tesztprogramoknak: nem 0 értéknél az írás erre az egységre megy, nem az options.disk_device-ra (alapból 0)
    void set_score_file_write_device(uint8_t device);
#endif

#endif

#endif

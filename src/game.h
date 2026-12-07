#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "state.h"

void stop_running_and_repeating(void);  // a futás és a számprefixes ismétlés megszakítása (pl. sikeres keresés)
// futás és számprefixes ismétlés közben jump_to_run_end mellett a térkép csak a végén rajzolódik ki (3.5): a lépések és az animációk
// nem rajzolnak; igaz, ha most ez a helyzet
bool is_map_drawing_deferred(void);
// időveszteség (4.2.3): egy üres kör a játékos akciója nélkül, a BEFORE és az AFTER fázissal, a gyűrűhatások nélkül; a játékos
// közben meghalhat (is_player_dead)
void waste_time(void);
// új játékhoz: nincs futás, számprefixes ismétlés és f-harc, és az `a`-nak nincs mit ismételnie
void reset_command_state(void);
// új játékhoz: a játékállapot-blokk térképrétegek előtti része nullázva, a seed a megadott, a játékos kezdőértékei, az álnevek, a
// szintszámlálók és a kezdőfelszerelés; a játékban a title fájlban van (screen_module.h), és csak a betöltése után hívható
void prepare_new_game(uint32_t seed);
// a prepare_new_game után: az első szint, majd a continue_game
void run_game(void);
// a körök ismétlése a játék végéig (halál, győzelem, kilépés, mentés); utána a sírkő, a győzelmi képernyő és az eladási lista,
// illetve a kilépés sora, a mentés után semmi; a végén nem vár, a képernyő 24. sora üres (a hívó tölti be a title-t, 10.10);
// a run_game hívja, vagy a sikeres betöltés (restore_game) után a hívó
void continue_game(void);

#ifdef HAS_SCORES
    // a ranglistához átadott adatok (10.10): a fő régióban, mert a képernyőmodul betöltése a játékállapot-blokkot felülírja
    struct GameResult {
        uint32_t score;                         // halálnál a levonás utáni, kilépésnél az arany, győzelemnél az eladás utáni arany
        uint8_t  reason;                        // SCORE_REASON_ (score_file.h)
        uint8_t  level;                         // győzelemnél a max_level, egyébként az aktuális
        uint8_t  death_cause;                   // mint a get_death_cause; ha nem halál, 0
    };
    extern struct GameResult game_result;

    // a játék vége után (halál, kilépés, győzelem) a game_result kitöltése a játékállapotból; győzelemnél az eladás után, halálnál
    // és kilépésnél a képernyőmodul betöltése előtt; a continue_game hívja
    void record_game_result(void);
#endif

#endif

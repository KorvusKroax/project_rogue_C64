#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

void stop_running_and_repeating(void);  // a futás és a számprefixes ismétlés megszakítása (pl. sikeres keresés)
// futás és számprefixes ismétlés közben jump_to_run_end mellett a térkép csak a végén rajzolódik ki (3.5): a lépések és az animációk
// nem rajzolnak; igaz, ha most ez a helyzet
bool is_map_drawing_deferred(void);
// időveszteség (4.2.3): egy üres kör a játékos akciója nélkül, a BEFORE és az AFTER fázissal, a gyűrűhatások nélkül; a játékos
// közben meghalhat (is_player_dead)
void waste_time(void);
// új játékhoz: nincs futás, számprefixes ismétlés és f-harc, és az `a`-nak nincs mit ismételnie
void reset_command_state(void);
// új játék: a játékos kezdőértékei és az első szint, majd a körök ismétlése a játék végéig (halál, győzelem, kilépés); utána a
// sírkő, a győzelmi képernyő és az eladási lista, illetve a kilépés sora; ideiglenesen (M10-01) a végén szóközre, illetve
// billentyűre vár, és a hívó új játékot indít
void run_game(void);

#endif

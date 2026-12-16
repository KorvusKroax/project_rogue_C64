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
// o: a futás két opciója körbe: egyik sem → follow_passages → jump_to_run_end → mindkettő → egyik sem; az új állapot az üzenetsorba
// („follow corridors: on, jump to end of run: off”); a rogue.cfg-be nem íródik, a mentés megőrzi
void toggle_run_options(void);
// új játékhoz: a játékállapot-blokk térképrétegek előtti része nullázva, a seed a megadott, a játékos kezdőértékei, az álnevek, a
// szintszámlálók és a kezdőfelszerelés; a játékban a title fájlban van (screen_module.h), és csak a betöltése után hívható
void prepare_new_game(uint32_t seed);
// a prepare_new_game után: az első szint, majd a continue_game
void run_game(void);
// a halál után (continue_game): a kör üzenetei után „You die...”, a billentyűpuffer ürítése és --More--, utána a képernyő törlése, a
// death betöltése (alatta a 24. sorban „loading...”), és a sírkő, illetve a „Killed by…” sor; a játékállapot-blokk utána érvénytelen
void finish_game_with_death(void);
// a győzelem után (continue_game): a kör üzenetei után „You climb out into the daylight...”, a billentyűpuffer ürítése és --More--,
// utána a képernyő törlése, a victory betöltése (alatta a 24. sorban „loading...”), a győzelmi képernyő (szóközre vár), a csomag
// eladása és az eladási lista; a térképrétegek utána érvénytelenek
void finish_game_with_victory(void);
// a körök ismétlése a játék végéig (halál, győzelem, kilépés, mentés); utána a halál képernyői (finish_game_with_death), a győzelem
// képernyői (finish_game_with_victory), illetve a kilépés sora, a mentés után semmi; a végén nem vár, a képernyő 24. sora üres (a
// hívó tölti be a title-t, 10.10); a run_game hívja, vagy a sikeres betöltés (restore_game) után a hívó
void continue_game(void);

#endif

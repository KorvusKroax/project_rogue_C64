#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

#include <stdint.h>

// a címképernyő választásai: a menüpont betűje
#define TITLE_CHOICE_NEW_GAME  'n'
#define TITLE_CHOICE_RESTORE   'r'
#define TITLE_CHOICE_OPTIONS   'o'

// a képernyőmodul title fájlja (screen_module.h): csak a load_screen_module(TITLE_MODULE_FILE_NAME) után hívható
// a címképernyő (0.1) a képpel és a menüvel; a menüpont betűjére (kis- és nagybetűvel is) elrejti a képet, törli a képernyőt, és a
// TITLE_CHOICE_ értékét adja,
// a `?`-re a teljes súgó (show_full_help) után újra a címképernyő, más leütés nem csinál semmit; az új játéknál előbb bekéri a nevet az
// options.player_name-be („what is your name? ”, a mezőben a mostani névvel: ask_text_with_value), ESC-re a név nem változik, és újra a címképernyő jön; utána a képernyő üres
uint8_t show_title_menu(void);
// a címképernyő a menüvel és a képpel (show_title_picture); a kép a hide_title_picture-ig látszik
void draw_title_screen(void);
// a játék vége után (halál, győzelem, kilépés; a mentés után nem), a sírkő, az eladási lista vagy a kilépés sora fölött: a betöltés
// alatt leütött billentyűk elvesznek, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár (4.3); utána a címképernyő
void wait_after_game(void);

#endif

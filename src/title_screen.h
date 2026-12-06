#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

#include <stdint.h>

// a címképernyő választásai: a menüpont betűje
#define TITLE_CHOICE_NEW_GAME  'n'
#define TITLE_CHOICE_RESTORE   'r'

// a képernyőmodul title fájlja (screen_module.h): csak a load_screen_module(TITLE_MODULE_FILE_NAME) után hívható
// a címképernyő (0.1) a menüvel; a menüpont betűjére (kis- és nagybetűvel is) törli a képernyőt, és a TITLE_CHOICE_ értékét adja,
// más leütés nem csinál semmit
uint8_t show_title_menu(void);
void draw_title_screen(void);           // a címképernyő kirajzolása, a show_title_menu eleje; a tesztek külön is hívják

#endif

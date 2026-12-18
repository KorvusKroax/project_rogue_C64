#ifndef OPTIONS_MENU_H
#define OPTIONS_MENU_H

#include "state.h"

#define OPTIONS_MENU_ROW_COUNT  9               // a menü sorai, soronként egy opció (4.2.5)

#ifdef HAS_OPTIONS_MENU
    // a beállítások menüje (4.2.5) a teljes képernyőn, a 0. sortól soronként „<név>: <érték>”; a sorokon a 0.-tól lépked: a logikai
    // opciónál t/f, az inven-nél o/s/c állít (kis- és nagybetűvel), és a sor végén a választható betűk; a szöveges opció és a device
    // mezőben szerkeszthető (input_option_text), a device csak 8..11 lehet, más érték után a régi marad; a RETURN megtartja vagy
    // elfogadja az értéket, és a következő sorra lép, a `-` (a mezőben első leütésként) az előzőre, ESC-re a menü véget ér; utána a
    // 24. sorban TEXT_PRESS_SPACE, és szóközre vár; a képernyő nem áll vissza
    void show_options_menu(void);

    // a játék `o` parancsa: a menü, utána a képernyő visszaáll (close_temporary_window); nem visz időt
    void execute_options_command(void);
#endif

#endif

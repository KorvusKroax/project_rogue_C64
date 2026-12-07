#ifndef HELP_H
#define HELP_H

#include "state.h"

#define HELP_ROW_COUNT  44                      // a teljes súgó sorai (4.2.6)

#ifdef HAS_HELP
    // a súgó (4.2.6); a játékban a title fájlban van (screen_module.h): csak a címképernyőről hívható, amíg az be van töltve;
    // „character you want help for (* for all): ”, egy leütésre a sora („<jel>  <leírás>”, a leírás a 8. oszloptól) listasorként a
    // sávban (az ESC-é is: „STOP”), az irány nagybetűjére és CTRL-os betűjére a futás összerakott sora, ismeretlenre „unknown
    // character '<x>'”, utána a 24. sorban TEXT_PRESS_SPACE, és szóközre vár; `*`-ra a teljes súgó a teljes képernyőn, oldalanként
    // a 0..22. sorban, a 24. sorban TEXT_PRESS_SPACE: szóközre a következő oldal, illetve a vége, ESC-re kilépés; a képernyő nem áll
    // vissza
    void show_help(void);
#endif

#endif

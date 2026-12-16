#ifndef HELP_H
#define HELP_H

#include "state.h"

#define HELP_ROW_COUNT  44                      // a teljes súgó sorai (4.2.6)

#ifdef HAS_HELP
    // a súgó (4.2.6), a KERNAL alatt: „character you want help for (* for all): ”, egy leütésre a sora („<jel>  <leírás>”, a leírás a
    // 8. oszloptól) listasorként a sávban (az ESC-é is: „STOP”), az irány nagybetűjére és CTRL-os betűjére a futás összerakott sora,
    // ismeretlenre „unknown character '<x>'”, és hamis; `*`-ra a teljes súgó (show_full_help), és igaz
    bool show_help(void);

    // a teljes súgó a teljes képernyőn (a címképernyő `?`-e is), oldalanként a 0..22. sorban, a 24. sorban TEXT_PRESS_SPACE: szóközre
    // a következő oldal, illetve a vége, ESC-re kilépés; a képernyő nem áll vissza
    void show_full_help(void);

    // a játék `?` parancsa: a súgó, a teljes súgó után a képernyő visszaáll (close_temporary_window); nem visz időt
    void execute_help_command(void);
#endif

#endif

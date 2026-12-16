#ifndef SAVE_H
#define SAVE_H

#include "state.h"

// a mentés és a betöltés (4.2.5, 10.7); csak a játékban és a tesztprogramokban van (HAS_SAVE_AND_RESTORE)
#ifdef HAS_SAVE_AND_RESTORE
    // az `S`: a kérdések után, a 0. sorban „saving...” mellett a fejléc, a tömörített és elrejtett beállításblokk és
    // játékállapot-blokk, és az összeg a lemezre, utána a sor üres; siker után a játék véget ér (end_game_after_save), lemezhiba után
    // „disk error: …”, és a játék folytatódik; nem telik idő
    void save_game(void);

    // a betöltés (4.2.5), a címképernyő `R` pontja után (main.c): a kérdések után, a 24. sorban „restoring...” mellett a fájl
    // beolvasása és ellenőrzése, a szörnyek mezőflagje, a fájl törlésének elindítása; igaz, ha a játék folytatható: a képernyő
    // kirajzolva, a sávban a fájl neve, utána a főciklus jön, és a törlés eredményét a finish_restore adja; hamis, ha a betöltés
    // elmaradt (ESC) vagy nem sikerült (az üzenet a sávban, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár), ilyenkor a
    // játékállapot-blokk érvénytelen lehet
    bool restore_game(void);

    // a sikeres betöltés után az első parancs beolvasása előtt (play_turn), addig a meghajtó a háttérben töröl: vár az első leütésre
    // (nem olvassa ki), és kiolvassa a törlés eredményét; ha a törlés nem sikerült, „disk error: …”, a 24. sorban TEXT_PRESS_SPACE,
    // szóközre vár, és a játék véget ér, mint a mentés után (end_game_after_save): hamis; egyébként, és ha nem volt betöltés, igaz
    bool finish_restore(void);
#endif

#endif

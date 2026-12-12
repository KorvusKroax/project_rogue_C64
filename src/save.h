#ifndef SAVE_H
#define SAVE_H

#include "state.h"

// a mentés és a betöltés (4.2.5, 10.7); csak a játékban és a tesztprogramokban van (HAS_SAVE_AND_RESTORE)
#ifdef HAS_SAVE_AND_RESTORE
    // az `S`: a kérdések után a fejléc, a tömörített és elrejtett beállításblokk és játékállapot-blokk, és az összeg a lemezre; siker után a
    // játék véget ér (end_game_after_save), lemezhiba után „disk error: …”, és a játék folytatódik; nem telik idő
    void save_game(void);

    // a betöltés (4.2.5), a címképernyő `R` pontja után (main.c): a kérdések után a fájl beolvasása és ellenőrzése, a szörnyek
    // mezőflagje, a fájl törlése; igaz, ha a játék folytatható: a képernyő kirajzolva, a sávban a fájl neve, utána a főciklus jön;
    // hamis, ha a betöltés elmaradt (ESC) vagy nem sikerült (az üzenet a sávban, a 24. sorban TEXT_PRESS_SPACE, és
    // szóközre vár, utána a 24. sor üres), ilyenkor a játékállapot-blokk érvénytelen lehet
    bool restore_game(void);
#endif

#endif

#ifndef SAVE_H
#define SAVE_H

#include "state.h"

// a mentés és a betöltés (4.2.5, 10.7); csak a játékban és a tesztprogramokban van (HAS_SAVE_AND_RESTORE)
#ifdef HAS_SAVE_AND_RESTORE
    // az `S`: a kérdések után a fejléc, az elrejtett beállításblokk és játékállapot-blokk, és az összeg a lemezre; siker után a
    // játék véget ér (end_game_after_save), lemezhiba után „disk error: …”, és a játék folytatódik; nem telik idő
    void save_game(void);
#endif

#endif

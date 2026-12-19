#ifndef OPTIONS_FILE_H
#define OPTIONS_FILE_H

#include "state.h"

// a beállításfájl (rogue.cfg, 4.2.5, 10.7): a játék saját egységén (get_game_device), nem a device opció egységén; a beállítások
// menüjével együtt csak a játékban és a tesztprogramokban van (HAS_OPTIONS_MENU)
#ifdef HAS_OPTIONS_MENU
    // induláskor, a szövegek betöltése után: ha a fájl hibátlan (ennek a verziónak a fájlja, a hossza pontos, a szövegek nullával
    // lezártak, az inven és a device érvényes), a beállítások és a név a fájlból jönnek; különben, és ha nincs fájl vagy lemezhiba
    // volt, csendben az eddigiek maradnak; a játékban az indítókódban van (startup_code.h), a tesztprogramokban a fő régióban
    void load_options_file(void);

    // a címképernyőről indított menü után (a menü a képernyőn marad): a 24. sorban „save options to disk? ”, és y/n/ESC-re vár (a
    // nagybetű is jó, más billentyű nem csinál semmit); `y`-ra a kérdés helyén „saving...” mellett a fájl a lemezre (a régi előbb
    // törlődik); lemezhiba után a képernyő törlődik, és „disk error: …”, a 24. sorban TEXT_PRESS_SPACE, szóközre vár, utána a sáv
    // üres; `n`-re és ESC-re nincs mentés
    void ask_to_save_options_file(void);
#endif

#endif

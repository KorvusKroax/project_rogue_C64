#ifndef CHECKS_H
#define CHECKS_H

#include <stdbool.h>
#include <stdint.h>

// a játékállapot invariánsai: a tesztprogramok és a robotprogram ellenőrzései; igaz, ha teljesül

// a TILE_MONSTER bit pontosan a szörnytábla szörnyeinek mezőin van, és egy mezőn legfeljebb egy szörny áll
bool are_monster_tiles_valid(void);

// minden szörny járható mezőn áll, nem a játékos mezőjén, és a room mezője a mezőjének szobája
bool are_monster_positions_valid(void);

// minden foglalt tárgy egy listában van: a padlón, a játékos vagy egy szörny csomagjában; a padló tárgyainak mezőjén a jelük áll;
// szörny csomagjában nincs a szoba aranya (a felvételkor a jelzője törlődik)
bool are_item_lists_valid(void);

// a lista hossza; ha a lista szabálytalan (MAX_ITEMS-nál hosszabb, vagyis kör van benne, vagy érvénytelen indexre mutat), MAX_ITEMS + 1
uint8_t count_list_items(uint8_t list_first);
// a szörnyek csomagjainak tárgyai összesen
uint16_t count_monster_pack_items(void);
// a tárgytábla foglalt helyei
uint8_t count_occupied_items(void);

#endif

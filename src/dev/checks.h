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

// a játékos HP-ja legfeljebb a maxhp, az ereje STRENGTH_MIN..STRENGTH_MAX, a csomagja legfeljebb MAX_PACK helyet foglal, járható mezőn
// áll, és a room mezője a mezőjének szobája
bool are_player_values_valid(void);

// minden szörny HP-ja legfeljebb a maxhp, és a célja a játékos vagy egy padlón fekvő tárgy
bool are_monster_values_valid(void);

// a kézben tartott tárgy, a viselt páncél és a két gyűrű üres, vagy a csomag listájában van
bool are_equipped_items_valid(void);

// a névkészlet minden foglalt helyére pontosan egy hivatkozás jut (egy típusismeret vagy egy foglalt tárgy címkéje), szabad helyre
// egy sem
bool are_name_references_valid(void);

// az első invariáns a fentiek közül, amely nem teljesül, a nevével; NULL, ha mind teljesül
const char *find_broken_invariant(void);

// a lista hossza; ha a lista szabálytalan (MAX_ITEMS-nál hosszabb, vagyis kör van benne, vagy érvénytelen indexre mutat), MAX_ITEMS + 1
uint8_t count_list_items(uint8_t list_first);
// a szörnyek csomagjainak tárgyai összesen
uint16_t count_monster_pack_items(void);
// a tárgytábla foglalt helyei
uint8_t count_occupied_items(void);

#endif

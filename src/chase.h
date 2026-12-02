#ifndef CHASE_H
#define CHASE_H

#include <stdint.h>

// a kör AFTER fázisában: minden ébren lévő, nem fogva tartott szörny lép a célpontja felé, a legújabbtól a legrégebbiig (runners)
void move_monsters(void);

// a szörny az x, y mezőre kerül, ha az nem a saját mezője: a régi mezőn az emléke jelenik meg, az új mezőnek új emléke lesz;
// végül a jele kirajzolódik, ha a játékos látja, szörnyérzékeléssel különben a típusa inverzen (relocate); a lépés és a teleport is ezt
// hívja; az új mezőn nem állhat szörny
struct Monster;
void relocate_monster(struct Monster *monster, uint8_t x, uint8_t y);

#endif

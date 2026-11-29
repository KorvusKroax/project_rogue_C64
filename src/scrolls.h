#ifndef SCROLLS_H
#define SCROLLS_H

#include <stdint.h>

// a hold monster a játékos körüli négyzetben hat: legfeljebb ennyi oszlopnyi és sornyi távolságra (default: 2)
#define HOLD_MONSTER_DISTANCE  2

// a sleep rnd(SLEEP_TURNS_RANGE) + SLEEP_TURNS_MIN körre altatja el a játékost
#define SLEEP_TURNS_MIN    4                    // default: 4
#define SLEEP_TURNS_RANGE  5                    // default: 5

// `r`: a csomag tárgyának elolvasása; nem tekercsre „there is nothing on it to read”, és a tárgy marad; különben egy darab elfogy
// (use_up_pack_item), utána a tekercs hatása (8.3), az automatikus azonosítás, és azonnal a körülnézés (look_around), még a szörnyek
// lépése előtt, így a szomszédos szörnyek felébredhetnek; végül, ha a típus így sem ismert, és nincs neve, a kérdése (ask_type_name);
// a hívó számára mindig időbe kerül
void read_scroll(uint8_t index);

#endif

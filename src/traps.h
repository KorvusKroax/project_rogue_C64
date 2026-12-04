#ifndef TRAPS_H
#define TRAPS_H

#include <stdint.h>
#include <stdbool.h>

// a csapdák típusai: a csapdamező flagjeinek TILE_TRAP_TYPE bitjein (map.h)
#define TRAP_TYPE_TRAPDOOR  0
#define TRAP_TYPE_ARROW     1
#define TRAP_TYPE_SLEEP     2
#define TRAP_TYPE_BEAR      3
#define TRAP_TYPE_TELEPORT  4
#define TRAP_TYPE_DART      5
#define TRAP_TYPE_RUST      6
#define TRAP_TYPE_MYSTERY   7
#define TRAP_TYPE_COUNT     8

// a nyíl- és a dartcsapda találata (swing): egy HIT_ROLL_SIDES oldalú kocka (0-tól) + TRAP_HIT_BONUS legalább HIT_TARGET_BASE − a
// csapda szintje − a játékos páncélja (combat.h, J10); a csapda szintje a játékosénál ennyivel alacsonyabb, illetve magasabb
#define TRAP_HIT_BONUS            1             // (default: 1)
#define ARROW_TRAP_LEVEL_PENALTY  1             // (default: 1)
#define DART_TRAP_LEVEL_BONUS     1             // (default: 1)
#define ARROW_TRAP_DAMAGE_SIDES   6             // a nyílcsapda sebzése egy ekkora kocka (default: 6)
#define DART_TRAP_DAMAGE_SIDES    4             // a dartcsapdáé (default: 4)

#define SLEEPING_GAS_TURNS  5                   // az altatógáztól ennyi körig alszik (default: 5)
#define BEAR_TRAP_TURNS     3                   // a medvecsapdából ennyi lépés után szabadul (default: 3)

// ha a mezőn rejtett csapda van (a padló jele, TILE_REAL nélkül), látható csapda lesz
void reveal_hidden_trap(uint8_t x, uint8_t y);

// a játékos a csapdára lépett (be_trapped): lebegve nincs hatása; különben a futás és az ismétlés véget ér, a csapda típusa szerinti hatás
// (9.1), végül az előre leütött billentyűk elvesznek; a csapóajtó csak új szintet kér (finish_trapdoor_fall), a teleport máshová viszi
// a játékost
void trigger_trap(uint8_t x, uint8_t y);

// a csapóajtó kérése után a játékos egy szinttel lejjebb, új szintre kerül („you fell into a trap!”); kérés nélkül nem csinál semmit;
// a játékciklus minden akció után hívja, a következő akció és a szörnyek lépése előtt: így a lépés kódja nem hívja a szintgenerálást
void finish_trapdoor_fall(void);

// az x, y mező csapdájának neve („a beartrap”), hallucinálva egy véletlen csapdáé
const char *get_trap_name(uint8_t x, uint8_t y);

// a ^ parancs: a mező látható csapdájának neve („you have found a beartrap”), hallucinálva egy véletlen csapdáé; rejtett csapdánál,
// csapda nélkül és a térképen kívül „you have found no trap there”; a szörny a csapdát nem takarja el
void report_trap_at(uint8_t x, uint8_t y);

#endif

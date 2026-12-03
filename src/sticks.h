#ifndef STICKS_H
#define STICKS_H

#include <stdbool.h>
#include <stdint.h>

#define BOLT_LENGTH                  6          // az elemi sugár legfeljebb ennyi lépés; a visszapattanás nem lépés (default: 6)
#define BOLT_ANIMATION_STEP_FRAMES   2          // a sugár lépésenként ennyi képkockát vár (10.6)
#define BOLT_ANIMATION_END_FRAMES    10         // a teljes sugár a visszarajzolás előtt még ennyi képkockáig látszik (10.6)

#define DRAIN_LIFE_MIN_HIT_POINTS    2          // a drain life ennyi HP alatt nem használható (default: 2)

// elemi sugár (7.6) a lövő mezőjéről (shooter NULL: a játékos) a step_x, step_y irányba, bolt_type fajtával (text_bolt_names indexe),
// legfeljebb BOLT_LENGTH lépésig (a visszapattanás nem lépés; kőzetről, falról és ajtóról pattan vissza, kivéve a játékos ajtaját);
// egyszer hat valakire, utána a célja felváltva szörny és játékos: a játékos sugaráé először csak szörny, a szörnyé először a
// játékos; a szörny mágia elleni mentődobással kerüli el (a játékos sugara felébreszti), különben a sugár eltalálja (a tűz a
// sárkányról visszapattan): a játékosé a játékos támadásaként (attack_monster_with_bolt), a szörnyé nem (hit_monster_with_monster_bolt,
// J6); a játékos a mentődobásával kerüli el, különben BOLT_DICE × BOLT_SIDES sebzés, és ha meghal, a halál oka a lövő típusa, a
// játékos saját sugaránál a sugár; a jelei a nézőablakba és az üzenetsáv alá eső mezőkön látszanak, lépésenként
// BOLT_ANIMATION_STEP_FRAMES, a végén BOLT_ANIMATION_END_FRAMES képkockáig, előtte a térkép függő változásai is kirajzolódnak, utána a
// mezők a látott térképből állnak vissza (jump_to_run_end mellett ismétlés közben nincs rajzolás); közben szörnyek halhatnak meg, és
// kerülhetnek ki a táblából (a lövő rekordja is előrébb csúszhat)
struct Monster;
void fire_bolt(const struct Monster *shooter, int8_t step_x, int8_t step_y, uint8_t bolt_type);

// `z`: a csomag tárgyának elsütése a step_x, step_y irányba; nem pálcára „you can't zap with that!”, és nem visz időt; üres pálcánál
// „nothing happens”, a töltés 0 marad; különben a pálca hatása (8.7), és a töltés eggyel fogy; igaz, ha időt vitt; az irány az első
// szörnyig ható pálcák keresésének iránya (és a teleport to célmezőé)
bool zap_stick(uint8_t index, int8_t step_x, int8_t step_y);

#endif

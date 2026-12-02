#ifndef STICKS_H
#define STICKS_H

#include <stdbool.h>
#include <stdint.h>

#define BOLT_LENGTH                  6          // az elemi sugár legfeljebb ennyi lépés; a visszapattanás nem lépés (default: 6)
#define BOLT_ANIMATION_STEP_FRAMES   2          // a sugár lépésenként ennyi képkockát vár (10.6)
#define BOLT_ANIMATION_END_FRAMES    10         // a teljes sugár a visszarajzolás előtt még ennyi képkockáig látszik (10.6)

#define DRAIN_LIFE_MIN_HIT_POINTS    2          // a drain life ennyi HP alatt nem használható (default: 2)

// `z`: a csomag tárgyának elsütése a step_x, step_y irányba; nem pálcára „you can't zap with that!”, és nem visz időt; üres pálcánál
// „nothing happens”, a töltés 0 marad; különben a pálca hatása (8.7), és a töltés eggyel fogy; igaz, ha időt vitt; az irány az első
// szörnyig ható pálcák keresésének iránya (és a teleport to célmezőé)
bool zap_stick(uint8_t index, int8_t step_x, int8_t step_y);

#endif

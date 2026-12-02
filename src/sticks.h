#ifndef STICKS_H
#define STICKS_H

#include <stdbool.h>
#include <stdint.h>

// `z`: a csomag tárgyának elsütése a step_x, step_y irányba; nem pálcára „you can't zap with that!”, és nem visz időt; üres pálcánál
// „nothing happens”, a töltés 0 marad; különben a pálca hatása (8.7), és a töltés eggyel fogy; igaz, ha időt vitt
// (az irányt még egyik kész pálca sem használja: a varázslövedék, a sugarak és az első szörnyig ható pálcák kapják meg)
bool zap_stick(uint8_t index, int8_t step_x, int8_t step_y);

#endif

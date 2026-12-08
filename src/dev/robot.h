#ifndef ROBOT_H
#define ROBOT_H

#include <stdint.h>

// a robot véletlenszámai a játék seedjéből, így egy seeddel a játék és a robot leütései is ugyanazok; a játék RN-jét nem hívja
void start_robot(uint32_t seed);

// a robot következő leütése, amikor a játék billentyűre vár (wait_for_key); a billentyűzeten leütött ESC-re a robotprogram leáll
uint8_t choose_robot_key(void);

#endif

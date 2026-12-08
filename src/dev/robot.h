#ifndef ROBOT_H
#define ROBOT_H

#include <stdbool.h>
#include <stdint.h>

// új játékhoz: a robot véletlenszámai a játék seedjéből, így egy seeddel a játék és a robot leütései is ugyanazok (a játék RN-jét nem
// hívja); a futás követi a folyosó kanyarjait (follow_passages)
void start_robot(uint32_t seed);

// a robot következő leütése, amikor a játék billentyűre vár (wait_for_key); is_command: a játék parancsot olvas (read_command,
// a számprefix jegyei után is), különben egy kérdésre vagy a --More--, illetve a „press space” leütésére vár; a billentyűzeten
// leütött ESC-re a robotprogram leáll
uint8_t choose_robot_key(bool is_command);

// a játék eddigi parancsainak száma (a számprefix jegyei nélkül) és a legnagyobb mélység, ahová a játékos eljutott; a játék vége után
// is olvasható, amikor a képernyőmodul a játékállapotot már felülírta
extern uint16_t robot_command_count;
extern uint8_t robot_deepest_level;

#endif

#ifndef ROBOT_H
#define ROBOT_H

#include <stdbool.h>
#include <stdint.h>

#define ROBOT_TURN_LIMIT  2000                  // egy játék legfeljebb ennyi körig tart, utána a robot kilép (`Q`)

// új játékhoz: a robot véletlenszámai a játék seedjéből, így egy seeddel a játék és a robot leütései is ugyanazok (a játék RN-jét nem
// hívja); a körszámláló és a legnagyobb mélység nullázva; a futás követi a folyosó kanyarjait (follow_passages)
void start_robot(uint32_t seed);

// a robot következő leütése, amikor a játék billentyűre vár (wait_for_key); is_command: a játék parancsot olvas (read_command,
// a számprefix jegyei után is), különben egy kérdésre vagy a --More--, illetve a „press space” leütésére vár; a ROBOT_TURN_LIMIT
// kör után, és ha a billentyűzeten ESC-et ütöttek (is_robot_stopped), a következő parancs a kilépés
uint8_t choose_robot_key(bool is_command);

// minden kör végén (continue_game): a kör számlálása, a legnagyobb mélység, és az invariánsok ellenőrzése (checks.h); ha valamelyik
// nem teljesül, kiírja a nevét, a seedet, a mélységet és a kört, és a robotprogram hibával véget ér
void finish_robot_turn(void);

// a játék eddigi köreinek száma és a legnagyobb mélység, ahová a játékos eljutott; a játék vége után is olvasható, amikor a
// képernyőmodul a játékállapotot már felülírta
extern uint16_t robot_turn_count;
extern uint8_t robot_deepest_level;

// a billentyűzeten ESC-et ütöttek: a robot kilép a játékból, és a robotprogram nem kezd újat
extern bool is_robot_stopped;

#endif

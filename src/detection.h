#ifndef DETECTION_H
#define DETECTION_H

#include <stdint.h>

// az észlelés-képernyő (E11, a mágia- és az étel-észlelés): a 80 oszlopos szint két félben jelenik meg, félenként törölt térképterületen
// a fél jeleivel; az első megjelenő félnél a text üzenettel és --More--, a többinél csak --More--, szóközre tovább; az a fél, amelyben
// nincs jel, kimarad; a végén a térkép a látott térképből visszaáll, a sáv üres; nem telik idő
// a draw_marks félenként egyszer hívódik, és minden jelre meghívja a draw_detection_mark-ot
void show_detection_screen(void (*draw_marks)(void), const char *text);

// egy jel a szint x, y mezőjén; csak akkor rajzolódik ki, ha a most mutatott félbe esik
void draw_detection_mark(uint8_t x, uint8_t y, uint8_t character);

#endif

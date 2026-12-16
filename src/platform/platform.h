#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>
#include <c64/memmap.h>

#include "screen.h"

#define RASTER_INTERRUPT_ROW  250       // a raszter-IRQ sora, a látható rész alatt: itt lép a frame_count

// a $01 a platform_init után: a BASIC és a KERNAL ROM kilapozva, az I/O bent; a KERNAL-t csak a lemezművelet lapozza be (disk.c)
#define GAME_MEMORY_CONFIGURATION  MMAP_NO_ROM

extern volatile uint8_t frame_count;    // a raszter-IRQ lépteti, körbefut

void platform_init(void);       // indítás
uint32_t calculate_seed(void);   // seed a hardveres időzítőkből (E13)
void wait_for_next_frame(void);          // időzítés
uint16_t get_frame_count_16(void);       // képkockaszámláló 16 biten (a jiffy órából, amit a raszter-IRQ képkockánként léptet); hosszabb mérésekhez, körbefut

// a szöveg a destination-be, legfeljebb max_length karakter és a lezáró nulla, így a destination legalább max_length + 1 bájtos;
// bármely címről olvas, a ROM-ok és az I/O alól is, mert a másolás idejére mindet kilapozza, a megszakítást pedig letiltja;
// a destination-be írt lezáró nullára mutat; a 128-255 bájtokat betűpárként bontja ki (texts.h, TEXT_PAIR_FIRST_CODE), ezért
// a nem a texts szakaszból jövő szövegben is csak 128 alatti bájt lehet
char *copy_text(char *destination, const char *text, uint8_t max_length);
// mint a copy_text, a table index. elemével; a tábla is bármely címen lehet
char *copy_text_from_table(char *destination, const char *const *table, uint8_t index, uint8_t max_length);
// a table index. eleme, a szöveg címe; a tábla bármely címen lehet; a szöveget a copy_text olvassa
const char *get_text_from_table(const char *const *table, uint8_t index);

// a lemezműveletek állapotjelzésének sora (10.7): ha a játéktér látszik (térkép, státuszsor, üzenetsáv), a felső, ha a képernyő
// törölve van, vagy teljes képernyős kép van rajta, az alsó
#define DISK_STATUS_TOP_ROW     0
#define DISK_STATUS_BOTTOM_ROW  (SCREEN_HEIGHT - 1)

// állapotjelzés a lemezművelet alatt a row sorában, nem üzenet: a sor többi része üres, üres szöveggel a sor törlése; a szöveg a
// RAM-ban legyen (a texts szakasz szövegét előbb a copy_text másolja ki)
void show_disk_status(uint8_t row, const char *text);

#endif

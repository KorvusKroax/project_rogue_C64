#ifndef STARTUP_CODE_H
#define STARTUP_CODE_H

// az indítókód szakasza: a platform.c startup_code régiójában, a játékállapot-blokk helyén, így a programfájl végén; az első
// címképernyő képe (title_picture.h) és az első játék előkészítése (prepare_new_game, a fejlesztői buildben már a reset_game_state)
// felülírja, ezért csak olyan függvény lehet itt, amely csak előttük, induláskor fut; a függvények a #pragma code(startup_code) és
// a #pragma code(code) sor közé kerülnek, a csak általuk használt állandók a #pragma data(startup_code) és a #pragma data(data) sor
// közé; a függvényeik szövegállandói is ide kerülnek, és a fordító más szakasz egyező szövegét nem vonja össze velük
// kívülről csak a main (és a tesztprogramok init_test_program-ja) hívhatja őket, és a címüket sem szabad venni; a build.bat minden
// fordítás után ellenőrzi a hívásokat (check_startup_code.py)
#pragma section(startup_code, 0)

#include <stdint.h>
#include <c64/memmap.h>

// a program indulásakor az indítókód helyén ($A000-$BFFF) a BASIC ROM látszik, a betöltött kód alatta, a RAM-ban van: a main az
// első indítókód-hívás előtt ezzel lapozza ki; a KERNAL és az I/O látszik tovább, a megszakítások rendben futnak
static __forceinline void hide_basic_rom(void)
{
    *(volatile __memmap uint8_t *)0x01 = MMAP_NO_BASIC;
}

#endif

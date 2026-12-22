#ifndef TITLE_PICTURE_H
#define TITLE_PICTURE_H

#include <stdint.h>

#include "platform/screen.h"
#include "platform/screen_module.h"

// a címképernyő képe (0.1): kétszínű hi-res bitkép a képernyő felső sávjában, alatta a szöveges képernyő; a képernyőmodul title
// fájljában van (screen_module.h), tömörítve: a build/title_picture.c-t a pack_title_picture.py készíti az img/rogue_logo.png-ből
// (build.bat); a kép színe a szövegé, a háttere a képernyőé

// a kép karaktersorai; a 0. sorban nem lehet kép, mert annak bitképe a fő régió végére esik (lent)
#define TITLE_PICTURE_FIRST_ROW  1
#define TITLE_PICTURE_ROW_COUNT  9
#define TITLE_PICTURE_END_ROW    (TITLE_PICTURE_FIRST_ROW + TITLE_PICTURE_ROW_COUNT)    // az első szöveges sor a kép alatt

// a bitkép a VIC 2. bankjának második felén, mert a 3. bankban (a szöveges képernyőé) nincs hely 8 KB-nak; a kép sorai a
// játékállapot-blokkba esnek: a térképrétegek előtti részét a címképernyő alatt semmi nem olvassa, a térképrétegek elejét pedig a title
// régiója hagyja szabadon (platform.c); a 0. sor bitképe a fő régió végén van, ezt a színmátrix feketével takarja
#define TITLE_PICTURE_BITMAP_ADDRESS   0xa000
#define TITLE_PICTURE_BITMAP_ROW_SIZE  (SCREEN_WIDTH * 8)
#define TITLE_PICTURE_START            (TITLE_PICTURE_BITMAP_ADDRESS + TITLE_PICTURE_FIRST_ROW * TITLE_PICTURE_BITMAP_ROW_SIZE)
#define TITLE_PICTURE_END              (TITLE_PICTURE_BITMAP_ADDRESS + TITLE_PICTURE_END_ROW * TITLE_PICTURE_BITMAP_ROW_SIZE)

// a bitképmód színmátrixa (cellánként a világító és a sötét pontok színe), a bitkép nem látszó sorainak helyén; a title régiója
// előtte ér véget (platform.c)
#define TITLE_PICTURE_MATRIX_ADDRESS   0xbc00

#if (TITLE_PICTURE_BITMAP_ADDRESS & 0x1fff) != 0 || (TITLE_PICTURE_MATRIX_ADDRESS & 0x3ff) != 0 || \
    TITLE_PICTURE_BITMAP_ADDRESS >> 14 != TITLE_PICTURE_MATRIX_ADDRESS >> 14
    #error "a VIC a bitképet egy bank elejéről vagy közepéről, a színmátrixot 1 KB-os határról, ugyanabból a bankból olvassa"
#endif
#if TITLE_PICTURE_MATRIX_ADDRESS < TITLE_PICTURE_END
    #error "a címképernyő képének színmátrixa a kép látszó soraira esik"
#endif

// a tömörített kép kódjai: a kibontás a TITLE_PICTURE_START-tól a TITLE_PICTURE_END-ig sorban ír, és minden szakasz egy kódbájttal
// kezdődik; a pack_title_picture.py ugyanígy tömörít, és a build/title_picture.c ellenőrzi, hogy a kódok egyeznek
#define TITLE_PICTURE_LITERAL_CODE     0x00     // 0x00-0x3f: utána (kód + 1) bájt, változatlanul
#define TITLE_PICTURE_ZERO_RUN_CODE    0x40     // 0x40-0x7f: (kód - 0x40 + 1) nulla
#define TITLE_PICTURE_COPY_CODE        0x80     // 0x80-0xff: (kód - 0x80 + 2) bájt a már kibontottból, a következő bájt + 1 bájttal korábbról
#define TITLE_PICTURE_COPY_LENGTH_MIN  2

extern const uint8_t title_picture_packed[];        // build/title_picture.c

#ifdef DEVMODE
    // a tesztprogramoknak: a kibontott kép ellenőrzőösszege (build/title_picture.c), az alsó bájtja a bájtok összege, a felső a
    // részösszegeké, mindkettő 8 biten
    extern const uint16_t title_picture_checksum;
#endif

// csak a title betöltése után, kilapozott KERNAL mellett (GAME_MEMORY_CONFIGURATION, platform.h) hívható; a kép alatti szöveges sorok
// látszanak, a kép sorainak helyén a szöveges képernyő üres legyen; ha a kép már látszik, nem csinál semmit
void show_title_picture(void);
// utána a teljes képernyő szöveges, mint a show_title_picture előtt; ha a kép nem látszik, nem csinál semmit
void hide_title_picture(void);

#endif

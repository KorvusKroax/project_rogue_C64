#include "title_screen.h"

#include <string.h>

#include "platform/key.h"
#include "platform/screen.h"
#include "platform/screen_module.h"

#pragma code(title_code)
#pragma data(title_data)
#pragma bss(title_bss)

#define TITLE_TEXT         "Rogue: Exploring the Dungeons of Doom"
#define VERSION_TEXT       "(c64 version of rogue 5.4.4)"
#define TITLE_ROW          7
#define VERSION_ROW        9
#define MENU_FIRST_ROW     13

// a menü sorai egy közös oszlopban, a leghosszabb sorhoz középre igazítva
#define MENU_LONGEST_TEXT  "R  restore saved game"
#define MENU_COLUMN        ((SCREEN_WIDTH - (sizeof(MENU_LONGEST_TEXT) - 1)) / 2)
#define MENU_ROW_COUNT     2

#if MENU_FIRST_ROW + MENU_ROW_COUNT > SCREEN_HEIGHT
    #error "a címképernyő menüje nem fér el a képernyőn"
#endif

static const char *const menu_rows[MENU_ROW_COUNT] = {
    "N  new game",
    MENU_LONGEST_TEXT,
};

static void put_centered_text(uint8_t row, const char *text)
{
    set_screen_cursor((SCREEN_WIDTH - strlen(text)) / 2, row);
    put_text(text);
}

void draw_title_screen(void)
{
    screen_clear();
    put_centered_text(TITLE_ROW, TITLE_TEXT);
    put_centered_text(VERSION_ROW, VERSION_TEXT);
    for (uint8_t index = 0; index < MENU_ROW_COUNT; index++) {
        set_screen_cursor(MENU_COLUMN, MENU_FIRST_ROW + index);
        put_text(menu_rows[index]);
    }
}

uint8_t show_title_menu(void)
{
    draw_title_screen();

    uint8_t code = 0;
    while (code != TITLE_CHOICE_NEW_GAME && code != TITLE_CHOICE_RESTORE) {
        code = wait_for_key();
        if (code == 'N' || code == 'R') {
            code += 'a' - 'A';
        }
    }

    screen_clear();
    return code;
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

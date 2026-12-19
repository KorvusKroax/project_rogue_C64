#include "title_screen.h"

#include <string.h>

#include "platform/key.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "help.h"
#include "input.h"
#include "message.h"
#include "state.h"
#include "text_list.h"

#pragma code(title_code)
#pragma data(title_data)
#pragma bss(title_bss)

#define TITLE_TEXT         "ROGUE"
#define SUBTITLE_TEXT      "Exploring the Dungeons of Doom"
#define VERSION_TEXT       "v1.0"
#define TITLE_ROW          3
#define SUBTITLE_ROW       5
#define MENU_FIRST_ROW     11
#define NAME_PROMPT_TEXT   "what is your name? "

// a menü sorai egy közös oszlopban, a leghosszabb sorhoz középre igazítva
#define MENU_LONGEST_TEXT  "O - Options (can be saved to disk)"
#define MENU_COLUMN        ((SCREEN_WIDTH - (sizeof(MENU_LONGEST_TEXT) - 1)) / 2)
#define MENU_ROW_COUNT     4

// a menü alatt a 24. sorban a verziószám
#if MENU_FIRST_ROW + MENU_ROW_COUNT > SCREEN_HEIGHT - 1
    #error "a címképernyő menüje nem fér el a képernyőn"
#endif

static const char *const menu_rows[MENU_ROW_COUNT] = {
    "N - New game",
    "R - Restore saved game",
    MENU_LONGEST_TEXT,
    "? - Help",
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
    put_centered_text(SUBTITLE_ROW, SUBTITLE_TEXT);
    for (uint8_t index = 0; index < MENU_ROW_COUNT; index++) {
        set_screen_cursor(MENU_COLUMN, MENU_FIRST_ROW + index);
        put_text(menu_rows[index]);
    }
    set_screen_cursor(0, SCREEN_HEIGHT - 1);
    put_text(VERSION_TEXT);
}

// a név bekérése az üres képernyő sávjában, a mostani névvel a mezőben; ESC-re hamis, és a név nem változik
static bool ask_player_name(void)
{
    static char name[PLAYER_NAME_SIZE];    // statikus, hogy a title_bss-be kerüljön, ne a fő régióba

    if (!ask_text_with_value(NAME_PROMPT_TEXT, name, PLAYER_NAME_LENGTH_MAX, options.player_name)) return false;
    strcpy(options.player_name, name);
    return true;
}

void wait_after_game(void)
{
    flush_key_buffer();
    wait_for_space_on_bottom_row();
}

uint8_t show_title_menu(void)
{
    while (true) {
        draw_title_screen();

        uint8_t code = 0;
        while (code != TITLE_CHOICE_NEW_GAME && code != TITLE_CHOICE_RESTORE && code != TITLE_CHOICE_OPTIONS && code != '?') {
            code = wait_for_key();
            if (code == 'N' || code == 'R' || code == 'O') {
                code += 'a' - 'A';
            }
        }

        // a sávban az előző játék szövege is lehet: a bekérések előtt üres
        screen_clear();
        message_clear();
        // a teljes súgó (a KERNAL alatt), utána újra a címképernyő; a fejlesztői buildben nincs (ott a címképernyő sem fut)
        #ifdef HAS_HELP
            if (code == '?') {
                show_full_help();
                continue;
            }
        #endif
        if (code != TITLE_CHOICE_NEW_GAME || ask_player_name()) return code;
    }
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

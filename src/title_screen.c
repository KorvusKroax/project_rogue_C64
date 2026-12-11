#include "title_screen.h"

#include <string.h>

#include "platform/key.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "help.h"
#include "input.h"
#include "message.h"
#include "scores.h"
#include "state.h"
#include "text_list.h"

#pragma code(title_code)
#pragma data(title_data)
#pragma bss(title_bss)

#define TITLE_TEXT         "Rogue: Exploring the Dungeons of Doom"
#define VERSION_TEXT       "(c64 version 1.0 of rogue 5.4.4)"
#define TITLE_ROW          7
#define VERSION_ROW        9
#define MENU_FIRST_ROW     13
#define NAME_PROMPT_TEXT   "what is your name? "

// a menü sorai egy közös oszlopban, a leghosszabb sorhoz középre igazítva
#define MENU_LONGEST_TEXT  "R  restore saved game"
#define MENU_COLUMN        ((SCREEN_WIDTH - (sizeof(MENU_LONGEST_TEXT) - 1)) / 2)
#define MENU_ROW_COUNT     5

#if MENU_FIRST_ROW + MENU_ROW_COUNT > SCREEN_HEIGHT
    #error "a címképernyő menüje nem fér el a képernyőn"
#endif

static const char *const menu_rows[MENU_ROW_COUNT] = {
    "N  new game",
    MENU_LONGEST_TEXT,
    "S  top ten scores",
    "O  options",
    "?  help",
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
        while (code != TITLE_CHOICE_NEW_GAME && code != TITLE_CHOICE_RESTORE && code != TITLE_CHOICE_OPTIONS && code != 's' &&
               code != '?') {
            code = wait_for_key();
            if (code == 'N' || code == 'R' || code == 'S' || code == 'O') {
                code += 'a' - 'A';
            }
        }

        // a ranglista, utána újra a címképernyő; a betöltés és a beolvasás alatt a címképernyő látszik; a scores a title mellé
        // töltődik, így a title-t nem kell újratölteni (10.10); a tesztprogramokban a ranglista a fő régióban van, nincs mit betölteni
        #ifdef HAS_SCORES
            if (code == 's') {
                #ifndef DEVMODE
                    load_screen_module(SCORES_MODULE_FILE_NAME);
                #endif
                show_saved_scores();
                continue;
            }
        #endif

        // a sávban az előző játék szövege is lehet: a bekérések előtt üres
        screen_clear();
        message_clear();
        // a súgó (a KERNAL alatt), egy billentyű sora után szóközre vár, utána újra a címképernyő; a fejlesztői buildben nincs (ott a
        // címképernyő sem fut)
        #ifdef HAS_HELP
            if (code == '?') {
                if (!show_help()) {
                    wait_for_space_on_bottom_row();
                }
                continue;
            }
        #endif
        if (code != TITLE_CHOICE_NEW_GAME || ask_player_name()) return code;
    }
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

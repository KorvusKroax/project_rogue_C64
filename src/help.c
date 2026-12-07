#include "help.h"

#ifdef HAS_HELP

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/code_under_kernal.h"
#include "platform/key.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "input.h"
#include "message.h"
#include "text_list.h"
#include "texts.h"

// a játékban a súgó csak a címképernyőről indul, ezért a title fájlban van (a kódja, a táblái és a szövegei is); a
// tesztprogramokban nincs képernyőmodul, ott a kód és a szövegek a KERNAL ROM alatt, a táblák a fő régióban; lemezműveletet nem hív
#ifdef DEVMODE
    #define HELP_CODE  code_under_kernal
    #define HELP_DATA  data
    #define HELP_BSS   bss
#else
    #define HELP_CODE  title_code
    #define HELP_DATA  title_data
    #define HELP_BSS   title_bss
#endif

#pragma code(HELP_CODE)
#pragma data(HELP_DATA)
#pragma bss(HELP_BSS)

#define HELP_PAGE_ROW_COUNT      (SCREEN_HEIGHT - 2)  // egy oldal sorai (0..22. sor); a 24. sor a TEXT_PRESS_SPACE-é (E11)
#define HELP_DESCRIPTION_COLUMN  8              // a leírás tabulálva, a 8. oszloptól
#define HELP_DIRECTION           0x80           // a jel után "<dir>" (irányos parancs); a kód a többi bit
#define HELP_NO_KEY              0              // a két futássor jele: nincs (leütés sosem ad 0-t)

#define HELP_PROMPT_TEXT        "character you want help for (* for all): "
#define UNKNOWN_CHARACTER_TEXT  "unknown character '\1'"
#define DIRECTION_TEXT          "<dir>"
#define ESCAPE_KEY_TEXT         "STOP"
#define RUN_TEXT                "run "
#define UNTIL_ADJACENT_TEXT     " until adjacent"

// a sorok jele a help_descriptions sorrendjében
static const uint8_t help_keys[] = {
    '?', '/', 'h', 'j', 'k', 'l', 'y', 'u', 'b', 'n', HELP_NO_KEY, HELP_NO_KEY,
    'f' | HELP_DIRECTION, 't' | HELP_DIRECTION, 'm' | HELP_DIRECTION, 'z' | HELP_DIRECTION, '^' | HELP_DIRECTION,
    's', '>', '<', '.', ',', 'i',
    'q', 'r', 'e', 'w', 'W', 'T', 'P', 'R', 'd', 'c', 'a', ')', ']', '=', 'D', 'o', KEY_CTRL('p'), KEY_ESCAPE, 'S', 'Q',
    'F' | HELP_DIRECTION,
};

// a sorok leírása
static const char *const help_descriptions[] = {
    "prints help",
    "identify object",
    "left",
    "down",
    "up",
    "right",
    "up & left",
    "up & right",
    "down & left",
    "down & right",
    "<SHIFT><dir>: run that way",
    "<CTRL><dir>: run till adjacent",
    "fight till death or near death",
    "throw something",
    "move onto without picking up",
    "zap a wand in a direction",
    "identify trap type",
    "search for trap/secret door",
    "go down a staircase",
    "go up a staircase",
    "rest for a turn",
    "pick something up",
    "inventory",
    "quaff potion",
    "read scroll",
    "eat food",
    "wield a weapon",
    "wear armor",
    "take armor off",
    "put on ring",
    "remove ring",
    "drop object",
    "call object",
    "repeat last command",
    "print current weapon",
    "print current armor",
    "print current rings",
    "recall what's been discovered",
    "examine/set options",
    "repeat last message",
    "cancel command",
    "save game",
    "quit",
    "fight till either of you dies",
};

static_assert(sizeof(help_keys) == HELP_ROW_COUNT, "a súgó jelei nem egyeznek a HELP_ROW_COUNT-tal");
static_assert(sizeof(help_descriptions) / sizeof(help_descriptions[0]) == HELP_ROW_COUNT, "a súgó leírásai nem egyeznek a HELP_ROW_COUNT-tal");

#if HELP_DESCRIPTION_COLUMN >= SCREEN_WIDTH
    #error "a súgó leírása nem fér el a sorban"
#endif

// az irányok betűi; a futás sorai ezek nagybetűjére és CTRL-os betűjére állnak össze
#define HELP_DIRECTION_LETTERS  "hjklyubn"

#pragma bss(buffers)
static char help_row[SCREEN_WIDTH + 1];         // a kiírandó sor
#pragma bss(HELP_BSS)

static uint8_t help_row_length;

static void add_help_text(const char *text)
{
    help_row_length = copy_text(help_row + help_row_length, text, SCREEN_WIDTH - help_row_length) - help_row;
}

// a sor eleje: a billentyű jele (a vezérlőkódé ^ + betű, az ESC-é STOP), és is_direction mellett utána "<dir>"
static void start_help_row(uint8_t code, bool is_direction)
{
    help_row_length = 0;
    if (code == KEY_ESCAPE) {
        add_help_text(ESCAPE_KEY_TEXT);
    } else if (code != HELP_NO_KEY) {
        write_key_name(help_row, code);
        while (help_row[help_row_length]) {
            help_row_length++;
        }
    }
    if (is_direction) {
        add_help_text(DIRECTION_TEXT);
    }
    // a tabulálás: legalább egy szóköz, a 8. oszlopig
    do {
        help_row[help_row_length++] = ' ';
    } while (help_row_length < HELP_DESCRIPTION_COLUMN);
    help_row[help_row_length] = 0;
}

// a súgó index. sora a help_row-ba
static void compose_help_row(uint8_t index)
{
    uint8_t key = help_keys[index];
    start_help_row(key & ~HELP_DIRECTION, (key & HELP_DIRECTION) != 0);
    add_help_text(help_descriptions[index]);
}

// a code billentyű sorának indexe; HELP_ROW_COUNT, ha nincs ilyen
static uint8_t find_help_row(uint8_t code)
{
    uint8_t index = 0;
    while (index < HELP_ROW_COUNT && (help_keys[index] & ~HELP_DIRECTION) != code) {
        index++;
    }
    return index;
}

// a code billentyű sora a help_row-ba: a tárolt sor, vagy az irány nagybetűjére és CTRL-os betűjére a futás sora; hamis, ha nincs
static bool compose_key_help_row(uint8_t code)
{
    uint8_t index = find_help_row(code);
    if (index < HELP_ROW_COUNT) {
        compose_help_row(index);
        return true;
    }

    // "run left", CTRL-lal "run left until adjacent"
    bool is_ctrl = code >= KEY_CTRL('a') && code <= KEY_CTRL('z');
    uint8_t letter = is_ctrl ? code - KEY_CTRL('a') + 'a' : code + ('a' - 'A');
    if (!is_ctrl && (code < 'A' || code > 'Z')) return false;
    const char *direction = HELP_DIRECTION_LETTERS;
    while (*direction && *direction != letter) {
        direction++;
    }
    if (!*direction) return false;

    start_help_row(code, false);
    add_help_text(RUN_TEXT);
    add_help_text(help_descriptions[find_help_row(letter)]);
    if (is_ctrl) {
        add_help_text(UNTIL_ADJACENT_TEXT);
    }
    return true;
}

// a teljes súgó (E11) a teljes képernyőn: oldalanként a 0. sortól, a 24. sorban TEXT_PRESS_SPACE; szóközre tovább, ESC-re vége
static void show_full_help(void)
{
    uint8_t index = 0;
    while (index < HELP_ROW_COUNT) {
        screen_clear();
        for (uint8_t row = 0; row < HELP_PAGE_ROW_COUNT && index < HELP_ROW_COUNT; row++) {
            compose_help_row(index);
            set_screen_cursor(0, row);
            put_text(help_row);
            index++;
        }
        set_screen_cursor(0, SCREEN_HEIGHT - 1);
        put_text(TEXT_PRESS_SPACE);

        uint8_t code = wait_for_key();
        while (code != ' ' && code != KEY_ESCAPE) {
            code = wait_for_key();
        }
        if (code == KEY_ESCAPE) break;
    }
}

void show_help(void)
{
    message_prompt(HELP_PROMPT_TEXT);
    uint8_t code = wait_for_key();
    message_clear();

    if (code == '*') {
        show_full_help();
        return;
    }
    if (compose_key_help_row(code)) {
        message_list_row(help_row, false);
    } else {
        // a billentyű neve a sor pufferében
        write_key_name(help_row, code);
        message_format(UNKNOWN_CHARACTER_TEXT, help_row, NULL, 0);
    }
    wait_for_space_on_bottom_row();
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#endif

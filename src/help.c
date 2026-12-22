#include "help.h"

#ifdef HAS_HELP

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/code_under_kernal.h"
#include "platform/key.h"
#include "platform/low_memory.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "input.h"
#include "message.h"
#include "text_list.h"
#include "texts.h"
#include "view.h"

// a kód és a billentyűk táblája a KERNAL ROM alatt, a szövegek a játék szövegei között: a játékból és a címképernyőről is hívható;
// lemezműveletet nem hív. A billentyűk táblája nem kerülhet a texts szakaszba, mert annak eleje a $D000-$DFFF alatt van, ahol a kód
// futása közben ($01 = $35) az I/O látszik
#pragma code(code_under_kernal)
#pragma data(code_under_kernal)

#define HELP_PAGE_ROW_COUNT      (SCREEN_HEIGHT - 2)  // egy oldal sorai (0..22. sor); a 24. sor a TEXT_PRESS_SPACE-é (E11)
#define HELP_DESCRIPTION_COLUMN  8              // a leírás tabulálva, a 8. oszloptól
#define HELP_DIRECTION           0x80           // a jel után "<dir>" (irányos parancs); a kód a többi bit
#define HELP_NO_KEY              0              // a két futássor és a nézőablak két sorának jele: nincs (leütés sosem ad 0-t)

// a sorok jele a text_help_descriptions sorrendjében; a nézőablak billentyűi a leírásban vannak, mert a kérdés nem veszi őket válasznak
static const uint8_t help_keys[] = {
    '?', '/', 'h', 'j', 'k', 'l', 'y', 'u', 'b', 'n', HELP_NO_KEY, HELP_NO_KEY, HELP_NO_KEY, HELP_NO_KEY,
    'f' | HELP_DIRECTION, 't' | HELP_DIRECTION, 'm' | HELP_DIRECTION, 'z' | HELP_DIRECTION, '^' | HELP_DIRECTION,
    's', '>', '<', '.', ',', 'i',
    'q', 'r', 'e', 'w', 'W', 'T', 'P', 'R', 'd', 'c', 'a', ')', ']', '=', 'D', 'o', KEY_CTRL('p'), KEY_ESCAPE, 'S', 'Q',
    'F' | HELP_DIRECTION,
};

static_assert(sizeof(help_keys) == HELP_ROW_COUNT, "a súgó jelei nem egyeznek a HELP_ROW_COUNT-tal");

// a nézőablak két sorának leírása (text_help_descriptions): a kiadásban a $03D2-es régióban (low_memory.h), mert a szövegek és a
// KERNAL alatti kód közös helyén nem fértek el; tömörítetlenül, mert a kiolvasás a 128 alatti bájtot változatlanul másolja
#pragma data(LOW_MEMORY_DATA)
const char text_help_scroll_view[] = "<CRSR>: scroll (SHIFT: left)";
const char text_help_view_back[] = "<HOME>: view back to you";
#pragma data(code_under_kernal)

#if HELP_DESCRIPTION_COLUMN >= SCREEN_WIDTH
    #error "a súgó leírása nem fér el a sorban"
#endif

// az irányok sorai (h, j, k, l, y, u, b, n) a help_keys-ben; a futás sorai ezek nagybetűjére és CTRL-os betűjére állnak össze
#define HELP_FIRST_DIRECTION_ROW  2
#define HELP_DIRECTION_ROW_COUNT  8

// a kiírandó sor és a hossza; a pufferekben, mert a fő régióban nincs hely, és olvasás előtt mindig írás történik
#pragma bss(buffers)
static char help_row[SCREEN_WIDTH + 1];
static uint8_t help_row_length;
#pragma bss(bss)

static void add_help_text(const char *text)
{
    help_row_length = copy_text(help_row + help_row_length, text, SCREEN_WIDTH - help_row_length) - help_row;
}

// a sor eleje: a billentyű jele (a vezérlőkódé ^ + betű, az ESC-é STOP), és is_direction mellett utána "<dir>"
static void start_help_row(uint8_t code, bool is_direction)
{
    help_row_length = 0;
    if (code == KEY_ESCAPE) {
        add_help_text(text_help_escape_key);
    } else if (code != HELP_NO_KEY) {
        write_key_name(help_row, code);
        while (help_row[help_row_length]) {
            help_row_length++;
        }
    }
    if (is_direction) {
        add_help_text(text_help_direction);
    }
    // a tabulálás: legalább egy szóköz, a 8. oszlopig
    do {
        help_row[help_row_length++] = ' ';
    } while (help_row_length < HELP_DESCRIPTION_COLUMN);
    help_row[help_row_length] = 0;
}

// a súgó index. sorának leírása a help_row-ba
static void add_help_description(uint8_t index)
{
    help_row_length = copy_text_from_table(help_row + help_row_length, text_help_descriptions, index,
                                           SCREEN_WIDTH - help_row_length) - help_row;
}

// a súgó index. sora a help_row-ba
static void compose_help_row(uint8_t index)
{
    uint8_t key = help_keys[index];
    start_help_row(key & ~HELP_DIRECTION, (key & HELP_DIRECTION) != 0);
    add_help_description(index);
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

    // "run left", CTRL-lal "run left until adjacent"; a kisbetűre alakított kód csak a nagybetűé irány betűje
    bool is_ctrl = code >= KEY_CTRL('a') && code <= KEY_CTRL('z');
    index = find_help_row(is_ctrl ? code - KEY_CTRL('a') + 'a' : code + ('a' - 'A'));
    if (index < HELP_FIRST_DIRECTION_ROW || index >= HELP_FIRST_DIRECTION_ROW + HELP_DIRECTION_ROW_COUNT) return false;

    start_help_row(code, false);
    add_help_text(text_help_run);
    add_help_description(index);
    if (is_ctrl) {
        add_help_text(text_help_until_adjacent);
    }
    return true;
}

// a teljes súgó (E11) a teljes képernyőn: oldalanként a 0. sortól, a 24. sorban TEXT_PRESS_SPACE; szóközre tovább, ESC-re vége
void show_full_help(void)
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

bool show_help(void)
{
    uint8_t code = ask_symbol(text_help_prompt);

    if (code == '*') {
        show_full_help();
        return true;
    }
    if (compose_key_help_row(code)) {
        message_list_row(help_row, false);
    } else {
        // a billentyű neve a sor pufferében
        write_key_name(help_row, code);
        message_format(text_help_unknown_character, help_row, NULL, 0);
    }
    return false;
}

void execute_help_command(void)
{
    if (show_help()) {
        close_temporary_window();
    }
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#endif

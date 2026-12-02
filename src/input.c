#include "input.h"

#include <stddef.h>

#include "platform/charset.h"
#include "platform/key.h"
#include "platform/screen.h"
#include "message.h"
#include "pack.h"
#include "texts.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

#define INPUT_CURSOR (' ' + INVERSE_OFFSET)    // inverz szóköz

static uint8_t field_x;
static uint8_t field_y;

static void start_field(void)
{
    field_x = get_screen_cursor_x();
    field_y = get_screen_cursor_y();
}

// a mező a sor végén a következő sor elején folytatódik
static void put_field_character(uint8_t index, uint8_t character)
{
    uint8_t x = field_x + index;
    put_screen_character(x % SCREEN_WIDTH, field_y + x / SCREEN_WIDTH, character);
}

static bool is_printable(uint8_t code)
{
    return code >= GLYPH_FIRST && code <= GLYPH_LAST;
}

bool input_text(char *buffer, uint8_t max_length, uint8_t last_row)
{
    start_field();

    // a kurzor helye is a mezőhöz tartozik
    uint16_t capacity = (last_row - field_y + 1) * SCREEN_WIDTH - field_x;
    if (max_length + 1 > capacity) {
        max_length = capacity - 1;
    }

    uint8_t length = 0;

    while (true) {
        put_field_character(length, INPUT_CURSOR);
        uint8_t code = wait_for_key();
        put_field_character(length, ' ');

        if (code == KEY_RETURN) {
            buffer[length] = 0;
            return true;
        }

        if (code == KEY_ESCAPE) {
            buffer[0] = 0;
            return false;
        }

        // a törölt karakter helyére a kurzor kerül
        if (code == KEY_DELETE) {
            if (length) {
                length--;
            }
        } else if (is_printable(code) && length < max_length) {
            buffer[length] = code;
            put_field_character(length, code);
            length++;
        }
    }
}

bool ask_text(const char *prompt, char *buffer, uint8_t max_length)
{
    message_prompt_with_input_space(prompt, max_length + 1);

    bool answered = input_text(buffer, max_length, MESSAGE_ROW + MESSAGE_ROW_COUNT - 1);
    message_clear();
    return answered;
}

uint8_t ask_key(const char *prompt)
{
    message_prompt(prompt);

    uint8_t code = wait_for_key();

    if (code == KEY_ESCAPE) {
        message_clear();
        return code;
    }

    if (is_printable(code)) {
        message_reserve_input_space(1);
        start_field();
        put_field_character(0, code);
    }

    return code;
}

void write_key_name(char *name, uint8_t code)
{
    if (code < ' ') {
        name[0] = '^';
        name[1] = code + '@';
        name[2] = 0;
    } else if (code == KEY_DELETE) {
        name[0] = '^';
        name[1] = '?';
        name[2] = 0;
    } else {
        name[0] = code;
        name[1] = 0;
    }
}

uint8_t ask_pack_item(const char *purpose, uint8_t filter)
{
    while (true) {
        message_prompt_format(text_which_object, purpose);
        uint8_t code = wait_for_key();
        message_clear();

        if (code == KEY_ESCAPE) return ITEM_CHOICE_ESCAPED;
        if (code == '*') {
            if (!show_pack_list(filter)) return ITEM_CHOICE_NOTHING_APPROPRIATE;
            continue;
        }

        uint8_t index = find_pack_item_by_letter(code);
        if (index != NO_ITEM) return index;

        char name[KEY_NAME_SIZE];
        write_key_name(name, code);
        message_format(text_not_valid_item, name, NULL, 0);
    }
}

#pragma optimize(pop)

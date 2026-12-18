#include "input.h"

#include <stddef.h>
#include <string.h>

#include "platform/charset.h"
#include "platform/key.h"
#include "platform/low_memory.h"
#include "platform/screen.h"
#include "message.h"
#include "pack.h"
#include "texts.h"

#define INPUT_CURSOR (' ' + INVERSE_OFFSET)    // inverz szóköz

// a ritkán futó bekérések (input_option_text, ask_yes_or_no) a kiadásban a beállítások menüje mellett, a $03D2-től vannak
// (low_memory.h), mert a fő régióban nem fértek el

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

#ifdef HAS_SAVE_AND_RESTORE
    static bool is_file_name_field;             // ask_file_name állítja be a bekérés idejére
#endif

static const char *field_value;                 // ask_text_with_value állítja be a bekérés idejére: a mező helyén látszó érték

#ifdef HAS_OPTIONS_MENU
    static bool is_back_key_allowed;            // input_option_text állítja be a bekérés idejére: az üres mezőben a `-` FIELD_BACK
#endif

// a leütés a mezőbe írható: kiírható, és a fájlnév mezőjében nem a lemezegység parancsainak jele
static bool is_accepted_in_field(uint8_t code)
{
    #ifdef HAS_SAVE_AND_RESTORE
        if (is_file_name_field && strchr(FILE_NAME_REFUSED_CHARACTERS, code)) return false;
    #endif
    return is_printable(code);
}

// a mező bekérése (input_text); FIELD_
static uint8_t read_field(char *buffer, uint8_t max_length, uint8_t last_row)
{
    start_field();

    // a kurzor helye is a mezőhöz tartozik
    uint16_t capacity = (last_row - field_y + 1) * SCREEN_WIDTH - field_x;
    if (max_length + 1 > capacity) {
        max_length = capacity - 1;
    }

    uint8_t length = 0;

    // a field_value a mező helyén, a kurzor az első betűjén; az első leütés letörli
    uint8_t shown_length = 0;
    if (field_value) {
        while (field_value[shown_length]) {
            put_field_character(shown_length, field_value[shown_length]);
            shown_length++;
        }
    }

    while (true) {
        put_field_character(length, shown_length ? field_value[0] + INVERSE_OFFSET : INPUT_CURSOR);
        uint8_t code = wait_for_key();
        while (shown_length) {
            put_field_character(--shown_length, ' ');
        }
        put_field_character(length, ' ');

        if (code == KEY_RETURN) {
            buffer[length] = 0;
            // ha nem írtak be semmit, az érték marad
            if (field_value && length == 0) {
                strcpy(buffer, field_value);
            }
            return FIELD_ACCEPTED;
        }

        if (code == KEY_ESCAPE) {
            buffer[0] = 0;
            return FIELD_ESCAPED;
        }

        #ifdef HAS_OPTIONS_MENU
            if (code == '-' && is_back_key_allowed && length == 0) {
                buffer[0] = 0;
                return FIELD_BACK;
            }
        #endif

        // a törölt karakter helyére a kurzor kerül
        if (code == KEY_DELETE) {
            if (length) {
                length--;
            }
        } else if (is_accepted_in_field(code) && length < max_length) {
            buffer[length] = code;
            put_field_character(length, code);
            length++;
        }
    }
}

bool input_text(char *buffer, uint8_t max_length, uint8_t last_row)
{
    return read_field(buffer, max_length, last_row) == FIELD_ACCEPTED;
}

#ifdef HAS_OPTIONS_MENU
    #pragma code(LOW_MEMORY_CODE)
    uint8_t input_option_text(char *buffer, uint8_t max_length, const char *value, bool is_file_name)
    {
        field_value = value;
        is_back_key_allowed = true;
        is_file_name_field = is_file_name;
        uint8_t result = read_field(buffer, max_length, get_screen_cursor_y());
        field_value = NULL;
        is_back_key_allowed = false;
        is_file_name_field = false;
        return result;
    }
    #pragma code(code)
#endif

bool ask_text(const char *prompt, char *buffer, uint8_t max_length)
{
    message_prompt_with_input_space(prompt, max_length + 1);

    bool answered = input_text(buffer, max_length, MESSAGE_ROW + MESSAGE_ROW_COUNT - 1);
    message_clear();
    return answered;
}

bool ask_text_with_value(const char *prompt, char *buffer, uint8_t max_length, const char *value)
{
    field_value = value;
    bool answered = ask_text(prompt, buffer, max_length);
    field_value = NULL;
    return answered;
}

#ifdef HAS_SAVE_AND_RESTORE
    #pragma code(LOW_MEMORY_CODE)
    uint8_t ask_yes_or_no(const char *question, const char *first_text)
    {
        while (true) {
            message_prompt_format(question, first_text);
            uint8_t code = wait_for_key_and_clear_message();
            if (code == 'Y' || code == 'N') {
                code += 'a' - 'A';
            }
            if (code == 'y' || code == 'n' || code == KEY_ESCAPE) return code;
            message(text_please_answer_y_or_n);
        }
    }
    #pragma code(code)

    bool ask_file_name(char *buffer)
    {
        is_file_name_field = true;
        bool answered = ask_text(text_file_name, buffer, MAX_FILE_NAME_LENGTH);
        is_file_name_field = false;
        return answered;
    }
#endif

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

// a kérdésre adott leütés; a nézőablak billentyűi nem válaszok, ezekre a kérdés marad; utána a sáv üres
static uint8_t wait_for_answer_key(void)
{
    uint8_t code;
    do {
        code = wait_for_key();
    } while (is_view_window_key(code));
    message_clear();
    return code;
}

#ifdef HAS_HELP
    uint8_t ask_symbol(const char *prompt)
    {
        message_prompt(prompt);
        return wait_for_answer_key();
    }
#endif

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
        uint8_t code = wait_for_answer_key();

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

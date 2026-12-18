#include "options_menu.h"

#ifdef HAS_OPTIONS_MENU

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "platform/charset.h"
#include "platform/disk.h"
#include "platform/key.h"
#include "platform/code_under_kernal.h"
#include "platform/low_memory.h"
#include "platform/screen.h"
#include "input.h"
#include "num.h"
#include "text_list.h"
#include "view.h"

// a menü a címképernyőről és a játékból is indul: a kiadásban a $03D2-től (low_memory.h), a kódja, a táblái és a szövegei is; a
// tesztprogramokban ez a régió nincs, ott a kód és a szövegek a KERNAL ROM alatt, a táblák a fő régióban; lemezműveletet nem hív
#ifdef DEVMODE
    #define OPTIONS_MENU_CODE  code_under_kernal
    #define OPTIONS_MENU_DATA  data
    #define OPTIONS_MENU_BSS   bss
#else
    #define OPTIONS_MENU_CODE  LOW_MEMORY_CODE
    #define OPTIONS_MENU_DATA  LOW_MEMORY_DATA
    #define OPTIONS_MENU_BSS   LOW_MEMORY_BSS
#endif

// a menü sorai: a logikai opcióé az OPTION_ bitje, a többié egy saját kód
#define ROW_INVENTORY  0x10                     // inven: választás betűvel
#define ROW_NAME       0x11                     // a szöveges opciók és a device: mező
#define ROW_FRUIT      0x12
#define ROW_FILE       0x13
#define ROW_DEVICE     0x14

#pragma code(OPTIONS_MENU_CODE)
#pragma data(OPTIONS_MENU_DATA)
#pragma bss(OPTIONS_MENU_BSS)

#if (OPTION_FOLLOW_PASSAGES | OPTION_JUMP_TO_RUN_END | OPTION_TOMBSTONE | OPTION_FLUSH) >= ROW_INVENTORY
    #error "egy logikai opció bitje ütközik a menü saját sorkódjaival"
#endif

// a menü sorainak neve, az option_rows sorrendjében
static const char *const option_names[] = {
    "Flush typeahead",
    "Jump to end of run",
    "Follow corridors",
    "Tombstone at death",
    "Inventory style",
    "Name",
    "Fruit",
    "Save file",
    "Disk device",
};

// a logikai opció értéke: hamis, igaz
static const char *const flag_value_names[2] = { "False", "True" };

// az inven opció értékei, az INVENTORY_ sorrendjében
static const char *const inventory_style_names[INVENTORY_STYLE_COUNT] = { "Clear", "Overwrite", "Slow" };

// a választós sorok bekérésekor a sor végén
#define TRUE_OR_FALSE_TEXT            "(T or F)"
#define OVERWRITE_SLOW_OR_CLEAR_TEXT  "(O, S, or C)"

// az option_names sorrendjében
static const uint8_t option_rows[] = {
    OPTION_FLUSH,
    OPTION_JUMP_TO_RUN_END,
    OPTION_FOLLOW_PASSAGES,
    OPTION_TOMBSTONE,
    ROW_INVENTORY,
    ROW_NAME,
    ROW_FRUIT,
    ROW_FILE,
    ROW_DEVICE,
};

static_assert(sizeof(option_rows) == OPTIONS_MENU_ROW_COUNT, "a menü sorai nem egyeznek az OPTIONS_MENU_ROW_COUNT-tal");
static_assert(sizeof(option_names) / sizeof(option_names[0]) == OPTIONS_MENU_ROW_COUNT, "a menü sorainak neve nem egyezik az OPTIONS_MENU_ROW_COUNT-tal");

#if OPTIONS_MENU_ROW_COUNT > SCREEN_HEIGHT - 1
    #error "a beállítások menüje nem fér el a képernyőn a TEXT_PRESS_SPACE sora fölött"
#endif

// az inven opció betűi, az INVENTORY_ sorrendjében
#define INVENTORY_STYLE_KEYS  "cos"

static_assert(sizeof(INVENTORY_STYLE_KEYS) - 1 == INVENTORY_STYLE_COUNT, "az inven opció betűi nem egyeznek az INVENTORY_STYLE_COUNT-tal");

// a device mezője: legfeljebb ennyi jegy
#define DEVICE_LENGTH_MAX  2

#if LAST_DISK_DEVICE > 99
    #error "a device mezője két jegyű"
#endif

#pragma bss(buffers)
static char row_text[SCREEN_WIDTH + 1];         // a mező bekérése
static char device_text[FORMAT_BUFFER_SIZE];    // a device mezőjében látszó érték
#pragma bss(OPTIONS_MENU_BSS)

// a legutóbb kirajzolt sor értékének első oszlopa, és az utána következő oszlop
static uint8_t value_column;
static uint8_t value_end_column;

// a választós sor (logikai, inven) értékének szövege
static const char *get_choice_value(uint8_t row)
{
    if (row == ROW_INVENTORY) return inventory_style_names[options.inventory_style];
    return flag_value_names[(options.flags & row) != 0];
}

// a szöveges sor (name, fruit, file) opciója
static char *get_option_text(uint8_t row)
{
    if (row == ROW_NAME) return options.player_name;
    if (row == ROW_FRUIT) return options.fruit_name;
    return options.save_file_name;
}

// a szöveges sor (name, fruit, file) mezőjének hossza
static uint8_t get_option_text_length_max(uint8_t row)
{
    if (row == ROW_NAME) return PLAYER_NAME_LENGTH_MAX;
    if (row == ROW_FRUIT) return FRUIT_NAME_LENGTH_MAX;
    return MAX_FILE_NAME_LENGTH;
}

// az index. sor a 0. oszloptól: „<név>: <érték>”, a sor többi része üres; beállítja a value_column-t és a value_end_column-t
static void draw_option_row(uint8_t index)
{
    uint8_t row = option_rows[index];
    set_screen_cursor(0, index);
    put_text(option_names[index]);
    put_text(": ");
    value_column = get_screen_cursor_x();

    if (row <= ROW_INVENTORY) {
        put_text(get_choice_value(row));
    } else if (row == ROW_DEVICE) {
        put_int(options.disk_device, 0);
    } else {
        put_text(get_option_text(row));
    }
    value_end_column = get_screen_cursor_x();
    clear_to_row_end();
}

// a választós sor (logikai, inven) bekérése a kirajzolt sorban (draw_option_row): a választható betűk az érték után, a kurzor az
// érték első betűjén (inverz); FIELD_
static uint8_t edit_choice_row(uint8_t index)
{
    uint8_t row = option_rows[index];
    set_screen_cursor(value_end_column + 1, index);
    put_text(row == ROW_INVENTORY ? OVERWRITE_SLOW_OR_CLEAR_TEXT : TRUE_OR_FALSE_TEXT);

    while (true) {
        put_screen_character(value_column, index, get_choice_value(row)[0] + INVERSE_OFFSET);

        uint8_t code = wait_for_key();
        if (code == KEY_RETURN) return FIELD_ACCEPTED;
        if (code == KEY_ESCAPE) return FIELD_ESCAPED;
        if (code == '-') return FIELD_BACK;

        // nagybetűvel is
        code |= 'a' - 'A';
        if (row == ROW_INVENTORY) {
            const char *key = strchr(INVENTORY_STYLE_KEYS, code);
            if (key) {
                options.inventory_style = key - INVENTORY_STYLE_KEYS;
                return FIELD_ACCEPTED;
            }
        } else if (code == 't') {
            options.flags |= row;
            return FIELD_ACCEPTED;
        } else if (code == 'f') {
            options.flags &= ~row;
            return FIELD_ACCEPTED;
        }
    }
}

// a device mezőjének szövege: a szám, ha legfeljebb DEVICE_LENGTH_MAX jegyből áll, különben 0
static uint8_t parse_device(const char *text)
{
    uint8_t device = 0;
    uint8_t length = 0;
    while (text[length]) {
        char digit = text[length];
        if (digit < '0' || digit > '9' || length == DEVICE_LENGTH_MAX) return 0;
        device = device * 10 + (digit - '0');
        length++;
    }
    return device;
}

// a mezős sor (name, fruit, file, device) bekérése a kirajzolt sorban (draw_option_row), az érték helyén; FIELD_
static uint8_t edit_field_row(uint8_t index)
{
    uint8_t row = option_rows[index];
    set_screen_cursor(value_column, index);

    if (row == ROW_DEVICE) {
        format_int(device_text, options.disk_device, 0);
        uint8_t result = input_option_text(row_text, DEVICE_LENGTH_MAX, device_text, false);
        if (result == FIELD_ACCEPTED) {
            uint8_t device = parse_device(row_text);
            if (device >= FIRST_DISK_DEVICE && device <= LAST_DISK_DEVICE) {
                options.disk_device = device;
            }
        }
        return result;
    }

    char *text = get_option_text(row);
    uint8_t result = input_option_text(row_text, get_option_text_length_max(row), text, row == ROW_FILE);
    if (result == FIELD_ACCEPTED) {
        strcpy(text, row_text);
    }
    return result;
}

void show_options_menu(void)
{
    screen_clear();
    for (uint8_t index = 0; index < OPTIONS_MENU_ROW_COUNT; index++) {
        draw_option_row(index);
    }

    uint8_t index = 0;
    while (index < OPTIONS_MENU_ROW_COUNT) {
        draw_option_row(index);
        uint8_t result = option_rows[index] <= ROW_INVENTORY ? edit_choice_row(index) : edit_field_row(index);
        // a bekérés jelei (a választható betűk, a kurzor) eltűnnek, és az új érték látszik
        draw_option_row(index);

        if (result == FIELD_ESCAPED) break;
        if (result == FIELD_ACCEPTED) {
            index++;
        } else if (index > 0) {
            index--;
        }
    }

    wait_for_space_on_bottom_row();
}

void execute_options_command(void)
{
    show_options_menu();
    close_temporary_window();
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#endif

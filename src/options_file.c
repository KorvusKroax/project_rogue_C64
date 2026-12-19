#include "options_file.h"

#ifdef HAS_OPTIONS_MENU

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/disk.h"
#include "platform/key.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "platform/startup_code.h"
#include "message.h"
#include "text_list.h"
#include "texts.h"

#define OPTIONS_FILE_NAME  "rogue.cfg"

// a fájl tartalma (10.7): a formátumverzió, utána a beállításblokk; a logikai opciók az OPTION_ bitek, a szövegek nullával lezártak
struct OptionsFile {
    uint8_t        format_version;              // OPTIONS_FILE_FORMAT_VERSION
    struct Options options;
};

// a játékban csak induláskor fut, ezért az indítókódban van; a tesztprogramokban a fő régióban, hogy a tesztek is hívhassák
#ifdef TEST_PROGRAM
    #define LOAD_OPTIONS_FILE_CODE  code
    #define LOAD_OPTIONS_FILE_DATA  data
#else
    #define LOAD_OPTIONS_FILE_CODE  startup_code
    #define LOAD_OPTIONS_FILE_DATA  startup_code
#endif

#pragma code(LOAD_OPTIONS_FILE_CODE)
#pragma data(LOAD_OPTIONS_FILE_DATA)

// a buffers szakaszban ($C400-$C7FF, platform.c): induláskor a szövegek betöltése után már szabad
#pragma bss(buffers)
static struct OptionsFile read_options_file;
#pragma bss(bss)

// a text első size bájtja között van lezáró nulla
static bool is_text_terminated(const char *text, uint8_t size)
{
    for (uint8_t position = 0; position < size; position++) {
        if (text[position] == 0) return true;
    }
    return false;
}

void load_options_file(void)
{
    uint16_t length = 0;
    bool is_opened = open_sequential_file_for_reading(OPTIONS_FILE_NAME, get_game_device());
    if (is_opened) {
        length = read_file((char *)&read_options_file, sizeof(read_options_file));
    }
    bool is_complete = is_opened && length == sizeof(read_options_file) && is_file_end_reached();
    // a lemezhiba is csak annyit jelent, hogy az eddigi beállítások maradnak
    close_sequential_file();
    if (!is_complete || read_options_file.format_version != OPTIONS_FILE_FORMAT_VERSION) return;

    const struct Options *read_options = &read_options_file.options;
    if (read_options->inventory_style >= INVENTORY_STYLE_COUNT) return;
    if (read_options->disk_device < FIRST_DISK_DEVICE || read_options->disk_device > LAST_DISK_DEVICE) return;
    if (!is_text_terminated(read_options->player_name, PLAYER_NAME_SIZE)) return;
    if (!is_text_terminated(read_options->fruit_name, FRUIT_NAME_SIZE)) return;
    if (!is_text_terminated(read_options->save_file_name, SAVE_FILE_NAME_SIZE)) return;
    options = *read_options;
}

#pragma code(code)
#pragma data(data)

// a mentés csak a címképernyőről indított menü után fut, ezért a játékban a title fájlban van; a tesztprogramokban a fő régióban
#ifdef DEVMODE
    #define SAVE_OPTIONS_FILE_CODE  code
    #define SAVE_OPTIONS_FILE_DATA  data
#else
    #define SAVE_OPTIONS_FILE_CODE  title_code
    #define SAVE_OPTIONS_FILE_DATA  title_data
#endif

#pragma code(SAVE_OPTIONS_FILE_CODE)
#pragma data(SAVE_OPTIONS_FILE_DATA)

#define SAVE_OPTIONS_TEXT  "save options to disk? "
#define SAVING_TEXT        "saving..."

// tömbként, mert az egyszerű állandónak az Oscar64 nem ad címet
static const uint8_t options_file_format_version[1] = { OPTIONS_FILE_FORMAT_VERSION };

void ask_to_save_options_file(void)
{
    // a kérdés a menü alatt, a 24. sorban, mert az üzenetsáv sorában a menü első sora áll; más billentyű nem csinál semmit
    set_screen_cursor(0, SCREEN_HEIGHT - 1);
    put_text(SAVE_OPTIONS_TEXT);
    uint8_t code = 0;
    while (code != 'y' && code != 'n' && code != KEY_ESCAPE) {
        code = wait_for_key();
        if (code == 'Y' || code == 'N') {
            code += 'a' - 'A';
        }
    }
    if (code != 'y') return;
    // a felirat a kérdés helyén utána is marad: a hibát jelző TEXT_PRESS_SPACE, illetve a címképernyő váltja fel
    show_disk_status(DISK_STATUS_BOTTOM_ROW, SAVING_TEXT);

    // a felülírás előtt a régi fájl törlése (10.7); a hiányzó fájl nem hiba; a megnyitás és az írás hibája a lezáráskor derül ki
    uint8_t device = get_game_device();
    bool is_saved = delete_file(OPTIONS_FILE_NAME, device);
    bool is_opened = false;
    if (is_saved) {
        is_opened = open_sequential_file_for_writing(OPTIONS_FILE_NAME, device);
        write_file((const char *)options_file_format_version, sizeof(options_file_format_version));
        write_file((const char *)&options, sizeof(options));
        is_saved = close_sequential_file();
    }
    if (is_saved) return;

    // a hiba szövege az üzenetsávba kerül, a menü első sora helyére, ezért előbb a képernyő törlése; a szöveg a fájl törlése előtt,
    // mert az felülírja
    screen_clear();
    message_format(text_disk_error, get_disk_error_text(), NULL, 0);
    // a félig írt fájl ne maradjon a lemezen
    if (is_opened) {
        delete_file(OPTIONS_FILE_NAME, device);
    }
    wait_for_space_on_bottom_row();
    message_clear();
}

#pragma code(code)
#pragma data(data)

#endif

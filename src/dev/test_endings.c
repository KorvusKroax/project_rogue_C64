#include "tests.h"

#include <stdbool.h>
#include <stdint.h>

#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../platform/screen_module.h"
#include "../death_screen.h"

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

// a fő régió egy változója, amelyet a betöltés nem írhat felül
#define MAIN_REGION_MARKER  0xa5

// ideiglenes, a sírkőig: a death fájl képernyőjének egyetlen sora (death_screen.c)
#define DEATH_SCREEN_TEXT  "rest in peace"
#define DEATH_SCREEN_ROW   8

static volatile uint8_t main_region_marker;

static bool is_screen_row_starting_with(uint8_t row, const char *text)
{
    for (uint8_t x = 0; *text; x++, text++) {
        if (get_screen_character(x, row) != *text) return false;
    }
    return true;
}

int test_death_module(uint16_t i)
{
    main_region_marker = MAIN_REGION_MARKER;
    save_test_program_screen();

    load_screen_module(DEATH_MODULE_FILE_NAME);
    show_death_screen();
    bool is_drawn = is_screen_row_starting_with(DEATH_SCREEN_ROW, DEATH_SCREEN_TEXT);
    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    // ha a raszter-IRQ nem fut, itt megáll, és a tesztprogram nem ér véget
    wait_for_next_frame();

    restore_test_program_screen();
    return is_drawn && is_kernal_out && main_region_marker == MAIN_REGION_MARKER;
}

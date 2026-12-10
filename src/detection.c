#include "detection.h"

#include <stdbool.h>
#include <stddef.h>

#include "platform/code_under_kernal.h"
#include "platform/screen.h"
#include "message.h"
#include "state.h"
#include "view.h"

// a KERNAL ROM alatt, mert ritkán fut, és a fő régióban nincs hely; lemezműveletet nem hív
#pragma code(code_under_kernal)
#pragma data(code_under_kernal)

// a most mutatott fél első oszlopa, és hány jel esett bele
static uint8_t half_first_x;
static uint8_t half_mark_count;

void draw_detection_mark(uint8_t x, uint8_t y, uint8_t character)
{
    if (x < half_first_x || x >= half_first_x + SCREEN_WIDTH) return;

    put_screen_character(x - half_first_x, y, character);
    half_mark_count++;
}

// a térképterület törlése a képernyőn
static void clear_map_area(void)
{
    for (uint8_t y = MAP_TOP_ROW; y < MAP_TOP_ROW + MAP_ROWS; y++) {
        set_screen_cursor(0, y);
        clear_to_row_end();
    }
}

void show_detection_screen(void (*draw_marks)(void), const char *text)
{
    open_temporary_window();

    // az üzenet az első megjelenő félnél, utána csak a --More--
    const char *half_text = text;
    for (uint8_t first_x = 0; first_x < MAP_COLUMNS; first_x += SCREEN_WIDTH) {
        clear_map_area();
        half_first_x = first_x;
        half_mark_count = 0;
        draw_marks();
        if (half_mark_count == 0) continue;

        message_and_wait_for_more(half_text);
        half_text = NULL;
    }

    close_temporary_window();
}

#pragma code(code)
#pragma data(data)

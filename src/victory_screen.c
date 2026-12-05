#include "victory_screen.h"

#include <stdint.h>

#include "platform/key.h"
#include "platform/screen.h"
#include "platform/screen_module.h"

#pragma code(victory_code)
#pragma data(victory_data)
#pragma bss(victory_bss)

#define VICTORY_ROW_COUNT          25
#define VICTORY_INVERSE_ROW_COUNT  19           // a felirat az üres soraival és a "Congratulations..." két sora, a teljes sorszélességben
#define INVERSE                    0x80         // a put_screen_character jeléhez adva inverz

#if VICTORY_ROW_COUNT != SCREEN_HEIGHT
    #error "a győzelmi képernyő nem pontosan a képernyő magassága"
#endif

static const char *const victory_rows[VICTORY_ROW_COUNT] = {
    "",
    "           @   @",
    "           @   @",
    "           @   @  @@@  @   @",
    "            @@@@ @   @ @   @",
    "               @ @   @ @   @",
    "           @   @ @   @ @  @@",
    "            @@@   @@@   @@ @",
    "",
    " @   @           @         @@@  @     @",
    " @@ @@           @          @   @     @",
    " @ @ @  @@@   @@@@  @@@     @  @@@    @",
    " @   @     @ @   @ @   @    @   @     @",
    " @   @  @@@@ @   @ @@@@@    @   @     @",
    " @   @ @   @ @   @ @        @   @  @",
    " @   @  @@@@  @@@@  @@@    @@@   @@   @",
    "",
    "   Congratulations, you have made it",
    "          to the light of day!",
    "",
    "You have joined the elite ranks of those",
    "who have escaped the Dungeons of Doom",
    "alive. You journey home and sell all",
    "your loot at a great profit and are",
    "admitted to the Fighters' Guild.",
};

// a sor inverzen, a sor végéig kitöltve
static void put_inverse_row(uint8_t y, const char *text)
{
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        char character = ' ';
        if (*text) {
            character = *text;
            text++;
        }
        put_screen_character(x, y, character | INVERSE);
    }
}

void show_victory_screen(void)
{
    screen_clear();
    for (uint8_t y = 0; y < VICTORY_ROW_COUNT; y++) {
        if (y < VICTORY_INVERSE_ROW_COUNT) {
            put_inverse_row(y, victory_rows[y]);
        } else {
            set_screen_cursor(0, y);
            put_text(victory_rows[y]);
        }
    }
    while (wait_for_key() != ' ') {}
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

#include "charset.h"

#include <c64/memmap.h>

#include "startup_code.h"

// a gyári kisbetűs készlet a ROM-ban
#define CHAR_ROM   ((volatile uint8_t *)0xD800)
#define NOT_IN_ROM 255

#pragma code(startup_code)
#pragma data(startup_code)

// a ROM-ból hiányzó jelek képe, kódsorrendben, jelenként 8 sor
static const uint8_t own_glyphs[] = {

    // '#' (35)
    0b01101100,
    0b01101100,
    0b11111110,
    0b01101100,
    0b11111110,
    0b01101100,
    0b01101100,
    0b00000000,

    // '\' (92)
    0b01000000,
    0b01100000,
    0b00110000,
    0b00011000,
    0b00001100,
    0b00000110,
    0b00000010,
    0b00000000,

    // '^' (94)
    0b00011000,
    0b00111100,
    0b01100110,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,

    // '_' (95)
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b11111110,

    // '`' (96)
    0b00110000,
    0b00011000,
    0b00001100,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,

    // '{' (123)
    0b00001100,
    0b00011000,
    0b00011000,
    0b00110000,
    0b00011000,
    0b00011000,
    0b00001100,
    0b00000000,

    // '|' (124)
    0b00011000,
    0b00011000,
    0b00011000,
    0b00011000,
    0b00011000,
    0b00011000,
    0b00011000,
    0b00000000,

    // '}' (125)
    0b00110000,
    0b00011000,
    0b00011000,
    0b00001100,
    0b00011000,
    0b00011000,
    0b00110000,
    0b00000000,

    // '~' (126)
    0b00000000,
    0b00000000,
    0b01110110,
    0b11011100,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,

    // 'á' (GLYPH_ACUTE_A, 127): a ROM 'a'-ja, fölötte ékezet
    0b00001100,
    0b00011000,
    0b00111100,
    0b00000110,
    0b00111110,
    0b01100110,
    0b00111110,
    0b00000000,
};

// az ASCII-jel helye a ROM-ban
static uint8_t rom_index(uint8_t ch)
{
    if (ch == '@') return 0;
    if (ch == '[') return 27;
    if (ch == ']') return 29;
    if (ch == '#') return NOT_IN_ROM;
    if (ch >= 'a' && ch <= 'z') return ch - 96;
    if (ch <= 'Z') return ch;
    return NOT_IN_ROM;
}

void charset_load(volatile uint8_t *target)
{
    const uint8_t *own = own_glyphs;

    uint8_t memory_configuration = mmap_set(MMAP_CHAR_ROM);
    for (uint8_t ch = 0; ch < GLYPH_COUNT; ch++) {
        uint8_t index = rom_index(ch);
        for (uint8_t row = 0; row < GLYPH_BYTES; row++) {
            uint8_t bits = 0;
            if (ch >= GLYPH_FIRST && ch <= GLYPH_IMAGE_LAST) {
                bits = index == NOT_IN_ROM ? *own++ : CHAR_ROM[index * GLYPH_BYTES + row];
            }
            *target++ = bits;
        }
    }
    mmap_set(memory_configuration);
}

#pragma code(code)
#pragma data(data)

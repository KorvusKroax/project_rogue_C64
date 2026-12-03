#include "num.h"

#include <stdbool.h>

#define CAPPED_BYTES 3                                  // a telített érték ennyi bájton elfér (pl. a ranglistafájlban)
#define CAPPED_MAX   ((1UL << (CAPPED_BYTES * 8)) - 1)  // 16777215

// méretre fordítva, a hely miatt: a kör és a szintgenerálás idejét főleg a térkép elérői (map.c) adják, azok -O2-vel fordulnak
#pragma optimize(push)
#pragma optimize(size, outline)

uint16_t calculate_distance_squared(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
    // két oszlop (sor) különbsége előjelesen 8 biten is elfér (state.h)
    int8_t offset_x = x2 - x1;
    int8_t offset_y = y2 - y1;

    return offset_x * offset_x + offset_y * offset_y;
}

uint32_t capped_add(uint32_t a, uint32_t b)
{
    uint32_t sum = a + b;
    return sum > CAPPED_MAX ? CAPPED_MAX : sum;
}

uint32_t capped_sub(uint32_t a, uint32_t b)
{
    return b > a ? 0 : a - b;
}

static const uint32_t powers_of_ten[FORMAT_DIGITS_MAX] = {
    1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1
};

uint8_t format_int(char *out, int32_t number, int8_t width)
{
    char text[FORMAT_WIDTH_MAX];
    uint8_t length = 0;
    bool started = false;

    // a -2147483648 ellentettje előjelesen nem ábrázolható, előjel nélkül igen
    uint32_t value = number;
    if (number < 0) {
        text[length++] = '-';
        value = 0 - value;
    }

    for (uint8_t power_index = 0; power_index < FORMAT_DIGITS_MAX; power_index++) {
        char digit = '0';
        while (value >= powers_of_ten[power_index]) {
            value -= powers_of_ten[power_index];
            digit++;
        }

        if (digit != '0' || power_index == FORMAT_DIGITS_MAX - 1) {
            started = true;
        }
        if (started) {
            text[length++] = digit;
        }
    }

    uint8_t field_width = width < 0 ? -width : width;
    if (field_width > FORMAT_WIDTH_MAX) {
        field_width = FORMAT_WIDTH_MAX;
    }

    uint8_t padding = field_width > length ? field_width - length : 0;
    uint8_t out_index = 0;

    if (width > 0) {
        while (padding > 0) {
            out[out_index++] = ' ';
            padding--;
        }
    }
    for (uint8_t i = 0; i < length; i++) {
        out[out_index++] = text[i];
    }
    while (padding > 0) {
        out[out_index++] = ' ';
        padding--;
    }
    out[out_index] = 0;

    return out_index;
}

#pragma optimize(pop)

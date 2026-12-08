#include "robot.h"

#include "test_runner.h"

#include "../platform/key.h"

// a robot véletlenszámai: 16 bites xorshift (7, 9, 8); a 0 állapot nem fordulhat elő, mert abból nem jön ki
static uint16_t robot_random_state;

static uint8_t choose_robot_number(uint8_t range)
{
    robot_random_state ^= robot_random_state << 7;
    robot_random_state ^= robot_random_state >> 9;
    robot_random_state ^= robot_random_state << 8;
    return (uint8_t)(robot_random_state % range);
}

void start_robot(uint32_t seed)
{
    robot_random_state = (uint16_t)seed ^ (uint16_t)(seed >> 16);
    if (robot_random_state == 0) {
        robot_random_state = 1;
    }
}

// a leütések: a nyolc irány, a szóköz és az ESC; ezekkel minden kérdés lezárul: a --More-- és a „press space” a szóközre, a
// tárgy-, irány- és szövegkérdés az ESC-re, a parancsbeolvasásnál mindkettő ingyenes, üres parancs
static const uint8_t robot_keys[] = { 'h', 'j', 'k', 'l', 'y', 'u', 'b', 'n', ' ', KEY_ESCAPE };

#define ROBOT_KEY_COUNT  (sizeof(robot_keys) / sizeof(robot_keys[0]))

uint8_t choose_robot_key(void)
{
    if (read_key() == KEY_ESCAPE) {
        end_test_program(true);
    }

    return robot_keys[choose_robot_number(ROBOT_KEY_COUNT)];
}

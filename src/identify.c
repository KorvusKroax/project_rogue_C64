#include "identify.h"

#ifdef HAS_HELP

#include <stdint.h>

#include "platform/key.h"
#include "platform/platform.h"
#include "input.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "texts.h"

// a jelek a text_symbol_descriptions sorrendjében
static const uint8_t identified_symbols[] = {
    CHAR_WALL_VERTICAL, CHAR_WALL_HORIZONTAL, CHAR_GOLD, CHAR_STAIRS, CHAR_DOOR, CHAR_FLOOR, CHAR_PLAYER, CHAR_PASSAGE, CHAR_TRAP,
    CHAR_POTION, CHAR_SCROLL, CHAR_FOOD, CHAR_WEAPON, CHAR_SOLID_ROCK, CHAR_ARMOR, CHAR_AMULET, CHAR_RING, CHAR_STICK,
};

static_assert(sizeof(identified_symbols) == IDENTIFIED_SYMBOL_COUNT, "a jel magyarázatának jelei nem egyeznek az IDENTIFIED_SYMBOL_COUNT-tal");

void execute_identify_symbol_command(void)
{
    uint8_t code = ask_symbol(text_identify_symbol_prompt);
    if (code == KEY_ESCAPE) return;

    // a szörnyek nevei a betűjük sorrendjében; a nem nagybetű kódjából kivonva az index túlcsordul, és nem lesz kisebb a számuknál
    uint8_t monster_index = code - 'A';
    const char *description;
    if (monster_index < MONSTER_TYPE_COUNT) {
        description = get_text_from_table(text_monster_names, monster_index);
    } else {
        // a nem ismert jelre az index IDENTIFIED_SYMBOL_COUNT: az utolsó leírás, az „unknown character”
        uint8_t index = 0;
        while (index < IDENTIFIED_SYMBOL_COUNT && identified_symbols[index] != code) {
            index++;
        }
        description = get_text_from_table(text_symbol_descriptions, index);
    }

    char name[KEY_NAME_SIZE];
    write_key_name(name, code);
    message_format(text_identify_symbol_answer, name, description, 0);
}

#endif

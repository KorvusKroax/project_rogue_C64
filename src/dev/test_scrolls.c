#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/key.h"
#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../scrolls.h"
#include "../state.h"
#include "../view.h"

// a játékos helye: a mellette álló szörny látszik
#define SCROLL_PLAYER_X  10
#define SCROLL_PLAYER_Y  (MAP_TOP_ROW + 2)

#define SCROLL_TEST_MONSTER  'Z'

// a próbák előtt: a kezdőértékű játékos az 1. mélységen, üres térképen és látott térképpel, üres csomaggal, szörny nélkül; az üzenetsáv
// üres; minden tekercstípus azonosítva, így az olvasás után nincs kérdés, amelyre a tesztnek leütést kellene adnia
static void put_scroll_scene(void)
{
    clear_map();
    clear_seen_map();
    clear_monsters();
    clear_item_table();
    game.dungeon_level = 1;
    init_player();
    game.player.x = SCROLL_PLAYER_X;
    game.player.y = SCROLL_PLAYER_Y;
    game.player.room = get_room_at(SCROLL_PLAYER_X, SCROLL_PLAYER_Y);
    memset(game.scroll_knowledge, SUBTYPE_IDENTIFIED, sizeof(game.scroll_knowledge));
    message_clear();
}

// a próbák után: a játékos kezdőértékekkel, nincs szörny és tárgy, a térkép és a látott térkép üres, a tekercstípusok ismeretlenek,
// a névkészlet üres
static void clear_scroll_scene(void)
{
    message_clear();
    clear_monsters();
    clear_item_table();
    clear_map();
    clear_seen_map();
    init_player();
    memset(game.scroll_knowledge, SUBTYPE_UNKNOWN, sizeof(game.scroll_knowledge));
    memset(game.name_pool, 0, sizeof(game.name_pool));
}

// egy új which tekercs a csomagba; az eredmény a csomag tárgya, amelyben most van
static uint8_t add_scroll_to_pack(uint8_t which)
{
    return add_item_to_pack(create_item(ITEM_TYPE_SCROLL, which));
}

#define READ_TEST_STACK_COUNT  3                // a kézben tartott tekercsköteg darabszáma

int test_read_item(uint16_t i)
{
    put_scroll_scene();
    uint8_t food = add_item_to_pack(create_item(ITEM_TYPE_FOOD, FOOD_RATION));

    // a `*` lista csak a tekercseket mutatja
    bool ok = !show_pack_list(PACK_FILTER_SCROLL) && does_message_bar_start_with("You don't have anything appropriate.");

    // a nem tekercs a csomagban marad
    message_clear();
    read_scroll(food);
    ok = ok && is_message_bar_text("There is nothing on it to read.") && is_item_in_pack(food) && get_item(food)->count == 1;

    // a köteg a játékost nem érintő tekercsből: a scare monster olvasva csak üzenetet ad
    uint8_t scroll = NO_ITEM;
    for (uint8_t count = 0; count < READ_TEST_STACK_COUNT; count++) {
        scroll = add_scroll_to_pack(SCROLL_SCARE_MONSTER);
    }
    message_clear();
    ok = ok && show_pack_list(PACK_FILTER_SCROLL) && does_message_bar_start_with("b) ");

    // a kötegből egy darab fogy, és a kéz akkor is kiürül, ha a kötegből marad
    game.wielded_item = scroll;
    uint8_t item_count = game.item_count;
    read_scroll(scroll);
    ok = ok && is_item_in_pack(scroll) && get_item(scroll)->count == READ_TEST_STACK_COUNT - 1 && game.wielded_item == NO_ITEM;
    ok = ok && game.item_count == item_count;

    // az utolsó darab után a tárgy kikerül a csomagból, és a rekordja felszabadul; a kézben tartott utolsó darab után is üres a kéz
    game.wielded_item = scroll;
    for (uint8_t count = 1; count < READ_TEST_STACK_COUNT; count++) {
        read_scroll(scroll);
    }
    ok = ok && !is_item_in_pack(scroll) && game.item_count == item_count - 1 && game.wielded_item == NO_ITEM;

    clear_scroll_scene();
    return ok;
}

int test_read_look(uint16_t i)
{
    put_scroll_scene();
    uint8_t x = SCROLL_PLAYER_X + 1;
    uint8_t y = SCROLL_PLAYER_Y;
    set_map_character(SCROLL_PLAYER_X, SCROLL_PLAYER_Y, CHAR_FLOOR);
    set_map_character(x, y, CHAR_FLOOR);
    create_monster(SCROLL_TEST_MONSTER, x, y);

    // a szomszédos szörny az olvasás után azonnal a képernyőn van, a következő körülnézés előtt
    bool ok = get_seen_character(x, y) == CHAR_SOLID_ROCK;
    read_scroll(add_scroll_to_pack(SCROLL_SCARE_MONSTER));
    ok = ok && get_seen_character(x, y) == SCROLL_TEST_MONSTER;

    clear_scroll_scene();
    return ok;
}

#define NAMING_KEY_ESCAPE  "\033"

// egy új which tekercs elolvasása a keys leütéseivel; igaz, ha a leütések mind elfogytak, vagyis jött a kérdés, és válaszolt rá
static bool read_new_scroll_with_keys(uint8_t which, const char *keys)
{
    set_test_keys(keys);
    read_scroll(add_scroll_to_pack(which));
    bool ok = read_key() == 0;
    set_test_keys(NULL);
    return ok;
}

// olvasáskor azonosítódik-e a típus, az üres jelenetben (8.3): a magic mapping, a sleep és az öt identify tekercs; a hold monster,
// a food detection és a teleportation a hatásán múlik, itt nem
static bool is_identified_by_reading(uint8_t which)
{
    return which == SCROLL_MAGIC_MAPPING || which == SCROLL_SLEEP
        || (which >= SCROLL_IDENTIFY_POTION && which <= SCROLL_IDENTIFY_RING_OR_STICK);
}

int test_scroll_identification(uint16_t i)
{
    put_scroll_scene();
    memset(game.scroll_knowledge, SUBTYPE_UNKNOWN, sizeof(game.scroll_knowledge));
    bool ok = true;

    // ami olvasáskor azonosítódik, azt nem kérdezi; a többinél jön a kérdés, és ESC-re a típus név nélkül marad
    for (uint8_t which = 0; which < SCROLL_SUBTYPE_COUNT; which++) {
        init_player();
        bool is_asked = read_new_scroll_with_keys(which, NAMING_KEY_ESCAPE);
        if (is_identified_by_reading(which)) {
            ok = ok && !is_asked && game.scroll_knowledge[which] == SUBTYPE_IDENTIFIED;
        } else {
            ok = ok && is_asked && game.scroll_knowledge[which] == SUBTYPE_UNKNOWN;
        }
    }

    // az olvasással azonosított típus neve felszabadul
    uint8_t name_index = store_name("x");
    game.scroll_knowledge[SCROLL_MAGIC_MAPPING] = name_index;
    ok = ok && !read_new_scroll_with_keys(SCROLL_MAGIC_MAPPING, NAMING_KEY_ESCAPE);
    ok = ok && game.scroll_knowledge[SCROLL_MAGIC_MAPPING] == SUBTYPE_IDENTIFIED && store_name("y") == name_index;

    clear_scroll_scene();
    return ok;
}

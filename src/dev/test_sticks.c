#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../sticks.h"
#include "../view.h"

// a próbaszoba a falaival együtt, a bal falában egy ajtóval; a játékos a belsejében áll
#define STICK_ROOM_X       5
#define STICK_ROOM_Y       (MAP_TOP_ROW + 2)
#define STICK_ROOM_WIDTH   8
#define STICK_ROOM_HEIGHT  5
#define STICK_DOOR_Y       (STICK_ROOM_Y + 2)
#define STICK_PLAYER_X     (STICK_ROOM_X + 3)
#define STICK_PLAYER_Y     (STICK_ROOM_Y + 2)

// a szoba belsejének egy mezője, amely a játékostól távol esik: csak a szoba kirajzolása teszi látottá
#define STICK_FAR_X        (STICK_ROOM_X + STICK_ROOM_WIDTH - 2)
#define STICK_FAR_Y        (STICK_ROOM_Y + 1)

// az elsütés iránya; a kész pálcák közül egyik sem használja
#define STICK_STEP_X  1
#define STICK_STEP_Y  0

// a próbák előtt: a kezdőértékű játékos a próbaszoba belsejében, időzítők nélkül; a 0. szoba room_flags jelzőkkel (pl. ROOM_DARK), a többi
// szoba fantom, az első folyosórendszer is; a térkép és a látott térkép csak a szobát tartalmazza, a látott térkép üres; nincs szörny
// és tárgy; a pálcatípusok ismeretlenek; az üzenetsáv üres
static void put_stick_scene(uint8_t room_flags)
{
    clear_map();
    clear_seen_map();
    clear_monsters();
    clear_item_table();
    memset(game.rooms, 0, sizeof(game.rooms));
    struct Room *room = &game.rooms[0];
    room->x = STICK_ROOM_X;
    room->y = STICK_ROOM_Y;
    room->width = STICK_ROOM_WIDTH;
    room->height = STICK_ROOM_HEIGHT;
    room->flags = room_flags;
    for (uint8_t room_index = 1; room_index < ROOM_COUNT; room_index++) {
        game.rooms[room_index].flags = ROOM_PHANTOM;
    }
    game.rooms[ROOM_COUNT].flags = ROOM_PHANTOM | ROOM_DARK;

    for (uint8_t y = STICK_ROOM_Y; y < STICK_ROOM_Y + STICK_ROOM_HEIGHT; y++) {
        for (uint8_t x = STICK_ROOM_X; x < STICK_ROOM_X + STICK_ROOM_WIDTH; x++) {
            uint8_t character = CHAR_FLOOR;
            if (y == STICK_ROOM_Y || y == STICK_ROOM_Y + STICK_ROOM_HEIGHT - 1) {
                character = CHAR_WALL_HORIZONTAL;
            } else if (x == STICK_ROOM_X || x == STICK_ROOM_X + STICK_ROOM_WIDTH - 1) {
                character = CHAR_WALL_VERTICAL;
            }
            set_map_character(x, y, character);
        }
    }
    set_map_character(STICK_ROOM_X, STICK_DOOR_Y, CHAR_DOOR);

    game.dungeon_level = 1;
    init_player();
    memset(game.timers, 0, sizeof(game.timers));
    game.player.x = STICK_PLAYER_X;
    game.player.y = STICK_PLAYER_Y;
    game.player.room = get_room_at(STICK_PLAYER_X, STICK_PLAYER_Y);
    memset(game.stick_knowledge, SUBTYPE_UNKNOWN, sizeof(game.stick_knowledge));
    message_clear();
}

// a próbák után: a játékos kezdőértékekkel, nincs szörny és tárgy, a térkép és a látott térkép üres, a szobatábla nullázva, a
// pálcatípusok ismeretlenek
static void clear_stick_scene(void)
{
    message_clear();
    memset(game.rooms, 0, sizeof(game.rooms));
    clear_monsters();
    clear_item_table();
    clear_map();
    clear_seen_map();
    init_player();
    memset(game.stick_knowledge, SUBTYPE_UNKNOWN, sizeof(game.stick_knowledge));
}

// egy új which pálca a csomagba charges töltéssel; az eredmény a csomag tárgya
static uint8_t add_stick_to_pack(uint8_t which, uint8_t charges)
{
    uint8_t index = add_item_to_pack(create_item(ITEM_TYPE_STICK, which));
    get_item(index)->properties.charges = charges;
    return index;
}

// a pálca elsütése üres üzenetsávval; igaz, ha időt vitt
static bool zap_test_stick(uint8_t index)
{
    message_clear();
    return zap_stick(index, STICK_STEP_X, STICK_STEP_Y);
}

#define ZAP_TEST_CHARGES  2                     // a nothing pálca töltése a próbában

int test_zap_item(uint16_t i)
{
    put_stick_scene(0);
    uint8_t food = add_item_to_pack(create_item(ITEM_TYPE_FOOD, FOOD_RATION));

    // a `*` lista csak a pálcákat mutatja
    bool ok = !show_pack_list(PACK_FILTER_STICK) && does_message_bar_start_with("You don't have anything appropriate.");

    // a nem pálca nem visz időt, és a csomagban marad
    ok = ok && !zap_test_stick(food) && is_message_bar_text("You can't zap with that!") && is_item_in_pack(food);

    uint8_t stick = add_stick_to_pack(STICK_NOTHING, 0);
    message_clear();
    ok = ok && show_pack_list(PACK_FILTER_STICK) && does_message_bar_start_with("b) ");

    // az üres pálca időbe kerül, a töltése 0 marad, és a pálca is megmarad
    ok = ok && zap_test_stick(stick) && is_message_bar_text("Nothing happens.");
    ok = ok && get_item(stick)->properties.charges == 0 && is_item_in_pack(stick);

    // a töltés eggyel fogy; a nothing pálcának nincs üzenete, és nem azonosítódik
    get_item(stick)->properties.charges = ZAP_TEST_CHARGES;
    ok = ok && zap_test_stick(stick) && is_message_bar_empty() && get_item(stick)->properties.charges == ZAP_TEST_CHARGES - 1;
    ok = ok && game.stick_knowledge[STICK_NOTHING] == SUBTYPE_UNKNOWN;

    clear_stick_scene();
    return ok;
}

// a light pálca elsütése a jelenetben, a játékos az x, y mezőn; igaz, ha időt vitt, a töltése fogyott, a típus azonosítódott, és utána
// ez a szöveg áll az üzenetsávban
static bool is_light_zapped(uint8_t x, uint8_t y, const char *text)
{
    game.player.x = x;
    game.player.y = y;
    uint8_t stick = add_stick_to_pack(STICK_LIGHT, ZAP_TEST_CHARGES);
    bool ok = zap_test_stick(stick) && is_message_bar_text(text) && get_item(stick)->properties.charges == ZAP_TEST_CHARGES - 1;
    return ok && game.stick_knowledge[STICK_LIGHT] == SUBTYPE_IDENTIFIED;
}

static const char light_room_text[] = "The room is lit by a shimmering blue light.";

int test_light_stick(uint16_t i)
{
    // sötét szobában a szoba világos lesz, és a távoli mezője is kirajzolódik
    put_stick_scene(ROOM_DARK);
    bool ok = get_seen_character(STICK_FAR_X, STICK_FAR_Y) == CHAR_SOLID_ROCK;
    ok = ok && is_light_zapped(STICK_PLAYER_X, STICK_PLAYER_Y, light_room_text);
    ok = ok && !(game.rooms[0].flags & ROOM_DARK) && get_seen_character(STICK_FAR_X, STICK_FAR_Y) == CHAR_FLOOR;

    // az ajtón álló játékos szobája a szoba
    put_stick_scene(ROOM_DARK);
    game.player.room = get_room_at(STICK_ROOM_X, STICK_DOOR_Y);
    ok = ok && is_light_zapped(STICK_ROOM_X, STICK_DOOR_Y, light_room_text);
    ok = ok && !(game.rooms[0].flags & ROOM_DARK) && get_seen_character(STICK_FAR_X, STICK_FAR_Y) == CHAR_FLOOR;

    // világos szobában is az üzenet
    put_stick_scene(0);
    ok = ok && is_light_zapped(STICK_PLAYER_X, STICK_PLAYER_Y, light_room_text) && !(game.rooms[0].flags & ROOM_DARK);

    // folyosón (a játékos szobája a folyosórendszer) csak az üzenet; a szoba sötét marad
    put_stick_scene(ROOM_DARK);
    game.player.room = ROOM_COUNT;
    ok = ok && is_light_zapped(STICK_PLAYER_X, STICK_PLAYER_Y, "The corridor glows and then fades.");
    ok = ok && (game.rooms[0].flags & ROOM_DARK) && get_seen_character(STICK_FAR_X, STICK_FAR_Y) == CHAR_SOLID_ROCK;

    clear_stick_scene();
    return ok;
}

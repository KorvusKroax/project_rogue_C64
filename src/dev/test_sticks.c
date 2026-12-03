#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../chase.h"
#include "../combat.h"
#include "../explore.h"
#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../sticks.h"
#include "../texts.h"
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

#define STICK_TEST_MONSTER  'K'
#define STICK_PASSAGE_NUMBER  1                 // a jelenet folyosómezői az első folyosórendszerben (game.rooms[ROOM_COUNT])

// folyosómező a szobán kívül, az első folyosórendszerben
static void put_test_passage(uint8_t x, uint8_t y)
{
    set_map_character(x, y, CHAR_PASSAGE);
    add_map_flags(x, y, TILE_PASSAGE | STICK_PASSAGE_NUMBER);
}

// új próbaszörny az x, y mezőn; az eredmény a rekordja
static struct Monster *put_test_monster(uint8_t type, uint8_t x, uint8_t y)
{
    return get_monster(create_monster(type, x, y));
}

// egy új which pálca elsütése a step_x, step_y irányba
static void zap_new_stick(uint8_t which, int8_t step_x, int8_t step_y)
{
    message_clear();
    zap_stick(add_stick_to_pack(which, ZAP_TEST_CHARGES), step_x, step_y);
}

int test_stick_monster_path(uint16_t i)
{
    // a szobában a távoli szörnyig ér
    put_stick_scene(0);
    struct Monster *monster = put_test_monster(STICK_TEST_MONSTER, STICK_ROOM_X + STICK_ROOM_WIDTH - 2, STICK_PLAYER_Y);
    zap_new_stick(STICK_CANCELLATION, 1, 0);
    bool ok = (monster->flags & MONSTER_CANCELLED) != 0;

    // az ajtón átmegy, a folyosón álló szörnyig
    put_stick_scene(0);
    put_test_passage(STICK_ROOM_X - 1, STICK_DOOR_Y);
    put_test_passage(STICK_ROOM_X - 2, STICK_DOOR_Y);
    monster = put_test_monster(STICK_TEST_MONSTER, STICK_ROOM_X - 2, STICK_DOOR_Y);
    zap_new_stick(STICK_CANCELLATION, -1, 0);
    ok = ok && (monster->flags & MONSTER_CANCELLED);

    // a falon nem megy át
    put_stick_scene(0);
    uint8_t beyond_wall_y = STICK_ROOM_Y + STICK_ROOM_HEIGHT;
    put_test_passage(STICK_PLAYER_X, beyond_wall_y);
    monster = put_test_monster(STICK_TEST_MONSTER, STICK_PLAYER_X, beyond_wall_y);
    zap_new_stick(STICK_CANCELLATION, 0, 1);
    ok = ok && !(monster->flags & MONSTER_CANCELLED);

    // az álcázott xeroc megállítja (J12), és a cancellation leveszi az álcáját; a mögötte álló szörnyig nem ér el
    put_stick_scene(0);
    struct Monster *xeroc = put_test_monster('X', STICK_PLAYER_X + 2, STICK_PLAYER_Y);
    monster = put_test_monster(STICK_TEST_MONSTER, STICK_PLAYER_X + 3, STICK_PLAYER_Y);
    ok = ok && xeroc->disguise != 'X';
    zap_new_stick(STICK_CANCELLATION, 1, 0);
    ok = ok && (xeroc->flags & MONSTER_CANCELLED) && xeroc->disguise == 'X' && !(monster->flags & MONSTER_CANCELLED);

    clear_stick_scene();
    return ok;
}

// a próbaszörny a játékostól jobbra, a második mezőn, a világos szobában; a képernyőn a betűje, alatta padló
static struct Monster *put_visible_test_monster(void)
{
    uint8_t x = STICK_PLAYER_X + 2;
    struct Monster *monster = put_test_monster(STICK_TEST_MONSTER, x, STICK_PLAYER_Y);
    monster->character_below = CHAR_FLOOR;
    draw_tile(x, STICK_PLAYER_Y, STICK_TEST_MONSTER);
    return monster;
}

int test_stick_monster_effects(uint16_t i)
{
    // invisibility: láthatatlan lesz, a helyén a padló látszik, és nem ébred fel
    put_stick_scene(0);
    struct Monster *monster = put_visible_test_monster();
    zap_new_stick(STICK_INVISIBILITY, 1, 0);
    bool ok = (monster->flags & MONSTER_INVISIBLE) && !(monster->flags & MONSTER_RUNNING);
    ok = ok && get_seen_character(monster->x, monster->y) == CHAR_FLOOR;

    // cancellation: a láthatatlanság megszűnik, újra látszik
    zap_new_stick(STICK_CANCELLATION, 1, 0);
    ok = ok && !(monster->flags & (MONSTER_INVISIBLE | MONSTER_RUNNING)) && (monster->flags & MONSTER_CANCELLED);
    ok = ok && get_seen_character(monster->x, monster->y) == STICK_TEST_MONSTER;

    // polymorph: a helye, az alatta lévő jel és a csomagja marad, elalszik; csak akkor azonosítódik, ha az új szörny látható
    put_stick_scene(0);
    monster = put_visible_test_monster();
    uint8_t pack_item = create_item(ITEM_TYPE_FOOD, FOOD_RATION);
    insert_item_after(&monster->first_pack_item, NO_ITEM, pack_item);
    monster->flags |= MONSTER_RUNNING;
    uint8_t x = monster->x;
    zap_new_stick(STICK_POLYMORPH, 1, 0);
    ok = ok && monster->x == x && monster->y == STICK_PLAYER_Y && monster->character_below == CHAR_FLOOR;
    ok = ok && monster->first_pack_item == pack_item && !(monster->flags & MONSTER_RUNNING);
    bool is_visible = is_monster_visible(monster);
    ok = ok && (game.stick_knowledge[STICK_POLYMORPH] == SUBTYPE_IDENTIFIED) == is_visible;
    ok = ok && get_seen_character(x, STICK_PLAYER_Y) == (is_visible ? monster->disguise : CHAR_FLOOR);

    // haste monster: a lassított szörny csak normál lesz, a normál gyorsított; felébred, a fogva tartás megszűnik
    put_stick_scene(0);
    monster = put_visible_test_monster();
    monster->flags |= MONSTER_SLOW | MONSTER_HELD;
    zap_new_stick(STICK_HASTE_MONSTER, 1, 0);
    ok = ok && !(monster->flags & (MONSTER_SLOW | MONSTER_HASTED | MONSTER_HELD)) && (monster->flags & MONSTER_RUNNING);
    zap_new_stick(STICK_HASTE_MONSTER, 1, 0);
    ok = ok && (monster->flags & MONSTER_HASTED);

    // slow monster: a gyorsított csak normál lesz, a normál lassított; a következő körben lép, felébred
    monster->flags = (monster->flags | MONSTER_HELD) & ~(MONSTER_SLOW_TURN | MONSTER_RUNNING);
    zap_new_stick(STICK_SLOW_MONSTER, 1, 0);
    ok = ok && !(monster->flags & (MONSTER_SLOW | MONSTER_HASTED | MONSTER_HELD));
    ok = ok && (monster->flags & (MONSTER_SLOW_TURN | MONSTER_RUNNING)) == (MONSTER_SLOW_TURN | MONSTER_RUNNING);
    monster->flags &= ~MONSTER_SLOW_TURN;
    zap_new_stick(STICK_SLOW_MONSTER, 1, 0);
    ok = ok && (monster->flags & (MONSTER_SLOW | MONSTER_SLOW_TURN)) == (MONSTER_SLOW | MONSTER_SLOW_TURN);

    // teleport away: a szoba egy másik mezőjére kerül (nem a játékoséra), és a játékos felé fut; a fogva tartás marad
    put_stick_scene(0);
    monster = put_visible_test_monster();
    monster->flags |= MONSTER_HELD;
    x = monster->x;
    zap_new_stick(STICK_TELEPORT_AWAY, 1, 0);
    ok = ok && (monster->x != x || monster->y != STICK_PLAYER_Y) && (monster->x != STICK_PLAYER_X || monster->y != STICK_PLAYER_Y);
    ok = ok && monster->x > STICK_ROOM_X && monster->x < STICK_ROOM_X + STICK_ROOM_WIDTH - 1;
    ok = ok && monster->y > STICK_ROOM_Y && monster->y < STICK_ROOM_Y + STICK_ROOM_HEIGHT - 1;
    ok = ok && (get_map_flags(monster->x, monster->y) & TILE_MONSTER) && !(get_map_flags(x, STICK_PLAYER_Y) & TILE_MONSTER);
    ok = ok && (monster->flags & (MONSTER_RUNNING | MONSTER_HELD)) == (MONSTER_RUNNING | MONSTER_HELD);
    ok = ok && monster->destination_item == DESTINATION_PLAYER;

    // teleport to: a játékos mellé, a lövés irányába
    put_stick_scene(0);
    monster = put_visible_test_monster();
    zap_new_stick(STICK_TELEPORT_TO, 1, 0);
    ok = ok && monster->x == STICK_PLAYER_X + 1 && monster->y == STICK_PLAYER_Y && (monster->flags & MONSTER_RUNNING);
    ok = ok && (get_map_flags(STICK_PLAYER_X + 1, STICK_PLAYER_Y) & TILE_MONSTER);

    clear_stick_scene();
    return ok;
}

#define STICK_TEST_SEED          1              // rögzített mag: a dobássorozat minden futásban ugyanaz
#define MISSILE_TEST_TRIES       100            // ennyi lövés a sebzés tartományára (a 4 kockaérték mind előjön)
#define MISSILE_TEST_HIT_POINTS  1000           // a szörny HP-ja: a próbák alatt nem fogy el
#define MISSILE_SAVING_LEVEL     40             // ilyen szintű szörny mindig ellenáll: MAGIC_SAVE_TARGET − 20 < 1
#define MISSILE_TEST_WEAPON_DAMAGE_BONUS  2     // a kézben tartott fegyver sebzésbónusza a második sorozatban

static const char missile_vanishes_text[] = "The missile vanishes with a puff of smoke.";

// a magic missile elsütése jobbra, futás közben; igaz, ha a szörny eltalálásakor (HP-vesztés) a futás megállt, a szörny felébredt,
// és „You hit the kestrel.”, hibánál a futás folytatódik, a szörny HP-ja nem változott, és „the missile vanishes”; a sebzés a
// damage-be kerül (hibánál 0)
static bool is_missile_zap_valid(uint8_t stick, struct Monster *monster, int16_t *damage)
{
    get_item(stick)->properties.charges = 1;
    int16_t hit_points = monster->hit_points;
    start_running(1, 0, false);
    bool ok = zap_test_stick(stick);
    *damage = hit_points - monster->hit_points;
    if (*damage > 0) {
        ok = ok && !is_running() && (monster->flags & MONSTER_RUNNING) && is_message_bar_text("You hit the kestrel.");
    } else {
        ok = ok && is_running() && is_message_bar_text(missile_vanishes_text);
    }
    stop_running();
    return ok;
}

// MISSILE_TEST_TRIES lövés az 1. szintű szörnyre; igaz, ha mind érvényes (is_missile_zap_valid), és a találatok sebzése éppen a
// min_damage..max_damage tartomány
static bool is_missile_damage_range(uint8_t stick, struct Monster *monster, int16_t min_damage, int16_t max_damage)
{
    monster->hit_points = MISSILE_TEST_HIT_POINTS;
    int16_t lowest = INT16_MAX;
    int16_t highest = 0;
    bool ok = true;
    for (uint8_t shot = 0; shot < MISSILE_TEST_TRIES; shot++) {
        int16_t damage;
        ok = ok && is_missile_zap_valid(stick, monster, &damage);
        if (damage > 0) {
            if (damage < lowest) {
                lowest = damage;
            }
            if (damage > highest) {
                highest = damage;
            }
        }
    }
    return ok && lowest == min_damage && highest == max_damage;
}

int test_magic_missile(uint16_t i)
{
    game.seed = STICK_TEST_SEED;
    save_test_program_screen();
    put_stick_scene(0);

    // szörny nélkül a falnál eltűnik; mindig azonosítódik
    uint8_t stick = add_stick_to_pack(STICK_MAGIC_MISSILE, ZAP_TEST_CHARGES);
    bool ok = zap_test_stick(stick) && is_message_bar_text(missile_vanishes_text);
    ok = ok && game.stick_knowledge[STICK_MAGIC_MISSILE] == SUBTYPE_IDENTIFIED;

    // az ellenálló szörny nem sebződik, és nem ébred fel
    struct Monster *monster = put_visible_test_monster();
    monster->experience_level = MISSILE_SAVING_LEVEL;
    monster->hit_points = MISSILE_TEST_HIT_POINTS;
    int16_t damage;
    ok = ok && is_missile_zap_valid(stick, monster, &damage) && damage == 0 && !(monster->flags & MONSTER_RUNNING);

    // kézben tartott fegyver nélkül 1d4 + 1 + az erő sebzésbónusza (16-os erőnél 1) (J9)
    monster->experience_level = 1;
    ok = ok && is_missile_damage_range(stick, monster, MAGIC_MISSILE_DICE + MAGIC_MISSILE_DAMAGE_BONUS + 1,
                                       MAGIC_MISSILE_DICE * MAGIC_MISSILE_SIDES + MAGIC_MISSILE_DAMAGE_BONUS + 1);

    // a kézben tartott fegyver sebzésbónusza is hozzáadódik
    uint8_t weapon = add_item_to_pack(create_item(ITEM_TYPE_WEAPON, WEAPON_MACE));
    get_item(weapon)->properties.weapon.damage_bonus = MISSILE_TEST_WEAPON_DAMAGE_BONUS;
    game.wielded_item = weapon;
    ok = ok && is_missile_damage_range(stick, monster,
                                       MAGIC_MISSILE_DICE + MAGIC_MISSILE_DAMAGE_BONUS + 1 + MISSILE_TEST_WEAPON_DAMAGE_BONUS,
                                       MAGIC_MISSILE_DICE * MAGIC_MISSILE_SIDES + MAGIC_MISSILE_DAMAGE_BONUS + 1 +
                                       MISSILE_TEST_WEAPON_DAMAGE_BONUS);

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

#define BOLT_SAVING_LEVEL     40                // ilyen szintű játékos és szörny mindig ellenáll a sugárnak
#define BOLT_TEST_TRIES_MAX   50                // ennyi sugáron belül a találat és az elkerülés is előjön (rögzített maggal)
#define BOLT_TEST_HIT_POINTS  1000              // a játékos és a szörny HP-ja: a próbák alatt nem fogy el
#define BOLT_WALL_X           (STICK_ROOM_X + STICK_ROOM_WIDTH - 1)     // a szoba jobb fala: innen pattan vissza a jobbra lőtt sugár

// egy új which sugárpálca elsütése jobbra, üres üzenetsávval, a játékos az x mezőn
static void zap_bolt_from(uint8_t which, uint8_t x)
{
    game.player.x = x;
    message_clear();
    zap_stick(add_stick_to_pack(which, 1), 1, 0);
}

int test_bolt_bounce(uint16_t i)
{
    save_test_program_screen();

    // a fal előtt álló, mindig ellenálló játékos: a visszapattant villám elkerüli, és a 6. lépésben a 3 mezővel mögötte álló szörnyet
    // éri el (a pattanás nem lépés), az elkerülő szörny felébred; a villám azonosítódik
    put_stick_scene(0);
    game.player.experience_level = BOLT_SAVING_LEVEL;
    struct Monster *monster = put_test_monster(STICK_TEST_MONSTER, BOLT_WALL_X - 5, STICK_PLAYER_Y);
    monster->experience_level = BOLT_SAVING_LEVEL;
    int16_t hit_points = game.player.hit_points;
    zap_bolt_from(STICK_LIGHTNING, BOLT_WALL_X - 2);
    bool ok = (monster->flags & MONSTER_RUNNING) && game.player.hit_points == hit_points;
    ok = ok && game.stick_knowledge[STICK_LIGHTNING] == SUBTYPE_IDENTIFIED;
    // a három üzenet nem fér a sávba: a tesztprogramban a teli sáv szóközre várás nélkül törlődik, így csak az utolsó marad
    ok = ok && is_message_bar_text("The bolt whizzes past the kestrel.");

    // egy mezővel távolabb a 7. lépés lenne: oda nem ér el
    put_stick_scene(0);
    game.player.experience_level = BOLT_SAVING_LEVEL;
    monster = put_test_monster(STICK_TEST_MONSTER, BOLT_WALL_X - 6, STICK_PLAYER_Y);
    monster->experience_level = BOLT_SAVING_LEVEL;
    zap_bolt_from(STICK_LIGHTNING, BOLT_WALL_X - 2);
    ok = ok && !(monster->flags & MONSTER_RUNNING);

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

int test_bolt_player(uint16_t i)
{
    game.seed = STICK_TEST_SEED;
    save_test_program_screen();

    // a játékos saját sugara csak a visszapattanás után éri el: mentődobással elkerüli, különben 6d6 sebzést kap
    put_stick_scene(0);
    game.player.hit_points = BOLT_TEST_HIT_POINTS;
    bool ok = true;
    bool is_hit_seen = false;
    bool is_miss_seen = false;
    uint8_t tries = 0;
    while (!(is_hit_seen && is_miss_seen) && tries < BOLT_TEST_TRIES_MAX) {
        int16_t hit_points = game.player.hit_points;
        // a játékost érő saját sugár a futást (és a számprefixes ismétlést) nem állítja meg
        start_running(1, 0, false);
        zap_bolt_from(STICK_COLD, BOLT_WALL_X - 1);
        ok = ok && is_running();
        stop_running();
        int16_t damage = hit_points - game.player.hit_points;
        if (damage > 0) {
            is_hit_seen = true;
            ok = ok && damage >= BOLT_DICE && damage <= BOLT_DICE * BOLT_SIDES;
            ok = ok && is_message_bar_text("The ice bounces. You are hit by the ice.");
        } else {
            is_miss_seen = true;
            ok = ok && is_message_bar_text("The ice bounces. The ice whizzes by you.");
        }
        tries++;
    }
    ok = ok && is_hit_seen && is_miss_seen && !is_player_dead();

    // a saját sugara is ölhet: a halál oka a sugár
    tries = 0;
    while (!is_player_dead() && tries < BOLT_TEST_TRIES_MAX) {
        game.player.hit_points = 1;
        zap_bolt_from(STICK_COLD, BOLT_WALL_X - 1);
        tries++;
    }
    ok = ok && is_player_dead() && get_death_cause() == DEATH_CAUSE_BOLT;

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

int test_bolt_monster(uint16_t i)
{
    game.seed = STICK_TEST_SEED;
    save_test_program_screen();

    // a szörnyet a sugár eltalálja (6d6 és az erő sebzésbónusza, 16-os erőnél 1), vagy elkerüli, és felébreszti
    put_stick_scene(0);
    struct Monster *monster = put_test_monster(STICK_TEST_MONSTER, STICK_PLAYER_X + 2, STICK_PLAYER_Y);
    monster->hit_points = BOLT_TEST_HIT_POINTS;
    bool ok = true;
    bool is_hit_seen = false;
    bool is_miss_seen = false;
    uint8_t tries = 0;
    while (!(is_hit_seen && is_miss_seen) && tries < BOLT_TEST_TRIES_MAX) {
        monster->flags &= ~MONSTER_RUNNING;
        int16_t hit_points = monster->hit_points;
        // a találat a futást (és ugyanígy a számprefixes ismétlést) megállítja, az elkerülés nem
        start_running(1, 0, false);
        zap_bolt_from(STICK_LIGHTNING, STICK_PLAYER_X);
        int16_t damage = hit_points - monster->hit_points;
        ok = ok && (monster->flags & MONSTER_RUNNING);
        if (damage > 0) {
            is_hit_seen = true;
            ok = ok && damage >= BOLT_DICE + 1 && damage <= BOLT_DICE * BOLT_SIDES + 1 && !is_running();
            ok = ok && is_message_bar_text("The bolt hits the kestrel.");
        } else {
            // a sugár továbbmegy, és a falról visszapattan; a 6. lépés előtt nem éri el a játékost
            is_miss_seen = true;
            ok = ok && is_running() && is_message_bar_text("The bolt whizzes past the kestrel. The bolt bounces.");
        }
        stop_running();
        tries++;
    }
    ok = ok && is_hit_seen && is_miss_seen;

    // monster confusion után a találat összezavarja a szörnyet (CANHUH); a sávban az utolsó üzenet marad (a kezek üzenete előtte
    // törlődik, ezt a vak játékos mutatja meg)
    tries = 0;
    game.can_confuse_monster = true;
    while (game.can_confuse_monster && tries < BOLT_TEST_TRIES_MAX) {
        zap_bolt_from(STICK_LIGHTNING, STICK_PLAYER_X);
        tries++;
    }
    ok = ok && !game.can_confuse_monster && (monster->flags & MONSTER_CONFUSED);
    ok = ok && is_message_bar_text("The kestrel appears confused.");

    // vakon a kezek üzenete megjelenik, a szörnyé nem
    tries = 0;
    game.can_confuse_monster = true;
    game.timers[TIMER_BLINDNESS] = 1;
    while (game.can_confuse_monster && tries < BOLT_TEST_TRIES_MAX) {
        zap_bolt_from(STICK_LIGHTNING, STICK_PLAYER_X);
        tries++;
    }
    game.timers[TIMER_BLINDNESS] = 0;
    ok = ok && !game.can_confuse_monster && is_message_bar_text("The bolt hits something. Your hands stop glowing red.");

    // a tűz a sárkányról visszapattan, sebzés nélkül
    put_stick_scene(0);
    game.player.hit_points = BOLT_TEST_HIT_POINTS;
    monster = put_test_monster('D', STICK_PLAYER_X + 2, STICK_PLAYER_Y);
    int16_t hit_points = monster->hit_points;
    bool is_bounce_seen = false;
    tries = 0;
    while (!is_bounce_seen && tries < BOLT_TEST_TRIES_MAX) {
        zap_bolt_from(STICK_FIRE, STICK_PLAYER_X);
        is_bounce_seen = is_message_bar_text("The flame bounces off the dragon.");
        tries++;
    }
    ok = ok && is_bounce_seen && monster->hit_points == hit_points;

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

#define DRAIN_TEST_PLAYER_HIT_POINTS   40       // a játékos HP-ja: 20 marad, két célpontnál mindkettő 10-et veszít
#define DRAIN_TEST_MONSTER_HIT_POINTS  100      // a célpontok HP-ja: túlélik
#define DRAIN_TEST_LOSS                10       // két célpontnál ennyit veszítenek
#define DRAIN_TEST_WEAK_HIT_POINTS     5        // ennyivel a célpont meghal
#define DRAIN_OTHER_PASSAGE_NUMBER     2        // a másik folyosórendszer
#define DRAIN_OTHER_PASSAGE_X          (STICK_ROOM_X + STICK_ROOM_WIDTH + 3)

// a drain life jelenete: a szoba bal falának ajtaja az első folyosórendszeré, előtte két folyosómező; a második folyosórendszer
// egy mezője a szobától jobbra; szörnyek: a szobában (room), az ajtón (door, ha is_door_monster), az első folyosó távolabbi
// mezőjén (passage) és a második folyosón (other); a játékos x, y mezőn, DRAIN_TEST_PLAYER_HIT_POINTS HP-val
static struct Monster *drain_monsters[4];
#define DRAIN_ROOM_MONSTER     0
#define DRAIN_DOOR_MONSTER     1
#define DRAIN_PASSAGE_MONSTER  2
#define DRAIN_OTHER_MONSTER    3

static void put_drain_scene(uint8_t x, uint8_t y, bool is_door_monster)
{
    put_stick_scene(0);
    game.rooms[PASSAGE_ROOM_INDEX(DRAIN_OTHER_PASSAGE_NUMBER)].flags = ROOM_PHANTOM | ROOM_DARK;
    add_map_flags(STICK_ROOM_X, STICK_DOOR_Y, STICK_PASSAGE_NUMBER);
    put_test_passage(STICK_ROOM_X - 1, STICK_DOOR_Y);
    put_test_passage(STICK_ROOM_X - 2, STICK_DOOR_Y);
    set_map_character(DRAIN_OTHER_PASSAGE_X, STICK_DOOR_Y, CHAR_PASSAGE);
    add_map_flags(DRAIN_OTHER_PASSAGE_X, STICK_DOOR_Y, TILE_PASSAGE | DRAIN_OTHER_PASSAGE_NUMBER);

    // a legújabb szörny az utolsó: a NULL helyű nincs
    drain_monsters[DRAIN_ROOM_MONSTER] = put_test_monster(STICK_TEST_MONSTER, STICK_PLAYER_X + 2, STICK_PLAYER_Y);
    drain_monsters[DRAIN_DOOR_MONSTER] = NULL;
    if (is_door_monster) {
        drain_monsters[DRAIN_DOOR_MONSTER] = put_test_monster(STICK_TEST_MONSTER, STICK_ROOM_X, STICK_DOOR_Y);
    }
    drain_monsters[DRAIN_PASSAGE_MONSTER] = put_test_monster(STICK_TEST_MONSTER, STICK_ROOM_X - 2, STICK_DOOR_Y);
    drain_monsters[DRAIN_OTHER_MONSTER] = put_test_monster(STICK_TEST_MONSTER, DRAIN_OTHER_PASSAGE_X, STICK_DOOR_Y);
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        get_monster(index)->hit_points = DRAIN_TEST_MONSTER_HIT_POINTS;
    }

    game.player.x = x;
    game.player.y = y;
    game.player.room = get_room_at(x, y);
    game.player.hit_points = DRAIN_TEST_PLAYER_HIT_POINTS;
}

// a drain life elsütése után: igaz, ha a játékos HP-ja megfeleződött, és pontosan a targets bitjeinek szörnyei (1 << DRAIN_..._MONSTER)
// veszítettek DRAIN_TEST_LOSS HP-t és ébredtek fel
static bool is_drain_valid(uint8_t targets)
{
    zap_new_stick(STICK_DRAIN_LIFE, 1, 0);
    bool ok = game.player.hit_points == DRAIN_TEST_PLAYER_HIT_POINTS / 2;
    for (uint8_t slot = 0; slot < 4; slot++) {
        const struct Monster *monster = drain_monsters[slot];
        if (monster == NULL) continue;
        bool is_target = (targets >> slot) & 1;
        int16_t expected = is_target ? DRAIN_TEST_MONSTER_HIT_POINTS - DRAIN_TEST_LOSS : DRAIN_TEST_MONSTER_HIT_POINTS;
        ok = ok && monster->hit_points == expected && ((monster->flags & MONSTER_RUNNING) != 0) == is_target;
    }
    return ok;
}

int test_drain_life(uint16_t i)
{
    // túl gyengén nem használható, és a töltés sem fogy
    put_stick_scene(0);
    game.player.hit_points = DRAIN_LIFE_MIN_HIT_POINTS - 1;
    uint8_t stick = add_stick_to_pack(STICK_DRAIN_LIFE, ZAP_TEST_CHARGES);
    bool ok = zap_test_stick(stick) && is_message_bar_text("You are too weak to use it.");
    ok = ok && get_item(stick)->properties.charges == ZAP_TEST_CHARGES && game.player.hit_points == DRAIN_LIFE_MIN_HIT_POINTS - 1;

    // célpont nélkül csak az üzenet; a töltés fogy, a HP marad
    game.player.hit_points = DRAIN_TEST_PLAYER_HIT_POINTS;
    ok = ok && zap_test_stick(stick) && is_message_bar_text("You have a tingling feeling.");
    ok = ok && get_item(stick)->properties.charges == ZAP_TEST_CHARGES - 1 && game.player.hit_points == DRAIN_TEST_PLAYER_HIT_POINTS;

    // szobában: a szoba szörnyei, az ajtón állóé is
    put_drain_scene(STICK_PLAYER_X, STICK_PLAYER_Y, true);
    ok = ok && is_drain_valid(1 << DRAIN_ROOM_MONSTER | 1 << DRAIN_DOOR_MONSTER);

    // folyosón: az egész folyosórendszer szörnyei, és az ajtóin állók; a másik folyosórendszeré és a szobáé nem
    put_drain_scene(STICK_ROOM_X - 1, STICK_DOOR_Y, true);
    ok = ok && is_drain_valid(1 << DRAIN_PASSAGE_MONSTER | 1 << DRAIN_DOOR_MONSTER);

    // ajtón állva a szoba és az ajtó folyosórendszere is
    put_drain_scene(STICK_ROOM_X, STICK_DOOR_Y, false);
    ok = ok && is_drain_valid(1 << DRAIN_ROOM_MONSTER | 1 << DRAIN_PASSAGE_MONSTER);

    // a meghalt célpont XP-t ad; a látható „you have defeated”, a nem látott üzenet nélkül
    put_drain_scene(STICK_PLAYER_X, STICK_PLAYER_Y, true);
    drain_monsters[DRAIN_ROOM_MONSTER]->hit_points = DRAIN_TEST_WEAK_HIT_POINTS;
    uint32_t experience = game.player.experience;
    zap_new_stick(STICK_DRAIN_LIFE, 1, 0);
    ok = ok && game.player.experience > experience && is_message_bar_text("You have defeated the kestrel.");
    ok = ok && game.monster_count == 3;

    put_drain_scene(STICK_PLAYER_X, STICK_PLAYER_Y, true);
    drain_monsters[DRAIN_ROOM_MONSTER]->hit_points = DRAIN_TEST_WEAK_HIT_POINTS;
    drain_monsters[DRAIN_ROOM_MONSTER]->flags |= MONSTER_INVISIBLE;
    experience = game.player.experience;
    zap_new_stick(STICK_DRAIN_LIFE, 1, 0);
    ok = ok && game.player.experience > experience && is_message_bar_empty() && game.monster_count == 3;

    clear_stick_scene();
    return ok;
}

#define DRAGON_TEST_TRIES_MAX  60               // ennyi próbán belül a láng megöli a szörnyet (rögzített maggal)

static const char *const burnt_deaths[] = {
    "The flame bounces. The flame hits the kestrel. The kestrel dies.",
    "The flame bounces. The flame hits the kestrel. The kestrel is burnt to a crisp.",
    // ha a szöveg nem fér a sávba, a tesztprogramban a teli sáv törlődik, és csak az utolsó üzenet marad
    "The kestrel dies.",
    "The kestrel is burnt to a crisp.",
};

int test_dragon_flame(uint16_t i)
{
    game.seed = STICK_TEST_SEED;
    save_test_program_screen();

    // a sárkány lángja előbb a játékost célozza: a sorában álló szörnyet csak a falról visszapattanva éri el; az általa megölt
    // szörnyért a játékos nem kap XP-t, és a halál üzenete véletlenszerűen a két szöveg egyike
    bool ok = true;
    bool is_dies_seen = false;
    bool is_burnt_seen = false;
    uint8_t tries = 0;
    while (!(is_dies_seen && is_burnt_seen) && tries < DRAGON_TEST_TRIES_MAX) {
        put_stick_scene(0);
        game.player.y = STICK_ROOM_Y + 1;
        struct Monster *dragon = put_test_monster('D', STICK_ROOM_X + 1, STICK_PLAYER_Y);
        struct Monster *monster = put_test_monster(STICK_TEST_MONSTER, BOLT_WALL_X - 1, STICK_PLAYER_Y);
        monster->hit_points = 1;
        uint32_t experience = game.player.experience;
        message_clear();
        fire_bolt(dragon, 1, 0, BOLT_FLAME);
        if (game.monster_count == 1) {
            ok = ok && game.player.experience == experience;
            bool is_valid = false;
            for (uint8_t text = 0; text < 4; text++) {
                if (is_message_bar_text(burnt_deaths[text])) {
                    is_valid = true;
                    if (text % 2 == 0) {
                        is_dies_seen = true;
                    } else {
                        is_burnt_seen = true;
                    }
                }
            }
            ok = ok && is_valid;
        }
        tries++;
    }
    ok = ok && is_dies_seen && is_burnt_seen;

    // a játékost a sárkány lángja előbb célozza; ha megöli, a halál oka a sárkány
    put_stick_scene(0);
    struct Monster *dragon = put_test_monster('D', STICK_ROOM_X + 1, STICK_PLAYER_Y);
    tries = 0;
    while (!is_player_dead() && tries < DRAGON_TEST_TRIES_MAX) {
        game.player.hit_points = 1;
        fire_bolt(dragon, 1, 0, BOLT_FLAME);
        tries++;
    }
    ok = ok && is_player_dead() && get_death_cause() == 'D';

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

// a mező távolsága az előző helyétől: a nagyobbik tengelyirányú eltérés (egy lépés: 1)
static uint8_t get_step_distance(const struct Monster *monster, uint8_t x, uint8_t y)
{
    uint8_t distance_x = monster->x > x ? monster->x - x : x - monster->x;
    uint8_t distance_y = monster->y > y ? monster->y - y : y - monster->y;
    return distance_x > distance_y ? distance_x : distance_y;
}

int test_dragon_round(uint16_t i)
{
    game.seed = STICK_TEST_SEED;
    save_test_program_screen();

    // a szörnyek a létrehozás sorrendjében: a, a láng áldozata, a gyorsított sárkány, w; a kör hátulról halad: w, a sárkány, a;
    // a sárkány lángja (a mindig ellenálló játékoson át) megöli a még nem cselekedett áldozatot; utána a sárkány a második lépését is
    // megteszi (a lassítás jelzője egyszer vált), w és a pontosan egyet lép, a futás megáll, a játékos XP-je nem változik
    bool ok = true;
    bool is_kill_seen = false;
    uint8_t tries = 0;
    while (!is_kill_seen && tries < DRAGON_TEST_TRIES_MAX) {
        put_stick_scene(0);
        game.player.experience_level = BOLT_SAVING_LEVEL;
        struct Monster *first = put_test_monster('Z', STICK_ROOM_X + 1, STICK_PLAYER_Y + 1);
        struct Monster *victim = put_test_monster('Z', STICK_PLAYER_X + 2, STICK_PLAYER_Y);
        put_test_monster('D', STICK_PLAYER_X - 2, STICK_PLAYER_Y);
        struct Monster *last = put_test_monster('Z', BOLT_WALL_X - 1, STICK_PLAYER_Y + 1);
        victim->hit_points = 1;
        for (uint8_t index = 1; index <= game.monster_count; index++) {
            get_monster(index)->flags |= MONSTER_RUNNING;
        }
        get_monster(3)->flags |= MONSTER_HASTED;
        uint8_t first_x = first->x;
        uint8_t first_y = first->y;
        uint8_t last_x = last->x;
        uint8_t last_y = last->y;
        uint16_t dragon_slow_turn = get_monster(3)->flags & MONSTER_SLOW_TURN;
        uint32_t experience = game.player.experience;
        start_running(1, 0, false);

        message_clear();
        move_monsters();
        if (game.monster_count == 3) {
            is_kill_seen = true;
            // a kivétel után: 1. a, 2. a sárkány, 3. w
            const struct Monster *dragon = get_monster(2);
            ok = ok && dragon->type == 'D' && (dragon->flags & MONSTER_SLOW_TURN) != dragon_slow_turn;
            ok = ok && get_step_distance(get_monster(1), first_x, first_y) == 1;
            ok = ok && get_step_distance(get_monster(3), last_x, last_y) == 1;
            ok = ok && !is_running() && game.player.experience == experience && acting_monster == NULL;
        }
        stop_running();
        tries++;
    }
    ok = ok && is_kill_seen;

    clear_stick_scene();
    restore_test_program_screen();
    return ok;
}

#define FLYTRAP_TEST_GRIP  3                    // a szorítás a próba előtt

int test_stick_flytrap(uint16_t i)
{
    // a sebességet változtató pálca nem engedi el a játékost, a többi igen (J4)
    put_stick_scene(0);
    put_test_monster('F', STICK_PLAYER_X + 1, STICK_PLAYER_Y);
    game.flytrap_grip = FLYTRAP_TEST_GRIP;
    zap_new_stick(STICK_HASTE_MONSTER, 1, 0);
    zap_new_stick(STICK_SLOW_MONSTER, 1, 0);
    bool ok = game.flytrap_grip == FLYTRAP_TEST_GRIP;
    zap_new_stick(STICK_INVISIBILITY, 1, 0);
    ok = ok && game.flytrap_grip == 0;

    clear_stick_scene();
    return ok;
}

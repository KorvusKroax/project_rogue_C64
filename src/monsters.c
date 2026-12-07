#include "monsters.h"

#include <stddef.h>
#include <string.h>

#include "platform/charset.h"
#include "combat.h"
#include "equipment.h"
#include "explore.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "num.h"
#include "potions.h"
#include "rng.h"
#include "rooms.h"
#include "texts.h"
#include "timers.h"
#include "view.h"

#define MEDUSA_GAZE_DISTANCE_SQUARED  3         // sötétben ennél közelebbről, azaz a szomszédos mezőről néz (LAMPDIST, default: 3)

const struct MonsterType monster_types[MONSTER_TYPE_COUNT] = {
    //      carry  flags                           level armor  exp  segments
    /* A */ {   0, MONSTER_MEAN,                       5,   2,   20, 2, { { 0, 0 }, { 0, 0 } } },
    /* B */ {   0, MONSTER_FLYING,                     1,   3,    1, 1, { { 1, 2 } } },
    /* C */ {  15, 0,                                  4,   4,   17, 3, { { 1, 2 }, { 1, 5 }, { 1, 5 } } },
    /* D */ { 100, MONSTER_MEAN,                      10,  -1, 5000, 3, { { 1, 8 }, { 1, 8 }, { 3, 10 } } },
    /* E */ {   0, MONSTER_MEAN,                       1,   7,    2, 1, { { 1, 2 } } },
    /* F */ {   0, MONSTER_MEAN,                       8,   3,   80, 1, { { 0, 0 } } },
    /* G */ {  20, MONSTER_MEAN | MONSTER_FLYING,     13,   2, 2000, 2, { { 4, 3 }, { 3, 5 } } },
    /* H */ {   0, MONSTER_MEAN,                       1,   5,    3, 1, { { 1, 8 } } },
    /* I */ {   0, 0,                                  1,   9,    5, 1, { { 0, 0 } } },
    /* J */ {  70, 0,                                 15,   6, 3000, 2, { { 2, 12 }, { 2, 4 } } },
    /* K */ {   0, MONSTER_MEAN | MONSTER_FLYING,      1,   7,    1, 1, { { 1, 4 } } },
    /* L */ {   0, 0,                                  3,   8,   10, 1, { { 1, 1 } } },
    /* M */ {  40, MONSTER_MEAN,                       8,   2,  200, 3, { { 3, 4 }, { 3, 4 }, { 2, 5 } } },
    /* N */ { 100, 0,                                  3,   9,   37, 1, { { 0, 0 } } },
    /* O */ {  15, MONSTER_GREEDY,                     1,   6,    5, 1, { { 1, 8 } } },
    /* P */ {   0, MONSTER_INVISIBLE,                  8,   3,  120, 1, { { 4, 4 } } },
    /* Q */ {   0, MONSTER_MEAN,                       3,   3,   15, 2, { { 1, 5 }, { 1, 5 } } },
    /* R */ {   0, MONSTER_MEAN,                       2,   3,    9, 1, { { 1, 6 } } },
    /* S */ {   0, MONSTER_MEAN,                       1,   5,    2, 1, { { 1, 3 } } },
    /* T */ {  50, MONSTER_MEAN,                       6,   4,  120, 3, { { 1, 8 }, { 1, 8 }, { 2, 6 } } },
    /* U */ {   0, MONSTER_MEAN,                       7,  -2,  190, 3, { { 1, 9 }, { 1, 9 }, { 2, 9 } } },
    /* V */ {  20, MONSTER_MEAN,                       8,   1,  350, 1, { { 1, 10 } } },
    /* W */ {   0, 0,                                  5,   4,   55, 1, { { 1, 6 } } },
    /* X */ {  30, 0,                                  7,   7,  100, 1, { { 4, 4 } } },
    /* Y */ {  30, 0,                                  4,   6,   50, 2, { { 1, 6 }, { 1, 6 } } },
    /* Z */ {   0, MONSTER_MEAN,                       2,   8,    6, 1, { { 1, 8 } } },
};

struct Monster *acting_monster = NULL;

struct Monster *get_monster(uint8_t index)
{
    return &game.monsters[index - 1];
}

uint8_t allocate_monster(void)
{
    if (game.monster_count == MAX_MONSTERS) return NO_MONSTER;

    game.monster_count++;
    return game.monster_count;
}

void clear_monsters(void)
{
    game.monster_count = 0;
}

void rebuild_monster_tile_flags(void)
{
    remove_map_flags_everywhere(TILE_MONSTER);
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        add_map_flags(monster->x, monster->y, TILE_MONSTER);
    }
}

uint8_t find_monster_at(uint8_t x, uint8_t y)
{
    if (!(get_map_flags(x, y) & TILE_MONSTER)) return NO_MONSTER;

    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (monster->x == x && monster->y == y) return index;
    }
    return NO_MONSTER;
}

void remove_monster(struct Monster *monster)
{
    if (monster->flags & MONSTER_TARGET) {
        stop_fight();
        flush_typeahead_in_battle();
    }
    remove_map_flags(monster->x, monster->y, TILE_MONSTER);
    draw_tile(monster->x, monster->y, monster->character_below);

    // a mögötte állók hossza bájtban, így nincs osztás a rekordmérettel
    const struct Monster *table_end = &game.monsters[game.monster_count];
    memmove(monster, monster + 1, (const uint8_t *)table_end - (const uint8_t *)(monster + 1));
    game.monster_count--;
    // a szörnyek körében a soron lévő is előrébb csúszott, ha előtte álló kerül ki; a körön kívül a mutató NULL, ennél egy rekord sem
    // kisebb
    if (monster < acting_monster) {
        acting_monster--;
    }
}

void show_invisible_monsters(void)
{
    if (game.timers[TIMER_HALLUCINATION] > 0) return;

    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if ((monster->flags & MONSTER_INVISIBLE) && is_monster_visible(monster)) {
            draw_tile(monster->x, monster->y, monster->disguise);
        }
    }
}

void hide_invisible_monsters(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if ((monster->flags & MONSTER_INVISIBLE) && is_monster_in_sight(monster)) {
            draw_tile(monster->x, monster->y, monster->character_below);
        }
    }
}

// szörnyérzékeléssel a szörny jele: a típusa betűje (hallucinálva véletlen betű), a nem látotté inverzen; igaz, ha nem látott
static bool draw_detected_monster(const struct Monster *monster)
{
    uint8_t character = game.timers[TIMER_HALLUCINATION] > 0 ? choose_random_monster_letter() : monster->type;
    bool is_unseen = !is_monster_visible(monster);
    if (is_unseen) {
        character += INVERSE_OFFSET;
    }
    draw_tile(monster->x, monster->y, character);
    return is_unseen;
}

bool show_detected_monsters(void)
{
    bool has_unseen_monster = false;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        if (draw_detected_monster(get_monster(index))) {
            has_unseen_monster = true;
        }
    }
    return has_unseen_monster;
}

void hide_detected_monsters(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (!is_monster_visible(monster)) {
            draw_tile(monster->x, monster->y, monster->character_below);
        }
    }
}

// a típusok a mélységgel nehezedő sorrendben; a mélység körüli véletlen pozíció választ közülük
#define MONSTER_TYPE_ORDER_LENGTH  26
#define NOT_WANDERING              '0'          // a vándorló sorrendben: ezen a helyen nincs vándorló szörny

static const char initial_monster_order[MONSTER_TYPE_ORDER_LENGTH + 1]   = "KEBSHIROZLCQANYFTWPXUMVGJD";
static const char wandering_monster_order[MONSTER_TYPE_ORDER_LENGTH + 1] = "KEBSH0ROZ0CQA0Y0TWP0UMVGJ0";

#define ORDER_POSITION_OFFSET  6                // a pozíció: mélység + rnd(10) − 6
#define ORDER_POSITION_SPREAD  10
#define ORDER_EDGE_SPREAD      5                // a sorrend széléről kicsúszó pozíció helyett: rnd(5) az elején, rnd(5) + 21 a végén

#if MONSTER_TYPE_ORDER_LENGTH != MONSTER_TYPE_COUNT
    #error "a típussorrendben minden típusnak szerepelnie kell"
#endif

uint8_t choose_monster_type(bool wandering)
{
    const char *order = wandering ? wandering_monster_order : initial_monster_order;
    int16_t position;

    do {
        position = (int16_t)game.dungeon_level + (int16_t)rnd(ORDER_POSITION_SPREAD) - ORDER_POSITION_OFFSET;
        if (position < 0) {
            position = rnd(ORDER_EDGE_SPREAD);
        }
        if (position > MONSTER_TYPE_ORDER_LENGTH - 1) {
            position = rnd(ORDER_EDGE_SPREAD) + MONSTER_TYPE_ORDER_LENGTH - ORDER_EDGE_SPREAD;
        }
    } while (order[position] == NOT_WANDERING);

    return order[position];
}

#define HASTED_MONSTER_DEPTH     30             // ettől a mélységtől minden új szörny gyorsított
#define MONSTER_HIT_DIE_SIDES    8              // a HP: szintenként egy 8 oldalú kocka
#define EXPERIENCE_PER_DEPTH     10             // az amulett szintje alatt mélységenként ennyi XP-vel több
#define ARMOR_MIN                (-128)         // az armor 8 bites előjeles

// a véletlen tárgyjel (a xeroc álcája, a hallucináció) ezek egyike; az amulett jele csak az amulett szintjétől
static const uint8_t thing_characters[] = {
    CHAR_POTION, CHAR_SCROLL, CHAR_RING, CHAR_STICK, CHAR_FOOD, CHAR_WEAPON, CHAR_ARMOR, CHAR_STAIRS, CHAR_GOLD, CHAR_AMULET
};

#define THING_CHARACTER_COUNT  (sizeof(thing_characters) / sizeof(thing_characters[0]))

uint8_t choose_random_thing_character(void)
{
    uint8_t count = THING_CHARACTER_COUNT;
    if (game.dungeon_level < AMULET_LEVEL) {
        count--;
    }
    return thing_characters[rnd(count)];
}

uint8_t choose_random_monster_letter(void)
{
    return rnd(MONSTER_TYPE_COUNT) + 'A';
}

// az XP-érték HP-tól függő része (expmod)
static uint16_t calculate_experience_bonus(uint8_t level, int16_t max_hit_points)
{
    uint16_t bonus = level == 1 ? max_hit_points / 8 : max_hit_points / 6;

    if (level > 9) {
        bonus *= 20;
    } else if (level > 6) {
        bonus *= 4;
    }
    return bonus;
}

// a szörny típusa és a típus szerinti, a mélységtől függő statjai, flagjei (alvó), álcája; a célpontja a játékos (new_monster); a helye,
// a szobája, az alatta lévő jel és a csomagja nem változik
static void set_monster_type(struct Monster *monster, uint8_t type)
{
    const struct MonsterType *type_data = &monster_types[type - 'A'];
    uint8_t depth_bonus = game.dungeon_level > AMULET_LEVEL ? game.dungeon_level - AMULET_LEVEL : 0;
    int16_t armor = type_data->armor - depth_bonus;

    monster->type = type;
    monster->experience_level = type_data->experience_level + depth_bonus;
    monster->max_hit_points = ROLL(monster->experience_level, MONSTER_HIT_DIE_SIDES);
    monster->hit_points = monster->max_hit_points;
    monster->armor = armor < ARMOR_MIN ? ARMOR_MIN : armor;
    monster->experience = type_data->experience + depth_bonus * EXPERIENCE_PER_DEPTH
                        + calculate_experience_bonus(monster->experience_level, monster->max_hit_points);
    monster->flags = type_data->flags | MONSTER_SLOW_TURN;
    if (game.dungeon_level >= HASTED_MONSTER_DEPTH) {
        monster->flags |= MONSTER_HASTED;
    }
    monster->destination_item = DESTINATION_PLAYER;
    monster->disguise = type == 'X' ? choose_random_thing_character() : type;
}

uint8_t create_monster(uint8_t type, uint8_t x, uint8_t y)
{
    uint8_t index = allocate_monster();
    if (index == NO_MONSTER) return NO_MONSTER;

    struct Monster *monster = get_monster(index);
    monster->x = x;
    monster->y = y;
    monster->room = get_room_at(x, y);
    set_monster_type(monster, type);
    monster->character_below = get_seen_character(x, y);
    monster->first_pack_item = 0;

    add_map_flags(x, y, TILE_MONSTER);
    // aggravate monster gyűrűvel az új szörny azonnal ébren van; a rekord címe a táblából jön, nem egy hívás eredményéből
    // (README, Oscar64-hibák, 8.)
    if (is_wearing_ring(RING_AGGRAVATE_MONSTER)) {
        start_monster_running(&game.monsters[index - 1]);
    }
    return index;
}

void polymorph_monster(struct Monster *monster)
{
    set_monster_type(monster, choose_random_monster_letter());
    if (is_wearing_ring(RING_AGGRAVATE_MONSTER)) {
        start_monster_running(monster);
    }
}

uint8_t generate_monster(bool wandering, uint8_t x, uint8_t y)
{
    if (game.monster_count == MAX_MONSTERS) return NO_MONSTER;

    return create_monster(choose_monster_type(wandering), x, y);
}

// a Medusa pillantása: az ébren lévő, ki nem kapcsolt Medusáé, ha a játékos nem vak és nem hallucinál, és a játékos szobája világos,
// vagy a Medusa mellette áll; egyetlen esély: a mentődobás előtt elsül, így a sikeres mentődobás után sem próbálkozik újra;
// a sikertelennél a zavarodottság ideje spread(20)-szal nő
static void try_medusa_gaze(struct Monster *monster)
{
    if (monster->type != 'M') return;
    if ((monster->flags & (MONSTER_RUNNING | MONSTER_CANCELLED | MONSTER_ABILITY_USED)) != MONSTER_RUNNING) return;
    if (game.timers[TIMER_BLINDNESS] > 0 || game.timers[TIMER_HALLUCINATION] > 0) return;

    // a folyosórendszer sötét, és a labirintus mezőin is az a játékos szobája
    bool is_player_room_lit = !(game.rooms[game.player.room].flags & ROOM_DARK);
    if (!is_player_room_lit &&
        calculate_distance_squared(monster->x, monster->y, game.player.x, game.player.y) >= MEDUSA_GAZE_DISTANCE_SQUARED) return;

    monster->flags |= MONSTER_ABILITY_USED;
    if (roll_magic_save()) return;

    extend_timer(TIMER_CONFUSION, CONFUSION_DURATION);
    message_format(text_medusa_gaze, prepare_monster_name(monster), NULL, 0);
}

void wake_monster(struct Monster *monster)
{
    // lebegve és stealth gyűrűvel az aljas szörny nem ébred
    if (!(monster->flags & (MONSTER_RUNNING | MONSTER_HELD)) && (monster->flags & MONSTER_MEAN) && game.timers[TIMER_LEVITATION] == 0 &&
        !is_wearing_ring(RING_STEALTH) && rnd(3) != 0) {
        monster->destination_item = DESTINATION_PLAYER;
        monster->flags |= MONSTER_RUNNING;
    }

    try_medusa_gaze(monster);

    // a kapzsi szörnyet nem véletlen ébreszti, és a fogva tartás (MONSTER_HELD) sem tartja vissza; a célpontja a játékos szobájának
    // aranya, ha ott fekszik, különben a játékos
    if ((monster->flags & MONSTER_GREEDY) && !(monster->flags & MONSTER_RUNNING)) {
        monster->flags |= MONSTER_RUNNING;
        uint8_t gold_index = find_room_gold(game.player.room);
        monster->destination_item = gold_index != NO_ITEM ? gold_index : DESTINATION_PLAYER;
    }
}

void start_monster_running(struct Monster *monster)
{
    monster->flags |= MONSTER_RUNNING;
    monster->flags &= ~MONSTER_HELD;
    monster->destination_item = choose_monster_destination(monster);
}

void aggravate_monsters(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        start_monster_running(get_monster(index));
    }
}

void redirect_monsters_to_player(uint8_t item_index)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        struct Monster *monster = get_monster(index);
        if (monster->destination_item == item_index) {
            monster->destination_item = DESTINATION_PLAYER;
        }
    }
}

// a tárgy egy másik szörny célpontja-e (J3)
static bool is_destination_of_other_monster(const struct Monster *monster, uint8_t item_index)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *other = get_monster(index);
        if (other != monster && other->destination_item == item_index) return true;
    }
    return false;
}

uint8_t choose_monster_destination(const struct Monster *monster)
{
    uint8_t carry_chance = monster_types[monster->type - 'A'].carry_chance;
    if (carry_chance == 0 || monster->room == game.player.room || is_monster_visible(monster)) return DESTINATION_PLAYER;

    // tárgyanként külön dobás, a padló listájának sorrendjében
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        // a scare monster tekercs nem lehet célpont
        if (item->type == ITEM_TYPE_SCROLL && item->which == SCROLL_SCARE_MONSTER) continue;
        const struct FloorPosition *position = &item->location.floor_position;
        if (get_room_at(position->x, position->y) != monster->room) continue;
        if (rnd(100) >= carry_chance) continue;
        if (!is_destination_of_other_monster(monster, index)) return index;
    }
    return DESTINATION_PLAYER;
}

void start_wandering_monster_timer(void)
{
    game.wander_timer = spread(WANDER_TIME);
    game.wander_check_tick = 0;
}

// a vándorló szörny (wanderer, 6.2): a vándorló sorrendből választott típus egy véletlen szobában, a játékos területén kívül, ébren,
// a játékos felé; betelt táblánál vagy hely nélkül nem jön létre (J48); szörnyérzékeléssel kirajzolódik
static void create_wandering_monster(void)
{
    if (game.monster_count == MAX_MONSTERS) return;

    uint8_t x;
    uint8_t y;
    if (!find_wandering_monster_tile(&x, &y)) return;

    // a rekord címe a táblából jön, nem egy hívás eredményéből (README, Oscar64-hibák, 8.)
    uint8_t index = create_monster(choose_monster_type(true), x, y);
    struct Monster *monster = &game.monsters[index - 1];
    if (game.timers[TIMER_MONSTER_DETECTION] > 0) {
        draw_detected_monster(monster);
    }
    start_monster_running(monster);
}

void run_wandering_monster_daemon(void)
{
    if (game.wander_timer == 0) {
        game.wander_check_tick++;
        if (game.wander_check_tick >= WANDER_CHECK_INTERVAL) {
            if (rnd(WANDER_CHANCE_DIVISOR) == 0) {
                create_wandering_monster();
                game.wander_timer = spread(WANDER_TIME);
            }
            game.wander_check_tick = 0;
        }
    }
    // az újraindított időzítő is lép még ebben a körben, mint az eredeti BEFORE-időzítője
    if (game.wander_timer > 0) {
        game.wander_timer--;
    }
}

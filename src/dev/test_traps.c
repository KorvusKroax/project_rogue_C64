#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/key.h"
#include "../platform/screen.h"
#include "../combat.h"
#include "../equipment.h"
#include "../explore.h"
#include "../items.h"
#include "../level.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../status.h"
#include "../traps.h"
#include "../view.h"

// a próbaszoba a falaival együtt, a bal falában egy ajtóval; a játékos a belsejében áll, a próbacsapda tőle jobbra
#define TRAP_ROOM_X       5
#define TRAP_ROOM_Y       (MAP_TOP_ROW + 2)
#define TRAP_ROOM_WIDTH   8
#define TRAP_ROOM_HEIGHT  5
#define TRAP_DOOR_Y       (TRAP_ROOM_Y + 2)
#define TRAP_PLAYER_X     (TRAP_ROOM_X + 3)
#define TRAP_PLAYER_Y     (TRAP_ROOM_Y + 2)
#define TRAP_X            (TRAP_PLAYER_X + 1)
#define TRAP_Y            TRAP_PLAYER_Y

#define TRAP_TEST_LEVEL       1                 // a jelenet mélysége
#define TRAP_TEST_SEED        1                 // rögzített mag: a dobássorozat minden futásban ugyanaz
#define TRAP_TEST_KEY         'x'               // az előre leütött billentyű
#define TRAP_TEST_MONSTER     'K'
#define TRAP_TEST_LEVITATION  10                // a lebegés időzítője a próbában
#define TRAP_TEST_HALLUCINATION  10             // a hallucináció időzítője a próbában
#define TRAP_TEST_TRIES_MAX   100               // ennyi elsütésen belül a találat és a hiba is előfordul (rögzített maggal)
#define TRAP_TEST_HIT_POINTS  100               // a találatok próbáiban ennyi HP-ja van a játékosnak: egy találat sem öli meg

#if ARROW_TRAP_DAMAGE_SIDES >= TRAP_TEST_HIT_POINTS || DART_TRAP_DAMAGE_SIDES >= TRAP_TEST_HIT_POINTS
    #error "a próba HP-ja kevés: egy csapdatalálat megölné a játékost"
#endif

// a próbák előtt: a kezdőértékű játékos a próbaszoba belsejében, a TRAP_TEST_LEVEL mélységen, időzítők nélkül; a 0. szoba világos, a többi
// szoba fantom, az első folyosórendszer is; a térkép csak a szobát tartalmazza, a látott térkép üres; nincs szörny és tárgy; az üzenetsáv
// üres; a nézőablak a térkép bal szélén
static void put_trap_scene(void)
{
    clear_map();
    clear_seen_map();
    clear_monsters();
    clear_item_table();
    memset(game.rooms, 0, sizeof(game.rooms));
    struct Room *room = &game.rooms[0];
    room->x = TRAP_ROOM_X;
    room->y = TRAP_ROOM_Y;
    room->width = TRAP_ROOM_WIDTH;
    room->height = TRAP_ROOM_HEIGHT;
    for (uint8_t room_index = 1; room_index < ROOM_COUNT; room_index++) {
        game.rooms[room_index].flags = ROOM_PHANTOM;
    }
    game.rooms[ROOM_COUNT].flags = ROOM_PHANTOM | ROOM_DARK;

    for (uint8_t y = TRAP_ROOM_Y; y < TRAP_ROOM_Y + TRAP_ROOM_HEIGHT; y++) {
        for (uint8_t x = TRAP_ROOM_X; x < TRAP_ROOM_X + TRAP_ROOM_WIDTH; x++) {
            uint8_t character = CHAR_FLOOR;
            if (y == TRAP_ROOM_Y || y == TRAP_ROOM_Y + TRAP_ROOM_HEIGHT - 1) {
                character = CHAR_WALL_HORIZONTAL;
            } else if (x == TRAP_ROOM_X || x == TRAP_ROOM_X + TRAP_ROOM_WIDTH - 1) {
                character = CHAR_WALL_VERTICAL;
            }
            set_map_character(x, y, character);
        }
    }
    set_map_character(TRAP_ROOM_X, TRAP_DOOR_Y, CHAR_DOOR);

    game.dungeon_level = TRAP_TEST_LEVEL;
    game.max_level = TRAP_TEST_LEVEL;
    init_player();
    memset(game.timers, 0, sizeof(game.timers));
    game.player.x = TRAP_PLAYER_X;
    game.player.y = TRAP_PLAYER_Y;
    game.player.room = get_room_at(TRAP_PLAYER_X, TRAP_PLAYER_Y);
    game.view_window_x = 0;
    message_clear();
}

// a próbák után: a játékos kezdőértékekkel, nincs szörny és tárgy, a térkép és a látott térkép üres, a szobatábla nullázva, a mélység
// és a legmélyebb elért szint TRAP_TEST_LEVEL
static void clear_trap_scene(void)
{
    message_clear();
    memset(game.rooms, 0, sizeof(game.rooms));
    clear_monsters();
    clear_item_table();
    clear_map();
    clear_seen_map();
    init_player();
    game.dungeon_level = TRAP_TEST_LEVEL;
    game.max_level = TRAP_TEST_LEVEL;
}

// type csapda az x, y mezőn: rejtve a padló jelével, TILE_REAL nélkül, különben látható csapdajellel
static void put_trap(uint8_t x, uint8_t y, uint8_t type, bool is_hidden)
{
    set_map_character(x, y, is_hidden ? CHAR_FLOOR : CHAR_TRAP);
    remove_map_flags(x, y, TILE_REAL | TILE_TRAP_TYPE);
    add_map_flags(x, y, is_hidden ? type : type | TILE_REAL);
}

static bool is_hidden_trap_at(uint8_t x, uint8_t y)
{
    return get_map_character(x, y) == CHAR_FLOOR && !(get_map_flags(x, y) & TILE_REAL);
}

static bool is_visible_trap_at(uint8_t x, uint8_t y)
{
    return get_map_character(x, y) == CHAR_TRAP && (get_map_flags(x, y) & TILE_REAL);
}

// a játékos mezőjén álló, látható type csapda elsütése futás közben, egy előre leütött billentyűvel, üres üzenetsávval; igaz, ha utána
// a futás véget ért, és a billentyű elveszett
static bool is_trap_sprung(uint8_t type)
{
    put_trap(game.player.x, game.player.y, type, false);
    message_clear();
    start_running(1, 0, false);
    put_key_into_buffer(TRAP_TEST_KEY);
    trigger_trap(game.player.x, game.player.y);
    bool ok = !is_running() && read_key() == 0;
    stop_running();
    return ok;
}

int test_trap_reveal(uint16_t i)
{
    save_test_program_screen();

    // a rejtett csapda a lépésnél felfedődik, és elsül; elhagyva a jele látszik
    put_trap_scene();
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_SLEEP, true);
    bool ok = move_player(1, 0) && game.player.x == TRAP_X && is_visible_trap_at(TRAP_X, TRAP_Y);
    ok = ok && game.turns_unable_to_act == SLEEPING_GAS_TURNS;
    game.turns_unable_to_act = 0;
    ok = ok && move_player(-1, 0) && get_seen_character(TRAP_X, TRAP_Y) == CHAR_TRAP;

    // a szörny alatt rejtve marad: a lépés a szörnyet támadja meg
    put_trap_scene();
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_SLEEP, true);
    create_monster(TRAP_TEST_MONSTER, TRAP_X, TRAP_Y);
    ok = ok && move_player(1, 0) && game.player.x == TRAP_PLAYER_X && is_hidden_trap_at(TRAP_X, TRAP_Y);
    ok = ok && game.turns_unable_to_act == 0;

    // fogva tartva sem a látható, sem a rejtett csapdára nem léphet; a rejtett rejtve marad
    put_trap_scene();
    game.flytrap_grip = 1;
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_SLEEP, false);
    ok = ok && move_player(1, 0) && game.player.x == TRAP_PLAYER_X && is_message_bar_text("You are being held.");
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_SLEEP, true);
    message_clear();
    ok = ok && move_player(1, 0) && game.player.x == TRAP_PLAYER_X && is_message_bar_text("You are being held.");
    ok = ok && is_hidden_trap_at(TRAP_X, TRAP_Y) && game.turns_unable_to_act == 0;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

int test_trap_levitation(uint16_t i)
{
    save_test_program_screen();
    put_trap_scene();
    game.timers[TIMER_LEVITATION] = TRAP_TEST_LEVITATION;
    uint8_t armor = add_item_to_pack(create_item(ITEM_TYPE_ARMOR, ARMOR_RING_MAIL));
    game.worn_armor = armor;
    int8_t armor_class = get_item(armor)->properties.armor_class;

    // lebegve egyik csapda sem sül el: a lépés a csapdára visz, a futás folytatódik, nincs üzenet; a rejtett csapda rejtve marad
    bool ok = true;
    for (uint8_t type = 0; type < TRAP_TYPE_COUNT; type++) {
        game.player.x = TRAP_PLAYER_X;
        put_trap(TRAP_X, TRAP_Y, type, false);
        message_clear();
        start_running(1, 0, false);
        ok = ok && move_player(1, 0) && game.player.x == TRAP_X && game.player.y == TRAP_Y;
        ok = ok && is_running() && is_message_bar_empty();
        stop_running();

        game.player.x = TRAP_PLAYER_X;
        put_trap(TRAP_X, TRAP_Y, type, true);
        ok = ok && move_player(1, 0) && game.player.x == TRAP_X && is_hidden_trap_at(TRAP_X, TRAP_Y) && is_message_bar_empty();
    }

    // a csapdák hatásai közül semmi; a csapóajtó új szintet sem kért
    finish_trapdoor_fall();
    ok = ok && game.dungeon_level == TRAP_TEST_LEVEL && game.player.hit_points == game.player.max_hit_points && !is_player_dead();
    ok = ok && game.turns_unable_to_act == 0 && game.bear_trap_turns == 0 && game.first_floor_item == NO_ITEM;
    ok = ok && get_item(armor)->properties.armor_class == armor_class;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

// a teleportcsapda elsütése, amíg a játékos máshová nem kerül; igaz, ha minden elsütés után a futás véget ért és a billentyű elveszett,
// a játékos máshol áll, és a régi helyén a csapda jele látszik
static bool is_trap_teleport_valid(void)
{
    bool ok = true;
    uint8_t tries = 0;
    while (game.player.x == TRAP_PLAYER_X && game.player.y == TRAP_PLAYER_Y && tries < TRAP_TEST_TRIES_MAX) {
        ok = ok && is_trap_sprung(TRAP_TYPE_TELEPORT);
        tries++;
    }
    ok = ok && (game.player.x != TRAP_PLAYER_X || game.player.y != TRAP_PLAYER_Y);
    return ok && get_seen_character(TRAP_PLAYER_X, TRAP_PLAYER_Y) == CHAR_TRAP;
}

int test_trap_effects(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // a csapóajtó csak új szintet kér; a kérést a finish_trapdoor_fall teljesíti, egyszer; a generálás előtt a képernyő törlődik
    put_trap_scene();
    bool ok = is_trap_sprung(TRAP_TYPE_TRAPDOOR) && is_message_bar_empty() && game.dungeon_level == TRAP_TEST_LEVEL;
    draw_status();
    finish_trapdoor_fall();
    ok = ok && is_message_bar_text("You fell into a trap!");
    ok = ok && is_screen_row(STATUS_ROW, "") && is_screen_row(SCREEN_HEIGHT - 1, "descending...");
    ok = ok && game.dungeon_level == TRAP_TEST_LEVEL + 1 && game.max_level == TRAP_TEST_LEVEL + 1;
    message_clear();
    finish_trapdoor_fall();
    ok = ok && is_message_bar_empty() && game.dungeon_level == TRAP_TEST_LEVEL + 1;

    // az altatógáztól SLEEPING_GAS_TURNS körig nem cselekszik
    put_trap_scene();
    ok = ok && is_trap_sprung(TRAP_TYPE_SLEEP) && is_message_bar_text("A strange white mist envelops you and you fall asleep.");
    ok = ok && game.turns_unable_to_act == SLEEPING_GAS_TURNS;

    // a medvecsapdában BEAR_TRAP_TURNS lépés (az első a szörny megtámadása volna) csak a számlálót csökkenti, de időbe kerül; utána léphet
    put_trap_scene();
    struct Monster *monster = get_monster(create_monster(TRAP_TEST_MONSTER, TRAP_PLAYER_X - 1, TRAP_PLAYER_Y));
    int16_t monster_hit_points = monster->hit_points;
    ok = ok && is_trap_sprung(TRAP_TYPE_BEAR) && is_message_bar_text("You are caught in a bear trap.");
    ok = ok && game.bear_trap_turns == BEAR_TRAP_TURNS;
    for (uint8_t step = 0; step < BEAR_TRAP_TURNS; step++) {
        message_clear();
        ok = ok && move_player(step == 0 ? -1 : 1, 0) && is_message_bar_text("You are still stuck in the bear trap.");
        ok = ok && game.player.x == TRAP_PLAYER_X;
    }
    ok = ok && monster->hit_points == monster_hit_points && game.bear_trap_turns == 0;
    ok = ok && move_player(1, 0) && game.player.x == TRAP_PLAYER_X + 1;

    // a teleport máshová viszi; a csapda jele a régi helyén marad
    put_trap_scene();
    ok = ok && is_trap_teleport_valid();

    // a rozsdacsapda páncél nélkül csak az üzenet, a viselt páncélt rontja
    put_trap_scene();
    ok = ok && is_trap_sprung(TRAP_TYPE_RUST) && is_message_bar_text("A gush of water hits you on the head.");
    uint8_t armor = add_item_to_pack(create_item(ITEM_TYPE_ARMOR, ARMOR_RING_MAIL));
    game.worn_armor = armor;
    int8_t armor_class = get_item(armor)->properties.armor_class;
    ok = ok && is_trap_sprung(TRAP_TYPE_RUST) && get_item(armor)->properties.armor_class == armor_class + 1;

    // a rejtélyes csapda csak üzenetet ír
    put_trap_scene();
    ok = ok && is_trap_sprung(TRAP_TYPE_MYSTERY) && !is_message_bar_empty();
    ok = ok && game.player.x == TRAP_PLAYER_X && game.player.hit_points == game.player.max_hit_points;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

// a padló legutóbb lerakott tárgya egyetlen nyílvessző (+0,+0, azonosítatlan) a játékos egyik szomszédos mezőjén
static bool is_fallen_arrow_valid(void)
{
    uint8_t index = game.first_floor_item;
    if (index == NO_ITEM) return false;

    const struct Item *arrow = get_item(index);
    uint8_t x = arrow->location.floor_position.x;
    uint8_t y = arrow->location.floor_position.y;
    bool is_beside = (uint8_t)(x - game.player.x + 1) <= 2 && (uint8_t)(y - game.player.y + 1) <= 2;
    is_beside = is_beside && (x != game.player.x || y != game.player.y);
    return
        is_beside &&
        arrow->type == ITEM_TYPE_WEAPON &&
        arrow->which == WEAPON_ARROW &&
        arrow->count == 1 &&
        arrow->properties.weapon.hit_bonus == 0 &&
        arrow->properties.weapon.damage_bonus == 0 &&
        !(arrow->flags & ITEM_KNOWN);
}

int test_arrow_trap(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // találatnál 1d6 sebzés, egyébként egy nyílvessző a játékos mellé esik
    put_trap_scene();
    bool ok = true;
    bool is_hit_seen = false;
    bool is_miss_seen = false;
    uint8_t tries = 0;
    while (!(is_hit_seen && is_miss_seen) && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = TRAP_TEST_HIT_POINTS;
        uint8_t first_floor_item = game.first_floor_item;
        ok = ok && is_trap_sprung(TRAP_TYPE_ARROW);
        int16_t damage = TRAP_TEST_HIT_POINTS - game.player.hit_points;
        if (damage > 0) {
            is_hit_seen = true;
            ok = ok && damage <= ARROW_TRAP_DAMAGE_SIDES && game.first_floor_item == first_floor_item;
            ok = ok && is_message_bar_text("Oh no! An arrow shot you.");
        } else {
            is_miss_seen = true;
            ok = ok && game.first_floor_item != first_floor_item && is_fallen_arrow_valid();
            ok = ok && is_message_bar_text("An arrow shoots past you.");
        }
        tries++;
    }
    ok = ok && is_hit_seen && is_miss_seen && !is_player_dead();

    // betelt tárgytáblánál a nyílvessző nem jön létre, az üzenet ugyanaz
    put_trap_scene();
    uint8_t index = allocate_item();
    while (index != NO_ITEM) {
        get_item(index)->type = ITEM_TYPE_FOOD;
        index = allocate_item();
    }
    is_miss_seen = false;
    tries = 0;
    while (!is_miss_seen && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = TRAP_TEST_HIT_POINTS;
        ok = ok && is_trap_sprung(TRAP_TYPE_ARROW);
        is_miss_seen = game.player.hit_points == TRAP_TEST_HIT_POINTS;
        tries++;
    }
    ok = ok && is_miss_seen && game.first_floor_item == NO_ITEM && is_message_bar_text("An arrow shoots past you.");

    // a nyíl ölhet: a halál oka a nyíl
    put_trap_scene();
    tries = 0;
    while (!is_player_dead() && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = 1;
        ok = ok && is_trap_sprung(TRAP_TYPE_ARROW);
        tries++;
    }
    ok = ok && is_player_dead() && get_death_cause() == DEATH_CAUSE_ARROW && is_message_bar_text("An arrow killed you.");

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

#define DART_SUSTAIN_TEST_HITS  10              // ennyi találat a sustain strength gyűrűvel: nélküle szinte biztosan gyengülne

int test_dart_trap(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // találatnál 1d4 sebzés, és sikertelen mentődobásnál az erő eggyel csökken; a hiba csak az üzenet
    put_trap_scene();
    bool ok = true;
    bool is_hit_seen = false;
    bool is_miss_seen = false;
    bool is_weakening_seen = false;
    uint8_t tries = 0;
    while (!(is_hit_seen && is_miss_seen && is_weakening_seen) && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = TRAP_TEST_HIT_POINTS;
        uint8_t strength = game.player.strength;
        ok = ok && is_trap_sprung(TRAP_TYPE_DART);
        int16_t damage = TRAP_TEST_HIT_POINTS - game.player.hit_points;
        if (damage > 0) {
            is_hit_seen = true;
            ok = ok && damage <= DART_TRAP_DAMAGE_SIDES && is_message_bar_text("A small dart just hit you in the shoulder.");
            if (game.player.strength != strength) {
                is_weakening_seen = true;
                ok = ok && game.player.strength == strength - 1;
            }
        } else {
            is_miss_seen = true;
            ok = ok && game.player.strength == strength && is_message_bar_text("A small dart whizzes by your ear and vanishes.");
        }
        tries++;
    }
    ok = ok && is_hit_seen && is_miss_seen && is_weakening_seen && !is_player_dead();

    // a sustain strength gyűrűvel az erő nem csökken
    put_trap_scene();
    put_test_ring(HAND_LEFT, RING_SUSTAIN_STRENGTH, 0);
    uint8_t strength = game.player.strength;
    uint8_t hits = 0;
    tries = 0;
    while (hits < DART_SUSTAIN_TEST_HITS && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = TRAP_TEST_HIT_POINTS;
        ok = ok && is_trap_sprung(TRAP_TYPE_DART);
        if (game.player.hit_points < TRAP_TEST_HIT_POINTS) {
            hits++;
        }
        tries++;
    }
    ok = ok && hits == DART_SUSTAIN_TEST_HITS && game.player.strength == strength;

    // a dart ölhet: a halál oka a dart, és az erő nem csökken
    put_trap_scene();
    strength = game.player.strength;
    tries = 0;
    while (!is_player_dead() && tries < TRAP_TEST_TRIES_MAX) {
        game.player.hit_points = 1;
        ok = ok && is_trap_sprung(TRAP_TYPE_DART);
        tries++;
    }
    ok = ok && is_player_dead() && get_death_cause() == DEATH_CAUSE_DART && game.player.strength == strength;
    ok = ok && is_message_bar_text("A poisoned dart killed you.");

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

// a találati arány próbája: csapdánként és páncélonként ennyi elsütés; a tűrés a várt találatszám körül (a szórás kb. 2,7-szerese)
#define TRAP_HIT_TEST_TRIALS     2000
#define TRAP_HIT_TEST_TOLERANCE  (TRAP_HIT_TEST_TRIALS * 3 / 100)
#define TRAP_TEST_ARMOR          (ARMOR_SUBTYPE_COUNT - 1)   // a plate mail, a legjobb alapvédelmű páncél

// TRAP_HIT_TEST_TRIALS elsütés a játékos mezőjén álló type csapdával, a HP-t minden elsütés előtt visszaállítva; a találatok száma
static uint16_t count_trap_hits(uint8_t type)
{
    put_trap(game.player.x, game.player.y, type, false);
    uint16_t hits = 0;
    for (uint16_t trial = 0; trial < TRAP_HIT_TEST_TRIALS; trial++) {
        game.player.hit_points = TRAP_TEST_HIT_POINTS;
        message_clear();
        trigger_trap(game.player.x, game.player.y);
        if (game.player.hit_points < TRAP_TEST_HIT_POINTS) {
            hits++;
        }
    }
    return hits;
}

// a kapott találatszám legfeljebb a tűréssel tér el attól, amennyi a képletből várható: a HIT_ROLL_SIDES egyformán valószínű dobásból
// ennyi éri el a trap_level szintű csapda szükséges értékét az armor páncél ellen (J10)
static bool is_trap_hit_count_close(uint16_t hits, int16_t trap_level, int8_t armor)
{
    int16_t required = HIT_TARGET_BASE - trap_level - armor;
    uint16_t hitting_rolls = 0;
    for (int16_t roll = 0; roll < HIT_ROLL_SIDES; roll++) {
        if (roll + TRAP_HIT_BONUS >= required) {
            hitting_rolls++;
        }
    }
    uint16_t expected = (uint32_t)TRAP_HIT_TEST_TRIALS * hitting_rolls / HIT_ROLL_SIDES;
    return hits + TRAP_HIT_TEST_TOLERANCE >= expected && hits <= expected + TRAP_HIT_TEST_TOLERANCE;
}

int test_trap_armor(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();
    put_trap_scene();
    int16_t arrow_level = (int16_t)game.player.experience_level - ARROW_TRAP_LEVEL_PENALTY;
    int16_t dart_level = (int16_t)game.player.experience_level + DART_TRAP_LEVEL_BONUS;

    // páncél nélkül
    uint16_t bare_arrow_hits = count_trap_hits(TRAP_TYPE_ARROW);
    uint16_t bare_dart_hits = count_trap_hits(TRAP_TYPE_DART);
    bool ok = is_trap_hit_count_close(bare_arrow_hits, arrow_level, BASE_ARMOR);
    ok = ok && is_trap_hit_count_close(bare_dart_hits, dart_level, BASE_ARMOR);

    // a viselt plate mail ritkábban engedi a találatot
    uint8_t armor = add_item_to_pack(create_item(ITEM_TYPE_ARMOR, TRAP_TEST_ARMOR));
    game.worn_armor = armor;
    int8_t armor_class = get_item(armor)->properties.armor_class;
    uint16_t armored_arrow_hits = count_trap_hits(TRAP_TYPE_ARROW);
    uint16_t armored_dart_hits = count_trap_hits(TRAP_TYPE_DART);
    ok = ok && is_trap_hit_count_close(armored_arrow_hits, arrow_level, armor_class);
    ok = ok && is_trap_hit_count_close(armored_dart_hits, dart_level, armor_class);
    ok = ok && armored_arrow_hits < bare_arrow_hits && armored_dart_hits < bare_dart_hits;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

// a csapdák neve a típusuk sorrendjében
static const char *const trap_test_names[TRAP_TYPE_COUNT] = {
    "a trapdoor",
    "an arrow trap",
    "a sleeping gas trap",
    "a beartrap",
    "a teleport trap",
    "a poison dart trap",
    "a rust trap",
    "a mysterious trap",
};
#define NO_TRAP_FOUND_TEXT  "You have found no trap there."

// az üzenetsáv szövege: a prefix, egy csapda neve és a pont; a csapda típusa, TRAP_TYPE_COUNT, ha a sáv egyik csapdáét sem mutatja
static uint8_t get_trap_type_in_message(const char *prefix)
{
    char expected[SCREEN_WIDTH + 1];
    uint8_t type = 0;
    while (type < TRAP_TYPE_COUNT) {
        strcpy(expected, prefix);
        strcat(expected, trap_test_names[type]);
        strcat(expected, ".");
        if (is_message_bar_text(expected)) break;
        type++;
    }
    return type;
}

// a csapda nevének kiírása (report_trap_at) az x, y mezőről, üres üzenetsávból; a kiírt név csapdatípusa, TRAP_TYPE_COUNT, ha a sáv
// egyik csapda üzenetét sem mutatja
static uint8_t get_reported_trap_type(uint8_t x, uint8_t y)
{
    message_clear();
    report_trap_at(x, y);
    return get_trap_type_in_message("You have found ");
}

// a csapda nevének kiírása az x, y mezőről, üres üzenetsávból; igaz, ha „no trap there”
static bool is_no_trap_reported(uint8_t x, uint8_t y)
{
    message_clear();
    report_trap_at(x, y);
    return is_message_bar_text(NO_TRAP_FOUND_TEXT);
}

int test_trap_identify(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // a látható csapda neve, típusonként; a rajta álló szörny nem takarja el
    put_trap_scene();
    bool ok = true;
    for (uint8_t type = 0; type < TRAP_TYPE_COUNT; type++) {
        put_trap(TRAP_X, TRAP_Y, type, false);
        ok = ok && get_reported_trap_type(TRAP_X, TRAP_Y) == type;
    }
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_DART, false);
    create_monster(TRAP_TEST_MONSTER, TRAP_X, TRAP_Y);
    ok = ok && get_reported_trap_type(TRAP_X, TRAP_Y) == TRAP_TYPE_DART;

    // a rejtett csapda rejtve marad; csapda nélkül és a térképen kívül (a 0. oszlop előtti 255) sincs csapda
    put_trap_scene();
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_BEAR, true);
    ok = ok && is_no_trap_reported(TRAP_X, TRAP_Y) && is_hidden_trap_at(TRAP_X, TRAP_Y);
    ok = ok && is_no_trap_reported(TRAP_PLAYER_X - 1, TRAP_Y) && is_no_trap_reported(UINT8_MAX, TRAP_Y);

    // hallucinálva mindig egy csapda neve, de véletlenszerűen: előbb-utóbb nem a valódié
    put_trap(TRAP_X, TRAP_Y, TRAP_TYPE_BEAR, false);
    game.timers[TIMER_HALLUCINATION] = TRAP_TEST_HALLUCINATION;
    bool is_other_seen = false;
    uint8_t tries = 0;
    while (!is_other_seen && tries < TRAP_TEST_TRIES_MAX) {
        uint8_t type = get_reported_trap_type(TRAP_X, TRAP_Y);
        ok = ok && type < TRAP_TYPE_COUNT;
        is_other_seen = type != TRAP_TYPE_BEAR;
        tries++;
    }
    ok = ok && is_other_seen;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

// a játékos melletti rejtett type csapda keresése futás közben, amíg elő nem kerül; a megtalálás üzenetében álló csapdanév típusa,
// TRAP_TYPE_COUNT, ha a csapda nem került elő, ha addig üzenet jött, vagy ha utána a futás nem ért véget
static uint8_t search_for_test_trap(uint8_t type)
{
    put_trap(TRAP_X, TRAP_Y, type, true);
    uint8_t tries = 0;
    while (tries < TRAP_TEST_TRIES_MAX) {
        message_clear();
        start_running(1, 0, false);
        search_around();
        if (is_visible_trap_at(TRAP_X, TRAP_Y)) break;
        if (!is_message_bar_empty()) return TRAP_TYPE_COUNT;
        tries++;
    }
    bool is_running_stopped = !is_running();
    stop_running();
    if (!is_visible_trap_at(TRAP_X, TRAP_Y) || !is_running_stopped) return TRAP_TYPE_COUNT;
    if ((get_map_flags(TRAP_X, TRAP_Y) & TILE_TRAP_TYPE) != type) return TRAP_TYPE_COUNT;
    return get_trap_type_in_message("You found ");
}

int test_trap_search(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // a megtalált csapda neve, típusonként
    put_trap_scene();
    bool ok = true;
    for (uint8_t type = 0; type < TRAP_TYPE_COUNT; type++) {
        ok = ok && search_for_test_trap(type) == type;
    }

    // hallucinálva mindig egy csapda neve, de véletlenszerűen: előbb-utóbb nem a valódié
    game.timers[TIMER_HALLUCINATION] = TRAP_TEST_HALLUCINATION;
    bool is_other_seen = false;
    uint8_t tries = 0;
    while (!is_other_seen && tries < TRAP_TEST_TRIES_MAX) {
        uint8_t type = search_for_test_trap(TRAP_TYPE_BEAR);
        ok = ok && type < TRAP_TYPE_COUNT;
        is_other_seen = type != TRAP_TYPE_BEAR;
        tries++;
    }
    ok = ok && is_other_seen;

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

int test_level_change(uint16_t i)
{
    game.seed = TRAP_TEST_SEED;
    save_test_program_screen();

    // le a próbaszoba lépcsőjén
    put_trap_scene();
    set_map_character(TRAP_PLAYER_X, TRAP_PLAYER_Y, CHAR_STAIRS);
    draw_status();
    go_down_stairs();
    bool ok = game.dungeon_level == TRAP_TEST_LEVEL + 1 && is_message_bar_empty();
    ok = ok && is_screen_row(STATUS_ROW, "") && is_screen_row(SCREEN_HEIGHT - 1, "descending...");

    // fel az amulettel, az új szint lépcsőjén
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
    game.player.x = game.stairs_x;
    game.player.y = game.stairs_y;
    draw_status();
    go_up_stairs();
    ok = ok && game.dungeon_level == TRAP_TEST_LEVEL && is_message_bar_text("You feel a wrenching sensation in your gut.");
    ok = ok && is_screen_row(STATUS_ROW, "") && is_screen_row(SCREEN_HEIGHT - 1, "ascending...");

    clear_trap_scene();
    restore_test_program_screen();
    return ok;
}

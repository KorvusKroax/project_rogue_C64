#include "tests.h"

#include <stdbool.h>
#include <string.h>

#include "../platform/charset.h"
#include "../explore.h"
#include "../game.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../state.h"
#include "../timers.h"
#include "../traps.h"
#include "../view.h"

// az esetek a térkép közepén, a BASE_X, BASE_Y mezőtől jobbra lefelé épülnek
#define BASE_X  (MAP_COLUMNS / 2)
#define BASE_Y  (MAP_TOP_ROW + MAP_ROWS / 2)

static void put_test_tile(uint8_t offset_x, uint8_t offset_y, uint8_t character)
{
    set_map_character(BASE_X + offset_x, BASE_Y + offset_y, character);
}

// a tesztek folyosó-mezői mind ehhez a folyosórendszerhez tartoznak
#define TEST_PASSAGE_NUMBER  1

static void put_test_passage(uint8_t offset_x, uint8_t offset_y)
{
    put_test_tile(offset_x, offset_y, CHAR_PASSAGE);
    add_map_flags(BASE_X + offset_x, BASE_Y + offset_y, TILE_PASSAGE | TEST_PASSAGE_NUMBER);
}

static bool is_test_step_allowed(uint8_t from_x, uint8_t from_y, uint8_t to_x, uint8_t to_y)
{
    return is_diagonal_step_allowed(BASE_X + from_x, BASE_Y + from_y, BASE_X + to_x, BASE_Y + to_y);
}

static bool is_test_neighbor_visible(uint8_t from_x, uint8_t from_y, uint8_t x, uint8_t y)
{
    return is_neighbor_visible(BASE_X + from_x, BASE_Y + from_y, BASE_X + x, BASE_Y + y);
}

static bool is_test_interesting(int8_t step_x, int8_t step_y)
{
    // a játékos a (2, 2) mezőn áll, hogy mind a nyolc szomszéd pozitív eltolású legyen
    return is_something_interesting_beside(BASE_X + 2, BASE_Y + 2, step_x, step_y);
}

// a (2, 2) mezőről step_x, step_y irányba futva befordul-e, és ha igen, az új irány expected_x, expected_y-e;
// a paraméter címe nem adható át, ezért a helyi másolatoké megy (README, Oscar64-hibák, 15.)
static bool is_test_turn(int8_t step_x, int8_t step_y, int8_t expected_x, int8_t expected_y)
{
    int8_t turn_x = step_x;
    int8_t turn_y = step_y;
    if (!find_passage_turn(BASE_X + 2, BASE_Y + 2, &turn_x, &turn_y)) return false;
    return turn_x == expected_x && turn_y == expected_y;
}

static bool is_test_turn_found(int8_t step_x, int8_t step_y)
{
    int8_t turn_x = step_x;
    int8_t turn_y = step_y;
    return find_passage_turn(BASE_X + 2, BASE_Y + 2, &turn_x, &turn_y);
}

// a (0, 0)..(4, 4) terület padló, a játékos (2, 2) mezője körül
static void put_test_floor(void)
{
    clear_map();
    for (uint8_t y = 0; y < 5; y++) {
        for (uint8_t x = 0; x < 5; x++) {
            put_test_tile(x, y, CHAR_FLOOR);
        }
    }
}

int test_diagonal_step(uint16_t i)
{
    // folyosókanyar: átlósan nem lehet átvágni, ha a sarok egyik mezője kő
    clear_map();
    put_test_passage(0, 0);
    put_test_passage(1, 0);
    put_test_passage(1, 1);
    if (is_test_step_allowed(0, 0, 1, 1)) return false;
    if (!is_test_step_allowed(0, 0, 1, 0)) return false;

    // ajtóra és ajtóról átlósan nem, mert mellette fal van
    clear_map();
    put_test_passage(0, 0);
    put_test_passage(0, 1);
    put_test_tile(1, 0, CHAR_WALL_VERTICAL);
    put_test_tile(1, 1, CHAR_DOOR);
    put_test_tile(1, 2, CHAR_WALL_VERTICAL);
    put_test_tile(2, 0, CHAR_FLOOR);
    put_test_tile(2, 1, CHAR_FLOOR);
    if (is_test_step_allowed(0, 0, 1, 1)) return false;
    if (is_test_step_allowed(1, 1, 2, 0)) return false;
    if (!is_test_step_allowed(0, 1, 1, 1)) return false;

    // szobában átlósan is
    clear_map();
    put_test_tile(0, 0, CHAR_FLOOR);
    put_test_tile(1, 0, CHAR_FLOOR);
    put_test_tile(0, 1, CHAR_FLOOR);
    put_test_tile(1, 1, CHAR_STAIRS);
    if (!is_test_step_allowed(0, 0, 1, 1)) return false;

    clear_map();
    return true;
}

int test_neighbor_visibility(uint16_t i)
{
    // két folyosó-mező átlósan, a sarok mindkét mezője kő: nem látszik
    clear_map();
    put_test_passage(0, 0);
    put_test_passage(1, 1);
    if (is_test_neighbor_visible(0, 0, 1, 1)) return false;

    // folyosókanyar: a sarok egyik mezője folyosó, átlósan is látszik
    put_test_passage(1, 0);
    if (!is_test_neighbor_visible(0, 0, 1, 1)) return false;

    // a titkos folyosó-mező (kőzet jellel) nem látszik
    clear_map();
    put_test_passage(0, 0);
    put_test_tile(1, 0, CHAR_SOLID_ROCK);
    add_map_flags(BASE_X + 1, BASE_Y, TILE_PASSAGE);
    remove_map_flags(BASE_X + 1, BASE_Y, TILE_REAL);
    if (is_test_neighbor_visible(0, 0, 1, 0)) return false;

    // folyosóról a szoba fala nem látszik, az ajtó igen, és az ajtóról a folyosó és a szoba is
    clear_map();
    put_test_passage(0, 0);
    put_test_passage(0, 1);
    put_test_tile(1, 0, CHAR_WALL_VERTICAL);
    put_test_tile(1, 1, CHAR_DOOR);
    put_test_tile(2, 0, CHAR_FLOOR);
    put_test_tile(2, 1, CHAR_FLOOR);
    if (is_test_neighbor_visible(0, 0, 1, 0)) return false;
    if (!is_test_neighbor_visible(0, 0, 1, 1)) return false;
    if (!is_test_neighbor_visible(1, 1, 0, 0)) return false;
    if (!is_test_neighbor_visible(1, 1, 2, 0)) return false;
    if (!is_test_neighbor_visible(1, 1, 1, 0)) return false;

    // szobából a fal és az ajtó is látszik
    if (!is_test_neighbor_visible(2, 0, 1, 0)) return false;
    if (!is_test_neighbor_visible(2, 1, 1, 1)) return false;

    // szoba- és folyosó-mező ajtó nélkül egymás mellett: egyikről sem látszik a másik
    clear_map();
    put_test_tile(0, 0, CHAR_FLOOR);
    put_test_passage(1, 0);
    if (is_test_neighbor_visible(0, 0, 1, 0)) return false;
    if (is_test_neighbor_visible(1, 0, 0, 0)) return false;

    // szobában átlósan is látszik
    clear_map();
    put_test_tile(0, 0, CHAR_FLOOR);
    put_test_tile(1, 1, CHAR_FLOOR);
    if (!is_test_neighbor_visible(0, 0, 1, 1)) return false;

    clear_map();
    return true;
}

int test_careful_run(uint16_t i)
{
    // egyenes folyosó: csak az elülső folyosó-mező számít, a hátsó nem
    clear_map();
    put_test_passage(1, 2);
    put_test_passage(2, 2);
    put_test_passage(3, 2);
    if (is_test_interesting(1, 0)) return false;

    // elágazás: elöl és oldalt is folyosó
    put_test_passage(2, 1);
    if (!is_test_interesting(1, 0)) return false;

    // szobában a fal mellett: az oldalt lévő ajtónál megáll, az átlósnál nem
    put_test_floor();
    put_test_tile(1, 1, CHAR_WALL_HORIZONTAL);
    put_test_tile(2, 1, CHAR_WALL_HORIZONTAL);
    put_test_tile(3, 1, CHAR_DOOR);
    if (is_test_interesting(1, 0)) return false;
    put_test_tile(2, 1, CHAR_DOOR);
    put_test_tile(3, 1, CHAR_WALL_HORIZONTAL);
    if (!is_test_interesting(1, 0)) return false;

    // a lépcső átlósan elöl számít, hátul nem
    put_test_floor();
    put_test_tile(3, 3, CHAR_STAIRS);
    if (!is_test_interesting(1, 0)) return false;
    if (is_test_interesting(-1, 0)) return false;

    // átlós futásnál a hátsó félsík három mezője kimarad, az oldalsó átlók nem
    put_test_floor();
    put_test_tile(1, 2, CHAR_STAIRS);
    if (is_test_interesting(1, 1)) return false;
    put_test_tile(1, 2, CHAR_FLOOR);
    put_test_tile(1, 3, CHAR_STAIRS);
    if (!is_test_interesting(1, 1)) return false;

    // a mögötte álló láthatatlan szörny mellett szörnyérzékeléssel megáll, nélküle nem; az időzítők itt nem ketyegnek
    put_test_floor();
    clear_monsters();
    create_monster('P', BASE_X + 1, BASE_Y + 2);
    if (is_test_interesting(1, 0)) return false;
    game.timers[TIMER_MONSTER_DETECTION] = 1;
    bool is_stopped = is_test_interesting(1, 0);
    game.timers[TIMER_MONSTER_DETECTION] = 0;
    clear_monsters();
    if (!is_stopped) return false;

    clear_map();
    return true;
}

int test_passage_turn(uint16_t i)
{
    // kanyar: jobbra futva lefelé, felfelé futva balra fordul
    clear_map();
    put_test_passage(1, 2);
    put_test_passage(2, 2);
    put_test_passage(2, 3);
    if (!is_test_turn(1, 0, 0, 1)) return false;
    if (!is_test_turn(0, -1, -1, 0)) return false;

    // egyenes folyosóban, ahol továbbmehet, nem fordul; átlósan sem
    if (is_test_turn_found(-1, 0)) return false;
    if (is_test_turn_found(1, 1)) return false;

    // elágazás: mindkét oldalon folyosó
    put_test_passage(2, 1);
    if (is_test_turn_found(1, 0)) return false;

    // zsákutca: egyik oldalon sincs semmi
    clear_map();
    put_test_passage(1, 2);
    put_test_passage(2, 2);
    if (is_test_turn_found(1, 0)) return false;

    // a rejtett folyosó-mező felé nem fordul
    put_test_passage(2, 3);
    remove_map_flags(BASE_X + 2, BASE_Y + 3, TILE_REAL);
    if (is_test_turn_found(1, 0)) return false;

    // ajtó felé igen
    clear_map();
    put_test_passage(1, 2);
    put_test_passage(2, 2);
    put_test_tile(2, 1, CHAR_DOOR);
    if (!is_test_turn(1, 0, 0, -1)) return false;

    // szobában (nem F_PASS mezőn) nem fordul
    put_test_floor();
    put_test_tile(3, 2, CHAR_WALL_VERTICAL);
    put_test_tile(2, 1, CHAR_WALL_HORIZONTAL);
    if (is_test_turn_found(1, 0)) return false;

    clear_map();
    return true;
}

static bool is_test_player_at(uint8_t offset_x, uint8_t offset_y)
{
    return game.player.x == BASE_X + offset_x && game.player.y == BASE_Y + offset_y;
}

// a vakon indított óvatos futás végig sima futás: az ajtó mellett sem áll meg, akkor sem, ha közben visszatér a látás; látva ugyanez
// a futás az első ajtónál megáll
static bool is_blind_careful_run_valid(void)
{
    put_test_floor();
    put_test_tile(2, 1, CHAR_DOOR);
    put_test_tile(3, 3, CHAR_DOOR);
    game.player.x = BASE_X;
    game.player.y = BASE_Y + 2;

    // a vakság a próba alatt nem jár le: az időzítők itt nem ketyegnek
    game.timers[TIMER_BLINDNESS] = 1;
    start_running(1, 0, true);
    bool ok = take_run_step() && take_run_step() && is_running();
    game.timers[TIMER_BLINDNESS] = 0;
    ok = ok && take_run_step() && is_running() && is_test_player_at(3, 2);
    stop_running();

    game.player.x = BASE_X;
    start_running(1, 0, true);
    return ok && take_run_step() && take_run_step() && !is_running() && is_test_player_at(2, 2);
}

// vakon a futás a kanyarban nem fordul be, hanem megáll; látva befordul
static bool is_blind_passage_turn_valid(void)
{
    clear_map();
    put_test_passage(0, 2);
    put_test_passage(1, 2);
    put_test_passage(2, 2);
    put_test_passage(2, 1);
    game.player.x = BASE_X + 1;
    game.player.y = BASE_Y + 2;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);

    game.timers[TIMER_BLINDNESS] = 1;
    start_running(1, 0, false);
    bool ok = take_run_step() && !take_run_step() && !is_running() && is_test_player_at(2, 2);
    game.timers[TIMER_BLINDNESS] = 0;

    game.player.x = BASE_X + 1;
    start_running(1, 0, false);
    ok = ok && take_run_step() && take_run_step() && is_test_player_at(2, 1);
    stop_running();
    return ok;
}

// a lépcsőre lépve a játékos látta a lépcsőt
int test_stairs_seen_by_step(uint16_t i)
{
    clear_monsters();
    put_test_floor();
    put_test_tile(3, 2, CHAR_STAIRS);
    game.player.x = BASE_X + 2;
    game.player.y = BASE_Y + 2;
    game.has_seen_stairs = false;

    bool ok = move_player(1, 0) && game.has_seen_stairs && is_test_player_at(3, 2);

    game.has_seen_stairs = false;
    clear_map();
    return ok;
}

int test_blind_run(uint16_t i)
{
    clear_monsters();
    uint8_t saved_option_flags = options.flags;
    options.flags = OPTION_FOLLOW_PASSAGES;

    bool ok =
        is_blind_careful_run_valid() &&
        is_blind_passage_turn_valid();

    stop_running();
    game.timers[TIMER_BLINDNESS] = 0;
    options.flags = saved_option_flags;
    clear_map();
    return ok;
}

#define RUN_OPTIONS_STATE_COUNT  4
#define OTHER_OPTION_FLAGS       (OPTION_TOMBSTONE | OPTION_FLUSH)

struct RunOptionsState {
    uint8_t     flags;
    const char *text;
};

// az `o` egymás utáni hívásaira, a két opció kikapcsolt állapotából indulva
static const struct RunOptionsState run_options_states[RUN_OPTIONS_STATE_COUNT] = {
    { OPTION_FOLLOW_PASSAGES,                          "Follow corridors: on, jump to end of run: off." },
    { OPTION_JUMP_TO_RUN_END,                          "Follow corridors: off, jump to end of run: on." },
    { OPTION_FOLLOW_PASSAGES | OPTION_JUMP_TO_RUN_END, "Follow corridors: on, jump to end of run: on." },
    { 0,                                               "Follow corridors: off, jump to end of run: off." },
};

int test_run_options(uint16_t i)
{
    uint8_t saved_option_flags = options.flags;
    options.flags = OTHER_OPTION_FLAGS;

    bool ok = true;
    for (uint8_t step = 0; step < RUN_OPTIONS_STATE_COUNT; step++) {
        message_clear();
        toggle_run_options();
        const struct RunOptionsState *state = &run_options_states[step];
        ok = ok && options.flags == (state->flags | OTHER_OPTION_FLAGS) && is_message_bar_text(state->text);
    }

    message_clear();
    options.flags = saved_option_flags;
    return ok;
}

// a tesztszoba: a 0. szoba a BASE_X, BASE_Y sarokkal, falakkal együtt 9 × 5; a bal falán, a 2. sorban ajtó, előtte folyosó-mező
#define SEE_ROOM_WIDTH   9
#define SEE_ROOM_HEIGHT  5
#define SEE_DOOR_Y       2

// a többi szoba fantom, hogy a get_room_at csak a tesztszobát találja; a folyosó-mezők folyosórendszere sötét, mint a generált szinten
static void put_see_test_room(uint8_t flags)
{
    clear_map();
    clear_monsters();
    clear_seen_map();

    for (uint8_t room_index = 0; room_index < ROOM_COUNT; room_index++) {
        game.rooms[room_index].flags = ROOM_PHANTOM;
    }
    game.rooms[PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER)].flags = ROOM_PHANTOM | ROOM_DARK;
    struct Room *room = &game.rooms[0];
    room->x = BASE_X;
    room->y = BASE_Y;
    room->width = SEE_ROOM_WIDTH;
    room->height = SEE_ROOM_HEIGHT;
    room->flags = flags;

    for (uint8_t y = 0; y < SEE_ROOM_HEIGHT; y++) {
        for (uint8_t x = 0; x < SEE_ROOM_WIDTH; x++) {
            uint8_t character = CHAR_FLOOR;
            if (y == 0 || y == SEE_ROOM_HEIGHT - 1) {
                character = CHAR_WALL_HORIZONTAL;
            } else if (x == 0 || x == SEE_ROOM_WIDTH - 1) {
                character = CHAR_WALL_VERTICAL;
            }
            put_test_tile(x, y, character);
        }
    }
    put_test_tile(0, SEE_DOOR_Y, CHAR_DOOR);
    set_map_character(BASE_X - 1, BASE_Y + SEE_DOOR_Y, CHAR_PASSAGE);
    add_map_flags(BASE_X - 1, BASE_Y + SEE_DOOR_Y, TILE_PASSAGE | TEST_PASSAGE_NUMBER);

    game.player.x = BASE_X + 2;
    game.player.y = BASE_Y + 2;
    game.player.room = 0;
}

static struct Monster *put_see_test_monster(uint8_t type, uint8_t offset_x, uint8_t offset_y)
{
    return get_monster(create_monster(type, BASE_X + offset_x, BASE_Y + offset_y));
}

static uint8_t get_test_seen_character(uint8_t offset_x, uint8_t offset_y)
{
    return get_seen_character(BASE_X + offset_x, BASE_Y + offset_y);
}

// világos szoba: a szoba minden szörnye látszik, a phantom nem; belépéskor kirajzolódnak, kilépéskor a helyükre padló (ajtón ajtó) kerül
static bool is_lit_room_drawing_valid(void)
{
    put_see_test_room(0);
    struct Monster *bat = put_see_test_monster('B', 6, 2);
    struct Monster *phantom = put_see_test_monster('P', 6, 3);
    put_see_test_monster('K', 0, SEE_DOOR_Y);

    if (!is_monster_visible(bat) || is_monster_visible(phantom)) return false;

    enter_room(game.player.x, game.player.y);
    if (get_test_seen_character(6, 2) != 'B') return false;
    if (get_test_seen_character(6, 3) != CHAR_FLOOR) return false;
    if (get_test_seen_character(0, SEE_DOOR_Y) != 'K') return false;
    if (bat->character_below != CHAR_FLOOR) return false;

    leave_room(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    if (game.player.room != PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER)) return false;
    if (get_test_seen_character(6, 2) != CHAR_FLOOR) return false;
    return get_test_seen_character(0, SEE_DOOR_Y) == CHAR_DOOR;
}

// sötét szoba: csak a szomszédos szörny látszik, átlósan sarkon át nem; kilépéskor a jele helyére üres mező kerül
static bool is_dark_room_drawing_valid(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *bat = put_see_test_monster('B', 6, 2);
    struct Monster *emu = put_see_test_monster('E', 3, 2);
    struct Monster *snake = put_see_test_monster('S', 3, 3);

    if (is_monster_visible(bat) || !is_monster_visible(emu) || !is_monster_visible(snake)) return false;

    look_around(true);
    if (get_test_seen_character(3, 2) != 'E') return false;
    if (get_test_seen_character(6, 2) != CHAR_SOLID_ROCK) return false;

    leave_room(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    if (get_test_seen_character(3, 2) != CHAR_SOLID_ROCK) return false;

    // a sarok mindkét mezője fal: átlósan nem látszik
    put_test_tile(2, 3, CHAR_WALL_HORIZONTAL);
    put_test_tile(3, 2, CHAR_WALL_VERTICAL);
    game.player.room = 0;
    return !is_monster_visible(snake);
}

// folyosón csak a szomszédos szörny látszik
static bool is_passage_drawing_valid(void)
{
    put_see_test_room(0);
    put_test_passage(0, 6);
    put_test_passage(1, 6);
    put_test_passage(2, 6);
    game.player.x = BASE_X;
    game.player.y = BASE_Y + 6;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);

    struct Monster *near = put_see_test_monster('H', 1, 6);
    struct Monster *far = put_see_test_monster('Z', 2, 6);
    return is_monster_visible(near) && !is_monster_visible(far);
}

// láthatatlan-látással a phantom is látszik, és belépéskor kirajzolódik; vakon akkor sem látszik; az időzítők itt nem ketyegnek
static bool is_see_invisible_drawing_valid(void)
{
    put_see_test_room(0);
    struct Monster *phantom = put_see_test_monster('P', 6, 3);
    game.timers[TIMER_SEE_INVISIBLE] = 1;

    enter_room(game.player.x, game.player.y);
    bool ok = is_monster_visible(phantom) && get_test_seen_character(6, 3) == 'P';
    game.timers[TIMER_BLINDNESS] = 1;
    ok = ok && !is_monster_visible(phantom);

    game.timers[TIMER_BLINDNESS] = 0;
    game.timers[TIMER_SEE_INVISIBLE] = 0;
    return ok;
}

int test_monster_visibility(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_lit_room_drawing_valid() &&
        is_dark_room_drawing_valid() &&
        is_passage_drawing_valid() &&
        is_see_invisible_drawing_valid();

    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

static bool is_test_tile_visible(uint8_t offset_x, uint8_t offset_y)
{
    return is_tile_visible(BASE_X + offset_x, BASE_Y + offset_y);
}

// világos szobában a szoba minden mezője látszik (a fala is), az ajtó előtti folyosó-mező nem; sötét szobában csak a szomszédos;
// folyosón a szomszédos, átlósan csak akkor, ha a sarok legalább egyik mezője járható
int test_tile_visibility(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    put_see_test_room(0);
    bool ok = is_test_tile_visible(6, 3) && is_test_tile_visible(SEE_ROOM_WIDTH - 1, 0)
           && !is_tile_visible(BASE_X - 1, BASE_Y + SEE_DOOR_Y);

    put_see_test_room(ROOM_DARK);
    ok = ok && !is_test_tile_visible(6, 3) && is_test_tile_visible(3, 3);

    put_see_test_room(0);
    put_test_passage(0, 6);
    put_test_passage(1, 7);
    game.player.x = BASE_X;
    game.player.y = BASE_Y + 6;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);
    ok = ok && !is_test_tile_visible(1, 7);
    put_test_passage(1, 6);
    ok = ok && is_test_tile_visible(1, 6) && is_test_tile_visible(1, 7);

    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

// a vakság a próbák alatt nem jár le: az időzítők itt nem ketyegnek
#define BLIND_TEST_TURNS  1

// vakon a világos szobába lépve sem a szoba, sem a szörnyei nem rajzolódnak ki, de a szörnyek felébredhetnek; a látás visszatértekor
// a szoba a szörnyekkel kirajzolódik, „the veil of darkness lifts”
static bool is_blind_room_entry_valid(void)
{
    put_see_test_room(0);
    struct Monster *bat = put_see_test_monster('B', 6, 2);
    struct Monster *orc = put_see_test_monster('O', 6, 3);
    game.timers[TIMER_BLINDNESS] = BLIND_TEST_TURNS;
    message_clear();

    if (is_monster_visible(bat) || is_test_tile_visible(3, 2)) return false;
    enter_room(game.player.x, game.player.y);
    if (get_test_seen_character(6, 2) != CHAR_SOLID_ROCK || get_test_seen_character(3, 2) != CHAR_SOLID_ROCK) return false;
    if (!(orc->flags & MONSTER_RUNNING)) return false;

    end_timer_early(TIMER_BLINDNESS);
    return get_test_seen_character(6, 2) == 'B' && get_test_seen_character(6, 3) == 'O' && get_test_seen_character(3, 2) == CHAR_FLOOR
        && is_message_bar_text("The veil of darkness lifts.");
}

// vakon a sötét szobában a look_around csak a játékos jelét rajzolja, a szomszédos szörnyét nem, de a szörny felébredhet; a lámpafény
// nem törlődik; kilépéskor a padló marad, és a képernyőn látott szörnyjel helyére padló kerül
static bool is_blind_dark_room_valid(void)
{
    put_see_test_room(ROOM_DARK);
    forget_previous_position();
    look_around(true);
    game.timers[TIMER_BLINDNESS] = BLIND_TEST_TURNS;

    struct Monster *orc = put_see_test_monster('O', 4, 2);
    game.player.x++;
    look_around(true);
    if (get_test_seen_character(1, 1) != CHAR_FLOOR) return false;
    if (get_test_seen_character(4, 2) != CHAR_SOLID_ROCK || get_test_seen_character(3, 2) != CHAR_PLAYER) return false;
    if (!(orc->flags & MONSTER_RUNNING)) return false;

    draw_tile(BASE_X + 5, BASE_Y + 2, 'E');
    game.player.x = BASE_X;
    leave_room(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    return get_test_seen_character(1, 1) == CHAR_FLOOR && get_test_seen_character(5, 2) == CHAR_FLOOR;
}

// a látás visszatértekor a folyosón nincs mit kirajzolni
static bool is_blind_passage_sight_valid(void)
{
    put_see_test_room(0);
    game.player.x = BASE_X - 1;
    game.player.y = BASE_Y + SEE_DOOR_Y;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);
    game.timers[TIMER_BLINDNESS] = BLIND_TEST_TURNS;

    end_timer_early(TIMER_BLINDNESS);
    return get_test_seen_character(3, 2) == CHAR_SOLID_ROCK;
}

int test_blind_view(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_blind_room_entry_valid() &&
        is_blind_dark_room_valid() &&
        is_blind_passage_sight_valid();

    game.timers[TIMER_BLINDNESS] = 0;
    message_clear();
    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

// a szörnyérzékelés a próbák alatt nem jár le: az időzítők itt nem ketyegnek
#define DETECTION_TEST_TURNS  1

// szörnyérzékeléskor minden szörny kirajzolódik: a látott a betűjével, a nem látott (a folyosón álló és a láthatatlan) inverzen; ha
// nincs nem látott, a kirajzolás hamisat ad; a hatás végén a nem látottak helyére az alattuk lévő jel kerül, a látotté marad
static bool is_detected_monster_drawing_valid(void)
{
    put_see_test_room(0);
    put_see_test_monster('B', 6, 2);
    if (show_detected_monsters() || get_test_seen_character(6, 2) != 'B') return false;

    uint8_t passage_x = BASE_X - 1;
    uint8_t passage_y = BASE_Y + SEE_DOOR_Y;
    draw_tile(passage_x, passage_y, CHAR_PASSAGE);
    create_monster('H', passage_x, passage_y);
    draw_tile(BASE_X + 6, BASE_Y + 3, CHAR_FLOOR);
    put_see_test_monster('P', 6, 3);
    game.timers[TIMER_MONSTER_DETECTION] = DETECTION_TEST_TURNS;
    if (!show_detected_monsters()) return false;
    if (get_seen_character(passage_x, passage_y) != 'H' + INVERSE_OFFSET || get_test_seen_character(6, 3) != 'P' + INVERSE_OFFSET) return false;

    game.timers[TIMER_MONSTER_DETECTION] = 0;
    hide_detected_monsters();
    return get_test_seen_character(6, 2) == 'B' && get_seen_character(passage_x, passage_y) == CHAR_PASSAGE
        && get_test_seen_character(6, 3) == CHAR_FLOOR;
}

// szörnyérzékeléssel belépéskor a nem látott (láthatatlan) szörny inverzen rajzolódik ki; kilépéskor a szörnyek jele inverzen marad
static bool is_detected_room_drawing_valid(void)
{
    put_see_test_room(0);
    put_see_test_monster('B', 6, 2);
    put_see_test_monster('P', 6, 3);
    game.timers[TIMER_MONSTER_DETECTION] = DETECTION_TEST_TURNS;

    enter_room(game.player.x, game.player.y);
    if (get_test_seen_character(6, 2) != 'B' || get_test_seen_character(6, 3) != 'P' + INVERSE_OFFSET) return false;

    game.player.x = BASE_X;
    leave_room(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    return get_test_seen_character(6, 2) == 'B' + INVERSE_OFFSET && get_test_seen_character(6, 3) == 'P' + INVERSE_OFFSET;
}

// szörnyérzékeléssel a look_around a láthatatlan szörny mezőjét kihagyja: nem rajzol oda, és nem ébreszti fel; a láthatatlanná tett
// kapzsi ork nélküle felébred, és a helyén a padló látszik
static bool is_detected_invisible_monster_skipped(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *orc = put_see_test_monster('O', 3, 2);
    orc->flags |= MONSTER_INVISIBLE;
    draw_tile(BASE_X + 3, BASE_Y + 2, 'O' + INVERSE_OFFSET);
    game.timers[TIMER_MONSTER_DETECTION] = DETECTION_TEST_TURNS;

    forget_previous_position();
    look_around(true);
    if ((orc->flags & MONSTER_RUNNING) || get_test_seen_character(3, 2) != 'O' + INVERSE_OFFSET) return false;

    game.timers[TIMER_MONSTER_DETECTION] = 0;
    look_around(true);
    return (orc->flags & MONSTER_RUNNING) && get_test_seen_character(3, 2) == CHAR_FLOOR;
}

int test_monster_detection_view(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_detected_monster_drawing_valid() &&
        is_detected_room_drawing_valid() &&
        is_detected_invisible_monster_skipped();

    game.timers[TIMER_MONSTER_DETECTION] = 0;
    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

#define HALLUCINATION_TEST_ROUNDS  20           // ennyi újrasorsolás közül legalább egy más jelet ad (rögzített maggal)
#define HALLUCINATION_TEST_SEED    1

// a véletlen tárgyjelek egyike-e (choose_random_thing_character)
static bool is_thing_character(uint8_t character)
{
    switch (character) {
        case CHAR_POTION:
        case CHAR_SCROLL:
        case CHAR_RING:
        case CHAR_STICK:
        case CHAR_FOOD:
        case CHAR_WEAPON:
        case CHAR_ARMOR:
        case CHAR_STAIRS:
        case CHAR_GOLD:
        case CHAR_AMULET:
            return true;
    }
    return false;
}

static bool is_monster_letter(uint8_t character)
{
    return character >= 'A' && character <= 'Z';
}

// bájital a tesztszoba offset_x, offset_y mezőjén
static void put_hallucination_test_potion(uint8_t offset_x, uint8_t offset_y)
{
    put_item_on_floor(create_item(ITEM_TYPE_POTION, 0), BASE_X + offset_x, BASE_Y + offset_y);
}

// lépcső a tesztszoba offset_x, offset_y mezőjén
static void put_hallucination_test_stairs(uint8_t offset_x, uint8_t offset_y, bool has_seen_stairs)
{
    put_test_tile(offset_x, offset_y, CHAR_STAIRS);
    game.stairs_x = BASE_X + offset_x;
    game.stairs_y = BASE_Y + offset_y;
    game.has_seen_stairs = has_seen_stairs;
}

// hallucinálva a körülnézés: a szomszédos szörny véletlen betűt, a tárgy véletlen tárgyjelet kap, a padló és a már látott lépcső
// nem változik; időt nem vivő akció után a tárgy a valódi jelével rajzolódik; a még nem látott lépcső véletlen tárgyjelet kap
static bool is_hallucinated_look_valid(void)
{
    put_see_test_room(ROOM_DARK);
    clear_item_table();
    put_hallucination_test_potion(3, 2);
    put_see_test_monster('B', 3, 3);
    put_hallucination_test_stairs(1, 3, true);
    game.timers[TIMER_HALLUCINATION] = 1;
    forget_previous_position();

    bool is_potion_changed = false;
    bool is_bat_changed = false;
    for (uint8_t round = 0; round < HALLUCINATION_TEST_ROUNDS; round++) {
        look_around(true);
        uint8_t potion_character = get_test_seen_character(3, 2);
        uint8_t bat_character = get_test_seen_character(3, 3);
        if (!is_thing_character(potion_character) || !is_monster_letter(bat_character)) return false;
        if (get_test_seen_character(1, 3) != CHAR_STAIRS || get_test_seen_character(1, 1) != CHAR_FLOOR) return false;
        is_potion_changed = is_potion_changed || potion_character != CHAR_POTION;
        is_bat_changed = is_bat_changed || bat_character != 'B';
    }
    if (!is_potion_changed || !is_bat_changed) return false;

    draw_tile(BASE_X + 3, BASE_Y + 2, CHAR_SCROLL);
    look_around(false);
    if (get_test_seen_character(3, 2) != CHAR_POTION) return false;

    game.has_seen_stairs = false;
    bool is_stairs_changed = false;
    for (uint8_t round = 0; round < HALLUCINATION_TEST_ROUNDS; round++) {
        look_around(true);
        uint8_t stairs_character = get_test_seen_character(1, 3);
        if (!is_thing_character(stairs_character)) return false;
        is_stairs_changed = is_stairs_changed || stairs_character != CHAR_STAIRS;
    }
    return is_stairs_changed;
}

// a világos tesztszoba: bájital a (6, 2), denevér a (6, 3), álcázott xeroc a (4, 3), még nem látott lépcső a (7, 1) mezőn, a folyosón
// egy hobgoblin; a szoba a valódi jelekkel kirajzolva, hallucinálva és szörnyérzékeléssel
static void put_hallucination_test_room(void)
{
    put_see_test_room(0);
    clear_item_table();
    put_hallucination_test_potion(6, 2);
    put_see_test_monster('B', 6, 3);
    put_see_test_monster('X', 4, 3);
    put_hallucination_test_stairs(7, 1, false);
    create_monster('H', BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    enter_room(game.player.x, game.player.y);
    game.timers[TIMER_HALLUCINATION] = 1;
    game.timers[TIMER_MONSTER_DETECTION] = 1;
}

// a kör eleji újrasorsolás: a látható tárgy és a még nem látott lépcső tárgyjelet, a látható szörny betűt, az álcázott xeroc tárgyjelet,
// a nem látott (szörnyérzékeléssel) inverz betűt kap; a hallucináció végén a valódi jelek jönnek vissza, a nem látott szörny inverzen
// a típusával, „Everything looks SO boring now.”; vakon nincs visszarajzolás és üzenet sem
static bool is_hallucination_reroll_valid(void)
{
    put_hallucination_test_room();
    // a szobába lépés a valódi jeleket rajzolja
    if (get_test_seen_character(6, 2) != CHAR_POTION || get_test_seen_character(6, 3) != 'B') return false;

    const struct Monster *xeroc = &game.monsters[1];
    bool is_potion_changed = false;
    bool is_bat_changed = false;
    for (uint8_t round = 0; round < HALLUCINATION_TEST_ROUNDS; round++) {
        reroll_hallucinated_characters();
        uint8_t potion_character = get_test_seen_character(6, 2);
        uint8_t bat_character = get_test_seen_character(6, 3);
        uint8_t hobgoblin_character = get_seen_character(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
        if (!is_thing_character(potion_character) || !is_thing_character(get_test_seen_character(7, 1))) return false;
        if (!is_monster_letter(bat_character) || !is_thing_character(get_test_seen_character(4, 3))) return false;
        if (hobgoblin_character < INVERSE_OFFSET || !is_monster_letter(hobgoblin_character - INVERSE_OFFSET)) return false;
        is_potion_changed = is_potion_changed || potion_character != CHAR_POTION;
        is_bat_changed = is_bat_changed || bat_character != 'B';
    }
    if (!is_potion_changed || !is_bat_changed) return false;

    message_clear();
    end_timer_early(TIMER_HALLUCINATION);
    if (get_test_seen_character(6, 2) != CHAR_POTION || get_test_seen_character(6, 3) != 'B') return false;
    if (get_test_seen_character(4, 3) != xeroc->disguise) return false;
    if (get_seen_character(BASE_X - 1, BASE_Y + SEE_DOOR_Y) != 'H' + INVERSE_OFFSET) return false;
    if (!is_message_bar_text("Everything looks SO boring now.")) return false;

    game.timers[TIMER_HALLUCINATION] = 1;
    game.timers[TIMER_BLINDNESS] = 1;
    draw_tile(BASE_X + 6, BASE_Y + 2, CHAR_SCROLL);
    message_clear();
    end_timer_early(TIMER_HALLUCINATION);
    game.timers[TIMER_BLINDNESS] = 0;
    return get_test_seen_character(6, 2) == CHAR_SCROLL && is_message_bar_empty();
}

// a látott térkép ellenőrzőösszege: két kép összevetéséhez
static uint16_t calculate_seen_map_checksum(void)
{
    uint16_t checksum = 0;
    for (uint8_t y = MAP_TOP_ROW; y < MAP_TOP_ROW + MAP_ROWS; y++) {
        for (uint8_t x = 0; x < MAP_COLUMNS; x++) {
            checksum = (checksum << 1 | checksum >> 15) + get_seen_character(x, y);
        }
    }
    return checksum;
}

// az újrasorsolás ugyanabból az állapotból a nézőablak bal és jobb szélső helyzetében is ugyanazokat a dobásokat és ugyanazt a látott
// térképet adja
static bool is_reroll_independent_of_view_window(void)
{
    uint8_t saved_view_window_x = game.view_window_x;

    game.seed = HALLUCINATION_TEST_SEED;
    put_hallucination_test_room();
    game.view_window_x = 0;
    reroll_hallucinated_characters();
    uint32_t first_seed = game.seed;
    uint16_t first_checksum = calculate_seen_map_checksum();

    game.seed = HALLUCINATION_TEST_SEED;
    put_hallucination_test_room();
    game.view_window_x = VIEW_WINDOW_X_MAX;
    reroll_hallucinated_characters();
    bool ok = game.seed == first_seed && calculate_seen_map_checksum() == first_checksum;

    game.view_window_x = saved_view_window_x;
    return ok;
}

int test_hallucination_view(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_hallucinated_look_valid() &&
        is_hallucination_reroll_valid() &&
        is_reroll_independent_of_view_window();

    game.timers[TIMER_HALLUCINATION] = 0;
    game.timers[TIMER_MONSTER_DETECTION] = 0;
    game.has_seen_stairs = false;
    message_clear();
    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_item_table();
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

#define WAKE_TEST_SEED       12345
#define WAKE_TEST_ROUNDS     150                // ennyiszer lép be a játékos az aljas szörny szobájába
#define WAKE_TEST_EXPECTED   (WAKE_TEST_ROUNDS * 2 / 3)
#define WAKE_TEST_TOLERANCE  (WAKE_TEST_ROUNDS / 10)

#if WAKE_TEST_ROUNDS > 255
    #error "a WAKE_TEST_ROUNDS számlálója 8 bites"
#endif

// az aljas szörny (hobgoblin) a szobájába lépve kb. 2/3 eséllyel ébred, rögzített maggal; sötét szobában is
static bool is_mean_monster_waking_valid(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *hobgoblin = put_see_test_monster('H', 6, 2);
    game.seed = WAKE_TEST_SEED;

    uint8_t woken_count = 0;
    for (uint8_t round = 0; round < WAKE_TEST_ROUNDS; round++) {
        hobgoblin->flags &= ~MONSTER_RUNNING;
        enter_room(game.player.x, game.player.y);
        if (hobgoblin->flags & MONSTER_RUNNING) {
            woken_count++;
        }
    }
    return woken_count >= WAKE_TEST_EXPECTED - WAKE_TEST_TOLERANCE && woken_count <= WAKE_TEST_EXPECTED + WAKE_TEST_TOLERANCE;
}

// a nem aljas, nem kapzsi szörny (kentaur), és a fogva tartott aljas sem ébred, sem belépéskor, sem a játékos mellett
static bool is_sleeping_monster_waking_valid(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *centaur = put_see_test_monster('C', 3, 2);
    struct Monster *hobgoblin = put_see_test_monster('H', 2, 3);
    hobgoblin->flags |= MONSTER_HELD;

    for (uint8_t round = 0; round < WAKE_TEST_ROUNDS; round++) {
        enter_room(game.player.x, game.player.y);
        look_around(true);
    }
    return !(centaur->flags & MONSTER_RUNNING) && !(hobgoblin->flags & MONSTER_RUNNING);
}

#define LEVITATION_TEST_TURNS  1000             // a lebegés ideje: a teszt alatt nem jár le (az időzítők itt nem ketyegnek)

// a lebegő játékosra az aljas szörny (hobgoblin) sem belépéskor, sem a játékos mellett nem ébred; a kapzsi (ork) igen
static bool is_levitating_waking_valid(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *hobgoblin = put_see_test_monster('H', 2, 3);
    struct Monster *orc = put_see_test_monster('O', 6, 2);
    game.timers[TIMER_LEVITATION] = LEVITATION_TEST_TURNS;

    for (uint8_t round = 0; round < WAKE_TEST_ROUNDS; round++) {
        enter_room(game.player.x, game.player.y);
        look_around(true);
    }
    game.timers[TIMER_LEVITATION] = 0;
    return !(hobgoblin->flags & MONSTER_RUNNING) && (orc->flags & MONSTER_RUNNING);
}

// a tesztgyűrű levétele a hand kézről, a tárgytábla helye felszabadul
static void remove_test_ring(uint8_t hand)
{
    free_item(game.worn_rings[hand]);
    game.worn_rings[hand] = NO_ITEM;
}

// stealth gyűrűvel az aljas szörny (hobgoblin) sem belépéskor, sem a játékos mellett nem ébred; a kapzsi (ork) igen
static bool is_stealthy_waking_valid(void)
{
    put_see_test_room(ROOM_DARK);
    struct Monster *hobgoblin = put_see_test_monster('H', 2, 3);
    struct Monster *orc = put_see_test_monster('O', 6, 2);
    put_test_ring(HAND_LEFT, RING_STEALTH, 0);

    for (uint8_t round = 0; round < WAKE_TEST_ROUNDS; round++) {
        enter_room(game.player.x, game.player.y);
        look_around(true);
    }
    remove_test_ring(HAND_LEFT);
    return !(hobgoblin->flags & MONSTER_RUNNING) && (orc->flags & MONSTER_RUNNING);
}

// aggravate monster gyűrűvel az új szörny (kentaur, nem aljas) ébren születik, a célpontja a játékos; gyűrű nélkül alszik
static bool is_aggravated_creation_valid(void)
{
    put_see_test_room(0);
    put_see_test_monster('C', 6, 2);
    bool ok = !(game.monsters[0].flags & MONSTER_RUNNING);

    put_test_ring(HAND_RIGHT, RING_AGGRAVATE_MONSTER, 0);
    put_see_test_monster('C', 5, 2);
    // a rekord címe a táblából jön, nem egy hívás eredményéből (README, Oscar64-hibák, 8.)
    const struct Monster *centaur = &game.monsters[1];
    ok = ok && (centaur->flags & MONSTER_RUNNING) && centaur->destination_item == DESTINATION_PLAYER;
    remove_test_ring(HAND_RIGHT);
    return ok;
}

// a kapzsi szörny (ork) mindig ébred: belépéskor, kilépéskor és a játékos mellett, a célpontja a játékos;
// a look_around csak a szomszédosat ébreszti
static bool is_greedy_monster_waking_valid(void)
{
    put_see_test_room(0);
    struct Monster *orc = put_see_test_monster('O', 6, 2);
    orc->destination_item = 1;

    enter_room(game.player.x, game.player.y);
    if (!(orc->flags & MONSTER_RUNNING) || orc->destination_item != DESTINATION_PLAYER) return false;

    orc->flags &= ~MONSTER_RUNNING;
    leave_room(BASE_X - 1, BASE_Y + SEE_DOOR_Y);
    if (!(orc->flags & MONSTER_RUNNING)) return false;

    orc->flags &= ~MONSTER_RUNNING;
    game.player.room = 0;
    struct Monster *neighbor_orc = put_see_test_monster('O', 3, 3);
    look_around(true);
    return !(orc->flags & MONSTER_RUNNING) && (neighbor_orc->flags & MONSTER_RUNNING);
}

// folyosón (új szint kezdetén) az enter_room a folyosórendszer szörnyeit nem ébreszti
static bool is_passage_entry_waking_valid(void)
{
    put_see_test_room(0);
    uint8_t passage_x = BASE_X - 2;
    uint8_t passage_y = BASE_Y + SEE_DOOR_Y;
    set_map_character(passage_x, passage_y, CHAR_PASSAGE);
    add_map_flags(passage_x, passage_y, TILE_PASSAGE | TEST_PASSAGE_NUMBER);
    struct Monster *orc = get_monster(create_monster('O', passage_x, passage_y));

    game.player.x = BASE_X - 1;
    enter_room(game.player.x, game.player.y);
    return !(orc->flags & MONSTER_RUNNING);
}

// a start_monster_running a nem aljas, fogva tartott szörnyet (kentaur) is elindítja, a fogva tartás megszűnik, a célpont a játékos
static bool is_forced_waking_valid(void)
{
    put_see_test_room(0);
    put_see_test_monster('C', 6, 2);
    // a rekord címe a táblából jön, nem egy hívás eredményéből (README, Oscar64-hibák, 8.)
    struct Monster *centaur = &game.monsters[0];
    centaur->flags |= MONSTER_HELD;
    centaur->destination_item = 1;

    start_monster_running(centaur);
    if ((centaur->flags & (MONSTER_RUNNING | MONSTER_HELD)) != MONSTER_RUNNING) return false;
    return centaur->destination_item == DESTINATION_PLAYER;
}

int test_monster_waking(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_mean_monster_waking_valid() &&
        is_sleeping_monster_waking_valid() &&
        is_levitating_waking_valid() &&
        is_stealthy_waking_valid() &&
        is_greedy_monster_waking_valid() &&
        is_passage_entry_waking_valid() &&
        is_forced_waking_valid() &&
        is_aggravated_creation_valid();

    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

#define GAZE_TEST_SEED      1
#define GAZE_TEST_TRIALS    40                  // ennyi Medusa néz a játékosra; a mentődobás az 1. szinten 4/20 eséllyel sikerül
#define GAZE_TEST_REPEATS   20                  // az elsütött pillantás után ennyi újabb ébresztés sem próbálkozik
#define GAZE_TEST_TIMER_TURNS  1000             // a vakság és a hallucináció ideje a tesztben

// ébren lévő Medusa a tesztszoba offset_x, offset_y mezőjén; a játékos nem zavarodott, az üzenetsáv üres; a rekord címe a táblából
// jön, nem egy hívás eredményéből (README, Oscar64-hibák, 8.)
static struct Monster *put_gaze_test_medusa(uint8_t room_flags, uint8_t offset_x, uint8_t offset_y)
{
    put_see_test_room(room_flags);
    put_see_test_monster('M', offset_x, offset_y);
    struct Monster *medusa = &game.monsters[game.monster_count - 1];
    medusa->flags |= MONSTER_RUNNING;
    game.timers[TIMER_CONFUSION] = 0;
    message_clear();
    return medusa;
}

// a pillantás elsült-e: a jelzője áll, és a játékos zavarodott, a text üzenettel, vagy (sikeres mentődobásnál) nem zavarodott,
// üzenet nélkül; után GAZE_TEST_REPEATS újabb ébresztés sem változtat a zavarodottságon; a zavarodottat a confused_count számolja
static bool is_gaze_fired(struct Monster *medusa, const char *text, uint8_t *confused_count)
{
    wake_monster(medusa);
    if (!(medusa->flags & MONSTER_ABILITY_USED)) return false;

    uint16_t confusion = game.timers[TIMER_CONFUSION];
    bool ok = confusion > 0 ? is_message_bar_text(text) : is_message_bar_empty();
    if (confusion > 0) {
        (*confused_count)++;
    }
    for (uint8_t repeat = 0; repeat < GAZE_TEST_REPEATS; repeat++) {
        wake_monster(medusa);
    }
    return ok && game.timers[TIMER_CONFUSION] == confusion;
}

// a pillantás nem sül el: GAZE_TEST_REPEATS ébresztés után sincs jelzője, és a játékos nem zavarodott
static bool is_gaze_held_back(struct Monster *medusa)
{
    for (uint8_t repeat = 0; repeat < GAZE_TEST_REPEATS; repeat++) {
        wake_monster(medusa);
    }
    return !(medusa->flags & MONSTER_ABILITY_USED) && game.timers[TIMER_CONFUSION] == 0;
}

// világos szobában a távoli Medusa is néz, egyszer: a mentődobás többnyire nem sikerül, de néha igen, és utána sem próbálkozik újra
static bool is_lit_room_gaze_valid(void)
{
    game.seed = GAZE_TEST_SEED;
    uint8_t confused_count = 0;
    for (uint8_t trial = 0; trial < GAZE_TEST_TRIALS; trial++) {
        struct Monster *medusa = put_gaze_test_medusa(0, 6, 2);
        if (!is_gaze_fired(medusa, "The medusa's gaze has confused you.", &confused_count)) return false;
    }
    return confused_count > 0 && confused_count < GAZE_TEST_TRIALS;
}

// sötét szobában és folyosón csak a szomszédos Medusa néz; a nem látott Medusa neve "something"
static bool is_dark_gaze_valid(void)
{
    uint8_t confused_count = 0;

    // sötét szoba: a távoli nem, a szomszédos igen
    struct Monster *medusa = put_gaze_test_medusa(ROOM_DARK, 6, 2);
    if (!is_gaze_held_back(medusa)) return false;
    medusa = put_gaze_test_medusa(ROOM_DARK, 2, 3);
    if (!is_gaze_fired(medusa, "The medusa's gaze has confused you.", &confused_count)) return false;

    // folyosón a világos szoba Medusája csak az ajtóban, a játékos mellett néz
    medusa = put_gaze_test_medusa(0, 6, 2);
    game.player.x = BASE_X - 1;
    game.player.y = BASE_Y + SEE_DOOR_Y;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);
    if (!is_gaze_held_back(medusa)) return false;

    medusa = put_gaze_test_medusa(0, 0, SEE_DOOR_Y);
    game.player.x = BASE_X - 1;
    game.player.y = BASE_Y + SEE_DOOR_Y;
    game.player.room = PASSAGE_ROOM_INDEX(TEST_PASSAGE_NUMBER);
    if (!is_gaze_fired(medusa, "The medusa's gaze has confused you.", &confused_count)) return false;

    // a világos szobából a sötét folyosó Medusája nem látszik, de néz; addig próbálja, amíg a pillantás meg nem zavarja a játékost
    uint8_t unseen_confused_count = 0;
    for (uint8_t trial = 0; trial < GAZE_TEST_TRIALS && unseen_confused_count == 0; trial++) {
        medusa = put_gaze_test_medusa(0, (uint8_t)-1, SEE_DOOR_Y);
        if (!is_gaze_fired(medusa, "Something's gaze has confused you.", &unseen_confused_count)) return false;
    }
    return unseen_confused_count > 0;
}

// vakon, hallucinálva és kikapcsolva a Medusa nem néz
static bool is_gaze_prevented_valid(void)
{
    struct Monster *medusa = put_gaze_test_medusa(0, 6, 2);
    game.timers[TIMER_BLINDNESS] = GAZE_TEST_TIMER_TURNS;
    bool ok = is_gaze_held_back(medusa);
    game.timers[TIMER_BLINDNESS] = 0;

    medusa = put_gaze_test_medusa(0, 6, 2);
    game.timers[TIMER_HALLUCINATION] = GAZE_TEST_TIMER_TURNS;
    ok = ok && is_gaze_held_back(medusa);
    game.timers[TIMER_HALLUCINATION] = 0;

    medusa = put_gaze_test_medusa(0, 6, 2);
    medusa->flags |= MONSTER_CANCELLED;
    return ok && is_gaze_held_back(medusa);
}

int test_medusa_gaze(uint16_t i)
{
    struct Room saved_rooms[ROOM_TABLE_SIZE];
    memcpy(saved_rooms, game.rooms, sizeof(saved_rooms));

    bool ok =
        is_lit_room_gaze_valid() &&
        is_dark_gaze_valid() &&
        is_gaze_prevented_valid();

    game.timers[TIMER_CONFUSION] = 0;
    message_clear();
    memcpy(game.rooms, saved_rooms, sizeof(saved_rooms));
    clear_monsters();
    clear_map();
    clear_seen_map();
    return ok;
}

// a rejtett mező a próbálkozások során előkerül; legfeljebb ennyi próbát vár (az esély 1/5 vagy 1/3)
#define SEARCH_TRIES_MAX  200

static bool is_test_tile_found(uint8_t offset_x, uint8_t offset_y)
{
    for (uint8_t tries = 0; tries < SEARCH_TRIES_MAX; tries++) {
        if (try_to_find_hidden_tile(BASE_X + offset_x, BASE_Y + offset_y)) return true;
    }
    return false;
}

int test_search(uint16_t i)
{
    // titkos ajtó: a fal jeléből ajtó lesz, és látható
    clear_map();
    put_test_tile(0, 0, CHAR_WALL_VERTICAL);
    remove_map_flags(BASE_X, BASE_Y, TILE_REAL);
    if (!is_test_tile_found(0, 0)) return false;
    if (get_map_character(BASE_X, BASE_Y) != CHAR_DOOR) return false;
    if (!(get_map_flags(BASE_X, BASE_Y) & TILE_REAL)) return false;

    // titkos folyosó-mező: a kőzet jeléből folyosó lesz
    put_test_tile(1, 0, CHAR_SOLID_ROCK);
    add_map_flags(BASE_X + 1, BASE_Y, TILE_PASSAGE);
    remove_map_flags(BASE_X + 1, BASE_Y, TILE_REAL);
    if (!is_test_tile_found(1, 0)) return false;
    if (get_map_character(BASE_X + 1, BASE_Y) != CHAR_PASSAGE) return false;

    // rejtett csapda: a padló jeléből csapda lesz, a típusa marad
    put_test_tile(3, 0, CHAR_FLOOR);
    remove_map_flags(BASE_X + 3, BASE_Y, TILE_REAL);
    add_map_flags(BASE_X + 3, BASE_Y, TRAP_TYPE_BEAR);
    if (!is_test_tile_found(3, 0)) return false;
    if (get_map_character(BASE_X + 3, BASE_Y) != CHAR_TRAP) return false;
    if ((get_map_flags(BASE_X + 3, BASE_Y) & TILE_TRAP_TYPE) != TRAP_TYPE_BEAR) return false;

    // a rejtett csapdára esett tárgy alatt a csapda nem kerül elő
    put_test_tile(4, 0, CHAR_POTION);
    remove_map_flags(BASE_X + 4, BASE_Y, TILE_REAL);
    if (is_test_tile_found(4, 0)) return false;

    // a látható mező nem változik, és a már megtalált sem
    put_test_tile(2, 0, CHAR_WALL_VERTICAL);
    if (is_test_tile_found(2, 0)) return false;
    if (is_test_tile_found(0, 0)) return false;

    clear_map();
    return true;
}

#define SEARCH_PENALTY_TEST_SEED       1
#define SEARCH_PENALTY_TEST_TRIES      400      // ennyi próba esélyenként
#define SEARCH_PENALTY_TEST_TOLERANCE  20       // az elvárt találatszámtól ennyi eltérés megengedett (az 1/2 esélynél két szórásnyi)

// a character jelű rejtett mező SEARCH_PENALTY_TEST_TRIES próbából kb. annyiszor kerül elő, amennyit az 1/odds esély ad; minden
// találat után újra elrejtve
static bool is_hidden_tile_found_with_odds(uint8_t character, uint8_t odds)
{
    uint16_t found_count = 0;
    for (uint16_t attempt = 0; attempt < SEARCH_PENALTY_TEST_TRIES; attempt++) {
        put_test_tile(0, 0, character);
        remove_map_flags(BASE_X, BASE_Y, TILE_REAL);
        if (try_to_find_hidden_tile(BASE_X, BASE_Y)) {
            found_count++;
        }
    }
    uint16_t expected_count = SEARCH_PENALTY_TEST_TRIES / odds;
    return found_count + SEARCH_PENALTY_TEST_TOLERANCE >= expected_count && found_count <= expected_count + SEARCH_PENALTY_TEST_TOLERANCE;
}

// hallucinálva és vakon a keresés nehezebb: a titkos ajtó esélye 1/5 helyett 1/8, 1/7, mindkettővel 1/10, a rejtett csapdáé 1/2
// helyett hallucinálva 1/5; az időzítők itt nem ketyegnek
int test_search_penalty(uint16_t i)
{
    clear_map();
    game.seed = SEARCH_PENALTY_TEST_SEED;

    bool ok = is_hidden_tile_found_with_odds(CHAR_WALL_VERTICAL, SECRET_DOOR_ODDS);
    game.timers[TIMER_HALLUCINATION] = 1;
    ok = ok && is_hidden_tile_found_with_odds(CHAR_WALL_VERTICAL, SECRET_DOOR_ODDS + SEARCH_HALLUCINATION_PENALTY);
    game.timers[TIMER_BLINDNESS] = 1;
    ok = ok && is_hidden_tile_found_with_odds(CHAR_WALL_VERTICAL, SECRET_DOOR_ODDS + SEARCH_HALLUCINATION_PENALTY + SEARCH_BLINDNESS_PENALTY);
    game.timers[TIMER_HALLUCINATION] = 0;
    ok = ok && is_hidden_tile_found_with_odds(CHAR_WALL_VERTICAL, SECRET_DOOR_ODDS + SEARCH_BLINDNESS_PENALTY);
    game.timers[TIMER_BLINDNESS] = 0;

    ok = ok && is_hidden_tile_found_with_odds(CHAR_FLOOR, HIDDEN_TRAP_ODDS);
    game.timers[TIMER_HALLUCINATION] = 1;
    ok = ok && is_hidden_tile_found_with_odds(CHAR_FLOOR, HIDDEN_TRAP_ODDS + SEARCH_HALLUCINATION_PENALTY);
    game.timers[TIMER_HALLUCINATION] = 0;

    clear_map();
    return ok;
}

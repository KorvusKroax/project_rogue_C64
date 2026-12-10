#include "robot.h"

#include <stddef.h>

#include "checks.h"
#include "test_runner.h"

#include "../platform/screen.h"
#include "../platform/key.h"
#include "../hunger.h"
#include "../items.h"
#include "../map.h"
#include "../move.h"
#include "../num.h"
#include "../state.h"

#define ROBOT_ACTION_CHANCE_DIVISOR   24        // parancsonként 1 / ennyi eséllyel tárgyhasználat, keresés, futás vagy ismételt lépés
#define ROBOT_FIGHT_COMMAND_DIVISOR   4         // a szomszédos szörnyre 1 / ennyi eséllyel `f`-fel támad, különben rálép
#define ROBOT_RANDOM_STEP_DIVISOR     6         // 1 / ennyi eséllyel véletlen lépés a cél felé tartó helyett
#define ROBOT_TARGET_STEP_LIMIT       80        // ennyi lépés után új felfedezési célt választ, ha addig nem érte el
#define ROBOT_ANSWER_QUEUE_SIZE       4         // a parancs kérdéseire előre eltett válaszok legnagyobb száma

// a robot véletlenszámai: 16 bites xorshift (7, 9, 8); a 0 állapot nem fordulhat elő, mert abból nem jön ki
static uint16_t robot_random_state;

// a játék seedje a kezdéskor; a game.seed játék közben a véletlenszámok állapota
static uint32_t robot_game_seed;

// a következő parancs a számprefix után; 0: nincs
static uint8_t pending_command_key;
// a parancs kérdéseire szánt válaszok sorban; a következő parancsnál a maradék elvész
static uint8_t answer_queue[ROBOT_ANSWER_QUEUE_SIZE];
static uint8_t answer_count;
static uint8_t answer_next;

// a cél, amely felé lép: a lépcső, ha a játékos már látta, különben egy véletlen kijárat
static uint8_t target_x;
static uint8_t target_y;
static uint8_t target_steps;
// az előző mező: oda csak akkor lép vissza, ha nincs más
static uint8_t previous_x;
static uint8_t previous_y;

uint16_t robot_turn_count;
uint8_t robot_deepest_level;
bool is_robot_stopped;

// a nyolc irány betűje és lépése, mint a játékban (4.2.1)
static const uint8_t robot_direction_letters[8] = { 'h', 'j', 'k', 'l', 'y', 'u', 'b', 'n' };
static const int8_t robot_direction_steps_x[8] = { -1, 0, 0, 1, -1, 1, -1, 1 };
static const int8_t robot_direction_steps_y[8] = { 0, 1, -1, 0, -1, -1, 1, 1 };

// a tárgyat kérő parancsok, amelyeket a robot néha kipróbál
static const uint8_t robot_item_commands[] = { 'q', 'r', 'z', 't', 'w', 'W', 'T', 'P', 'R', 'd', 'c' };

#define ROBOT_ITEM_COMMAND_COUNT  (sizeof(robot_item_commands) / sizeof(robot_item_commands[0]))

static uint8_t choose_robot_number(uint8_t range)
{
    robot_random_state ^= robot_random_state << 7;
    robot_random_state ^= robot_random_state >> 9;
    robot_random_state ^= robot_random_state << 8;
    return (uint8_t)(robot_random_state % range);
}

void start_robot(uint32_t seed)
{
    robot_game_seed = seed;
    robot_random_state = (uint16_t)seed ^ (uint16_t)(seed >> 16);
    if (robot_random_state == 0) {
        robot_random_state = 1;
    }
    pending_command_key = 0;
    answer_count = 0;
    target_steps = ROBOT_TARGET_STEP_LIMIT;
    robot_turn_count = 0;
    robot_deepest_level = 0;
    options.flags |= OPTION_FOLLOW_PASSAGES;
}

// az első invariáns, amely nem teljesül (checks.h), a nevével; NULL, ha mind teljesül
static const char *find_broken_invariant(void)
{
    if (!are_monster_tiles_valid()) return "monster tiles";
    if (!are_monster_positions_valid()) return "monster positions";
    if (!are_item_lists_valid()) return "item lists";
    if (!are_player_values_valid()) return "player values";
    if (!are_monster_values_valid()) return "monster values";
    if (!are_equipped_items_valid()) return "equipped items";
    if (!are_name_references_valid()) return "name references";
    return NULL;
}

void finish_robot_turn(void)
{
    robot_turn_count++;
    if (game.max_level > robot_deepest_level) {
        robot_deepest_level = game.max_level;
    }

    // sérült invariánsnál a neve, és amivel a játék megismételhető: a seed (a robotprogram a kezdő mélységet is ebből adja), a mélység
    // és a kör; a képernyő és a memória marad
    const char *broken_invariant = find_broken_invariant();
    if (broken_invariant) {
        screen_clear();
        set_screen_cursor(0, 0);
        put_text("INVARIANT: ");
        put_text(broken_invariant);
        move_screen_cursor_to_next_row();
        put_text("seed ");
        put_int(robot_game_seed, 0);
        put_text(", level ");
        put_int(game.dungeon_level, 0);
        put_text(", turn ");
        put_int(robot_turn_count, 0);
        end_test_program(false);
    }
}

static void queue_answer(uint8_t code)
{
    if (answer_count < ROBOT_ANSWER_QUEUE_SIZE) {
        answer_queue[answer_count++] = code;
    }
}

// a játékos a direction irányban a szomszédos mezőre léphet: a térképen van, járható, és átlósan nem sarkon át
static bool is_robot_step_allowed(uint8_t direction)
{
    uint8_t x = game.player.x + robot_direction_steps_x[direction];
    uint8_t y = game.player.y + robot_direction_steps_y[direction];
    return is_on_map(x, y) && is_walkable_character(get_map_character(x, y))
        && is_diagonal_step_allowed(game.player.x, game.player.y, x, y);
}

static bool is_monster_in_direction(uint8_t direction)
{
    uint8_t x = game.player.x + robot_direction_steps_x[direction];
    uint8_t y = game.player.y + robot_direction_steps_y[direction];
    return (get_map_flags(x, y) & TILE_MONSTER) != 0;
}

// a csomag tárgyainak száma
static uint8_t count_robot_pack_items(void)
{
    uint8_t count = 0;
    for (uint8_t index = game.first_pack_item; index != NO_ITEM; index = get_item(index)->next) {
        count++;
    }
    return count;
}

// a tárgykérdés válasza: többnyire egy csomagbeli betű, néha egy nem létező, néha ESC
static uint8_t choose_robot_item_answer(void)
{
    if (choose_robot_number(8) == 0) return KEY_ESCAPE;
    return 'a' + choose_robot_number(count_robot_pack_items() + 1);
}

// a csomag első type típusú tárgyának betűje; 0, ha nincs ilyen
static uint8_t find_robot_pack_letter(uint8_t type)
{
    for (uint8_t index = game.first_pack_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        if (item->type == type) return item->location.pack_letter;
    }
    return 0;
}

// új cél: a lépcső, ha a játékos már látta, különben egy véletlen kijárat (a szint összefüggő, így a kijáratokon át bejárható)
static void choose_robot_target(void)
{
    target_steps = 0;
    if (game.has_seen_stairs) {
        target_x = game.stairs_x;
        target_y = game.stairs_y;
    } else if (game.exit_count > 0) {
        const struct Exit *exit = &game.exits[choose_robot_number(game.exit_count)];
        target_x = exit->x;
        target_y = exit->y;
    } else {
        target_x = game.player.x;
        target_y = game.player.y;
    }
}

// a lépés iránya: néha véletlen, különben a célhoz legközelebb vivő, az előző mezőre csak végső esetben; 8, ha nem léphet sehova
static uint8_t choose_robot_step(void)
{
    if (target_steps >= ROBOT_TARGET_STEP_LIMIT || (game.player.x == target_x && game.player.y == target_y)
        || (game.has_seen_stairs && (target_x != game.stairs_x || target_y != game.stairs_y))) {
        choose_robot_target();
    }
    target_steps++;

    bool is_random = choose_robot_number(ROBOT_RANDOM_STEP_DIVISOR) == 0;
    uint8_t best_direction = 8;
    uint16_t best_score = UINT16_MAX;
    for (uint8_t direction = 0; direction < 8; direction++) {
        if (!is_robot_step_allowed(direction)) continue;

        uint8_t x = game.player.x + robot_direction_steps_x[direction];
        uint8_t y = game.player.y + robot_direction_steps_y[direction];
        uint16_t score = is_random ? choose_robot_number(255) : calculate_distance_squared(x, y, target_x, target_y);
        if (x == previous_x && y == previous_y) {
            score = UINT16_MAX - 1;
        }
        if (score < best_score) {
            best_score = score;
            best_direction = direction;
        }
    }
    previous_x = game.player.x;
    previous_y = game.player.y;
    return best_direction;
}

// egy tárgyat kérő parancs a kérdéseire szánt válaszokkal
static uint8_t choose_robot_item_command(void)
{
    uint8_t command = robot_item_commands[choose_robot_number(ROBOT_ITEM_COMMAND_COUNT)];
    // a dobás és a pálca előbb az irányt kérdezi
    if (command == 't' || command == 'z') {
        queue_answer(robot_direction_letters[choose_robot_number(8)]);
    }
    if (command != 'T' && command != 'R') {
        queue_answer(choose_robot_item_answer());
    }
    // a gyűrű felhúzása és levétele a kezet is kérdezheti, az elnevezés a nevet
    if (command == 'P' || command == 'R') {
        queue_answer(choose_robot_number(2) ? 'l' : 'r');
    }
    if (command == 'c') {
        queue_answer('a' + choose_robot_number(26));
        queue_answer(KEY_RETURN);
    }
    return command;
}

// a következő parancs: a lépcsőn le, éhesen evés, páncél és fegyver pótlása, a szomszédos szörnyre támadás, sebesülten pihenés, néha
// más parancs, különben lépés a cél felé
static uint8_t choose_robot_command(void)
{
    // lebegve a `>` nem visz időt, és a robot újra csak ezt ütné
    if (game.player.x == game.stairs_x && game.player.y == game.stairs_y && game.timers[TIMER_LEVITATION] == 0) return '>';

    // éhesen evés; páncél és fegyver nélkül felvesz, illetve megfog egyet a csomagból (a véletlen parancsok leveszik, lecserélik)
    uint8_t letter;
    if (game.hunger_state >= HUNGER_STATE_HUNGRY && (letter = find_robot_pack_letter(ITEM_TYPE_FOOD))) {
        queue_answer(letter);
        return 'e';
    }
    if (game.worn_armor == NO_ITEM && (letter = find_robot_pack_letter(ITEM_TYPE_ARMOR))) {
        queue_answer(letter);
        return 'W';
    }
    if (game.wielded_item == NO_ITEM && (letter = find_robot_pack_letter(ITEM_TYPE_WEAPON))) {
        queue_answer(letter);
        return 'w';
    }

    for (uint8_t direction = 0; direction < 8; direction++) {
        if (is_robot_step_allowed(direction) && is_monster_in_direction(direction)) {
            letter = robot_direction_letters[direction];
            if (choose_robot_number(ROBOT_FIGHT_COMMAND_DIVISOR) == 0) {
                queue_answer(letter);
                return 'f';
            }
            return letter;
        }
    }

    // sebesülten a lépés helyett pihen, közben keres
    if (game.player.hit_points < game.player.max_hit_points / 2) return 's';

    uint8_t direction = choose_robot_step();
    if (direction == 8) return 's';
    letter = robot_direction_letters[direction];
    // folyosón többnyire fut: a futás a kanyarokat is követi (follow_passages), így az ajtóig vagy az elágazásig jut
    if ((get_map_flags(game.player.x, game.player.y) & TILE_PASSAGE) && choose_robot_number(4) != 0) return letter - 'a' + 'A';

    switch (choose_robot_number(ROBOT_ACTION_CHANCE_DIVISOR)) {
        case 0:
            return choose_robot_item_command();
        case 1:
            // keresés számprefixszel
            pending_command_key = 's';
            return '1' + choose_robot_number(9);
        case 2:
            // futás: a nagybetűs irány
            return letter - 'a' + 'A';
        case 3:
            // ismételt lépés számprefixszel
            pending_command_key = letter;
            return '1' + choose_robot_number(9);
        default:
            return letter;
    }
}

uint8_t choose_robot_key(bool is_command)
{
    if (read_key() == KEY_ESCAPE) {
        is_robot_stopped = true;
    }

    if (is_command) {
        if (pending_command_key) {
            uint8_t code = pending_command_key;
            pending_command_key = 0;
            return code;
        }
        answer_count = 0;
        answer_next = 0;
        // a kör- vagy az ESC-re a játék a kilépéssel ér véget: ez nem tölt be képernyőmodult
        if (is_robot_stopped || robot_turn_count >= ROBOT_TURN_LIMIT) {
            queue_answer('y');
            return 'Q';
        }
        return choose_robot_command();
    }

    if (answer_next < answer_count) return answer_queue[answer_next++];

    // váratlan kérdés vagy várakozás: többnyire szóköz (--More--, „press space”), néha ESC, RETURN vagy egy betű
    switch (choose_robot_number(6)) {
        case 0:
            return KEY_ESCAPE;
        case 1:
            return KEY_RETURN;
        case 2:
            return 'a' + choose_robot_number(4);
        default:
            return ' ';
    }
}

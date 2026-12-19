#include "move.h"

#include <stddef.h>

#include "platform/key.h"
#include "combat.h"
#include "explore.h"
#include "game.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "pack.h"
#include "rng.h"
#include "rooms.h"
#include "state.h"
#include "texts.h"
#include "traps.h"
#include "view.h"

// a futás állapota: fut-e, merre, óvatos (CTRL) futás-e, és lépett-e már
static bool is_run_active;
static int8_t run_step_x;
static int8_t run_step_y;
static bool is_run_careful;
static bool has_run_stepped;

bool is_diagonal_step_allowed(uint8_t from_x, uint8_t from_y, uint8_t to_x, uint8_t to_y)
{
    if (from_x == to_x || from_y == to_y) return true;

    return is_walkable_character(get_map_character(to_x, from_y)) && is_walkable_character(get_map_character(from_x, to_y));
}

// a zavarodott véletlen lépés (rndmove) a játékos mezőjéről a step_x, step_y irányba: nem helyben maradás, a célmező a térképen van,
// járható, nem sarkon át vezet, nem áll rajta szörny, és nem fekszik rajta scare monster tekercs; az álcázott xerocra léphet, azt
// megtámadja
static bool is_random_step_allowed(int8_t step_x, int8_t step_y)
{
    if (step_x == 0 && step_y == 0) return false;

    // a 0. oszlop (sor) előtti mező 255 lesz, azt az is_on_map kívülinek veszi
    uint8_t player_x = game.player.x;
    uint8_t player_y = game.player.y;
    uint8_t target_x = player_x + step_x;
    uint8_t target_y = player_y + step_y;
    if (!is_on_map(target_x, target_y)) return false;
    if (!is_diagonal_step_allowed(player_x, player_y, target_x, target_y)) return false;
    if (!is_walkable_character(get_map_character(target_x, target_y))) return false;

    uint8_t monster_index = find_monster_at(target_x, target_y);
    if (monster_index != NO_MONSTER) {
        // csak az álcázott xeroc jele nem a saját betűje
        const struct Monster *monster = get_monster(monster_index);
        if (monster->disguise == monster->type) return false;
    }
    return !is_scare_monster_scroll_at(target_x, target_y);
}

// a lépés; csapdára lépve a csapda elsül; tárgyra lépve a tárgyat felveszi, vagy (az `m` parancsnál) csak kiírja; igaz, ha időt vitt
static bool take_player_step(int8_t step_x, int8_t step_y, bool is_pickup_wanted)
{
    // a medvecsapdából csak a számláló lejárta után léphet el; addig minden lépés (a szörny megtámadása is) csak a számlálót csökkenti
    if (game.bear_trap_turns > 0) {
        game.bear_trap_turns--;
        message(text_still_stuck_in_bear_trap);
        return true;
    }

    // zavarodottan 80% eséllyel véletlen lépés, előbb az y, aztán az x; minden véletlen lépés véget vet az f-harcnak (J37);
    // ha helyben hagyná, nem visz időt, és a futás is véget ér
    if (game.timers[TIMER_CONFUSION] > 0 && rnd(5) != 0) {
        stop_fight();
        int8_t random_step_y = rnd(3) - 1;
        int8_t random_step_x = rnd(3) - 1;
        if (!is_random_step_allowed(random_step_x, random_step_y)) {
            stop_running();
            return false;
        }
        step_x = random_step_x;
        step_y = random_step_y;
    }

    // a 0. oszlop (sor) előtti mező 255 lesz, azt az is_on_map kívülinek veszi
    uint8_t player_x = game.player.x;
    uint8_t player_y = game.player.y;
    uint8_t target_x = player_x + step_x;
    uint8_t target_y = player_y + step_y;

    if (!is_on_map(target_x, target_y)) return false;
    if (!is_diagonal_step_allowed(player_x, player_y, target_x, target_y)) return false;

    uint8_t monster_index = find_monster_at(target_x, target_y);

    // fogva tartva (ugyanaz, mint az ISHELD vizsgálata, J4) csak a flytrapra léphet, azaz megtámadhatja; minden más lépés
    // időbe kerül, falnál is, a rejtett csapda pedig rejtve marad (J46); a futás, az ismétlés és az f-harc is véget ér (J25)
    if (game.flytrap_grip > 0 && (monster_index == NO_MONSTER || get_monster(monster_index)->type != 'F')) {
        message(text_being_held);
        stop_running_and_repeating();
        stop_fight();
        return true;
    }

    // a rejtett csapda a lépésnél felfedődik, de a szörny alatt és lebegve rejtve marad
    if (monster_index == NO_MONSTER && game.timers[TIMER_LEVITATION] == 0) {
        reveal_hidden_trap(target_x, target_y);
    }

    // szörny a célmezőn: támadás, a játékos helyben marad
    if (monster_index != NO_MONSTER) {
        attack_monster(get_monster(monster_index), NULL);
        return true;
    }

    uint8_t target_character = get_map_character(target_x, target_y);
    if (!is_walkable_character(target_character)) return false;

    bool is_target_passage = (get_map_flags(target_x, target_y) & TILE_PASSAGE) != 0;
    bool is_player_passage = (get_map_flags(player_x, player_y) & TILE_PASSAGE) != 0;
    bool is_player_on_door = get_map_character(player_x, player_y) == CHAR_DOOR;

    draw_tile(player_x, player_y, calculate_character_left_behind());

    if (target_character == CHAR_DOOR && is_player_passage) {
        enter_room(target_x, target_y);
    } else if (is_target_passage && is_player_on_door) {
        leave_room(target_x, target_y);
    } else if (is_target_passage) {
        // folyosón és labirintusban: a folyosórendszer
        game.player.room = get_room_at(target_x, target_y);
    }

    game.player.x = target_x;
    game.player.y = target_y;
    follow_view_window(target_x);

    // a lépcsőre lépve a játékos már látta a lépcsőt
    if (target_character == CHAR_STAIRS) {
        game.has_seen_stairs = true;
    }
    bool is_item_target = is_item_character(target_character);
    if (target_character == CHAR_DOOR || target_character == CHAR_STAIRS || is_item_target) {
        stop_running();
    }

    // a csapda a játékos mezőjén sül el, így a nyílcsapda nyílvesszője a játékos köré esik
    if (target_character == CHAR_TRAP) {
        trigger_trap(target_x, target_y);
    }
    // lebegve a tárgyra lépés csendben nem csinál semmit
    if (is_item_target && game.timers[TIMER_LEVITATION] == 0) {
        // a tárgy jele alatt mindig van tárgy a padlón
        uint8_t item_index = find_floor_item_at(target_x, target_y);
        if (is_pickup_wanted) {
            pick_up_item(item_index);
        } else {
            report_moving_onto_item(item_index);
        }
    }
    return true;
}

bool move_player(int8_t step_x, int8_t step_y)
{
    return take_player_step(step_x, step_y, true);
}

bool move_player_without_pickup(int8_t step_x, int8_t step_y)
{
    return take_player_step(step_x, step_y, false);
}

void start_running(int8_t step_x, int8_t step_y, bool is_careful)
{
    is_run_active = true;
    run_step_x = step_x;
    run_step_y = step_y;
    // vakon indítva az óvatos futás is sima futás, akkor is, ha közben visszatér a látás
    is_run_careful = is_careful && game.timers[TIMER_BLINDNESS] == 0;
    has_run_stepped = false;
}

void stop_running(void)
{
    is_run_active = false;
}

bool is_running(void)
{
    return is_run_active;
}

// befordulás után az első bejárású kanyar megjelölése
static void mark_passage_turn(void)
{
    if (get_map_flags(game.player.x, game.player.y) & TILE_SEEN) return;

    add_map_flags(game.player.x, game.player.y, TILE_SEEN);
    // futás közben a képernyő különben nem frissül, így a kanyar első bejárásakor is látszik az út
    if (options.flags & OPTION_JUMP_TO_RUN_END) {
        show_map_changes();
    }
}

bool take_run_step(void)
{
    // az óvatos futás a lépés előtt, a szörnyek lépése után nézi meg a környezetet, így az elé lépő szörny előtt is megáll, és nem
    // támadja meg; az indulóhelyet nem nézi
    if (has_run_stepped && is_run_careful &&
        is_something_interesting_beside(game.player.x, game.player.y, run_step_x, run_step_y)) {
        stop_running();
        return false;
    }

    // az első lépés iránya mindig az, amerre a játékos indította a futást; vakon nincs kanyarkövetés
    if (has_run_stepped && (options.flags & OPTION_FOLLOW_PASSAGES) && game.timers[TIMER_BLINDNESS] == 0 &&
        find_passage_turn(game.player.x, game.player.y, &run_step_x, &run_step_y)) {
        mark_passage_turn();
    }

    if (!move_player(run_step_x, run_step_y)) {
        stop_running();
        return false;
    }
    has_run_stepped = true;
    return true;
}

// a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
static bool is_passage_turn_allowed(uint8_t x, uint8_t y)
{
    if (!is_on_map(x, y)) return false;
    if (get_map_character(x, y) == CHAR_DOOR) return true;
    return (get_map_flags(x, y) & (TILE_PASSAGE | TILE_REAL)) == (TILE_PASSAGE | TILE_REAL);
}

bool find_passage_turn(uint8_t x, uint8_t y, int8_t *step_x, int8_t *step_y)
{
    if (!(get_map_flags(x, y) & TILE_PASSAGE)) return false;
    if (*step_x != 0 && *step_y != 0) return false;

    uint8_t target_x = x + *step_x;
    uint8_t target_y = y + *step_y;
    if (is_on_map(target_x, target_y) && is_walkable_character(get_map_character(target_x, target_y))) return false;

    // a két derékszögű oldalirány: (side_x, side_y) és az ellentéte
    int8_t side_x = *step_y;
    int8_t side_y = *step_x;
    bool is_side_allowed = is_passage_turn_allowed(x + side_x, y + side_y);
    bool is_opposite_side_allowed = is_passage_turn_allowed(x - side_x, y - side_y);
    if (is_side_allowed == is_opposite_side_allowed) return false;

    if (is_side_allowed) {
        *step_x = side_x;
        *step_y = side_y;
    } else {
        *step_x = -side_x;
        *step_y = -side_y;
    }
    return true;
}

// az x, y mezőn láthatatlan szörny áll-e
static bool is_invisible_monster_at(uint8_t x, uint8_t y)
{
    uint8_t monster_index = find_monster_at(x, y);
    return monster_index != NO_MONSTER && (get_monster(monster_index)->flags & MONSTER_INVISIBLE);
}

bool is_something_interesting_beside(uint8_t x, uint8_t y, int8_t step_x, int8_t step_y)
{
    uint8_t orthogonal_passage_count = 0;
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;

    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            if (offset_x == 0 && offset_y == 0) continue;

            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t tile_x = x + offset_x;
            uint8_t tile_y = y + offset_y;
            if (!is_on_map(tile_x, tile_y)) continue;
            if (!is_neighbor_visible(x, y, tile_x, tile_y)) continue;

            // szörnyérzékeléssel a láthatatlan szörny mellett megáll, a hátsó oldalon is
            if (is_detecting_monsters && is_invisible_monster_at(tile_x, tile_y)) return true;

            // a hátsó oldal: ortogonális futásnál a hátsó oszlop vagy sor, átlósnál a hátsó félsík három mezője
            if (offset_x * step_x + offset_y * step_y < 0) continue;

            bool is_orthogonal = offset_x == 0 || offset_y == 0;
            uint8_t character = get_visible_character(tile_x, tile_y);
            if (character == CHAR_DOOR) {
                if (is_orthogonal) return true;
            } else if (character == CHAR_PASSAGE) {
                if (is_orthogonal) orthogonal_passage_count++;
            } else if (character != CHAR_FLOOR && character != CHAR_WALL_HORIZONTAL && character != CHAR_WALL_VERTICAL && character != CHAR_SOLID_ROCK) {
                return true;
            }
        }
    }

    return orthogonal_passage_count > 1;
}

void teleport_player(void)
{
    uint8_t x;
    uint8_t y;
    // ha egyetlen szobában sincs járható, szörny nélküli mező, a játékos helyben marad
    if (!find_walkable_tile(ANY_ROOM, &x, &y)) return;

    draw_tile(game.player.x, game.player.y, calculate_character_left_behind());
    if (get_room_at(x, y) != game.player.room) {
        leave_room(x, y);
        game.player.x = x;
        game.player.y = y;
        enter_room(x, y);
    } else {
        game.player.x = x;
        game.player.y = y;
        look_around(true);
    }
    follow_view_window(x);

    // a lépcsőre érkezve a játékos már látta a lépcsőt (J40)
    if (get_map_character(x, y) == CHAR_STAIRS) {
        game.has_seen_stairs = true;
    }
    game.flytrap_grip = 0;
    game.bear_trap_turns = 0;
    stop_running_and_repeating();
    flush_key_buffer();
}

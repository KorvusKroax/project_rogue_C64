#include "chase.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "platform/charset.h"
#include "combat.h"
#include "explore.h"
#include "game.h"
#include "items.h"
#include "map.h"
#include "monsters.h"
#include "move.h"
#include "num.h"
#include "player.h"
#include "rng.h"
#include "rooms.h"
#include "state.h"
#include "sticks.h"
#include "texts.h"
#include "view.h"

// méretre fordítva, a hely miatt: a kör idejét főleg a térkép elérői (map.c) adják, azok -O2-vel fordulnak
#pragma optimize(push)
#pragma optimize(size, outline)

// a mező a játékos körüli 3×3-ban van (a játékos mezője is)
static bool is_beside_player(uint8_t x, uint8_t y)
{
    int8_t offset_x = x - game.player.x;
    int8_t offset_y = y - game.player.y;
    return offset_x >= -1 && offset_x <= 1 && offset_y >= -1 && offset_y <= 1;
}

// a szörny a from mezőről a szomszédos x, y mezőre léphet: a térképen van, járható, nem áll rajta szörny (az álcázott xeroc sem),
// nem fekszik rajta scare monster tekercs, és átlósan nem sarkon át; a játékos mezője is ilyen, oda támadni lép, de a scare monster
// tekercsen álló játékost nem támadja meg
static bool is_monster_step_allowed(uint8_t from_x, uint8_t from_y, uint8_t x, uint8_t y)
{
    if (!is_on_map(x, y)) return false;
    if (!is_diagonal_step_allowed(from_x, from_y, x, y)) return false;
    if (!is_walkable_character(get_map_character(x, y))) return false;
    if (get_map_flags(x, y) & TILE_MONSTER) return false;
    return !is_scare_monster_scroll_at(x, y);
}

// zavarodott lépés: egy véletlen szomszédos mező, vagy a saját mező, ha oda nem léphet (rndmove)
static void choose_random_step(const struct Monster *monster, uint8_t *x, uint8_t *y)
{
    // előbb az y, aztán az x; a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
    uint8_t random_y = monster->y + rnd(3) - 1;
    uint8_t random_x = monster->x + rnd(3) - 1;

    *x = monster->x;
    *y = monster->y;
    if (is_monster_step_allowed(monster->x, monster->y, random_x, random_y)) {
        *x = random_x;
        *y = random_y;
    }
}

// a szobatábla rekordjának kijárata-e: szobánál az ajtaja, folyosórendszernél a hozzá csatlakozó ajtó
static bool is_exit_of_room(const struct Exit *exit, uint8_t room_index)
{
    if (room_index < ROOM_COUNT) return exit->room == room_index;
    return exit->passage_number != NO_PASSAGE_NUMBER && PASSAGE_ROOM_INDEX(exit->passage_number) == room_index;
}

// a lépés célja: ha a célpont a szörny szobájában van, maga a célpont; különben a szoba kijáratai közül a célponthoz legközelebbi;
// ajtón állva a folyosórendszeré is, mert az ajtó mindkettőhöz tartozik: ha a célpont a folyosórendszerben van, maga a célpont,
// különben a folyosórendszer kijárata, ha közelebb van a szoba legjobb kijáratánál; igaz, ha a cél maga a célpont (ugyanabban a
// szobában vagy folyosórendszerben van)
static bool choose_chase_goal(const struct Monster *monster, uint8_t *goal_x, uint8_t *goal_y)
{
    uint8_t destination_x = game.player.x;
    uint8_t destination_y = game.player.y;
    uint8_t destination_room = game.player.room;
    if (monster->destination_item != DESTINATION_PLAYER) {
        const struct FloorPosition *position = &get_item(monster->destination_item)->location.floor_position;
        destination_x = position->x;
        destination_y = position->y;
        destination_room = get_room_at(destination_x, destination_y);
    }

    uint8_t room_index = monster->room;
    bool is_on_door = get_map_character(monster->x, monster->y) == CHAR_DOOR;
    uint16_t best_distance = UINT16_MAX;
    *goal_x = destination_x;
    *goal_y = destination_y;

    // a célpont másik szobában (folyosórendszerben) van, és a szint összefüggő, ezért a ciklus talál kijáratot
    while (room_index != destination_room) {
        for (uint8_t exit_index = 0; exit_index < game.exit_count; exit_index++) {
            const struct Exit *exit = &game.exits[exit_index];
            if (!is_exit_of_room(exit, room_index)) continue;

            uint16_t distance = calculate_distance_squared(exit->x, exit->y, destination_x, destination_y);
            if (distance < best_distance) {
                best_distance = distance;
                *goal_x = exit->x;
                *goal_y = exit->y;
            }
        }
        if (!is_on_door) return false;

        room_index = PASSAGE_ROOM_INDEX(get_map_flags(monster->x, monster->y) & TILE_PASSAGE_NUMBER);
        is_on_door = false;
    }

    *goal_x = destination_x;
    *goal_y = destination_y;
    return true;
}

#define DRAGON_FLAME_CHANCE_DIVISOR  5          // a sárkány 1 / DRAGON_FLAME_CHANCE_DIVISOR eséllyel okád tüzet (DRAGONSHOT, default: 5)

// a lépés iránya (−1, 0, 1)
static int8_t get_step_sign(int8_t offset)
{
    if (offset > 0) return 1;
    if (offset < 0) return -1;
    return 0;
}

// a sárkány tüzet okád (6.6): a ki nem kapcsolt sárkány, ha a játékos vele egy vonalban (vízszintesen, függőlegesen vagy átlósan) és
// BOLT_LENGTH távolságon belül van, 1 / DRAGON_FLAME_CHANCE_DIVISOR eséllyel; a futás, az ismétlés és (ha nem ő a célpont) az f-harc
// véget ér, utána a láng (fire_bolt, a lángban szörnyek halhatnak meg); igaz, ha okádott: ekkor nem lép
static bool try_breathing_fire(struct Monster *monster)
{
    if (monster->type != 'D' || (monster->flags & MONSTER_CANCELLED)) return false;

    int8_t offset_x = game.player.x - monster->x;
    int8_t offset_y = game.player.y - monster->y;
    if (offset_x != 0 && offset_y != 0 && offset_x != offset_y && offset_x != -offset_y) return false;
    if (calculate_distance_squared(monster->x, monster->y, game.player.x, game.player.y) > BOLT_LENGTH * BOLT_LENGTH) return false;
    if (rnd(DRAGON_FLAME_CHANCE_DIVISOR) != 0) return false;

    stop_running_and_repeating();
    // ide jön: a regen-számláló nullázása
    if (is_fighting() && !(monster->flags & MONSTER_TARGET)) {
        stop_fight();
    }
    fire_bolt(monster, get_step_sign(offset_x), get_step_sign(offset_y), BOLT_FLAME);
    return true;
}

// a következő mező a cél felé: a szomszédok közül a célhoz legközelebbi, az egyformán közeliek közül egyenletes eséllyel;
// ha egyik sem közelebb, a saját mező; zavarodottan (a phantom és a denevér időnként magától is) véletlen mező;
// igaz, ha megérkezett: a mező maga a cél vagy a játékosé (chase)
static bool choose_chase_step(struct Monster *monster, uint8_t goal_x, uint8_t goal_y, uint8_t *step_x, uint8_t *step_y)
{
    uint8_t best_x = monster->x;
    uint8_t best_y = monster->y;
    uint16_t best_distance;

    bool is_confused_step = (monster->flags & MONSTER_CONFUSED) && rnd(5) != 0;
    if (is_confused_step || (monster->type == 'P' && rnd(5) == 0) || (monster->type == 'B' && rnd(2) == 0)) {
        choose_random_step(monster, &best_x, &best_y);
        if (rnd(20) == 0) {
            monster->flags &= ~MONSTER_CONFUSED;
        }
        best_distance = calculate_distance_squared(best_x, best_y, goal_x, goal_y);
    } else {
        best_distance = calculate_distance_squared(monster->x, monster->y, goal_x, goal_y);
        // a saját mező az első az egyformán jók között
        uint8_t tie_count = 1;

        // oszloponként, azon belül soronként; a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
                uint8_t x = monster->x + offset_x;
                uint8_t y = monster->y + offset_y;
                // a saját mezőn a TILE_MONSTER bit van, így az kimarad
                if (!is_monster_step_allowed(monster->x, monster->y, x, y)) continue;

                uint16_t distance = calculate_distance_squared(x, y, goal_x, goal_y);
                if (distance < best_distance) {
                    best_x = x;
                    best_y = y;
                    best_distance = distance;
                    tie_count = 1;
                } else if (distance == best_distance) {
                    tie_count++;
                    if (rnd(tie_count) == 0) {
                        best_x = x;
                        best_y = y;
                    }
                }
            }
        }
    }

    *step_x = best_x;
    *step_y = best_y;
    return best_distance == 0 || (best_x == game.player.x && best_y == game.player.y);
}

// az új mező emléke (oldch): a képernyő jele; ha a játékos nem vak, sötét szobában (folyosón is) üres mező, ha az új vagy az előző
// emlék padló, különben a játékos körüli 3×3-ban a MAP jele
static uint8_t calculate_character_below(const struct Monster *monster, uint8_t x, uint8_t y)
{
    uint8_t character = get_seen_character(x, y);
    if (game.timers[TIMER_BLINDNESS] > 0) return character;

    bool is_dark = (game.rooms[monster->room].flags & ROOM_DARK) != 0;
    if (is_dark && (monster->character_below == CHAR_FLOOR || character == CHAR_FLOOR)) return CHAR_SOLID_ROCK;
    if (is_beside_player(x, y)) return get_map_character(x, y);
    return character;
}

// az x, y mezőn fekszik-e a szörny célpont tárgya
static bool is_destination_item_at(const struct Monster *monster, uint8_t x, uint8_t y)
{
    if (monster->destination_item == DESTINATION_PLAYER) return false;

    const struct FloorPosition *position = &get_item(monster->destination_item)->location.floor_position;
    return position->x == x && position->y == y;
}

// a szörny felveszi a célpont tárgyat, mielőtt a mezőjére lép: a tárgy a csomagjába kerül, a szoba aranyának jelzője törlődik,
// a mező jele padló vagy folyosó lesz, és ha a játékos látja a mezőt, azonnal így rajzolódik ki, hogy a szörny alá már ez kerüljön
// (J32); utána új célpontot választ
static void pick_up_destination_item(struct Monster *monster)
{
    uint8_t index = monster->destination_item;
    struct Item *item = get_item(index);
    uint8_t x = item->location.floor_position.x;
    uint8_t y = item->location.floor_position.y;

    take_item_from_floor(index);
    item->flags &= ~ITEM_ROOM_GOLD;
    insert_item_after(&monster->first_pack_item, NO_ITEM, index);
    if (is_tile_visible(x, y)) {
        draw_tile(x, y, get_map_character(x, y));
    }
    monster->destination_item = choose_monster_destination(monster);
}

void relocate_monster(struct Monster *monster, uint8_t x, uint8_t y)
{
    if (x != monster->x || y != monster->y) {
        draw_tile(monster->x, monster->y, monster->character_below);
        remove_map_flags(monster->x, monster->y, TILE_MONSTER);
        monster->room = get_room_at(x, y);
        monster->character_below = calculate_character_below(monster, x, y);
        monster->x = x;
        monster->y = y;
        add_map_flags(x, y, TILE_MONSTER);
    }

    if (is_monster_visible(monster)) {
        draw_tile(x, y, monster->disguise);
    } else if (game.timers[TIMER_MONSTER_DETECTION] > 0) {
        draw_tile(x, y, monster->type + INVERSE_OFFSET);
    }
}

// a kapzsi szörny a szoba aranyát nem veszi fel, hanem ráül
static bool is_guarding_room_gold(const struct Monster *monster)
{
    return (monster->flags & MONSTER_GREEDY) && (get_item(monster->destination_item)->flags & ITEM_ROOM_GOLD);
}

// egy lépés a célpont felé; a játékos mellé érve megtámadja, a célpont tárgyat felveszi, a kapzsi szörny a szoba aranyára ráül,
// és nem fut tovább (do_chase); hamis, ha a szörny a támadásában eltűnt (a nimfa, a leprechaun): akkor a mutató már a következő
// szörnyre mutat
static bool take_chase_step(struct Monster *monster)
{
    // a játékos halála után a kör hátralévő részében már egy szörny sem lép (a gyorsított és a repülő második lépése sem)
    if (is_player_dead()) return true;

    // a tárgy felé tartó kapzsi szörny célpontja a játékos lesz, ha a szobájában már nem fekszik a szoba aranya
    if ((monster->flags & MONSTER_GREEDY) && monster->destination_item != DESTINATION_PLAYER && find_room_gold(monster->room) == NO_ITEM) {
        monster->destination_item = DESTINATION_PLAYER;
    }

    // a célpontja szobájában a sárkány tüzet okádhat; ilyenkor nem lép, és a lángban más szörnyek halhatnak meg (a rekordja előrébb
    // csúszhat: a hívó az acting_monster-ből veszi újra)
    uint8_t goal_x;
    uint8_t goal_y;
    if (choose_chase_goal(monster, &goal_x, &goal_y) && try_breathing_fire(monster)) return true;

    // a játékos mezőjére sosem lép: ha a legjobb mező az, megtámadja; a játékos célpontnál ez a cél is, tárgy célpontnál a játékos
    // az útjában áll (J33); a többi megérkezésnél a lépés maga a cél
    uint8_t step_x;
    uint8_t step_y;
    bool is_sitting_down = false;
    if (choose_chase_step(monster, goal_x, goal_y, &step_x, &step_y)) {
        if (step_x == game.player.x && step_y == game.player.y) {
            // a támadás alatt más szörny nem kerül ki a táblából, és nem jön létre, így a rövidebb tábla a támadó eltűnését jelenti
            uint8_t monster_count = game.monster_count;
            attack_player(monster);
            return game.monster_count == monster_count;
        }
        if (is_destination_item_at(monster, goal_x, goal_y)) {
            if (is_guarding_room_gold(monster)) {
                is_sitting_down = true;
            } else {
                pick_up_destination_item(monster);
            }
        }
    } else if (monster->type == 'F') {
        // a Venus flytrap nem mozdul el
        return true;
    }

    relocate_monster(monster, step_x, step_y);
    if (is_sitting_down) {
        monster->flags &= ~MONSTER_RUNNING;
    }
    return true;
}

// a soron lévő szörny (acting_monster) egy köre: a lassított minden második körben lép, a gyorsított kétszer (move_monst); a szörnyet
// minden lépés után az acting_monster-ből veszi újra, mert a sárkány lángja egy előtte álló szörnyet megölhet; hamis, ha a szörny
// közben eltűnt: akkor a további lépései és a lassítás váltása elmarad
static bool take_monster_turn(void)
{
    struct Monster *monster = acting_monster;
    if (!(monster->flags & MONSTER_SLOW) || (monster->flags & MONSTER_SLOW_TURN)) {
        if (!take_chase_step(monster)) return false;
        monster = acting_monster;
    }
    if (monster->flags & MONSTER_HASTED) {
        if (!take_chase_step(monster)) return false;
        monster = acting_monster;
    }
    monster->flags ^= MONSTER_SLOW_TURN;
    return true;
}

void move_monsters(void)
{
    // a soron lévő a tábla végéről indul; a kivétel csak a mutatót igazítja (remove_monster), így a bejárás a következővel folytatódik
    acting_monster = &game.monsters[game.monster_count];
    while (acting_monster != game.monsters) {
        acting_monster--;
        struct Monster *monster = acting_monster;
        if ((monster->flags & (MONSTER_RUNNING | MONSTER_HELD)) != MONSTER_RUNNING) continue;

        bool is_fight_target = (monster->flags & MONSTER_TARGET) != 0;
        uint8_t old_x = monster->x;
        uint8_t old_y = monster->y;

        // ha a szörny eltűnt (a játékost megtámadva), a mutató a helyén maradt, ott már a mögötte álló van; a következő lépés a kisebb
        // indexűre lép
        if (!take_monster_turn()) continue;
        monster = acting_monster;
        // a repülő a játékostól távol kétszer lép
        if ((monster->flags & MONSTER_FLYING) && !is_beside_player(monster->x, monster->y)) {
            if (!take_monster_turn()) continue;
            monster = acting_monster;
        }

        // az f-harc célpontja elmozdult
        if (is_fight_target && (monster->x != old_x || monster->y != old_y)) {
            stop_fight();
        }
    }
    acting_monster = NULL;
}

#pragma optimize(pop)

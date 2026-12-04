#include "explore.h"

#include <stddef.h>

#include "platform/charset.h"
#include "game.h"
#include "items.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "player.h"
#include "rng.h"
#include "rooms.h"
#include "state.h"
#include "texts.h"
#include "traps.h"
#include "view.h"

// méretre fordítva, a hely miatt: a kör és a szintgenerálás idejét főleg a térkép elérői (map.c) adják, azok -O2-vel fordulnak
#pragma optimize(push)
#pragma optimize(size, outline)

// a look_around előző hívásakor a játékos helye és szobája: ha azóta elmozdult, ott törlődik a lámpafény
static uint8_t previous_x;
static uint8_t previous_y;
static uint8_t previous_room;

// világos az a szoba, amelyik nem sötét; a folyosórendszer sötét, és a labirintus mezőin is az a lény szobája
static bool is_room_lit(uint8_t room_index)
{
    return !(game.rooms[room_index].flags & ROOM_DARK);
}

bool is_monster_in_sight(const struct Monster *monster)
{
    if (game.timers[TIMER_BLINDNESS] > 0) return false;

    int8_t offset_x = monster->x - game.player.x;
    int8_t offset_y = monster->y - game.player.y;
    bool is_adjacent = offset_x >= -1 && offset_x <= 1 && offset_y >= -1 && offset_y <= 1;

    // a szomszédos szörny a lámpafényben látszik, átlósan csak akkor, ha a sarok legalább egyik mezője járható
    if (is_adjacent) {
        if (offset_x == 0 || offset_y == 0) return true;
        return is_walkable_character(get_map_character(game.player.x, monster->y))
            || is_walkable_character(get_map_character(monster->x, game.player.y));
    }

    return monster->room == game.player.room && is_room_lit(monster->room);
}

bool is_monster_visible(const struct Monster *monster)
{
    if ((monster->flags & MONSTER_INVISIBLE) && !can_player_see_invisible()) return false;
    return is_monster_in_sight(monster);
}

bool is_tile_visible(uint8_t x, uint8_t y)
{
    if (game.timers[TIMER_BLINDNESS] > 0) return false;

    int8_t offset_x = x - game.player.x;
    int8_t offset_y = y - game.player.y;
    bool is_adjacent = offset_x >= -1 && offset_x <= 1 && offset_y >= -1 && offset_y <= 1;

    // a szomszédos mező a lámpafényben látszik; folyosó-mezőn átlósan csak akkor, ha a sarok legalább egyik mezője járható
    if (is_adjacent) {
        if (offset_x == 0 || offset_y == 0 || !(get_map_flags(x, y) & TILE_PASSAGE)) return true;
        return is_walkable_character(get_map_character(game.player.x, y))
            || is_walkable_character(get_map_character(x, game.player.y));
    }

    return get_room_at(x, y) == game.player.room && is_room_lit(game.player.room);
}

uint8_t get_visible_character(uint8_t x, uint8_t y)
{
    uint8_t monster_index = find_monster_at(x, y);
    if (monster_index != NO_MONSTER) {
        const struct Monster *monster = get_monster(monster_index);
        if (is_monster_visible(monster)) return monster->disguise;
    }
    return get_map_character(x, y);
}

// a szoba minden szörnye felébredhet, világos és sötét szobában is; fantom szobában (folyosórendszerben) egyik sem
static void wake_room_monsters(uint8_t room_index)
{
    if (game.rooms[room_index].flags & ROOM_PHANTOM) return;

    for (uint8_t index = 1; index <= game.monster_count; index++) {
        struct Monster *monster = get_monster(index);
        if (monster->room == room_index) {
            wake_monster(monster);
        }
    }
}

void enter_room(uint8_t x, uint8_t y)
{
    game.player.room = get_room_at(x, y);
    wake_room_monsters(game.player.room);

    if (!is_room_lit(game.player.room) || game.timers[TIMER_BLINDNESS] > 0) return;

    // az egész szoba a falakkal együtt; a szörnyek alatt a mező jele lesz az emlék; szörnyérzékeléssel a nem látott szörny is
    // kirajzolódik, inverzen
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;
    const struct Room *room = &game.rooms[game.player.room];
    for (uint8_t tile_y = room->y; tile_y < room->y + room->height; tile_y++) {
        for (uint8_t tile_x = room->x; tile_x < room->x + room->width; tile_x++) {
            uint8_t character = get_map_character(tile_x, tile_y);
            uint8_t monster_index = find_monster_at(tile_x, tile_y);
            if (monster_index != NO_MONSTER) {
                struct Monster *monster = get_monster(monster_index);
                // a láthatóság a beírás előtt: fordítva az Oscar64 a beírást rossz címre fordítja (README, Oscar64-hibák, 8.)
                bool is_visible = is_monster_visible(monster);
                monster->character_below = character;
                if (is_visible) {
                    character = monster->disguise;
                } else if (is_detecting_monsters) {
                    character = monster->disguise + INVERSE_OFFSET;
                }
            }
            draw_tile(tile_x, tile_y, character);
        }
    }
}

// a szörny a képernyőn látott betűje alapján tűnik el, így a tárgyjellel álcázott xeroc jele marad; szörnyérzékeléssel a betű
// inverzen marad, az inverz betű pedig változatlanul
void leave_room(uint8_t x, uint8_t y)
{
    uint8_t left_room_index = game.player.room;
    const struct Room *room = &game.rooms[left_room_index];
    // folyosó- és labirintusmezőn a játékos szobája a folyosórendszer (fantom): ilyenkor (teleportnál) nincs mit törölni, és senki
    // nem ébred fel
    if (room->flags & ROOM_PHANTOM) {
        game.player.room = get_room_at(x, y);
        return;
    }
    // sötét szobában a padló törlődik, vakon nem
    bool is_floor_erased = (room->flags & ROOM_DARK) && game.timers[TIMER_BLINDNESS] == 0;
    uint8_t floor_character = is_floor_erased ? CHAR_SOLID_ROCK : CHAR_FLOOR;
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;

    game.player.room = get_room_at(x, y);

    for (uint8_t tile_y = room->y; tile_y < room->y + room->height; tile_y++) {
        for (uint8_t tile_x = room->x; tile_x < room->x + room->width; tile_x++) {
            uint8_t seen_character = get_seen_character(tile_x, tile_y);

            if (seen_character == CHAR_FLOOR) {
                if (is_floor_erased) {
                    draw_tile(tile_x, tile_y, CHAR_SOLID_ROCK);
                }
            } else if (seen_character >= 'A' && seen_character <= 'Z') {
                if (is_detecting_monsters) {
                    draw_tile(tile_x, tile_y, seen_character + INVERSE_OFFSET);
                } else {
                    bool is_door = get_map_character(tile_x, tile_y) == CHAR_DOOR;
                    draw_tile(tile_x, tile_y, is_door ? CHAR_DOOR : floor_character);
                }
            }
        }
    }

    wake_room_monsters(left_room_index);
}

// sötét, nem fantom szobában a pozíció körüli 3×3 padlója törlődik, a játékos mezője kivételével; folyosón és vakon nem
static void erase_lamp_light(uint8_t x, uint8_t y, uint8_t room_index)
{
    if (game.timers[TIMER_BLINDNESS] > 0) return;
    if ((game.rooms[room_index].flags & (ROOM_PHANTOM | ROOM_DARK)) != ROOM_DARK) return;

    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t tile_x = x + offset_x;
            uint8_t tile_y = y + offset_y;
            if (!is_on_map(tile_x, tile_y)) continue;
            if (tile_x == game.player.x && tile_y == game.player.y) continue;

            if (get_seen_character(tile_x, tile_y) == CHAR_FLOOR) {
                draw_tile(tile_x, tile_y, CHAR_SOLID_ROCK);
            }
        }
    }
}

bool is_neighbor_visible(uint8_t from_x, uint8_t from_y, uint8_t x, uint8_t y)
{
    uint8_t character = get_map_character(x, y);
    if (character == CHAR_SOLID_ROCK) return false;

    uint8_t from_character = get_map_character(from_x, from_y);
    bool is_passage = (get_map_flags(x, y) & TILE_PASSAGE) != 0;
    bool is_from_passage = (get_map_flags(from_x, from_y) & TILE_PASSAGE) != 0;

    // folyosó és szoba között csak ajtón át
    if (character != CHAR_DOOR && from_character != CHAR_DOOR && is_passage != is_from_passage) return false;

    // két folyosó- vagy ajtómező között átlósan csak akkor, ha a sarok legalább egyik mezője járható
    bool is_diagonal = x != from_x && y != from_y;
    if (is_diagonal && (is_passage || character == CHAR_DOOR) && (is_from_passage || from_character == CHAR_DOOR)) {
        if (!is_walkable_character(get_map_character(from_x, y)) && !is_walkable_character(get_map_character(x, from_y))) return false;
    }

    return true;
}

// hallucinálva véletlen tárgyjelet kap-e a mező jele (trip_ch): a padló, a kőzet, a folyosó, a fal, az ajtó, a csapda és a már látott
// lépcső nem
static bool is_hallucinated_character(uint8_t character)
{
    switch (character) {
        case CHAR_FLOOR:
        case CHAR_SOLID_ROCK:
        case CHAR_PASSAGE:
        case CHAR_WALL_HORIZONTAL:
        case CHAR_WALL_VERTICAL:
        case CHAR_DOOR:
        case CHAR_TRAP:
            return false;
        case CHAR_STAIRS:
            return !game.has_seen_stairs;
    }
    return true;
}

// a körülnézéskor a mezőre kerülő jel: a látható szörnyé (hallucinálva véletlen betű), a nem látott helyén a mező jele; hallucinálva
// a tárgyak és a még nem látott lépcső helyén véletlen tárgyjel, de csak időt vivő akció után (trip_ch)
static uint8_t choose_looked_character(uint8_t x, uint8_t y, uint8_t monster_index, bool did_time_pass)
{
    bool is_hallucinating = game.timers[TIMER_HALLUCINATION] > 0;
    uint8_t character = get_map_character(x, y);
    if (monster_index != NO_MONSTER) {
        const struct Monster *monster = get_monster(monster_index);
        if (!is_monster_visible(monster)) return character;
        return is_hallucinating ? choose_random_monster_letter() : monster->disguise;
    }
    if (is_hallucinating && did_time_pass && is_hallucinated_character(character)) return choose_random_thing_character();
    return character;
}

void look_around(bool did_time_pass)
{
    uint8_t player_x = game.player.x;
    uint8_t player_y = game.player.y;

    if (player_x != previous_x || player_y != previous_y) {
        erase_lamp_light(previous_x, previous_y, previous_room);
        previous_x = player_x;
        previous_y = player_y;
        previous_room = game.player.room;
    }

    // vakon csak a játékos mezője rajzolódik, de a szomszédos szörnyek ébresztése akkor is lefut
    bool is_blind = game.timers[TIMER_BLINDNESS] > 0;
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t x = player_x + offset_x;
            uint8_t y = player_y + offset_y;
            if (!is_on_map(x, y)) continue;
            if (x == player_x && y == player_y) continue;
            if (!is_neighbor_visible(player_x, player_y, x, y)) continue;

            uint8_t monster_index = find_monster_at(x, y);
            if (monster_index != NO_MONSTER) {
                struct Monster *monster = get_monster(monster_index);
                // szörnyérzékeléssel a láthatatlan szörny mezője kimarad: nem rajzolódik, és a szörny nem ébred
                if (is_detecting_monsters && (monster->flags & MONSTER_INVISIBLE)) continue;
                wake_monster(monster);
            }
            if (!is_blind) {
                draw_tile(x, y, choose_looked_character(x, y, monster_index, did_time_pass));
            }
        }
    }

    draw_tile(player_x, player_y, CHAR_PLAYER);
}

void reroll_hallucinated_characters(void)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct FloorPosition *position = &get_item(index)->location.floor_position;
        if (is_tile_visible(position->x, position->y)) {
            draw_tile(position->x, position->y, choose_random_thing_character());
        }
    }

    if (!game.has_seen_stairs && is_tile_visible(game.stairs_x, game.stairs_y)) {
        draw_tile(game.stairs_x, game.stairs_y, choose_random_thing_character());
    }

    // a látható szörny véletlen betűt kap, az álcázott xeroc (csak az ő jele nem a saját betűje) tárgyjelet; szörnyérzékeléssel a nem
    // látott is véletlen betűt, inverzen
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (is_monster_visible(monster)) {
            bool is_disguised = monster->disguise != monster->type;
            draw_tile(monster->x, monster->y, is_disguised ? choose_random_thing_character() : choose_random_monster_letter());
        } else if (is_detecting_monsters) {
            draw_tile(monster->x, monster->y, choose_random_monster_letter() + INVERSE_OFFSET);
        }
    }
}

bool try_to_find_hidden_tile(uint8_t x, uint8_t y)
{
    if (get_map_flags(x, y) & TILE_REAL) return false;

    // hallucinálva és vakon nehezebb megtalálni
    uint8_t penalty = 0;
    if (game.timers[TIMER_HALLUCINATION] > 0) {
        penalty += SEARCH_HALLUCINATION_PENALTY;
    }
    if (game.timers[TIMER_BLINDNESS] > 0) {
        penalty += SEARCH_BLINDNESS_PENALTY;
    }
    uint8_t character = get_map_character(x, y);

    if (character == CHAR_WALL_HORIZONTAL || character == CHAR_WALL_VERTICAL) {
        if (rnd(SECRET_DOOR_ODDS + penalty) != 0) return false;
        set_map_character(x, y, CHAR_DOOR);
    } else if (character == CHAR_FLOOR) {
        // rejtett csapda: a típusa a flagjeiben marad
        if (rnd(HIDDEN_TRAP_ODDS + penalty) != 0) return false;
        set_map_character(x, y, CHAR_TRAP);
    } else if (character == CHAR_SOLID_ROCK) {
        if (rnd(SECRET_PASSAGE_ODDS + penalty) != 0) return false;
        set_map_character(x, y, CHAR_PASSAGE);
    } else {
        // a rejtett csapdára esett tárgy jele: a csapda a tárgy alatt nem kerül elő
        return false;
    }

    add_map_flags(x, y, TILE_REAL);
    return true;
}

void search_around(void)
{
    uint8_t player_x = game.player.x;
    uint8_t player_y = game.player.y;

    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t x = player_x + offset_x;
            uint8_t y = player_y + offset_y;
            if (!is_on_map(x, y)) continue;
            if (x == player_x && y == player_y) continue;
            if (!try_to_find_hidden_tile(x, y)) continue;

            uint8_t character = get_map_character(x, y);
            if (character == CHAR_DOOR) {
                message(text_secret_door);
            } else if (character == CHAR_TRAP) {
                message_format(text_you_found, get_trap_name(x, y), NULL, 0);
            }
            // a felfedett mezőt a következő look_around rajzolja ki
            stop_running_and_repeating();
        }
    }
}

void forget_previous_position(void)
{
    previous_x = game.player.x;
    previous_y = game.player.y;
    previous_room = game.player.room;
}

// a játékos mindig látja a saját mezőjét, ezért a MAP jele kerül vissza; fantom szobában (folyosón) a padlóból folyosójel lesz
uint8_t calculate_character_left_behind(void)
{
    uint8_t character = get_map_character(game.player.x, game.player.y);

    if (character == CHAR_FLOOR && (game.rooms[game.player.room].flags & ROOM_PHANTOM)) {
        character = CHAR_PASSAGE;
    }
    return character;
}

#pragma optimize(pop)

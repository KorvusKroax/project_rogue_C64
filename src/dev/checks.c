#include "checks.h"

#include <stddef.h>
#include <string.h>

#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../monsters.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"

bool are_monster_tiles_valid(void)
{
    uint16_t flagged_tile_count = 0;

    // a robotprogram minden kör után hívja, ezért egy mutatóval, mezőnkénti függvényhívás nélkül
    const uint8_t *tile_flags = &game.map_flags[0][0];
    for (uint16_t position = 0; position < sizeof(game.map_flags); position++) {
        if (tile_flags[position] & TILE_MONSTER) {
            flagged_tile_count++;
        }
    }

    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (!(get_map_flags(monster->x, monster->y) & TILE_MONSTER)) return false;
    }

    // ha két szörny egy mezőn állna, kevesebb jelölt mező lenne, mint szörny
    return flagged_tile_count == game.monster_count;
}

bool are_monster_positions_valid(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        uint8_t x = monster->x;
        uint8_t y = monster->y;

        if (!is_walkable_character(get_map_character(x, y))) return false;
        if (x == game.player.x && y == game.player.y) return false;
        if (monster->room != get_room_at(x, y)) return false;
    }
    return true;
}

bool are_item_lists_valid(void)
{
    uint8_t floor_count = count_list_items(game.first_floor_item);
    uint8_t pack_count = count_list_items(game.first_pack_item);
    if (floor_count > MAX_ITEMS || pack_count > MAX_ITEMS) return false;

    uint16_t listed_count = floor_count + pack_count + count_monster_pack_items();
    if (count_occupied_items() != listed_count || game.item_count != listed_count) return false;

    for (uint8_t monster_index = 1; monster_index <= game.monster_count; monster_index++) {
        for (uint8_t index = get_monster(monster_index)->first_pack_item; index != NO_ITEM; index = get_item(index)->next) {
            if (get_item(index)->flags & ITEM_ROOM_GOLD) return false;
        }
    }

    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        uint8_t x = item->location.floor_position.x;
        uint8_t y = item->location.floor_position.y;
        if (get_map_character(x, y) != get_item_character(item->type)) return false;
    }
    return true;
}

bool are_player_values_valid(void)
{
    const struct Player *player = &game.player;
    if (player->hit_points > player->max_hit_points) return false;
    if (player->strength < STRENGTH_MIN || player->strength > STRENGTH_MAX) return false;
    if (calculate_pack_slots_used() > MAX_PACK) return false;
    if (!is_walkable_character(get_map_character(player->x, player->y))) return false;
    return player->room == get_room_at(player->x, player->y);
}

// a tárgy a padló listájában van
static bool is_item_on_floor(uint8_t item_index)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        if (index == item_index) return true;
    }
    return false;
}

bool are_monster_values_valid(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (monster->hit_points > monster->max_hit_points) return false;
        if (monster->destination_item != DESTINATION_PLAYER && !is_item_on_floor(monster->destination_item)) return false;
    }
    return true;
}

// a tárgy üres (NO_ITEM), vagy a csomag listájában van
static bool is_empty_or_in_pack(uint8_t item_index)
{
    return item_index == NO_ITEM || is_item_in_pack(item_index);
}

bool are_equipped_items_valid(void)
{
    return is_empty_or_in_pack(game.wielded_item) && is_empty_or_in_pack(game.worn_armor)
        && is_empty_or_in_pack(game.worn_rings[HAND_LEFT]) && is_empty_or_in_pack(game.worn_rings[HAND_RIGHT]);
}

// a névkészlet helyeire mutató hivatkozások száma, helyenként (a 0. elem az 1-es névé)
static uint8_t name_reference_counts[MAX_NAMES];

// egy típusismeret-tömb hivatkozásai: az 1..MAX_NAMES érték név, a SUBTYPE_UNKNOWN és a SUBTYPE_IDENTIFIED nem
static void count_knowledge_name_references(const uint8_t *knowledge, uint8_t subtype_count)
{
    for (uint8_t which = 0; which < subtype_count; which++) {
        uint8_t name_index = knowledge[which];
        if (name_index != SUBTYPE_UNKNOWN && name_index != SUBTYPE_IDENTIFIED) {
            name_reference_counts[name_index - 1]++;
        }
    }
}

bool are_name_references_valid(void)
{
    memset(name_reference_counts, 0, sizeof(name_reference_counts));
    count_knowledge_name_references(game.potion_knowledge, POTION_SUBTYPE_COUNT);
    count_knowledge_name_references(game.scroll_knowledge, SCROLL_SUBTYPE_COUNT);
    count_knowledge_name_references(game.ring_knowledge, RING_SUBTYPE_COUNT);
    count_knowledge_name_references(game.stick_knowledge, STICK_SUBTYPE_COUNT);
    for (uint8_t slot = 0; slot < MAX_ITEMS; slot++) {
        const struct Item *item = &game.items[slot];
        if (item->type != ITEM_TYPE_FREE && item->label != NO_NAME) {
            name_reference_counts[item->label - 1]++;
        }
    }

    // a szabad hely üres szöveg (item_names.h)
    for (uint8_t name = 0; name < MAX_NAMES; name++) {
        bool is_occupied = game.name_pool[name][0] != 0;
        if (name_reference_counts[name] != (is_occupied ? 1 : 0)) return false;
    }
    return true;
}

const char *find_broken_invariant(void)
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

uint8_t count_list_items(uint8_t list_first)
{
    uint8_t count = 0;
    for (uint8_t index = list_first; index != NO_ITEM; index = get_item(index)->next) {
        if (index > MAX_ITEMS || count == MAX_ITEMS) return MAX_ITEMS + 1;
        count++;
    }
    return count;
}

uint16_t count_monster_pack_items(void)
{
    uint16_t count = 0;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        count += count_list_items(get_monster(index)->first_pack_item);
    }
    return count;
}

uint8_t count_occupied_items(void)
{
    uint8_t count = 0;
    for (uint8_t slot = 0; slot < MAX_ITEMS; slot++) {
        if (game.items[slot].type != ITEM_TYPE_FREE) {
            count++;
        }
    }
    return count;
}

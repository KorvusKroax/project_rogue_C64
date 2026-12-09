#include "checks.h"

#include "../items.h"
#include "../map.h"
#include "../monsters.h"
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

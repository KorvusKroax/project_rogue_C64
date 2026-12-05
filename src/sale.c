#include "sale.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/platform.h"
#include "platform/screen_module.h"
#include "item_names.h"
#include "items.h"
#include "num.h"
#include "pack.h"
#include "state.h"
#include "text_list.h"
#include "texts.h"

#pragma code(victory_code)
#pragma data(victory_data)
#pragma bss(victory_bss)

// a tárgyak értéke (4.3, 8.2–8.8)
#define WORTH_PER_FOOD               2          // darabonként
#define WORTH_WEAPON_BONUS_FACTOR    3          // a fegyver alapértékének szorzója: ennyiszer a bónuszok összege, és a darabszám
#define WORTH_ARMOR_REFERENCE_CLASS  9          // a páncél védelme ehhez képest
#define WORTH_PER_ARMOR_CLASS        100        // a viszonyítási védelemnél jobb védelem pontonként
#define WORTH_PER_ARMOR_ENCHANTMENT  10         // a páncéltípus alapvédelménél jobb védelem pontonként
#define WORTH_PER_RING_MODIFIER      100        // a modos gyűrű pozitív modja pontonként
#define WORTH_RING_WITHOUT_MODIFIER  10         // a modos gyűrű értéke, ha a modja nem pozitív
#define WORTH_PER_CHARGE             20
#define WORTH_AMULET                 1000

// a lista sorában az érték mezőjének szélessége és a név előtti szóközök
#define WORTH_WIDTH            5
#define WORTH_NAME_GAP         "  "

// a lista tételei: a fejléc, a tárgyak, az arany
#define SALE_LIST_EXTRA_ENTRY_COUNT  2

#define SALE_LIST_ENTRY_SIZE   (PACK_LIST_PREFIX_LENGTH + FORMAT_WIDTH_MAX + sizeof(WORTH_NAME_GAP) - 1 + ITEM_NAME_SIZE)

static const uint8_t potion_worths[POTION_SUBTYPE_COUNT] = {
    5, 5, 5, 150, 100, 130, 130, 105, 250, 200, 190, 130, 5, 75,
};

static const uint8_t scroll_worths[SCROLL_SUBTYPE_COUNT] = {
    140, 150, 180, 5, 160, 80, 80, 80, 100, 115, 200, 60, 165, 150, 75, 105, 20, 250,
};

static const uint8_t weapon_worths[WEAPON_SUBTYPE_COUNT] = {
    8, 15, 15, 1, 3, 75, 2, 5, 5,
};

static const uint8_t armor_worths[ARMOR_SUBTYPE_COUNT] = {
    20, 25, 20, 30, 75, 80, 90, 150,
};

static const uint16_t ring_worths[RING_SUBTYPE_COUNT] = {
    400, 400, 280, 420, 310, 10, 10, 440, 400, 460, 240, 30, 470, 380,
};

// a text_ring_stones sorrendjében; a kő értéke a gyűrű értékéhez adódik
static const uint16_t ring_stone_worths[RING_STONE_COUNT] = {
    25, 40, 50, 40, 300, 300, 225, 5, 50, 150, 300, 50, 50, 15, 60, 200, 220, 63, 350, 285, 200, 50, 60, 70, 300, 80,
};

static const uint16_t stick_worths[STICK_SUBTYPE_COUNT] = {
    250, 5, 330, 330, 330, 310, 170, 5, 350, 300, 5, 340, 50, 280,
};

static uint8_t sold_item_count;
static uint8_t sold_item_indexes[MAX_PACK];     // a csomag tárgyai a csomag sorrendjében
static uint16_t item_worths[MAX_PACK];          // a sold_item_indexes tárgyainak értéke
static uint32_t gold_before_sale;
static char sale_list_entry[SALE_LIST_ENTRY_SIZE];

// a tárgy értéke a mostani ismeret szerint: ha a tárgy (gyűrű, pálca) vagy a típusa (tekercs, bájital) ismeretlen, a fele; a
// negatív érték 0
static uint16_t calculate_item_worth(const struct Item *item)
{
    uint8_t which = item->which;
    bool is_known = true;
    // az érték: worth + worth_per_unit * unit_count
    int16_t worth = 0;
    int16_t worth_per_unit = 0;
    int16_t unit_count = 0;

    switch (item->type) {
        case ITEM_TYPE_FOOD:
            worth_per_unit = WORTH_PER_FOOD;
            unit_count = item->count;
            break;
        case ITEM_TYPE_WEAPON:
            worth_per_unit = weapon_worths[which];
            unit_count = WORTH_WEAPON_BONUS_FACTOR * (item->properties.weapon.hit_bonus + item->properties.weapon.damage_bonus) +
                item->count;
            break;
        case ITEM_TYPE_ARMOR: {
            int8_t armor_class = item->properties.armor_class;
            worth = armor_worths[which] + WORTH_PER_ARMOR_ENCHANTMENT * (get_armor_base_class(which) - armor_class);
            worth_per_unit = WORTH_PER_ARMOR_CLASS;
            unit_count = WORTH_ARMOR_REFERENCE_CLASS - armor_class;
            break;
        }
        case ITEM_TYPE_SCROLL:
        case ITEM_TYPE_POTION:
            worth_per_unit = (item->type == ITEM_TYPE_SCROLL ? scroll_worths : potion_worths)[which];
            unit_count = item->count;
            is_known = get_type_knowledge(item->type)[which] == SUBTYPE_IDENTIFIED;
            break;
        case ITEM_TYPE_RING:
            worth = ring_worths[which] + ring_stone_worths[game.ring_stones[which]];
            if (has_ring_modifier(which)) {
                if (item->properties.ring_modifier > 0) {
                    worth_per_unit = WORTH_PER_RING_MODIFIER;
                    unit_count = item->properties.ring_modifier;
                } else {
                    worth = WORTH_RING_WITHOUT_MODIFIER;
                }
            }
            is_known = item->flags & ITEM_KNOWN;
            break;
        case ITEM_TYPE_STICK:
            worth = stick_worths[which];
            worth_per_unit = WORTH_PER_CHARGE;
            unit_count = item->properties.charges;
            is_known = item->flags & ITEM_KNOWN;
            break;
        case ITEM_TYPE_AMULET:
            worth = WORTH_AMULET;
            break;
    }
    worth += worth_per_unit * unit_count;
    if (worth < 0) return 0;
    // a felezett értékek nem negatívak
    return is_known ? worth : (uint16_t)worth >> 1;
}

// a tárgy és a típusa azonosítva: a nevében a bónusza, a töltése, a modja is látszik
static void identify_sold_item(struct Item *item)
{
    item->flags |= ITEM_KNOWN;
    if (get_type_knowledge(item->type) != NULL) {
        identify_item_type(item->type, item->which);
    }
}

void sell_pack_items(void)
{
    gold_before_sale = game.gold;
    sold_item_count = 0;
    for (uint8_t item_index = game.first_pack_item; item_index != NO_ITEM; item_index = get_item(item_index)->next) {
        struct Item *item = get_item(item_index);
        uint16_t worth = calculate_item_worth(item);
        identify_sold_item(item);
        sold_item_indexes[sold_item_count] = item_index;
        item_worths[sold_item_count] = worth;
        sold_item_count++;
        game.gold += worth;
    }
}

// a fejléc, a csomag tárgyai (a betű, az érték és a név a használat utótagja nélkül), végül az eladás előtti arany a tárgyak "a) " előtagja alatt
static const char *get_sale_list_entry(uint8_t index)
{
    char *row = sale_list_entry;
    if (index == 0) {
        copy_text(row, text_sale_list_header, SALE_LIST_ENTRY_SIZE - 1);
        return sale_list_entry;
    }
    index--;

    const char *name = text_sale_list_gold;
    row[0] = ' ';
    row[1] = ' ';
    row[2] = ' ';
    if (index < sold_item_count) {
        const struct Item *item = get_item(sold_item_indexes[index]);
        name = format_item_name_without_suffix(item);
        row[0] = item->location.pack_letter;
        row[1] = ')';
    }
    // a név formázása után: különben az Oscar64 1.32.273 a hívás előtt tölti a format_int paraméterregiszterébe, és a
    // hívás felülírja (README, Oscar64-hibák, 17.)
    uint32_t worth = index < sold_item_count ? item_worths[index] : gold_before_sale;
    row += PACK_LIST_PREFIX_LENGTH;
    row += format_int(row, worth, WORTH_WIDTH);
    row = copy_text(row, WORTH_NAME_GAP, sizeof(WORTH_NAME_GAP) - 1);
    copy_text(row, name, ITEM_NAME_LENGTH_MAX);
    return sale_list_entry;
}

void show_sale_list(void)
{
    show_text_list_screen(get_sale_list_entry, sold_item_count + SALE_LIST_EXTRA_ENTRY_COUNT);
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

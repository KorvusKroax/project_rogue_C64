#include "scrolls.h"

#include <stdbool.h>

#include "explore.h"
#include "item_names.h"
#include "items.h"
#include "message.h"
#include "pack.h"
#include "texts.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size)

// az elolvasott tekercs azonosítása (8.3): a magic mapping, a sleep és az öt identify tekercs mindig azonosítódik; a hold monster,
// a food detection és a teleportation azonosítása a hatásán múlik; a többi nem azonosítódik
static void identify_read_scroll(uint8_t which)
{
    bool is_identify_scroll = which >= SCROLL_IDENTIFY_POTION && which <= SCROLL_IDENTIFY_RING_OR_STICK;
    if (which == SCROLL_MAGIC_MAPPING || which == SCROLL_SLEEP || is_identify_scroll) {
        identify_item_type(ITEM_TYPE_SCROLL, which);
    }
}

void read_scroll(uint8_t index)
{
    const struct Item *item = get_item(index);
    if (item->type != ITEM_TYPE_SCROLL) {
        message(text_unreadable);
        return;
    }

    // az altípus a darab elfogyása előtt: az utolsó darab rekordja felszabadul, ezért a kérdés is a típusé
    uint8_t which = item->which;
    use_up_pack_item(index);
    // ide jön: a tekercs hatása (8.3)
    identify_read_scroll(which);
    // a hatás eredménye azonnal a képernyőre kerül, és a szomszédos szörnyek még a lépésük előtt felébredhetnek
    look_around(true);
    ask_type_name(ITEM_TYPE_SCROLL, which);
}

#pragma optimize(pop)

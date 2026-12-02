#include "sticks.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "explore.h"
#include "item_names.h"
#include "items.h"
#include "message.h"
#include "state.h"
#include "texts.h"
#include "timers.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size)

// light: mindig azonosítódik; szobában (ajtón állva is, a világos szobában is) a szoba világos lesz, és kirajzolódik (enter_room, a
// szoba szörnyei felébredhetnek); folyosón és labirintusban, ahol a játékos szobája a folyosórendszer, csak üzenet
static void light_room(void)
{
    identify_item_type(ITEM_TYPE_STICK, STICK_LIGHT);

    struct Room *room = &game.rooms[game.player.room];
    if (room->flags & ROOM_PHANTOM) {
        message(text_corridor_glows);
        return;
    }
    room->flags &= ~ROOM_DARK;
    enter_room(game.player.x, game.player.y);
    message_format(text_room_is_lit, choose_hallucinated_color(POTION_COLOR_BLUE), NULL, 0);
}

bool zap_stick(uint8_t index, int8_t step_x, int8_t step_y)
{
    struct Item *stick = get_item(index);
    if (stick->type != ITEM_TYPE_STICK) {
        message(text_cant_zap);
        return false;
    }
    // az üres pálca megmarad
    if (stick->properties.charges == 0) {
        message(text_nothing_happens);
        return true;
    }

    switch (stick->which) {
        case STICK_LIGHT:
            light_room();
            break;
        // ide jön: a többi pálca hatása; addig mind olyan, mint a nothing pálca
    }
    stick->properties.charges--;
    return true;
}

#pragma optimize(pop)

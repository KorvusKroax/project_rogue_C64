#include "timers.h"

#include <stdint.h>

#include "platform/charset.h"
#include "platform/platform.h"
#include "explore.h"
#include "items.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "view.h"

// méretre fordítva: a körönkénti ketyegés csak hét számláló, a lejárat és a hosszabbítás ritka; itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

const char *choose_hallucinated_text(const char *normal_text, const char *hallucinated_text)
{
    return game.timers[TIMER_HALLUCINATION] > 0 ? hallucinated_text : normal_text;
}

const char *choose_hallucinated_color(uint8_t color)
{
    if (game.timers[TIMER_HALLUCINATION] > 0) {
        color = rnd(POTION_COLOR_COUNT);
    }
    return get_text_from_table(text_potion_colors, color);
}

// a hallucináció vége (come_down): a látható mezőkön a tárgyak és a szörnyek a valódi jelükkel rajzolódnak ki, a láthatatlan szörny
// helyén a mező jele; szörnyérzékeléssel a nem látható mezőn álló szörny a típusa inverzen
static void restore_true_characters(void)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct FloorPosition *position = &get_item(index)->location.floor_position;
        if (is_tile_visible(position->x, position->y)) {
            draw_tile(position->x, position->y, get_map_character(position->x, position->y));
        }
    }

    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (is_tile_visible(monster->x, monster->y)) {
            bool is_seen = !(monster->flags & MONSTER_INVISIBLE) || can_player_see_invisible();
            draw_tile(monster->x, monster->y, is_seen ? monster->disguise : get_map_character(monster->x, monster->y));
        } else if (is_detecting_monsters) {
            draw_tile(monster->x, monster->y, monster->type + INVERSE_OFFSET);
        }
    }
}

// a hatás vége, amikor az időzítője lejár; az egy körben lejáró hallucináció a sorrendben előtte állóknál még fut
static void end_timed_effect(uint8_t timer)
{
    switch (timer) {
        case TIMER_CONFUSION:
            message(choose_hallucinated_text(text_less_confused, text_less_trippy));
            break;
        case TIMER_HALLUCINATION:
            // vakon csak a hatás ér véget
            if (game.timers[TIMER_BLINDNESS] == 0) {
                restore_true_characters();
                message(text_looks_boring);
            }
            break;
        case TIMER_SEE_INVISIBLE:
            // a láthatatlan-látásnak más forrása is lehet (J5)
            if (!can_player_see_invisible()) {
                hide_invisible_monsters();
            }
            break;
        case TIMER_BLINDNESS:
            // szobában a szoba újra kirajzolódik, mintha most lépne be; a folyosórendszerben a következő look_around rajzol
            if (!(game.rooms[game.player.room].flags & ROOM_PHANTOM)) {
                enter_room(game.player.x, game.player.y);
            }
            message(choose_hallucinated_text(text_darkness_lifts, text_cosmic_again));
            break;
        case TIMER_LEVITATION:
            message(choose_hallucinated_text(text_float_to_ground, text_hit_the_ground));
            break;
        case TIMER_HASTE:
            message(text_slowing_down);
            break;
        case TIMER_MONSTER_DETECTION:
            hide_detected_monsters();
            break;
    }
}

void tick_timers(void)
{
    for (uint8_t timer = 0; timer < TIMER_COUNT; timer++) {
        if (game.timers[timer] > 0) {
            game.timers[timer]--;
            if (game.timers[timer] == 0) {
                end_timed_effect(timer);
            }
        }
    }
}

void extend_timer(uint8_t timer, uint16_t duration)
{
    uint16_t turns = spread(duration);
    uint16_t sum = game.timers[timer] + turns;
    game.timers[timer] = sum < turns ? UINT16_MAX : sum;
}

void end_timer_early(uint8_t timer)
{
    if (game.timers[timer] == 0) return;
    game.timers[timer] = 0;
    end_timed_effect(timer);
}

#pragma optimize(pop)

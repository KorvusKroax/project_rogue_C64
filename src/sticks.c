#include "sticks.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/charset.h"
#include "chase.h"
#include "combat.h"
#include "explore.h"
#include "item_names.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "state.h"
#include "texts.h"
#include "timers.h"
#include "view.h"

// a fejlesztői buildben (és a tesztprogramokban) a fájl kódja a KERNAL ROM alatt van, mert a fő régióban nem fér el (10.8); lemezműveletet
// nem hív
#ifdef DEVMODE
    #include "platform/code_under_kernal.h"
    #pragma code(code_under_kernal)
#endif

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

// magic missile: mindig azonosítódik; a lövedék a dobott tárgy módján repül (falig, ajtóig, szörnyig, J12), és ha szörnyet ér, amely
// nem áll ellen (mágia elleni mentődobás), megtámadja; különben „the missile vanishes with a puff of smoke”, és a szörny nem ébred fel
static void fire_magic_missile(int8_t step_x, int8_t step_y)
{
    identify_item_type(ITEM_TYPE_STICK, STICK_MAGIC_MISSILE);

    uint8_t x;
    uint8_t y;
    fly_missile(CHAR_MAGIC_MISSILE, step_x, step_y, &x, &y);
    uint8_t monster_index = find_monster_at(x, y);
    if (monster_index != NO_MONSTER) {
        struct Monster *monster = get_monster(monster_index);
        if (!roll_monster_magic_save(monster)) {
            attack_monster_with_magic_missile(monster);
            return;
        }
    }
    message(text_missile_vanishes);
}

// az első szörny a játékostól a step_x, step_y irányban: a keresés a nem járható jelnél (kőzet, titkos folyosó, fal) áll meg, az ajtón
// átmegy, és a TILE_MONSTER bit szerint az álcázott xerocon is megáll (J12); NULL, ha nincs ilyen szörny
static struct Monster *find_monster_in_path(int8_t step_x, int8_t step_y)
{
    uint8_t x = game.player.x;
    uint8_t y = game.player.y;
    do {
        // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
        x += step_x;
        y += step_y;
        if (!is_on_map(x, y)) return NULL;
        if (get_map_flags(x, y) & TILE_MONSTER) return get_monster(find_monster_at(x, y));
    } while (is_walkable_character(get_map_character(x, y)));
    return NULL;
}

// a szörny mezője a láthatósága szerint: a látható szörny a jelével, szörnyérzékeléssel a nem látott a típusa betűjével inverzen, a
// látókörben álló láthatatlan helyén az alatta lévő jel
static void redraw_monster_tile(const struct Monster *monster)
{
    if (is_monster_visible(monster)) {
        draw_tile(monster->x, monster->y, monster->disguise);
    } else if (game.timers[TIMER_MONSTER_DETECTION] > 0) {
        draw_tile(monster->x, monster->y, monster->type + INVERSE_OFFSET);
    } else if (is_monster_in_sight(monster)) {
        draw_tile(monster->x, monster->y, monster->character_below);
    }
}

// teleport away és teleport to: a szörny az x, y mezőre kerül, és a játékos felé fut; a Hold monster okozta fogva tartása marad
static void teleport_monster(struct Monster *monster, uint8_t x, uint8_t y)
{
    monster->destination_item = DESTINATION_PLAYER;
    monster->flags |= MONSTER_RUNNING;
    relocate_monster(monster, x, y);
}

// az első szörnyig ható pálcák hatása (8.7); a Venus flytrap elengedi a játékost, kivéve a sebességet változtató pálcáknál (J4);
// az invisibility, a polymorph és a cancellation nem ébreszti fel a szörnyet
static void apply_monster_stick(uint8_t which, struct Monster *monster, int8_t step_x, int8_t step_y)
{
    if (monster->type == 'F' && which != STICK_HASTE_MONSTER && which != STICK_SLOW_MONSTER) {
        game.flytrap_grip = 0;
    }

    switch (which) {
        case STICK_INVISIBILITY:
            monster->flags |= MONSTER_INVISIBLE;
            redraw_monster_tile(monster);
            break;
        case STICK_POLYMORPH:
            polymorph_monster(monster);
            redraw_monster_tile(monster);
            // csak akkor azonosítódik, ha az új szörny látható
            if (is_monster_visible(monster)) {
                identify_item_type(ITEM_TYPE_STICK, STICK_POLYMORPH);
            }
            break;
        case STICK_HASTE_MONSTER:
            if (monster->flags & MONSTER_SLOW) {
                monster->flags &= ~MONSTER_SLOW;
            } else {
                monster->flags |= MONSTER_HASTED;
            }
            start_monster_running(monster);
            break;
        case STICK_SLOW_MONSTER:
            if (monster->flags & MONSTER_HASTED) {
                monster->flags &= ~MONSTER_HASTED;
            } else {
                monster->flags |= MONSTER_SLOW;
            }
            // a következő körben lép
            monster->flags |= MONSTER_SLOW_TURN;
            start_monster_running(monster);
            break;
        case STICK_TELEPORT_AWAY: {
            // a szintgenerálás után mindig van ilyen mező; ha mégsem, a szörny a helyén marad
            uint8_t x;
            uint8_t y;
            if (find_monster_tile(ANY_ROOM, &x, &y)) {
                teleport_monster(monster, x, y);
            }
            break;
        }
        case STICK_TELEPORT_TO:
            // a játékos melletti mező szabad: a keresés átment rajta, vagy maga a szörny áll ott
            teleport_monster(monster, game.player.x + step_x, game.player.y + step_y);
            break;
        case STICK_CANCELLATION:
            monster->flags |= MONSTER_CANCELLED;
            monster->flags &= ~MONSTER_INVISIBLE;
            monster->disguise = monster->type;
            redraw_monster_tile(monster);
            break;
    }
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

    uint8_t which = stick->which;
    switch (which) {
        case STICK_LIGHT:
            light_room();
            break;
        case STICK_MAGIC_MISSILE:
            fire_magic_missile(step_x, step_y);
            break;
        case STICK_INVISIBILITY:
        case STICK_POLYMORPH:
        case STICK_HASTE_MONSTER:
        case STICK_SLOW_MONSTER:
        case STICK_TELEPORT_AWAY:
        case STICK_TELEPORT_TO:
        case STICK_CANCELLATION: {
            struct Monster *monster = find_monster_in_path(step_x, step_y);
            if (monster != NULL) {
                apply_monster_stick(which, monster, step_x, step_y);
            }
            break;
        }
        // ide jön: a többi pálca hatása; addig mind olyan, mint a nothing pálca
    }
    stick->properties.charges--;
    return true;
}

#pragma optimize(pop)

#ifdef DEVMODE
    #pragma code(code)
#endif

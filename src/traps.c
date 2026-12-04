#include "traps.h"

#include <stddef.h>

#include "platform/key.h"
#include "platform/platform.h"
#include "combat.h"
#include "equipment.h"
#include "game.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "move.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"

// ritkán futó kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

// a csapóajtó kérése: a finish_trapdoor_fall teljesíti, még ugyanabban az akcióban
static bool is_trapdoor_fall_requested;

void reveal_hidden_trap(uint8_t x, uint8_t y)
{
    if (get_map_character(x, y) != CHAR_FLOOR || (get_map_flags(x, y) & TILE_REAL)) return;

    set_map_character(x, y, CHAR_TRAP);
    add_map_flags(x, y, TILE_REAL);
}

// a csapda találati dobása a level szintű támadóként, a játékos tényleges páncélja ellen (J10)
static bool roll_trap_hit(int16_t level)
{
    return (int16_t)rnd(HIT_ROLL_SIDES) + TRAP_HIT_BONUS >= HIT_TARGET_BASE - level - calculate_player_armor();
}

// a nyílcsapda: találatnál sebez; ha mellé megy, egy nyílvessző (+0,+0, azonosítatlan) a játékos köré esik, és ha nincs helye, üzenet
// nélkül elvész; ha betelt a tárgytábla, nem jön létre
static void shoot_arrow_trap(void)
{
    if (roll_trap_hit((int16_t)game.player.experience_level - ARROW_TRAP_LEVEL_PENALTY)) {
        game.player.hit_points -= ROLL(1, ARROW_TRAP_DAMAGE_SIDES);
        if (game.player.hit_points <= 0) {
            message(text_arrow_killed_you);
            kill_player(DEATH_CAUSE_ARROW);
        } else {
            message(text_arrow_shot_you);
        }
        return;
    }

    uint8_t arrow = create_item(ITEM_TYPE_WEAPON, WEAPON_ARROW);
    if (arrow != NO_ITEM) {
        get_item(arrow)->count = 1;
        drop_item_near(arrow, game.player.x, game.player.y, false);
    }
    message(text_arrow_shoots_past);
}

// a dartcsapda: találatnál sebez, és ha a játékos túléli, sustain strength gyűrű nélkül sikertelen mérgezés elleni mentődobásnál
// az ereje eggyel csökken
static void shoot_dart_trap(void)
{
    if (!roll_trap_hit((int16_t)game.player.experience_level + DART_TRAP_LEVEL_BONUS)) {
        message(text_dart_whizzes_by);
        return;
    }

    game.player.hit_points -= ROLL(1, DART_TRAP_DAMAGE_SIDES);
    if (game.player.hit_points <= 0) {
        message(text_poisoned_dart_killed_you);
        kill_player(DEATH_CAUSE_DART);
        return;
    }
    if (!is_wearing_ring(RING_SUSTAIN_STRENGTH) && !roll_poison_save()) {
        change_strength(-1);
    }
    message(text_dart_hit_shoulder);
}

// a rejtélyes csapda: egy véletlen üzenet, hatás nélkül
static void spring_mystery_trap(void)
{
    uint8_t effect = rnd(MYSTERY_TRAP_TEXT_COUNT);
    const char *color = get_text_from_table(text_potion_colors, rnd(POTION_COLOR_COUNT));
    message_format(get_text_from_table(text_mystery_trap_effects, effect), color, NULL, 0);
}

void trigger_trap(uint8_t x, uint8_t y)
{
    if (game.timers[TIMER_LEVITATION] > 0) return;

    stop_running_and_repeating();
    switch (get_map_flags(x, y) & TILE_TRAP_TYPE) {
        case TRAP_TYPE_TRAPDOOR:
            is_trapdoor_fall_requested = true;
            break;
        case TRAP_TYPE_ARROW:
            shoot_arrow_trap();
            break;
        case TRAP_TYPE_SLEEP:
            game.turns_unable_to_act += SLEEPING_GAS_TURNS;
            message(text_white_mist);
            break;
        case TRAP_TYPE_BEAR:
            game.bear_trap_turns += BEAR_TRAP_TURNS;
            message(text_caught_in_bear_trap);
            break;
        case TRAP_TYPE_TELEPORT:
            // a csapda jele a régi helyén marad: a teleport a játékos elhagyott mezőjének jelét rajzolja oda
            teleport_player();
            break;
        case TRAP_TYPE_DART:
            shoot_dart_trap();
            break;
        case TRAP_TYPE_RUST:
            message(text_gush_of_water);
            rust_armor();
            break;
        default:
            spring_mystery_trap();
            break;
    }
    flush_key_buffer();
}

void finish_trapdoor_fall(void)
{
    if (!is_trapdoor_fall_requested) return;

    is_trapdoor_fall_requested = false;
    // a legmélyebb szinten nincs csapóajtó (place_traps)
    game.dungeon_level++;
    new_level();
    message(text_fell_into_trap);
}

const char *get_trap_name(uint8_t x, uint8_t y)
{
    uint8_t type = game.timers[TIMER_HALLUCINATION] > 0 ? rnd(TRAP_TYPE_COUNT) : get_map_flags(x, y) & TILE_TRAP_TYPE;
    return get_text_from_table(text_trap_names, type);
}

void report_trap_at(uint8_t x, uint8_t y)
{
    const char *name = text_no_trap_there;
    if (is_on_map(x, y) && get_map_character(x, y) == CHAR_TRAP) {
        name = get_trap_name(x, y);
    }
    message_format(text_you_have_found, name, NULL, 0);
}

#pragma optimize(pop)

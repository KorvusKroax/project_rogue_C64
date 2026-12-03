#include "sticks.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/charset.h"
#include "platform/platform.h"
#include "chase.h"
#include "combat.h"
#include "explore.h"
#include "game.h"
#include "item_names.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "timers.h"
#include "view.h"

#ifdef DEVMODE
    #include "platform/code_under_kernal.h"
#endif

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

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

// a sugarak sorrendje a pálcatípusoké
#if STICK_FIRE - STICK_LIGHTNING != BOLT_FLAME || STICK_COLD - STICK_LIGHTNING + 1 != BOLT_TYPE_COUNT
    #error "az elemi sugarak sorrendje eltér a pálcatípusokétól"
#endif

// a sugár jele az iránytól függően: vízszintesen '-', függőlegesen '|', átlósan balról fentről jobbra le '\', a másik átlón '/'
static uint8_t get_bolt_character(int8_t step_x, int8_t step_y)
{
    if (step_y == 0) return '-';
    if (step_x == 0) return '|';
    return step_x == step_y ? '\\' : '/';
}

// a sugár visszapattan a mezőről: kőzet (a titkos folyosó is), fal, és ajtó, ha nem a játékos áll rajta; a szörny mezőjéről nem
static bool is_bolt_bounced_at(uint8_t x, uint8_t y)
{
    if (get_map_flags(x, y) & TILE_MONSTER) return false;
    uint8_t character = get_map_character(x, y);
    if (character == CHAR_DOOR) return x != game.player.x || y != game.player.y;
    return !is_walkable_character(character);
}

// a sugár kirajzolt mezői; a végén ezek állnak vissza; nem a fire_bolt keretében, mert az a leghosszabb hívási lánc (a találat, a
// halál, az üzenet) alá kerül, és a statikus keretek nem férnének a verem szakaszába
static uint8_t bolt_path_x[BOLT_LENGTH];
static uint8_t bolt_path_y[BOLT_LENGTH];

static void wait_frames(uint8_t count)
{
    while (count > 0) {
        wait_for_next_frame();
        count--;
    }
}

void fire_bolt(const struct Monster *shooter, int8_t step_x, int8_t step_y, uint8_t bolt_type)
{
    const char *name = get_text_from_table(text_bolt_names, bolt_type);
    uint8_t character = get_bolt_character(step_x, step_y);
    // a sugár a térkép eddigi változásai után látszik
    bool is_animated = !is_map_drawing_deferred();
    if (is_animated) {
        show_map_changes();
    }

    uint8_t drawn_count = 0;

    // a lövő adatai az elején: ha közben egy előtte álló szörny meghal, a rekordja előrébb csúszik
    uint8_t x = game.player.x;
    uint8_t y = game.player.y;
    uint8_t shooter_level = 0;
    uint8_t death_cause = DEATH_CAUSE_BOLT;
    if (shooter != NULL) {
        x = shooter->x;
        y = shooter->y;
        shooter_level = shooter->experience_level;
        death_cause = shooter->type;
    }
    uint8_t steps = 0;
    // a játékos sugara először csak szörnyet érhet, a szörnyé először a játékost
    bool can_hit_player = shooter != NULL;
    // a cél a legutóbbi visszapattanás óta váltott-e
    bool has_target_changed = false;
    bool is_used = false;
    while (steps < BOLT_LENGTH && !is_used) {
        x += step_x;
        y += step_y;
        // a sugár feje a falon marad, a következő lépés visszahozza
        if (is_bolt_bounced_at(x, y)) {
            if (!has_target_changed) {
                can_hit_player = !can_hit_player;
            }
            has_target_changed = false;
            step_x = -step_x;
            step_y = -step_y;
            message_format(text_bolt_bounces, name, NULL, 0);
            continue;
        }
        steps++;

        if (!can_hit_player && (get_map_flags(x, y) & TILE_MONSTER)) {
            can_hit_player = true;
            has_target_changed = !has_target_changed;
            struct Monster *monster = get_monster(find_monster_at(x, y));
            if (!roll_monster_magic_save(monster)) {
                is_used = true;
                if (bolt_type == BOLT_FLAME && monster->type == 'D') {
                    message(text_flame_bounces_off_dragon);
                } else if (shooter == NULL) {
                    attack_monster_with_bolt(monster, name);
                } else {
                    hit_monster_with_monster_bolt(monster, name, shooter_level);
                }
            } else {
                // csak a játékos sugara ébreszt
                if (shooter == NULL) {
                    start_monster_running(monster);
                }
                message_format(text_bolt_whizzes_past, name, prepare_monster_name(monster), 0);
            }
        } else if (can_hit_player && x == game.player.x && y == game.player.y) {
            can_hit_player = false;
            has_target_changed = !has_target_changed;
            if (!roll_magic_save()) {
                is_used = true;
                game.player.hit_points -= ROLL(BOLT_DICE, BOLT_SIDES);
                if (game.player.hit_points <= 0) {
                    kill_player(death_cause);
                    break;
                }
                message_format(text_hit_by_bolt, name, NULL, 0);
            } else {
                message_format(text_bolt_whizzes_by_you, name, NULL, 0);
            }
        }

        if (is_animated && draw_animation_tile(x, y, character)) {
            bolt_path_x[drawn_count] = x;
            bolt_path_y[drawn_count] = y;
            drawn_count++;
            wait_frames(BOLT_ANIMATION_STEP_FRAMES);
        }
    }

    if (drawn_count == 0) return;
    wait_frames(BOLT_ANIMATION_END_FRAMES);
    for (uint8_t index = 0; index < drawn_count; index++) {
        draw_animation_tile(bolt_path_x[index], bolt_path_y[index], get_seen_character(bolt_path_x[index], bolt_path_y[index]));
    }
}

// a fejlesztői buildben (és a tesztprogramokban) innen a fájl végéig a kód a KERNAL ROM alatt van, mert a fő régióban nem fér el; a
// fenti rész (a sugárral) a fő régióban, hogy a ROM-ok alatt a szövegeknek is maradjon hely (10.8); lemezműveletet egyik sem hív
#ifdef DEVMODE
    #pragma code(code_under_kernal)
#endif

#define NO_DOOR_PASSAGE  0xff                   // a játékos nem ajtón áll; szobaindex nem lehet (1.4.7)

// a drain life célpontja-e a szörny: a játékos szobájában áll (folyosón és labirintusban a folyosórendszerében); ajtón álló
// játékosnál az ajtó folyosórendszerében (door_passage_room) is; folyosón a folyosórendszer ajtóin álló szörny is (az ajtó a
// szobához tartozik, de a sorszáma a folyosórendszeréé)
static bool is_drain_target(const struct Monster *monster, uint8_t door_passage_room)
{
    uint8_t player_room = game.player.room;
    if (monster->room == player_room || monster->room == door_passage_room) return true;
    if (!(game.rooms[player_room].flags & ROOM_PHANTOM)) return false;
    if (get_map_character(monster->x, monster->y) != CHAR_DOOR) return false;
    return PASSAGE_ROOM_INDEX(get_map_flags(monster->x, monster->y) & TILE_PASSAGE_NUMBER) == player_room;
}

// drain life: DRAIN_LIFE_MIN_HIT_POINTS alatt „you are too weak to use it”; célpont nélkül „you have a tingling feeling”; különben a
// játékos HP-ja megfeleződik, és a maradék HP-t a célpontok egyenlő részekben (lefelé kerekítve) veszítik (drain_monster); hamis, ha a
// játékos túl gyenge volt (ekkor a töltés sem fogy)
static bool drain_life(void)
{
    if (game.player.hit_points < DRAIN_LIFE_MIN_HIT_POINTS) {
        message(text_too_weak_to_use);
        return false;
    }

    uint8_t door_passage_room = NO_DOOR_PASSAGE;
    if (get_map_character(game.player.x, game.player.y) == CHAR_DOOR) {
        door_passage_room = PASSAGE_ROOM_INDEX(get_map_flags(game.player.x, game.player.y) & TILE_PASSAGE_NUMBER);
    }
    uint8_t target_count = 0;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        if (is_drain_target(get_monster(index), door_passage_room)) {
            target_count++;
        }
    }
    if (target_count == 0) {
        message(text_tingling_feeling);
        return true;
    }

    game.player.hit_points /= 2;
    int16_t amount = game.player.hit_points / target_count;
    // hátulról, a legújabbal kezdve: a kivett szörny mögött állók már sorra kerültek, így a kivétel a bejárást nem zavarja
    for (uint8_t index = game.monster_count; index != NO_MONSTER; index--) {
        struct Monster *monster = get_monster(index);
        if (is_drain_target(monster, door_passage_room)) {
            drain_monster(monster, amount);
        }
    }
    return true;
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
        case STICK_LIGHTNING:
        case STICK_FIRE:
        case STICK_COLD:
            fire_bolt(NULL, step_x, step_y, which - STICK_LIGHTNING);
            identify_item_type(ITEM_TYPE_STICK, which);
            break;
        case STICK_DRAIN_LIFE:
            // a túl gyenge játékosnál a töltés nem fogy
            if (!drain_life()) return true;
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

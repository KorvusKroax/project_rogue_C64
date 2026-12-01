#include "potions.h"

#include <stdbool.h>
#include <stddef.h>

#include "detection.h"
#include "equipment.h"
#include "explore.h"
#include "item_names.h"
#include "items.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "pack.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "timers.h"
#include "view.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size)

// a spread(n) legnagyobb értéke; az időzítők 16 bitesek
#define SPREAD_MAX(n)  ((n) - (n) / 20 + (n) / 10 - 1)

#if SPREAD_MAX(CONFUSION_DURATION) > 0xffff || SPREAD_MAX(HALLUCINATION_DURATION) > 0xffff || SPREAD_MAX(SEE_INVISIBLE_DURATION) > 0xffff \
    || SPREAD_MAX(BLINDNESS_DURATION) > 0xffff || SPREAD_MAX(LEVITATION_DURATION) > 0xffff || MONSTER_DETECTION_DURATION > 0xffff \
    || HASTE_DURATION_MIN + HASTE_DURATION_RANGE - 1 > 0xffff
    #error "a bájital hatásának ideje nem fér a 16 bites időzítőbe"
#endif

// a cselekvésképtelenség számlálója 8 bites
#if HASTE_FAINT_TURNS_RANGE - 1 > 0xff
    #error "az ájulás ideje nem fér a 8 bites számlálóba"
#endif

// az erő változása előjeles 8 bites (change_strength)
#if POISON_STRENGTH_LOSS_MIN + POISON_STRENGTH_LOSS_RANGE - 1 > 127
    #error "a méreg erővesztése nem fér az erő változásába"
#endif

// a gyógyítás (healing, extra healing): a HP a szintnyi kockával nő; ha így a max. HP fölé ér, a max. HP eggyel nő, az extra healingnél
// kettővel, ha a HP a max. HP + szint + 1-et is meghaladta, és a HP a max. HP lesz
static void heal_player(bool is_extra)
{
    uint8_t die_sides = is_extra ? EXTRA_HEALING_DIE_SIDES : HEALING_DIE_SIDES;
    game.player.hit_points += ROLL(game.player.experience_level, die_sides);
    if (game.player.hit_points <= game.player.max_hit_points) return;

    if (is_extra && game.player.hit_points > game.player.max_hit_points + game.player.experience_level + 1) {
        game.player.max_hit_points++;
    }
    game.player.max_hit_points++;
    game.player.hit_points = game.player.max_hit_points;
}

// raise level: az XP a következő szint küszöbe + 1, és a szint ehhez igazodik; a legmagasabb szinten nincs következő, és semmi
// nem változik (J36)
static void raise_experience_level(void)
{
    uint8_t level = game.player.experience_level;
    if (level == EXPERIENCE_LEVEL_MAX) return;

    game.player.experience = experience_thresholds[level - 1] + 1;
    update_experience_level();
}

// a tárgylistában (a padlón lévő tárgyak, egy szörny csomagja) van-e mágikus tárgy (is_magic_item)
static bool has_magic_item(uint8_t list_first)
{
    for (uint8_t index = list_first; index != NO_ITEM; index = get_item(index)->next) {
        if (is_magic_item(get_item(index))) return true;
    }
    return false;
}

// a magic detection mutatna-e valamit: csak ha a padlón van tárgy (az arany is), és akkor a padló vagy valamelyik szörny csomagja
// mágikus tárgyat tartalmaz (3.2)
static bool has_magic_to_show(void)
{
    if (game.first_floor_item == NO_ITEM) return false;
    if (has_magic_item(game.first_floor_item)) return true;
    for (uint8_t index = game.monster_count; index != NO_MONSTER; index--) {
        if (has_magic_item(get_monster(index)->first_pack_item)) return true;
    }
    return false;
}

// a mágia-képernyő jelei (show_detection_screen): a padló mágikus tárgyai a helyükön, és a mágikus tárgyat vivő szörnyek a helyükön
static void draw_magic_marks(void)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        if (is_magic_item(item)) {
            draw_detection_mark(item->location.floor_position.x, item->location.floor_position.y, CHAR_MAGIC);
        }
    }
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (has_magic_item(monster->first_pack_item)) {
            draw_detection_mark(monster->x, monster->y, CHAR_MAGIC);
        }
    }
}

// a gyorsítás: ha már fut, üzenet nélkül véget ér, és a játékos elájul; különben elindul
static void haste_player(void)
{
    if (game.timers[TIMER_HASTE] == 0) {
        game.timers[TIMER_HASTE] = rnd(HASTE_DURATION_RANGE) + HASTE_DURATION_MIN;
        message(text_moving_faster);
        return;
    }

    game.timers[TIMER_HASTE] = 0;
    // a játékos épp cselekszik, így a számláló eddig 0 volt
    game.turns_unable_to_act = rnd(HASTE_FAINT_TURNS_RANGE);
    message(text_faint_from_exhaustion);
}

// látta-e már a játékos a lépcsőt, a hallucináció kezdetén (seen_stairs): a jele a képernyőn van, vagy a játékos rajta áll; ha egy
// szörny áll rajta, és a játékos látja, és ébren van, a szörny odalépett, így a lépcső előtte látszhatott; szörnyérzékeléssel az is
// elég, ha a szörny alatt a lépcső az emlék
static bool is_stairs_known(void)
{
    uint8_t x = game.stairs_x;
    uint8_t y = game.stairs_y;
    if (get_seen_character(x, y) == CHAR_STAIRS) return true;
    if (game.player.x == x && game.player.y == y) return true;

    uint8_t monster_index = find_monster_at(x, y);
    if (monster_index == NO_MONSTER) return false;
    const struct Monster *monster = get_monster(monster_index);
    if (is_monster_visible(monster) && (monster->flags & MONSTER_RUNNING)) return true;
    return game.timers[TIMER_MONSTER_DETECTION] > 0 && monster->character_below == CHAR_STAIRS;
}

// a „strange feeling” üzenete (monster detection, magic detection, ha nincs mit mutatni); hallucinálva „normal feeling”
static void report_passing_feeling(void)
{
    message_format(text_passing_feeling, choose_hallucinated_text(text_strange, text_normal), NULL, 0);
}

// a bájital hatása (8.2)
static void apply_potion_effect(uint8_t which)
{
    switch (which) {
        case POTION_CONFUSION:
            extend_timer(TIMER_CONFUSION, CONFUSION_DURATION);
            message(choose_hallucinated_text(text_huh_what_who, text_trippy_feeling));
            break;
        case POTION_HALLUCINATION:
            // ha eddig nem hallucinált, most dől el, hogy a lépcső látott-e; rajzolás nincs, a jelek a következő kör elején sorsolódnak
            if (game.timers[TIMER_HALLUCINATION] == 0) {
                game.has_seen_stairs = is_stairs_known();
            }
            extend_timer(TIMER_HALLUCINATION, HALLUCINATION_DURATION);
            message(text_seems_cosmic);
            break;
        case POTION_POISON:
            // sustain strength gyűrűvel csak az üzenet; a hallucináció is megmarad
            if (is_wearing_ring(RING_SUSTAIN_STRENGTH)) {
                message(text_momentarily_sick);
                break;
            }
            change_strength(-(int8_t)(rnd(POISON_STRENGTH_LOSS_RANGE) + POISON_STRENGTH_LOSS_MIN));
            message(text_very_sick);
            end_timer_early(TIMER_HALLUCINATION);
            break;
        case POTION_GAIN_STRENGTH:
            change_strength(1);
            message(text_feel_stronger);
            break;
        case POTION_SEE_INVISIBLE: {
            // ha eddig nem látta a láthatatlant, a látható láthatatlan szörnyek kirajzolódnak; a vakság csak utána ér véget
            bool could_see_invisible = can_player_see_invisible();
            extend_timer(TIMER_SEE_INVISIBLE, SEE_INVISIBLE_DURATION);
            if (!could_see_invisible) {
                show_invisible_monsters();
            }
            message_format(text_tastes_like_juice, text_fruit_name, NULL, 0);
            end_timer_early(TIMER_BLINDNESS);
            break;
        }
        case POTION_HEALING:
            heal_player(false);
            end_timer_early(TIMER_BLINDNESS);
            message(text_feel_better);
            break;
        case POTION_MONSTER_DETECTION:
            if (game.timers[TIMER_MONSTER_DETECTION] == 0) {
                game.timers[TIMER_MONSTER_DETECTION] = MONSTER_DETECTION_DURATION;
            }
            // minden szörny kirajzolódik, újabb iváskor is; ha nincs nem látott szörny, a játékos nem érzékel semmit
            if (!show_detected_monsters()) {
                report_passing_feeling();
            }
            break;
        case POTION_MAGIC_DETECTION:
            if (has_magic_to_show()) {
                identify_item_type(ITEM_TYPE_POTION, POTION_MAGIC_DETECTION);
                show_detection_screen(draw_magic_marks, text_sense_magic);
            } else {
                report_passing_feeling();
            }
            break;
        case POTION_RAISE_LEVEL:
            message(text_more_skillful);
            raise_experience_level();
            break;
        case POTION_EXTRA_HEALING:
            heal_player(true);
            end_timer_early(TIMER_BLINDNESS);
            end_timer_early(TIMER_HALLUCINATION);
            message(text_feel_much_better);
            break;
        case POTION_HASTE_SELF:
            haste_player();
            break;
        case POTION_RESTORE_STRENGTH:
            // ide jön: a viselt add strength gyűrűk modja előtte lejön, utána vissza (5.6)
            if (game.player.strength < game.max_strength) {
                game.player.strength = game.max_strength;
            }
            message(text_feel_warm);
            break;
        case POTION_BLINDNESS:
            // nincs rajzolás: a már kirajzolt jelek, a szörnyeké is, a helyükön maradnak
            extend_timer(TIMER_BLINDNESS, BLINDNESS_DURATION);
            message(choose_hallucinated_text(text_cloak_of_darkness, text_everything_dark));
            break;
        case POTION_LEVITATION:
            extend_timer(TIMER_LEVITATION, LEVITATION_DURATION);
            message(choose_hallucinated_text(text_start_to_float, text_floating_wow));
            break;
    }
}

// a megivott bájital azonosítása (8.2): a see invisible, a monster detection és a restore strength nem azonosítódik, a confusion csak
// akkor, ha a játékos nem hallucinál; a magic detectiont a hatása azonosítja, ha mutatott valamit
static void identify_drunk_potion(uint8_t which)
{
    switch (which) {
        case POTION_SEE_INVISIBLE:
        case POTION_MONSTER_DETECTION:
        case POTION_MAGIC_DETECTION:
        case POTION_RESTORE_STRENGTH:
            return;
        case POTION_CONFUSION:
            // a hatása a hallucinációt nem érinti, így ez az ivás előtti állapot
            if (game.timers[TIMER_HALLUCINATION] > 0) return;
            break;
    }
    identify_item_type(ITEM_TYPE_POTION, which);
}

void quaff_potion(uint8_t index)
{
    const struct Item *item = get_item(index);
    if (item->type != ITEM_TYPE_POTION) {
        message(text_undrinkable);
        return;
    }

    // az altípus a darab elfogyása előtt: az utolsó darab rekordja felszabadul, ezért a kérdés is a típusé
    uint8_t which = item->which;
    use_up_pack_item(index);
    apply_potion_effect(which);
    identify_drunk_potion(which);
    ask_type_name(ITEM_TYPE_POTION, which);
}

#pragma optimize(pop)

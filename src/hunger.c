#include "hunger.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "combat.h"
#include "game.h"
#include "items.h"
#include "message.h"
#include "num.h"
#include "pack.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "timers.h"

#ifdef DEVMODE
    #include "platform/code_under_kernal.h"
#endif

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

// a gyűrűk étele körönként, az altípusuk sorrendjében (8.6); a negatív érték -n: 1 / n eséllyel egy egység
static const int8_t ring_food_uses[RING_SUBTYPE_COUNT] = {
     1,     // protection
     1,     // add strength
     1,     // sustain strength
    -3,     // searching
    -5,     // see invisible
     0,     // adornment
     0,     // aggravate monster
    -3,     // dexterity
    -3,     // increase damage
     2,     // regeneration
    -2,     // slow digestion: a kapott egység nem fogy, hanem visszajön
     0,     // teleportation
     1,     // stealth
     1,     // maintain armor
};

// a hand kézen lévő gyűrű étele ebben a körben (ring_eat); üres kéznél 0
static int8_t calculate_ring_food_use(uint8_t hand)
{
    uint8_t index = game.worn_rings[hand];
    if (index == NO_ITEM) return 0;

    uint8_t which = get_item(index)->which;
    int8_t use = ring_food_uses[which];
    if (use < 0) {
        use = rnd(-use) == 0 ? 1 : 0;
    }
    return which == RING_SLOW_DIGESTION ? -use : use;
}

// az éhség okozta ájulás; csak cselekvőképes játékosnál, így a számláló 0-ról indul
static void faint_from_hunger(void)
{
    // a cselekvésképtelen játékost a szörnyek +4-gyel találják (J1)
    game.turns_unable_to_act = rnd(FAINT_TURNS_RANGE) + FAINT_TURNS_MIN;
    game.hunger_state = HUNGER_STATE_FAINT;
    message(choose_hallucinated_text(text_faint_from_hunger, text_munchies_overpower));
}

void digest_food(void)
{
    uint8_t old_state = game.hunger_state;

    if (game.food_left <= 0) {
        bool is_starving = game.food_left < -STARVATION_TIME;
        game.food_left--;
        if (is_starving) {
            kill_player(DEATH_CAUSE_STARVATION);
            return;
        }
        if (game.turns_unable_to_act == 0 && rnd(FAINT_CHANCE_DIVISOR) == 0) {
            faint_from_hunger();
        }
    } else {
        int16_t food_before = game.food_left;
        // egy egység, a gyűrűké mellé, az amulett egyet visszaad; a slow digestion gyűrűvel és az amulettel a fogyás negatív is lehet,
        // ezért kell a felső határ (J47)
        int8_t food_use = calculate_ring_food_use(HAND_LEFT) + calculate_ring_food_use(HAND_RIGHT) + 1;
        if (is_carrying_amulet()) {
            food_use--;
        }
        game.food_left -= food_use;
        if (game.food_left > STOMACH_SIZE) {
            game.food_left = STOMACH_SIZE;
        }

        if (food_before >= WEAK_FOOD_LIMIT && game.food_left < WEAK_FOOD_LIMIT) {
            game.hunger_state = HUNGER_STATE_WEAK;
            message(choose_hallucinated_text(text_feeling_weak, text_munchies_interfering));
        } else if (food_before >= HUNGRY_FOOD_LIMIT && game.food_left < HUNGRY_FOOD_LIMIT) {
            game.hunger_state = HUNGER_STATE_HUNGRY;
            message(choose_hallucinated_text(text_getting_hungry, text_getting_munchies));
        }
    }

    // a cselekvőképességhez nem nyúl (J1)
    if (game.hunger_state != old_state) {
        stop_running_and_repeating();
        stop_fight();
    }
}

// a fejlesztői buildben (és a tesztprogramokban) innen a fájl végéig a kód a KERNAL ROM alatt van, mert a fő régióban nem fér el;
// lemezműveletet nem hív
#ifdef DEVMODE
    #pragma code(code_under_kernal)
#endif

void eat_food(uint8_t index)
{
    const struct Item *item = get_item(index);
    if (item->type != ITEM_TYPE_FOOD) {
        message(text_inedible);
        return;
    }

    // az altípus a darab elfogyása előtt: az utolsó darab rekordja felszabadul
    uint8_t which = item->which;
    use_up_pack_item(index);

    if (game.food_left < 0) {
        game.food_left = 0;
    }
    game.food_left += EAT_FOOD_MIN + rnd(EAT_FOOD_RANGE);
    if (game.food_left > STOMACH_SIZE) {
        game.food_left = STOMACH_SIZE;
    }
    game.hunger_state = HUNGER_STATE_OK;

    // a gyümölcs dicsérete, vagy az ételadag íze, a szavával
    const char *text = text_yummy_fruit;
    const char *word = text_fruit_name;
    bool is_awful = false;
    if (which != FOOD_FRUIT) {
        is_awful = rnd(100) > AWFUL_TASTE_LIMIT;
        if (is_awful) {
            text = text_food_tastes_awful;
            word = choose_hallucinated_text(text_yuk, text_bummer);
        } else {
            text = text_food_tasted_good;
            word = choose_hallucinated_text(text_yum, text_oh_wow);
        }
    }
    message_format(text, word, NULL, 0);
    // a rossz íz +1 XP-je; a szintlépés üzenete az íz után
    if (is_awful) {
        game.player.experience = capped_add(game.player.experience, 1);
        update_experience_level();
    }
}

#pragma optimize(pop)

#ifdef DEVMODE
    #pragma code(code)
#endif

#include "hunger.h"

#include <stdbool.h>
#include <stdint.h>

#include "combat.h"
#include "game.h"
#include "message.h"
#include "player.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "timers.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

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
        // ide jön: a gyűrűk és az amulett hatása a fogyásra (8.6); ezektől a fogyás negatív is lehet, ezért kell a felső határ (J47)
        game.food_left--;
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

#pragma optimize(pop)

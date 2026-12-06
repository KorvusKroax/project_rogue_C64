#include "player.h"

#include <stddef.h>
#include <string.h>

#include "platform/key.h"
#include "platform/screen.h"
#include "equipment.h"
#include "hunger.h"
#include "items.h"
#include "message.h"
#include "num.h"
#include "rng.h"
#include "state.h"
#include "texts.h"

#ifdef DEVMODE
    #include "platform/code_under_kernal.h"
#endif

const uint32_t experience_thresholds[EXPERIENCE_THRESHOLD_COUNT] = {
    10, 20, 40, 80, 160, 320, 640, 1300, 2600, 5200, 13000, 26000,
    50000, 100000, 200000, 400000, 800000, 2000000, 4000000, 8000000
};

#define NO_DEATH_CAUSE  0xff                    // a játékos él; se nem szörnybetű, se nem DEATH_CAUSE_ kód
#define QUIT_LINE_ROW   (SCREEN_HEIGHT - 2)

// a halál oka; halott játékossal nincs parancsolvasás, így mentés sem, ezért nem a játékállapotban van
static uint8_t death_cause;
static bool has_won;
static bool has_quit;
#ifdef HAS_SAVE_AND_RESTORE
    static bool has_saved;
#endif

void init_player(void)
{
    death_cause = NO_DEATH_CAUSE;
    has_won = false;
    has_quit = false;
    #ifdef HAS_SAVE_AND_RESTORE
        has_saved = false;
    #endif
    game.player.strength = INITIAL_STRENGTH;
    game.max_strength = INITIAL_STRENGTH;
    game.player.hit_points = INITIAL_HIT_POINTS;
    game.player.max_hit_points = INITIAL_HIT_POINTS;
    game.player.experience_level = 1;
    game.player.experience = 0;
    game.food_left = HUNGERTIME;
    game.hunger_state = HUNGER_STATE_OK;
    game.quiet_turns = 0;
    game.turns_unable_to_act = 0;
    game.flytrap_grip = 0;
    game.bear_trap_turns = 0;
    game.can_confuse_monster = false;
    memset(game.timers, 0, sizeof(game.timers));
    game.gold = 0;
}

void kill_player(uint8_t cause)
{
    death_cause = cause;
}

bool is_player_dead(void)
{
    return death_cause != NO_DEATH_CAUSE;
}

uint8_t get_death_cause(void)
{
    return death_cause;
}

void win_game(void)
{
    has_won = true;
}

bool has_player_won(void)
{
    return has_won;
}

bool has_player_quit(void)
{
    return has_quit;
}

#ifdef HAS_SAVE_AND_RESTORE
    void end_game_after_save(void)
    {
        has_saved = true;
    }

    bool has_player_saved(void)
    {
        return has_saved;
    }
#endif

bool has_game_ended_by_command(void)
{
    #ifdef HAS_SAVE_AND_RESTORE
        return has_won || has_quit || has_saved;
    #else
        return has_won || has_quit;
    #endif
}

// a fejlesztői buildben (és a tesztprogramokban) a kilépés kérdése és sora a KERNAL ROM alatt van, mert a fő régióban nem fér el;
// lemezműveletet egyik sem hív
#ifdef DEVMODE
    #pragma code(code_under_kernal)
#endif

void ask_to_quit(void)
{
    message_prompt(text_really_quit);
    if (wait_for_key_and_clear_message() == 'y') {
        has_quit = true;
    }
}

void show_quit_line(void)
{
    char gold_text[FORMAT_BUFFER_SIZE];
    gold_text[format_int(gold_text, game.gold, 0)] = 0;
    screen_clear();
    set_screen_cursor(0, QUIT_LINE_ROW);
    put_text(prepare_message_text(text_you_quit_with, gold_text, NULL, 0, false));
}

#ifdef DEVMODE
    #pragma code(code)
#endif

// a tized bitenkénti maradékos osztással, mert a 32 bites osztás könyvtári rutinja (divmod32) 231 bájt volna
uint32_t calculate_gold_after_death(void)
{
    uint32_t tenth = game.gold;                 // az osztandó balra kilép, a hányados bitjei jobbról lépnek be
    uint8_t remainder = 0;                      // mindig 10 alatt, így a léptetés után is elfér
    for (uint8_t bit = 0; bit < 32; bit++) {
        remainder <<= 1;
        if (tenth & 0x80000000) {
            remainder |= 1;
        }
        tenth <<= 1;
        if (remainder >= 10) {
            remainder -= 10;
            tenth |= 1;
        }
    }
    return game.gold - tenth;
}

bool report_floating_off_ground(void)
{
    if (game.timers[TIMER_LEVITATION] == 0) return false;

    message(text_floating_off_ground);
    return true;
}

bool can_player_see_invisible(void)
{
    return game.timers[TIMER_SEE_INVISIBLE] > 0 || is_wearing_ring(RING_SEE_INVISIBLE);
}

int8_t calculate_player_armor(void)
{
    int8_t armor = game.worn_armor == NO_ITEM ? BASE_ARMOR : get_item(game.worn_armor)->properties.armor_class;
    return armor - calculate_ring_bonus(RING_PROTECTION);
}

// az erő növelése vagy csökkentése STRENGTH_MIN és STRENGTH_MAX között (add_str)
static uint8_t add_strength(uint8_t strength, int8_t amount)
{
    int16_t result = (int16_t)strength + amount;
    if (result < STRENGTH_MIN) return STRENGTH_MIN;
    if (result > STRENGTH_MAX) return STRENGTH_MAX;
    return result;
}

uint8_t calculate_player_strength(void)
{
    return add_strength(game.player.strength, calculate_ring_bonus(RING_ADD_STRENGTH));
}

void change_strength(int8_t amount)
{
    game.player.strength = add_strength(game.player.strength, amount);
    if (game.player.strength > game.max_strength) {
        game.max_strength = game.player.strength;
    }
}

void regenerate_hit_points(void)
{
    uint8_t level = game.player.experience_level;
    int16_t hit_points = game.player.hit_points;

    game.quiet_turns++;
    if (level < FAST_REGENERATION_LEVEL) {
        if (game.quiet_turns + 2 * level > SLOW_REGENERATION_TURNS) {
            hit_points++;
        }
    } else if (game.quiet_turns >= FAST_REGENERATION_TURNS) {
        hit_points += rnd(level - FAST_REGENERATION_LEVEL + 1) + 1;
    }
    hit_points += count_worn_rings(RING_REGENERATION);

    if (hit_points == game.player.hit_points) return;

    if (hit_points > game.player.max_hit_points) {
        hit_points = game.player.max_hit_points;
    }
    game.player.hit_points = hit_points;
    game.quiet_turns = 0;
}

void update_experience_level(void)
{
    // a küszöbök növekvők, így az első el nem értnél meg lehet állni
    uint8_t level = 1;
    while (level < EXPERIENCE_LEVEL_MAX && game.player.experience >= experience_thresholds[level - 1]) {
        level++;
    }
    if (level <= game.player.experience_level) return;

    int16_t hit_point_gain = ROLL(level - game.player.experience_level, LEVEL_UP_HIT_DIE_SIDES);
    game.player.max_hit_points += hit_point_gain;
    game.player.hit_points += hit_point_gain;
    game.player.experience_level = level;
    message_format(text_welcome_to_level, NULL, NULL, level);
}

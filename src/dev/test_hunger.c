#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../combat.h"
#include "../game.h"
#include "../hunger.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../texts.h"

#define HUNGER_TEST_SEED           1            // rögzített mag: a dobássorozat minden futásban ugyanaz
#define HUNGER_TEST_HALLUCINATION  10           // a hallucináció időzítője a próbákban
#define HUNGER_TEST_DETECTION      10           // a szörnyérzékelés időzítője: az f-harc célpontját így nem kell látni
#define HUNGER_TEST_FAINT_TURNS    1000         // ennyi kör 0 étellel: az ájulások aránya 1 / FAINT_CHANCE_DIVISOR körüli
#define HUNGER_TEST_FAINT_TRIES    100          // ennyi körön belül a hallucinált ájulás is előfordul (rögzített maggal)
#define HUNGER_TEST_RING_TURNS     500          // ennyi kör a gyűrűk fogyásához: a teli gyomorból két +1-es gyűrűvel is 0 fölött marad

// az f-harc jelenete: a játékos és jobbra mellette a szörny, ugyanannak a folyosórendszernek a mezőin
#define HUNGER_PLAYER_X        10
#define HUNGER_PLAYER_Y        (MAP_TOP_ROW + 2)
#define HUNGER_MONSTER_X       (HUNGER_PLAYER_X + 1)
#define HUNGER_PASSAGE_NUMBER  1
// troll: a legkisebb HP-ja is több, mint a fegyver nélküli játékos legnagyobb sebzése, így az első ütés nem öli meg
#define HUNGER_TEST_MONSTER    'T'

// a próbák előtt: a kezdőértékű játékos az 1. mélységen, időzítők, szörnyek, tárgyak, futás és f-harc nélkül; a térkép üres, az üzenetsáv
// is; a mag rögzített
static void put_hunger_scene(void)
{
    stop_running_and_repeating();
    stop_fight();
    clear_map();
    clear_monsters();
    clear_item_table();
    game.dungeon_level = 1;
    init_player();
    game.seed = HUNGER_TEST_SEED;
    message_clear();
}

// a próbák után: a játékos kezdőértékekkel (él), nincs futás, f-harc, szörny és tárgy, a térkép és az üzenetsáv üres
static void clear_hunger_scene(void)
{
    stop_running_and_repeating();
    stop_fight();
    clear_monsters();
    clear_item_table();
    clear_map();
    init_player();
    message_clear();
}

// egy kör étele food_left-tel indulva; igaz, ha utána az étel after, az éhség-állapot state, és az üzenetsáv a text (NULL: üres)
static bool is_digestion(int16_t food_left, int16_t after, uint8_t state, const char *text)
{
    message_clear();
    game.food_left = food_left;
    digest_food();
    bool is_text_ok = text == NULL ? is_message_bar_empty() : is_message_bar_text(text);
    return game.food_left == after && game.hunger_state == state && is_text_ok;
}

int test_hunger_new_game(uint16_t i)
{
    game.food_left = -1;
    game.hunger_state = HUNGER_STATE_FAINT;
    init_player();
    return game.food_left == HUNGERTIME && game.hunger_state == HUNGER_STATE_OK;
}

int test_hunger_limits(uint16_t i)
{
    put_hunger_scene();
    bool ok =
        is_digestion(HUNGRY_FOOD_LIMIT + 1, HUNGRY_FOOD_LIMIT, HUNGER_STATE_OK, NULL) &&
        is_digestion(HUNGRY_FOOD_LIMIT, HUNGRY_FOOD_LIMIT - 1, HUNGER_STATE_HUNGRY, "You are starting to get hungry.") &&
        is_digestion(HUNGRY_FOOD_LIMIT - 1, HUNGRY_FOOD_LIMIT - 2, HUNGER_STATE_HUNGRY, NULL) &&
        is_digestion(WEAK_FOOD_LIMIT + 1, WEAK_FOOD_LIMIT, HUNGER_STATE_HUNGRY, NULL) &&
        is_digestion(WEAK_FOOD_LIMIT, WEAK_FOOD_LIMIT - 1, HUNGER_STATE_WEAK, "You are starting to feel weak.") &&
        is_digestion(1, 0, HUNGER_STATE_WEAK, NULL);
    // az éhség nem teszi cselekvésképtelenné a játékost: a szörnyek nem kapnak +4-et (J1)
    ok = ok && game.turns_unable_to_act == 0;

    game.timers[TIMER_HALLUCINATION] = HUNGER_TEST_HALLUCINATION;
    game.hunger_state = HUNGER_STATE_OK;
    ok = ok &&
        is_digestion(HUNGRY_FOOD_LIMIT, HUNGRY_FOOD_LIMIT - 1, HUNGER_STATE_HUNGRY, "You are getting the munchies.") &&
        is_digestion(WEAK_FOOD_LIMIT, WEAK_FOOD_LIMIT - 1, HUNGER_STATE_WEAK, "The munchies are interfering with your motor capabilities.");

    clear_hunger_scene();
    return ok;
}

int test_hunger_stomach(uint16_t i)
{
    put_hunger_scene();
    bool ok =
        is_digestion(STOMACH_SIZE + 10, STOMACH_SIZE, HUNGER_STATE_OK, NULL) &&
        is_digestion(STOMACH_SIZE, STOMACH_SIZE - 1, HUNGER_STATE_OK, NULL);
    clear_hunger_scene();
    return ok;
}

// HUNGER_TEST_RING_TURNS kör a teli gyomorból; az elfogyott étel (a negatív fogyás a felső határ miatt nem látszik)
static int16_t digest_food_from_full_stomach(void)
{
    game.food_left = STOMACH_SIZE;
    for (uint16_t turn = 0; turn < HUNGER_TEST_RING_TURNS; turn++) {
        digest_food();
    }
    return STOMACH_SIZE - game.food_left;
}

// a value a várt érték negyedével térhet el
static bool is_close_to_expected(int16_t value, int16_t expected)
{
    return value >= expected - expected / 4 && value <= expected + expected / 4;
}

static void put_test_amulet(void)
{
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
}

int test_hunger_rings(uint16_t i)
{
    put_hunger_scene();
    // a gyűrű modja nem számít
    put_test_ring(HAND_LEFT, RING_PROTECTION, RING_MODIFIER_MAX);
    put_test_ring(HAND_RIGHT, RING_STEALTH, 0);
    bool ok = digest_food_from_full_stomach() == 3 * HUNGER_TEST_RING_TURNS;
    put_test_amulet();
    ok = ok && digest_food_from_full_stomach() == 2 * HUNGER_TEST_RING_TURNS;

    clear_item_table();
    put_test_amulet();
    ok = ok && digest_food_from_full_stomach() == 0;
    put_test_ring(HAND_LEFT, RING_TELEPORTATION, 0);
    ok = ok && digest_food_from_full_stomach() == 0;

    // a see invisible gyűrű 1 / 5 eséllyel egy egységet fogyaszt
    clear_item_table();
    put_test_ring(HAND_LEFT, RING_SEE_INVISIBLE, 0);
    ok = ok && is_close_to_expected(digest_food_from_full_stomach() - HUNGER_TEST_RING_TURNS, HUNGER_TEST_RING_TURNS / 5);

    // a slow digestion gyűrű 1 / 2 eséllyel egy egységet visszaad
    clear_item_table();
    put_test_ring(HAND_LEFT, RING_SLOW_DIGESTION, 0);
    ok = ok && is_close_to_expected(digest_food_from_full_stomach(), HUNGER_TEST_RING_TURNS / 2);

    // két slow digestion gyűrűvel és az amulettel az étel nő, de legfeljebb STOMACH_SIZE (J47)
    put_test_ring(HAND_RIGHT, RING_SLOW_DIGESTION, 0);
    put_test_amulet();
    game.food_left = STOMACH_SIZE - HUNGER_TEST_RING_TURNS / 5;
    for (uint16_t turn = 0; turn < HUNGER_TEST_RING_TURNS; turn++) {
        digest_food();
        ok = ok && game.food_left <= STOMACH_SIZE;
    }
    ok = ok && game.food_left == STOMACH_SIZE;

    // 0-nál a gyűrűktől és az amulettől függetlenül egy egység fogy; ájultan, hogy ájulás se jöjjön
    game.turns_unable_to_act = 1;
    ok = ok && is_digestion(0, -1, game.hunger_state, NULL);

    clear_hunger_scene();
    return ok;
}

static void put_hunger_tile(uint8_t x, uint8_t y)
{
    set_map_character(x, y, CHAR_PASSAGE);
    add_map_flags(x, y, TILE_PASSAGE | HUNGER_PASSAGE_NUMBER);
}

int test_hunger_interrupt(uint16_t i)
{
    put_hunger_scene();
    put_hunger_tile(HUNGER_PLAYER_X, HUNGER_PLAYER_Y);
    put_hunger_tile(HUNGER_MONSTER_X, HUNGER_PLAYER_Y);
    game.player.x = HUNGER_PLAYER_X;
    game.player.y = HUNGER_PLAYER_Y;
    game.player.room = get_room_at(HUNGER_PLAYER_X, HUNGER_PLAYER_Y);
    struct Monster *monster = get_monster(create_monster(HUNGER_TEST_MONSTER, HUNGER_MONSTER_X, HUNGER_PLAYER_Y));
    game.timers[TIMER_MONSTER_DETECTION] = HUNGER_TEST_DETECTION;

    // a futás és az f-harc egyszerre fut, így mindkettő megszakítása látszik
    bool ok = start_fight(1, 0, false) && is_fighting();
    start_running(-1, 0, false);
    ok = ok &&
        is_digestion(HUNGRY_FOOD_LIMIT + 1, HUNGRY_FOOD_LIMIT, HUNGER_STATE_OK, NULL) &&
        is_running() && is_fighting();
    ok = ok &&
        is_digestion(HUNGRY_FOOD_LIMIT, HUNGRY_FOOD_LIMIT - 1, HUNGER_STATE_HUNGRY, "You are starting to get hungry.") &&
        !is_running() && !is_fighting() && !(monster->flags & MONSTER_TARGET);

    clear_hunger_scene();
    return ok;
}

int test_hunger_faint(uint16_t i)
{
    put_hunger_scene();
    game.hunger_state = HUNGER_STATE_WEAK;
    start_running(1, 0, false);

    bool ok = true;
    uint16_t faint_count = 0;
    for (uint16_t turn = 0; turn < HUNGER_TEST_FAINT_TURNS; turn++) {
        bool was_faint_state = game.hunger_state == HUNGER_STATE_FAINT;
        message_clear();
        game.food_left = 0;
        digest_food();
        ok = ok && game.food_left == -1;
        if (game.turns_unable_to_act == 0) {
            ok = ok && is_message_bar_empty() && is_running();
            continue;
        }

        faint_count++;
        ok = ok && game.turns_unable_to_act >= FAINT_TURNS_MIN && game.turns_unable_to_act < FAINT_TURNS_MIN + FAINT_TURNS_RANGE &&
            game.hunger_state == HUNGER_STATE_FAINT && is_message_bar_text("You feel too weak from lack of food. You faint.");
        // csak az első ájulás állapotváltás, csak az szakítja meg a futást
        ok = ok && is_running() == was_faint_state;
        // ájultan nem ájul el újra: a számláló nem változik, és nincs üzenet
        uint8_t turns_unable_to_act = game.turns_unable_to_act;
        message_clear();
        digest_food();
        ok = ok && game.turns_unable_to_act == turns_unable_to_act && is_message_bar_empty();

        game.turns_unable_to_act = 0;
        start_running(1, 0, false);
    }
    // a várt arány a negyedével tévedhet
    uint16_t expected = HUNGER_TEST_FAINT_TURNS / FAINT_CHANCE_DIVISOR;
    ok = ok && faint_count >= expected - expected / 4 && faint_count <= expected + expected / 4;

    game.timers[TIMER_HALLUCINATION] = HUNGER_TEST_HALLUCINATION;
    uint8_t tries = 0;
    while (game.turns_unable_to_act == 0 && tries < HUNGER_TEST_FAINT_TRIES) {
        message_clear();
        game.food_left = 0;
        digest_food();
        tries++;
    }
    ok = ok && game.turns_unable_to_act > 0 && is_message_bar_text("The munchies overpower your motor capabilities. You freak out.");

    clear_hunger_scene();
    return ok;
}

int test_starvation(uint16_t i)
{
    put_hunger_scene();
    game.seed = HUNGER_TEST_SEED + i;
    game.hunger_state = HUNGER_STATE_FAINT;
    game.food_left = -STARVATION_TIME;
    digest_food();
    bool ok = !is_player_dead() && game.food_left == -STARVATION_TIME - 1;

    // a halál után nincs ájulás
    game.turns_unable_to_act = 0;
    message_clear();
    digest_food();
    ok = ok && is_player_dead() && get_death_cause() == DEATH_CAUSE_STARVATION && game.turns_unable_to_act == 0 &&
        is_message_bar_empty();

    clear_hunger_scene();
    return ok;
}

int test_hunger_turn(uint16_t i)
{
    put_hunger_scene();
    game.food_left = HUNGRY_FOOD_LIMIT;
    waste_time();
    bool ok = game.food_left == HUNGRY_FOOD_LIMIT - 1 && game.hunger_state == HUNGER_STATE_HUNGRY;

    // az éhhalállal a kör véget ér: az időzítő már nem lép, és nem jön a lejárat üzenete
    game.food_left = -STARVATION_TIME - 1;
    game.timers[TIMER_CONFUSION] = 1;
    message_clear();
    waste_time();
    ok = ok && is_player_dead() && game.timers[TIMER_CONFUSION] == 1 && is_message_bar_empty();

    clear_hunger_scene();
    return ok;
}

#define EAT_TEST_STACK_COUNT  3                 // a kézben tartott ételköteg darabszáma
#define EAT_TEST_TRIES        100               // ennyi ételadagon belül a rossz és a jó íz is előfordul (rögzített maggal)

static uint8_t add_food_to_pack(uint8_t which)
{
    return add_item_to_pack(create_item(ITEM_TYPE_FOOD, which));
}

int test_eat_item(uint16_t i)
{
    put_hunger_scene();
    uint8_t potion = add_item_to_pack(create_item(ITEM_TYPE_POTION, POTION_RESTORE_STRENGTH));

    // a `*` lista csak az ételeket mutatja
    bool ok = !show_pack_list(PACK_FILTER_FOOD) && does_message_bar_start_with("You don't have anything appropriate.");

    // a nem étel a csomagban marad, és az étel sem változik
    game.food_left = HUNGRY_FOOD_LIMIT;
    game.hunger_state = HUNGER_STATE_HUNGRY;
    message_clear();
    eat_food(potion);
    ok = ok && is_message_bar_text("Ugh, you would get ill if you ate that.") && is_item_in_pack(potion) && get_item(potion)->count == 1;
    ok = ok && game.food_left == HUNGRY_FOOD_LIMIT && game.hunger_state == HUNGER_STATE_HUNGRY;

    uint8_t food = NO_ITEM;
    for (uint8_t count = 0; count < EAT_TEST_STACK_COUNT; count++) {
        food = add_food_to_pack(FOOD_RATION);
    }
    message_clear();
    ok = ok && show_pack_list(PACK_FILTER_FOOD) && does_message_bar_start_with("b) ");

    // a kötegből egy darab fogy, és a kéz akkor is kiürül, ha a kötegből marad
    game.wielded_item = food;
    uint8_t item_count = game.item_count;
    eat_food(food);
    ok = ok && is_item_in_pack(food) && get_item(food)->count == EAT_TEST_STACK_COUNT - 1 && game.wielded_item == NO_ITEM;
    ok = ok && game.item_count == item_count;

    // az utolsó darab után a tárgy kikerül a csomagból, és a rekordja felszabadul; a kézben tartott utolsó darab után is üres a kéz
    game.wielded_item = food;
    for (uint8_t count = 1; count < EAT_TEST_STACK_COUNT; count++) {
        eat_food(food);
    }
    ok = ok && !is_item_in_pack(food) && game.item_count == item_count - 1 && game.wielded_item == NO_ITEM;

    clear_hunger_scene();
    return ok;
}

int test_eat_food(uint16_t i)
{
    put_hunger_scene();
    game.seed = HUNGER_TEST_SEED + i;

    // 0 alól 0-ról indul
    game.food_left = -STARVATION_TIME;
    game.hunger_state = HUNGER_STATE_FAINT;
    eat_food(add_food_to_pack(FOOD_RATION));
    bool ok = game.food_left >= EAT_FOOD_MIN && game.food_left < EAT_FOOD_MIN + EAT_FOOD_RANGE && game.hunger_state == HUNGER_STATE_OK;

    // 0 fölül hozzáadódik
    game.food_left = WEAK_FOOD_LIMIT;
    game.hunger_state = HUNGER_STATE_WEAK;
    eat_food(add_food_to_pack(FOOD_FRUIT));
    ok = ok && game.food_left >= WEAK_FOOD_LIMIT + EAT_FOOD_MIN && game.food_left < WEAK_FOOD_LIMIT + EAT_FOOD_MIN + EAT_FOOD_RANGE;
    ok = ok && game.hunger_state == HUNGER_STATE_OK;

    // legfeljebb STOMACH_SIZE
    game.food_left = STOMACH_SIZE - EAT_FOOD_MIN + 1;
    game.hunger_state = HUNGER_STATE_HUNGRY;
    eat_food(add_food_to_pack(FOOD_RATION));
    ok = ok && game.food_left == STOMACH_SIZE && game.hunger_state == HUNGER_STATE_OK;

    clear_hunger_scene();
    return ok;
}

// ételadagok 0 XP-vel, amíg a rossz és a jó íz is előfordul; igaz, ha mindkettő előfordult, és mindig az awful vagy a good szöveg jött,
// a rossz íz +1 XP-vel, a jó XP nélkül
static bool are_food_tastes(const char *awful, const char *good)
{
    bool is_awful_seen = false;
    bool is_good_seen = false;
    bool ok = true;
    uint8_t tries = 0;
    while (!(is_awful_seen && is_good_seen) && tries < EAT_TEST_TRIES) {
        game.player.experience = 0;
        message_clear();
        eat_food(add_food_to_pack(FOOD_RATION));
        if (is_message_bar_text(awful)) {
            is_awful_seen = true;
            ok = ok && game.player.experience == 1;
        } else {
            is_good_seen = true;
            ok = ok && is_message_bar_text(good) && game.player.experience == 0;
        }
        tries++;
    }
    return ok && is_awful_seen && is_good_seen;
}

int test_eat_taste(uint16_t i)
{
    put_hunger_scene();

    // a gyümölcs dicsérete XP nélkül, hallucinálva is ugyanaz
    message_clear();
    eat_food(add_food_to_pack(FOOD_FRUIT));
    bool ok = is_message_bar_text("My, that was a yummy slime-mold.") && game.player.experience == 0;
    ok = ok && are_food_tastes("Yuk, this food tastes awful.", "Yum, that tasted good.");

    game.timers[TIMER_HALLUCINATION] = HUNGER_TEST_HALLUCINATION;
    message_clear();
    eat_food(add_food_to_pack(FOOD_FRUIT));
    ok = ok && is_message_bar_text("My, that was a yummy slime-mold.") && game.player.experience == 0;
    ok = ok && are_food_tastes("Bummer, this food tastes awful.", "Oh, wow, that tasted good.");
    game.timers[TIMER_HALLUCINATION] = 0;

    // a rossz íz XP-je szintet léptethet, az üzenete az íz után
    uint8_t tries = 0;
    do {
        game.player.experience = experience_thresholds[0] - 1;
        message_clear();
        eat_food(add_food_to_pack(FOOD_RATION));
        tries++;
    } while (game.player.experience_level == 1 && tries < EAT_TEST_TRIES);
    ok = ok && game.player.experience_level == 2 && is_message_bar_text("Yuk, this food tastes awful. Welcome to level 2.");

    clear_hunger_scene();
    return ok;
}

#define REGENERATION_TEST_HIT_POINTS   200      // a max. HP a regeneráció próbáiban: a gyógyulás nem éri el
#define REGENERATION_TEST_CYCLES       30       // ennyi gyógyulás a gyors és a gyűrűs regeneráció próbáiban
#define REGENERATION_TEST_LEVEL        10       // a gyors regeneráció szintje: egy gyógyulás 1..3 HP
#define REGENERATION_TEST_QUIET_TURNS  10       // a csendes körök száma a nullázás próbái előtt

// a regeneráció próbái előtt: a játékos level szinten, 1 HP-val, csendes körök nélkül
static void put_regeneration_scene(uint8_t level)
{
    put_hunger_scene();
    game.player.experience_level = level;
    game.player.max_hit_points = REGENERATION_TEST_HIT_POINTS;
    game.player.hit_points = 1;
}

// turns − 1 regeneráció HP nélkül, közben a csendes körök száma körönként nő; a turns-adikban gyógyul (a gyógyulást nem nézi)
static bool is_quiet_until_healing(uint8_t turns)
{
    int16_t hit_points = game.player.hit_points;
    bool ok = true;
    for (uint8_t turn = 1; turn < turns; turn++) {
        regenerate_hit_points();
        ok = ok && game.player.hit_points == hit_points && game.quiet_turns == turn;
    }
    regenerate_hit_points();
    return ok && game.quiet_turns == 0;
}

// a lassú regeneráció a level szinten: 21 − 2 · level körönként 1 HP, kétszer egymás után
static bool is_slow_regeneration(uint8_t level)
{
    put_regeneration_scene(level);
    uint8_t turns = SLOW_REGENERATION_TURNS + 1 - 2 * level;
    bool ok = is_quiet_until_healing(turns) && game.player.hit_points == 2;
    return ok && is_quiet_until_healing(turns) && game.player.hit_points == 3;
}

int test_regeneration_slow(uint16_t i)
{
    bool ok = is_slow_regeneration(1) && is_slow_regeneration(FAST_REGENERATION_LEVEL - 1);

    // teli HP-nál a HP nem nő, de a gyógyulás körében a csendes körök száma ugyanúgy 0 lesz
    put_regeneration_scene(1);
    game.player.hit_points = REGENERATION_TEST_HIT_POINTS;
    ok = ok && is_quiet_until_healing(SLOW_REGENERATION_TURNS - 1) && game.player.hit_points == REGENERATION_TEST_HIT_POINTS;

    clear_hunger_scene();
    return ok;
}

int test_regeneration_fast(uint16_t i)
{
    put_regeneration_scene(REGENERATION_TEST_LEVEL);
    uint8_t max_gain = REGENERATION_TEST_LEVEL - FAST_REGENERATION_LEVEL + 1;
    bool is_min_seen = false;
    bool is_max_seen = false;
    bool ok = true;
    for (uint8_t cycle = 0; cycle < REGENERATION_TEST_CYCLES; cycle++) {
        int16_t hit_points = game.player.hit_points;
        ok = ok && is_quiet_until_healing(FAST_REGENERATION_TURNS);
        int16_t gain = game.player.hit_points - hit_points;
        ok = ok && gain >= 1 && gain <= max_gain;
        is_min_seen = is_min_seen || gain == 1;
        is_max_seen = is_max_seen || gain == max_gain;
    }
    ok = ok && is_min_seen && is_max_seen;

    // a legalacsonyabb gyors szinten egy gyógyulás mindig 1 HP
    put_regeneration_scene(FAST_REGENERATION_LEVEL);
    ok = ok && is_quiet_until_healing(FAST_REGENERATION_TURNS) && game.player.hit_points == 2;
    ok = ok && is_quiet_until_healing(FAST_REGENERATION_TURNS) && game.player.hit_points == 3;

    clear_hunger_scene();
    return ok;
}

int test_regeneration_rings(uint16_t i)
{
    // egy gyűrűvel minden körben pontosan 1 HP: a csendes körök száma mindig 0, így az alap-regeneráció elmarad
    put_regeneration_scene(1);
    put_test_ring(HAND_LEFT, RING_REGENERATION, 0);
    bool ok = true;
    for (uint8_t turn = 1; turn <= REGENERATION_TEST_CYCLES; turn++) {
        regenerate_hit_points();
        ok = ok && game.player.hit_points == 1 + turn && game.quiet_turns == 0;
    }

    // két gyűrűvel 2 HP, legfeljebb a max. HP-ig
    put_test_ring(HAND_RIGHT, RING_REGENERATION, 0);
    int16_t hit_points = game.player.hit_points;
    regenerate_hit_points();
    ok = ok && game.player.hit_points == hit_points + 2;
    game.player.hit_points = REGENERATION_TEST_HIT_POINTS - 1;
    regenerate_hit_points();
    ok = ok && game.player.hit_points == REGENERATION_TEST_HIT_POINTS && game.quiet_turns == 0;
    regenerate_hit_points();
    ok = ok && game.player.hit_points == REGENERATION_TEST_HIT_POINTS;

    clear_hunger_scene();
    return ok;
}

int test_regeneration_reset(uint16_t i)
{
    // új játéknál 0
    put_regeneration_scene(1);
    game.quiet_turns = REGENERATION_TEST_QUIET_TURNS;
    init_player();
    bool ok = game.quiet_turns == 0;

    // a szörny és a játékos támadása nullázza; a teli HP-t a troll egy támadása nem viszi el
    put_regeneration_scene(1);
    game.player.hit_points = REGENERATION_TEST_HIT_POINTS;
    struct Monster *monster = get_monster(create_monster(HUNGER_TEST_MONSTER, HUNGER_MONSTER_X, HUNGER_PLAYER_Y));
    game.quiet_turns = REGENERATION_TEST_QUIET_TURNS;
    attack_player(monster);
    ok = ok && game.quiet_turns == 0;
    game.quiet_turns = REGENERATION_TEST_QUIET_TURNS;
    attack_monster(monster, NULL);
    ok = ok && game.quiet_turns == 0;

    // az üres kör (waste_time) is regenerál: 1. szinten a következő kör gyógyít
    clear_monsters();
    game.player.hit_points = 1;
    game.quiet_turns = SLOW_REGENERATION_TURNS - 2;
    waste_time();
    ok = ok && game.player.hit_points == 2 && game.quiet_turns == 0;

    clear_hunger_scene();
    return ok;
}

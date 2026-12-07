#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/charset.h"
#include "../platform/key.h"
#include "../combat.h"
#include "../equipment.h"
#include "../game.h"
#include "../hunger.h"
#include "../items.h"
#include "../level.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../texts.h"
#include "../view.h"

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
// is; a vándorló időzítője újraindul, így az üres körök próbáiban nem jön vándorló; a mag rögzített
static void put_hunger_scene(void)
{
    stop_running_and_repeating();
    stop_fight();
    clear_map();
    clear_monsters();
    clear_item_table();
    game.dungeon_level = 1;
    init_player();
    start_wandering_monster_timer();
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

// az f-harc jelenete (put_hunger_scene után): a játékos és jobbra mellette a troll; szörnyérzékeléssel, így a troll célpont lehet
static struct Monster *put_hunger_fight_scene(void)
{
    put_hunger_scene();
    put_hunger_tile(HUNGER_PLAYER_X, HUNGER_PLAYER_Y);
    put_hunger_tile(HUNGER_MONSTER_X, HUNGER_PLAYER_Y);
    game.player.x = HUNGER_PLAYER_X;
    game.player.y = HUNGER_PLAYER_Y;
    game.player.room = get_room_at(HUNGER_PLAYER_X, HUNGER_PLAYER_Y);
    game.timers[TIMER_MONSTER_DETECTION] = HUNGER_TEST_DETECTION;
    return get_monster(create_monster(HUNGER_TEST_MONSTER, HUNGER_MONSTER_X, HUNGER_PLAYER_Y));
}

int test_hunger_interrupt(uint16_t i)
{
    struct Monster *monster = put_hunger_fight_scene();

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

#define FLUSH_TEST_KEY          'x'
#define FLUSH_TEST_HIT_POINTS   1000            // ennyi HP-val a troll támadásai nem ölnek, és az f-harc sem áll le

// egy leütés a billentyűpufferben, utána a szörny támadása; igaz, ha a leütés megmaradt; utána a puffer üres
static bool is_key_kept_after_attack(struct Monster *monster)
{
    put_key_into_buffer(FLUSH_TEST_KEY);
    attack_player(monster);
    bool is_kept = read_key() == FLUSH_TEST_KEY;
    flush_key_buffer();
    return is_kept;
}

int test_battle_flush(uint16_t i)
{
    struct Monster *monster = put_hunger_fight_scene();
    game.player.max_hit_points = FLUSH_TEST_HIT_POINTS;
    game.player.hit_points = FLUSH_TEST_HIT_POINTS;
    uint8_t flags = options.flags;

    options.flags &= ~OPTION_FLUSH;
    bool ok = is_key_kept_after_attack(monster);
    options.flags |= OPTION_FLUSH;
    ok = ok && !is_key_kept_after_attack(monster);

    // az f-harcban a támadás után nem
    ok = ok && start_fight(1, 0, false) && is_fighting() && is_key_kept_after_attack(monster) && is_fighting();

    // a megölt célpont után igen
    put_key_into_buffer(FLUSH_TEST_KEY);
    drain_monster(monster, INT16_MAX);
    ok = ok && read_key() == 0 && game.monster_count == 0 && !is_fighting();

    options.flags = flags;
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

    // a gyümölcs neve a fruit opcióé
    char fruit_name[FRUIT_NAME_SIZE];
    strcpy(fruit_name, options.fruit_name);
    strcpy(options.fruit_name, "kiwi");
    message_clear();
    eat_food(add_food_to_pack(FOOD_FRUIT));
    ok = ok && is_message_bar_text("My, that was a yummy kiwi.");
    strcpy(options.fruit_name, fruit_name);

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

// a vándorló próbái: egy világos szoba, a játékos tőle balra egy folyosó-mezőn, így a vándorló mindig a szobában, a játékostól távol jön;
// a helykeresés próbáiban mellette jobbra még két szoba vagy labirintus, egyforma mérettel
#define WANDER_ROOM_X        20
#define WANDER_ROOM_Y        (MAP_TOP_ROW + 2)
#define WANDER_ROOM_WIDTH    10
#define WANDER_ROOM_HEIGHT   7
#define WANDER_ROOM_SPACING  12                 // a szomszédos próbaszobák bal szélének távolsága
#define WANDER_ROOM_COUNT    3                  // a próbaszobák száma: a 0., 1. és 2. szoba

#if WANDER_ROOM_X + (WANDER_ROOM_COUNT - 1) * WANDER_ROOM_SPACING + WANDER_ROOM_WIDTH > MAP_COLUMNS
    #error "a próbaszobák nem férnek el a térképen"
#endif
#if WANDER_ROOM_COUNT > 8 || WANDER_ROOM_COUNT > ROOM_COUNT
    #error "a próbaszobák bitmaszkja egy bájtos, és a szobatáblában is el kell férniük"
#endif

#if (WANDER_ROOM_WIDTH - 2) * (WANDER_ROOM_HEIGHT - 2) < MAX_MONSTERS
    #error "a próbaszobában nem fér el a teli szörnytábla"
#endif
#if HUNGER_PLAYER_X + 1 >= WANDER_ROOM_X
    #error "a játékos a próbaszoba mellett áll: a vándorlót látná"
#endif

// spread(WANDER_TIME) tartománya
#define WANDER_TIMER_MIN  (WANDER_TIME - WANDER_TIME / 20)
#define WANDER_TIMER_MAX  (WANDER_TIMER_MIN + WANDER_TIME / 10 - 1)

#define WANDER_TEST_STARTS        100           // ennyi indításból a tartomány két széle is előfordul
#define WANDER_TEST_TURNS_MAX     400           // ennyi kör (100 dobás) alatt biztosan jön vándorló, ha az időzítő nem fut
#define WANDER_TEST_TURNS         9400          // a gyakoriság próbája: kb. 94 körönként egy vándorló, azaz kb. 100
#define WANDER_TEST_COUNT_MIN     90            // a vándorlók száma ennyi és
#define WANDER_TEST_COUNT_MAX     110           // ennyi között
#define WANDER_TEST_MONSTERS      20            // ennyi vándorló tulajdonságai
#define WANDER_TEST_DEPTH         20            // a második fele ezen a mélységen: a vándorló sorrend nagyobb részéből választ
#define WANDER_TEST_DETECTION     10            // a szörnyérzékelés időzítője a próbában
#define WANDER_TEST_HALLUCINATION 10            // a hallucináció időzítője a próbában

// a vándorló sorrendből kimaradó típusok (6.2)
static const char wander_excluded_types[] = "DFILNX";

// a room_index. próbaszoba a helyén (WANDER_ROOM_SPACING-enként jobbra): passage_number 0-nál világos szoba falakkal és padlóval, különben
// labirintus, minden mezője járat a passage_number folyosórendszerrel (a folyosórendszer rekordja fantom és sötét)
static void put_wander_room(uint8_t room_index, uint8_t passage_number)
{
    uint8_t left_x = WANDER_ROOM_X + room_index * WANDER_ROOM_SPACING;
    struct Room *room = &game.rooms[room_index];
    room->x = left_x;
    room->y = WANDER_ROOM_Y;
    room->width = WANDER_ROOM_WIDTH;
    room->height = WANDER_ROOM_HEIGHT;
    room->flags = passage_number == 0 ? 0 : ROOM_MAZE;
    if (passage_number != 0) {
        game.rooms[PASSAGE_ROOM_INDEX(passage_number)].flags = ROOM_PHANTOM | ROOM_DARK;
    }

    for (uint8_t y = WANDER_ROOM_Y; y < WANDER_ROOM_Y + WANDER_ROOM_HEIGHT; y++) {
        for (uint8_t x = left_x; x < left_x + WANDER_ROOM_WIDTH; x++) {
            uint8_t character = CHAR_FLOOR;
            if (passage_number != 0) {
                character = CHAR_PASSAGE;
                add_map_flags(x, y, TILE_PASSAGE | passage_number);
            } else if (y == WANDER_ROOM_Y || y == WANDER_ROOM_Y + WANDER_ROOM_HEIGHT - 1) {
                character = CHAR_WALL_HORIZONTAL;
            } else if (x == left_x || x == left_x + WANDER_ROOM_WIDTH - 1) {
                character = CHAR_WALL_VERTICAL;
            }
            set_map_character(x, y, character);
        }
    }
}

// a hunger jelenet, és benne a 0. próbaszoba (világos; a többi szoba és a folyosórendszerek fantomok), a játékos a
// HUNGER_PASSAGE_NUMBER folyosórendszer egy mezőjén; a látott térkép üres
static void put_wander_scene(void)
{
    put_hunger_scene();
    clear_seen_map();
    memset(game.rooms, 0, sizeof(game.rooms));
    for (uint8_t room_index = 1; room_index < ROOM_COUNT; room_index++) {
        game.rooms[room_index].flags = ROOM_PHANTOM;
    }
    game.rooms[PASSAGE_ROOM_INDEX(HUNGER_PASSAGE_NUMBER)].flags = ROOM_PHANTOM | ROOM_DARK;
    put_wander_room(0, 0);

    set_map_character(HUNGER_PLAYER_X, HUNGER_PLAYER_Y, CHAR_PASSAGE);
    add_map_flags(HUNGER_PLAYER_X, HUNGER_PLAYER_Y, TILE_PASSAGE | HUNGER_PASSAGE_NUMBER);
    game.player.x = HUNGER_PLAYER_X;
    game.player.y = HUNGER_PLAYER_Y;
    game.player.room = get_room_at(HUNGER_PLAYER_X, HUNGER_PLAYER_Y);
}

// a próbák után: a hunger jelenet takarítása, a szobatábla nullázva, a látott térkép üres
static void clear_wander_scene(void)
{
    clear_hunger_scene();
    memset(game.rooms, 0, sizeof(game.rooms));
    clear_seen_map();
    start_wandering_monster_timer();
}

// a démon körei lejárt időzítővel, amíg vándorló nem jön (legfeljebb WANDER_TEST_TURNS_MAX kör); az új szörny rekordja, vagy NULL
static struct Monster *create_test_wanderer(void)
{
    uint8_t count = game.monster_count;
    for (uint16_t turn = 0; turn < WANDER_TEST_TURNS_MAX; turn++) {
        game.wander_timer = 0;
        run_wandering_monster_daemon();
        if (game.monster_count != count) return &game.monsters[game.monster_count - 1];
    }
    return NULL;
}

// a vándorló próbaszobája: annak a nem fantom próbaszobának az indexe, amelynek a falain belül áll, ha a mezőjén ott a TILE_MONSTER bit,
// ébren van, tárgy nélkül, és a vándorló sorrend egy típusa; különben (NULL-nál is) ANY_ROOM
static uint8_t get_wanderer_room(const struct Monster *monster)
{
    if (monster == NULL) return ANY_ROOM;
    bool is_type_ok = monster->type >= 'A' && monster->type <= 'Z' && strchr(wander_excluded_types, monster->type) == NULL;
    bool is_valid = (get_map_flags(monster->x, monster->y) & TILE_MONSTER) && (monster->flags & MONSTER_RUNNING)
        && monster->first_pack_item == NO_ITEM && is_type_ok;
    if (!is_valid) return ANY_ROOM;

    for (uint8_t room_index = 0; room_index < WANDER_ROOM_COUNT; room_index++) {
        const struct Room *room = &game.rooms[room_index];
        if (room->flags & ROOM_PHANTOM) continue;
        if (monster->x > room->x && monster->x < room->x + room->width - 1
            && monster->y > room->y && monster->y < room->y + room->height - 1) return room_index;
    }
    return ANY_ROOM;
}

// WANDER_TEST_MONSTERS vándorló egymás után, mindegyik kikerül a következő előtt; a próbaszobáik bitmaszkja (a 0. szoba az 1-es bit),
// vagy 0, ha valamelyik nem jött létre, vagy hibás
static uint8_t get_wanderer_rooms(void)
{
    uint8_t rooms = 0;
    for (uint8_t wanderer = 0; wanderer < WANDER_TEST_MONSTERS; wanderer++) {
        struct Monster *monster = create_test_wanderer();
        uint8_t room_index = get_wanderer_room(monster);
        if (room_index == ANY_ROOM) return 0;
        rooms |= 1 << room_index;
        remove_monster(monster);
    }
    return rooms;
}

// lejárt időzítővel a démon körei a sikeres dobásig (legfeljebb WANDER_TEST_TURNS_MAX kör): igaz, ha közben nem jött vándorló, és az
// időzítő a dobás után újraindult
static bool is_restarted_without_wanderer(void)
{
    uint8_t count = game.monster_count;
    game.wander_timer = 0;
    game.wander_check_tick = 0;
    for (uint16_t turn = 0; turn < WANDER_TEST_TURNS_MAX; turn++) {
        run_wandering_monster_daemon();
        if (game.monster_count != count) return false;
        if (game.wander_timer > 0) return true;
    }
    return false;
}

int test_wander_start(uint16_t i)
{
    put_hunger_scene();
    bool is_min_seen = false;
    bool is_max_seen = false;
    bool ok = true;
    for (uint8_t start = 0; start < WANDER_TEST_STARTS; start++) {
        game.wander_timer = 0;
        game.wander_check_tick = WANDER_CHECK_INTERVAL - 1;
        start_wandering_monster_timer();
        ok = ok && game.wander_timer >= WANDER_TIMER_MIN && game.wander_timer <= WANDER_TIMER_MAX && game.wander_check_tick == 0;
        is_min_seen = is_min_seen || game.wander_timer == WANDER_TIMER_MIN;
        is_max_seen = is_max_seen || game.wander_timer == WANDER_TIMER_MAX;
    }

    clear_hunger_scene();
    return ok && is_min_seen && is_max_seen;
}

int test_wander_countdown(uint16_t i)
{
    put_wander_scene();

    // amíg az időzítő fut, körönként egyet lép, dobás nélkül; az üres kör is lépteti
    game.wander_timer = 3;
    game.wander_check_tick = 0;
    waste_time();
    bool ok = game.wander_timer == 2;
    run_wandering_monster_daemon();
    run_wandering_monster_daemon();
    ok = ok && game.wander_timer == 0 && game.wander_check_tick == 0 && game.monster_count == 0;

    // lejárt időzítővel WANDER_CHECK_INTERVAL körönként egy dobás: vándorló nélkül az időzítő 0 marad, vándorlóval
    // spread(WANDER_TIME)-ról újraindul, és még ebben a körben egyet lép; a vándorló után a szörny kikerül, és az időzítő
    // újra 0, amíg mindkét eset elő nem fordul
    bool is_miss_seen = false;
    bool is_wanderer_seen = false;
    for (uint8_t roll = 0; roll < WANDER_TEST_TURNS_MAX / WANDER_CHECK_INTERVAL && !(is_miss_seen && is_wanderer_seen); roll++) {
        if (game.monster_count > 0) {
            remove_monster(&game.monsters[0]);
        }
        game.wander_timer = 0;
        for (uint8_t tick = 1; tick < WANDER_CHECK_INTERVAL; tick++) {
            run_wandering_monster_daemon();
            ok = ok && game.wander_check_tick == tick && game.wander_timer == 0 && game.monster_count == 0;
        }
        run_wandering_monster_daemon();
        ok = ok && game.wander_check_tick == 0;
        if (game.monster_count == 0) {
            ok = ok && game.wander_timer == 0;
            is_miss_seen = true;
        } else {
            ok = ok && game.monster_count == 1 && game.wander_timer >= WANDER_TIMER_MIN - 1 && game.wander_timer <= WANDER_TIMER_MAX - 1;
            is_wanderer_seen = true;
        }
    }

    clear_wander_scene();
    return ok && is_miss_seen && is_wanderer_seen;
}

int test_wander_frequency(uint16_t i)
{
    put_wander_scene();
    start_wandering_monster_timer();
    uint8_t wanderer_count = 0;
    for (uint16_t turn = 0; turn < WANDER_TEST_TURNS; turn++) {
        run_wandering_monster_daemon();
        if (game.monster_count > 0) {
            wanderer_count++;
            remove_monster(&game.monsters[0]);
        }
    }

    clear_wander_scene();
    return wanderer_count >= WANDER_TEST_COUNT_MIN && wanderer_count <= WANDER_TEST_COUNT_MAX;
}

int test_wander_full(uint16_t i)
{
    // a teli tábla a próbaszoba belsejét soronként tölti ki
    put_wander_scene();
    uint8_t x = WANDER_ROOM_X + 1;
    uint8_t y = WANDER_ROOM_Y + 1;
    while (game.monster_count < MAX_MONSTERS) {
        create_monster(HUNGER_TEST_MONSTER, x, y);
        x++;
        if (x == WANDER_ROOM_X + WANDER_ROOM_WIDTH - 1) {
            x = WANDER_ROOM_X + 1;
            y++;
        }
    }

    // betelt táblánál nem jön vándorló, de az időzítő a sikeres dobás után ugyanúgy újraindul
    bool ok = is_restarted_without_wanderer();

    clear_wander_scene();
    return ok;
}

int test_wander_monster(uint16_t i)
{
    put_wander_scene();
    bool ok = true;
    for (uint8_t wanderer = 0; wanderer < WANDER_TEST_MONSTERS; wanderer++) {
        if (wanderer == WANDER_TEST_MONSTERS / 2) {
            game.dungeon_level = WANDER_TEST_DEPTH;
        }
        struct Monster *monster = create_test_wanderer();
        ok = ok && get_wanderer_room(monster) == 0;
        // szörnyérzékelés nélkül nem rajzolódik ki
        ok = ok && monster != NULL && get_seen_character(monster->x, monster->y) == ' ';
        // a kivétel kirajzolja az alatta lévő jelet: a következő vándorló előtt a látott térkép újra üres
        if (monster != NULL) {
            remove_monster(monster);
        }
        clear_seen_map();
    }

    clear_wander_scene();
    return ok;
}

int test_wander_detection(uint16_t i)
{
    // szörnyérzékeléssel a nem látott vándorló inverzen kirajzolódik, hallucinálva egy véletlen betűvel
    put_wander_scene();
    game.timers[TIMER_MONSTER_DETECTION] = WANDER_TEST_DETECTION;
    struct Monster *monster = create_test_wanderer();
    bool ok = get_wanderer_room(monster) == 0 && get_seen_character(monster->x, monster->y) == monster->type + INVERSE_OFFSET;
    if (monster != NULL) {
        remove_monster(monster);
    }
    clear_seen_map();

    game.timers[TIMER_HALLUCINATION] = WANDER_TEST_HALLUCINATION;
    monster = create_test_wanderer();
    ok = ok && get_wanderer_room(monster) == 0;
    if (ok) {
        uint8_t character = get_seen_character(monster->x, monster->y);
        ok = character >= 'A' + INVERSE_OFFSET && character <= 'Z' + INVERSE_OFFSET;
    }

    clear_wander_scene();
    return ok;
}

int test_wander_player_room(uint16_t i)
{
    // a játékos szobájában nem jön vándorló, a másik szobában igen
    put_wander_scene();
    put_wander_room(1, 0);
    game.player.x = WANDER_ROOM_X + 1;
    game.player.y = WANDER_ROOM_Y + 1;
    game.player.room = get_room_at(game.player.x, game.player.y);
    bool ok = get_wanderer_rooms() == 1 << 1;

    // az ajtaján állva is az ő szobája
    set_map_character(WANDER_ROOM_X, WANDER_ROOM_Y + 2, CHAR_DOOR);
    game.player.x = WANDER_ROOM_X;
    game.player.y = WANDER_ROOM_Y + 2;
    game.player.room = get_room_at(game.player.x, game.player.y);
    ok = ok && game.player.room == 0 && get_wanderer_rooms() == 1 << 1;

    // folyosón állva mindkét szobában jöhet
    game.player.x = HUNGER_PLAYER_X;
    game.player.y = HUNGER_PLAYER_Y;
    game.player.room = get_room_at(game.player.x, game.player.y);
    ok = ok && get_wanderer_rooms() == ((1 << 0) | (1 << 1));

    clear_wander_scene();
    return ok;
}

int test_wander_maze(uint16_t i)
{
    // folyosón állva a játékos folyosórendszeréhez tartozó labirintusban (1.) nem jön vándorló, a szobában és a másik labirintusban igen
    put_wander_scene();
    put_wander_room(1, HUNGER_PASSAGE_NUMBER);
    put_wander_room(2, HUNGER_PASSAGE_NUMBER + 1);
    bool ok = get_wanderer_rooms() == ((1 << 0) | (1 << 2));

    // a 2. labirintusban állva az marad ki
    game.player.x = WANDER_ROOM_X + 2 * WANDER_ROOM_SPACING + 1;
    game.player.y = WANDER_ROOM_Y + 1;
    game.player.room = get_room_at(game.player.x, game.player.y);
    ok = ok && get_wanderer_rooms() == ((1 << 0) | (1 << 1));

    clear_wander_scene();
    return ok;
}

int test_wander_no_space(uint16_t i)
{
    // ha a játékos szobáján kívül nincs szoba, nem jön vándorló, és az időzítő ugyanúgy újraindul (J48)
    put_wander_scene();
    game.player.x = WANDER_ROOM_X + 1;
    game.player.y = WANDER_ROOM_Y + 1;
    game.player.room = get_room_at(game.player.x, game.player.y);
    bool ok = is_restarted_without_wanderer() && game.monster_count == 0;

    // folyosón állva ugyanígy, ha az egyetlen szoba az ő folyosórendszerének labirintusa
    put_wander_scene();
    put_wander_room(0, HUNGER_PASSAGE_NUMBER);
    ok = ok && is_restarted_without_wanderer() && game.monster_count == 0;

    clear_wander_scene();
    return ok;
}

// a gyűrűk körönkénti hatásainak próbái: a játékos a 0. próbaszobában, a bal fala mellett; a fal mellette lévő mezője a próbaajtó
#define RING_TEST_PLAYER_X        (WANDER_ROOM_X + 1)
#define RING_TEST_PLAYER_Y        (WANDER_ROOM_Y + 2)
#define RING_TEST_DOOR_X          WANDER_ROOM_X
#define RING_TEST_SEARCHES        500           // ennyi kör a keresés próbájában: egy gyűrűvel kb. 1/5, kettővel kb. 9/25 arányban kerül elő
#define RING_TEST_ONE_FOUND_MIN   75            // a megtalált ajtók száma egy gyűrűvel (elvárt 100) ennyi és
#define RING_TEST_ONE_FOUND_MAX   125           // ennyi között,
#define RING_TEST_TWO_FOUND_MIN   150           // két gyűrűvel (elvárt 180) ennyi és
#define RING_TEST_TWO_FOUND_MAX   210           // ennyi között
#define RING_TEST_WASTED_TURNS    50            // ennyi üres kör alatt a keresés biztosan előhozná; kevesebb a vándorló időzítőjénél
#define RING_TEST_TELEPORT_TURNS  2000          // ennyi kör a teleport próbájában: egy gyűrűvel kb. 40, kettővel kb. 79 teleport
#define RING_TEST_ONE_TELEPORT_MIN  25          // a helyváltások száma egy gyűrűvel (a 40-ből kb. 1, ami ugyanoda visz, kimarad) ennyi és
#define RING_TEST_ONE_TELEPORT_MAX  54          // ennyi között,
#define RING_TEST_TWO_TELEPORT_MIN  58          // két gyűrűvel ennyi és
#define RING_TEST_TWO_TELEPORT_MAX  100         // ennyi között

#if RING_TEST_WASTED_TURNS >= WANDER_TIMER_MIN
    #error "az üres körök alatt vándorló jöhetne"
#endif

// a wander jelenet, a játékos a próbaszobában, a próbaajtó helyén fal
static void put_ring_scene(void)
{
    put_wander_scene();
    game.player.x = RING_TEST_PLAYER_X;
    game.player.y = RING_TEST_PLAYER_Y;
    game.player.room = get_room_at(RING_TEST_PLAYER_X, RING_TEST_PLAYER_Y);
}

// a próbaajtó újra rejtett: a fal jele, TILE_REAL nélkül
static void hide_ring_test_door(void)
{
    set_map_character(RING_TEST_DOOR_X, RING_TEST_PLAYER_Y, CHAR_WALL_VERTICAL);
    remove_map_flags(RING_TEST_DOOR_X, RING_TEST_PLAYER_Y, TILE_REAL);
}

// RING_TEST_SEARCHES körben a gyűrűk hatásai, a próbaajtó minden kör előtt rejtve; a megtalálások száma
static uint16_t count_doors_found_by_rings(void)
{
    uint16_t found_count = 0;
    for (uint16_t turn = 0; turn < RING_TEST_SEARCHES; turn++) {
        hide_ring_test_door();
        message_clear();
        apply_worn_ring_effects();
        if (get_map_character(RING_TEST_DOOR_X, RING_TEST_PLAYER_Y) == CHAR_DOOR) {
            found_count++;
        }
    }
    return found_count;
}

// RING_TEST_TELEPORT_TURNS körben a gyűrűk hatásai; hányszor került a játékos máshová
static uint8_t count_teleports_by_rings(void)
{
    uint8_t teleport_count = 0;
    for (uint16_t turn = 0; turn < RING_TEST_TELEPORT_TURNS; turn++) {
        uint8_t x = game.player.x;
        uint8_t y = game.player.y;
        apply_worn_ring_effects();
        if (game.player.x != x || game.player.y != y) {
            teleport_count++;
        }
    }
    return teleport_count;
}

int test_ring_searching(uint16_t i)
{
    put_ring_scene();
    uint8_t knowledge = game.ring_knowledge[RING_SEARCHING];

    // gyűrű nélkül nincs keresés; egy gyűrűvel minden körben, kettővel kezenként egy
    bool ok = count_doors_found_by_rings() == 0;
    put_test_ring(HAND_LEFT, RING_SEARCHING, 0);
    uint16_t found_count = count_doors_found_by_rings();
    ok = ok && found_count >= RING_TEST_ONE_FOUND_MIN && found_count <= RING_TEST_ONE_FOUND_MAX;
    put_test_ring(HAND_RIGHT, RING_SEARCHING, 0);
    found_count = count_doors_found_by_rings();
    ok = ok && found_count >= RING_TEST_TWO_FOUND_MIN && found_count <= RING_TEST_TWO_FOUND_MAX;

    // az üres körben nincs keresés
    hide_ring_test_door();
    for (uint8_t turn = 0; turn < RING_TEST_WASTED_TURNS; turn++) {
        waste_time();
    }
    ok = ok && get_map_character(RING_TEST_DOOR_X, RING_TEST_PLAYER_Y) == CHAR_WALL_VERTICAL;

    // a gyűrű nem azonosítódik
    ok = ok && game.ring_knowledge[RING_SEARCHING] == knowledge;

    clear_wander_scene();
    return ok;
}

int test_ring_teleportation(uint16_t i)
{
    put_ring_scene();
    uint8_t knowledge = game.ring_knowledge[RING_TELEPORTATION];

    // egy gyűrűvel 1 / TELEPORTATION_RING_CHANCE_DIVISOR eséllyel, kettővel kezenként; a játékos mindig a próbaszobában marad
    put_test_ring(HAND_LEFT, RING_TELEPORTATION, 0);
    uint8_t teleport_count = count_teleports_by_rings();
    bool ok = teleport_count >= RING_TEST_ONE_TELEPORT_MIN && teleport_count <= RING_TEST_ONE_TELEPORT_MAX;
    put_test_ring(HAND_RIGHT, RING_TELEPORTATION, 0);
    teleport_count = count_teleports_by_rings();
    ok = ok && teleport_count >= RING_TEST_TWO_TELEPORT_MIN && teleport_count <= RING_TEST_TWO_TELEPORT_MAX;
    ok = ok && game.player.room == 0;

    // az üres körben nincs teleport
    uint8_t x = game.player.x;
    uint8_t y = game.player.y;
    for (uint8_t turn = 0; turn < RING_TEST_WASTED_TURNS; turn++) {
        waste_time();
    }
    ok = ok && game.player.x == x && game.player.y == y;

    // a gyűrű nem azonosítódik
    ok = ok && game.ring_knowledge[RING_TELEPORTATION] == knowledge;

    clear_wander_scene();
    return ok;
}

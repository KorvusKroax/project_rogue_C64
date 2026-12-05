#include "tests.h"
#include "checks.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/charset.h"
#include "../platform/platform.h"
#include "../platform/screen.h"
#include "../chase.h"
#include "../combat.h"
#include "../equipment.h"
#include "../explore.h"
#include "../game.h"
#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../state.h"
#include "../status.h"
#include "../texts.h"
#include "../view.h"

#define COMBAT_TEST_SEED   1                   // rögzített mag: a dobássorozat minden futásban ugyanaz
#define COMBAT_TEST_SWINGS  20000               // ennyi csapás oldalanként a találati arányhoz

// a tesztmezők: a játékos és jobbra mellette a szörny, ugyanannak a folyosórendszernek a mezőin
#define COMBAT_PLAYER_X        10
#define COMBAT_PLAYER_Y        (MAP_TOP_ROW + 2)
#define COMBAT_MONSTER_X       (COMBAT_PLAYER_X + 1)
#define COMBAT_MONSTER_Y       COMBAT_PLAYER_Y
#define COMBAT_PASSAGE_NUMBER  1

#define COMBAT_TEST_MONSTER  'K'                // kestrel: az 1. mélységen 1. szintű, egy szegmensű támadás

static void put_combat_tile(uint8_t x, uint8_t y)
{
    set_map_character(x, y, CHAR_PASSAGE);
    add_map_flags(x, y, TILE_PASSAGE | COMBAT_PASSAGE_NUMBER);
}

// az 1. mélységen a kezdőértékű játékos a kezdőfelszereléssel (a buzogány kézben, a gyűrűs ing viselve) a tesztmezőjén, szörnyek nélkül
static void put_combat_player(void)
{
    clear_map();
    clear_monsters();
    clear_item_table();
    game.dungeon_level = 1;
    init_player();
    create_starting_equipment();

    put_combat_tile(COMBAT_PLAYER_X, COMBAT_PLAYER_Y);
    game.player.x = COMBAT_PLAYER_X;
    game.player.y = COMBAT_PLAYER_Y;
    game.player.room = get_room_at(COMBAT_PLAYER_X, COMBAT_PLAYER_Y);
}

// alvó szörny az x, y mezőn; a rekordja
static struct Monster *put_combat_monster(uint8_t type, uint8_t x, uint8_t y)
{
    put_combat_tile(x, y);
    return get_monster(create_monster(type, x, y));
}

// a kezdőértékű játékos és mellette egy alvó kestrel; a kestrel rekordja
static struct Monster *put_combat_scene(void)
{
    put_combat_player();
    return put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
}

static void clear_combat_scene(void)
{
    clear_monsters();
    clear_item_table();
    clear_map();
}

// a sebzés nem lehet negatív
static int16_t calculate_damage_limit(int16_t damage)
{
    return damage < 0 ? 0 : damage;
}

// count csapásból ennyi találat várható: a HIT_ROLL_SIDES egyformán valószínű dobásból ennyi éri el a szükséges értéket
static uint16_t calculate_expected_hits(uint16_t count, int16_t hit_bonus, uint8_t attacker_level, int8_t defender_armor)
{
    int16_t required = HIT_TARGET_BASE - (int16_t)attacker_level - defender_armor;
    uint16_t hitting_rolls = 0;
    for (int16_t roll = 0; roll < HIT_ROLL_SIDES; roll++) {
        if (roll + hit_bonus >= required) {
            hitting_rolls++;
        }
    }
    return (uint32_t)count * hitting_rolls / HIT_ROLL_SIDES;
}

// a kapott találatszám legfeljebb a csapások 1%-ával tér el a várttól
static bool is_hit_count_close(uint16_t hits, uint16_t expected, uint16_t count)
{
    uint16_t tolerance = count / 100;
    return hits + tolerance >= expected && hits <= expected + tolerance;
}

// a táblák értékei a szakaszok határain és a két végén
int test_strength_bonuses(uint16_t i)
{
    return
        strength_hit_bonus[0] == -7 &&
        strength_hit_bonus[6] == -1 &&
        strength_hit_bonus[7] == 0 &&
        strength_hit_bonus[16] == 0 &&
        strength_hit_bonus[17] == 1 &&
        strength_hit_bonus[20] == 1 &&
        strength_hit_bonus[21] == 2 &&
        strength_hit_bonus[30] == 2 &&
        strength_hit_bonus[STRENGTH_MAX] == 3 &&
        strength_damage_bonus[0] == -7 &&
        strength_damage_bonus[6] == -1 &&
        strength_damage_bonus[7] == 0 &&
        strength_damage_bonus[15] == 0 &&
        strength_damage_bonus[16] == 1 &&
        strength_damage_bonus[17] == 1 &&
        strength_damage_bonus[18] == 2 &&
        strength_damage_bonus[19] == 3 &&
        strength_damage_bonus[20] == 3 &&
        strength_damage_bonus[21] == 4 &&
        strength_damage_bonus[22] == 5 &&
        strength_damage_bonus[30] == 5 &&
        strength_damage_bonus[STRENGTH_MAX] == 6;
}

#define MONSTER_NAME_TEST_INVISIBLE  'P'        // phantom: láthatatlan

// a látott szörny neve "the " + a típus neve, a nem látotté "something"; minden típus neve elfér a pufferben
int test_monster_names(uint16_t i)
{
    // a rekord címe a táblából, nem a létrehozó függvény visszatérési értékéből: ez utóbbi Oscar64-hibát vált ki a move_player-ben
    // (README, Oscar64-hibák, 8.)
    put_combat_scene();
    bool ok = strcmp(prepare_monster_name(&game.monsters[0]), "the kestrel") == 0;

    put_combat_monster(MONSTER_NAME_TEST_INVISIBLE, COMBAT_PLAYER_X - 1, COMBAT_PLAYER_Y);
    ok = ok && strcmp(prepare_monster_name(&game.monsters[1]), "something") == 0;

    // szörnyérzékeléssel a nem látott szörny is a nevén szerepel; az időzítők itt nem ketyegnek
    game.timers[TIMER_MONSTER_DETECTION] = 1;
    ok = ok && strcmp(prepare_monster_name(&game.monsters[1]), "the phantom") == 0;
    game.timers[TIMER_MONSTER_DETECTION] = 0;

    // hallucinálva a név a képernyőn a szörny helyén látott betű szerint, az inverz betű is; ha ott nem betű áll, véletlen név
    game.timers[TIMER_HALLUCINATION] = 1;
    draw_tile(COMBAT_MONSTER_X, COMBAT_MONSTER_Y, 'Z');
    ok = ok && strcmp(prepare_monster_name(&game.monsters[0]), "the zombie") == 0;
    draw_tile(COMBAT_MONSTER_X, COMBAT_MONSTER_Y, 'Z' + INVERSE_OFFSET);
    ok = ok && strcmp(prepare_monster_name(&game.monsters[0]), "the zombie") == 0;
    draw_tile(COMBAT_MONSTER_X, COMBAT_MONSTER_Y, CHAR_POTION);
    ok = ok && strncmp(prepare_monster_name(&game.monsters[0]), "the ", 4) == 0;
    game.timers[TIMER_HALLUCINATION] = 0;
    clear_seen_map();

    // a puffer egy karakterrel hosszabb a névnél, így a túl hosszú szöveg hossza is legalább MONSTER_NAME_TEXT_SIZE
    char text[MONSTER_NAME_TEXT_SIZE + 1];
    uint8_t article_length = copy_text(text, text_monster_article, MONSTER_NAME_TEXT_SIZE) - text;
    for (uint8_t type_index = 0; type_index < MONSTER_TYPE_COUNT; type_index++) {
        uint8_t type_name_length = copy_text_from_table(text, text_monster_names, type_index, MONSTER_NAME_TEXT_SIZE) - text;
        if (article_length + type_name_length >= MONSTER_NAME_TEXT_SIZE) {
            ok = false;
        }
    }
    if (copy_text(text, text_something, MONSTER_NAME_TEXT_SIZE) - text >= MONSTER_NAME_TEXT_SIZE) {
        ok = false;
    }

    clear_combat_scene();
    return ok;
}

// a játékos támadása közelharcban (missile: NO_ITEM) vagy a dobott tárggyal, üzenet nélkül; index, nem mutató: a csak közelharcot
// próbáló programban a NULL állandó a dobás ágában „nullptr dereferenced” figyelmeztetést adna
static bool roll_test_attack(struct Monster *monster, uint8_t missile)
{
    return missile == NO_ITEM ? roll_player_attack(monster) : roll_thrown_attack(monster, get_item(missile));
}

// COMBAT_TEST_SWINGS csapás vagy dobás a játékostól (roll_test_attack): a találatok száma a hit_bonus-szal a képletből számolt;
// találatnál a sebzés a damage kockái és a damage_bonus, hibánál nincs sebzés
static bool player_attacks_valid(struct Monster *monster, uint8_t missile, const struct DamageSegment *damage,
                                 int16_t hit_bonus, int16_t damage_bonus)
{
    int16_t damage_min = calculate_damage_limit(damage->dice + damage_bonus);
    int16_t damage_max = calculate_damage_limit(damage->dice * damage->sides + damage_bonus);
    bool ok = true;
    uint16_t hits = 0;

    for (uint16_t swing = 0; swing < COMBAT_TEST_SWINGS; swing++) {
        monster->hit_points = monster->max_hit_points;
        bool did_hit = roll_test_attack(monster, missile);
        int16_t dealt = monster->max_hit_points - monster->hit_points;
        if (did_hit) {
            hits++;
            if (dealt < damage_min || dealt > damage_max) {
                ok = false;
            }
        } else if (dealt != 0) {
            ok = false;
        }
    }

    uint16_t expected = calculate_expected_hits(COMBAT_TEST_SWINGS, hit_bonus, game.player.experience_level, monster->armor);
    return ok && is_hit_count_close(hits, expected, COMBAT_TEST_SWINGS);
}

// az 1. szintű, kezdőfelszerelésű játékos a kézben tartott +1,+1 buzogánnyal a kestrelt a képletből számolt eséllyel találja el
// (most 9/20); találatnál a sebzés a buzogány kockái, a sebzésbónusza és az erő sebzésbónusza, hibánál nincs sebzés
int test_player_hit_rate(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_combat_scene();
    bool ok = player_attacks_valid(&game.monsters[0], NO_ITEM, &weapon_melee_damage[WEAPON_MACE],
                                   STARTING_MACE_HIT_BONUS + strength_hit_bonus[INITIAL_STRENGTH],
                                   STARTING_MACE_DAMAGE_BONUS + strength_damage_bonus[INITIAL_STRENGTH]);

    clear_combat_scene();
    return ok;
}

#define WIELDED_TEST_SWINGS  1000               // ennyi csapás a kézben tartott tárgy sebzésének tartományához

// a nem fegyver tárgy rekordjában a bónuszok helyére írt érték: ha a támadás bónusznak olvasná, egyszer sem találna, és nem sebezne
#define MISREAD_BONUS  (-20)

// WIELDED_TEST_SWINGS csapás a kézben tartott tárggyal vagy dobás (roll_test_attack): van találat, minden találat sebzése
// damage_min..damage_max között van, és a két szélső érték is előfordul; hibánál nincs sebzés
static bool attack_damage_valid(struct Monster *monster, uint8_t missile, int16_t damage_min, int16_t damage_max)
{
    bool ok = true;
    bool is_min_seen = false;
    bool is_max_seen = false;

    for (uint16_t swing = 0; swing < WIELDED_TEST_SWINGS; swing++) {
        monster->hit_points = monster->max_hit_points;
        bool did_hit = roll_test_attack(monster, missile);
        int16_t damage = monster->max_hit_points - monster->hit_points;
        if (did_hit) {
            if (damage < damage_min || damage > damage_max) {
                ok = false;
            }
            if (damage == damage_min) {
                is_min_seen = true;
            }
            if (damage == damage_max) {
                is_max_seen = true;
            }
        } else if (damage != 0) {
            ok = false;
        }
    }
    return ok && is_min_seen && is_max_seen;
}

// a kézben tartott tárgy sebzése az erő sebzésbónuszával: üres kézzel 1x4, botnál 2x3, pálcánál 1x1 (az anyaguk szerint), más
// tárgynál 0x0; a nem fegyver tárgy rekordjának bónusznak látszó helye nem számít
int test_wielded_damage(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    int16_t strength_damage = strength_damage_bonus[INITIAL_STRENGTH];

    game.wielded_item = NO_ITEM;
    bool ok = attack_damage_valid(monster, NO_ITEM, EMPTY_HAND_DAMAGE_DICE + strength_damage,
                                  EMPTY_HAND_DAMAGE_DICE * EMPTY_HAND_DAMAGE_SIDES + strength_damage);

    // a 0. pálcatípus a tesztben fából (bot), majd fémből (pálca); a töltés helyén a rossz bónusz
    uint8_t stick = create_item(ITEM_TYPE_STICK, 0);
    get_item(stick)->properties.weapon.hit_bonus = MISREAD_BONUS;
    get_item(stick)->properties.weapon.damage_bonus = MISREAD_BONUS;
    uint8_t material = game.stick_materials[0];
    game.wielded_item = stick;
    game.stick_materials[0] = STICK_METAL_COUNT;
    ok = ok && attack_damage_valid(monster, NO_ITEM, STAFF_MELEE_DICE + strength_damage, STAFF_MELEE_DICE * STAFF_MELEE_SIDES + strength_damage);
    game.stick_materials[0] = 0;
    ok = ok && attack_damage_valid(monster, NO_ITEM, WAND_MELEE_DICE + strength_damage, WAND_MELEE_DICE * WAND_MELEE_SIDES + strength_damage);
    game.stick_materials[0] = material;

    // a bájital találata csak az erő sebzésbónuszát sebzi
    uint8_t potion = create_item(ITEM_TYPE_POTION, 0);
    get_item(potion)->properties.weapon.hit_bonus = MISREAD_BONUS;
    get_item(potion)->properties.weapon.damage_bonus = MISREAD_BONUS;
    game.wielded_item = potion;
    ok = ok && attack_damage_valid(monster, NO_ITEM, strength_damage, strength_damage);

    clear_combat_scene();
    return ok;
}

#define RING_TEST_BONUS  2                      // a tesztgyűrűk modja

// a dexterity és az increase damage gyűrű bármilyen kézben tartott tárggyal a modjával növeli a találati esélyt és a sebzést (a buzogánnyal
// és a bájitallal is), üres kézzel nem hat (7.1); a protection gyűrű a mágia elleni mentődobást a modjával könnyíti: az 1. szinten
// (SAVING_THROW_SIDES + 1 − (MAGIC_SAVE_TARGET − mod)) / 20 eséllyel sikerül
int test_ring_bonuses(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_combat_scene();
    put_test_ring(HAND_LEFT, RING_DEXTERITY, RING_TEST_BONUS);
    put_test_ring(HAND_RIGHT, RING_INCREASE_DAMAGE, RING_TEST_BONUS);
    struct Monster *monster = &game.monsters[0];
    int16_t strength_hit = strength_hit_bonus[INITIAL_STRENGTH];
    int16_t strength_damage = strength_damage_bonus[INITIAL_STRENGTH];

    bool ok = player_attacks_valid(monster, NO_ITEM, &weapon_melee_damage[WEAPON_MACE],
                                   STARTING_MACE_HIT_BONUS + strength_hit + RING_TEST_BONUS,
                                   STARTING_MACE_DAMAGE_BONUS + strength_damage + RING_TEST_BONUS);

    // a bájital találata csak az erő és a gyűrű sebzésbónuszát sebzi
    game.wielded_item = create_item(ITEM_TYPE_POTION, 0);
    ok = ok && attack_damage_valid(monster, NO_ITEM, strength_damage + RING_TEST_BONUS, strength_damage + RING_TEST_BONUS);

    const struct DamageSegment empty_hand_damage = { EMPTY_HAND_DAMAGE_DICE, EMPTY_HAND_DAMAGE_SIDES };
    game.wielded_item = NO_ITEM;
    ok = ok && player_attacks_valid(monster, NO_ITEM, &empty_hand_damage, strength_hit, strength_damage);

    put_test_ring(HAND_LEFT, RING_PROTECTION, RING_TEST_BONUS);
    uint16_t saves = 0;
    for (uint16_t roll = 0; roll < COMBAT_TEST_SWINGS; roll++) {
        if (roll_magic_save()) {
            saves++;
        }
    }
    uint16_t expected = (uint32_t)COMBAT_TEST_SWINGS * (SAVING_THROW_SIDES + 1 - (MAGIC_SAVE_TARGET - RING_TEST_BONUS)) / SAVING_THROW_SIDES;
    ok = ok && is_hit_count_close(saves, expected, COMBAT_TEST_SWINGS);

    clear_combat_scene();
    return ok;
}

// a dobott tárgy tesztbónuszai: a nyílé, az íjé és a tőré; a nyílé és az íjé különböző, így látszik, ha valamelyik kimarad
#define THROW_TEST_ARROW_HIT_BONUS     1
#define THROW_TEST_ARROW_DAMAGE_BONUS  1
#define THROW_TEST_BOW_HIT_BONUS       2
#define THROW_TEST_BOW_DAMAGE_BONUS    2
#define THROW_TEST_DAGGER_DAMAGE_BONUS 1

// egy fegyver a megadott bónuszokkal, a csomagon kívül; az indexe
static uint8_t create_test_weapon(uint8_t which, int8_t hit_bonus, int8_t damage_bonus)
{
    uint8_t index = create_item(ITEM_TYPE_WEAPON, which);
    get_item(index)->properties.weapon.hit_bonus = hit_bonus;
    get_item(index)->properties.weapon.damage_bonus = damage_bonus;
    return index;
}

// a dobott tárgy sebzése az erő bónuszával (7.4): a kézben tartott íjjal kilőtt nyílé 2x3, a nyíl és az íj bónuszaival, a találati
// esély is ezekkel számol; íj nélkül a nyílé 1x1, a tőré 1x4, a boté 2x3, a pálcáé 1x1, a bájitalé 0x0, a nem fegyver tárgy
// rekordjának bónusznak látszó helye nem számít; a dexterity és az increase damage gyűrű a dobásra nem hat
int test_thrown_damage(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    put_test_ring(HAND_LEFT, RING_DEXTERITY, RING_TEST_BONUS);
    put_test_ring(HAND_RIGHT, RING_INCREASE_DAMAGE, RING_TEST_BONUS);
    int16_t strength_hit = strength_hit_bonus[INITIAL_STRENGTH];
    int16_t strength_damage = strength_damage_bonus[INITIAL_STRENGTH];

    uint8_t arrow = create_test_weapon(WEAPON_ARROW, THROW_TEST_ARROW_HIT_BONUS, THROW_TEST_ARROW_DAMAGE_BONUS);
    game.wielded_item = create_test_weapon(WEAPON_SHORT_BOW, THROW_TEST_BOW_HIT_BONUS, THROW_TEST_BOW_DAMAGE_BONUS);
    bool ok = player_attacks_valid(monster, arrow, &weapon_thrown_damage[WEAPON_ARROW],
                                   THROW_TEST_ARROW_HIT_BONUS + THROW_TEST_BOW_HIT_BONUS + strength_hit,
                                   THROW_TEST_ARROW_DAMAGE_BONUS + THROW_TEST_BOW_DAMAGE_BONUS + strength_damage);

    // íj nélkül (a buzogánnyal a kézben) a nyíl kézi sebzése, csak a saját bónuszával
    game.wielded_item = create_test_weapon(WEAPON_MACE, 0, 0);
    int16_t arrow_damage = 1 + THROW_TEST_ARROW_DAMAGE_BONUS + strength_damage;
    ok = ok && attack_damage_valid(monster, arrow, arrow_damage, arrow_damage);

    uint8_t dagger = create_test_weapon(WEAPON_DAGGER, 0, THROW_TEST_DAGGER_DAMAGE_BONUS);
    const struct DamageSegment *dagger_damage = &weapon_thrown_damage[WEAPON_DAGGER];
    ok = ok && attack_damage_valid(monster, dagger, dagger_damage->dice + THROW_TEST_DAGGER_DAMAGE_BONUS + strength_damage,
                                   dagger_damage->dice * dagger_damage->sides + THROW_TEST_DAGGER_DAMAGE_BONUS + strength_damage);

    // a 0. pálcatípus a tesztben fából (bot), majd fémből (pálca); a töltés helyén a rossz bónusz
    uint8_t stick = create_item(ITEM_TYPE_STICK, 0);
    get_item(stick)->properties.weapon.hit_bonus = MISREAD_BONUS;
    get_item(stick)->properties.weapon.damage_bonus = MISREAD_BONUS;
    uint8_t material = game.stick_materials[0];
    game.stick_materials[0] = STICK_METAL_COUNT;
    ok = ok && attack_damage_valid(monster, stick, STAFF_MELEE_DICE + strength_damage,
                                   STAFF_MELEE_DICE * STAFF_MELEE_SIDES + strength_damage);
    game.stick_materials[0] = 0;
    ok = ok && attack_damage_valid(monster, stick, WAND_MELEE_DICE + strength_damage,
                                   WAND_MELEE_DICE * WAND_MELEE_SIDES + strength_damage);
    game.stick_materials[0] = material;

    uint8_t potion = create_item(ITEM_TYPE_POTION, 0);
    get_item(potion)->properties.weapon.hit_bonus = MISREAD_BONUS;
    get_item(potion)->properties.weapon.damage_bonus = MISREAD_BONUS;
    ok = ok && attack_damage_valid(monster, potion, strength_damage, strength_damage);

    clear_combat_scene();
    return ok;
}

// a dobás tesztfolyosója: a játékos mezőjétől jobbra THROW_TEST_LENGTH folyosó-mező, utána kőzet
#define THROW_TEST_LENGTH  4
#define THROW_TEST_END_X   (COMBAT_PLAYER_X + THROW_TEST_LENGTH)       // a folyosó utolsó mezője
#define THROW_STEP_X       1
#define THROW_STEP_Y       0

static void put_throw_scene(void)
{
    put_combat_player();
    for (uint8_t x = COMBAT_PLAYER_X + 1; x <= THROW_TEST_END_X; x++) {
        put_combat_tile(x, COMBAT_PLAYER_Y);
    }
}

// a csomag tárgya: egy új tárgy a csomagban; az indexe (a köteg, ha egy meglévőhöz csatolódott)
static uint8_t give_test_item(uint8_t type, uint8_t which)
{
    return add_item_to_pack(create_item(type, which));
}

// a padlón fekvő tárgyak száma
static uint8_t count_floor_items(void)
{
    uint8_t count = 0;
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        count++;
    }
    return count;
}

// a dobott köteg (nyíl) egy darabja a folyosó végén a kőzetbe ütközik, és mellé, a folyosó utolsó mezőjére esik, címke nélkül;
// a köteg eggyel kevesebb, a címkéje marad; a kézben tartott kötegből dobva a kéz kiürül; az egyetlen tárgy (tőr) kikerül
// a csomagból; az ajtó is megállítja a tárgyat, és a két oldala közül valamelyikre esik
static bool is_throw_landing_valid(void)
{
    put_throw_scene();
    uint8_t arrows = give_test_item(ITEM_TYPE_WEAPON, WEAPON_ARROW);
    struct Item *stack = get_item(arrows);
    uint8_t count = stack->count;
    uint8_t label = store_name("test");
    stack->label = label;
    game.wielded_item = arrows;

    bool took_time = throw_item(arrows, THROW_STEP_X, THROW_STEP_Y);
    uint8_t piece = find_floor_item_at(THROW_TEST_END_X, COMBAT_PLAYER_Y);
    bool is_label_kept = stack->label == label && (piece == NO_ITEM || get_item(piece)->label == NO_NAME);
    // a név a következő tesztek névkészletéből ne hiányozzon
    free_name(label);
    stack->label = NO_NAME;
    if (!took_time || !is_label_kept || piece == NO_ITEM || count_floor_items() != 1) return false;
    const struct Item *piece_item = get_item(piece);
    if (piece_item->type != ITEM_TYPE_WEAPON || piece_item->which != WEAPON_ARROW || piece_item->count != 1) return false;
    if (stack->count != count - 1 || !is_item_in_pack(arrows) || game.wielded_item != NO_ITEM) return false;
    if (get_map_character(THROW_TEST_END_X, COMBAT_PLAYER_Y) != CHAR_WEAPON) return false;

    uint8_t dagger = give_test_item(ITEM_TYPE_WEAPON, WEAPON_DAGGER);
    get_item(dagger)->count = 1;
    set_map_character(COMBAT_PLAYER_X + 2, COMBAT_PLAYER_Y, CHAR_DOOR);
    if (!throw_item(dagger, THROW_STEP_X, THROW_STEP_Y) || is_item_in_pack(dagger)) return false;
    return find_floor_item_at(COMBAT_PLAYER_X + 1, COMBAT_PLAYER_Y) == dagger ||
           find_floor_item_at(COMBAT_PLAYER_X + 3, COMBAT_PLAYER_Y) == dagger;
}

// ha a tárgy a kőzetbe ütközve nem fér le (a folyosó egyetlen mezőjén már tárgy fekszik, amelyen átrepül), elvész a saját szavával
// (J8): pl. „the potion vanishes as it hits the ground”, és a rekordja felszabadul
static bool is_vanishing_valid(uint8_t type, uint8_t which, const char *text)
{
    put_combat_player();
    put_combat_tile(COMBAT_PLAYER_X + 1, COMBAT_PLAYER_Y);
    put_item_on_floor(create_item(ITEM_TYPE_FOOD, FOOD_RATION), COMBAT_PLAYER_X + 1, COMBAT_PLAYER_Y);
    // egy darab: a köteg darabjának rekordja nem a csomagból jönne
    uint8_t index = give_test_item(type, which);
    get_item(index)->count = 1;
    uint8_t item_count = game.item_count;
    message_clear();

    return
        throw_item(index, THROW_STEP_X, THROW_STEP_Y) &&
        game.item_count == item_count - 1 &&
        count_floor_items() == 1 &&
        is_message_bar_text(text);
}

// a használatban lévő átkozott tárgy (a buzogány) nem dobható: „you can't. It appears to be cursed”, a kör eltelik, a tárgy a kézben
// marad; betelt tárgytáblánál a köteg (a kézben tartott nyilak) nem darabolható: „there's no room for that”, nem visz időt, és a köteg
// a kézben marad
static bool is_throw_refused_valid(void)
{
    put_throw_scene();
    uint8_t mace = game.wielded_item;
    get_item(mace)->flags |= ITEM_CURSED;
    message_clear();
    if (!throw_item(mace, THROW_STEP_X, THROW_STEP_Y)) return false;
    if (game.wielded_item != mace || !is_item_in_pack(mace) || count_floor_items() != 0) return false;
    if (!is_message_bar_text("You can't. It appears to be cursed.")) return false;

    uint8_t arrows = give_test_item(ITEM_TYPE_WEAPON, WEAPON_ARROW);
    uint8_t count = get_item(arrows)->count;
    game.wielded_item = arrows;
    // a tábla foglaltsága csak a számlálóban: a darab helyét ez alapján keresné
    uint8_t item_count = game.item_count;
    game.item_count = MAX_ITEMS;
    message_clear();
    bool took_time = throw_item(arrows, THROW_STEP_X, THROW_STEP_Y);
    game.item_count = item_count;

    return
        !took_time &&
        get_item(arrows)->count == count &&
        game.wielded_item == arrows &&
        count_floor_items() == 0 &&
        is_message_bar_text("There's no room for that.");
}

int test_throw_landing(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    save_test_program_screen();
    // a 0. pálcatípus a tesztben fémből: pálca (wand)
    uint8_t material = game.stick_materials[0];
    game.stick_materials[0] = 0;
    bool ok =
        is_throw_landing_valid() &&
        is_vanishing_valid(ITEM_TYPE_POTION, 0, "The potion vanishes as it hits the ground.") &&
        is_vanishing_valid(ITEM_TYPE_WEAPON, WEAPON_DAGGER, "The dagger vanishes as it hits the ground.") &&
        is_vanishing_valid(ITEM_TYPE_STICK, 0, "The wand vanishes as it hits the ground.") &&
        is_throw_refused_valid();
    game.stick_materials[0] = material;

    message_clear();
    clear_combat_scene();
    restore_test_program_screen();
    return ok;
}

#define THROW_ATTACK_TEST_TRIES_MAX   50        // ennyi dobáson belül a tőr eltalálja és el is téveszti a szörnyet (rögzített maggal)
#define THROW_ATTACK_TEST_COUNT       60        // a tőrköteg darabszáma: a próbákra elég
#define THROW_ATTACK_TEST_HIT_POINTS  1000      // a szörny HP-ja: a próbák alatt nem fogy el

// a folyosó végén álló kestrelre dobott tőr megáll rajta; az első dobás felébreszti; találatnál a darab elfogy, „the dagger hits
// the kestrel”, hibánál a szörny mezőjére vagy mellé esik, „the dagger misses the kestrel”; a köteg minden dobással eggyel kevesebb;
// a bájital találata „you hit the kestrel”, illetve „you missed the kestrel”; a tesztfolyosó világos (a szobák nincsenek beállítva),
// ezért a játékos látja a kestrelt; a szörnyhöz érő dobás a futást (és ugyanígy a számprefixes ismétlést) megállítja
int test_throw_attack(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    save_test_program_screen();
    put_throw_scene();
    put_combat_monster(COMBAT_TEST_MONSTER, THROW_TEST_END_X, COMBAT_PLAYER_Y);
    struct Monster *monster = &game.monsters[0];
    monster->hit_points = THROW_ATTACK_TEST_HIT_POINTS;
    uint8_t daggers = give_test_item(ITEM_TYPE_WEAPON, WEAPON_DAGGER);
    get_item(daggers)->count = THROW_ATTACK_TEST_COUNT;

    bool ok = true;
    bool is_hit_seen = false;
    bool is_miss_seen = false;
    uint8_t tries = 0;
    while (!(is_hit_seen && is_miss_seen) && tries < THROW_ATTACK_TEST_TRIES_MAX) {
        // a hibás dobások tőrei a padlón maradnak: a szörny mezője és a mellette lévő mező legfeljebb egyet-egyet fogad
        free_item_list(&game.first_floor_item);
        set_map_character(THROW_TEST_END_X - 1, COMBAT_PLAYER_Y, CHAR_PASSAGE);
        set_map_character(THROW_TEST_END_X, COMBAT_PLAYER_Y, CHAR_PASSAGE);
        int16_t hit_points = monster->hit_points;
        uint8_t item_count = game.item_count;
        uint8_t count = get_item(daggers)->count;
        message_clear();
        start_running(THROW_STEP_X, THROW_STEP_Y, false);

        throw_item(daggers, THROW_STEP_X, THROW_STEP_Y);
        ok = ok && get_item(daggers)->count == count - 1 && (monster->flags & MONSTER_RUNNING) && !is_running();
        if (monster->hit_points < hit_points) {
            is_hit_seen = true;
            ok = ok && game.item_count == item_count && count_floor_items() == 0 &&
                 is_message_bar_text("The dagger hits the kestrel.");
        } else {
            is_miss_seen = true;
            uint8_t dagger = game.first_floor_item;
            ok = ok && game.item_count == item_count + 1 && count_floor_items() == 1 &&
                 get_item(dagger)->location.floor_position.x >= THROW_TEST_END_X - 1 &&
                 is_message_bar_text("The dagger misses the kestrel.");
        }
        tries++;
    }
    ok = ok && is_hit_seen && is_miss_seen;

    uint8_t potion = give_test_item(ITEM_TYPE_POTION, 0);
    message_clear();
    throw_item(potion, THROW_STEP_X, THROW_STEP_Y);
    ok = ok && (is_message_bar_text("You hit the kestrel.") || is_message_bar_text("You missed the kestrel."));

    message_clear();
    clear_combat_scene();
    restore_test_program_screen();
    return ok;
}

// a tárgynak álcázott xeroc megállítja a dobott tőrt (J12), pedig a jele járható: az első dobás leleplezi („wait! That's a xeroc!”),
// és a dobás ettől még lefut; előbb-utóbb el is találja; a hibás dobások tőrei a xeroc körül fekszenek, a mögötte lévő folyosó
// második mezőjén egy sem (oda csak az átrepülő tőr esne)
int test_throw_xeroc(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    save_test_program_screen();
    put_throw_scene();
    put_combat_tile(THROW_TEST_END_X + 1, COMBAT_PLAYER_Y);
    put_combat_tile(THROW_TEST_END_X + 2, COMBAT_PLAYER_Y);
    put_combat_monster('X', THROW_TEST_END_X, COMBAT_PLAYER_Y);
    struct Monster *xeroc = &game.monsters[0];
    xeroc->hit_points = THROW_ATTACK_TEST_HIT_POINTS;
    uint8_t daggers = give_test_item(ITEM_TYPE_WEAPON, WEAPON_DAGGER);
    get_item(daggers)->count = THROW_ATTACK_TEST_COUNT;

    bool ok = xeroc->disguise != 'X';
    message_clear();
    throw_item(daggers, THROW_STEP_X, THROW_STEP_Y);
    ok = ok && xeroc->disguise == 'X' && does_message_bar_start_with("Wait! That's a xeroc! The dagger");

    uint8_t tries = 1;
    while (xeroc->hit_points == THROW_ATTACK_TEST_HIT_POINTS && tries < THROW_ATTACK_TEST_TRIES_MAX) {
        throw_item(daggers, THROW_STEP_X, THROW_STEP_Y);
        tries++;
    }
    ok = ok &&
        xeroc->hit_points < THROW_ATTACK_TEST_HIT_POINTS &&
        find_floor_item_at(THROW_TEST_END_X + 2, COMBAT_PLAYER_Y) == NO_ITEM;

    message_clear();
    clear_combat_scene();
    restore_test_program_screen();
    return ok;
}

// ezen a szinten a dobott tőr mindig talál
#define THROW_CONFUSION_TEST_LEVEL  EXPERIENCE_LEVEL_MAX

// a tőr dobása jobbra, a sáv törlésével előtte
static void throw_right(uint8_t daggers)
{
    message_clear();
    throw_item(daggers, THROW_STEP_X, THROW_STEP_Y);
}

// a monster confusion után az első dobott találat összezavarja a folyosó végén álló kestrelt, és elsüti a CANHUH-t, ugyanúgy, mint
// a közelharc (7.1): a három üzenet („the dagger hits the kestrel”, „your hands stop glowing red”, „the kestrel appears confused”)
// nem fér a sávba, a tesztprogramban a --More-- nem vár, így az utolsó látszik; a második találat már nem zavar össze, üzenete sincs;
// vakon a szörny „something”, és a „confused” üzenet elmarad, így a kéz üzenete is látszik; a denevérre dobott bájitalnál mindhárom
// üzenet elfér, és egyszerre látszik
int test_throw_monster_confusion(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    save_test_program_screen();
    put_throw_scene();
    game.player.experience_level = THROW_CONFUSION_TEST_LEVEL;
    put_combat_monster(COMBAT_TEST_MONSTER, THROW_TEST_END_X, COMBAT_PLAYER_Y);
    struct Monster *monster = &game.monsters[0];
    monster->hit_points = THROW_ATTACK_TEST_HIT_POINTS;
    uint8_t daggers = give_test_item(ITEM_TYPE_WEAPON, WEAPON_DAGGER);
    get_item(daggers)->count = THROW_ATTACK_TEST_COUNT;

    game.can_confuse_monster = true;
    throw_right(daggers);
    bool ok =
        (monster->flags & MONSTER_CONFUSED) &&
        !game.can_confuse_monster &&
        is_message_bar_text("The kestrel appears confused.");

    monster->flags &= ~MONSTER_CONFUSED;
    throw_right(daggers);
    ok = ok && !(monster->flags & MONSTER_CONFUSED) && is_message_bar_text("The dagger hits the kestrel.");

    game.can_confuse_monster = true;
    game.timers[TIMER_BLINDNESS] = 1;
    throw_right(daggers);
    ok = ok &&
        (monster->flags & MONSTER_CONFUSED) &&
        is_message_bar_text("The dagger hits something. Your hands stop glowing red.");
    game.timers[TIMER_BLINDNESS] = 0;

    // a denevérre dobott bájital rövidebb üzenetei együtt is elférnek a sávban: a találat, a kéz és a „confused” üzenete egyszerre látszik
    put_throw_scene();
    game.player.experience_level = THROW_CONFUSION_TEST_LEVEL;
    put_combat_monster('B', THROW_TEST_END_X, COMBAT_PLAYER_Y);
    game.monsters[0].hit_points = THROW_ATTACK_TEST_HIT_POINTS;
    uint8_t potion = give_test_item(ITEM_TYPE_POTION, 0);
    game.can_confuse_monster = true;
    throw_right(potion);
    ok = ok &&
        (game.monsters[0].flags & MONSTER_CONFUSED) &&
        is_message_bar_text("You hit the bat. Your hands stop glowing red. The bat appears confused.");

    message_clear();
    clear_combat_scene();
    restore_test_program_screen();
    return ok;
}

// a repülés kirajzolásának tesztjéhez: a tesztfolyosó, és a játékos csomagjában egyetlen tőr; az indexe
static uint8_t put_animation_test_scene(void)
{
    put_throw_scene();
    uint8_t dagger = give_test_item(ITEM_TYPE_WEAPON, WEAPON_DAGGER);
    get_item(dagger)->count = 1;
    return dagger;
}

// a tőr dobása jobbra; az eltelt képkockák száma, a térkép előtte függő változásainak kirajzolása nélkül
static uint16_t count_throw_frames(uint8_t dagger)
{
    show_map_changes();
    uint16_t start = get_frame_count_16();
    throw_item(dagger, THROW_STEP_X, THROW_STEP_Y);
    return get_frame_count_16() - start;
}

// a látható repülés mezőnként THROW_ANIMATION_STEP_FRAMES képkockát vár; a dobás közben legfeljebb ennyivel több telik el
#define ANIMATION_TEST_FRAME_TOLERANCE  2

// a tőr a tesztfolyosó THROW_TEST_LENGTH mezőjén át repül (7.4, 10.6): ha ezek láthatók, a nézőablakban és az üzenetsáv alatt
// vannak, mezőnként THROW_ANIMATION_STEP_FRAMES képkockát vár, utána a sor a látott térképet mutatja; vakon, a nézőablakon kívül,
// az üzenetsáv alatt és jump_to_run_end melletti futás közben nem vár
int test_throw_animation(uint16_t i)
{
    save_test_program_screen();
    uint16_t animated_frames = THROW_TEST_LENGTH * THROW_ANIMATION_STEP_FRAMES;

    uint16_t frames = count_throw_frames(put_animation_test_scene());
    bool ok = frames >= animated_frames && frames <= animated_frames + ANIMATION_TEST_FRAME_TOLERANCE;
    for (uint8_t x = 0; x < VIEW_WINDOW_WIDTH; x++) {
        if (get_screen_character(x, COMBAT_PLAYER_Y) != get_seen_character(x + game.view_window_x, COMBAT_PLAYER_Y)) {
            ok = false;
        }
    }

    uint8_t dagger = put_animation_test_scene();
    game.timers[TIMER_BLINDNESS] = 1;
    ok = ok && count_throw_frames(dagger) <= ANIMATION_TEST_FRAME_TOLERANCE;
    game.timers[TIMER_BLINDNESS] = 0;

    // a nézőablak a tesztfolyosótól jobbra
    dagger = put_animation_test_scene();
    uint8_t view_window_x = game.view_window_x;
    game.view_window_x = THROW_TEST_END_X + 1;
    ok = ok && count_throw_frames(dagger) <= ANIMATION_TEST_FRAME_TOLERANCE;
    game.view_window_x = view_window_x;

    dagger = put_animation_test_scene();
    set_map_first_visible_row(COMBAT_PLAYER_Y + 1);
    ok = ok && count_throw_frames(dagger) <= ANIMATION_TEST_FRAME_TOLERANCE;
    set_map_first_visible_row(MAP_TOP_ROW);

    dagger = put_animation_test_scene();
    uint8_t option_flags = options.flags;
    options.flags |= OPTION_JUMP_TO_RUN_END;
    start_running(THROW_STEP_X, THROW_STEP_Y, false);
    ok = ok && count_throw_frames(dagger) <= ANIMATION_TEST_FRAME_TOLERANCE;
    stop_running();
    options.flags = option_flags;

    message_clear();
    clear_combat_scene();
    restore_test_program_screen();
    return ok;
}

// a kestrel a gyűrűs inges játékost a képletből számolt eséllyel találja el: a cselekvőképest most 7/20, a cselekvésképtelent
// a +4 miatt 11/20 eséllyel; találatnál a sebzés a típus egyetlen szegmense (a szörny erejének sebzésbónusza 0), hibánál nincs sebzés
static bool monster_hit_rate_valid(bool is_player_unable_to_act)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    int16_t hit_bonus = strength_hit_bonus[MONSTER_STRENGTH];
    if (is_player_unable_to_act) {
        game.turns_unable_to_act = 1;
        hit_bonus += INACTIVE_DEFENDER_HIT_BONUS;
    }
    const struct MonsterType *type_data = &monster_types[COMBAT_TEST_MONSTER - 'A'];
    const struct DamageSegment *segment = &type_data->damage[0];
    int16_t damage_bonus = strength_damage_bonus[MONSTER_STRENGTH];
    int16_t damage_min = calculate_damage_limit(segment->dice + damage_bonus);
    int16_t damage_max = calculate_damage_limit(segment->dice * segment->sides + damage_bonus);
    bool ok = type_data->damage_segment_count == 1;
    uint16_t hits = 0;

    for (uint16_t swing = 0; swing < COMBAT_TEST_SWINGS; swing++) {
        game.player.hit_points = game.player.max_hit_points;
        bool did_hit = roll_monster_attack(monster);
        int16_t damage = game.player.max_hit_points - game.player.hit_points;
        if (did_hit) {
            hits++;
            if (damage < damage_min || damage > damage_max) {
                ok = false;
            }
        } else if (damage != 0) {
            ok = false;
        }
    }

    uint16_t expected = calculate_expected_hits(COMBAT_TEST_SWINGS, hit_bonus, monster->experience_level, calculate_player_armor());
    if (!is_hit_count_close(hits, expected, COMBAT_TEST_SWINGS)) {
        ok = false;
    }

    clear_combat_scene();
    return ok;
}

int test_monster_hit_rate(uint16_t i)
{
    return monster_hit_rate_valid(false) && monster_hit_rate_valid(true);
}

// a szörnyre lépő játékos helyben marad és megtámadja: a lépés időt visz, a szörny felébred, a futás megáll
int test_move_attack(uint16_t i)
{
    struct Monster *monster = put_combat_scene();
    bool ok = !(monster->flags & MONSTER_RUNNING);

    start_running(COMBAT_MONSTER_X - COMBAT_PLAYER_X, COMBAT_MONSTER_Y - COMBAT_PLAYER_Y, false);
    bool took_time = move_player(COMBAT_MONSTER_X - COMBAT_PLAYER_X, COMBAT_MONSTER_Y - COMBAT_PLAYER_Y);

    ok = ok &&
        took_time &&
        game.player.x == COMBAT_PLAYER_X &&
        game.player.y == COMBAT_PLAYER_Y &&
        monster->x == COMBAT_MONSTER_X &&
        monster->y == COMBAT_MONSTER_Y &&
        (monster->flags & MONSTER_RUNNING) &&
        !is_running();

    clear_combat_scene();
    return ok;
}

#define MONSTER_ATTACK_TEST_TURNS       20      // ennyi körön át támad a kestrel; a rögzített maggal közben biztosan talál
#define MONSTER_ATTACK_TEST_HIT_POINTS  1000    // a játékos HP-ja, hogy a körök alatt ne fogyjon el

// az ébren lévő, szomszédos szörny a szörnyek körében helyben marad és támad: a játékos futása megáll, a HP-ja csökken
int test_monster_attack(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    game.player.max_hit_points = MONSTER_ATTACK_TEST_HIT_POINTS;
    game.player.hit_points = MONSTER_ATTACK_TEST_HIT_POINTS;
    start_monster_running(monster);

    start_running(COMBAT_PLAYER_X - COMBAT_MONSTER_X, COMBAT_PLAYER_Y - COMBAT_MONSTER_Y, false);
    move_monsters();
    bool ok = !is_running();

    for (uint8_t turn = 1; turn < MONSTER_ATTACK_TEST_TURNS; turn++) {
        move_monsters();
    }

    ok = ok &&
        monster->x == COMBAT_MONSTER_X &&
        monster->y == COMBAT_MONSTER_Y &&
        game.player.hit_points < MONSTER_ATTACK_TEST_HIT_POINTS;

    clear_combat_scene();
    return ok;
}

#define FIGHT_TEST_ROUNDS_MAX  50               // a HP-határ ennyi körön belül leállítja a harcot (rögzített maggal)
#define FIGHT_TEST_HIT_POINTS  1000             // ennyi HP mellett a HP-határ nem állítja le a harcot, és a célpont sem fogy el

#define FIGHT_STEP_X  (COMBAT_MONSTER_X - COMBAT_PLAYER_X)
#define FIGHT_STEP_Y  (COMBAT_MONSTER_Y - COMBAT_PLAYER_Y)

static bool has_fight_target(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        if (get_monster(index)->flags & MONSTER_TARGET) return true;
    }
    return false;
}

// szabálytalan átlónál a látott szörny ellen sem indul harc, és nem telik idő (J15)
int test_fight_diagonal(uint16_t i)
{
    put_combat_player();
    // a sarok egyik mezője járható, így a szörny látszik, a másik kő, így az átló szabálytalan
    put_combat_tile(COMBAT_PLAYER_X + 1, COMBAT_PLAYER_Y);
    struct Monster *monster = put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_PLAYER_X + 1, COMBAT_PLAYER_Y + 1);

    bool took_time = start_fight(1, 1, false);
    bool ok =
        is_monster_visible(monster) &&
        !took_time &&
        !is_fighting() &&
        !has_fight_target() &&
        !(monster->flags & MONSTER_RUNNING);

    clear_combat_scene();
    return ok;
}

// a nem látott (láthatatlan) szörny ellen nem indul harc, „I see no monster there”, és nem telik idő; szörnyérzékeléssel igen; az
// időzítők itt nem ketyegnek
int test_fight_detected_target(uint16_t i)
{
    put_combat_player();
    put_combat_monster(MONSTER_NAME_TEST_INVISIBLE, COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    struct Monster *phantom = &game.monsters[0];
    phantom->hit_points = FIGHT_TEST_HIT_POINTS;
    phantom->max_hit_points = FIGHT_TEST_HIT_POINTS;

    message_clear();
    bool ok = !start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, false) && !is_fighting() && is_message_bar_text("I see no monster there.");

    game.timers[TIMER_MONSTER_DETECTION] = 1;
    ok = ok && start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, false) && is_fighting() && (phantom->flags & MONSTER_TARGET);
    stop_fight();
    game.timers[TIMER_MONSTER_DETECTION] = 0;

    message_clear();
    clear_combat_scene();
    return ok;
}

// új játékhoz a kamikaze f-harc és a futás leáll, és a célpont jelölése törlődik
int test_command_state_reset(uint16_t i)
{
    struct Monster *monster = put_combat_scene();
    monster->hit_points = FIGHT_TEST_HIT_POINTS;

    bool ok = start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, true) && is_fighting();
    reset_command_state();
    ok = ok && !is_fighting() && !(monster->flags & MONSTER_TARGET);
    start_running(FIGHT_STEP_X, FIGHT_STEP_Y, false);
    ok = ok && is_running();
    reset_command_state();
    ok = ok && !is_running();

    clear_combat_scene();
    return ok;
}

// a harc addig tart, amíg a játékos HP-ja a harc legnagyobb egyszeri sebzése fölött van, utána véget ér, és nem marad jelölt célpont (J23);
// kamikaze harcban a HP-határ nem számít: a harc a határ elérése után is tart (a teszt itt megáll, mielőtt a játékos meghalna)
static bool fight_hit_limit_valid(bool is_kamikaze)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    monster->hit_points = FIGHT_TEST_HIT_POINTS;

    bool ok = start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, is_kamikaze) && is_fighting() && (monster->flags & MONSTER_TARGET);
    bool has_reached_limit = false;
    int16_t max_hit = 0;
    uint8_t round = 0;

    while (is_fighting() && round < FIGHT_TEST_ROUNDS_MAX) {
        if (game.player.hit_points <= max_hit) {
            has_reached_limit = true;
            break;
        }
        int16_t hit_points_before = game.player.hit_points;
        move_monsters();
        int16_t damage = hit_points_before - game.player.hit_points;
        if (damage > max_hit) {
            max_hit = damage;
        }
        if (is_fighting()) {
            take_fight_step();
        }
        round++;
    }

    if (is_kamikaze) {
        ok = ok && has_reached_limit && is_fighting() && (monster->flags & MONSTER_TARGET);
        stop_fight();
    } else {
        ok = ok && !has_reached_limit && !is_fighting() && game.player.hit_points <= max_hit;
    }
    // a harcot a HP-határ állította le (vagy a kamikaze még tart), nem a játékos halála
    ok = ok && !is_player_dead() && !has_fight_target();

    clear_combat_scene();
    return ok;
}

int test_fight_hit_limit(uint16_t i)
{
    return fight_hit_limit_valid(false) && fight_hit_limit_valid(true);
}

// más szörny támadása véget vet a harcnak
int test_fight_other_attack(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *target = put_combat_scene();
    target->hit_points = FIGHT_TEST_HIT_POINTS;
    game.player.max_hit_points = FIGHT_TEST_HIT_POINTS;
    game.player.hit_points = FIGHT_TEST_HIT_POINTS;
    // a másik szörny a játékos bal oldalán; később jött létre, így a célpont előtt cselekszik
    struct Monster *other = put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_PLAYER_X - 1, COMBAT_PLAYER_Y);
    start_monster_running(other);

    bool ok = start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, false) && is_fighting();
    move_monsters();
    ok = ok && !is_fighting() && !has_fight_target();

    clear_combat_scene();
    return ok;
}

// az elmozduló célpont véget vet a harcnak: a zavarodott kestrel előbb-utóbb ellép a játékos mellől
int test_fight_target_moves(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    monster->hit_points = FIGHT_TEST_HIT_POINTS;
    monster->flags |= MONSTER_CONFUSED;
    game.player.max_hit_points = FIGHT_TEST_HIT_POINTS;
    game.player.hit_points = FIGHT_TEST_HIT_POINTS;
    // szabad mezők a kestrel körül, hogy elléphessen
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            put_combat_tile(COMBAT_MONSTER_X + offset_x, COMBAT_MONSTER_Y + offset_y);
        }
    }

    bool ok = start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, false);
    bool has_moved = false;
    uint8_t round = 0;
    while (!has_moved && round < FIGHT_TEST_ROUNDS_MAX) {
        // amíg a célpont a helyén van, a harc tart
        if (!is_fighting()) {
            ok = false;
        }
        move_monsters();
        has_moved = monster->x != COMBAT_MONSTER_X || monster->y != COMBAT_MONSTER_Y;
        if (is_fighting()) {
            take_fight_step();
        }
        round++;
    }
    ok = ok && has_moved && !is_fighting() && !has_fight_target();

    clear_combat_scene();
    return ok;
}

#define KILL_TEST_TRIES_MAX      100            // ennyi ütésen belül a játékos biztosan eltalálja a szörnyet (rögzített maggal)
#define EXPERIENCE_CAP           16777215UL     // az XP telítési határa (num.c, capped_add)

// a szörnyre lépő játékos addig üt, amíg a szörny meg nem hal: a szörny kikerül a táblából, a mezőjén nincs TILE_MONSTER bit,
// és az alatta lévő jel látszik; a játékos helyben marad, és megkapja az XP-t, amely a határon telítődik, és a legnagyobb szintet adja
int test_monster_kill(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    monster->hit_points = 1;
    uint8_t character_below = monster->character_below;
    game.player.experience = EXPERIENCE_CAP - 1;

    uint8_t tries = 0;
    while (game.monster_count > 0 && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }

    bool ok =
        game.monster_count == 0 &&
        !(get_map_flags(COMBAT_MONSTER_X, COMBAT_MONSTER_Y) & TILE_MONSTER) &&
        get_seen_character(COMBAT_MONSTER_X, COMBAT_MONSTER_Y) == character_below &&
        game.player.x == COMBAT_PLAYER_X &&
        game.player.y == COMBAT_PLAYER_Y &&
        game.player.experience == EXPERIENCE_CAP &&
        game.player.experience_level == EXPERIENCE_LEVEL_MAX;

    clear_combat_scene();
    return ok;
}

#define DROP_TEST_ITEM_COUNT  3

static const uint8_t drop_test_item_types[DROP_TEST_ITEM_COUNT] = { ITEM_TYPE_POTION, ITEM_TYPE_SCROLL, ITEM_TYPE_FOOD };

// a tábla első szörnyének csomagjába egy bájital, egy tekercs és egy étel; a rekord címe a táblából (README, Oscar64-hibák, 8.)
static void give_drop_test_items(void)
{
    for (uint8_t i = 0; i < DROP_TEST_ITEM_COUNT; i++) {
        uint8_t index = create_item(drop_test_item_types[i], 0);
        insert_item_after(&game.monsters[0].first_pack_item, NO_ITEM, index);
    }
}

// a játékos a jobb oldali szomszédját (a tábla első szörnyét) üti, amíg meg nem hal
static void kill_drop_test_monster(void)
{
    game.monsters[0].hit_points = 1;
    uint8_t monster_count = game.monster_count;
    uint8_t tries = 0;
    while (game.monster_count == monster_count && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }
}

// a szörny körüli 3×3 mind folyosó: a tárgyai különböző mezőkre esnek ezen belül, a játékosé kivételével; a sötét folyosón
// a játékos mellettieket látja, ezek kirajzolódnak, a távolabbiak nem
static bool are_dropped_items_scattered(void)
{
    put_combat_scene();
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            put_combat_tile(COMBAT_MONSTER_X + offset_x, COMBAT_MONSTER_Y + offset_y);
        }
    }
    clear_seen_map();
    give_drop_test_items();
    kill_drop_test_monster();
    if (game.monster_count != 0) return false;

    uint8_t count = 0;
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        uint8_t x = item->location.floor_position.x;
        uint8_t y = item->location.floor_position.y;
        if (x < COMBAT_MONSTER_X - 1 || x > COMBAT_MONSTER_X + 1 || y < COMBAT_MONSTER_Y - 1 || y > COMBAT_MONSTER_Y + 1) return false;
        if (x == game.player.x && y == game.player.y) return false;

        uint8_t character = get_item_character(item->type);
        if (get_map_character(x, y) != character) return false;
        uint8_t expected_seen_character = is_tile_visible(x, y) ? character : CHAR_SOLID_ROCK;
        if (get_seen_character(x, y) != expected_seen_character) return false;
        count++;
    }
    return count == DROP_TEST_ITEM_COUNT;
}

// csak a haldokló mezője és egy másik szörnyé szabad: két tárgy ezekre esik, a harmadik elvész; a másik szörny alatti jel
// a tárgyé lesz, a haldokló mezőjén a kivétel után a tárgy jele látszik
static bool are_dropped_items_under_monsters(void)
{
    put_combat_scene();
    put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_MONSTER_X, COMBAT_MONSTER_Y - 1);
    give_drop_test_items();
    uint8_t item_count = game.item_count;
    kill_drop_test_monster();
    if (game.monster_count != 1 || game.item_count != item_count - 1) return false;

    uint8_t own_item = find_floor_item_at(COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    uint8_t other_item = find_floor_item_at(COMBAT_MONSTER_X, COMBAT_MONSTER_Y - 1);
    if (own_item == NO_ITEM || other_item == NO_ITEM) return false;
    if (get_seen_character(COMBAT_MONSTER_X, COMBAT_MONSTER_Y) != get_item_character(get_item(own_item)->type)) return false;
    return game.monsters[0].character_below == get_item_character(get_item(other_item)->type);
}

int test_monster_drops(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    bool ok =
        are_dropped_items_scattered() &&
        are_dropped_items_under_monsters();

    clear_combat_scene();
    return ok;
}

// a középső szörny kivétele után a többi sorrendje marad, a kivett mezőjén nincs TILE_MONSTER bit, és a bitek a táblával egyeznek
int test_monster_removal(uint16_t i)
{
    put_combat_player();
    put_combat_monster('A', COMBAT_PLAYER_X + 2, COMBAT_PLAYER_Y);
    put_combat_monster('B', COMBAT_PLAYER_X + 3, COMBAT_PLAYER_Y);
    put_combat_monster('C', COMBAT_PLAYER_X + 4, COMBAT_PLAYER_Y);

    // a rekord címe a táblából (README, Oscar64-hibák, 8.)
    remove_monster(&game.monsters[1]);

    bool ok =
        game.monster_count == 2 &&
        get_monster(1)->type == 'A' &&
        get_monster(2)->type == 'C' &&
        get_monster(2)->x == COMBAT_PLAYER_X + 4 &&
        !(get_map_flags(COMBAT_PLAYER_X + 3, COMBAT_PLAYER_Y) & TILE_MONSTER) &&
        are_monster_tiles_valid();

    clear_combat_scene();
    return ok;
}

// a kamikaze f-harc a célpont halálával véget ér
int test_fight_target_death(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    monster->hit_points = 1;
    game.player.max_hit_points = FIGHT_TEST_HIT_POINTS;
    game.player.hit_points = FIGHT_TEST_HIT_POINTS;

    start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, true);
    uint8_t round = 0;
    while (is_fighting() && round < FIGHT_TEST_ROUNDS_MAX) {
        move_monsters();
        if (is_fighting()) {
            take_fight_step();
        }
        round++;
    }
    bool ok = !is_fighting() && game.monster_count == 0;

    clear_combat_scene();
    return ok;
}

// az XP-hez igazított szint a várt, és a max. HP és a HP ugyanannyival nő: szintenként egy kockányival
static bool experience_level_valid(uint8_t start_level, uint32_t experience, uint8_t expected_level)
{
    init_player();
    game.player.experience_level = start_level;
    game.player.experience = experience;
    int16_t max_hit_points_before = game.player.max_hit_points;
    int16_t hit_points_before = game.player.hit_points;

    update_experience_level();

    uint8_t gained_levels = expected_level - start_level;
    int16_t gain = game.player.max_hit_points - max_hit_points_before;
    return
        game.player.experience_level == expected_level &&
        game.player.hit_points - hit_points_before == gain &&
        gain >= gained_levels &&
        gain <= gained_levels * LEVEL_UP_HIT_DIE_SIDES;
}

// a küszöbök (xp_next) és a szintlépés: a küszöb alatt marad, a küszöbön lép; 45 XP-vel az 1.-ről a 4.-re;
// a legnagyobb szint 21; lejjebb nem visz
int test_experience_levels(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;

    bool ok =
        experience_thresholds[0] == 10 &&
        experience_thresholds[EXPERIENCE_THRESHOLD_COUNT - 1] == 8000000 &&
        experience_level_valid(1, 9, 1) &&
        experience_level_valid(1, 10, 2) &&
        experience_level_valid(1, 45, 4) &&
        experience_level_valid(1, experience_thresholds[EXPERIENCE_THRESHOLD_COUNT - 1] - 1, EXPERIENCE_LEVEL_MAX - 1) &&
        experience_level_valid(1, experience_thresholds[EXPERIENCE_THRESHOLD_COUNT - 1], EXPERIENCE_LEVEL_MAX) &&
        experience_level_valid(1, EXPERIENCE_CAP, EXPERIENCE_LEVEL_MAX) &&
        experience_level_valid(4, 5, 4);

    init_player();
    return ok;
}

#define SPECIAL_TEST_HIT_POINTS     1000        // a játékos HP-ja és max. HP-ja, hogy a sebzés és a szívás ne ölje meg
#define SPECIAL_TEST_ATTACKS_MAX    1000        // ennyi támadáson belül a várt hatás biztosan bekövetkezik (rögzített maggal)
#define CANCELLED_TEST_ATTACKS      200         // ennyi támadásból a kikapcsolt Ice monster biztosan talál is (rögzített maggal)
#define VAMPIRE_TEST_ATTACKS        2000        // ennyi támadásból mérve a szívás arányát
#define WRAITH_TEST_LEVEL           3           // a Wraith ezt a szintet szívja le lépésenként

// a kezdőértékű játékos SPECIAL_TEST_HIT_POINTS HP-val, és mellette egy type típusú szörny;
// a szörny rekordja a tesztekben a táblából jön (README, Oscar64-hibák, 8.)
static void put_special_attack_scene(uint8_t type)
{
    put_combat_player();
    game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
    game.player.max_hit_points = SPECIAL_TEST_HIT_POINTS;
    put_combat_monster(type, COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
}

// az Ice monster találata nem sebez, és FREEZE_TURNS_MIN..FREEZE_TURNS_MIN + FREEZE_TURNS_RANDOM - 1 körre megfagyasztja
// a játékost; a fagyott körök összeadódnak, és HYPOTHERMIA_TURNS fölött a játékos megfagy; a kikapcsolt Ice monster nem fagyaszt
int test_ice_monster(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('I');
    bool ok = true;

    uint16_t attacks = 0;
    while (!is_player_dead() && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        uint8_t turns_before = game.turns_unable_to_act;
        bool did_hit = attack_player(&game.monsters[0]);
        uint8_t added_turns = game.turns_unable_to_act - turns_before;
        if (did_hit) {
            if (added_turns < FREEZE_TURNS_MIN || added_turns >= FREEZE_TURNS_MIN + FREEZE_TURNS_RANDOM) {
                ok = false;
            }
        } else if (added_turns != 0) {
            ok = false;
        }
        if (game.player.hit_points != SPECIAL_TEST_HIT_POINTS) {
            ok = false;
        }
        attacks++;
    }
    ok = ok &&
        is_player_dead() &&
        get_death_cause() == DEATH_CAUSE_HYPOTHERMIA &&
        game.turns_unable_to_act > HYPOTHERMIA_TURNS &&
        game.turns_unable_to_act < HYPOTHERMIA_TURNS + FREEZE_TURNS_MIN + FREEZE_TURNS_RANDOM;

    put_special_attack_scene('I');
    game.monsters[0].flags |= MONSTER_CANCELLED;
    uint16_t hits = 0;
    for (uint16_t attack = 0; attack < CANCELLED_TEST_ATTACKS; attack++) {
        if (attack_player(&game.monsters[0])) {
            hits++;
        }
    }
    ok = ok && hits > 0 && game.turns_unable_to_act == 0;

    clear_combat_scene();
    return ok;
}

// a Vampire szívása csak találatnál jön, a találatok VAMPIRE_DRAIN_CHANCE százalékában (±5 százalékpont), és a max. HP-t
// 1..VAMPIRE_DRAIN_SIDES-szal csökkenti; ha a max. HP elfogy, a szívás megöli a játékost, akkor is, ha a HP-ja még bőven van
int test_vampire(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('V');
    bool ok = true;
    uint16_t hits = 0;
    uint16_t drains = 0;

    for (uint16_t attack = 0; attack < VAMPIRE_TEST_ATTACKS; attack++) {
        game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
        game.player.max_hit_points = SPECIAL_TEST_HIT_POINTS;
        bool did_hit = attack_player(&game.monsters[0]);
        int16_t drained = SPECIAL_TEST_HIT_POINTS - game.player.max_hit_points;
        if (did_hit) {
            hits++;
        }
        if (drained != 0) {
            drains++;
            if (!did_hit || drained < 1 || drained > VAMPIRE_DRAIN_SIDES) {
                ok = false;
            }
        }
    }
    uint16_t expected = (uint32_t)hits * VAMPIRE_DRAIN_CHANCE / 100;
    uint16_t tolerance = hits / 20;
    ok = ok && drains + tolerance >= expected && drains <= expected + tolerance;

    game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
    game.player.max_hit_points = 1;
    uint16_t attacks = 0;
    while (!is_player_dead() && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        attack_player(&game.monsters[0]);
        attacks++;
    }
    ok = ok &&
        is_player_dead() &&
        get_death_cause() == 'V' &&
        game.player.max_hit_points <= 0 &&
        game.player.hit_points > 0;

    clear_combat_scene();
    return ok;
}

// a Wraith szintszívása egy szinttel lejjebb visz, az XP az új szint alsó küszöbére áll, és a max. HP 1..WRAITH_DRAIN_SIDES-szal
// csökken; a következő kis XP-szerzés nem adja vissza a szintet (J2); az 1. szinten 0 XP-vel a következő szívás halálos
int test_wraith(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('W');
    game.player.experience_level = WRAITH_TEST_LEVEL;
    game.player.experience = experience_thresholds[WRAITH_TEST_LEVEL - 2] + 5;
    bool ok = true;
    uint8_t drains = 0;

    uint16_t attacks = 0;
    while (!is_player_dead() && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        uint8_t level_before = game.player.experience_level;
        game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
        game.player.max_hit_points = SPECIAL_TEST_HIT_POINTS;
        attack_player(&game.monsters[0]);
        attacks++;
        if (is_player_dead()) break;

        int16_t drained = SPECIAL_TEST_HIT_POINTS - game.player.max_hit_points;
        if (game.player.experience_level == level_before) {
            if (drained != 0) {
                ok = false;
            }
            continue;
        }
        drains++;
        if (drained < 1 || drained > WRAITH_DRAIN_SIDES || game.player.experience_level != level_before - 1) {
            ok = false;
        }
        if (game.player.experience_level == 1) {
            ok = ok && game.player.experience == 0;
        } else {
            ok = ok && game.player.experience == experience_thresholds[game.player.experience_level - 2];
            // egy XP-vel a szint nem jön vissza (J2)
            game.player.experience++;
            update_experience_level();
            ok = ok && game.player.experience_level == level_before - 1;
        }
    }
    ok = ok &&
        drains == WRAITH_TEST_LEVEL - 1 &&
        is_player_dead() &&
        get_death_cause() == 'W';

    clear_combat_scene();
    return ok;
}

#define RATTLESNAKE_TEST_ATTACKS  2000          // ennyi támadásból mérve az erőcsökkenés arányát
#define RATTLESNAKE_TEST_LEVEL    9             // a mentődobás a 9. szinten könnyebb: a cél 4-gyel kisebb

// a rattlesnake marása (találata) a level szintű játékos erejét a sikertelen mérgezés elleni mentődobásnál eggyel csökkenti:
// a találatok (POISON_SAVE_TARGET − level / 2 − 1) / 20 részénél (±5 százalékpont); a legnagyobb erő nem változik
static bool rattlesnake_bite_rate_valid(uint8_t level)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('R');
    game.player.experience_level = level;
    bool ok = true;
    uint16_t hits = 0;
    uint16_t weakenings = 0;

    for (uint16_t attack = 0; attack < RATTLESNAKE_TEST_ATTACKS; attack++) {
        game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
        game.player.strength = INITIAL_STRENGTH;
        bool did_hit = attack_player(&game.monsters[0]);
        if (did_hit) {
            hits++;
        }
        if (game.player.strength != INITIAL_STRENGTH) {
            weakenings++;
            if (!did_hit || game.player.strength != INITIAL_STRENGTH - 1) {
                ok = false;
            }
        }
    }
    uint16_t expected = (uint32_t)hits * (POISON_SAVE_TARGET - level / 2 - 1) / SAVING_THROW_SIDES;
    uint16_t tolerance = hits / 20;
    ok = ok &&
        weakenings + tolerance >= expected &&
        weakenings <= expected + tolerance &&
        game.max_strength == INITIAL_STRENGTH;

    clear_combat_scene();
    return ok;
}

// sustain strength gyűrűvel a marás nem csökkenti az erőt; a sikertelen mentődobásnál „a bite momentarily weakens you” az utolsó üzenet
static bool is_sustained_bite_valid(void)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('R');
    put_test_ring(HAND_LEFT, RING_SUSTAIN_STRENGTH, 0);
    bool ok = true;
    uint16_t weakenings = 0;

    for (uint16_t attack = 0; attack < RATTLESNAKE_TEST_ATTACKS; attack++) {
        game.player.hit_points = SPECIAL_TEST_HIT_POINTS;
        attack_player(&game.monsters[0]);
        if (game.player.strength != INITIAL_STRENGTH) {
            ok = false;
        }
        message_clear();
        repeat_last_message();
        if (does_message_bar_start_with("A bite momentarily weakens you.")) {
            weakenings++;
        }
    }
    message_clear();
    clear_combat_scene();
    return ok && weakenings > 0;
}

int test_rattlesnake(uint16_t i)
{
    return rattlesnake_bite_rate_valid(1) && rattlesnake_bite_rate_valid(RATTLESNAKE_TEST_LEVEL) && is_sustained_bite_valid();
}

// az erő STRENGTH_MIN és STRENGTH_MAX között marad; a legnagyobb erő a növekedéssel nő, a csökkenéssel nem változik
int test_strength_change(uint16_t i)
{
    init_player();
    change_strength(2);
    bool ok = game.player.strength == INITIAL_STRENGTH + 2 && game.max_strength == INITIAL_STRENGTH + 2;
    change_strength(-5);
    ok = ok && game.player.strength == INITIAL_STRENGTH - 3 && game.max_strength == INITIAL_STRENGTH + 2;
    change_strength(-STRENGTH_MAX);
    ok = ok && game.player.strength == STRENGTH_MIN;
    change_strength(STRENGTH_MAX);
    ok = ok && game.player.strength == STRENGTH_MAX && game.max_strength == STRENGTH_MAX;

    // az add strength gyűrű a tárolt erőt nem változtatja, a gyűrűkkel számolt is STRENGTH_MIN és STRENGTH_MAX között marad, és
    // a legnagyobb erő a gyűrűk nélküli (J42)
    init_player();
    clear_item_table();
    put_test_ring(HAND_LEFT, RING_ADD_STRENGTH, 2);
    ok = ok && calculate_player_strength() == INITIAL_STRENGTH + 2 && game.player.strength == INITIAL_STRENGTH;
    change_strength(1);
    ok = ok && calculate_player_strength() == INITIAL_STRENGTH + 3 && game.max_strength == INITIAL_STRENGTH + 1;
    game.player.strength = STRENGTH_MAX;
    ok = ok && calculate_player_strength() == STRENGTH_MAX;
    put_test_ring(HAND_RIGHT, RING_ADD_STRENGTH, -1);
    ok = ok && calculate_player_strength() == STRENGTH_MAX;
    game.player.strength = STRENGTH_MIN;
    game.worn_rings[HAND_LEFT] = NO_ITEM;
    ok = ok && calculate_player_strength() == STRENGTH_MIN;

    clear_item_table();
    init_player();
    return ok;
}

#define FLYTRAP_TEST_ATTACKS  40               // ennyi támadásban a flytrap talál is és hibáz is, és a játékos még nem hal meg (rögzített maggal)

// attacks támadás a tábla első szörnyétől, a flytraptól; igaz, ha volt találat és hiba is, és mind a szabály szerint sebzett:
// találatnál a HP eggyel csökken, és a szorítás eggyel nő (a kikapcsolt flytrapnál egyik sem), hibánál a HP a szorításnyit csökken
static bool flytrap_attacks_valid(uint8_t attacks, bool is_cancelled)
{
    bool ok = true;
    uint8_t hits = 0;

    for (uint8_t attack = 0; attack < attacks; attack++) {
        int16_t hit_points_before = game.player.hit_points;
        uint8_t grip_before = game.flytrap_grip;
        bool did_hit = attack_player(&game.monsters[0]);
        int16_t damage = hit_points_before - game.player.hit_points;
        if (!did_hit) {
            ok = ok && damage == grip_before && game.flytrap_grip == grip_before;
        } else if (is_cancelled) {
            hits++;
            ok = ok && damage == 0 && game.flytrap_grip == grip_before;
        } else {
            hits++;
            ok = ok && damage == 1 && game.flytrap_grip == grip_before + 1;
        }
    }
    return ok && hits > 0 && hits < attacks;
}

// a Venus flytrap találata 0 kocka, de minden találata szorosabban fogja a játékost, és ez 1 HP-t visz; a mellé ütése
// a szorításnyit sebez, a kikapcsolt flytrapé is; a flytrap halála elengedi a játékost; ha a mellé ütés öl, a halál oka
// a flytrap; a szorítás 255-nél megáll
int test_flytrap(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('F');
    bool ok = flytrap_attacks_valid(FLYTRAP_TEST_ATTACKS, false);

    game.monsters[0].flags |= MONSTER_CANCELLED;
    ok = ok && flytrap_attacks_valid(FLYTRAP_TEST_ATTACKS, true) && !is_player_dead() && game.flytrap_grip > 0;

    game.monsters[0].hit_points = 1;
    uint8_t tries = 0;
    while (game.monster_count > 0 && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }
    ok = ok && game.monster_count == 0 && game.flytrap_grip == 0;

    put_special_attack_scene('F');
    game.flytrap_grip = UINT8_MAX;
    uint16_t attacks = 0;
    while (!is_player_dead() && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        attack_player(&game.monsters[0]);
        if (game.flytrap_grip != UINT8_MAX) {
            ok = false;
        }
        attacks++;
    }
    ok = ok && is_player_dead() && get_death_cause() == 'F';

    clear_combat_scene();
    return ok;
}

static bool is_player_at_start(void)
{
    return game.player.x == COMBAT_PLAYER_X && game.player.y == COMBAT_PLAYER_Y;
}

// a fogva tartott játékos (jobbra a flytrap, balra szabad mező, lent egy alvó kestrel, fent kőzet) helyben marad: a szabad mezőre,
// a kőzetbe és a kestrelre lépés is időbe kerül, a szabálytalan átló nem; a futás és az f-harc véget ér, és a kestrel nem kap ütést (J25);
// a flytrapra lépve megtámadja; a flytrap megölése után újra léphet
int test_flytrap_hold(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('F');
    put_combat_tile(COMBAT_PLAYER_X - 1, COMBAT_PLAYER_Y);
    put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_PLAYER_X, COMBAT_PLAYER_Y + 1);
    game.flytrap_grip = 1;

    bool ok =
        move_player(-1, 0) && is_player_at_start() &&
        move_player(0, -1) && is_player_at_start() &&
        !move_player(-1, -1) && is_player_at_start();

    // a futás lépése a move_player; a take_run_step itt az Oscar64 figyelmeztetését váltaná ki (README, Oscar64-hibák, 9.)
    start_running(-1, 0, false);
    ok = ok && move_player(-1, 0) && !is_running() && is_player_at_start();

    ok = ok &&
        start_fight(0, 1, false) &&
        !is_fighting() &&
        !has_fight_target() &&
        !(game.monsters[1].flags & MONSTER_RUNNING) &&
        is_player_at_start();

    ok = ok && move_player(FIGHT_STEP_X, FIGHT_STEP_Y) && (game.monsters[0].flags & MONSTER_RUNNING) && is_player_at_start();

    game.monsters[0].hit_points = 1;
    uint8_t tries = 0;
    while (find_monster_at(COMBAT_MONSTER_X, COMBAT_MONSTER_Y) != NO_MONSTER && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }
    ok = ok && game.flytrap_grip == 0 && move_player(-1, 0) && game.player.x == COMBAT_PLAYER_X - 1;

    clear_combat_scene();
    return ok;
}

// az álcázott xeroc megtámadása csak leleplezi: a jele 'X' lesz, felébred, nem sérül, a lépés időbe kerül, és a játékos helyben
// marad; a következő lépések már támadások; a xeroc saját támadása is leleplezi
int test_xeroc_reveal(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_combat_player();
    put_combat_monster('X', COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    struct Monster *xeroc = &game.monsters[0];
    xeroc->hit_points = FIGHT_TEST_HIT_POINTS;
    xeroc->max_hit_points = FIGHT_TEST_HIT_POINTS;

    bool ok =
        xeroc->disguise != 'X' &&
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y) &&
        xeroc->disguise == 'X' &&
        (xeroc->flags & MONSTER_RUNNING) &&
        xeroc->hit_points == FIGHT_TEST_HIT_POINTS &&
        is_player_at_start();

    uint8_t tries = 0;
    while (xeroc->hit_points == FIGHT_TEST_HIT_POINTS && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }
    ok = ok && xeroc->hit_points < FIGHT_TEST_HIT_POINTS;

    put_combat_player();
    put_combat_monster('X', COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    ok = ok && game.monsters[0].disguise != 'X';
    attack_player(&game.monsters[0]);
    ok = ok && game.monsters[0].disguise == 'X';

    // vakon nincs leleplezés: a játékos lépései normál támadások, és a xeroc támadása után is marad az álca; a vakság a próba alatt
    // nem jár le, mert az időzítők itt nem ketyegnek
    put_combat_player();
    put_combat_monster('X', COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    xeroc->hit_points = FIGHT_TEST_HIT_POINTS;
    xeroc->max_hit_points = FIGHT_TEST_HIT_POINTS;
    game.timers[TIMER_BLINDNESS] = 1;
    tries = 0;
    while (xeroc->hit_points == FIGHT_TEST_HIT_POINTS && tries < KILL_TEST_TRIES_MAX) {
        move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
        tries++;
    }
    ok = ok && xeroc->hit_points < FIGHT_TEST_HIT_POINTS && xeroc->disguise != 'X';
    attack_player(&game.monsters[0]);
    ok = ok && game.monsters[0].disguise != 'X';
    game.timers[TIMER_BLINDNESS] = 0;

    // hallucinálva a leleplezés üzenete „heavy! That's a nasty critter!”, és a jele azonnal egy véletlen betű
    put_combat_player();
    put_combat_monster('X', COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    draw_tile(COMBAT_MONSTER_X, COMBAT_MONSTER_Y, CHAR_POTION);
    game.timers[TIMER_HALLUCINATION] = 1;
    message_clear();
    move_player(FIGHT_STEP_X, FIGHT_STEP_Y);
    uint8_t revealed_character = get_seen_character(COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    ok = ok && game.monsters[0].disguise == 'X' && revealed_character >= 'A' && revealed_character <= 'Z';
    ok = ok && is_message_bar_text("Heavy! That's a nasty critter!");
    game.timers[TIMER_HALLUCINATION] = 0;
    message_clear();
    clear_seen_map();

    clear_combat_scene();
    return ok;
}

#define CONFUSED_TEST_TIMER_TURNS   1000        // a zavarodottság ideje: a teszt alatt nem jár le (az időzítők itt nem ketyegnek)
#define CONFUSED_TEST_STEPS         900         // ennyi zavarodott lépés a lépések eloszlásához
#define CONFUSED_TEST_TOLERANCE     (CONFUSED_TEST_STEPS / 20)
#define CONFUSED_BLOCKED_TEST_STEPS 100         // ennyi lépés a körülzárt játékossal; ennyin belül a xeroc mezőjére is lép (rögzített maggal)
#define CONFUSED_FIGHT_TEST_FIGHTS  20          // ennyi harcból legalább egy ellépő véletlen lépéssel ér véget (rögzített maggal)

// a zavarodott játékos a tesztmezőjén, körülötte a 3×3 mind folyosó
static void put_confused_scene(void)
{
    put_combat_player();
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            put_combat_tile(COMBAT_PLAYER_X + offset_x, COMBAT_PLAYER_Y + offset_y);
        }
    }
    game.timers[TIMER_CONFUSION] = CONFUSED_TEST_TIMER_TURNS;
}

static void clear_confused_scene(void)
{
    game.timers[TIMER_CONFUSION] = 0;
    stop_running();
    stop_fight();
    clear_combat_scene();
}

static void put_player_at_start(void)
{
    game.player.x = COMBAT_PLAYER_X;
    game.player.y = COMBAT_PLAYER_Y;
}

static bool is_count_close(uint16_t count, uint16_t expected)
{
    return count + CONFUSED_TEST_TOLERANCE >= expected && count <= expected + CONFUSED_TEST_TOLERANCE;
}

// zavarodottan a lépések 80%-a véletlen, a 3×3 kilenc mezője (a saját is) egyforma eséllyel: a jobbra indított lépés 20% + 80%/9
// eséllyel visz jobbra, 80%/9 eséllyel marad helyben; a helyben maradás nem visz időt, és a futás véget ér; a többi lépés időbe kerül,
// és a futás tart
int test_confused_steps(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_confused_scene();

    bool ok = true;
    uint16_t stay_count = 0;
    uint16_t right_count = 0;
    for (uint16_t step = 0; step < CONFUSED_TEST_STEPS; step++) {
        put_player_at_start();
        start_running(1, 0, false);
        bool took_time = move_player(1, 0);
        bool has_stayed = is_player_at_start();
        if (has_stayed) {
            stay_count++;
        }
        if (game.player.x == COMBAT_PLAYER_X + 1 && game.player.y == COMBAT_PLAYER_Y) {
            right_count++;
        }
        ok = ok && took_time == !has_stayed && is_running() == !has_stayed;
    }
    // 80%/9 = 4/45
    ok = ok &&
        is_count_close(stay_count, CONFUSED_TEST_STEPS * 4 / 45) &&
        is_count_close(right_count, CONFUSED_TEST_STEPS / 5 + CONFUSED_TEST_STEPS * 4 / 45);

    clear_confused_scene();
    return ok;
}

// a zavarodott játékos jobbra kőzet, a többi szomszédján alvó kestrelek; a nyolcadik szomszéd a xeroc, ha van
static struct Monster *put_blocked_confused_scene(bool has_xeroc)
{
    put_combat_player();
    struct Monster *xeroc = NULL;
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            if (offset_x == 0 && offset_y == 0) continue;
            if (offset_x == 1 && offset_y == 0) continue;

            bool is_xeroc_tile = has_xeroc && offset_x == -1 && offset_y == 0;
            struct Monster *monster = put_combat_monster(is_xeroc_tile ? 'X' : COMBAT_TEST_MONSTER, COMBAT_PLAYER_X + offset_x, COMBAT_PLAYER_Y + offset_y);
            if (is_xeroc_tile) {
                xeroc = monster;
            }
        }
    }
    game.timers[TIMER_CONFUSION] = CONFUSED_TEST_TIMER_TURNS;
    return xeroc;
}

// egy kestrel sem ébredt fel, azaz a játékos egyiket sem támadta meg
static bool are_kestrels_asleep(void)
{
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        const struct Monster *monster = get_monster(index);
        if (monster->type == COMBAT_TEST_MONSTER && (monster->flags & MONSTER_RUNNING)) return false;
    }
    return true;
}

// a zavarodott véletlen lépés nem támad szörnyre, és nem lép kőzetbe: a körülzárt játékos minden lépése helyben marad, és nem visz
// időt (a jobbra indított, nem véletlen lépés a kőzetbe ütközik); az álcázott xerocra viszont lép, azaz megtámadja: leleplezi,
// és ez időbe kerül
int test_confused_monsters(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_blocked_confused_scene(false);

    bool ok = true;
    for (uint8_t step = 0; step < CONFUSED_BLOCKED_TEST_STEPS; step++) {
        ok = ok && !move_player(1, 0) && is_player_at_start();
    }
    ok = ok && are_kestrels_asleep();
    clear_confused_scene();

    struct Monster *xeroc = put_blocked_confused_scene(true);
    bool took_time = false;
    uint8_t step = 0;
    while (!took_time && step < CONFUSED_BLOCKED_TEST_STEPS) {
        took_time = move_player(1, 0);
        step++;
    }
    ok = ok && took_time && xeroc->disguise == 'X' && is_player_at_start() && are_kestrels_asleep();

    message_clear();
    clear_confused_scene();
    return ok;
}

// a zavarodott f-harc egy lépése után: ha a játékos ellépett vagy helyben maradt, és ez nem vitt időt, az véletlen lépés volt, és a harc
// véget ért, jelölt célpont nélkül (J37); különben a kestrelt ütötte, és a harc tart
static bool is_confused_fight_step_right(bool took_time)
{
    if (!is_player_at_start() || !took_time) return !is_fighting() && !has_fight_target();
    return is_fighting();
}

// zavarodottan az f-harc a véletlen lépésnél véget ér (J37), akkor is, ha a játékos ellép; a kestrel körül szabad mezők vannak,
// és nem üt vissza (a szörnyek itt nem lépnek), a HP-ja sem fogy el, így a harcot más nem állítja le
int test_confused_fight(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_confused_scene();
    struct Monster *monster = put_combat_monster(COMBAT_TEST_MONSTER, COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    monster->hit_points = FIGHT_TEST_HIT_POINTS;

    bool ok = true;
    uint8_t moved_end_count = 0;
    for (uint8_t fight = 0; fight < CONFUSED_FIGHT_TEST_FIGHTS; fight++) {
        put_player_at_start();
        ok = ok && is_confused_fight_step_right(start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, false));
        uint8_t round = 0;
        while (is_fighting() && round < FIGHT_TEST_ROUNDS_MAX) {
            ok = ok && is_confused_fight_step_right(take_fight_step());
            round++;
        }
        ok = ok && !is_fighting();
        if (!is_player_at_start()) {
            moved_end_count++;
        }
    }
    ok = ok && moved_end_count > 0;

    message_clear();
    clear_confused_scene();
    return ok;
}

#define RUST_TEST_ATTACKS      100              // ennyi támadás alatt a rozsda biztosan eléri a határát (rögzített maggal)
#define RUST_TEST_ARMOR_CLASS  5                // a védett páncél, a bőrpáncél és a páncél nélküli eset védelme: a határ alatt

// a tábla első szörnye count-szor támad
static void attack_player_times(uint16_t count)
{
    for (uint16_t attack = 0; attack < count; attack++) {
        attack_player(&game.monsters[0]);
    }
}

// az Aquator találata a viselt páncél védelmét eggyel rontja, RUST_ARMOR_CLASS_LIMIT-ig; a védett páncélt, a bőrpáncélt nem,
// a maintain armor gyűrűvel sem, és a kikapcsolt Aquator sem; páncél nélkül nincs hatása
int test_aquator(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('A');
    struct Item *armor = get_item(game.worn_armor);

    int8_t armor_class = armor->properties.armor_class;
    uint16_t attacks = 0;
    while (armor->properties.armor_class == armor_class && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        attack_player(&game.monsters[0]);
        attacks++;
    }
    bool ok = armor->properties.armor_class == armor_class + 1;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_ARMOR_CLASS_LIMIT;

    armor->properties.armor_class = RUST_TEST_ARMOR_CLASS;
    armor->flags |= ITEM_PROTECTED;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_TEST_ARMOR_CLASS;

    armor->flags &= ~ITEM_PROTECTED;
    armor->which = ARMOR_LEATHER;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_TEST_ARMOR_CLASS;

    armor->which = ARMOR_RING_MAIL;
    game.monsters[0].flags |= MONSTER_CANCELLED;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_TEST_ARMOR_CLASS;

    game.monsters[0].flags &= ~MONSTER_CANCELLED;
    put_test_ring(HAND_RIGHT, RING_MAINTAIN_ARMOR, 0);
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_TEST_ARMOR_CLASS;

    game.worn_rings[HAND_RIGHT] = NO_ITEM;
    game.worn_armor = NO_ITEM;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && armor->properties.armor_class == RUST_TEST_ARMOR_CLASS;

    clear_combat_scene();
    return ok;
}

// a tábla első szörnye támad, amíg el nem tűnik, legfeljebb SPECIAL_TEST_ATTACKS_MAX-szor
static void attack_player_until_monster_gone(void)
{
    uint16_t attacks = 0;
    while (game.monster_count > 0 && attacks < SPECIAL_TEST_ATTACKS_MAX) {
        attack_player(&game.monsters[0]);
        attacks++;
    }
}

// a tábla első szörnyének csomagjába egy étel; a rekord címe a táblából (README, Oscar64-hibák, 8.)
static void give_monster_food(void)
{
    uint8_t index = create_item(ITEM_TYPE_FOOD, FOOD_RATION);
    insert_item_after(&game.monsters[0].first_pack_item, NO_ITEM, index);
}

// a kezdő csomag íja (d) +1-es, ezért mágikus; a buzogány kézben, az ing viselve, a nyilak (e) +0-sak, az étel nem mágikus
#define NYMPH_TEST_BOW_LETTER     'd'
#define NYMPH_TEST_ARROWS_LETTER  'e'

// a nimfa jelenetében az íj ne legyen mágikus: így csak a teszt tárgya lopható
static void make_bow_plain(void)
{
    get_item(find_pack_item_by_letter(NYMPH_TEST_BOW_LETTER))->properties.weapon.hit_bonus = 0;
}

// a nimfa egy használaton kívüli mágikus tárgyat lop (a kezdő csomagból az íjat), és eltűnik vele, a saját tárgyaival együtt;
// kötegből egy darabot, és az üzenet ezt a darabot nevezi meg (J31); az amulettet is ellopja; ha nincs mit lopnia, nem tűnik el
int test_nymph(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('N');
    give_monster_food();
    uint8_t bow = find_pack_item_by_letter(NYMPH_TEST_BOW_LETTER);
    uint8_t item_count = game.item_count;
    attack_player_until_monster_gone();
    bool ok = game.monster_count == 0 && !is_item_in_pack(bow) && game.item_count == item_count - 2;

    // a +1-es nyílkötegből egy nyíl; a nimfa üzenete az utolsó, ezt a sáv törlése után visszahozva
    put_special_attack_scene('N');
    make_bow_plain();
    uint8_t arrows = find_pack_item_by_letter(NYMPH_TEST_ARROWS_LETTER);
    struct Item *arrows_item = get_item(arrows);
    arrows_item->properties.weapon.hit_bonus = 1;
    uint8_t arrow_count = arrows_item->count;
    attack_player_until_monster_gone();
    message_clear();
    repeat_last_message();
    ok = ok && game.monster_count == 0 && is_item_in_pack(arrows) && arrows_item->count == arrow_count - 1
       && does_message_bar_start_with("She stole a +1,+0 arrow!");

    put_special_attack_scene('N');
    make_bow_plain();
    add_item_to_pack(create_item(ITEM_TYPE_AMULET, 0));
    attack_player_until_monster_gone();
    ok = ok && game.monster_count == 0 && !is_carrying_amulet();

    // a felhúzott gyűrű használatban van, nem lopja el
    put_special_attack_scene('N');
    make_bow_plain();
    uint8_t ring = add_item_to_pack(create_item(ITEM_TYPE_RING, 0));
    game.worn_rings[HAND_LEFT] = ring;
    item_count = game.item_count;
    attack_player_times(RUST_TEST_ATTACKS);
    ok = ok && game.monster_count == 1 && game.item_count == item_count && is_item_in_pack(ring);

    clear_combat_scene();
    return ok;
}

#define LEPRECHAUN_TEST_GOLD  10000             // a játékos pénze: több, mint amennyit a leprechaun egyszerre lophat

// a leprechaun aranyat lop, egy aranydobásnyit, sikertelen mentődobásnál LEPRECHAUN_EXTRA_GOLD_ROLLS-szal többet, és eltűnik,
// a saját tárgyaival együtt; pénz nélkül is eltűnik; ha megölik, az aranya a mezőjére esik
int test_leprechaun(uint16_t i)
{
    // az 1. mélységen egy aranydobás legfeljebb ennyi
    uint16_t gold_roll_max = GOLD_AMOUNT_BASE + GOLD_AMOUNT_PER_LEVEL + GOLD_AMOUNT_MIN - 1;
    uint16_t leprechaun_gold_max = (LEPRECHAUN_EXTRA_GOLD_ROLLS + 1) * gold_roll_max;

    game.seed = COMBAT_TEST_SEED;
    put_special_attack_scene('L');
    give_monster_food();
    uint8_t item_count = game.item_count;
    game.gold = LEPRECHAUN_TEST_GOLD;
    attack_player_until_monster_gone();
    uint32_t stolen = LEPRECHAUN_TEST_GOLD - game.gold;
    bool ok = game.monster_count == 0 && game.item_count == item_count - 1
           && stolen >= GOLD_AMOUNT_MIN && stolen <= leprechaun_gold_max;

    put_special_attack_scene('L');
    game.gold = 0;
    attack_player_until_monster_gone();
    ok = ok && game.monster_count == 0 && game.gold == 0;

    put_special_attack_scene('L');
    game.max_level = game.dungeon_level;
    kill_drop_test_monster();
    uint8_t gold = find_floor_item_at(COMBAT_MONSTER_X, COMBAT_MONSTER_Y);
    ok = ok && game.monster_count == 0 && gold != NO_ITEM;
    if (ok) {
        const struct Item *item = get_item(gold);
        ok = item->type == ITEM_TYPE_GOLD && !(item->flags & ITEM_ROOM_GOLD)
          && item->properties.gold_amount >= GOLD_AMOUNT_MIN && item->properties.gold_amount <= leprechaun_gold_max;
    }

    clear_combat_scene();
    return ok;
}

#define DEATH_TEST_EXPERIENCE        100        // a halál előtti állapot, amelyet az új játék visszaállít
#define DEATH_TEST_EXPERIENCE_LEVEL  5
#define DEATH_TEST_GOLD              50

// a kamikaze f-harcban 1 HP-val a kestrel megöli a játékost: a halál oka a kestrel, a harc véget ér, és utána a szörny már nem támad;
// új játéknál (init_player) a játékos él, és a kezdőértékekkel indul
int test_player_death(uint16_t i)
{
    game.seed = COMBAT_TEST_SEED;
    struct Monster *monster = put_combat_scene();
    monster->hit_points = FIGHT_TEST_HIT_POINTS;
    game.player.hit_points = 1;

    bool ok = start_fight(FIGHT_STEP_X, FIGHT_STEP_Y, true) && !is_player_dead();
    uint8_t round = 0;
    while (!is_player_dead() && round < FIGHT_TEST_ROUNDS_MAX) {
        move_monsters();
        if (is_fighting()) {
            take_fight_step();
        }
        round++;
    }

    int16_t hit_points_at_death = game.player.hit_points;
    move_monsters();
    ok = ok &&
        is_player_dead() &&
        get_death_cause() == COMBAT_TEST_MONSTER &&
        !is_fighting() &&
        hit_points_at_death <= 0 &&
        game.player.hit_points == hit_points_at_death;

    game.player.experience = DEATH_TEST_EXPERIENCE;
    game.player.experience_level = DEATH_TEST_EXPERIENCE_LEVEL;
    game.gold = DEATH_TEST_GOLD;
    init_player();
    ok = ok &&
        !is_player_dead() &&
        game.player.hit_points == INITIAL_HIT_POINTS &&
        game.player.max_hit_points == INITIAL_HIT_POINTS &&
        game.player.experience_level == 1 &&
        game.player.experience == 0 &&
        game.gold == 0;

    clear_combat_scene();
    return ok;
}

// a státuszsor második sorában szerepel-e a text
static bool is_in_second_status_row(const char *text)
{
    uint8_t length = strlen(text);
    for (uint8_t x = 0; x + length <= SCREEN_WIDTH; x++) {
        uint8_t matched = 0;
        while (matched < length && get_screen_character(x + matched, STATUS_ROW + 1) == text[matched]) {
            matched++;
        }
        if (matched == length) return true;
    }
    return false;
}

int test_player_armor(uint16_t i)
{
    // a státuszsor helyén a tesztprogram kiírása állhat: a két sor a teszt végén visszaáll
    uint8_t saved_rows[STATUS_ROW_COUNT][SCREEN_WIDTH];
    for (uint8_t row = 0; row < STATUS_ROW_COUNT; row++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            saved_rows[row][x] = get_screen_character(x, STATUS_ROW + row);
        }
    }

    // a kezdő gyűrűs inggel a védelme 6, a kijelzett érték 10 − 6
    clear_item_table();
    init_player();
    create_starting_equipment();
    draw_status();
    bool ok = calculate_player_armor() == get_armor_base_class(ARMOR_RING_MAIL) - STARTING_ARMOR_ENCHANTMENT;
    ok = ok && is_in_second_status_row(" Arm:4 ");

    // levéve az alapérték, a csomagban maradt páncél nem számít
    uint8_t armor = game.worn_armor;
    game.worn_armor = NO_ITEM;
    draw_status();
    ok = ok && calculate_player_armor() == BASE_ARMOR && is_in_second_status_row(" Arm:0 ");

    // a protection gyűrűk modja levonódik, a kijelzett érték is ezt mutatja (J11): egy +2-es és egy −1-es együtt eggyel jobb
    game.worn_armor = armor;
    put_test_ring(HAND_LEFT, RING_PROTECTION, 2);
    put_test_ring(HAND_RIGHT, RING_PROTECTION, -1);
    draw_status();
    ok = ok && calculate_player_armor() == get_armor_base_class(ARMOR_RING_MAIL) - STARTING_ARMOR_ENCHANTMENT - 1;
    ok = ok && is_in_second_status_row(" Arm:5 ");
    game.worn_armor = NO_ITEM;
    draw_status();
    ok = ok && calculate_player_armor() == BASE_ARMOR - 1 && is_in_second_status_row(" Arm:1 ");

    // más modos gyűrű nem számít
    put_test_ring(HAND_RIGHT, RING_DEXTERITY, 2);
    draw_status();
    ok = ok && calculate_player_armor() == BASE_ARMOR - 2 && is_in_second_status_row(" Arm:2 ");

    // az Str az add strength gyűrűvel együtt, a legnagyobb erő nélküle (J42)
    put_test_ring(HAND_RIGHT, RING_ADD_STRENGTH, 2);
    draw_status();
    ok = ok && is_in_second_status_row("Str:18(16) ");

    clear_item_table();
    for (uint8_t row = 0; row < STATUS_ROW_COUNT; row++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            put_screen_character(x, STATUS_ROW + row, saved_rows[row][x]);
        }
    }
    return ok;
}

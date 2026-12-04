#include "scrolls.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "platform/platform.h"
#include "detection.h"
#include "explore.h"
#include "game.h"
#include "input.h"
#include "item_names.h"
#include "items.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "move.h"
#include "pack.h"
#include "rng.h"
#include "state.h"
#include "texts.h"
#include "timers.h"
#include "view.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

// a cselekvésképtelenség számlálója 8 bites
#if SLEEP_TURNS_MIN + SLEEP_TURNS_RANGE - 1 > 0xff
    #error "az alvás ideje nem fér a 8 bites számlálóba"
#endif

// a távolság előjeles 8 bites
#if HOLD_MONSTER_DISTANCE > 127
    #error "a hold monster távolsága előjeles 8 bites"
#endif

// hold monster: a játékos körüli négyzetben (HOLD_MONSTER_DISTANCE) az ébren lévő szörnyek megállnak; ha volt ilyen, azonosítódik
static void hold_monsters(void)
{
    uint8_t held_count = 0;
    for (uint8_t index = 1; index <= game.monster_count; index++) {
        struct Monster *monster = get_monster(index);
        int8_t offset_x = monster->x - game.player.x;
        int8_t offset_y = monster->y - game.player.y;
        if (offset_x < -HOLD_MONSTER_DISTANCE || offset_x > HOLD_MONSTER_DISTANCE) continue;
        if (offset_y < -HOLD_MONSTER_DISTANCE || offset_y > HOLD_MONSTER_DISTANCE) continue;
        if (!(monster->flags & MONSTER_RUNNING)) continue;

        monster->flags = (monster->flags & ~MONSTER_RUNNING) | MONSTER_HELD;
        held_count++;
    }

    if (held_count == 0) {
        message(text_strange_sense_of_loss);
        return;
    }
    message(held_count == 1 ? text_monster_freezes : text_monsters_freeze);
    identify_item_type(ITEM_TYPE_SCROLL, SCROLL_HOLD_MONSTER);
}

// enchant armor: a viselt páncél védelme eggyel jobb, és nem átkozott; páncél nélkül nincs hatás és üzenet sem
static void enchant_armor(void)
{
    if (game.worn_armor == NO_ITEM) return;

    struct Item *armor = get_item(game.worn_armor);
    // a kisebb érték a jobb; a 8 bites érték nem fordul át
    if (armor->properties.armor_class > INT8_MIN) {
        armor->properties.armor_class--;
    }
    armor->flags &= ~ITEM_CURSED;
    message_format(text_armor_glows, choose_hallucinated_color(POTION_COLOR_SILVER), NULL, 0);
}

// enchant weapon: a kézben tartott fegyver nem átkozott, és fele-fele eséllyel a találati vagy a sebzésbónusza nő eggyel; üres kéznél és
// nem fegyvernél „you feel a strange sense of loss”
static void enchant_weapon(void)
{
    uint8_t index = game.wielded_item;
    if (index == NO_ITEM || get_item(index)->type != ITEM_TYPE_WEAPON) {
        message(text_strange_sense_of_loss);
        return;
    }

    struct Item *weapon = get_item(index);
    weapon->flags &= ~ITEM_CURSED;
    // a 8 bites érték nem fordul át
    int8_t *bonus = rnd(2) == 0 ? &weapon->properties.weapon.hit_bonus : &weapon->properties.weapon.damage_bonus;
    if (*bonus < INT8_MAX) {
        (*bonus)++;
    }
    message_format(text_weapon_glows, get_text_from_table(text_weapon_names, weapon->which), choose_hallucinated_color(POTION_COLOR_BLUE), 0);
}

// create monster: új szörny egy véletlen szomszédos mezőre, a megfelelők közül egyenletesen választva: járható, nem áll rajta szörny,
// és nem fekszik rajta scare monster tekercs; az átlós sarokvágást nem nézi; a szörny a kezdő sorrendből jön, alszik, és nem kap tárgyat;
// ha nincs ilyen mező, vagy betelt a szörnytábla, „you hear a faint cry of anguish in the distance”
static void create_adjacent_monster(void)
{
    uint8_t candidate_count = 0;
    uint8_t chosen_x = 0;
    uint8_t chosen_y = 0;
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t x = game.player.x + offset_x;
            uint8_t y = game.player.y + offset_y;
            if (offset_x == 0 && offset_y == 0) continue;
            if (!is_on_map(x, y)) continue;
            if (!is_walkable_character(get_map_character(x, y))) continue;
            if (get_map_flags(x, y) & TILE_MONSTER) continue;
            if (is_scare_monster_scroll_at(x, y)) continue;

            // az eddigiek közül egyenletesen: az n. megfelelő mező 1/n eséllyel váltja le az eddigit
            candidate_count++;
            if (rnd(candidate_count) == 0) {
                chosen_x = x;
                chosen_y = y;
            }
        }
    }

    if (candidate_count == 0 || generate_monster(false, chosen_x, chosen_y) == NO_MONSTER) {
        message(text_faint_cry);
    }
}

// a mező a térképezésben: a titkos ajtó ajtó, a titkos folyosó folyosó, a rejtett csapda látható csapda lesz (TILE_REAL), és a
// folyosó-mező TILE_SEEN-t kap; az eredmény a képernyőre kerülő jel, vagy CHAR_SOLID_ROCK, ha a mező nem rajzolódik (kőzet, padló,
// a szobában fekvő tárgy, a látható csapda)
static uint8_t reveal_mapped_tile(uint8_t x, uint8_t y)
{
    uint8_t character = get_map_character(x, y);
    uint8_t flags = get_map_flags(x, y);

    if (character == CHAR_DOOR || character == CHAR_STAIRS) return character;
    if (character == CHAR_WALL_HORIZONTAL || character == CHAR_WALL_VERTICAL) {
        if (flags & TILE_REAL) return character;
        set_map_character(x, y, CHAR_DOOR);
        add_map_flags(x, y, TILE_REAL);
        return CHAR_DOOR;
    }
    // a rejtett csapda a padló jelével rejtőzik, a típusa a flagjeiben marad; a rá esett tárgy alatt rejtve marad
    if (character == CHAR_FLOOR) {
        if (flags & TILE_REAL) return CHAR_SOLID_ROCK;
        set_map_character(x, y, CHAR_TRAP);
        add_map_flags(x, y, TILE_REAL);
        return CHAR_TRAP;
    }
    if (!(flags & TILE_PASSAGE)) return CHAR_SOLID_ROCK;

    // folyosó- és labirintusmező: a titkos folyosó a kőzet jelével rejtőzik; a rajta fekvő tárgy helyén is folyosójel látszik
    if (character == CHAR_SOLID_ROCK) {
        set_map_character(x, y, CHAR_PASSAGE);
    }
    add_map_flags(x, y, TILE_SEEN | TILE_REAL);
    return CHAR_PASSAGE;
}

// magic mapping: a szint falai, ajtói, folyosói, lépcsője és rejtett csapdái a látott térképre kerülnek (reveal_mapped_tile); a szörnyes
// mezőn a szörny emléke a mező jele lesz, és a jel csak akkor kerül a képernyőre, ha a szörny nem látható, és nincs szörnyérzékelés (J39)
static void map_level(void)
{
    message(text_scroll_has_map);
    bool is_detecting_monsters = game.timers[TIMER_MONSTER_DETECTION] > 0;
    for (uint8_t y = MAP_TOP_ROW; y < MAP_TOP_ROW + MAP_ROWS; y++) {
        for (uint8_t x = 0; x < MAP_COLUMNS; x++) {
            uint8_t character = reveal_mapped_tile(x, y);
            if (character == CHAR_SOLID_ROCK) continue;

            if (get_map_flags(x, y) & TILE_MONSTER) {
                struct Monster *monster = get_monster(find_monster_at(x, y));
                monster->character_below = character;
                if (is_detecting_monsters || is_monster_visible(monster)) continue;
            }
            draw_tile(x, y, character);
        }
    }
}

// az öt identify tekercs egymás után áll (a szűrők, a fajták szövegei és az esetek a hatásban)
#if IDENTIFY_SCROLL_COUNT != 5
    #error "az identify tekercsek száma nem 5"
#endif

// az identify tekercsek sorrendjében: a tárgy bekérésének szűrője, egyben az, amilyen tárgyat azonosíthat
static const uint8_t identify_filters[IDENTIFY_SCROLL_COUNT] = {
    PACK_FILTER_POTION, PACK_FILTER_SCROLL, PACK_FILTER_WEAPON, PACK_FILTER_ARMOR, PACK_FILTER_RING_OR_STICK
};

// az identify tekercsek: maga a tekercs azonosítódik, aztán addig kérdez, amíg a fajtájának megfelelő tárgyat nem választ (rossz fajtára
// „you must identify a <fajta>”, ESC-re „you must identify something”, és a számprefixes ismétlés véget ér, J27); üres csomagnál és üres
// szűrt `*` listánál nincs azonosítás; a kiválasztott tárgy azonosított (ISKNOW), a bájital, a tekercs, a gyűrű és a pálca típusa is, és
// megjelenik a neve
static void identify_pack_item(uint8_t which)
{
    identify_item_type(ITEM_TYPE_SCROLL, which);
    message_format(text_scroll_is_an, get_text_from_table(text_scroll_names, which), NULL, 0);
    if (game.first_pack_item == NO_ITEM) {
        message(text_nothing_to_identify);
        return;
    }

    uint8_t kind = which - SCROLL_IDENTIFY_POTION;
    uint8_t filter = identify_filters[kind];
    uint8_t index;
    while (true) {
        index = ask_pack_item(text_item_purpose_identify, filter);
        if (index == ITEM_CHOICE_NOTHING_APPROPRIATE) return;
        if (index == ITEM_CHOICE_ESCAPED) {
            stop_running_and_repeating();
            message(text_must_identify_something);
        } else if (!is_item_in_filter(get_item(index), filter)) {
            message_format(text_must_identify_a, get_text_from_table(text_identify_kinds, kind), NULL, 0);
        } else {
            break;
        }
    }

    struct Item *item = get_item(index);
    item->flags |= ITEM_KNOWN;
    if (item->type != ITEM_TYPE_WEAPON && item->type != ITEM_TYPE_ARMOR) {
        identify_item_type(item->type, item->which);
    }
    message(format_item_name(item));
}

// a tárgy (ha van) már nem átkozott
static void uncurse_item(uint8_t index)
{
    if (index != NO_ITEM) {
        get_item(index)->flags &= ~ITEM_CURSED;
    }
}

// a padlón fekvő étel (food detection): a lista első ilyen tárgya, NO_ITEM, ha nincs
static uint8_t find_floor_food(void)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        if (get_item(index)->type == ITEM_TYPE_FOOD) return index;
    }
    return NO_ITEM;
}

// az étel-képernyő jelei (show_detection_screen): a padló ételei a helyükön
static void draw_food_marks(void)
{
    for (uint8_t index = game.first_floor_item; index != NO_ITEM; index = get_item(index)->next) {
        const struct Item *item = get_item(index);
        if (item->type == ITEM_TYPE_FOOD) {
            draw_detection_mark(item->location.floor_position.x, item->location.floor_position.y, CHAR_FOOD);
        }
    }
}

// food detection: ha a padlón van étel, azonosítódik, és az ételek az észlelés-képernyőn jelennek meg; különben „your nose tingles”
static void detect_food(void)
{
    if (find_floor_food() == NO_ITEM) {
        message(text_nose_tingles);
        return;
    }
    identify_item_type(ITEM_TYPE_SCROLL, SCROLL_FOOD_DETECTION);
    show_detection_screen(draw_food_marks, text_smell_food);
}

// a tekercs hatása (8.3)
static void apply_scroll_effect(uint8_t which)
{
    switch (which) {
        case SCROLL_MONSTER_CONFUSION:
            game.can_confuse_monster = true;
            message_format(text_hands_begin_to_glow, choose_hallucinated_color(POTION_COLOR_RED), NULL, 0);
            break;
        case SCROLL_MAGIC_MAPPING:
            map_level();
            break;
        case SCROLL_HOLD_MONSTER:
            hold_monsters();
            break;
        case SCROLL_SLEEP:
            // a játékos épp cselekszik, így a számláló eddig 0 volt
            game.turns_unable_to_act = rnd(SLEEP_TURNS_RANGE) + SLEEP_TURNS_MIN;
            message(text_fall_asleep);
            break;
        case SCROLL_ENCHANT_ARMOR:
            enchant_armor();
            break;
        case SCROLL_IDENTIFY_POTION:
        case SCROLL_IDENTIFY_SCROLL:
        case SCROLL_IDENTIFY_WEAPON:
        case SCROLL_IDENTIFY_ARMOR:
        case SCROLL_IDENTIFY_RING_OR_STICK:
            identify_pack_item(which);
            break;
        case SCROLL_SCARE_MONSTER:
            message(text_maniacal_laughter);
            break;
        case SCROLL_FOOD_DETECTION:
            detect_food();
            break;
        case SCROLL_TELEPORTATION: {
            // csak akkor azonosítódik, ha más szobába került
            uint8_t room_before = game.player.room;
            teleport_player();
            if (game.player.room != room_before) {
                identify_item_type(ITEM_TYPE_SCROLL, SCROLL_TELEPORTATION);
            }
            break;
        }
        case SCROLL_ENCHANT_WEAPON:
            enchant_weapon();
            break;
        case SCROLL_CREATE_MONSTER:
            create_adjacent_monster();
            break;
        case SCROLL_REMOVE_CURSE:
            uncurse_item(game.worn_armor);
            uncurse_item(game.wielded_item);
            uncurse_item(game.worn_rings[HAND_LEFT]);
            uncurse_item(game.worn_rings[HAND_RIGHT]);
            message(choose_hallucinated_text(text_watching_over_you, text_universal_oneness));
            break;
        case SCROLL_AGGRAVATE_MONSTERS:
            aggravate_monsters();
            message(text_humming_noise);
            break;
        case SCROLL_PROTECT_ARMOR:
            if (game.worn_armor == NO_ITEM) {
                message(text_strange_sense_of_loss);
                break;
            }
            get_item(game.worn_armor)->flags |= ITEM_PROTECTED;
            message_format(text_shimmering_shield, choose_hallucinated_color(POTION_COLOR_GOLD), NULL, 0);
            break;
    }
}

// az elolvasott tekercs azonosítása (8.3): a magic mapping és a sleep mindig azonosítódik; az öt identify tekercset a hatása az elején
// azonosítja, a hold monstert, a food detectiont és a teleportationt a hatása, ha sikerült; a többi nem azonosítódik
static void identify_read_scroll(uint8_t which)
{
    if (which == SCROLL_MAGIC_MAPPING || which == SCROLL_SLEEP) {
        identify_item_type(ITEM_TYPE_SCROLL, which);
    }
}

void read_scroll(uint8_t index)
{
    const struct Item *item = get_item(index);
    if (item->type != ITEM_TYPE_SCROLL) {
        message(text_unreadable);
        return;
    }

    // az altípus a darab elfogyása előtt: az utolsó darab rekordja felszabadul, ezért a kérdés is a típusé
    uint8_t which = item->which;
    use_up_pack_item(index);
    apply_scroll_effect(which);
    identify_read_scroll(which);
    // a hatás eredménye azonnal a képernyőre kerül, és a szomszédos szörnyek még a lépésük előtt felébredhetnek
    look_around(true);
    ask_type_name(ITEM_TYPE_SCROLL, which);
}

#pragma optimize(pop)

#include "tests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "../platform/charset.h"
#include "../platform/key.h"
#include "../platform/platform.h"
#include "../chase.h"
#include "../combat.h"
#include "../item_names.h"
#include "../items.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../move.h"
#include "../pack.h"
#include "../player.h"
#include "../rooms.h"
#include "../scrolls.h"
#include "../state.h"
#include "../texts.h"
#include "../traps.h"
#include "../view.h"

// a játékos helye: a mellette álló szörny látszik
#define SCROLL_PLAYER_X  10
#define SCROLL_PLAYER_Y  (MAP_TOP_ROW + 2)

#define SCROLL_TEST_MONSTER  'Z'

// a próbák előtt: a kezdőértékű játékos az 1. mélységen, üres térképen és látott térképpel, üres csomaggal, szörny nélkül; az üzenetsáv
// üres; minden tekercstípus azonosítva, így az olvasás után nincs kérdés, amelyre a tesztnek leütést kellene adnia; a szobák közül csak
// a 0. nem fantom, és az egész térképet lefedi, így minden mező az övé, a kőzet közötti teleport pedig nem talál helyet
static void put_scroll_scene(void)
{
    clear_map();
    clear_seen_map();
    clear_monsters();
    clear_item_table();
    memset(game.rooms, 0, sizeof(game.rooms));
    game.rooms[0].y = MAP_TOP_ROW;
    game.rooms[0].width = MAP_COLUMNS;
    game.rooms[0].height = MAP_ROWS;
    for (uint8_t room_index = 1; room_index < ROOM_COUNT; room_index++) {
        game.rooms[room_index].flags = ROOM_PHANTOM;
    }
    game.dungeon_level = 1;
    init_player();
    game.player.x = SCROLL_PLAYER_X;
    game.player.y = SCROLL_PLAYER_Y;
    game.player.room = get_room_at(SCROLL_PLAYER_X, SCROLL_PLAYER_Y);
    memset(game.scroll_knowledge, SUBTYPE_IDENTIFIED, sizeof(game.scroll_knowledge));
    message_clear();
}

// a próbák után: a játékos kezdőértékekkel, nincs szörny és tárgy, a térkép és a látott térkép üres, a szobatábla nullázva, a nézőablak
// a bal szélen, a tekercstípusok ismeretlenek, a névkészlet üres
static void clear_scroll_scene(void)
{
    message_clear();
    memset(game.rooms, 0, sizeof(game.rooms));
    game.view_window_x = 0;
    clear_monsters();
    clear_item_table();
    clear_map();
    clear_seen_map();
    init_player();
    memset(game.scroll_knowledge, SUBTYPE_UNKNOWN, sizeof(game.scroll_knowledge));
    memset(game.name_pool, 0, sizeof(game.name_pool));
}

// egy új which tekercs a csomagba; az eredmény a csomag tárgya, amelyben most van
static uint8_t add_scroll_to_pack(uint8_t which)
{
    return add_item_to_pack(create_item(ITEM_TYPE_SCROLL, which));
}

#define READ_TEST_STACK_COUNT  3                // a kézben tartott tekercsköteg darabszáma

int test_read_item(uint16_t i)
{
    put_scroll_scene();
    uint8_t food = add_item_to_pack(create_item(ITEM_TYPE_FOOD, FOOD_RATION));

    // a `*` lista csak a tekercseket mutatja
    bool ok = !show_pack_list(PACK_FILTER_SCROLL) && does_message_bar_start_with("You don't have anything appropriate.");

    // a nem tekercs a csomagban marad
    message_clear();
    read_scroll(food);
    ok = ok && is_message_bar_text("There is nothing on it to read.") && is_item_in_pack(food) && get_item(food)->count == 1;

    // a köteg a játékost nem érintő tekercsből: a scare monster olvasva csak üzenetet ad
    uint8_t scroll = NO_ITEM;
    for (uint8_t count = 0; count < READ_TEST_STACK_COUNT; count++) {
        scroll = add_scroll_to_pack(SCROLL_SCARE_MONSTER);
    }
    message_clear();
    ok = ok && show_pack_list(PACK_FILTER_SCROLL) && does_message_bar_start_with("b) ");

    // a kötegből egy darab fogy, és a kéz akkor is kiürül, ha a kötegből marad
    game.wielded_item = scroll;
    uint8_t item_count = game.item_count;
    read_scroll(scroll);
    ok = ok && is_item_in_pack(scroll) && get_item(scroll)->count == READ_TEST_STACK_COUNT - 1 && game.wielded_item == NO_ITEM;
    ok = ok && game.item_count == item_count;

    // az utolsó darab után a tárgy kikerül a csomagból, és a rekordja felszabadul; a kézben tartott utolsó darab után is üres a kéz
    game.wielded_item = scroll;
    for (uint8_t count = 1; count < READ_TEST_STACK_COUNT; count++) {
        read_scroll(scroll);
    }
    ok = ok && !is_item_in_pack(scroll) && game.item_count == item_count - 1 && game.wielded_item == NO_ITEM;

    clear_scroll_scene();
    return ok;
}

int test_read_look(uint16_t i)
{
    put_scroll_scene();
    uint8_t x = SCROLL_PLAYER_X + 1;
    uint8_t y = SCROLL_PLAYER_Y;
    set_map_character(SCROLL_PLAYER_X, SCROLL_PLAYER_Y, CHAR_FLOOR);
    set_map_character(x, y, CHAR_FLOOR);
    create_monster(SCROLL_TEST_MONSTER, x, y);

    // a szomszédos szörny az olvasás után azonnal a képernyőn van, a következő körülnézés előtt
    bool ok = get_seen_character(x, y) == CHAR_SOLID_ROCK;
    read_scroll(add_scroll_to_pack(SCROLL_SCARE_MONSTER));
    ok = ok && get_seen_character(x, y) == SCROLL_TEST_MONSTER;

    clear_scroll_scene();
    return ok;
}

#define NAMING_KEY_ESCAPE  "\033"

// egy új which tekercs elolvasása a keys leütéseivel; igaz, ha a leütések mind elfogytak, vagyis jött a kérdés, és válaszolt rá
static bool read_new_scroll_with_keys(uint8_t which, const char *keys)
{
    set_test_keys(keys);
    read_scroll(add_scroll_to_pack(which));
    bool ok = read_key() == 0;
    set_test_keys(NULL);
    return ok;
}

// olvasáskor azonosítódik-e a típus, az üres jelenetben (8.3): a magic mapping, a sleep és az öt identify tekercs; a hold monster,
// a food detection és a teleportation a hatásán múlik, itt nem
static bool is_identified_by_reading(uint8_t which)
{
    return which == SCROLL_MAGIC_MAPPING || which == SCROLL_SLEEP
        || (which >= SCROLL_IDENTIFY_POTION && which <= SCROLL_IDENTIFY_RING_OR_STICK);
}

int test_scroll_identification(uint16_t i)
{
    put_scroll_scene();
    memset(game.scroll_knowledge, SUBTYPE_UNKNOWN, sizeof(game.scroll_knowledge));
    bool ok = true;

    // ami olvasáskor azonosítódik, azt nem kérdezi; a többinél jön a kérdés, és ESC-re a típus név nélkül marad
    for (uint8_t which = 0; which < SCROLL_SUBTYPE_COUNT; which++) {
        init_player();
        bool is_asked = read_new_scroll_with_keys(which, NAMING_KEY_ESCAPE);
        if (is_identified_by_reading(which)) {
            ok = ok && !is_asked && game.scroll_knowledge[which] == SUBTYPE_IDENTIFIED;
        } else {
            ok = ok && is_asked && game.scroll_knowledge[which] == SUBTYPE_UNKNOWN;
        }
    }

    // az olvasással azonosított típus neve felszabadul
    uint8_t name_index = store_name("x");
    game.scroll_knowledge[SCROLL_MAGIC_MAPPING] = name_index;
    ok = ok && !read_new_scroll_with_keys(SCROLL_MAGIC_MAPPING, NAMING_KEY_ESCAPE);
    ok = ok && game.scroll_knowledge[SCROLL_MAGIC_MAPPING] == SUBTYPE_IDENTIFIED && store_name("y") == name_index;

    clear_scroll_scene();
    return ok;
}

// egy új which tekercs elolvasása üres üzenetsávval; igaz, ha utána ez a szöveg áll a sávban (NULL: a sáv üres)
static bool is_read_message(uint8_t which, const char *text)
{
    message_clear();
    read_scroll(add_scroll_to_pack(which));
    return text ? is_message_bar_text(text) : is_message_bar_empty();
}

// egy új which tekercs elolvasása elnevezett típussal, így kérdés egyik esetben sincs; igaz, ha a típus azonosítódott (a neve ekkor
// felszabadult); utána a típus újra azonosított
static bool is_identified_when_read(uint8_t which)
{
    uint8_t name_index = store_name("x");
    game.scroll_knowledge[which] = name_index;
    read_scroll(add_scroll_to_pack(which));
    bool is_identified = game.scroll_knowledge[which] == SUBTYPE_IDENTIFIED;
    if (!is_identified) {
        free_name(name_index);
    }
    game.scroll_knowledge[which] = SUBTYPE_IDENTIFIED;
    return is_identified;
}

#define SCROLL_TEST_TIMER_TURNS  100            // a próba előtt futó időzítők ennyi körrel indulnak

int test_scroll_messages(uint16_t i)
{
    put_scroll_scene();

    // monster confusion: a következő sikeres ütés összezavarja a szörnyet
    bool ok = is_read_message(SCROLL_MONSTER_CONFUSION, "Your hands begin to glow red.") && game.can_confuse_monster;

    // sleep: SLEEP_TURNS_MIN..SLEEP_TURNS_MIN + SLEEP_TURNS_RANGE - 1 kör alvás
    ok = ok && is_read_message(SCROLL_SLEEP, "You fall asleep.");
    ok = ok && game.turns_unable_to_act >= SLEEP_TURNS_MIN && game.turns_unable_to_act < SLEEP_TURNS_MIN + SLEEP_TURNS_RANGE;
    game.turns_unable_to_act = 0;

    ok = ok && is_read_message(SCROLL_SCARE_MONSTER, "You hear maniacal laughter in the distance.");
    ok = ok && is_read_message(SCROLL_REMOVE_CURSE, "You feel as if somebody is watching over you.");
    game.timers[TIMER_HALLUCINATION] = SCROLL_TEST_TIMER_TURNS;
    ok = ok && is_read_message(SCROLL_REMOVE_CURSE, "You feel in touch with the Universal Oneness.");
    game.timers[TIMER_HALLUCINATION] = 0;

    // aggravate monsters: az alvó és a megállított szörny is üldöz
    struct Monster *sleeping = get_monster(create_monster(SCROLL_TEST_MONSTER, SCROLL_PLAYER_X + 3, SCROLL_PLAYER_Y));
    struct Monster *held = get_monster(create_monster(SCROLL_TEST_MONSTER, SCROLL_PLAYER_X - 3, SCROLL_PLAYER_Y));
    held->flags |= MONSTER_HELD;
    ok = ok && is_read_message(SCROLL_AGGRAVATE_MONSTERS, "You hear a high pitched humming noise.");
    ok = ok && (sleeping->flags & (MONSTER_RUNNING | MONSTER_HELD)) == MONSTER_RUNNING;
    ok = ok && (held->flags & (MONSTER_RUNNING | MONSTER_HELD)) == MONSTER_RUNNING;

    clear_scroll_scene();
    return ok;
}

// a hold monster próbájának szörnye a játékoshoz képest offset_x, offset_y-ra, ébren vagy alva; a szörnyek nem látszanak (kőzeten állnak)
static struct Monster *create_hold_test_monster(int8_t offset_x, int8_t offset_y, bool is_running)
{
    struct Monster *monster = get_monster(create_monster(SCROLL_TEST_MONSTER, SCROLL_PLAYER_X + offset_x, SCROLL_PLAYER_Y + offset_y));
    if (is_running) {
        monster->flags |= MONSTER_RUNNING;
    }
    return monster;
}

// a szörny megállt-e: nem üldöz, és meg van állítva
static bool is_monster_held(const struct Monster *monster)
{
    return (monster->flags & (MONSTER_RUNNING | MONSTER_HELD)) == MONSTER_HELD;
}

int test_hold_monster(uint16_t i)
{
    put_scroll_scene();

    // szörny nélkül nincs hatás, és nem azonosítódik
    message_clear();
    bool ok = !is_identified_when_read(SCROLL_HOLD_MONSTER) && is_message_bar_text("You feel a strange sense of loss.");

    // a négyzet sarkán álló ébren lévő szörny megáll, a négyzeten kívüli és az alvó nem
    struct Monster *corner = create_hold_test_monster(HOLD_MONSTER_DISTANCE, -HOLD_MONSTER_DISTANCE, true);
    struct Monster *outside = create_hold_test_monster(HOLD_MONSTER_DISTANCE + 1, 0, true);
    struct Monster *sleeping = create_hold_test_monster(-HOLD_MONSTER_DISTANCE, 0, false);
    message_clear();
    ok = ok && is_identified_when_read(SCROLL_HOLD_MONSTER) && is_message_bar_text("The monster freezes.");
    ok = ok && is_monster_held(corner) && (outside->flags & (MONSTER_RUNNING | MONSTER_HELD)) == MONSTER_RUNNING;
    ok = ok && !(sleeping->flags & (MONSTER_RUNNING | MONSTER_HELD));

    // több szörnynél a többes szám; a már megállított szörny nem számít
    struct Monster *other = create_hold_test_monster(0, HOLD_MONSTER_DISTANCE, true);
    sleeping->flags |= MONSTER_RUNNING;
    ok = ok && is_read_message(SCROLL_HOLD_MONSTER, "The monsters around you freeze.") && is_monster_held(other) && is_monster_held(sleeping);
    ok = ok && is_read_message(SCROLL_HOLD_MONSTER, "You feel a strange sense of loss.");

    clear_scroll_scene();
    return ok;
}

#define ENCHANT_TEST_ARMOR_CLASS  5             // a próba páncéljának védelme

int test_enchant_scrolls(uint16_t i)
{
    put_scroll_scene();

    // páncél nélkül az enchant armor semmit nem csinál, a protect armor „strange sense of loss”
    bool ok = is_read_message(SCROLL_ENCHANT_ARMOR, NULL);
    ok = ok && is_read_message(SCROLL_PROTECT_ARMOR, "You feel a strange sense of loss.");

    // a viselt átkozott páncél jobb lesz, és nem átkozott; utána védett
    game.worn_armor = add_item_to_pack(create_item(ITEM_TYPE_ARMOR, ARMOR_RING_MAIL));
    struct Item *armor = get_item(game.worn_armor);
    armor->properties.armor_class = ENCHANT_TEST_ARMOR_CLASS;
    armor->flags |= ITEM_CURSED;
    ok = ok && is_read_message(SCROLL_ENCHANT_ARMOR, "Your armor glows silver for a moment.");
    ok = ok && armor->properties.armor_class == ENCHANT_TEST_ARMOR_CLASS - 1 && !(armor->flags & ITEM_CURSED);
    ok = ok && is_read_message(SCROLL_PROTECT_ARMOR, "Your armor is covered by a shimmering gold shield.") && (armor->flags & ITEM_PROTECTED);

    // üres kézzel és nem fegyverrel az enchant weapon „strange sense of loss”
    ok = ok && is_read_message(SCROLL_ENCHANT_WEAPON, "You feel a strange sense of loss.");
    game.wielded_item = add_item_to_pack(create_item(ITEM_TYPE_FOOD, FOOD_RATION));
    ok = ok && is_read_message(SCROLL_ENCHANT_WEAPON, "You feel a strange sense of loss.");

    // a kézben tartott átkozott fegyver egyik bónusza nő eggyel, és nem átkozott; az üzenetben a típusneve
    game.wielded_item = add_item_to_pack(create_item(ITEM_TYPE_WEAPON, WEAPON_MACE));
    struct Item *mace = get_item(game.wielded_item);
    mace->flags |= ITEM_CURSED;
    ok = ok && is_read_message(SCROLL_ENCHANT_WEAPON, "Your mace glows blue for a moment.");
    ok = ok && mace->properties.weapon.hit_bonus + mace->properties.weapon.damage_bonus == 1 && !(mace->flags & ITEM_CURSED);

    // a remove curse a viselt páncélról, a kézben tartott tárgyról és a két felhúzott gyűrűről is leveszi az átkot, a csomagban lévő
    // gyűrűről nem
    armor->flags |= ITEM_CURSED;
    mace->flags |= ITEM_CURSED;
    struct Item *left_ring = get_item(put_test_ring(HAND_LEFT, RING_TELEPORTATION, 0));
    struct Item *right_ring = get_item(put_test_ring(HAND_RIGHT, RING_AGGRAVATE_MONSTER, 0));
    struct Item *pack_ring = get_item(add_item_to_pack(create_item(ITEM_TYPE_RING, RING_TELEPORTATION)));
    read_scroll(add_scroll_to_pack(SCROLL_REMOVE_CURSE));
    ok = ok && !(armor->flags & ITEM_CURSED) && !(mace->flags & ITEM_CURSED);
    ok = ok && !(left_ring->flags & ITEM_CURSED) && !(right_ring->flags & ITEM_CURSED) && (pack_ring->flags & ITEM_CURSED);

    clear_scroll_scene();
    return ok;
}

#define FOOD_TEST_FLOOR_X  (SCROLL_PLAYER_X + 3)    // a padlón fekvő étel helye

int test_food_detection(uint16_t i)
{
    put_scroll_scene();

    // a csomag étele nem számít: üres padlónál nem azonosítódik
    add_item_to_pack(create_item(ITEM_TYPE_FOOD, FOOD_RATION));
    message_clear();
    bool ok = !is_identified_when_read(SCROLL_FOOD_DETECTION) && is_message_bar_text("Your nose tingles.");

    // a padló ételével azonosítódik, és az étel-képernyő egy félen, egy --More---ral jelenik meg
    put_item_on_floor(create_item(ITEM_TYPE_FOOD, FOOD_RATION), FOOD_TEST_FLOOR_X, SCROLL_PLAYER_Y);
    set_message_more_wait(true);
    set_test_keys("  ");
    ok = ok && is_identified_when_read(SCROLL_FOOD_DETECTION);
    ok = ok && read_key() == ' ' && read_key() == 0;
    set_test_keys(NULL);
    set_message_more_wait(false);

    clear_scroll_scene();
    return ok;
}

#define CREATE_TEST_READ_COUNT  100             // ennyiszer olvassa el a create monstert; a 4 megfelelő mező mindegyike előkerül

// a játékos körüli 3×3 mezőinek sorszáma (sorfolytonosan, a játékosé a 4.) az eltolásból
#define NEIGHBOR_BIT(offset_x, offset_y)  (1 << (((offset_y) + 1) * 3 + (offset_x) + 1))

// a próba mezői a játékos körül: fal, kőzet, szörny és scare monster tekercs nem jó; padló, ajtó, lépcső és más tárgy igen
#define CREATE_TEST_CANDIDATE_BITS  (NEIGHBOR_BIT(-1, -1) | NEIGHBOR_BIT(1, -1) | NEIGHBOR_BIT(-1, 1) | NEIGHBOR_BIT(0, 1))

int test_create_monster(uint16_t i)
{
    put_scroll_scene();

    // kőzet között nincs hely
    bool ok = is_read_message(SCROLL_CREATE_MONSTER, "You hear a faint cry of anguish in the distance.") && game.monster_count == 0;

    uint8_t x = SCROLL_PLAYER_X;
    uint8_t y = SCROLL_PLAYER_Y;
    set_map_character(x, y, CHAR_FLOOR);
    set_map_character(x - 1, y - 1, CHAR_FLOOR);
    set_map_character(x, y - 1, CHAR_WALL_HORIZONTAL);
    set_map_character(x + 1, y - 1, CHAR_DOOR);
    put_item_on_floor(create_item(ITEM_TYPE_SCROLL, SCROLL_SCARE_MONSTER), x - 1, y);
    set_map_character(x + 1, y, CHAR_FLOOR);
    create_monster(SCROLL_TEST_MONSTER, x + 1, y);
    put_item_on_floor(create_item(ITEM_TYPE_POTION, POTION_HEALING), x - 1, y + 1);
    set_map_character(x, y + 1, CHAR_STAIRS);

    // a szörny csak megfelelő mezőre kerül, alszik (az aljast és a kapzsit az olvasás utáni körülnézés felébresztheti), és nincs tárgya;
    // minden megfelelő mező előkerül
    uint16_t chosen_bits = 0;
    for (uint8_t read = 0; read < CREATE_TEST_READ_COUNT; read++) {
        ok = ok && is_read_message(SCROLL_CREATE_MONSTER, NULL);
        if (game.monster_count != 2) {
            ok = false;
            break;
        }
        struct Monster *created = get_monster(2);
        bool is_wakeable = (created->flags & (MONSTER_MEAN | MONSTER_GREEDY)) != 0;
        ok = ok && (!(created->flags & MONSTER_RUNNING) || is_wakeable) && created->first_pack_item == NO_ITEM;
        chosen_bits |= NEIGHBOR_BIT((int8_t)(created->x - x), (int8_t)(created->y - y));
        remove_monster(created);
    }
    ok = ok && chosen_bits == CREATE_TEST_CANDIDATE_BITS;

    // betelt szörnytáblánál nincs új szörny; a többi szörny távolabb, egy sorban
    while (game.monster_count < MAX_MONSTERS) {
        create_monster(SCROLL_TEST_MONSTER, x + 3 + game.monster_count, y + 3);
    }
    ok = ok && is_read_message(SCROLL_CREATE_MONSTER, "You hear a faint cry of anguish in the distance.") && game.monster_count == MAX_MONSTERS;

    clear_scroll_scene();
    return ok;
}

// a térképezés próbája: a játékos a 0. szobában áll; a szoba a játékostól MAPPING_TEST_ROOM_REACH oszlopnyira ér, mögötte folyosó
#define MAPPING_TEST_ROOM_REACH  5
#define MAPPING_TEST_PASSAGE     (TILE_PASSAGE | 1) // az 1. folyosórendszer mezőjének flagjei

// a látott térkép x, y mezője character, és a mező jele map_character
static bool is_mapped_tile(uint8_t x, uint8_t y, uint8_t character, uint8_t map_character)
{
    return get_seen_character(x, y) == character && get_map_character(x, y) == map_character;
}

// type típusú rejtett csapda (a padló jele, TILE_REAL nélkül) az x, y mezőre
static void put_hidden_trap(uint8_t x, uint8_t y, uint8_t type)
{
    set_map_character(x, y, CHAR_FLOOR);
    remove_map_flags(x, y, TILE_REAL);
    add_map_flags(x, y, type);
}

// az x, y mező csapdájának flagjei: is_real szerint TILE_REAL-lel vagy nélküle, a type típussal
static bool is_trap_tile_flags(uint8_t x, uint8_t y, bool is_real, uint8_t type)
{
    return (get_map_flags(x, y) & (TILE_REAL | TILE_TRAP_TYPE)) == ((is_real ? TILE_REAL : 0) | type);
}

int test_magic_mapping(uint16_t i)
{
    put_scroll_scene();
    uint8_t x = SCROLL_PLAYER_X;
    uint8_t y = SCROLL_PLAYER_Y;
    uint8_t reach = MAPPING_TEST_ROOM_REACH;

    // a világos 0. szoba, benne a játékos; az 1. folyosórendszer sötét
    struct Room *room = &game.rooms[0];
    room->x = x - reach;
    room->y = y - 2;
    room->width = 2 * reach + 1;
    room->height = 6;
    room->flags = 0;
    game.rooms[PASSAGE_ROOM_INDEX(1)].flags = ROOM_PHANTOM | ROOM_DARK;
    game.player.room = 0;
    set_map_character(x, y, CHAR_FLOOR);

    // a szoba: fal, titkos ajtó, ajtó rajta látható szörnnyel, lépcső, padló és tárgy (ezek kettő nem rajzolódik)
    set_map_character(x - reach, y, CHAR_WALL_VERTICAL);
    set_map_character(x + reach, y, CHAR_WALL_VERTICAL);
    remove_map_flags(x + reach, y, TILE_REAL);
    set_map_character(x + 3, y - 2, CHAR_DOOR);
    struct Monster *visible = get_monster(create_monster(SCROLL_TEST_MONSTER, x + 3, y - 2));
    draw_tile(x + 3, y - 2, SCROLL_TEST_MONSTER);
    set_map_character(x + 2, y + 1, CHAR_STAIRS);
    set_map_character(x - 2, y + 1, CHAR_FLOOR);
    put_item_on_floor(create_item(ITEM_TYPE_POTION, POTION_HEALING), x - 3, y + 1);

    // a szoba rejtett csapdái: egy szabad, egy a látható szörny alatt, egy a rá esett tárgy alatt
    put_hidden_trap(x - 1, y + 1, TRAP_TYPE_BEAR);
    put_hidden_trap(x + 3, y + 2, TRAP_TYPE_DART);
    struct Monster *trapped = get_monster(create_monster(SCROLL_TEST_MONSTER, x + 3, y + 2));
    draw_tile(x + 3, y + 2, SCROLL_TEST_MONSTER);
    put_hidden_trap(x - 4, y + 1, TRAP_TYPE_RUST);
    put_item_on_floor(create_item(ITEM_TYPE_POTION, POTION_HEALING), x - 4, y + 1);

    // a folyosó a szobán kívül: folyosó, titkos folyosó, látott tárgy a folyosón, nem látott szörny a folyosón (régi emlékkel)
    for (uint8_t offset = 2; offset <= 5; offset++) {
        set_map_character(x + reach + offset, y, CHAR_PASSAGE);
        add_map_flags(x + reach + offset, y, MAPPING_TEST_PASSAGE);
    }
    set_map_character(x + reach + 3, y, CHAR_SOLID_ROCK);
    remove_map_flags(x + reach + 3, y, TILE_REAL);
    put_item_on_floor(create_item(ITEM_TYPE_POTION, POTION_HEALING), x + reach + 4, y);
    draw_tile(x + reach + 4, y, CHAR_POTION);
    struct Monster *hidden = get_monster(create_monster(SCROLL_TEST_MONSTER, x + reach + 5, y));
    draw_tile(x + reach + 5, y, SCROLL_TEST_MONSTER);

    bool ok = is_read_message(SCROLL_MAGIC_MAPPING, "Oh, now this scroll has a map on it.");

    // a szoba: a fal és a lépcső látszik, a titkos ajtó ajtó lett, a látható szörny a helyén maradt, a padló és a tárgy nem rajzolódott
    ok = ok && is_mapped_tile(x - reach, y, CHAR_WALL_VERTICAL, CHAR_WALL_VERTICAL);
    ok = ok && is_mapped_tile(x + reach, y, CHAR_DOOR, CHAR_DOOR) && (get_map_flags(x + reach, y) & TILE_REAL);
    ok = ok && is_mapped_tile(x + 3, y - 2, SCROLL_TEST_MONSTER, CHAR_DOOR) && visible->character_below == CHAR_DOOR;
    ok = ok && is_mapped_tile(x + 2, y + 1, CHAR_STAIRS, CHAR_STAIRS);
    ok = ok && is_mapped_tile(x - 2, y + 1, CHAR_SOLID_ROCK, CHAR_FLOOR);
    ok = ok && is_mapped_tile(x - 3, y + 1, CHAR_SOLID_ROCK, CHAR_POTION);

    // a rejtett csapda látható csapda lett, a típusa megmaradt; a szörny alattinak a szörny emléke lett a jele, a tárgy alatti rejtve maradt
    ok = ok && is_mapped_tile(x - 1, y + 1, CHAR_TRAP, CHAR_TRAP) && is_trap_tile_flags(x - 1, y + 1, true, TRAP_TYPE_BEAR);
    ok = ok && is_mapped_tile(x + 3, y + 2, SCROLL_TEST_MONSTER, CHAR_TRAP) && is_trap_tile_flags(x + 3, y + 2, true, TRAP_TYPE_DART);
    ok = ok && trapped->character_below == CHAR_TRAP;
    ok = ok && is_mapped_tile(x - 4, y + 1, CHAR_SOLID_ROCK, CHAR_POTION) && is_trap_tile_flags(x - 4, y + 1, false, TRAP_TYPE_RUST);

    // a folyosó: minden mezője folyosójellel, látottként; a titkos folyosó folyosó lett, a tárgy és a szörny helyén is folyosójel
    for (uint8_t offset = 2; offset <= 5; offset++) {
        uint8_t flags = get_map_flags(x + reach + offset, y);
        ok = ok && get_seen_character(x + reach + offset, y) == CHAR_PASSAGE && (flags & (TILE_SEEN | TILE_REAL)) == (TILE_SEEN | TILE_REAL);
    }
    ok = ok && get_map_character(x + reach + 3, y) == CHAR_PASSAGE && get_map_character(x + reach + 4, y) == CHAR_POTION;
    ok = ok && hidden->character_below == CHAR_PASSAGE;

    // a kőzet nem rajzolódik
    ok = ok && is_mapped_tile(x - reach - 1, y, CHAR_SOLID_ROCK, CHAR_SOLID_ROCK);

    // szörnyérzékeléssel a nem látott szörny jele (az inverz) is a helyén marad, csak az emléke frissül
    draw_tile(x + reach + 5, y, SCROLL_TEST_MONSTER + INVERSE_OFFSET);
    hidden->character_below = CHAR_SOLID_ROCK;
    game.timers[TIMER_MONSTER_DETECTION] = SCROLL_TEST_TIMER_TURNS;
    read_scroll(add_scroll_to_pack(SCROLL_MAGIC_MAPPING));
    ok = ok && get_seen_character(x + reach + 5, y) == SCROLL_TEST_MONSTER + INVERSE_OFFSET && hidden->character_below == CHAR_PASSAGE;

    clear_scroll_scene();
    return ok;
}

// a teleport próbájának egyetlen szobája a térkép jobb szélén, 3 × 3-as, falai helyén kőzettel: az egyetlen járható mezője a közepén
// a lépcső, így a teleport oda visz
#define TELEPORT_TEST_ROOM_X  (MAP_COLUMNS - 5)
#define TELEPORT_TEST_ROOM_Y  (MAP_TOP_ROW + 4)
#define TELEPORT_TEST_KEY     'x'                  // az előre leütött billentyű

int test_teleport(uint16_t i)
{
    put_scroll_scene();
    uint8_t x = SCROLL_PLAYER_X;
    uint8_t y = SCROLL_PLAYER_Y;

    // a 0. szoba a jobb szélre kerül (a többi fantom); az 1. folyosórendszer sötét
    struct Room *room = &game.rooms[0];
    room->x = TELEPORT_TEST_ROOM_X;
    room->y = TELEPORT_TEST_ROOM_Y;
    room->width = 3;
    room->height = 3;
    room->flags = 0;
    game.rooms[PASSAGE_ROOM_INDEX(1)].flags = ROOM_PHANTOM | ROOM_DARK;
    uint8_t stairs_x = TELEPORT_TEST_ROOM_X + 1;
    uint8_t stairs_y = TELEPORT_TEST_ROOM_Y + 1;
    set_map_character(stairs_x, stairs_y, CHAR_STAIRS);

    // a játékos a folyosón, mellette nem, de a folyosón egy alvó kapzsi szörny (a kapzsit a folyosó elhagyása biztosan felébresztené)
    for (uint8_t offset = 0; offset <= 2; offset++) {
        set_map_character(x + offset, y, CHAR_PASSAGE);
        add_map_flags(x + offset, y, MAPPING_TEST_PASSAGE);
    }
    game.player.room = get_room_at(x, y);
    struct Monster *greedy = get_monster(create_monster(SCROLL_TEST_MONSTER, x + 2, y));
    greedy->flags |= MONSTER_GREEDY;

    // fogva tartva, medvecsapdában, futás közben, egy előre leütött billentyűvel, a lépcsőt még nem látta
    game.flytrap_grip = 1;
    game.bear_trap_turns = BEAR_TRAP_TURNS;
    start_running(1, 0, false);
    put_key_into_buffer(TELEPORT_TEST_KEY);
    game.has_seen_stairs = false;
    game.view_window_x = 0;

    // más szobába került: azonosítódik; a lépcsőn áll, és látta; a nézőablak követi; a fogás, a medvecsapda és a futás véget ért, a
    // billentyű elveszett; a folyosó szörnye alszik
    bool ok = is_identified_when_read(SCROLL_TELEPORTATION);
    ok = ok && game.player.x == stairs_x && game.player.y == stairs_y && game.player.room == 0 && game.has_seen_stairs;
    ok = ok && game.player.x >= game.view_window_x && game.player.x < game.view_window_x + VIEW_WINDOW_WIDTH;
    ok = ok && get_seen_character(stairs_x, stairs_y) == CHAR_PLAYER && get_seen_character(x, y) == CHAR_PASSAGE;
    ok = ok && game.flytrap_grip == 0 && game.bear_trap_turns == 0 && !is_running() && read_key() == 0;
    ok = ok && !(greedy->flags & MONSTER_RUNNING);

    // ugyanabba a szobába (ugyanarra a mezőre) kerülve nem azonosítódik
    ok = ok && !is_identified_when_read(SCROLL_TELEPORTATION) && game.player.x == stairs_x && game.player.y == stairs_y;

    clear_scroll_scene();
    return ok;
}

int test_identify_scrolls(uint16_t i)
{
    put_scroll_scene();
    memset(game.potion_knowledge, SUBTYPE_UNKNOWN, sizeof(game.potion_knowledge));
    memset(game.stick_knowledge, SUBTYPE_UNKNOWN, sizeof(game.stick_knowledge));

    // üres csomagnál nincs kérdés, de maga a tekercs azonosítódik
    game.scroll_knowledge[SCROLL_IDENTIFY_POTION] = SUBTYPE_UNKNOWN;
    bool ok = is_read_message(SCROLL_IDENTIFY_POTION, "You don't have anything in your pack to identify.");
    ok = ok && game.scroll_knowledge[SCROLL_IDENTIFY_POTION] == SUBTYPE_IDENTIFIED;

    // a csomag: a) elnevezett típusú bájital, b) buzogány, c) pálca
    uint8_t potion = add_item_to_pack(create_item(ITEM_TYPE_POTION, POTION_HEALING));
    uint8_t mace = add_item_to_pack(create_item(ITEM_TYPE_WEAPON, WEAPON_MACE));
    uint8_t stick = add_item_to_pack(create_item(ITEM_TYPE_STICK, STICK_LIGHT));
    uint8_t name_index = store_name("x");
    game.potion_knowledge[POTION_HEALING] = name_index;

    // ESC-re és rossz fajtára újra kérdez; a bájital és a típusa azonosítódik, és a típus neve felszabadul
    ok = ok && read_new_scroll_with_keys(SCROLL_IDENTIFY_POTION, "\033ba");
    ok = ok && game.potion_knowledge[POTION_HEALING] == SUBTYPE_IDENTIFIED && (get_item(potion)->flags & ITEM_KNOWN);
    ok = ok && store_name("y") == name_index;

    // a fegyver azonosítva, utána a neve
    message_clear();
    ok = ok && read_new_scroll_with_keys(SCROLL_IDENTIFY_WEAPON, "b") && (get_item(mace)->flags & ITEM_KNOWN);
    ok = ok && is_message_bar_text("A +0,+0 mace.");

    // a pálca a gyűrűk és pálcák tekercsével
    ok = ok && read_new_scroll_with_keys(SCROLL_IDENTIFY_RING_OR_STICK, "c");
    ok = ok && game.stick_knowledge[STICK_LIGHT] == SUBTYPE_IDENTIFIED && (get_item(stick)->flags & ITEM_KNOWN);

    // páncél nélkül a `*` üres listája után nincs azonosítás
    ok = ok && read_new_scroll_with_keys(SCROLL_IDENTIFY_ARMOR, "*") && is_message_bar_text("You don't have anything appropriate.");

    // a kötegből elolvasott tekercs maradéka is választható
    uint8_t scrolls = add_scroll_to_pack(SCROLL_IDENTIFY_SCROLL);
    add_scroll_to_pack(SCROLL_IDENTIFY_SCROLL);
    char letter_keys[2] = { get_item(scrolls)->location.pack_letter, 0 };
    set_test_keys(letter_keys);
    read_scroll(scrolls);
    ok = ok && read_key() == 0 && get_item(scrolls)->count == 1 && (get_item(scrolls)->flags & ITEM_KNOWN);
    set_test_keys(NULL);

    memset(game.potion_knowledge, SUBTYPE_UNKNOWN, sizeof(game.potion_knowledge));
    memset(game.stick_knowledge, SUBTYPE_UNKNOWN, sizeof(game.stick_knowledge));
    clear_scroll_scene();
    return ok;
}

// egy scare monster tekercs a padlóra, a játékos mezőjére; az eredmény a tárgy indexe
static uint8_t put_scare_monster_under_player(void)
{
    uint8_t index = create_item(ITEM_TYPE_SCROLL, SCROLL_SCARE_MONSTER);
    put_item_on_floor(index, game.player.x, game.player.y);
    return index;
}

int test_scare_monster_pickup(uint16_t i)
{
    put_scroll_scene();
    set_map_character(game.player.x, game.player.y, CHAR_FLOOR);

    // az első felvétel rendben, és a tekercs megtaláltnak számít
    uint8_t scroll = put_scare_monster_under_player();
    message_clear();
    pick_up_item(scroll);
    bool ok = is_item_in_pack(scroll) && (get_item(scroll)->flags & ITEM_FOUND);
    ok = ok && is_message_bar_text("You now have a scroll of scare monster (a).");

    // lerakva, majd újra felvéve porrá válik: lekerül a padlóról, és a rekordja felszabadul
    drop_item(scroll);
    message_clear();
    pick_up_item(scroll);
    ok = ok && is_message_bar_text("The scroll turns to dust as you pick it up.");
    ok = ok && game.first_pack_item == NO_ITEM && game.first_floor_item == NO_ITEM && game.item_count == 0;
    ok = ok && get_map_character(game.player.x, game.player.y) == CHAR_FLOOR;

    // a kötegből lerakott darab is viszi a jelzőt; a köteg maradéka a csomagban marad
    uint8_t stack = put_scare_monster_under_player();
    pick_up_item(stack);
    pick_up_item(put_scare_monster_under_player());
    drop_item(stack);
    uint8_t piece = game.first_floor_item;
    ok = ok && piece != stack && (get_item(piece)->flags & ITEM_FOUND);
    pick_up_item(piece);
    ok = ok && game.first_floor_item == NO_ITEM && is_item_in_pack(stack) && get_item(stack)->count == 1;

    // betelt csomagnál is porrá válik
    drop_item(stack);
    uint8_t potions = add_item_to_pack(create_item(ITEM_TYPE_POTION, POTION_HEALING));
    get_item(potions)->count = MAX_PACK;
    message_clear();
    pick_up_item(game.first_floor_item);
    ok = ok && is_message_bar_text("The scroll turns to dust as you pick it up.") && game.first_floor_item == NO_ITEM;

    clear_scroll_scene();
    return ok;
}

#define SCARE_TEST_ROUNDS  30                   // ennyi körön át lép a szörny a scare monster tekercsen álló játékos felé

int test_scare_monster_floor(uint16_t i)
{
    put_scroll_scene();
    uint8_t x = SCROLL_PLAYER_X;
    uint8_t y = SCROLL_PLAYER_Y;

    // 5 × 3 padló; a játékos és a mellette lévő mező alatt scare monster tekercs, a túloldalon egy üldöző szörny
    for (uint8_t tile_y = y - 1; tile_y <= y + 1; tile_y++) {
        for (uint8_t tile_x = x - 2; tile_x <= x + 2; tile_x++) {
            set_map_character(tile_x, tile_y, CHAR_FLOOR);
        }
    }
    put_scare_monster_under_player();
    put_item_on_floor(create_item(ITEM_TYPE_SCROLL, SCROLL_SCARE_MONSTER), x + 1, y);
    struct Monster *monster = get_monster(create_monster(SCROLL_TEST_MONSTER, x + 2, y));
    start_monster_running(monster);

    // a szörny egyik tekercsre sem lép rá, zavarodottan sem, és a játékost sem támadja meg
    bool ok = true;
    for (uint8_t round = 0; round < SCARE_TEST_ROUNDS; round++) {
        if (round % 2 == 0) {
            monster->flags |= MONSTER_CONFUSED;
        }
        move_monsters();
        ok = ok && !(monster->x == x + 1 && monster->y == y) && !(monster->x == x && monster->y == y);
    }
    ok = ok && game.player.hit_points == game.player.max_hit_points;

    // a zavarodott játékos sem lép rá: a kőzet felé lépne, és a véletlen lépés egyetlen járható célja a mellette fekvő tekercs
    remove_monster(monster);
    for (uint8_t tile_y = y - 1; tile_y <= y + 1; tile_y++) {
        for (uint8_t tile_x = x - 2; tile_x <= x + 2; tile_x++) {
            if (tile_y != y || (tile_x != x && tile_x != x + 1)) {
                set_map_character(tile_x, tile_y, CHAR_SOLID_ROCK);
            }
        }
    }
    game.timers[TIMER_CONFUSION] = SCROLL_TEST_TIMER_TURNS;
    for (uint8_t round = 0; round < SCARE_TEST_ROUNDS; round++) {
        move_player(-1, 0);
    }
    ok = ok && game.player.x == x && game.player.y == y;
    game.timers[TIMER_CONFUSION] = 0;

    clear_scroll_scene();
    return ok;
}

int test_scare_monster_destination(uint16_t i)
{
    put_scroll_scene();

    // a nimfa mindig a szobája első tárgyára megy; a játékos más szobában van, így a nimfát nem látja
    struct Monster *nymph = get_monster(create_monster('N', SCROLL_PLAYER_X + 5, SCROLL_PLAYER_Y));
    game.player.room = 1;
    uint8_t potion = create_item(ITEM_TYPE_POTION, POTION_HEALING);
    put_item_on_floor(potion, SCROLL_PLAYER_X + 6, SCROLL_PLAYER_Y);
    put_item_on_floor(create_item(ITEM_TYPE_SCROLL, SCROLL_SCARE_MONSTER), SCROLL_PLAYER_X + 7, SCROLL_PLAYER_Y);

    // a lista elején a tekercs, de a célpont a bájital; nélküle a játékos
    bool ok = choose_monster_destination(nymph) == potion;
    take_item_from_floor(potion);
    ok = ok && choose_monster_destination(nymph) == DESTINATION_PLAYER;

    clear_scroll_scene();
    return ok;
}

#define COLOR_TEST_READ_COUNT  20               // ennyiszer olvassa el hallucinálva a monster confusiont
#define COLOR_TEST_TEXT_SIZE   40

int test_hallucinated_colors(uint16_t i)
{
    put_scroll_scene();
    game.timers[TIMER_HALLUCINATION] = SCROLL_TEST_TIMER_TURNS;

    // hallucinálva a szín mindig egy bájitalszín, de nem mindig a vörös
    char expected[COLOR_TEST_TEXT_SIZE];
    bool ok = true;
    uint8_t red_count = 0;
    for (uint8_t read = 0; read < COLOR_TEST_READ_COUNT; read++) {
        message_clear();
        read_scroll(add_scroll_to_pack(SCROLL_MONSTER_CONFUSION));
        bool is_valid = false;
        for (uint8_t color = 0; color < POTION_COLOR_COUNT; color++) {
            char *end = copy_text(expected, "Your hands begin to glow ", COLOR_TEST_TEXT_SIZE - 1);
            end = copy_text_from_table(end, text_potion_colors, color, COLOR_TEST_TEXT_SIZE - 2 - (end - expected));
            end[0] = '.';
            end[1] = 0;
            if (is_message_bar_text(expected)) {
                is_valid = true;
                if (color == POTION_COLOR_RED) {
                    red_count++;
                }
            }
        }
        ok = ok && is_valid;
    }
    ok = ok && red_count < COLOR_TEST_READ_COUNT;

    clear_scroll_scene();
    return ok;
}

#define CANHUH_TEST_LEVEL       EXPERIENCE_LEVEL_MAX    // ezen a szinten a játékos ütése mindig talál
#define CANHUH_TEST_HIT_POINTS  1000                    // ennyi HP-val a szörny túléli az ütést

// kamikaze f-harc a jobbra álló szörny ellen egy ütésre: a hit/miss üzenet elmarad, csak a CANHUH és a halál üzenete látszik
static void hit_right_monster(void)
{
    message_clear();
    start_fight(1, 0, true);
    stop_fight();
}

int test_monster_confusion_hit(uint16_t i)
{
    put_scroll_scene();
    game.player.experience_level = CANHUH_TEST_LEVEL;
    struct Monster *monster = get_monster(create_monster(SCROLL_TEST_MONSTER, SCROLL_PLAYER_X + 1, SCROLL_PLAYER_Y));
    monster->hit_points = CANHUH_TEST_HIT_POINTS;

    // CANHUH nélkül a találat nem zavar össze
    hit_right_monster();
    bool ok = !(monster->flags & MONSTER_CONFUSED) && is_message_bar_empty();

    // az első találat összezavarja a szörnyet, a második már nem ír üzenetet
    read_scroll(add_scroll_to_pack(SCROLL_MONSTER_CONFUSION));
    hit_right_monster();
    ok = ok && (monster->flags & MONSTER_CONFUSED) && !game.can_confuse_monster;
    ok = ok && is_message_bar_text("Your hands stop glowing red. The zombie appears confused.");
    hit_right_monster();
    ok = ok && is_message_bar_empty();

    // vakon (szörnyérzékeléssel, hogy célpont legyen) csak a kéz üzenete jön
    monster->flags &= ~MONSTER_CONFUSED;
    game.can_confuse_monster = true;
    game.timers[TIMER_BLINDNESS] = SCROLL_TEST_TIMER_TURNS;
    game.timers[TIMER_MONSTER_DETECTION] = SCROLL_TEST_TIMER_TURNS;
    hit_right_monster();
    ok = ok && (monster->flags & MONSTER_CONFUSED) && is_message_bar_text("Your hands stop glowing red.");
    game.timers[TIMER_BLINDNESS] = 0;
    game.timers[TIMER_MONSTER_DETECTION] = 0;

    // ha a szörny meghal, a „confused” üzenet elmarad
    monster->hit_points = 1;
    game.can_confuse_monster = true;
    hit_right_monster();
    ok = ok && game.monster_count == 0 && is_message_bar_text("Your hands stop glowing red. You have defeated the zombie.");

    clear_scroll_scene();
    return ok;
}

#include "checks.h"
#include "test_runner.h"

#include <stddef.h>
#include <string.h>

#include "../platform/disk.h"
#include "../platform/key.h"
#include "../platform/screen.h"
#include "../explore.h"
#include "../game.h"
#include "../hunger.h"
#include "../item_names.h"
#include "../items.h"
#include "../level.h"
#include "../map.h"
#include "../message.h"
#include "../monsters.h"
#include "../pack.h"
#include "../player.h"
#include "../potions.h"
#include "../rooms.h"
#include "../save.h"
#include "../state.h"
#include "../view.h"
#include "tests.h"

// a szélsőséges állapotok mentései a kiadási build kézi ellenőrzéséhez: mindegyik a játék saját függvényeivel áll elő (szintgenerálás,
// tárgy- és szörnylétrehozás, bájitalivás), az invariánsok (checks.h) ellenőrzése után a játék mentése írja ki a program lemezére;
// a kiadási build a címképernyő R pontjával tölti be, és a betöltés törli, ezért egy mentés egyszer tölthető be

// a seedek rögzítettek, így minden futás ugyanazokat a mentéseket írja
#define LEVEL_254_SEED     2540UL
#define FULL_PACK_SEED     2300UL
#define FULL_TABLES_SEED   4096UL
#define CURSED_SEED        1313UL
#define EFFECTS_SEED       4444UL
#define AMULET_SEED        2600UL

#define FULL_PACK_DEPTH    5
#define FULL_TABLES_DEPTH  10
#define CURSED_DEPTH       3
#define EFFECTS_DEPTH      4

// a 254. szint státuszsora a legszélesebb reális értékekkel (3.3): 6 jegyű arany, 3 jegyű HP, Hungry
#define WIDEST_GOLD        999999UL
#define WIDEST_HIT_POINTS  999

// a mélyebb szinteken a játékos erősebben indul, hogy a kézi ellenőrzés alatt ne haljon meg rögtön (mint a robotprogramban)
#define FULL_TABLES_EXPERIENCE_LEVEL  8
#define AMULET_EXPERIENCE_LEVEL       13

// az amulettes mentés: a legmélyebb elért szint az amulett szintje, az arany és a csomag tárgyai az eladási listához
#define AMULET_GOLD                1234
#define AMULET_EXTRA_ITEM_COUNT    7

// a zavarodottság és a lebegés ideje a bájital után ennyi kör, hogy a kézi ellenőrzés alatt ne járjon le (a bájitalé kb. 20, illetve 30)
#define EFFECTS_TIMER_TURNS  300

#if AMULET_EXPERIENCE_LEVEL > EXPERIENCE_LEVEL_MAX || FULL_TABLES_EXPERIENCE_LEVEL > EXPERIENCE_LEVEL_MAX
    #error "a kezdő tapasztalati szint nagyobb a legnagyobbnál"
#endif

#if CURSED_DEPTH >= AMULET_LEVEL || EFFECTS_DEPTH >= AMULET_LEVEL || FULL_PACK_DEPTH >= AMULET_LEVEL || FULL_TABLES_DEPTH >= AMULET_LEVEL
    #error "az amulett csak az amulettes mentésben legyen"
#endif

// az utoljára sérült invariáns neve a tesztlista utáni kiíráshoz; NULL, ha egyik sem sérült
static const char *broken_invariant;

// új játék a seeddel, a szint generálása a depth mélységen; a képernyőhöz nem nyúl (show_saved_level)
static void prepare_saved_game(uint32_t seed, uint8_t depth)
{
    prepare_new_game(seed);
    game.dungeon_level = depth;
    game.max_level = depth;
    generate_level();
    start_wandering_monster_timer();
}

// a játékos tapasztalati szintje a level szint küszöbére, a HP-t a szintlépés dobja hozzá, mint a játékban
static void raise_experience_level(uint8_t level)
{
    // a szint küszöbe az előző szint indexén
    game.player.experience = experience_thresholds[level - 2];
    update_experience_level();
}

// a játékos a lépcsőre áll; hamis, ha ott szörny áll
static bool move_player_to_stairs(void)
{
    if (get_map_flags(game.stairs_x, game.stairs_y) & TILE_MONSTER) return false;

    game.player.x = game.stairs_x;
    game.player.y = game.stairs_y;
    game.player.room = get_room_at(game.player.x, game.player.y);
    return true;
}

// a játékos körüli első üres padló- vagy folyosó-mező (soronként, balról jobbra), amely a játékos mezőjéről látszik, és nem áll rajta
// szörny; hamis, ha nincs ilyen
static bool find_free_tile_next_to_player(uint8_t *x, uint8_t *y)
{
    for (int8_t offset_y = -1; offset_y <= 1; offset_y++) {
        for (int8_t offset_x = -1; offset_x <= 1; offset_x++) {
            // a 0. oszlop (sor) előtti mező 255 lesz: azt az is_on_map kívülinek veszi
            uint8_t tile_x = game.player.x + offset_x;
            uint8_t tile_y = game.player.y + offset_y;
            if (!is_on_map(tile_x, tile_y)) continue;
            if (tile_x == game.player.x && tile_y == game.player.y) continue;

            uint8_t character = get_map_character(tile_x, tile_y);
            if (character != CHAR_FLOOR && character != CHAR_PASSAGE) continue;
            if (!is_neighbor_visible(game.player.x, game.player.y, tile_x, tile_y)) continue;
            if (get_map_flags(tile_x, tile_y) & TILE_MONSTER) continue;

            *x = tile_x;
            *y = tile_y;
            return true;
        }
    }
    return false;
}

// a szint kirajzolása, mint új szintnél (new_level): a látott térkép a játékos helyéről indul, így a betöltés utáni rajzolás
// (a látott térképből) ugyanazt mutatja
static void show_saved_level(void)
{
    clear_seen_map();
    center_view_window(game.player.x);
    enter_room(game.player.x, game.player.y);
    forget_previous_position();
}

// az invariánsok után a mentés a name fájlba a játék mentésével; a régi fájl előbb törlődik, így a kérdések közül csak a fájlnévé
// jön (y: a file opció neve); igaz, ha a mentés sikerült
static int write_saved_game(const char *name)
{
    const char *invariant = find_broken_invariant();
    if (invariant != NULL) {
        broken_invariant = invariant;
        return false;
    }

    if (!delete_file(name, options.disk_device)) return false;
    strcpy(options.save_file_name, name);
    set_test_keys("y");
    save_game();
    bool is_saved = has_player_saved();
    clear_game_end();
    return is_saved;
}

// a 254. szint: a játékos a lépcsőn áll (a `>` nem visz lejjebb), a legnagyobb tapasztalati szinten, a legszélesebb státuszsorral
static int write_level_254_save(uint16_t i)
{
    save_test_program_screen();
    prepare_saved_game(LEVEL_254_SEED, DUNGEON_LEVEL_MAX);
    bool is_ok = move_player_to_stairs();
    raise_experience_level(EXPERIENCE_LEVEL_MAX);
    game.player.hit_points = WIDEST_HIT_POINTS;
    game.player.max_hit_points = WIDEST_HIT_POINTS;
    game.gold = WIDEST_GOLD;
    game.food_left = HUNGRY_FOOD_LIMIT - 1;
    game.hunger_state = HUNGER_STATE_HUNGRY;
    show_saved_level();
    is_ok = is_ok && write_saved_game("level254");
    restore_test_program_screen();
    return is_ok;
}

// tele csomag (MAX_PACK hely) véletlen tárgyakkal, és a játékos mellett egy tárgy a padlón a felvételhez
static int write_full_pack_save(uint16_t i)
{
    save_test_program_screen();
    prepare_saved_game(FULL_PACK_SEED, FULL_PACK_DEPTH);
    bool is_ok = true;
    while (is_ok && calculate_pack_slots_used() < MAX_PACK) {
        uint8_t index = create_random_item();
        is_ok = index != NO_ITEM;
        if (is_ok) {
            add_item_to_pack(index);
        }
    }

    uint8_t x;
    uint8_t y;
    is_ok = is_ok && find_free_tile_next_to_player(&x, &y);
    if (is_ok) {
        uint8_t index = create_random_item();
        is_ok = index != NO_ITEM;
        if (is_ok) {
            put_item_on_floor(index, x, y);
        }
    }
    show_saved_level();
    is_ok = is_ok && write_saved_game("fullpack");
    restore_test_program_screen();
    return is_ok;
}

// betelt tárgytábla (véletlen tárgyak a padlón, nem a játékos mezőjén) és betelt szörnytábla (alvó szörnyek a mélységhez illő
// véletlen típussal)
static int write_full_tables_save(uint16_t i)
{
    save_test_program_screen();
    prepare_saved_game(FULL_TABLES_SEED, FULL_TABLES_DEPTH);
    raise_experience_level(FULL_TABLES_EXPERIENCE_LEVEL);

    bool is_ok = true;
    uint8_t x;
    uint8_t y;
    while (is_ok && game.item_count < MAX_ITEMS) {
        is_ok = find_empty_floor(ANY_ROOM, &x, &y);
        if (is_ok && (x != game.player.x || y != game.player.y)) {
            uint8_t index = create_random_item();
            is_ok = index != NO_ITEM;
            if (is_ok) {
                put_item_on_floor(index, x, y);
            }
        }
    }
    while (is_ok && game.monster_count < MAX_MONSTERS) {
        is_ok = find_monster_tile(ANY_ROOM, &x, &y);
        if (is_ok) {
            uint8_t count_before = game.monster_count;
            generate_monster(false, x, y);
            is_ok = game.monster_count > count_before;
        }
    }
    show_saved_level();
    is_ok = is_ok && write_saved_game("fulltables");
    restore_test_program_screen();
    return is_ok;
}

// egy átkozott, -1 modú gyűrű a csomagba és a hand kézre; a tárgy indexe, NO_ITEM, ha betelt a tárgytábla
static uint8_t put_on_cursed_ring(uint8_t hand, uint8_t which)
{
    uint8_t index = create_item(ITEM_TYPE_RING, which);
    if (index == NO_ITEM) return NO_ITEM;

    struct Item *ring = get_item(index);
    ring->properties.ring_modifier = -1;
    ring->flags |= ITEM_CURSED;
    // a gyűrű nem kötegelődik, így a csomagban is ez az indexe
    add_item_to_pack(index);
    game.worn_rings[hand] = index;
    return index;
}

// minden kézben átkozott tárgy: a kezdő buzogány a kézben és a gyűrűs ing, és mindkét kézen egy-egy modos gyűrű
static int write_cursed_save(uint16_t i)
{
    save_test_program_screen();
    prepare_saved_game(CURSED_SEED, CURSED_DEPTH);

    struct Item *weapon = get_item(game.wielded_item);
    weapon->flags |= ITEM_CURSED;
    weapon->properties.weapon.hit_bonus = -1;
    struct Item *armor = get_item(game.worn_armor);
    armor->flags |= ITEM_CURSED;
    armor->properties.armor_class++;

    bool is_ok = put_on_cursed_ring(HAND_LEFT, RING_PROTECTION) != NO_ITEM;
    is_ok = is_ok && put_on_cursed_ring(HAND_RIGHT, RING_ADD_STRENGTH) != NO_ITEM;
    show_saved_level();
    is_ok = is_ok && write_saved_game("cursed");
    restore_test_program_screen();
    return is_ok;
}

// a which bájital a csomagba, és a játékos megissza; a típus előbb ismert, így nincs névkérdés
static bool drink_potion(uint8_t which)
{
    uint8_t index = create_item(ITEM_TYPE_POTION, which);
    if (index == NO_ITEM) return false;

    game.potion_knowledge[which] = SUBTYPE_IDENTIFIED;
    // a csomagban nincs más bájital, így nem kötegelődik, és a csomagban is ez az indexe
    add_item_to_pack(index);
    quaff_potion(index);
    return true;
}

// egyszerre vak, hallucináló, zavarodott és lebegő játékos, a bájitalok megivásával; a zavarodottság és a lebegés tovább tart
static int write_effects_save(uint16_t i)
{
    save_test_program_screen();
    prepare_saved_game(EFFECTS_SEED, EFFECTS_DEPTH);
    show_saved_level();

    bool is_ok = drink_potion(POTION_CONFUSION);
    is_ok = is_ok && drink_potion(POTION_LEVITATION);
    is_ok = is_ok && drink_potion(POTION_HALLUCINATION);
    is_ok = is_ok && drink_potion(POTION_BLINDNESS);
    game.timers[TIMER_CONFUSION] = EFFECTS_TIMER_TURNS;
    game.timers[TIMER_LEVITATION] = EFFECTS_TIMER_TURNS;
    is_ok = is_ok && write_saved_game("effects");
    restore_test_program_screen();
    return is_ok;
}

// az 1. szint az amulettel: a játékos a lépcsőn áll, a `<` a győzelem; a csomagban a kezdőfelszerelés mellett véletlen tárgyak az
// eladási listához
static int write_amulet_save(uint16_t i)
{
    save_test_program_screen();
    prepare_new_game(AMULET_SEED);
    game.max_level = AMULET_LEVEL;
    raise_experience_level(AMULET_EXPERIENCE_LEVEL);
    game.gold = AMULET_GOLD;

    bool is_ok = true;
    uint8_t amulet = create_item(ITEM_TYPE_AMULET, 0);
    add_item_to_pack(amulet);
    for (uint8_t count = 0; count < AMULET_EXTRA_ITEM_COUNT && is_ok; count++) {
        uint8_t index = create_random_item();
        is_ok = index != NO_ITEM;
        if (is_ok) {
            add_item_to_pack(index);
        }
    }

    // az amulettel a mélyebb elért szint alatt nincs arany és tárgy a szinten, mint a játékban felfelé jövet
    generate_level();
    start_wandering_monster_timer();
    is_ok = is_ok && move_player_to_stairs();
    show_saved_level();
    is_ok = is_ok && write_saved_game("amulet");
    restore_test_program_screen();
    return is_ok;
}

static const struct DevTest save_writers[] = {
    { "LEVEL 254", write_level_254_save, 1 },
    { "FULL PACK", write_full_pack_save, 1 },
    { "FULL TABLES", write_full_tables_save, 1 },
    { "CURSED", write_cursed_save, 1 },
    { "EFFECTS", write_effects_save, 1 },
    { "AMULET", write_amulet_save, 1 },
};

int main(void)
{
    init_test_program();
    set_message_more_wait(false);
    // a játékban a main.c állítja be
    options.disk_device = get_game_device();

    put_text("Saves for the release build:");
    move_screen_cursor_to_next_row();
    bool all_ok = run_test_table(save_writers, TEST_COUNT(save_writers));
    if (!all_ok) {
        put_failed_test_names("Save failed: ");
        if (broken_invariant != NULL) {
            put_text("Invariant: ");
            put_text(broken_invariant);
            move_screen_cursor_to_next_row();
        }
    }

    end_test_program(all_ok);
}

#ifndef STATE_H
#define STATE_H

#include <stdint.h>
#include <stdbool.h>

#include "platform/disk.h"

// a logikai térkép mérete; térképmező: x = 0..MAP_COLUMNS-1, y = MAP_TOP_ROW..MAP_TOP_ROW+MAP_ROWS-1
#define MAP_COLUMNS  80                         // default: 80
#define MAP_ROWS     22                         // default: 22
#define MAP_TOP_ROW  1                          // a 0. sor az üzenetsor (default: 1)

// a koordináták 8 bitesek, és két oszlop különbsége (calculate_distance_squared, nézőablak) előjelesen 8 biten is elfér
#if MAP_COLUMNS > 128 || MAP_TOP_ROW + MAP_ROWS > 128
    #error "a térkép túl nagy a 8 bites koordinátákhoz"
#endif

// a logikai képernyő: a térkép fölött az üzenetsor, alatta a státuszsor
#define LOGICAL_SCREEN_ROWS  (MAP_TOP_ROW + MAP_ROWS + 1)     // default: 24

struct Player {
    uint8_t  x;                                 // a pozíció a térképen
    uint8_t  y;
    uint8_t  room;                              // a szobatábla indexe: a szoba, vagy folyosó- és labirintusmezőn a folyosórendszer
    uint8_t  strength;                          // 3..31, gyűrűk nélkül (J42; a gyűrűkkel számolt: calculate_player_strength)
    uint8_t  experience_level;
    int16_t  hit_points;
    int16_t  max_hit_points;
    uint32_t experience;
};

#define DESTINATION_PLAYER  0                   // a szörny célpontja a játékos, nem egy tárgy

// egy szörny a szörnytáblában; az ereje, a sebzése, a neve és a carry értéke a típustáblából jön (monsters.h)
struct Monster {
    uint8_t  x;                                 // a pozíció a térképen
    uint8_t  y;
    uint8_t  room;                              // a szobatábla indexe: a szoba, vagy folyosó- és labirintusmezőn a folyosórendszer
    uint8_t  type;                              // 'A'..'Z'; a típustábla indexe a betű − 'A'
    uint8_t  experience_level;
    int8_t   armor;
    int16_t  hit_points;
    int16_t  max_hit_points;
    uint16_t experience;                        // ennyi XP-t ad, ha megölik
    uint16_t flags;                             // MONSTER_ flagek (monsters.h)
    uint8_t  character_below;                   // a mező képernyőjele a szörny alatt: ez rajzolódik ki, ha elmegy vagy nem látszik (oldch)
    uint8_t  disguise;                          // ezzel a jellel rajzolódik ki: a saját betűje, a xeroc egy tárgyjel
    uint8_t  destination_item;                  // a padlón fekvő tárgy indexe, amely felé tart, vagy DESTINATION_PLAYER
    uint8_t  first_pack_item;                   // a nála lévő tárgyak listájának eleje (0 = nincs)
};

// a szörnytábla mérete; a szörnyekre 1..MAX_MONSTERS index hivatkozik, a 0 a „nincs”
#define MAX_MONSTERS  40                        // default: 40

// a szörnyindex 8 bites, és a 0 foglalt
#if MAX_MONSTERS > 255
    #error "túl sok szörny: a szörnyindex 8 bites"
#endif

// a fegyver bónuszai
struct WeaponBonuses {
    int8_t   hit_bonus;                         // találati bónusz (hplus); átkozott fegyvernél negatív
    int8_t   damage_bonus;                      // sebzésbónusz (dplus)
};

// a tárgy típusonként más jelentésű értéke, közös helyen
union ItemProperties {
    struct WeaponBonuses weapon;                // fegyvernél
    int8_t   armor_class;                       // páncélnál a védelem: minél kisebb, annál jobb
    int8_t   ring_modifier;                     // gyűrűnél a mod, pl. protection +1
    uint8_t  charges;                           // pálcánál a töltések száma
    uint16_t gold_amount;                       // aranynál a mennyiség
};

// a padlón lévő tárgy pozíciója a térképen
struct FloorPosition {
    uint8_t  x;
    uint8_t  y;
};

// a tárgy helye, attól függően, melyik listában van: a padlón a pozíció, a csomagban a betű; egy szörny csomagjában nincs jelentése
union ItemLocation {
    struct FloorPosition floor_position;
    uint8_t  pack_letter;                       // 'a'..'z' (pack.h)
};

// egy tárgy a tárgytáblában; a listákba (a padlón lévő tárgyaké, a csomag) a next fűzi
struct Item {
    uint8_t  type;                              // ITEM_TYPE_ (items.h); szabad helyen ITEM_TYPE_FREE
    uint8_t  which;                             // az altípus a típuson belül
    union ItemLocation location;
    uint8_t  count;                             // darabszám, pl. egy nyílkötegé
    union ItemProperties properties;
    uint8_t  flags;                             // ITEM_ flagek (items.h)
    uint8_t  group;                             // kötegazonosító: a köteg darabjai ugyanezt viselik; 0 = nem köteg
    uint8_t  label;                             // a játékos adta címke indexe a névkészletben (item_names.h), fegyvernél és páncélnál; 0 = nincs
    uint8_t  next;                             // a lista következő tárgyának indexe (0 = vége)
};

// a tárgytábla mérete: a padló, a csomag és a szörnyek csomagjai együtt; a tárgyakra 1..MAX_ITEMS index hivatkozik, a 0 a „nincs”
#define MAX_ITEMS  96                           // default: 96

// a tárgyindex 8 bites, és a 0 foglalt
#if MAX_ITEMS > 255
    #error "túl sok tárgy: a tárgyindex 8 bites"
#endif

// a névkészlet: a játékos adta nevek (a típusé és a tárgy címkéje) közös táblája; a nevekre 1..MAX_NAMES index hivatkozik, a 0 a „nincs”
#define MAX_NAMES        32                     // default: 32
#define NAME_LENGTH_MAX  20                     // egy név legfeljebb ennyi karakter (default: 20)
#define NAME_SIZE        (NAME_LENGTH_MAX + 1)

// a név nem üres, mert az üres beírás a nevet törli; a beviteli mező hossza 8 bites
#if NAME_LENGTH_MAX < 1 || NAME_LENGTH_MAX > 255
    #error "a név hossza 1..255"
#endif

// az azonosítandó tárgytípusok altípusainak száma: ennyi elemű a típusismeret és az álnév tömbje a GameState-ben,
// valamint az esélytábla (items.c) és a nevek listája (texts.c); a többi típusé az items.h-ban van
#define POTION_SUBTYPE_COUNT  14
#define SCROLL_SUBTYPE_COUNT  18
#define RING_SUBTYPE_COUNT    14
#define STICK_SUBTYPE_COUNT   14

// a logikai képernyő SECTOR_GRID_SIZE × SECTOR_GRID_SIZE szektorra osztva
#define SECTOR_GRID_SIZE  3                     // default: 3

// a szobák száma: szektoronként egy, a szoba indexe a szektor indexe
#define ROOM_COUNT  (SECTOR_GRID_SIZE * SECTOR_GRID_SIZE)      // default: 9

#define MAX_EXTRA_CORRIDORS  4                  // a feszítőfa után legfeljebb ennyi extra folyosó-próbálkozás (default: 4)

// a folyosók legnagyobb száma egy szinten: a szomszédos szektorpárok száma, illetve a feszítőfa és az extra folyosók száma közül a kisebb
#define ADJACENT_SECTOR_PAIR_COUNT  (2 * SECTOR_GRID_SIZE * (SECTOR_GRID_SIZE - 1))          // default: 12
#define CORRIDOR_ATTEMPT_LIMIT      (ROOM_COUNT - 1 + MAX_EXTRA_CORRIDORS)                   // default: 12
#define MAX_CORRIDORS  (ADJACENT_SECTOR_PAIR_COUNT < CORRIDOR_ATTEMPT_LIMIT ? ADJACENT_SECTOR_PAIR_COUNT : CORRIDOR_ATTEMPT_LIMIT)   // default: 12

// az ajtótábla mérete: minden folyosónak két vége van
#define MAX_EXITS  (2 * MAX_CORRIDORS)          // default: 24

// a bejegyzések száma 8 bites
#if MAX_EXITS > 255
    #error "túl sok kijárat: az ajtótábla számlálója 8 bites"
#endif

// a folyosórendszerek legnagyobb száma: mindegyikben van legalább egy folyosó
#define MAX_PASSAGES  MAX_CORRIDORS             // default: 12

// a szobatábla: a szobák, utánuk a folyosórendszerek rekordjai
#define ROOM_TABLE_SIZE  (ROOM_COUNT + MAX_PASSAGES)       // default: 21

// a folyosórendszer indexe a szobatáblában a sorszámából (1..MAX_PASSAGES)
#define PASSAGE_ROOM_INDEX(passage_number)  (ROOM_COUNT + (passage_number) - 1)

// a szobaindex 8 bites: a szobatábla ciklusai uint8_t számlálóval mennek, és a 0xff szabad marad (ANY_ROOM)
#if ROOM_TABLE_SIZE > 255
    #error "túl sok szoba: a szobaindex 8 bites"
#endif

// szobaflagek
#define ROOM_PHANTOM  0x01                      // nem igazi szoba: folyosó-csomópont vagy folyosórendszer
#define ROOM_DARK     0x02                      // sötét szoba
#define ROOM_MAZE     0x04                      // labirintus

struct Room {
    uint8_t x;                                  // a bal felső sarok, fallal együtt; fantom szobánál maga a folyosó-csomópont, folyosórendszernél 0
    uint8_t y;
    uint8_t width;                              // a méret falakkal együtt; fantom szobánál és folyosórendszernél 0
    uint8_t height;
    uint8_t flags;
};

#define NO_PASSAGE_NUMBER  0                    // a kijárat nem csatlakozik folyosórendszerhez: a labirintus kijárata maga is folyosó-mező

// egy kijárat az ajtótáblában: folyosóvég egy nem fantom szobán; normál szobánál ajtó (a titkos is), labirintusnál a kijárat folyosó-mezője
struct Exit {
    uint8_t x;
    uint8_t y;
    uint8_t room;                               // a szoba indexe, amelyhez a kijárat tartozik
    uint8_t passage_number;                     // a folyosórendszer sorszáma, amelyhez az ajtó csatlakozik, vagy NO_PASSAGE_NUMBER
};

// a bájitalok időzítői (4.1.1): a GameState.timers indexei; ha egy körben több is lejár, ebben a sorrendben érnek véget
#define TIMER_CONFUSION          0              // zavarodottság (ISHUH)
#define TIMER_HALLUCINATION      1              // hallucináció (ISHALU)
#define TIMER_SEE_INVISIBLE      2              // láthatatlan-látás a bájitaltól, a CANSEE egyik forrása (J5)
#define TIMER_BLINDNESS          3              // vakság (ISBLIND)
#define TIMER_LEVITATION         4              // lebegés (ISLEVIT)
#define TIMER_HASTE              5              // gyorsítás (ISHASTE)
#define TIMER_MONSTER_DETECTION  6              // szörnyérzékelés (SEEMONST)
#define TIMER_COUNT              7

// a két kéz a gyűrűkhöz (8.6): a GameState.worn_rings indexei
#define HAND_LEFT   0
#define HAND_RIGHT  1
#define HAND_COUNT  2

// a legmélyebb szint, innen nincs lefelé út; a mélység 8 bites, és a kincses szoba szörnyei egy szinttel mélyebb szint szerint jönnek létre
#define DUNGEON_LEVEL_MAX  (UINT8_MAX - 1)      // 254

// a játékállapot-blokk: a mentés és a betöltés egyben írja és olvassa (kezdőcím: &game, méret: sizeof(game))
// csak ide kerülhet perzisztens adat; mutató nem, csak index
// a game_state szakaszban van, a fő régió fölött (platform.c); a képernyőmodul fájljai a helyére (a victory és a title csak a
// térképrétegek helyére) töltődnek, és induláskor sem nullázódik: új játék előtt a prepare_new_game nullázza a térképrétegek előtti
// részt, a térképrétegeket és ami utánuk van, az első szint generálása tölti ki
// a mentésfájl formátumverziója (10.7): eggyel nő minden olyan változásnál, amely után egy régi mentés betöltése hibás állapotot
// adna, mert a betöltés csak a verziót, a hosszt és az összeget ellenőrzi:
// - a GameState vagy az Options elrendezése (új, törölt, átméretezett vagy áthelyezett mező, a méretüket adó konstansok is);
// - egy mező értékeinek jelentése (pl. a flagbitek, a típus- és altípuskódok, az időzítők és a táblák sorrendje), akkor is, ha a
//   méret nem változik;
// - a mentésfájl saját formátuma (a fejléc, a tömörítés, az elrejtés, az összeg, save.c)
#define SAVE_FORMAT_VERSION  3

// a beállításfájl (rogue.cfg) formátumverziója (10.7): eggyel nő az Options minden olyan változásánál, mint a SAVE_FORMAT_VERSION;
// ismeretlen verziónál a fájl figyelmen kívül marad (options_file.c)
#define OPTIONS_FILE_FORMAT_VERSION  1

struct GameState {
    uint32_t seed;
    uint8_t  dungeon_level;                     // 1..DUNGEON_LEVEL_MAX
    uint8_t  max_level;                         // a legmélyebb eddig elért szint; amulettel csak ott van arany és tárgy (level.c)
    uint8_t  levels_without_food;               // hány szint óta nem generálódott étel (no_food, items.h); 255-nél megáll

    uint32_t gold;
    struct Player player;
    uint8_t  max_strength;                      // a legnagyobb elért erő, gyűrűk nélkül
    int16_t  food_left;                         // az étel: körönként fogy, legfeljebb STOMACH_SIZE (hunger.h); 0 alatt is fogy, az éhhalálig
    uint8_t  hunger_state;                      // HUNGER_STATE_ (hunger.h): rendben, Hungry, Weak, Faint
    uint8_t  quiet_turns;                       // a regeneráció számlálója (regen_counter): a harc és a legutóbbi gyógyulás óta eltelt körök
    uint8_t  turns_unable_to_act;               // alvás, ájulás, fagyás: ennyi körig nem cselekedhet a játékos
    uint8_t  flytrap_grip;                      // a Venus flytrap szorítása: ennyit sebez a mellé ütése; ha nagyobb 0-nál, a játékos fogva van
    uint8_t  bear_trap_turns;                   // ennyi lépésig nem szabadul a medvecsapdából: minden lépése csak ezt csökkenti
    bool     can_confuse_monster;               // a következő sikeres ütés összezavarja a szörnyet (CANHUH, a monster confusion tekercstől)
    uint16_t timers[TIMER_COUNT];               // a bájitalok időzítői (TIMER_): hátralévő körök; a hatás pontosan addig tart, amíg nem 0
    uint8_t  wander_timer;                      // a vándorló szörny dobásaiig hátralévő körök; 0: dobás WANDER_CHECK_INTERVAL körönként (monsters.h)
    uint8_t  wander_check_tick;                 // a vándorló dobásai közötti körök számlálója (between)

    // a tárgytípusok ismerete és álneve (item_names.h); az álnév egy lista indexe (texts.h)
    uint8_t  potion_knowledge[POTION_SUBTYPE_COUNT];    // altípusonként SUBTYPE_UNKNOWN, a játékos adta név indexe vagy SUBTYPE_IDENTIFIED (know)
    uint8_t  scroll_knowledge[SCROLL_SUBTYPE_COUNT];
    uint8_t  ring_knowledge[RING_SUBTYPE_COUNT];
    uint8_t  stick_knowledge[STICK_SUBTYPE_COUNT];
    uint8_t  potion_colors[POTION_SUBTYPE_COUNT];       // a szín (text_potion_colors)
    uint8_t  ring_stones[RING_SUBTYPE_COUNT];           // a kő (text_ring_stones)
    uint8_t  stick_materials[STICK_SUBTYPE_COUNT];      // az anyag a közös listában (text_stick_materials): fémnél pálca, fánál bot
    uint16_t scroll_title_seed;                         // a tekercsfeliratok minden kiíráskor ebből állnak elő, nem tárolódnak
    char     name_pool[MAX_NAMES][NAME_SIZE];           // a névkészlet (item_names.h): a nevek nullával lezárva; a szabad hely üres szöveg

    struct Room rooms[ROOM_TABLE_SIZE];         // a szobák, utánuk a folyosórendszerek: az n. rendszer indexe ROOM_COUNT + n - 1
    struct Exit exits[MAX_EXITS];               // az ajtótábla: a szint összes kijárata, a felvétel sorrendjében
    uint8_t  exit_count;
    struct Monster monsters[MAX_MONSTERS];      // a szörnytábla: tömör, a szörnyek a létrehozás sorrendjében (monsters.h)
    uint8_t  monster_count;                     // a szörnyek száma: az 1..monster_count indexek foglaltak
    struct Item items[MAX_ITEMS];               // a tárgytábla: a szabad helyet a típus jelzi (items.h)
    uint8_t  item_count;                        // a tárgytábla foglalt helyeinek száma
    uint8_t  first_floor_item;                  // a padlón lévő tárgyak listájának eleje (0 = üres)
    uint8_t  first_pack_item;                   // a csomag listájának eleje (0 = üres; pack.h)
    uint8_t  wielded_item;                      // a kézben tartott tárgy a csomagból: bármi lehet, ami nem páncél (0 = üres kéz; equipment.h)
    uint8_t  worn_armor;                        // a viselt páncél a csomagból (0 = nincs)
    uint8_t  worn_rings[HAND_COUNT];            // a felhúzott gyűrűk a csomagból, kezenként (HAND_; 0 = nincs)
    uint8_t  stairs_x;                          // a lépcső helye (place_stairs)
    uint8_t  stairs_y;
    bool     has_seen_stairs;                   // látta-e már a játékos a lépcsőt: a hallucináció a látott lépcsőt nem cseréli le (3.2)

    // innen a blokk végéig a képernyőmodul victory fájlja is felülírja (platform.c): ide csak az kerülhet, amit a győzelem után
    // (az eladás és a lista) már semmi nem olvas
    uint8_t  map_characters[MAP_ROWS][MAP_COLUMNS]; // a MAP karakterrétege: a mező valódi jele, a logikai y sora a [y - MAP_TOP_ROW]
    uint8_t  map_flags[MAP_ROWS][MAP_COLUMNS];      // a MAP flagrétege: a mezőflagek (map.h)

    uint8_t  view_window_x;                     // a nézőablak bal szélének logikai oszlopa
    uint8_t  seen_map[MAP_ROWS][MAP_COLUMNS];   // a SCREEN réteg, a logikai y sora a [y - MAP_TOP_ROW]; 7. bit = inverz
};

// kezdőérték nélküli (bss) szakasz a game_state régióban (platform.c): a lemezre nem kerül, és induláskor nem nullázódik
#pragma section(game_state, 0, , , bss)

extern struct GameState game;

void reset_game_state(uint32_t seed);   // a fejlesztői build indulásakor és a tesztekben: a teljes blokk nullázása, a seed a megadott

// a beállítások bitjei (4.2.5)
#define OPTION_FOLLOW_PASSAGES  0x01            // futásnál a folyosó kanyarjainak követése
#define OPTION_JUMP_TO_RUN_END  0x02            // futás közben nincs rajzolás, csak a végén
#define OPTION_TOMBSTONE        0x04            // halálkor sírkő, nélküle csak a „Killed by…” sor (4.3)
#define OPTION_FLUSH            0x08            // harcban az előre leütött billentyűk eldobása (flush_typeahead_in_battle)

// a listák megjelenítése (inven, 4.2.6)
#define INVENTORY_CLEAR        0                // külön teljes képernyőn (alapérték)
#define INVENTORY_OVERWRITE    1                // a térkép fölött, a képernyő jobb felső sarkában
#define INVENTORY_SLOW         2                // soronként az üzenetsávban
#define INVENTORY_STYLE_COUNT  3

#define PLAYER_NAME_LENGTH_MAX  15             // a játékos neve legfeljebb ennyi karakter (a sírkőre és a ranglistára)
#define PLAYER_NAME_SIZE        (PLAYER_NAME_LENGTH_MAX + 1)

#define FRUIT_NAME_LENGTH_MAX   15             // a gyümölcs neve legfeljebb ennyi karakter (fruit)
#define FRUIT_NAME_SIZE         (FRUIT_NAME_LENGTH_MAX + 1)

#define SAVE_FILE_NAME_SIZE     (MAX_FILE_NAME_LENGTH + 1)

// a mentés és a betöltés a fejlesztői buildben nincs benne (10.9), a játékban és a tesztprogramokban igen
#if !defined(DEVMODE) || defined(TEST_PROGRAM)
    #define HAS_SAVE_AND_RESTORE
#endif

// a beállítások menüje sincs a fejlesztői buildben (10.9); a device és a file opciót is állítja, ezért csak a mentéssel együtt lehet
#if !defined(DEVMODE) || defined(TEST_PROGRAM)
    #define HAS_OPTIONS_MENU
#endif

// a súgó (`?`) és a jel magyarázata (`/`) sincs a fejlesztői buildben (10.9)
#if !defined(DEVMODE) || defined(TEST_PROGRAM)
    #define HAS_HELP
#endif

// a ranglista sincs a fejlesztői buildben (10.9)
#if !defined(DEVMODE) || defined(TEST_PROGRAM)
    #define HAS_SCORES
#endif

#if defined(HAS_SCORES) && !defined(HAS_SAVE_AND_RESTORE)
    #error "a ranglista a device opció egységén van, amely a mentés mezői között van"
#endif

#if defined(HAS_OPTIONS_MENU) && !defined(HAS_SAVE_AND_RESTORE)
    #error "a beállítások menüje a mentés mezőit (file, device) is állítja"
#endif

// a beállításblokk: a GameState-en kívül, mert a képernyőmodul is használja; az alapértékek a kezdőértékében (state.c), a
// disk_device-é induláskor (main.c); a mentésbe is bekerül, ezért a változásakor a SAVE_FORMAT_VERSION is nőhet (fent)
struct Options {
    uint8_t flags;                              // OPTION_ bitek
    uint8_t inventory_style;                    // INVENTORY_
    char    player_name[PLAYER_NAME_SIZE];      // nullával lezárva
    char    fruit_name[FRUIT_NAME_SIZE];        // a gyümölcs neve (fruit), nullával lezárva; csak 128 alatti kódok (copy_text)
    #ifdef HAS_SAVE_AND_RESTORE
        char    save_file_name[SAVE_FILE_NAME_SIZE];    // a mentésfájl neve (file), nullával lezárva
        uint8_t disk_device;                    // a SEQ fájlok lemezegysége (device)
    #endif
};

extern struct Options options;

#endif

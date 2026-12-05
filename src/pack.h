#ifndef PACK_H
#define PACK_H

#include <stdbool.h>
#include <stdint.h>

// a csomag helyei darabszám szerint: a kötegelt fegyver (nyíl, dart, shuriken, tőr) kötege egy hely, minden más tárgy darabonként egy
#define MAX_PACK  23                            // default: 23

#define FIRST_PACK_LETTER  'a'

// a csomag tárgyának listasora a betűvel kezdődik: "a) a mace"
#define PACK_LIST_PREFIX_LENGTH  3

// minden csomagbeli tárgy legalább egy helyet foglal és egy betűt kap, így a betű mindig elég
#if MAX_PACK > 'z' - FIRST_PACK_LETTER + 1
    #error "a csomagnak több helye van, mint betűje"
#endif

// a csomag a game.first_pack_item kezdetű tárgylista (items.h), típus szerint rendezve;
// bejárás: for (uint8_t index = game.first_pack_item; index != NO_ITEM; index = get_item(index)->next)

uint8_t calculate_pack_slots_used(void);        // a csomag foglalt helyeinek száma
uint8_t find_pack_item_by_letter(uint8_t letter);   // a csomag letter betűjű tárgya; NO_ITEM, ha nincs ilyen
bool is_item_in_pack(uint8_t index);            // a tárgy a csomag listájában van

// a játékosnál van-e az amulett: a csomagjában van-e; nincs külön jelző, így az eredmény a felvétel, a lerakás, a dobás és a lopás
// után is mindig pontos (J29)
bool is_carrying_amulet(void);

// a tárgy befér-e a csomagba: a meglévő kötegéhez csatolt kötegelt fegyver nem foglal új helyet
bool has_pack_room_for(uint8_t index);

// a tárgy a csomagba kerül (8.9), ha befér (has_pack_room_for), és egyik listában sincs:
// - az azonos altípusú bájital, tekercs, étel, illetve az azonos altípusú és kötegazonosítójú fegyver kötegéhez csatolódik,
//   és a rekordja felszabadul; a címkéjét a címke nélküli köteg átveszi, különben a címke is felszabadul;
// - különben a legkisebb szabad betűt kapja, és az azonos altípusúak után kerül, ha nincs ilyen, az azonos típusúak után,
//   ha az sincs, a csomag végére
// az eredmény a csomag tárgya, amelyben most van: a köteg, vagy maga a tárgy
uint8_t add_item_to_pack(uint8_t index);

// a padlón fekvő tárgy felvétele: az arany a pénzhez adódik („you found <n> gold pieces”), más tárgy a csomagba kerül
// („you now have <név> (<betű>)”), és a felvett tárgy lekerül a padlóról; ha nem fér a csomagba, a padlón marad
// („there's no room in your pack”, utána „you moved onto <név>”); a csomagba került tárgy (a köteg) ITEM_FOUND-ot kap, és az
// ITEM_FOUND-os scare monster tekercs porrá válik („the scroll turns to dust as you pick it up”), betelt csomagnál is
void pick_up_item(uint8_t index);

// az `m` parancs üzenete a padlón fekvő tárgyra lépve: „you moved onto <név>”
void report_moving_onto_item(uint8_t index);

// a köteg darabolásához (is_piece: egy darab válik le róla) szabad hely kell a tárgytáblában; ha nincs, „there's no room for that”;
// igaz, ha nincs hely
bool report_no_room_for_piece(bool is_piece);

// a csomag tárgya elhagyja a csomagot (`d`, `t`): a használatban lévő előbb lekerül (release_item); is_piece mellett a kötegről
// egy darab válik le új rekordként, címke nélkül, és a köteg a csomagban marad (a helyét a hívó report_no_room_for_piece-szel
// előre ellenőrzi), különben a tárgy maga kerül ki a csomagból; az eredmény a kivett tárgy, amely egyik listában sincs,
// vagy NO_ITEM, ha a levétel nem sikerült (átkozott, vagy a játékos meghalt az üres körben)
uint8_t take_item_out_of_pack(uint8_t index, bool is_piece);

// `d`: a csomag tárgya a játékos mezőjére kerül, amely üres padló vagy folyosó („dropped <név>”); bájital-, tekercs- és ételkötegből
// egy darab, és a köteg többi darabja a csomagban marad, minden más egészben, a fegyverköteg is; ha a köteg darabolásához
// nincs szabad hely a tárgytáblában, „there's no room for that”, és semmi nem változik; a használatban lévő tárgy előbb lekerül
// (release_item): az átkozott marad, a kézben tartott tárgynál a kéz akkor is kiürül, ha csak egy darab kerül le, a viselt páncél
// egy üres kör után kerül le; igaz, ha időt vitt
bool drop_item(uint8_t index);

// a csomag bájitalából, tekercséből vagy ételéből egy darab elfogy: kötegből egy darab, különben a tárgy kikerül a csomagból, és a rekordja
// felszabadul; ha a tárgy a kézben volt, a kéz kiürül, akkor is, ha a kötegből marad (4.2.6)
void use_up_pack_item(uint8_t index);

// a csomaglista szűrője: mely tárgyak kerülnek a listába
#define PACK_FILTER_ALL       0                 // minden tárgy (`i`, `d`)
#define PACK_FILTER_NAMEABLE  1                 // ami elnevezhető (`c`, can_be_named)
#define PACK_FILTER_WEAPON    2                 // a fegyverek (`w`)
#define PACK_FILTER_ARMOR     3                 // a páncélok (`W`)
#define PACK_FILTER_POTION    4                 // a bájitalok (`q`)
#define PACK_FILTER_SCROLL    5                 // a tekercsek (`r`)
#define PACK_FILTER_RING_OR_STICK  6            // a gyűrűk és a pálcák (identify ring, wand or staff)
#define PACK_FILTER_RING      7                 // a gyűrűk (`P`)
#define PACK_FILTER_STICK     8                 // a pálcák és a botok (`z`)
#define PACK_FILTER_FOOD      9                 // az ételek (`e`)

struct Item;
bool is_item_in_filter(const struct Item *item, uint8_t filter);   // a tárgy átjut-e a csomaglista szűrőjén

// `i` és a tárgy bekérésének `*` listája: a csomag szűrőn átjutó tárgyainak listája (text_list.h), soronként a betű és a név („a) a mace”);
// ha nincs ilyen tárgy, PACK_FILTER_ALL mellett „you are empty handed”, különben „you don't have anything appropriate”, és az eredmény hamis
bool show_pack_list(uint8_t filter);

#endif

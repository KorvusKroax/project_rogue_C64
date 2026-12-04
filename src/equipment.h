#ifndef EQUIPMENT_H
#define EQUIPMENT_H

#include <stdbool.h>
#include <stdint.h>

// a kézben tartott tárgy (game.wielded_item), a viselt páncél (game.worn_armor) és a felhúzott gyűrűk (game.worn_rings): mind
// a csomag tárgya

// a kezdőfelszerelés (5.1)
#define STARTING_ARMOR_ENCHANTMENT  1           // a gyűrűs ing védelme ennyivel jobb az alapértékénél
#define STARTING_MACE_HIT_BONUS     1
#define STARTING_MACE_DAMAGE_BONUS  1
#define STARTING_BOW_HIT_BONUS      1
#define STARTING_ARROW_COUNT_MIN    25
#define STARTING_ARROW_COUNT_RANGE  15          // 25..39

// új játéknál, az üres tárgytáblába: a kezdő csomag (5.1) a betűk sorrendjében: étel, gyűrűs ing (viselve), buzogány (kézben),
// rövid íj, nyílköteg; a páncél és a fegyverek azonosítva
void create_starting_equipment(void);

// a tárgy használatban van: a kézben tartott tárgy, a viselt páncél vagy egy felhúzott gyűrű
bool is_item_in_use(uint8_t index);

// hány kézen van which altípusú gyűrű (0, 1 vagy 2): a kezenként ható gyűrűkhöz
uint8_t count_worn_rings(uint8_t which);

// valamelyik kézen which altípusú gyűrű van (ISWEARING)
bool is_wearing_ring(uint8_t which);

#define TELEPORTATION_RING_CHANCE_DIVISOR  50   // a teleportation gyűrű körönként 1 / ennyi eséllyel teleportál (default: 50)

// a gyűrűk körönkénti hatásai (8.6), a kör AFTER fázisa után, kezenként, a bal kézzel kezdve: searching gyűrűvel keresés (search_around),
// teleportation gyűrűvel 1 / TELEPORTATION_RING_CHANCE_DIVISOR eséllyel teleport (teleport_player); a gyűrű ettől nem azonosítódik;
// az üres körben (waste_time) és a játékos halála után nem hívódik
void apply_worn_ring_effects(void);

// a which altípusú felhúzott gyűrűk modjának összege (a modos gyűrűké, 8.6); ha nincs ilyen gyűrű, 0
int8_t calculate_ring_bonus(uint8_t which);

// `w` előtt: ha a kézben tartott tárgy átkozott, „you can't. It appears to be cursed”, és nem cserélhető; igaz, ha átkozott
bool report_cursed_wielded_item(void);

// `w`: a csomag tárgya a kézbe kerül, bármi, ami nem páncél („you are now wielding <név> (<betű>)”); páncélra „you can't wield armor”,
// használatban lévő tárgyra „That's already in use”; igaz, ha időt vitt
bool wield_item(uint8_t index);

// `W`: a csomag páncélja egy üres kör (waste_time) után felkerül, és azonosítódik („you are now wearing <név>”); ha már van rajta
// páncél, „you are already wearing some. You'll have to take it off first”, nem páncélra „you can't wear that”; ha a játékos
// az üres körben meghal, vagy a nimfa ellopja a páncélt (J34), a parancs ott véget ér; igaz, ha időt vitt
bool wear_armor(uint8_t index);

// a használatban lévő tárgy levétele, mielőtt a tárgy elhagyja a csomagot (`d`): az átkozott marad („you can't. It appears
// to be cursed”), a kézben tartott tárgynál a kéz kiürül, a gyűrű a levétel hatásával kerül le (mint az `R`-nél), a viselt páncél
// egy üres kör (waste_time) után; a használaton kívüli tárgyhoz nem nyúl; igaz, ha a tárgy már nincs használatban, hamis, ha átkozott,
// vagy ha a játékos az üres körben meghalt (a parancs ilyenkor véget ér, de időt vitt)
bool release_item(uint8_t index);

// `T`: a viselt páncél egy üres kör után lekerül („you used to be wearing <betű>) <név>”); ha nincs rajta páncél, „you aren't wearing
// any armor”, átkozottra „you can't. It appears to be cursed”; ha a játékos az üres körben meghal, a parancs ott véget ér;
// igaz, ha időt vitt
bool take_off_armor(void);

// `P`: a csomag gyűrűje egy szabad kézre kerül; ha mindkettő szabad, „left hand or right hand? ” („you are now wearing <név> (<betű>)”,
// a név utótaggal); a see invisible gyűrű kirajzolja a látható láthatatlan szörnyeket, ha eddig nem látszottak, az aggravate monster
// gyűrű felébreszti a szint szörnyeit; nem gyűrűre „it would be difficult to wrap that around a finger” (időbe kerül), használatban
// lévő tárgyra „That's already in use”, két gyűrűnél „you already have a ring on each hand”, és a kézkérdés ESC-je (ezek nem visznek
// időt, J43); igaz, ha időt vitt
bool put_on_ring(uint8_t index);

// `R`: a gyűrű lekerül a kézről, két gyűrűnél a kézkérdés után („was wearing <név>(<betű>)”); a see invisible gyűrű után, ha
// a láthatatlan-látás is megszűnik, a látókörben álló láthatatlan szörnyek eltűnnek; gyűrű nélkül „you aren't wearing any rings”
// és a kézkérdés ESC-je (nem visz időt, J43), átkozottra „you can't. It appears to be cursed” (időbe kerül); igaz, ha időt vitt
bool take_off_ring(void);

// `)`: „you are wielding (<betű>) <név>”, a név utótag nélkül; üres kéznél „you are wielding nothing”
void report_wielded_item(void);

// `]`: „you are wearing (<betű>) <név>”, a név utótag nélkül; páncél nélkül „you are wearing nothing”
void report_worn_armor(void);

// `=`: kezenként egy üzenet, „you are wearing (<betű>) <név> on left hand”, a név utótag nélkül, üres kéznél „you are wearing nothing
// on left hand”; utána ugyanígy a jobb kéz („on right hand”)
void report_worn_rings(void);

#endif

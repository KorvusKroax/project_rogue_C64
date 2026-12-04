#ifndef EXPLORE_H
#define EXPLORE_H

#include <stdint.h>
#include <stdbool.h>

#include "state.h"

// a szörny a játékos látókörében van-e, a láthatatlanságát nem nézve: vakon egyik sem; a szomszédos (átlósan sarkon át nem), a távolabbi
// csak a játékos világos szobájában
bool is_monster_in_sight(const struct Monster *monster);

// a játékos látja-e a szörnyet: a látókörében van, és nem láthatatlan, vagy a játékos látja a láthatatlant (see_monst)
bool is_monster_visible(const struct Monster *monster);

// a játékos látja-e a mezőt: vakon egyiket sem; a szomszédosat (folyosó-mezőn átlósan sarkon át nem), a távolabbit csak a saját világos
// szobájában (cansee)
bool is_tile_visible(uint8_t x, uint8_t y);

// a mező valódi jele, ahogy a játékos látja: a látható szörny álcája, különben a MAP jele; a hallucinációt nem nézi
uint8_t get_visible_character(uint8_t x, uint8_t y);

void enter_room(uint8_t x, uint8_t y);          // a játékos az x, y mező szobájába lép: a szoba szörnyei felébredhetnek; világos szobánál, ha a játékos nem vak, az egész szoba kirajzolódik, a látható szörnyekkel (szörnyérzékeléssel a többi is, inverzen)
void leave_room(uint8_t x, uint8_t y);          // a játékos ajtóról az x, y folyosó-mezőre lép, vagy teleporttal az x, y mezőre kerül: sötét szobánál (vakon nem) a szoba padlója törlődik, a szörnyek jele helyére padló (ajtó) kerül (szörnyérzékeléssel a jelük inverzen marad); a szoba szörnyei felébredhetnek; folyosó- és labirintusmezőről csak a játékos szobája változik

// minden akció előtt: a játékos körüli 3×3 kirajzolása (vakon nem), a látott szomszédos szörnyek felébredhetnek (szörnyérzékeléssel
// a láthatatlan mezője kimarad); végül a játékos jele; hallucinálva a látható szörny véletlen betűt kap, a tárgyak és a még nem látott
// lépcső véletlen tárgyjelet, de csak ha az előző akció időt vitt (did_time_pass)
void look_around(bool did_time_pass);
void forget_previous_position(void);            // új szinten, az enter_room után: a look_around nem töröl a régi szint helyén (J20)

// hallucinálva a kör elején (visuals): a látható tárgyak és a még nem látott, látható lépcső véletlen tárgyjelet kap, a látható szörnyek
// véletlen betűt (az álcázott xeroc tárgyjelet), szörnyérzékeléssel a nem látottak is, inverzen; a teljes szintre, a nézőablaktól
// függetlenül
void reroll_hallucinated_characters(void);

uint8_t calculate_character_left_behind(void);  // a jel, amely a játékos mezőjére kerül, amikor elhagyja

// a keresés esélyei: a rejtett mező 1/(..._ODDS + nehezítés) eséllyel kerül elő; hallucinálva és vakon a nehezítés nő
#define SECRET_DOOR_ODDS              5         // default: 5
#define HIDDEN_TRAP_ODDS              2         // default: 2
#define SECRET_PASSAGE_ODDS           3         // default: 3
#define SEARCH_HALLUCINATION_PENALTY  3         // default: 3
#define SEARCH_BLINDNESS_PENALTY      2         // default: 2

// keresés: a játékos körüli 8 mező közül a rejtettek esélyre előkerülnek; titkos ajtónál „a secret door”, csapdánál „you found <a csapda
// neve>” (hallucinálva egy véletlen csapdáé); bármelyik előkerülése véget vet a futásnak és az ismétlésnek
void search_around(void);

// a rejtett x, y mező esélyre előkerül (a jele ajtó, csapda, illetve folyosó lesz, és látható); igaz, ha előkerült
bool try_to_find_hidden_tile(uint8_t x, uint8_t y);

// a from_x, from_y mezőről a szomszédos x, y mező látszik-e (a térképen belül): folyosó és szoba között csak ajtón át, sarkon át átlósan nem
bool is_neighbor_visible(uint8_t from_x, uint8_t from_y, uint8_t x, uint8_t y);

#endif

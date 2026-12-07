#ifndef COMBAT_H
#define COMBAT_H

#include <stdint.h>
#include <stdbool.h>

#include "items.h"
#include "monsters.h"
#include "player.h"

// a találat: egy HIT_ROLL_SIDES oldalú kocka (0-tól) + a találati bónusz legalább HIT_TARGET_BASE − a támadó szintje − a védő páncélja
#define HIT_ROLL_SIDES   20                     // (default: 20)
#define HIT_TARGET_BASE  20                     // (default: 20)

// a mentődobás: egy SAVING_THROW_SIDES oldalú kocka (1-től) legalább a cél − a játékos szintje / 2 (save_throw)
#define SAVING_THROW_SIDES  20                  // (default: 20)
#define POISON_SAVE_TARGET  14                  // a mérgezés elleni mentődobás célja (default: 14)
#define MAGIC_SAVE_TARGET   17                  // a mágia elleni mentődobás célja (default: 17)

// a mágia elleni mentődobás (save_magic): igaz, ha a játékos ellenáll; magasabb szinten és protection gyűrűvel könnyebb
bool roll_magic_save(void);

// a szörny mágia elleni mentődobása (save_throw): igaz, ha ellenáll; magasabb szinten könnyebb
bool roll_monster_magic_save(const struct Monster *monster);

// a mérgezés elleni mentődobás (save_poison): igaz, ha a játékos ellenáll; magasabb szinten könnyebb
bool roll_poison_save(void);

// a nem cselekvő védőt (alvó szörnyet, cselekvésképtelen játékost) ennyivel könnyebb eltalálni
#define INACTIVE_DEFENDER_HIT_BONUS  4          // (default: 4)

// a különleges támadások a szörny sikeres találata után
#define FREEZE_TURNS_MIN      2                 // az Ice monster fagyasztása: ennyi + rnd(FREEZE_TURNS_RANDOM) kör (default: 2)
#define FREEZE_TURNS_RANDOM   2                 // (default: 2)
#define HYPOTHERMIA_TURNS     50                // ennél több fagyott kör halálos (default: 50)
#define VAMPIRE_DRAIN_CHANCE  30                // a Vampire ennyi százalék eséllyel szív HP-t és max. HP-t (default: 30)
#define VAMPIRE_DRAIN_SIDES   3                 // a szívás egy ekkora kocka (default: 3)
#define WRAITH_DRAIN_CHANCE   15                // a Wraith ennyi százalék eséllyel szív egy szintet (default: 15)
#define WRAITH_DRAIN_SIDES    10                // a szintszívással a HP és a max. HP egy ekkora kockányival csökken (default: 10)

#define RUST_ARMOR_CLASS_LIMIT  9               // a rozsda ennél a védelemnél már nem ront tovább (default: 9)
#define LEPRECHAUN_EXTRA_GOLD_ROLLS  4          // a leprechaun lopása sikertelen, a halálakor hagyott arany sikeres mágia elleni mentődobásnál
                                                // ennyi további aranydobással nagyobb (default: 4)

// a rozsda (az Aquatoré, a rozsdacsapdáé) a viselt páncélon: a védelme eggyel romlik („your armor appears to be weaker now. Oh my!”);
// páncél nélkül, bőrpáncélon és RUST_ARMOR_CLASS_LIMIT védelemtől nincs hatása; a védett páncélról (ITEM_PROTECTED) és maintain armor
// gyűrűvel f-harcon kívül „the rust vanishes instantly”
void rust_armor(void);

// a leprechaun aranya (egy aranydobás és a további dobások) az arany mennyiségének 16 bitjén és az üzenet előjeles számán elfér
#if (LEPRECHAUN_EXTRA_GOLD_ROLLS + 1) * (GOLD_AMOUNT_BASE + GOLD_AMOUNT_PER_LEVEL * DUNGEON_LEVEL_MAX + GOLD_AMOUNT_MIN - 1) > 0x7fff
    #error "a leprechaun aranya nem fér el 15 biten"
#endif

// a fagyás a halálos határ alatt még egyszer hozzáadódhat, és a körök száma 8 bites
#if HYPOTHERMIA_TURNS + FREEZE_TURNS_MIN + FREEZE_TURNS_RANDOM - 1 > 255
    #error "a fagyás körei nem férnek el 8 biten"
#endif

// az erő találati és sebzésbónusza (str_plus, add_dam), az erővel indexelve
extern const int8_t strength_hit_bonus[STRENGTH_MAX + 1];
extern const int8_t strength_damage_bonus[STRENGTH_MAX + 1];

// a kézben tartott tárgy sebzése közelharcban: a fegyvereké típusonként (8.4, a „kézben” oszlop), a fegyvertípusok sorrendjében;
// a boté és a pálcáé az anyaguk szerint (8.7); minden más tárgy 0x0, így a találat csak a bónuszokat sebzi
extern const struct DamageSegment weapon_melee_damage[WEAPON_SUBTYPE_COUNT];
#define STAFF_MELEE_DICE   2                    // (default: 2)
#define STAFF_MELEE_SIDES  3                    // (default: 3)
#define WAND_MELEE_DICE    1                    // (default: 1)
#define WAND_MELEE_SIDES   1                    // (default: 1)

// a dobott fegyver sebzése típusonként (8.4, a „dobva” oszlop), a fegyvertípusok sorrendjében; a nyílé csak íjjal kilőve,
// különben a kézi sebzése; a nem fegyver tárgy dobva is a kézi sebzésével sebez (7.4)
extern const struct DamageSegment weapon_thrown_damage[WEAPON_SUBTYPE_COUNT];

// a szörny neve az üzenetekben: "the " + a típus neve, a nem látott szörnyé "something" (szörnyérzékeléssel ő is a nevén szerepel);
// hallucinálva a képernyőn a szörny helyén látott betűhöz tartozó név; az eredmény a következő hívásig él (set_mname)
#define MONSTER_NAME_TEXT_SIZE  18              // "the " + a leghosszabb név (13) + a lezáró nulla
const char *prepare_monster_name(const struct Monster *monster);

// a játékos megtámadja a szörnyet (fight) közelharcban (missile: NULL) vagy a dobott tárggyal: a futás és az ismétlés megáll, a
// regeneráció számlálója nullázódik, a szörny felébred és üldöz, a támadás dob, és f-harcon kívül kiíródik a hit/miss üzenet
// (dobásnál „the <fegyver> hits <szörny>”, a nem fegyverénél „you hit <szörny>”, illetve „misses”, „you missed”); találatnál a CANHUH elsül (a szörny összezavarodik,
// „your hands stop glowing <red>”, és ha nem hal meg, és a játékos nem vak, „<szörny> appears confused”); ha a szörny meghal,
// kikerül a táblából (a mutató utána a következőre mutat); igaz, ha talált; az álcázott xeroc megtámadása leleplezi („wait! That's
// a xeroc!”): közelharcban dobás nélkül, a dobott tárgy viszont ettől még eltalálhatja
bool attack_monster(struct Monster *monster, const struct Item *missile);

// a magic missile találata: MAGIC_MISSILE_DICE × MAGIC_MISSILE_SIDES, a találatra MAGIC_MISSILE_HIT_BONUS, a sebzésre
// MAGIC_MISSILE_DAMAGE_BONUS, és mindkettőre az erő és a kézben tartott fegyver bónusza (kézben tartott fegyver nélkül is sebez, J9)
#define MAGIC_MISSILE_DICE          1           // (default: 1)
#define MAGIC_MISSILE_SIDES         4           // (default: 4)
#define MAGIC_MISSILE_HIT_BONUS     100         // így mindig talál (default: 100)
#define MAGIC_MISSILE_DAMAGE_BONUS  1           // (default: 1)

// a játékos magic missile-lal támad (a dobott támadás, mint az attack_monster-nél: a futás és az ismétlés megáll, a szörny felébred,
// az álcázott xeroc lelepleződik, de a lövedék ettől még eltalálja); „you hit <szörny>”, a CANHUH elsül, a halott szörny kikerül
void attack_monster_with_magic_missile(struct Monster *monster);

// az elemi sugár találata: BOLT_DICE × BOLT_SIDES, a találatra BOLT_HIT_BONUS, mindkettőre az erő bónusza
#define BOLT_DICE       6                       // (default: 6)
#define BOLT_SIDES      6                       // (default: 6)
#define BOLT_HIT_BONUS  100                     // így mindig talál (default: 100)

// a játékos sugara eltalálja a szörnyet (7.6): mint a magic missile-nál, de „the <bolt_name> hits <szörny>”
void attack_monster_with_bolt(struct Monster *monster, const char *bolt_name);

// egy szörny (a sárkány) sugara eltalálja a szörnyet (7.6, J6): a szörny felébred, az álcázott xeroc lelepleződik, a találat
// shooter_level szinten, erőbónusz nélkül dob; „the <bolt_name> hits <szörny>”; a CANHUH nem sül el; ha a szörny meghal, senki nem
// kap XP-t, és véletlenszerűen „<szörny> dies” vagy „<szörny> is burnt to a crisp” (a mögötte állók előrecsúsznak)
void hit_monster_with_monster_bolt(struct Monster *monster, const char *bolt_name, uint8_t shooter_level);

// a drain life egy célpontja amount HP-t veszít; ha meghal, a játékos megkapja az XP-jét, és csak a látható szörnynél jön a
// „you have defeated”; ha túléli, felébred és üldöz (runto); ha meghal, kikerül a táblából (a mögötte állók előrecsúsznak)
void drain_monster(struct Monster *monster, int16_t amount);

// a szörny megtámadja a játékost (attack): a futás és az ismétlés megáll, a regeneráció számlálója nullázódik; az álcázott xeroc előbb üzenet nélkül leleplezi magát; a támadás dob, és f-harcon
// kívül kiíródik a hit/miss üzenet (az Ice monsternél nem);
// találat után jön a különleges hatás, ha a szörnynek van és nincs kikapcsolva (MONSTER_CANCELLED); a Venus flytrap mellé ütése
// is sebez; a nimfa és a leprechaun a lopással eltűnik: ekkor a szörnytábla eggyel rövidebb, és a mutató a következő szörnyre
// mutat; igaz, ha talált
bool attack_player(struct Monster *monster);

// csak a dobás és a sebzés, üzenet és más hatás nélkül; igaz, ha talált
bool roll_player_attack(struct Monster *monster);         // a szörnynek már ébren kell lennie: alvó szörnyre nem jár a +4
bool roll_monster_attack(const struct Monster *monster);  // a cselekvésképtelen játékos ellen a szörny +4-et kap

// a dobott tárgy támadása (7.4): a szörnynek már ébren kell lennie; a gyűrűk nem hatnak, a nyíl a kézben tartott íjjal kilőve
// a dobott sebzésével és az íj bónuszaival is sebez
bool roll_thrown_attack(struct Monster *monster, const struct Item *missile);

#define THROW_ANIMATION_STEP_FRAMES  2          // a repülő tárgy ennyi képkockáig látszik egy mezőn (10.6)

// a dobott tárgy és a magic missile repülése a játékostól a step_x, step_y irányba, amíg kőzetbe, falba, ajtóba vagy szörnybe nem ütközik
// (a TILE_MONSTER bit szerint, így az álcázott xeroc is megállítja, J12); a megállás mezője (a térkép szélén az utolsó mező) a
// stop_x, stop_y-ba kerül; a character jel a látható, a nézőablakba és az üzenetsáv alá eső mezőkön látszik, mezőnként
// THROW_ANIMATION_STEP_FRAMES képkockáig, előtte a térkép függő változásai is kirajzolódnak (jump_to_run_end mellett ismétlés
// közben nincs rajzolás)
void fly_missile(uint8_t character, int8_t step_x, int8_t step_y, uint8_t *stop_x, uint8_t *stop_y);

// `t` (7.4): a csomag tárgya (kötegből egy darab) a játékostól a step_x, step_y irányba repül (fly_missile); a szörnyet megtámadja (attack_monster), és ha eltalálja, a tárgy elfogy; különben a tárgy az ütközés mezője
// köré esik, és ha nincs helye, elvész („the <szó> vanishes as it hits the ground”: a fegyver típusneve, másnál a fajtája, J8);
// a használatban lévő tárgy előbb lekerül (take_item_out_of_pack: az átkozott marad, és a kör eltelik); ha a köteg darabolásának
// nincs helye, „there's no room for that”; igaz, ha időt vitt
bool throw_item(uint8_t index, int8_t step_x, int8_t step_y);

// a tárgy (amely egyik listában sincs) a mező köré esik (fall): a mező körüli 3×3 egy véletlen padló- vagy folyosójelű mezőjére, a
// játékosé kivételével; ha a játékos látja a helyét, kirajzolódik, illetve ha szörny áll rajta, az alatta lévő jel lesz a tárgyé, így a
// szörny elmozdulásakor jelenik meg; ha nincs helye, elvész, és is_reported mellett „the <szó> vanishes as it hits the ground”
void drop_item_near(uint8_t index, uint8_t center_x, uint8_t center_y, bool is_reported);

// az f-harc (f, F) a step_x, step_y irányban álló, látott (vagy szörnyérzékeléssel érzékelt) szörny ellen: az első ütés azonnal,
// utána minden akcióban újabb, amíg a célpont el nem mozdul, más szörny nem támad, vagy (kamikaze nélkül) a játékos HP-ja a harc
// legnagyobb egyszeri sebzésére vagy az alá nem esik; igaz, ha időt vitt (nem visz időt: nincs ott ilyen szörny, vagy szabálytalan az
// átló, J15)
bool start_fight(int8_t step_x, int8_t step_y, bool is_kamikaze);
// a flush opcióval (4.2.5) az előre leütött billentyűk eldobása: a szörny támadása után (az f-harcban nem), a célba vett szörny
// kikerülésekor és a játékos által megölt szörny után
void flush_typeahead_in_battle(void);
void stop_fight(void);          // az f-harc vége; a célpont jelölése (MONSTER_TARGET) törlődik (J23)
bool is_fighting(void);

// az f-harc következő ütése; ha nem sikerül, a harc véget ér; igaz, ha időt vitt
bool take_fight_step(void);

#endif

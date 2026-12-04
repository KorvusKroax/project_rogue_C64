#ifndef HUNGER_H
#define HUNGER_H

#include <stdint.h>

#define HUNGERTIME     1300                     // a kezdő étel (default: 1300)
#define STOMACH_SIZE   2000                     // az étel legfeljebb ennyi, a körönkénti fogyás után is (J47; default: 2000)

#define WEAK_FOOD_LIMIT      150                        // ez alá fogyva Weak (MORETIME; default: 150)
#define HUNGRY_FOOD_LIMIT    (2 * WEAK_FOOD_LIMIT)      // ez alá fogyva Hungry (default: 300)
#define STARVATION_TIME      850                        // 0 alatt ennyi körig bírja étel nélkül, utána éhen hal (STARVETIME; default: 850)

#define FAINT_CHANCE_DIVISOR  5                 // 0-nál és alatta 1 / FAINT_CHANCE_DIVISOR eséllyel ájul el, ha cselekvőképes (default: 5)
#define FAINT_TURNS_MIN       4                 // az ájulás rnd(FAINT_TURNS_RANGE) + FAINT_TURNS_MIN kör (default: 4)
#define FAINT_TURNS_RANGE     8                 // default: 8

#define EAT_FOOD_MIN          (HUNGERTIME - 200)    // az evés étele EAT_FOOD_MIN + rnd(EAT_FOOD_RANGE) (default: 1100)
#define EAT_FOOD_RANGE        400                   // default: 400
#define AWFUL_TASTE_LIMIT     70                    // az ételadag rnd(100) > AWFUL_TASTE_LIMIT esetén rossz ízű, +1 XP-vel (default: 70)

#if HUNGERTIME > STOMACH_SIZE
    #error "a kezdő étel több, mint amennyi a gyomorba fér"
#endif
#if STOMACH_SIZE + EAT_FOOD_MIN + EAT_FOOD_RANGE - 1 > INT16_MAX
    #error "az evés utáni étel a felső határ előtt nem fér el a food_left-ben"
#endif
#if AWFUL_TASTE_LIMIT > 99
    #error "az ételadag sosem lehet rossz ízű"
#endif
#if FAINT_TURNS_MIN + FAINT_TURNS_RANGE - 1 > UINT8_MAX
    #error "az ájulás nem fér el a turns_unable_to_act számlálóban"
#endif

// az éhség-állapot (GameState.hunger_state): a státuszsor szava (status.c) ennek a sorrendjében
#define HUNGER_STATE_OK      0
#define HUNGER_STATE_HUNGRY  1
#define HUNGER_STATE_WEAK    2
#define HUNGER_STATE_FAINT   3                  // csak az első ájulással kapcsol be; addig 0-nál és alatta is Weak
#define HUNGER_STATE_COUNT   4

// a kör étele (stomach, 5.4): a kör AFTER fázisában, az üres körben és cselekvésképtelenül is. 0 fölött egy egység és a két kéz gyűrűjének
// étele fogy (8.6), az amulett egyet visszaad, és legfeljebb STOMACH_SIZE marad (J47); a WEAK_FOOD_LIMIT, illetve a HUNGRY_FOOD_LIMIT alá
// fogyva Weak, illetve Hungry, az üzenetével. 0-nál és alatta a gyűrűktől és az amulettől függetlenül egy egység fogy; a
// STARVATION_TIME-nál mélyebbről éhhalál, különben a cselekvőképes játékos elájulhat (Faint), és a szörnyek +4-gyel találják (J1).
// Az éhség-állapot változása megszakítja a futást, a számprefixes ismétlést és az f-harcot.
void digest_food(void);

// e: a csomag index tárgyának megevése (eat, 5.4). A nem étel nem fogy el (text_inedible). Különben az étel 0-ról indul, ha alatta volt,
// EAT_FOOD_MIN + rnd(EAT_FOOD_RANGE)-vel nő, legfeljebb STOMACH_SIZE-ig, az éhség-állapot OK, és egy darab elfogy (use_up_pack_item);
// a gyümölcs dicsérete, az ételadagnál rnd(100) > AWFUL_TASTE_LIMIT esetén +1 XP és a rossz íz (utána a szintlépés), különben a jó íz.
void eat_food(uint8_t index);

#endif

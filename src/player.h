#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>
#include <stdbool.h>

#include "state.h"

#define BASE_ARMOR  10                  // páncél nélkül ennyi a védelem (default: 10)

#define STRENGTH_MIN  3                 // az erő legalább ennyi (default: 3)
#define STRENGTH_MAX  31                // az erő legfeljebb ennyi; a harci táblák ennyivel indexelnek (default: 31)

#define INITIAL_STRENGTH    16          // a kezdő erő és legnagyobb erő (default: 16)
#define INITIAL_HIT_POINTS  12          // a kezdő hp és max. hp (default: 12)

#if INITIAL_STRENGTH < STRENGTH_MIN || INITIAL_STRENGTH > STRENGTH_MAX
    #error "a kezdő erő az erő tartományán kívül esik"
#endif

// a játékos sebzése üres kézzel (dmg)
#define EMPTY_HAND_DAMAGE_DICE   1      // (default: 1)
#define EMPTY_HAND_DAMAGE_SIDES  4      // (default: 4)

// a szint 1 + az XP-vel elért küszöbök száma (xp_next)
#define EXPERIENCE_THRESHOLD_COUNT  20                                  // (default: 20)
#define EXPERIENCE_LEVEL_MAX        (EXPERIENCE_THRESHOLD_COUNT + 1)    // default: 21
#define LEVEL_UP_HIT_DIE_SIDES      10  // szintenként egy ilyen kocka a max. HP-hoz és a HP-hoz (default: 10)

extern const uint32_t experience_thresholds[EXPERIENCE_THRESHOLD_COUNT];

// a HP-regeneráció üteme (5.3)
#define FAST_REGENERATION_LEVEL  8      // ettől a szinttől gyorsabb a regeneráció (default: 8)
#define SLOW_REGENERATION_TURNS  20     // alatta 1 HP, ha a csendes körök + 2 · szint ennél több (default: 20)
#define FAST_REGENERATION_TURNS  3      // tőle ennyi csendes körönként rnd(szint − FAST_REGENERATION_LEVEL + 1) + 1 HP (default: 3)

#if 2 * (FAST_REGENERATION_LEVEL - 1) >= SLOW_REGENERATION_TURNS
    #error "a lassú regeneráció a legmagasabb lassú szinten minden körben gyógyítana"
#endif

void init_player(void);                 // új játékhoz: kezdőértékek, szint 1, tapasztalat és arany 0, kezdő étel, él, nincs időzített hatás, CANHUH és medvecsapda

// a halál oka: a szörny típusa ('A'..'Z'), vagy ha nem szörny okozta, egy DEATH_CAUSE_ kód (a text_death_causes indexe)
#define DEATH_CAUSE_HYPOTHERMIA  0              // fagyás (az Ice monster túl sokszor fagyasztott)
#define DEATH_CAUSE_BOLT         1              // a játékos saját, visszapattant sugara (bármelyik fajta)
#define DEATH_CAUSE_ARROW        2              // a nyílcsapda
#define DEATH_CAUSE_DART         3              // a dartcsapda
#define DEATH_CAUSE_STARVATION   4              // éhhalál
#define DEATH_CAUSE_COUNT        5

#if DEATH_CAUSE_COUNT > 'A'
    #error "a halálok-kódok ütköznek a szörnyek betűivel"
#endif

// a játékos halála; a játék a kör végén ér véget (run_game)
void kill_player(uint8_t cause);
bool is_player_dead(void);
uint8_t get_death_cause(void);          // a kill_player oka; csak halál után értelmes
// győzelem (`<` az 1. szinten amulettel); a játék a parancs után azonnal véget ér, a kör hátralévő része elmarad (run_game)
void win_game(void);
bool has_player_won(void);
// a `Q` (4.3): „really quit?”, csak `y`-ra kilépés; a játék a parancs után azonnal véget ér, mint a győzelemnél (run_game); nem telik
// idő
void ask_to_quit(void);
bool has_player_quit(void);
#ifdef HAS_SAVE_AND_RESTORE
    // a sikeres mentés (save_game) után a játék azonnal véget ér, mint a kilépésnél, de a kilépés sora nélkül; nem telik idő; a
    // betöltés is ezzel ér véget, ha utólag kiderül, hogy a mentésfájl nem törölhető (finish_restore)
    void end_game_after_save(void);
    bool has_player_saved(void);
#endif
bool has_game_ended_by_command(void);   // győzelem, kilépés vagy mentés: a játék a parancs után azonnal véget ér (run_game)
void clear_game_end(void);              // új játéknál (init_player) és betöltés után: nincs halál, győzelem, kilépés, mentés
// kilépéskor: üres képernyő, az utolsó előtti sorban „You quit with <arany> gold pieces” (pontszám = arany, levonás nélkül)
void show_quit_line(void);
uint32_t calculate_gold_after_death(void);  // halálkor az arany 10%-a elvész (4.3); a game.gold nem változik

// lebegve „you can't. You're floating off the ground!” (a lépcső és a `,` előtt); igaz, ha a játékos lebeg (levit_check)
bool report_floating_off_ground(void);

// a játékos látja-e a láthatatlan szörnyeket (CANSEE): a see invisible bájital időzítője fut, vagy see invisible gyűrű van rajta (J5)
bool can_player_see_invisible(void);

int8_t calculate_player_armor(void);    // a viselt páncél védelme (vagy a BASE_ARMOR) a védelem-gyűrűkkel együtt; kisebb = jobb

// a tárolt erő (game.player.strength) a gyűrűk nélküli; az add strength gyűrű nem változtatja meg (J42)

// az erő a viselt add strength gyűrűk modjával, STRENGTH_MIN és STRENGTH_MAX között (player_str): ezzel számol a harc,
// és ezt mutatja a státuszsor
uint8_t calculate_player_strength(void);

// a gyűrűk nélküli erő változása (chg_str): STRENGTH_MIN és STRENGTH_MAX között marad, és ha a legnagyobb eddigi fölé nő, az is nő
void change_strength(int8_t amount);

// a kör regenerációja (doctor, 5.3): a kör AFTER fázisában, a szörnyek lépése után, az üres körben és cselekvésképtelenül is.
// A csendes körök száma egyet nő; FAST_REGENERATION_LEVEL alatt 1 HP jár, ha a csendes körök + 2 · szint több SLOW_REGENERATION_TURNS-nél,
// attól FAST_REGENERATION_TURNS csendes kör után rnd(szint − FAST_REGENERATION_LEVEL + 1) + 1 HP; a regeneration gyűrű kezenként
// +1 HP minden körben. Ha a HP változott, legfeljebb a max. HP marad, és a csendes körök száma 0, teli HP-nál is (az eredeti a levágás
// előtt hasonlít); gyűrűvel így az alap-regeneráció elmarad. A számláló a támadásoknál is nullázódik (game.quiet_turns).
void regenerate_hit_points(void);

// a szint az XP-hez igazodik: ha magasabb jár, a szintkülönbségnyi kocka a max. HP-hoz és a HP-hoz adódik,
// és „welcome to level <n>”; lejjebb nem visz (check_level)
void update_experience_level(void);

#endif

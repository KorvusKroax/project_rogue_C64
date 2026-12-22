#ifndef TEXTS_H
#define TEXTS_H

// a játék szövegei; a \1, \2, \3 helyőrzők a message_format szerint

#include "items.h"
#include "monsters.h"
#include "player.h"
#include "traps.h"
#include "help.h"
#include "identify.h"

// a hossza fordításkor kell (a sáv utolsó sorában mindig marad neki hely), ezért makró; az előtte álló szóköz is a része, így a sor
// elején is ott van
#define TEXT_MORE         " --More--"
#define TEXT_MORE_LENGTH  (sizeof(TEXT_MORE) - 1)

// a lista végén és oldalanként; a hossza fordításkor kell (az overwrite ablak legalább ilyen széles), ezért makró
#define TEXT_PRESS_SPACE         "--Press space to continue--"
#define TEXT_PRESS_SPACE_LENGTH  (sizeof(TEXT_PRESS_SPACE) - 1)

// a játékba ennek a fájlnak a tömörített változata kerül (compress_texts.py): a szövegekben a TEXT_PAIR_FIRST_CODE-tól kezdődő
// bájtok egy-egy párt jelentenek, a kiolvasás (copy_text) bontja ki őket; a pár tagja betű vagy egy korábbi pár, legfeljebb
// TEXT_PAIR_DEPTH_MAX mélységig (a compress_texts.py PAIR_DEPTH_MAX-a ugyanennyi); a párok táblája a tömörített változat végén
// van, a kód - TEXT_PAIR_FIRST_CODE sorrendjében
#define TEXT_PAIR_FIRST_CODE  128
#define TEXT_PAIR_DEPTH_MAX   5
extern const char text_pairs[][2];

extern const char text_illegal_command[];
extern const char text_secret_door[];
extern const char text_no_way_down[];
extern const char text_no_way_up[];
extern const char text_way_magically_blocked[];
extern const char text_wrenching_sensation[];
extern const char text_floating_off_ground[];
extern const char text_no_command_yet[];
extern const char text_run_options[];                // a fejlesztői build `o`-jának üzenete (dev_toggle_run_options): \1 a follow_passages, \2 a jump_to_run_end állapota
extern const char text_option_on[];
extern const char text_option_off[];
extern const char text_which_direction[];
extern const char text_no_monster_there[];
extern const char text_being_held[];
extern const char text_xeroc_revealed[];
extern const char text_nasty_critter[];             // hallucinálva a xeroc leleplezésekor
extern const char text_medusa_gaze[];               // \1: a szörny neve
extern const char text_found_gold[];                // \3: a mennyiség
extern const char text_you_now_have[];              // \1: a tárgy neve, \2: a betűje
extern const char text_no_room_in_pack[];
extern const char text_moved_onto[];                // \1: a tárgy neve
extern const char text_nothing_to_pick_up[];
extern const char text_empty_handed[];
extern const char text_which_object[];              // \1: a parancs célja, pl. text_item_purpose_drop
extern const char text_item_purpose_drop[];
extern const char text_not_carrying_anything[];
extern const char text_ran_out[];
extern const char text_not_valid_item[];            // \1: a leütött billentyű
extern const char text_something_there_already[];
extern const char text_dropped[];                   // \1: a tárgy neve
extern const char text_no_room_for_that[];
extern const char text_nothing_appropriate[];
extern const char text_item_purpose_call[];
extern const char text_cant_call_that[];
extern const char text_already_identified[];
extern const char text_no_room_for_names[];
extern const char text_was_called[];                // \1: a régi név
extern const char text_what_to_call_it[];
extern const char text_name_removed[];
extern const char text_discovery_question[];
extern const char text_discovery_type_error[];
extern const char text_nothing_discovered[];        // \1: a típus szava, pl. text_potion_kind
extern const char text_item_purpose_wield[];
extern const char text_item_purpose_wear[];
extern const char text_appears_cursed[];
extern const char text_cant_wield_armor[];
extern const char text_already_in_use[];
extern const char text_now_wielding[];              // \1: a tárgy neve, \2: a betűje
extern const char text_cant_wear_that[];
extern const char text_already_wearing[];
extern const char text_now_wearing[];               // \1: a páncél neve
extern const char text_not_wearing_armor[];
extern const char text_used_to_be_wearing[];        // \1: a páncél betűje, \2: a neve
extern const char text_wielding_item[];             // \1: a kézben tartott tárgy betűje, \2: a neve
extern const char text_wielding_nothing[];
extern const char text_wearing_item[];              // \1: a viselt páncél betűje, \2: a neve
extern const char text_wearing_nothing[];
extern const char text_item_purpose_put_on[];
extern const char text_not_a_ring[];
extern const char text_ring_on_each_hand[];
extern const char text_which_hand[];
extern const char text_type_l_or_r[];
extern const char text_now_wearing_ring[];          // \1: a gyűrű neve, \2: a betűje
extern const char text_not_wearing_rings[];
extern const char text_was_wearing[];               // \1: a gyűrű neve, \2: a betűje
extern const char text_wearing_on_left_hand[];      // \1: a gyűrű betűje, \2: a neve
extern const char text_wearing_on_right_hand[];
extern const char text_nothing_on_left_hand[];
extern const char text_nothing_on_right_hand[];
extern const char text_item_purpose_quaff[];
extern const char text_undrinkable[];
extern const char text_item_purpose_read[];
extern const char text_unreadable[];
extern const char text_item_purpose_eat[];
extern const char text_inedible[];
extern const char text_yummy_fruit[];               // \1: a gyümölcs neve (options.fruit_name)
extern const char text_food_tastes_awful[];         // \1: text_yuk, hallucinálva text_bummer
extern const char text_food_tasted_good[];          // \1: text_yum, hallucinálva text_oh_wow
extern const char text_yuk[];
extern const char text_bummer[];
extern const char text_yum[];
extern const char text_oh_wow[];
extern const char text_item_purpose_throw[];
// a dobott tárgy találata és hibája: \1 a fegyver típusneve, \2 a szörny neve; a nem fegyveré „you hit”, „you missed”, a \1 nélkül
extern const char text_missile_hits[];
extern const char text_missile_misses[];
extern const char text_you_hit[];
extern const char text_you_missed[];
extern const char text_vanishes_as_it_hits[];       // \1: a tárgy szava: a fegyver típusneve, másnál a fajtája (pl. text_potion_kind)
extern const char text_food_kind[];
extern const char text_armor_kind[];
extern const char text_weapon_kind[];
extern const char text_amulet_kind[];
extern const char text_item_purpose_zap[];
extern const char text_cant_zap[];
extern const char text_nothing_happens[];
extern const char text_corridor_glows[];
extern const char text_room_is_lit[];               // \1: a szín
extern const char text_missile_vanishes[];
// az elemi sugarak neve (lightning, fire, cold pálca), a sorrendjük a pálcatípusoké (STICK_LIGHTNING-től)
#define BOLT_TYPE_COUNT  3
#define BOLT_FLAME       1                      // a tűz: a sárkányról visszapattan
extern const char *const text_bolt_names[BOLT_TYPE_COUNT];
extern const char text_bolt_bounces[];              // \1: a sugár neve
extern const char text_flame_bounces_off_dragon[];
extern const char text_bolt_whizzes_past[];         // \1: a sugár neve, \2: a szörny neve
extern const char text_hit_by_bolt[];               // \1: a sugár neve
extern const char text_bolt_whizzes_by_you[];       // \1: a sugár neve
// a sárkány lángja által megölt szörny (J6), véletlenszerűen: \1 a szörny neve
#define BURNT_MONSTER_DEATH_TEXT_COUNT  2
extern const char *const text_burnt_monster_deaths[BURNT_MONSTER_DEATH_TEXT_COUNT];
extern const char text_too_weak_to_use[];
extern const char text_tingling_feeling[];

// a harci üzenetek: a találat és a hiba szövege véletlenül választva a változatok közül; \1 a támadó, \2 a megtámadott
#define ATTACK_TEXT_VARIANT_COUNT  4
extern const char *const text_player_hits[ATTACK_TEXT_VARIANT_COUNT];
extern const char *const text_monster_hits[ATTACK_TEXT_VARIANT_COUNT];
extern const char *const text_player_misses[ATTACK_TEXT_VARIANT_COUNT];
extern const char *const text_monster_misses[ATTACK_TEXT_VARIANT_COUNT];
extern const char text_you[];
extern const char text_something[];                 // a nem látott szörny neve
extern const char text_monster_article[];           // a látott szörny neve elé
extern const char text_defeated[];
extern const char text_welcome_to_level[];
extern const char text_you_can_move_again[];
extern const char text_frozen_by[];
extern const char text_suddenly_weaker[];
extern const char text_bite_weaker[];
extern const char text_bite_momentarily_weakens[];  // sustain strength gyűrűvel
extern const char text_armor_weaker[];
extern const char text_rust_vanishes[];
extern const char text_purse_lighter[];
extern const char text_she_stole[];
// a bájitalok időzítőinek lejárata (timers.c); utánuk a confusion, a vakság és a lebegés végének hallucinált változata
extern const char text_less_confused[];
extern const char text_looks_boring[];
extern const char text_darkness_lifts[];
extern const char text_float_to_ground[];
extern const char text_slowing_down[];
extern const char text_less_trippy[];
extern const char text_cosmic_again[];
extern const char text_hit_the_ground[];
// az éhség (hunger.c); utánuk a hallucinált változatuk
extern const char text_getting_hungry[];
extern const char text_feeling_weak[];
extern const char text_faint_from_hunger[];
extern const char text_getting_munchies[];
extern const char text_munchies_interfering[];
extern const char text_munchies_overpower[];
// a bájitalok hatásai (potions.c); a hallucinált változat a normál után
extern const char text_huh_what_who[];
extern const char text_trippy_feeling[];
extern const char text_seems_cosmic[];
extern const char text_very_sick[];
extern const char text_momentarily_sick[];          // a poison sustain strength gyűrűvel
extern const char text_feel_stronger[];
extern const char text_tastes_like_juice[];         // \1: a gyümölcs neve
extern const char text_feel_better[];
extern const char text_passing_feeling[];           // \1: az érzés szava (text_strange, hallucinálva text_normal)
extern const char text_sense_magic[];               // a mágia-képernyő üzenete; a --More--t a képernyő teszi hozzá
extern const char text_strange[];
extern const char text_normal[];
extern const char text_more_skillful[];
extern const char text_feel_much_better[];
extern const char text_moving_faster[];
extern const char text_faint_from_exhaustion[];
extern const char text_feel_warm[];
extern const char text_cloak_of_darkness[];
extern const char text_everything_dark[];
extern const char text_start_to_float[];
extern const char text_floating_wow[];
// a tekercsek hatásai (scrolls.c); a \1 szín hallucinálva véletlen (choose_hallucinated_color); a hallucinált változat a normál után
extern const char text_hands_begin_to_glow[];       // \1: a szín
extern const char text_scroll_has_map[];
extern const char text_monster_freezes[];
extern const char text_monsters_freeze[];
extern const char text_strange_sense_of_loss[];
extern const char text_fall_asleep[];
extern const char text_armor_glows[];               // \1: a szín
extern const char text_maniacal_laughter[];
extern const char text_scroll_turns_to_dust[];      // a felvételkor porrá váló scare monster tekercs (pack.c)
extern const char text_smell_food[];                // az étel-képernyő üzenete; a --More--t a képernyő teszi hozzá
extern const char text_nose_tingles[];
extern const char text_weapon_glows[];              // \1: a fegyver típusneve, \2: a szín
extern const char text_watching_over_you[];
extern const char text_universal_oneness[];
extern const char text_humming_noise[];
extern const char text_shimmering_shield[];         // \1: a szín
extern const char text_faint_cry[];
extern const char text_scroll_is_an[];              // \1: a tekercs neve (text_scroll_names)
extern const char text_nothing_to_identify[];
extern const char text_item_purpose_identify[];
extern const char text_must_identify_something[];
extern const char text_must_identify_a[];           // \1: a tárgy fajtája (text_identify_kinds)
extern const char *const text_identify_kinds[IDENTIFY_SCROLL_COUNT];   // az identify tekercsek sorrendjében
// a monster confusion elsülése (combat.c)
extern const char text_hands_stop_glowing[];        // \1: a szín
extern const char text_appears_confused[];          // \1: a szörny neve
// a csapdák (traps.c) és a medvecsapdában tett lépés (move.c)
extern const char text_still_stuck_in_bear_trap[];
extern const char text_fell_into_trap[];
extern const char text_arrow_shot_you[];
extern const char text_arrow_killed_you[];
extern const char text_arrow_shoots_past[];
extern const char text_white_mist[];
extern const char text_caught_in_bear_trap[];
extern const char text_dart_hit_shoulder[];
extern const char text_poisoned_dart_killed_you[];
extern const char text_dart_whizzes_by[];
extern const char text_gush_of_water[];
// a rejtélyes csapda üzenetei, véletlenszerűen; \1: egy véletlen bájitalszín (a szín nélküliek nem használják)
#define MYSTERY_TRAP_TEXT_COUNT  11
extern const char *const text_mystery_trap_effects[MYSTERY_TRAP_TEXT_COUNT];
// a ^ parancs (traps.c) és a keresés (explore.c); a csapdák neve a típusuk (traps.h) sorrendjében
extern const char text_you_have_found[];            // \1: a csapda neve vagy text_no_trap_there
extern const char text_no_trap_there[];
extern const char text_you_found[];                 // \1: a csapda neve
extern const char *const text_trap_names[TRAP_TYPE_COUNT];
extern const char text_sale_list_header[];          // a győzelemkor eladott tárgyak listájának első sora
extern const char text_sale_list_gold[];            // az eladási lista utolsó sora, az arany mennyisége után
extern const char text_really_quit[];               // a `Q` kérdése
extern const char text_you_quit_with[];             // kilépéskor a képernyő utolsó előtti sorában; \1: az arany
extern const char text_device_not_present[];        // a lemezhiba szövege, ha a lemezegység nem válaszol (disk.c)
extern const char text_save_file[];                 // a mentés első kérdése; \1: a file opció
extern const char text_please_answer_y_or_n[];      // az igen-nem kérdések rossz válaszára
extern const char text_file_name[];                 // a fájlnév bekérése
extern const char text_file_exists[];               // a mentés kérdése, ha a fájl már létezik
extern const char text_saving[];                    // állapotjelzés a mentés alatt (show_disk_status)
extern const char text_disk_error[];                // \1: a lemezegység hibaszövege (get_disk_error_text)
extern const char text_restore_file[];              // a betöltés első kérdése; \1: a file opció
extern const char text_restoring[];                 // állapotjelzés a betöltés alatt (show_disk_status)
extern const char text_saved_game_out_of_date[];    // a betöltött fájl nem ennek a verziónak a mentése, csonka vagy hibás
extern const char text_hes_dead_jim[];              // a betöltött játékban a játékos halott
extern const char text_restored_file_name[];        // a sikeres betöltés után; \1: a fájl neve
extern const char text_hello[];                     // új játéknál a szintgenerálás előtt; \1: a játékos neve
extern const char *const text_death_causes[DEATH_CAUSE_COUNT];     // a nem szörny okozta halál okai névelő nélkül, a DEATH_CAUSE_ kódok sorrendjében
extern const char *const text_monster_names[MONSTER_TYPE_COUNT];   // a szörnytípusok neve, a betűjük sorrendjében ('A'..'Z')

// a tárgytípusok valódi neve, az esélytáblájuk (items.c) sorrendjében
extern const char *const text_potion_names[POTION_SUBTYPE_COUNT];
extern const char *const text_scroll_names[SCROLL_SUBTYPE_COUNT];
extern const char *const text_weapon_names[WEAPON_SUBTYPE_COUNT];
extern const char *const text_armor_names[ARMOR_SUBTYPE_COUNT];
extern const char *const text_ring_names[RING_SUBTYPE_COUNT];
extern const char *const text_stick_names[STICK_SUBTYPE_COUNT];

// az álnevek listái (8.8); a GameState álnév-indexei ezekbe mutatnak
#define POTION_COLOR_COUNT     27
#define POTION_COLOR_BLUE      3                                        // a tekercsek és a harc üzeneteinek színei (pick_color)
#define POTION_COLOR_GOLD      9
#define POTION_COLOR_RED       17
#define POTION_COLOR_SILVER    18
#define RING_STONE_COUNT       26
#define STICK_METAL_COUNT      22                                       // a közös anyaglista eleje: a fémek, belőlük pálca (wand) lesz
#define STICK_WOOD_COUNT       33                                       // utánuk a fák, belőlük bot (staff)
#define STICK_MATERIAL_COUNT   (STICK_METAL_COUNT + STICK_WOOD_COUNT)
#define SCROLL_SYLLABLE_COUNT  146
extern const char *const text_potion_colors[POTION_COLOR_COUNT];
extern const char *const text_ring_stones[RING_STONE_COUNT];
extern const char *const text_stick_materials[STICK_MATERIAL_COUNT];
extern const char *const text_scroll_syllables[SCROLL_SYLLABLE_COUNT];

// a tárgynevek szavai (item_names.c)
extern const char text_potion_kind[];
extern const char text_scroll_kind[];
extern const char text_ring_kind[];
extern const char text_wand_kind[];
extern const char text_staff_kind[];
extern const char text_stick_kind[];                // a pálca és a bot közös szava a felfedezések listájában
extern const char text_of[];                        // "a potion of healing"
extern const char text_called[];                    // "a potion called <név>(blue)", "a mace called <címke>"
extern const char text_titled[];                    // "a scroll titled 'zok bie'"
extern const char text_charges[];                   // "[5 charges]"
extern const char text_protection[];                // "[protection 4]"
extern const char text_some_food[];
extern const char text_rations_of_food[];           // "3 rations of food"
extern const char text_gold_pieces[];               // "25 Gold pieces"
extern const char text_amulet_name[];
extern const char text_weapon_in_hand[];            // a használatban lévő tárgy utótagja: a kézben tartott tárgyé
extern const char text_being_worn[];                // a viselt páncélé
extern const char text_on_left_hand[];              // a felhúzott gyűrűé
extern const char text_on_right_hand[];

// a súgó (help.c)
extern const char text_help_prompt[];
extern const char text_help_unknown_character[];    // \1: a billentyű neve
extern const char text_help_direction[];            // az irányos parancs jele után: "f<dir>"
extern const char text_help_escape_key[];           // az ESC jele a súgó sorában
extern const char text_help_run[];                  // a futás összerakott sora: "run " + az irány leírása
extern const char text_help_until_adjacent[];       // a CTRL-os futás sorának vége
extern const char *const text_help_descriptions[HELP_ROW_COUNT];   // a súgó sorainak leírása, a help_keys (help.c) sorrendjében
// a nézőablak két sorának leírása, nem a szövegek között, hanem a help.c-ben (a kiadásban a $03D2-es régióban), tömörítetlenül
extern const char text_help_scroll_view[];
extern const char text_help_view_back[];

// a jel magyarázata (identify.c)
extern const char text_identify_symbol_prompt[];
extern const char text_identify_symbol_answer[];    // \1: a jel (a billentyű neve), \2: a leírása
extern const char text_wall_of_a_room[];
extern const char *const text_symbol_descriptions[SYMBOL_DESCRIPTION_COUNT];   // az identified_symbols (identify.c) sorrendjében, a végén az ismeretlen jelé

#endif

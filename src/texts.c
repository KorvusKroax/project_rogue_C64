#include "texts.h"

// minden szöveg és tábla a texts szakaszba kerül, a táblák névtelen szövegei is: ezek a code szakaszba kerülnének, ezért kell
// a #pragma code is; a szakasz régiója a ROM-ok alatt van, a lemezen külön fájlként (platform.c); a határait a betöltés használja
void texts_section_start, texts_section_end;
#pragma section(texts, 0, texts_section_start, texts_section_end)
#pragma data(texts)
#pragma code(texts)

const char text_illegal_command[] = "illegal command '\1'";
const char text_secret_door[] = "a secret door";
const char text_no_way_down[] = "I see no way down";
const char text_no_way_up[] = "I see no way up";
const char text_way_magically_blocked[] = "your way is magically blocked";
const char text_wrenching_sensation[] = "you feel a wrenching sensation in your gut";
const char text_floating_off_ground[] = "you can't. You're floating off the ground!";
const char text_no_command_yet[] = "you haven't typed a command yet";
const char text_run_options[] = "follow corridors: \1, jump to end of run: \2";
const char text_option_on[] = "on";
const char text_option_off[] = "off";
const char text_which_direction[] = "which direction?";
const char text_no_monster_there[] = "I see no monster there";
const char text_being_held[] = "you are being held";
const char text_xeroc_revealed[] = "wait! That's a xeroc!";
const char text_nasty_critter[] = "heavy! That's a nasty critter!";
const char text_medusa_gaze[] = "\1's gaze has confused you";
const char text_found_gold[] = "you found \3 gold pieces";
const char text_you_now_have[] = "you now have \1 (\2)";
const char text_no_room_in_pack[] = "there's no room in your pack";
const char text_moved_onto[] = "you moved onto \1";
const char text_nothing_to_pick_up[] = "there is nothing here to pick up";
const char text_empty_handed[] = "you are empty handed";
const char text_which_object[] = "which object do you want to \1? (* for list): ";
const char text_item_purpose_drop[] = "drop";
const char text_not_carrying_anything[] = "you aren't carrying anything";
const char text_ran_out[] = "you ran out";
const char text_not_valid_item[] = "'\1' is not a valid item";
const char text_something_there_already[] = "there is something there already";
const char text_dropped[] = "dropped \1";
const char text_no_room_for_that[] = "there's no room for that";
const char text_nothing_appropriate[] = "you don't have anything appropriate";
const char text_item_purpose_call[] = "call";
const char text_cant_call_that[] = "you can't call that anything";
const char text_already_identified[] = "that has already been identified";
const char text_no_room_for_names[] = "you have no room for more names. Remove a name from something first";
const char text_was_called[] = "was called \"\1\"";
const char text_what_to_call_it[] = "what do you want to call it? ";
const char text_name_removed[] = "you remove the name";
const char text_discovery_question[] = "for what type of object do you want a list? (* for all)";
const char text_discovery_type_error[] = "please type one of !?=/ (ESCAPE to quit)";
const char text_nothing_discovered[] = "haven't discovered anything about any \1s";
const char text_item_purpose_wield[] = "wield";
const char text_item_purpose_wear[] = "wear";
const char text_appears_cursed[] = "you can't. It appears to be cursed";
const char text_cant_wield_armor[] = "you can't wield armor";
const char text_already_in_use[] = "That's already in use";
const char text_now_wielding[] = "you are now wielding \1 (\2)";
const char text_cant_wear_that[] = "you can't wear that";
const char text_already_wearing[] = "you are already wearing some. You'll have to take it off first";
const char text_now_wearing[] = "you are now wearing \1";
const char text_not_wearing_armor[] = "you aren't wearing any armor";
const char text_used_to_be_wearing[] = "you used to be wearing \1) \2";
const char text_wielding_item[] = "you are wielding (\1) \2";
const char text_wielding_nothing[] = "you are wielding nothing";
const char text_wearing_item[] = "you are wearing (\1) \2";
const char text_wearing_nothing[] = "you are wearing nothing";
const char text_item_purpose_put_on[] = "put on";
const char text_not_a_ring[] = "it would be difficult to wrap that around a finger";
const char text_ring_on_each_hand[] = "you already have a ring on each hand";
const char text_which_hand[] = "left hand or right hand? ";
const char text_type_l_or_r[] = "please type L or R";
const char text_now_wearing_ring[] = "you are now wearing \1 (\2)";
const char text_not_wearing_rings[] = "you aren't wearing any rings";
const char text_was_wearing[] = "was wearing \1(\2)";
const char text_wearing_on_left_hand[] = "you are wearing (\1) \2 on left hand";
const char text_wearing_on_right_hand[] = "you are wearing (\1) \2 on right hand";
const char text_nothing_on_left_hand[] = "you are wearing nothing on left hand";
const char text_nothing_on_right_hand[] = "you are wearing nothing on right hand";
const char text_item_purpose_quaff[] = "quaff";
const char text_undrinkable[] = "yuk! Why would you want to drink that?";
const char text_item_purpose_read[] = "read";
const char text_unreadable[] = "there is nothing on it to read";
const char text_item_purpose_eat[] = "eat";
const char text_inedible[] = "ugh, you would get ill if you ate that";
const char text_yummy_fruit[] = "my, that was a yummy \1";
const char text_food_tastes_awful[] = "\1, this food tastes awful";
const char text_food_tasted_good[] = "\1, that tasted good";
const char text_yuk[] = "yuk";
const char text_bummer[] = "bummer";
const char text_yum[] = "yum";
const char text_oh_wow[] = "oh, wow";
const char text_item_purpose_throw[] = "throw";
const char text_missile_hits[] = "the \1 hits \2";
const char text_missile_misses[] = "the \1 misses \2";
const char text_you_hit[] = "you hit \2";
const char text_you_missed[] = "you missed \2";
const char text_vanishes_as_it_hits[] = "the \1 vanishes as it hits the ground";
const char text_food_kind[] = "food";
const char text_armor_kind[] = "armor";
const char text_weapon_kind[] = "weapon";
const char text_amulet_kind[] = "amulet";
const char text_item_purpose_zap[] = "zap with";
const char text_cant_zap[] = "you can't zap with that!";
const char text_nothing_happens[] = "nothing happens";
const char text_corridor_glows[] = "the corridor glows and then fades";
const char text_room_is_lit[] = "the room is lit by a shimmering \1 light";
const char text_missile_vanishes[] = "the missile vanishes with a puff of smoke";
const char *const text_bolt_names[BOLT_TYPE_COUNT] = { "bolt", "flame", "ice" };
const char text_bolt_bounces[] = "the \1 bounces";
const char text_flame_bounces_off_dragon[] = "the flame bounces off the dragon";
const char text_bolt_whizzes_past[] = "the \1 whizzes past \2";
const char text_hit_by_bolt[] = "you are hit by the \1";
const char text_bolt_whizzes_by_you[] = "the \1 whizzes by you";
const char *const text_burnt_monster_deaths[BURNT_MONSTER_DEATH_TEXT_COUNT] = { "\1 dies", "\1 is burnt to a crisp" };
const char text_too_weak_to_use[] = "you are too weak to use it";
const char text_tingling_feeling[] = "you have a tingling feeling";

static const char text_excellent_hit[] = "\1 scored an excellent hit on \2";
static const char text_plain_hit[] = "\1 hit \2";

const char *const text_player_hits[ATTACK_TEXT_VARIANT_COUNT] = { text_excellent_hit, text_plain_hit, "\1 have injured \2", "\1 swing and hit \2" };
const char *const text_monster_hits[ATTACK_TEXT_VARIANT_COUNT] = { text_excellent_hit, text_plain_hit, "\1 has injured \2", "\1 swings and hits \2" };
const char *const text_player_misses[ATTACK_TEXT_VARIANT_COUNT] = { "\1 miss \2", "\1 swing and miss \2", "\1 barely miss \2", "\1 don't hit \2" };
const char *const text_monster_misses[ATTACK_TEXT_VARIANT_COUNT] = { "\1 misses \2", "\1 swings and misses \2", "\1 barely misses \2", "\1 doesn't hit \2" };
const char text_you[] = "you";
const char text_something[] = "something";
const char text_monster_article[] = "the ";
const char text_defeated[] = "you have defeated \1";
const char text_welcome_to_level[] = "welcome to level \3";
const char text_you_can_move_again[] = "you can move again";
const char text_frozen_by[] = "you are frozen by \1";
const char text_suddenly_weaker[] = "you suddenly feel weaker";
const char text_bite_weaker[] = "you feel a bite in your leg and now feel weaker";
const char text_bite_momentarily_weakens[] = "a bite momentarily weakens you";
const char text_armor_weaker[] = "your armor appears to be weaker now. Oh my!";
const char text_rust_vanishes[] = "the rust vanishes instantly";
const char text_purse_lighter[] = "your purse feels lighter";
const char text_she_stole[] = "she stole \1!";
const char text_less_confused[] = "you feel less confused now";
const char text_looks_boring[] = "Everything looks SO boring now.";
const char text_darkness_lifts[] = "the veil of darkness lifts";
const char text_float_to_ground[] = "you float gently to the ground";
const char text_slowing_down[] = "you feel yourself slowing down";
const char text_less_trippy[] = "you feel less trippy now";
const char text_cosmic_again[] = "far out! Everything is all cosmic again";
const char text_hit_the_ground[] = "bummer! You've hit the ground";
const char text_getting_hungry[] = "you are starting to get hungry";
const char text_feeling_weak[] = "you are starting to feel weak";
const char text_faint_from_hunger[] = "you feel too weak from lack of food. You faint";
const char text_getting_munchies[] = "you are getting the munchies";
const char text_munchies_interfering[] = "the munchies are interfering with your motor capabilities";
const char text_munchies_overpower[] = "the munchies overpower your motor capabilities. You freak out";
const char text_huh_what_who[] = "wait, what's going on here. Huh? What? Who?";
const char text_trippy_feeling[] = "what a trippy feeling!";
const char text_seems_cosmic[] = "Oh, wow! Everything seems so cosmic!";
const char text_very_sick[] = "you feel very sick now";
const char text_momentarily_sick[] = "you feel momentarily sick";
const char text_feel_stronger[] = "you feel stronger, now. What bulging muscles!";
const char text_tastes_like_juice[] = "this potion tastes like \1 juice";
const char text_feel_better[] = "you begin to feel better";
const char text_passing_feeling[] = "you have a \1 feeling for a moment, then it passes";
const char text_sense_magic[] = "you sense the presence of magic on this level";
const char text_strange[] = "strange";
const char text_normal[] = "normal";
const char text_more_skillful[] = "you suddenly feel much more skillful";
const char text_feel_much_better[] = "you begin to feel much better";
const char text_moving_faster[] = "you feel yourself moving much faster";
const char text_faint_from_exhaustion[] = "you faint from exhaustion";
const char text_feel_warm[] = "hey, this tastes great. It makes you feel warm all over";
const char text_cloak_of_darkness[] = "a cloak of darkness falls around you";
const char text_everything_dark[] = "oh, bummer! Everything is dark! Help!";
const char text_start_to_float[] = "you start to float in the air";
const char text_floating_wow[] = "oh, wow! You're floating in the air!";
const char text_hands_begin_to_glow[] = "your hands begin to glow \1";
const char text_scroll_has_map[] = "oh, now this scroll has a map on it";
const char text_monster_freezes[] = "the monster freezes";
const char text_monsters_freeze[] = "the monsters around you freeze";
const char text_strange_sense_of_loss[] = "you feel a strange sense of loss";
const char text_fall_asleep[] = "you fall asleep";
const char text_armor_glows[] = "your armor glows \1 for a moment";
const char text_maniacal_laughter[] = "you hear maniacal laughter in the distance";
const char text_scroll_turns_to_dust[] = "the scroll turns to dust as you pick it up";
const char text_smell_food[] = "your nose tingles and you smell food";
const char text_nose_tingles[] = "your nose tingles";
const char text_weapon_glows[] = "your \1 glows \2 for a moment";
const char text_watching_over_you[] = "you feel as if somebody is watching over you";
const char text_universal_oneness[] = "you feel in touch with the Universal Oneness";
const char text_humming_noise[] = "you hear a high pitched humming noise";
const char text_shimmering_shield[] = "your armor is covered by a shimmering \1 shield";
const char text_faint_cry[] = "you hear a faint cry of anguish in the distance";
const char text_scroll_is_an[] = "this scroll is an \1 scroll";
const char text_nothing_to_identify[] = "you don't have anything in your pack to identify";
const char text_item_purpose_identify[] = "identify";
const char text_must_identify_something[] = "you must identify something";
const char text_must_identify_a[] = "you must identify a \1";
const char *const text_identify_kinds[IDENTIFY_SCROLL_COUNT] = { text_potion_kind, text_scroll_kind, text_weapon_kind, "suit of armor", "ring, wand or staff" };
const char text_hands_stop_glowing[] = "your hands stop glowing \1";
const char text_appears_confused[] = "\1 appears confused";
const char text_still_stuck_in_bear_trap[] = "you are still stuck in the bear trap";
const char text_fell_into_trap[] = "you fell into a trap!";
const char text_arrow_shot_you[] = "oh no! An arrow shot you";
const char text_arrow_killed_you[] = "an arrow killed you";
const char text_arrow_shoots_past[] = "an arrow shoots past you";
const char text_white_mist[] = "a strange white mist envelops you and you fall asleep";
const char text_caught_in_bear_trap[] = "you are caught in a bear trap";
const char text_dart_hit_shoulder[] = "a small dart just hit you in the shoulder";
const char text_poisoned_dart_killed_you[] = "a poisoned dart killed you";
const char text_dart_whizzes_by[] = "a small dart whizzes by your ear and vanishes";
const char text_gush_of_water[] = "a gush of water hits you on the head";
const char *const text_mystery_trap_effects[MYSTERY_TRAP_TEXT_COUNT] = {
    "you are suddenly in a parallel dimension",
    "the light in here suddenly seems \1",
    "you feel a sting in the side of your neck",
    "multi-colored lines swirl around you, then fade",
    "a \1 light flashes in your eyes",
    "a spike shoots past your ear!",
    "\1 sparks dance across your armor",
    "you suddenly feel very thirsty",
    "you feel time speed up suddenly",
    "time now seems to be going slower",
    "your pack turns \1!",
};
const char text_you_have_found[] = "you have found \1";
const char text_no_trap_there[] = "no trap there";
const char text_you_found[] = "you found \1";
const char *const text_trap_names[TRAP_TYPE_COUNT] = {
    "a trapdoor",
    "an arrow trap",
    "a sleeping gas trap",
    "a beartrap",
    "a teleport trap",
    "a poison dart trap",
    "a rust trap",
    "a mysterious trap",
};

const char *const text_death_causes[DEATH_CAUSE_COUNT] = { "hypothermia", "bolt", "arrow", "dart", "starvation" };

const char text_sale_list_header[] = "   Worth  Item";
const char text_sale_list_gold[] = "Gold Pieces";
const char text_really_quit[] = "really quit?";
const char text_you_quit_with[] = "you quit with \1 gold pieces";
const char text_device_not_present[] = "device not present";
const char text_save_file[] = "save file (\1)? ";
const char text_please_answer_y_or_n[] = "please answer Y or N";
const char text_file_name[] = "file name: ";
const char text_file_exists[] = "File exists. Do you wish to overwrite it?";
const char text_saving[] = "saving...";
const char text_disk_error[] = "disk error: \1";
const char text_restore_file[] = "restore file (\1)? ";
const char text_restoring[] = "restoring...";
const char text_saved_game_out_of_date[] = "Sorry, saved game is out of date.";
const char text_hes_dead_jim[] = "\"He's dead, Jim\"";
const char text_restored_file_name[] = "file name: \1";
const char text_hello[] = "Hello \1, just a moment while I dig the dungeon...";

const char *const text_monster_names[MONSTER_TYPE_COUNT] = {
    "aquator",
    "bat",
    "centaur",
    "dragon",
    "emu",
    "venus flytrap",
    "griffin",
    "hobgoblin",
    "ice monster",
    "jabberwock",
    "kestrel",
    "leprechaun",
    "medusa",
    "nymph",
    "orc",
    "phantom",
    "quagga",
    "rattlesnake",
    "snake",
    "troll",
    "black unicorn",
    "vampire",
    "wraith",
    "xeroc",
    "yeti",
    "zombie",
};

const char *const text_potion_names[POTION_SUBTYPE_COUNT] = {
    "confusion",
    "hallucination",
    "poison",
    "gain strength",
    "see invisible",
    "healing",
    "monster detection",
    "magic detection",
    "raise level",
    "extra healing",
    "haste self",
    "restore strength",
    "blindness",
    "levitation",
};

const char *const text_scroll_names[SCROLL_SUBTYPE_COUNT] = {
    "monster confusion",
    "magic mapping",
    "hold monster",
    "sleep",
    "enchant armor",
    "identify potion",
    "identify scroll",
    "identify weapon",
    "identify armor",
    "identify ring, wand or staff",
    "scare monster",
    "food detection",
    "teleportation",
    "enchant weapon",
    "create monster",
    "remove curse",
    "aggravate monsters",
    "protect armor",
};

const char *const text_weapon_names[WEAPON_SUBTYPE_COUNT] = {
    "mace",
    "long sword",
    "short bow",
    "arrow",
    "dagger",
    "two handed sword",
    "dart",
    "shuriken",
    "spear",
};

const char *const text_armor_names[ARMOR_SUBTYPE_COUNT] = {
    "leather armor",
    "ring mail",
    "studded leather armor",
    "scale mail",
    "chain mail",
    "splint mail",
    "banded mail",
    "plate mail",
};

const char *const text_ring_names[RING_SUBTYPE_COUNT] = {
    "protection",
    "add strength",
    "sustain strength",
    "searching",
    "see invisible",
    "adornment",
    "aggravate monster",
    "dexterity",
    "increase damage",
    "regeneration",
    "slow digestion",
    "teleportation",
    "stealth",
    "maintain armor",
};

const char *const text_stick_names[STICK_SUBTYPE_COUNT] = {
    "light",
    "invisibility",
    "lightning",
    "fire",
    "cold",
    "polymorph",
    "magic missile",
    "haste monster",
    "slow monster",
    "drain life",
    "nothing",
    "teleport away",
    "teleport to",
    "cancellation",
};

const char *const text_potion_colors[POTION_COLOR_COUNT] = {
    "amber", "aquamarine", "black", "blue", "brown", "clear", "crimson", "cyan", "ecru",
    "gold", "green", "grey", "magenta", "orange", "pink", "plaid", "purple", "red",
    "silver", "tan", "tangerine", "topaz", "turquoise", "vermilion", "violet", "white", "yellow",
};

const char *const text_ring_stones[RING_STONE_COUNT] = {
    "agate", "alexandrite", "amethyst", "carnelian", "diamond", "emerald", "germanium",
    "granite", "garnet", "jade", "kryptonite", "lapis lazuli", "moonstone", "obsidian",
    "onyx", "opal", "pearl", "peridot", "ruby", "sapphire", "stibotantalite",
    "tiger eye", "topaz", "turquoise", "taaffeite", "zircon",
};

const char *const text_stick_materials[STICK_MATERIAL_COUNT] = {
    // fémek (STICK_METAL_COUNT)
    "aluminum", "beryllium", "bone", "brass", "bronze", "copper", "electrum", "gold",
    "iron", "lead", "magnesium", "mercury", "nickel", "pewter", "platinum", "steel",
    "silver", "silicon", "tin", "titanium", "tungsten", "zinc",
    // fák (STICK_WOOD_COUNT)
    "avocado wood", "balsa", "bamboo", "banyan", "birch", "cedar", "cherry", "cinnibar",
    "cypress", "dogwood", "driftwood", "ebony", "elm", "eucalyptus", "fall", "hemlock",
    "holly", "ironwood", "kukui wood", "mahogany", "manzanita", "maple", "oaken",
    "persimmon wood", "pecan", "pine", "poplar", "redwood", "rosewood", "spruce", "teak",
    "walnut", "zebrawood",
};

const char *const text_scroll_syllables[SCROLL_SYLLABLE_COUNT] = {
    "a", "ab", "ag", "aks", "ala", "an", "app", "arg", "arze", "ash", "bek", "bie",
    "bit", "bjor", "blu", "bot", "bu", "byt", "comp", "con", "cos", "cre", "dalf", "dan",
    "den", "do", "e", "eep", "el", "eng", "er", "ere", "erk", "esh", "evs", "fa",
    "fid", "fri", "fu", "gan", "gar", "glen", "gop", "gre", "ha", "hyd", "i", "ing",
    "ip", "ish", "it", "ite", "iv", "jo", "kho", "kli", "klis", "la", "lech", "mar",
    "me", "mi", "mic", "mik", "mon", "mung", "mur", "nej", "nelg", "nep", "ner", "nes",
    "nih", "nin", "o", "od", "ood", "org", "orn", "ox", "oxy", "pay", "ple", "plu",
    "po", "pot", "prok", "re", "rea", "rhov", "ri", "ro", "rog", "rok", "rol", "sa",
    "san", "sat", "sef", "seh", "shu", "ski", "sna", "sne", "snik", "sno", "so", "sol",
    "sri", "sta", "sun", "ta", "tab", "tem", "ther", "ti", "tox", "trol", "tue", "turs",
    "u", "ulk", "um", "un", "uni", "ur", "val", "viv", "vly", "vom", "wah", "wed",
    "werg", "wex", "whon", "wun", "xo", "y", "yot", "yu", "zant", "zeb", "zim", "zok",
    "zon", "zum",
};

const char text_potion_kind[] = "potion";
const char text_scroll_kind[] = "scroll";
const char text_ring_kind[] = "ring";
const char text_wand_kind[] = "wand";
const char text_staff_kind[] = "staff";
const char text_stick_kind[] = "stick";
const char text_of[] = " of ";
const char text_called[] = " called ";
const char text_titled[] = " titled ";
const char text_charges[] = " charges";
const char text_protection[] = "protection ";
const char text_some_food[] = "some food";
const char text_rations_of_food[] = " rations of food";
const char text_gold_pieces[] = " Gold pieces";
const char text_amulet_name[] = "the Amulet of Yendor";
const char text_weapon_in_hand[] = " (weapon in hand)";
const char text_being_worn[] = " (being worn)";
const char text_on_left_hand[] = " (on left hand)";
const char text_on_right_hand[] = " (on right hand)";

const char text_help_prompt[] = "character you want help for (* for all): ";
const char text_help_unknown_character[] = "unknown character '\1'";
const char text_help_direction[] = "<dir>";
const char text_help_escape_key[] = "STOP";
const char text_help_run[] = "run ";
const char text_help_until_adjacent[] = " until adjacent";
const char *const text_help_descriptions[HELP_ROW_COUNT] = {
    "prints help",
    "identify object",
    "left",
    "down",
    "up",
    "right",
    "up & left",
    "up & right",
    "down & left",
    "down & right",
    "<SHIFT><dir>: run that way",
    "<CTRL><dir>: run till adjacent",
    text_help_scroll_view,
    text_help_view_back,
    "fight till death or near death",
    "throw something",
    "move onto without picking up",
    "zap a wand in a direction",
    "identify trap type",
    "search for trap/secret door",
    "go down a staircase",
    "go up a staircase",
    "rest for a turn",
    "pick something up",
    "inventory",
    "quaff potion",
    "read scroll",
    "eat food",
    "wield a weapon",
    "wear armor",
    "take armor off",
    "put on ring",
    "remove ring",
    "drop object",
    "call object",
    "repeat last command",
    "print current weapon",
    "print current armor",
    "print current rings",
    "recall what's been discovered",
    "set options (not saved to disk)",
    "repeat last message",
    "cancel command",
    "save game",
    "quit",
    "fight till either of you dies",
};

const char text_identify_symbol_prompt[] = "what do you want identified? ";
const char text_identify_symbol_answer[] = "'\1': \2";
const char text_wall_of_a_room[] = "wall of a room";
const char *const text_symbol_descriptions[SYMBOL_DESCRIPTION_COUNT] = { text_wall_of_a_room, text_wall_of_a_room, "gold", "a staircase", "door", "room floor", text_you, "passage", "trap", text_potion_kind, text_scroll_kind, text_food_kind, text_weapon_kind, "solid rock", text_armor_kind, text_amulet_name, text_ring_kind, "wand or staff", "unknown character" };

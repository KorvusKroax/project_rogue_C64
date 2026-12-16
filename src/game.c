#include "game.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "platform/key.h"
#include "platform/platform.h"
#include "platform/screen.h"
#include "platform/screen_module.h"
#include "chase.h"
#include "combat.h"
#include "death_screen.h"
#include "discoveries.h"
#include "equipment.h"
#include "explore.h"
#include "help.h"
#include "hunger.h"
#include "identify.h"
#include "input.h"
#include "item_names.h"
#include "items.h"
#include "level.h"
#include "map.h"
#include "message.h"
#include "monsters.h"
#include "move.h"
#include "pack.h"
#include "potions.h"
#include "rng.h"
#include "sale.h"
#include "save.h"
#include "scrolls.h"
#include "view.h"
#include "victory_screen.h"
#include "player.h"
#include "state.h"
#include "status.h"
#include "sticks.h"
#include "texts.h"
#include "timers.h"
#include "traps.h"

#ifdef DEVMODE
    #include "dev/dev.h"
#endif
#ifdef ROBOT_PROGRAM
    #include "dev/robot.h"
#endif

#define REPEAT_COUNT_MAX  255

// a számprefixes ismétlés: hányszor jön még a parancs (futás közben nem fogy)
static uint8_t repeat_count;
static uint8_t repeat_code;

// az `a` ezt ismétli; 0: még nem volt parancs
static uint8_t last_code;
// az előtte beolvasott parancs: ha az utolsó parancs iránykérdése ESC-vel elmarad, ez lesz megint az utolsó
static uint8_t previous_last_code;
// az utolsó irányt kérő parancs iránya: az `a` ezt használja, nem kérdez újra
static uint8_t last_direction_index;
// az előtte beolvasott parancs után érvényes irány: ha az utolsó parancs tárgykérdése az irány után ESC-vel elmarad, ez lesz megint
// az utolsó irány
static uint8_t previous_last_direction_index;
// az utolsó parancs bekért tárgya: az `a` ezt használja, nem kérdez újra, ha a tárgy még a csomagban van (J30); NO_ITEM, ha a parancs
// nem kért tárgyat
static uint8_t last_item_index;
// az előtte beolvasott parancs tárgya: ha az utolsó parancs tárgykérdése ESC-vel elmarad, ez lesz megint az utolsó parancs tárgya
static uint8_t previous_last_item_index;

// az `m` után a lépés nem veszi fel a tárgyat; a számprefixes ismétlés lépései is ilyenek, a következő beolvasott parancsig
static bool is_pickup_skipped;

void stop_running_and_repeating(void)
{
    stop_running();
    repeat_count = 0;
}

bool is_map_drawing_deferred(void)
{
    bool is_repeating = is_running() || repeat_count > 0;
    return is_repeating && (options.flags & OPTION_JUMP_TO_RUN_END);
}

static void report_illegal_command(uint8_t code)
{
    repeat_count = 0;

    char name[KEY_NAME_SIZE];
    write_key_name(name, code);
    message_format_without_recall(text_illegal_command, name, NULL, 0);
}

#define DIRECTION_COUNT  8

// az irányok betűi és lépései, azonos sorrendben
static const char direction_letters[DIRECTION_COUNT] = { 'h', 'j', 'k', 'l', 'y', 'u', 'b', 'n' };
static const int8_t direction_steps_x[DIRECTION_COUNT] = { -1, 0, 0, 1, -1, 1, -1, 1 };
static const int8_t direction_steps_y[DIRECTION_COUNT] = { 0, 1, -1, 0, -1, -1, 1, 1 };

static bool is_uppercase_key(uint8_t code)
{
    return code >= 'A' && code <= 'Z';
}

static bool is_ctrl_letter_key(uint8_t code)
{
    return code >= KEY_CTRL('a') && code <= KEY_CTRL('z');
}

// a nagybetű és a CTRL + betű kisbetűvé válik, más kód változatlan
static uint8_t get_lowercase_letter(uint8_t code)
{
    if (is_uppercase_key(code)) return code - 'A' + 'a';
    if (is_ctrl_letter_key(code)) return code - KEY_CTRL('a') + 'a';
    return code;
}

// az irány sorszáma a parancs betűjéből (kis- és nagybetű, CTRL); DIRECTION_COUNT, ha nem irány
static uint8_t get_direction_index(uint8_t code)
{
    uint8_t letter = get_lowercase_letter(code);
    uint8_t index = 0;
    while (index < DIRECTION_COUNT && direction_letters[index] != letter) {
        index++;
    }
    return index;
}

// a parancsok, amelyeknél a számprefix megmarad
static bool is_repeatable_command(uint8_t code)
{
    if (get_direction_index(code) < DIRECTION_COUNT) return true;

    switch (code) {
        case '.':
        case 'a':
        case 's':
        case 'm':
        case 'q':
        case 'r':
        case 't':
        case 'z':
            return true;
        default:
            return false;
    }
}

// lépés (kisbetű; az `m` után felvétel nélkül), futás (nagybetű) vagy óvatos futás (CTRL); igaz, ha időt vitt
static bool execute_direction_command(uint8_t code, uint8_t direction_index)
{
    int8_t step_x = direction_steps_x[direction_index];
    int8_t step_y = direction_steps_y[direction_index];

    // a futás indítása nem visz időt
    if (is_uppercase_key(code)) {
        start_running(step_x, step_y, false);
        return false;
    }
    if (is_ctrl_letter_key(code)) {
        start_running(step_x, step_y, true);
        return false;
    }
    if (is_pickup_skipped) return move_player_without_pickup(step_x, step_y);
    return move_player(step_x, step_y);
}

static bool is_digit_key(uint8_t code)
{
    return code >= '0' && code <= '9';
}

// a következő parancs a billentyűzetről, az esetleges számprefixszel együtt
static uint8_t read_command(void)
{
    set_key_repeat(true);
    uint8_t code = wait_for_key();
    message_clear();
    is_pickup_skipped = false;

    if (is_digit_key(code)) {
        uint8_t count = 0;
        while (is_digit_key(code)) {
            uint8_t digit = code - '0';
            if (count > (REPEAT_COUNT_MAX - digit) / 10) {
                count = REPEAT_COUNT_MAX;
            } else {
                count = count * 10 + digit;
            }
            code = wait_for_key();
        }
        // az első végrehajtás is a számból fogy
        if (count > 0 && is_repeatable_command(code)) {
            repeat_count = count - 1;
            repeat_code = code;
        }
    }
    set_key_repeat(false);

    // a nézőablak görgetése és a játékosra állítása nem parancs: az `a` nem ismétli
    if (code == 'a' || code == KEY_ESCAPE || is_view_window_key(code)) return code;
    // a robotprogramban nincsenek fejlesztői parancsok, mert nem férnének el, és a robot nem üti őket
    #if defined(DEVMODE) && !defined(ROBOT_PROGRAM)
        if (is_function_key(code)) return code;
    #endif
    previous_last_code = last_code;
    last_code = code;
    previous_last_item_index = last_item_index;
    last_item_index = NO_ITEM;
    previous_last_direction_index = last_direction_index;
    return code;
}

// az irány bekérése: csak az irány betűje (kis- vagy nagybetű) és az ESC számít, más billentyűre a kérdés marad;
// az irány sorszáma, ESC-re DIRECTION_COUNT
static uint8_t ask_direction(void)
{
    message_prompt(text_which_direction);

    uint8_t direction_index = DIRECTION_COUNT;
    while (direction_index == DIRECTION_COUNT) {
        uint8_t code = wait_for_key();
        if (code == KEY_ESCAPE) break;
        if (!is_ctrl_letter_key(code)) {
            direction_index = get_direction_index(code);
        }
    }
    message_clear();
    return direction_index;
}

// a parancs kérdése (irány, tárgy) ESC-vel elmaradt: az utolsó parancs, az iránya és a tárgya az előző marad, a számprefixes
// ismétlés véget ér (J27)
static void cancel_command(void)
{
    last_code = previous_last_code;
    last_direction_index = previous_last_direction_index;
    last_item_index = previous_last_item_index;
    repeat_count = 0;
}

// az irányt kérő parancs iránya: az `a` ismétlésnél a tárolt, különben a bekért; zavarodottan 20% eséllyel véletlen irány, de a
// tárolt irány a bekért marad; DIRECTION_COUNT, ha a kérdés ESC-vel elmaradt (cancel_command)
static uint8_t get_command_direction(bool is_repeat)
{
    if (!is_repeat) {
        uint8_t direction_index = ask_direction();
        if (direction_index == DIRECTION_COUNT) {
            cancel_command();
            return DIRECTION_COUNT;
        }
        last_direction_index = direction_index;
    }
    if (game.timers[TIMER_CONFUSION] > 0 && rnd(5) == 0) return rnd(DIRECTION_COUNT);
    return last_direction_index;
}

// f (F: kamikaze) + irány: harc a szörnnyel; igaz, ha időt vitt
static bool execute_fight_command(uint8_t code, bool is_repeat)
{
    uint8_t direction_index = get_command_direction(is_repeat);
    if (direction_index == DIRECTION_COUNT) return false;

    return start_fight(direction_steps_x[direction_index], direction_steps_y[direction_index], code == 'F');
}

// m + irány: lépés felvétel nélkül; a számprefixes ismétlés innen a bekért irány lépése (a zavarodott véletlen irány csak erre az egy
// lépésre szól), az irányt nem kérdezi újra; igaz, ha időt vitt
static bool execute_move_without_pickup_command(bool is_repeat)
{
    uint8_t direction_index = get_command_direction(is_repeat);
    if (direction_index == DIRECTION_COUNT) return false;

    is_pickup_skipped = true;
    repeat_code = direction_letters[last_direction_index];
    return execute_direction_command(repeat_code, direction_index);
}

// a tárgyat kérő parancs előtt: üres csomagnál „you aren't carrying anything”, az `a` ismétlésnél, ha az előző parancs tárgya
// már nincs a csomagban, „you ran out”; igaz, ha így a parancsnak nincs tárgya
static bool report_missing_command_item(bool is_repeat)
{
    if (game.first_pack_item == NO_ITEM) {
        message(text_not_carrying_anything);
        return true;
    }
    if (is_repeat && !is_item_in_pack(last_item_index)) {
        message(text_ran_out);
        return true;
    }
    return false;
}

// a tárgyat kérő parancs tárgya (report_missing_command_item után): az `a` ismétlésnél az előző parancsé, különben a bekért
// (ask_pack_item), és ez lesz az `a` tárgya; NO_ITEM, ha a kérdés elmaradt: ESC-re (cancel_command) vagy megfelelő tárgy híján
static uint8_t get_command_item(bool is_repeat, const char *purpose, uint8_t filter)
{
    if (is_repeat) return last_item_index;

    uint8_t index = ask_pack_item(purpose, filter);
    if (index == ITEM_CHOICE_ESCAPED) {
        cancel_command();
        return NO_ITEM;
    }
    if (index == ITEM_CHOICE_NOTHING_APPROPRIATE) return NO_ITEM;

    last_item_index = index;
    return index;
}

// d: egy tárgy lerakása a csomagból a játékos mezőjére; igaz, ha időt vitt
static bool execute_drop_command(bool is_repeat)
{
    // foglalt mezőn a tárgyat sem kérdezi
    uint8_t character = get_map_character(game.player.x, game.player.y);
    if (character != CHAR_FLOOR && character != CHAR_PASSAGE) {
        message(text_something_there_already);
        return false;
    }
    // az üres csomag és az elfogyott tárgy is időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_drop, PACK_FILTER_ALL);
    // egy kifejezésben: a külön `if (index == NO_ITEM) return false;` után a `return drop_item(index);` eredményét az Oscar64 1.32.273
    // elveszti (README, Oscar64-hibák, 14.)
    return index != NO_ITEM && drop_item(index);
}

// w: a tárgy kézbe vétele (wield_item); igaz, ha időt vitt
static bool execute_wield_command(bool is_repeat)
{
    // ha a kézben tartott tárgy átkozott, a tárgyat sem kérdezi
    if (report_cursed_wielded_item()) return true;
    // az üres csomag és az elfogyott tárgy nem visz időt
    if (report_missing_command_item(is_repeat)) return false;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_wield, PACK_FILTER_WEAPON);
    if (index == NO_ITEM) return false;
    return wield_item(index);
}

// W: páncél felvétele (wear_armor); igaz, ha időt vitt
static bool execute_wear_command(bool is_repeat)
{
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_wear, PACK_FILTER_ARMOR);
    // egy kifejezésben, mint a lerakásnál (README, Oscar64-hibák, 14.)
    return index != NO_ITEM && wear_armor(index);
}

// P: gyűrű felhúzása (put_on_ring); igaz, ha időt vitt
static bool execute_put_on_command(bool is_repeat)
{
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_put_on, PACK_FILTER_RING);
    // egy kifejezésben, mint a lerakásnál (README, Oscar64-hibák, 14.)
    return index != NO_ITEM && put_on_ring(index);
}

// q: bájital ivása (quaff_potion); igaz, ha időt vitt
static bool execute_quaff_command(bool is_repeat)
{
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_quaff, PACK_FILTER_POTION);
    if (index == NO_ITEM) return false;
    // a nem bájital is időbe kerül, és a gyorsítás ivása is (J14)
    quaff_potion(index);
    #ifdef DEV_ITEM_TOOLS
        report_name_pool_usage();
    #endif
    return true;
}

// r: tekercs olvasása (read_scroll); igaz, ha időt vitt
static bool execute_read_command(bool is_repeat)
{
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_read, PACK_FILTER_SCROLL);
    if (index == NO_ITEM) return false;
    // a nem tekercs is időbe kerül
    read_scroll(index);
    #ifdef DEV_ITEM_TOOLS
        report_name_pool_usage();
    #endif
    return true;
}

// e: étel megevése (eat_food); igaz, ha időt vitt
static bool execute_eat_command(bool is_repeat)
{
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_eat, PACK_FILTER_FOOD);
    if (index == NO_ITEM) return false;
    // a nem étel is időbe kerül
    eat_food(index);
    return true;
}

// t + irány: a tárgy eldobása (throw_item); az irány előbb, mint az eredetiben, így üres csomagnál is kérdezi; igaz, ha időt vitt
static bool execute_throw_command(bool is_repeat)
{
    uint8_t direction_index = get_command_direction(is_repeat);
    if (direction_index == DIRECTION_COUNT) return false;
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_throw, PACK_FILTER_WEAPON);
    // egy kifejezésben, mint a lerakásnál (README, Oscar64-hibák, 14.)
    return index != NO_ITEM && throw_item(index, direction_steps_x[direction_index], direction_steps_y[direction_index]);
}

// z + irány: pálca elsütése (zap_stick); az irány előbb, minden pálcánál, mint az eredetiben; igaz, ha időt vitt
static bool execute_zap_command(bool is_repeat)
{
    uint8_t direction_index = get_command_direction(is_repeat);
    if (direction_index == DIRECTION_COUNT) return false;
    // az üres csomag és az elfogyott tárgy időbe kerül
    if (report_missing_command_item(is_repeat)) return true;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_zap, PACK_FILTER_STICK);
    // egy kifejezésben, mint a lerakásnál (README, Oscar64-hibák, 14.)
    return index != NO_ITEM && zap_stick(index, direction_steps_x[direction_index], direction_steps_y[direction_index]);
}

// ^ + irány: a szomszéd mezőn álló csapda neve (report_trap_at); nem visz időt
static void execute_identify_trap_command(bool is_repeat)
{
    uint8_t direction_index = get_command_direction(is_repeat);
    if (direction_index == DIRECTION_COUNT) return;

    // a 0. oszlop (sor) előtti mező 255 lesz, azt a report_trap_at a térképen kívülinek veszi
    report_trap_at(game.player.x + direction_steps_x[direction_index], game.player.y + direction_steps_y[direction_index]);
}

// c: a tárgy vagy a típusa elnevezése (name_item); nem visz időt, az üres csomag és az elfogyott tárgy sem
static void execute_name_command(bool is_repeat)
{
    if (report_missing_command_item(is_repeat)) return;

    uint8_t index = get_command_item(is_repeat, text_item_purpose_call, PACK_FILTER_NAMEABLE);
    if (index != NO_ITEM) {
        name_item(index);
        #ifdef DEV_ITEM_TOOLS
            report_name_pool_usage();
        #endif
    }
}

// `,`: a játékos mezőjén fekvő tárgy felvétele; üres mezőn (lebegve is) és lebegve csak üzenet
static void pick_up_item_here(void)
{
    uint8_t index = find_floor_item_at(game.player.x, game.player.y);
    if (index == NO_ITEM) {
        message(text_nothing_to_pick_up);
        return;
    }
    if (report_floating_off_ground()) return;
    pick_up_item(index);
}

#if OPTION_FOLLOW_PASSAGES != 0x01 || OPTION_JUMP_TO_RUN_END != 0x02
    #error "a futás két opciója a beállítások két alsó bitje kell legyen, mert a toggle_run_options két bites számlálóként lépteti"
#endif
#define RUN_OPTIONS_MASK  (OPTION_FOLLOW_PASSAGES | OPTION_JUMP_TO_RUN_END)

static const char *get_option_state_text(uint8_t option)
{
    return (options.flags & option) ? text_option_on : text_option_off;
}

// a két opció egy két bites számláló, a follow_passages az alsó bit
void toggle_run_options(void)
{
    uint8_t flags = options.flags;
    options.flags = (flags & ~RUN_OPTIONS_MASK) | ((flags + 1) & RUN_OPTIONS_MASK);
    message_format(text_run_options, get_option_state_text(OPTION_FOLLOW_PASSAGES), get_option_state_text(OPTION_JUMP_TO_RUN_END), 0);
}

// a parancs végrehajtása; igaz, ha időt vitt
static bool execute_command(uint8_t code)
{
    bool is_repeat = false;
    if (code == 'a') {
        if (last_code == 0) {
            message(text_no_command_yet);
            return false;
        }
        code = last_code;
        is_repeat = true;
    }

    uint8_t direction_index = get_direction_index(code);
    if (direction_index < DIRECTION_COUNT) {
        return execute_direction_command(code, direction_index);
    }

    switch (code) {
        case '.':
            return true;
        case 's':
            search_around();
            return true;
        case 'f':
        case 'F':
            return execute_fight_command(code, is_repeat);
        case 'm':
            return execute_move_without_pickup_command(is_repeat);
        case ',':
            // üres mezőn is időbe kerül
            pick_up_item_here();
            return true;
        case 'i':
            show_pack_list(PACK_FILTER_ALL);
            return false;
        case 'd':
            return execute_drop_command(is_repeat);
        case 'w':
            return execute_wield_command(is_repeat);
        case 'W':
            return execute_wear_command(is_repeat);
        case 'T':
            return take_off_armor();
        case 'P':
            return execute_put_on_command(is_repeat);
        case 'R':
            return take_off_ring();
        case 'q':
            return execute_quaff_command(is_repeat);
        case 'r':
            return execute_read_command(is_repeat);
        case 'e':
            return execute_eat_command(is_repeat);
        case 't':
            return execute_throw_command(is_repeat);
        case 'z':
            return execute_zap_command(is_repeat);
        case ')':
            report_wielded_item();
            return false;
        case ']':
            report_worn_armor();
            return false;
        case '=':
            report_worn_rings();
            return false;
        case 'c':
            execute_name_command(is_repeat);
            return false;
        case '^':
            execute_identify_trap_command(is_repeat);
            return false;
        case 'D':
            show_discoveries();
            return false;
        case 'o':
            toggle_run_options();
            return false;
        #ifdef HAS_HELP
            case '?':
                execute_help_command();
                return false;
            case '/':
                execute_identify_symbol_command();
                return false;
        #endif
        case '>':
            go_down_stairs();
            return false;
        case '<':
            go_up_stairs();
            return false;
        // a szörnyek fejlesztői buildjében (és a tesztprogramokban) nincs `Q`, mert nem fér el; a tesztek az ask_to_quit-ot hívják
        #ifndef DEV_MONSTER_TOOLS
            case 'Q':
                ask_to_quit();
                return false;
        #endif
        #ifdef HAS_SAVE_AND_RESTORE
            case 'S':
                save_game();
                return false;
        #endif
        case KEY_ESCAPE:
        case ' ':
            return false;
        case KEY_CTRL('p'):
            repeat_last_message();
            return false;
        case KEY_CURSOR_LEFT:
            scroll_view_window(-VIEW_WINDOW_SCROLL_STEP);
            return false;
        case KEY_CURSOR_RIGHT:
            scroll_view_window(VIEW_WINDOW_SCROLL_STEP);
            return false;
        case KEY_HOME:
            center_view_window(game.player.x);
            return false;
        default:
            #if defined(DEVMODE) && !defined(ROBOT_PROGRAM)
                if (is_function_key(code)) {
                    return dev_execute_command(code);
                }
            #endif
            report_illegal_command(code);
            return false;
    }
}

// alvás, ájulás, fagyás alatt az akció pihenés; az utolsó ilyen akcióban a játékos újra mozoghat
static void rest_while_unable_to_act(void)
{
    game.turns_unable_to_act--;
    if (game.turns_unable_to_act == 0) {
        message(text_you_can_move_again);
    }
}

// a kör eleje, a játékos akciói előtt
static void run_before_phase(void)
{
    run_wandering_monster_daemon();
    // hallucinálva a jelek újrasorsolása; futás közben jump_to_run_end mellett nem, mert a képernyő úgysem frissül
    if (game.timers[TIMER_HALLUCINATION] > 0 && !(is_running() && (options.flags & OPTION_JUMP_TO_RUN_END))) {
        reroll_hallucinated_characters();
    }
}

// a kör vége, a játékos akciói után
static void run_after_phase(void)
{
    move_monsters();
    // a halállal a kör véget ér: utána már semmi nem történik, üzenet sem jön
    if (is_player_dead()) return;
    regenerate_hit_points();
    digest_food();
    if (is_player_dead()) return;
    tick_timers();
}

void waste_time(void)
{
    run_before_phase();
    run_after_phase();
}

// egy kör: a BEFORE fázis, a játékos akciói (gyorsítva kettő), az AFTER fázis
static void play_turn(void)
{
    run_before_phase();

    // a kör elején dől el: a kör közben megivott gyorsítás a következő körtől hat (J14); az ingyenes parancs nem fogyaszt akciót
    uint8_t actions = game.timers[TIMER_HASTE] > 0 ? 2 : 1;
    // az előző akció időt vitt-e; a kör elején igen
    bool did_time_pass = true;
    while (actions) {
        look_around(did_time_pass);
        // az f-harc minden köre kirajzolódik
        if (!is_map_drawing_deferred()) {
            show_map_changes();
            draw_status();
        }

        // cselekvésképtelenül, f-harc, futás és ismétlés közben nincs billentyűolvasás: az előre leütött billentyűk a pufferben várnak;
        // a cselekvésképtelenség alatt az f-harc, a futás és az ismétlés szünetel, utána folytatódik
        bool took_time;
        if (game.turns_unable_to_act > 0) {
            rest_while_unable_to_act();
            took_time = true;
        } else if (is_fighting()) {
            took_time = take_fight_step();
        } else if (is_running()) {
            took_time = take_run_step();
        } else if (repeat_count > 0) {
            repeat_count--;
            took_time = execute_command(repeat_code);
        } else {
            #ifdef HAS_SAVE_AND_RESTORE
                // a betöltés után az első akció mindig ez: a mentés is parancs volt, és a betöltés a parancsállapotot üríti
                if (!finish_restore()) return;
            #endif
            took_time = execute_command(read_command());
        }
        // a csapóajtón át a következő akció és a szörnyek lépése már az új szinten történik
        finish_trapdoor_fall();
        // a győzelemmel, a kilépéssel és a mentéssel a játék azonnal véget ér: a kör hátralévő része (a gyorsított második akció, a
        // szörnyek, az időzítők) elmarad
        if (has_game_ended_by_command()) return;
        if (took_time) {
            actions--;
        }
        did_time_pass = took_time;
    }

    run_after_phase();
    // a gyűrűk hatásai csak a játékos saját körében, az üres körben (waste_time) nem; a halállal a kör véget ért
    if (is_player_dead()) return;
    apply_worn_ring_effects();
}

void reset_command_state(void)
{
    stop_running_and_repeating();
    stop_fight();
    last_code = 0;
    last_item_index = NO_ITEM;
}

// a játékban a title fájlban van (screen_module.h)
#pragma code(NEW_GAME_CODE)
#pragma data(NEW_GAME_DATA)

void prepare_new_game(uint32_t seed)
{
    // a térképrétegeket és ami utánuk van, az első szint generálása írja felül (new_level); a játékban a title ezek helyén fut
    memset(&game, 0, offsetof(struct GameState, map_characters));
    game.seed = seed;
    init_player();
    init_item_names();
    game.dungeon_level = 1;
    game.max_level = 1;
    clear_item_table();
    create_starting_equipment();
}

#pragma code(code)
#pragma data(data)

void run_game(void)
{
    clear_last_message();
    // az előző játék futás, ismétlés vagy f-harc közben is véget érhetett (pl. halál az `F` közben)
    reset_command_state();
    new_level();
    // az előző játék utolsó üzenete a sávból; a sáv egy sorra áll, és a felszabaduló sorba már az új szint térképe kerül
    message_clear();
    start_wandering_monster_timer();
    continue_game();
}

// a képernyő a játék végének pillanatában, a kör üzenetei után a text; az előre leütött billentyűk nem lépnek át a --More---n; utána
// a képernyő üres
static void announce_game_end(const char *text)
{
    show_map_changes();
    draw_status();
    message(text);
    flush_key_buffer();
    message_wait_for_more();
    screen_clear();
}

// a szövegek a fő régióban, mert a szövegfájl és a KERNAL alatti kód közös helyén nincs hely

void finish_game_with_death(void)
{
    announce_game_end("You die...");
    uint32_t gold = calculate_gold_after_death();
    load_screen_module(DEATH_MODULE_FILE_NAME);
    show_death_screen(get_death_cause(), gold);
}

void finish_game_with_victory(void)
{
    announce_game_end("You climb out into the daylight...");
    // a victory a csomagot nem írja felül, így az eladás utána jön (10.10)
    load_screen_module(VICTORY_MODULE_FILE_NAME);
    show_victory_screen();
    sell_pack_items();
    show_sale_list();
}

void continue_game(void)
{
    while (!is_player_dead() && !has_game_ended_by_command()) {
        play_turn();
        #ifdef ROBOT_PROGRAM
            finish_robot_turn();
        #endif
    }

    #ifdef HAS_SAVE_AND_RESTORE
        if (has_player_saved()) return;
    #endif

    // a modul betöltése felülírja a játékállapotot: utána semmi nem olvashatja, ami belőle rajzol (térkép, státuszsor, az
    // üzenetsáv törlése is)
    if (has_player_won()) {
        finish_game_with_victory();
    } else if (has_player_quit()) {
        // sírkő nincs; a sor a title betöltése alatt is látszik majd (10.10)
        show_quit_line();
    } else {
        finish_game_with_death();
    }
}

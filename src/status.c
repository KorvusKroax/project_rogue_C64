#include "status.h"

#include "platform/screen.h"
#include "hunger.h"
#include "player.h"
#include "state.h"

// a mezők legkorábbi kezdőoszlopai, mindkét sorban ugyanott; az első mező a 0. oszlopban kezdődik
#define STATUS_SECOND_COLUMN  11
#define STATUS_THIRD_COLUMN   22
#define STATUS_FOURTH_COLUMN  34

// a put_status_label a képernyő szélén túli oszlopra várva nem állna meg
#if STATUS_SECOND_COLUMN >= STATUS_THIRD_COLUMN || STATUS_THIRD_COLUMN >= STATUS_FOURTH_COLUMN || STATUS_FOURTH_COLUMN > SCREEN_WIDTH
    #error "a státuszsor oszlopai növekvő sorrendben, a képernyőn belül legyenek"
#endif

// a hunger_state szerint (HUNGER_STATE_): rendben (üres), Hungry, Weak, Faint
static const char *const hunger_state_words[HUNGER_STATE_COUNT] = { "", "Hungry", "Weak", "Faint" };

// a mező felirata a column oszloptól, vagy ha az előző mező odáig ér, egy szóközzel utána; előtte szóközök; a sor végén levágódik
static void put_status_label(uint8_t column, const char *label)
{
    do {
        put_text(" ");
    } while (get_screen_cursor_x() < column);
    put_text(label);
}

// a robotprogramban nincs státuszsor, mert nem férne el, és a robot nem olvassa a képernyőt
void draw_status(void)
{
    #ifndef ROBOT_PROGRAM
        set_screen_cursor(0, STATUS_ROW);
        put_text("Level:");
        put_int(game.dungeon_level, 0);
        put_status_label(STATUS_SECOND_COLUMN, "Gold:");
        put_int(game.gold, 0);
        put_status_label(STATUS_THIRD_COLUMN, "Hp:");
        put_int(game.player.hit_points, 0);
        put_text("(");
        put_int(game.player.max_hit_points, 0);
        put_text(")");
        put_status_label(STATUS_FOURTH_COLUMN, hunger_state_words[game.hunger_state]);
        clear_to_row_end();

        set_screen_cursor(0, STATUS_ROW + 1);
        put_text("Str:");
        put_int(calculate_player_strength(), 0);           // a gyűrűkkel együtt; a legnagyobb erő a gyűrűk nélküli (J42)
        put_text("(");
        put_int(game.max_strength, 0);
        put_text(")");
        put_status_label(STATUS_SECOND_COLUMN, "Arm:");
        put_int(BASE_ARMOR - calculate_player_armor(), 0);     // a páncél nélküli védelemhez képest, így a nagyobb a jobb
        put_status_label(STATUS_THIRD_COLUMN, "Exp:");
        put_int(game.player.experience_level, 0);
        put_text("/");
        put_int(game.player.experience, 0);
        clear_to_row_end();
    #endif
}

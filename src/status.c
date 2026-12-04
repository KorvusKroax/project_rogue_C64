#include "status.h"

#include "platform/screen.h"
#include "hunger.h"
#include "player.h"
#include "state.h"

// nem időkritikus kód: méretre fordítva, itt a hely fontosabb a sebességnél
#pragma optimize(push)
#pragma optimize(size, outline)

// a hunger_state szerint (HUNGER_STATE_): rendben (üres), Hungry, Weak, Faint
static const char *const hunger_state_words[HUNGER_STATE_COUNT] = { "", "Hungry", "Weak", "Faint" };

void draw_status(void)
{
    set_screen_cursor(0, STATUS_ROW);
    put_text("Level:");
    put_int(game.dungeon_level, 0);
    put_text(" Gold:");
    put_int(game.gold, 0);
    put_text(" Hp:");
    put_int(game.player.hit_points, 0);
    put_text("(");
    put_int(game.player.max_hit_points, 0);
    put_text(") ");
    put_text(hunger_state_words[game.hunger_state]);
    clear_to_row_end();

    set_screen_cursor(0, STATUS_ROW + 1);
    put_text("Str:");
    put_int(calculate_player_strength(), 0);           // a gyűrűkkel együtt; a legnagyobb erő a gyűrűk nélküli (J42)
    put_text("(");
    put_int(game.max_strength, 0);
    put_text(") Arm:");
    put_int(BASE_ARMOR - calculate_player_armor(), 0);     // a páncél nélküli védelemhez képest, így a nagyobb a jobb
    put_text(" Exp:");
    put_int(game.player.experience_level, 0);
    put_text("/");
    put_int(game.player.experience, 0);
    clear_to_row_end();
}

#pragma optimize(pop)

#include "view.h"

#include <string.h>

#include "platform/platform.h"
#include "platform/screen.h"
#include "map.h"
#include "message.h"
#include "state.h"
#include "status.h"

#ifdef DEVMODE
    #include "dev/dev.h"
#endif

// görgethető nézőablakban a két szél holt zónája között maradnia kell helynek, különben a nézőablak minden lépésnél ide-oda ugrana
#if VIEW_WINDOW_X_MAX > 0 && 2 * VIEW_WINDOW_EDGE_DISTANCE >= VIEW_WINDOW_WIDTH
    #error "a VIEW_WINDOW_EDGE_DISTANCE túl nagy a nézőablakhoz"
#endif

// a logikai y sor a képernyő y. sorában van: a térkép az üzenetsor első sora és a státuszsor közé kell férjen
#if MAP_TOP_ROW <= MESSAGE_ROW || MAP_TOP_ROW + MAP_ROWS > STATUS_ROW
    #error "a térkép nem fér el az üzenetsor és a státuszsor között"
#endif

// méretre fordítva, a hely miatt: a kör idejét főleg a térkép elérői (map.c) adják, azok -O2-vel fordulnak
#pragma optimize(push)
#pragma optimize(size, outline)

static uint8_t map_first_visible_row = MAP_TOP_ROW;    // a fölötte lévő térképsorokat az üzenetsáv takarja

// a show_map_changes ezeket viszi a képernyőre: a görgetés óta a teljes térképet, különben a változott sorokat
static bool is_scroll_pending = false;
static uint8_t changed_first_row = 0xff;    // ha nagyobb, mint a changed_last_row, nincs változott sor
static uint8_t changed_last_row = 0;

void clear_seen_map(void)
{
    memset(game.seen_map, CHAR_SOLID_ROCK, sizeof(game.seen_map));
}

void draw_tile(uint8_t map_x, uint8_t y, uint8_t ch)
{
    uint8_t *seen = &game.seen_map[y - MAP_TOP_ROW][map_x];
    if (*seen == ch) return;

    *seen = ch;
    if (y < changed_first_row) {
        changed_first_row = y;
    }
    if (y > changed_last_row) {
        changed_last_row = y;
    }
}

uint8_t get_seen_character(uint8_t map_x, uint8_t y)
{
    return game.seen_map[y - MAP_TOP_ROW][map_x];
}

void redraw_map_row(uint8_t y)
{
    const uint8_t *row = game.seen_map[y - MAP_TOP_ROW] + game.view_window_x;

    #ifdef DEVMODE
        if (is_full_map_shown()) {
            row = build_full_map_row(y);
        }
    #endif

    screen_copy_row(y, row, VIEW_WINDOW_WIDTH);
}

void redraw_map(void)
{
    wait_for_next_frame();

    for (uint8_t y = map_first_visible_row; y < MAP_TOP_ROW + MAP_ROWS; y++) {
        redraw_map_row(y);
    }
    is_scroll_pending = false;
    changed_first_row = 0xff;
    changed_last_row = 0;
}

// a képkocka végén kezd (a megszakítás a látható rész alatt jön), így a néhány sor a sugár előtt kerül a képernyőre
void show_map_changes(void)
{
    if (is_scroll_pending) {
        redraw_map();
        return;
    }

    #ifdef DEVMODE
        // a teljes térképen a szörnyek a látott térkép változása nélkül is lépnek és ébrednek
        if (is_full_map_shown()) {
            redraw_map();
            return;
        }
    #endif

    // az üzenetsáv alatti sorok kimaradnak: a set_map_first_visible_row rajzolja vissza őket, amikor felszabadulnak
    uint8_t first_row = changed_first_row;
    uint8_t last_row = changed_last_row;
    changed_first_row = 0xff;
    changed_last_row = 0;

    if (first_row < map_first_visible_row) {
        first_row = map_first_visible_row;
    }
    if (first_row > last_row) return;

    wait_for_next_frame();
    for (uint8_t y = first_row; y <= last_row; y++) {
        redraw_map_row(y);
    }
}

bool draw_animation_tile(uint8_t map_x, uint8_t y, uint8_t ch)
{
    if (y < map_first_visible_row) return false;
    // a nézőablaktól balra eső oszlop 8 biten nagy szám lesz, így ez is kívül esik
    uint8_t column = map_x - game.view_window_x;
    if (column >= VIEW_WINDOW_WIDTH) return false;

    put_screen_character(column, y, ch);
    return true;
}

void set_map_first_visible_row(uint8_t row)
{
    if (row < MAP_TOP_ROW) {
        row = MAP_TOP_ROW;
    }

    // a felszabaduló sorokba visszajön a térkép
    for (uint8_t y = row; y < map_first_visible_row; y++) {
        redraw_map_row(y);
    }

    map_first_visible_row = row;
}

void open_temporary_window(void)
{
    message_clear();
}

void close_temporary_window(void)
{
    message_clear();
    redraw_map();
    draw_status();
}

static uint8_t calculate_centered_view_window_x(uint8_t map_x)
{
    if (map_x < VIEW_WINDOW_WIDTH / 2) {
        return 0;
    }

    uint8_t view_window_x = map_x - VIEW_WINDOW_WIDTH / 2;
    return view_window_x > VIEW_WINDOW_X_MAX ? VIEW_WINDOW_X_MAX : view_window_x;
}

uint8_t calculate_view_window_x_after_step(uint8_t map_x, uint8_t view_window_x)
{
    int8_t column = map_x - view_window_x;

    if (column < VIEW_WINDOW_EDGE_DISTANCE) {
        return map_x < VIEW_WINDOW_EDGE_DISTANCE ? 0 : map_x - VIEW_WINDOW_EDGE_DISTANCE;
    }

    if (column > VIEW_WINDOW_WIDTH - 1 - VIEW_WINDOW_EDGE_DISTANCE) {
        uint8_t new_view_window_x = map_x - (VIEW_WINDOW_WIDTH - 1 - VIEW_WINDOW_EDGE_DISTANCE);
        return new_view_window_x > VIEW_WINDOW_X_MAX ? VIEW_WINDOW_X_MAX : new_view_window_x;
    }

    return view_window_x;
}

void center_view_window(uint8_t map_x)
{
    game.view_window_x = calculate_centered_view_window_x(map_x);
    redraw_map();
}

void follow_view_window(uint8_t map_x)
{
    uint8_t view_window_x = calculate_view_window_x_after_step(map_x, game.view_window_x);

    if (view_window_x != game.view_window_x) {
        game.view_window_x = view_window_x;
        is_scroll_pending = true;
    }
}

// a lépés előjeles 8 bites paraméterként jön
#if VIEW_WINDOW_SCROLL_STEP < 1 || VIEW_WINDOW_SCROLL_STEP > 127
    #error "a VIEW_WINDOW_SCROLL_STEP 1 és 127 között legyen"
#endif

void scroll_view_window(int8_t columns)
{
    int16_t view_window_x = (int16_t)game.view_window_x + columns;
    if (view_window_x < 0) {
        view_window_x = 0;
    } else if (view_window_x > VIEW_WINDOW_X_MAX) {
        view_window_x = VIEW_WINDOW_X_MAX;
    }

    if (view_window_x != game.view_window_x) {
        game.view_window_x = view_window_x;
        is_scroll_pending = true;
    }
}

#pragma optimize(pop)

#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include <stdbool.h>

#include "platform/screen.h"
#include "state.h"

// a nézőablak a képernyő teljes szélessége; a képernyőnél keskenyebb térképnél a térkép szélessége, és nem görget
#if MAP_COLUMNS < SCREEN_WIDTH
    #define VIEW_WINDOW_WIDTH  MAP_COLUMNS
#else
    #define VIEW_WINDOW_WIDTH  SCREEN_WIDTH
#endif

#define VIEW_WINDOW_X_MAX          (MAP_COLUMNS - VIEW_WINDOW_WIDTH)   // a nézőablak bal szélének legnagyobb oszlopa
#define VIEW_WINDOW_EDGE_DISTANCE  8                                   // görgetés, ha a követett oszlop ennél közelebb ér a széléhez
#define VIEW_WINDOW_SCROLL_STEP    8                                   // a kézi görgetés lépése oszlopban (default: 8)

void clear_seen_map(void);                              // a látott térkép szóközzel feltöltése, nem rajzol

void draw_tile(uint8_t map_x, uint8_t y, uint8_t ch);   // a mező jele a látott térképre; a képernyőre a show_map_changes viszi; y: MAP_TOP_ROW..MAP_TOP_ROW+MAP_ROWS-1
uint8_t get_seen_character(uint8_t map_x, uint8_t y);   // a mező jele a látott térképen

void redraw_map(void);                                  // a térképterület újrarajzolása a látott térképből
void redraw_map_row(uint8_t y);                         // a térkép y sorának újrarajzolása a látott térképből; az üzenetsáv alatti sorra

// az animáció (dobott tárgy, sugár) jele közvetlenül a képernyőre, a látott térkép nem változik: csak ha a mező a nézőablakban
// és az üzenetsáv alatt van; igaz, ha kirajzolódott; a mező a sor újrarajzolásával (redraw_map_row) áll vissza
bool draw_animation_tile(uint8_t map_x, uint8_t y, uint8_t ch);

// a látott térkép változásai egyszerre a képernyőre, egy képkocka elején: görgetés után a teljes térkép, különben a változott sorok;
// így egy lépés (régi mező, lámpafény, 3×3, játékos jele) köztes kép nélkül jelenik meg
void show_map_changes(void);

void set_map_first_visible_row(uint8_t row);            // a térkép csak a row. képernyősortól rajzol, a fölötte lévőket az üzenetsáv foglalja; a felszabaduló sorokat visszarajzolja; MAP_TOP_ROW vagy kisebb: semmi nincs takarva
// a képernyőmodul betöltése után (message_forget_bar): semmi nincs takarva, rajzolás nélkül, mert a látott térkép már nem érvényes
void forget_hidden_map_rows(void);

// ideiglenes ablak (lista, észlelés-képernyő, súgó, beállítások): a megnyitás törli az üzenetsávot, utána az ablak közvetlenül
// a képernyőre rajzol, a látott térkép nem változik; a bezárás visszaállítja a képernyőt: üres üzenetsáv, a térkép a látott
// térképből, a státuszsor; közben a játék nem halad
void open_temporary_window(void);
void close_temporary_window(void);

void center_view_window(uint8_t map_x);                 // a nézőablak a map_x oszlopra áll, újrarajzolással
void follow_view_window(uint8_t map_x);                 // görget, ha a map_x oszlop a holt zónán kívül van; az újrarajzolás a show_map_changes-ben
void scroll_view_window(int8_t columns);                // kézi görgetés a játékos mozgása nélkül, legfeljebb a térkép széléig; az újrarajzolás a show_map_changes-ben

uint8_t calculate_view_window_x_after_step(uint8_t map_x, uint8_t view_window_x);   // a nézőablak új helye, ha a követett oszlop map_x lett; nem rajzol

#endif

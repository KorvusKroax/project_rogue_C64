#include "death_screen.h"

#include "platform/screen.h"
#include "platform/screen_module.h"

#pragma code(death_code)
#pragma data(death_data)

// ideiglenes, a sírkőig (M10-01): üres képernyő egy sorral
void show_death_screen(void)
{
    screen_clear();
    set_screen_cursor(0, 8);
    put_text("rest in peace");
}

#pragma code(code)
#pragma data(data)

#ifndef STATUS_H
#define STATUS_H

#include "platform/screen.h"

#define STATUS_ROW_COUNT  2                                     // a státuszsor sorai
#define STATUS_ROW        (SCREEN_HEIGHT - STATUS_ROW_COUNT)    // a státuszsor első képernyősora, a képernyő alján; a második a STATUS_ROW + 1

// a két sor kiírása a régi fölé, a sorok végét törölve; a mezők mindkét sorban ugyanazokban az oszlopokban kezdődnek, ha az előző
// mező nem tart tovább; a 40. oszlopon túli rész levágódik; a robotprogramban nem rajzol semmit
void draw_status(void);

#endif

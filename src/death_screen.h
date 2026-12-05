#ifndef DEATH_SCREEN_H
#define DEATH_SCREEN_H

#include <stdint.h>

// a képernyőmodul death fájlja (screen_module.h): csak a load_screen_module(DEATH_MODULE_FILE_NAME) után hívható;
// a tombstone opció szerint a sírkő vagy a „Killed by…” sor (4.3); death_cause: mint a get_death_cause, gold: a levonás utáni
// arany; a név a beállításblokkból jön
void show_death_screen(uint8_t death_cause, uint32_t gold);

#endif

#ifndef SCREEN_MODULE_H
#define SCREEN_MODULE_H

// a képernyőmodul (10.10): fájlonként egy overlay, amely a játékállapot-blokk helyére töltődik (platform.c); a játékkal egy
// menetben fordul, ezért a játék függvényeit és változóit közvetlenül használja, a játékállapot-blokkot (game) viszont nem, mert
// a betöltés felülírja
// a fájl kódja és adatai a #pragma code(<fájl>_code) és #pragma data(<fájl>_data), illetve a #pragma code(code) és
// #pragma data(data) sor közé kerülnek; a névtelen szövegek a kódszakaszba
#pragma section(death_code, 0)
#pragma section(death_data, 0)

// a fájlok neve a régiójuk neve, PETSCII-ben nagybetűvel
#define DEATH_MODULE_FILE_NAME  "DEATH"

// a fájl betöltése a játékállapot-blokk helyére, amelynek tartalma ezzel elvész: csak egy új játék írja újra (reset_game_state);
// ha nem sikerül (nincs a lemezen, rossz a betöltési címe, nem fér el, vagy az egység nem válaszol), a 0. sorban „insert the
// game disk and press space”, és szóközre újra
void load_screen_module(const char *file_name);

#endif

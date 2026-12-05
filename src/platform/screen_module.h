#ifndef SCREEN_MODULE_H
#define SCREEN_MODULE_H

// a képernyőmodul (10.10): fájlonként egy overlay, amely a játékállapot-blokk helyére töltődik (platform.c); a játékkal egy
// menetben fordul, ezért a játék függvényeit és változóit közvetlenül használja, a játékállapot-blokkot (game) viszont nem, mert
// a betöltés felülírja; kivétel a victory: az csak a térképrétegek helyére töltődik (a game.map_characters-től a blokk végéig), az
// előttük lévő részt használhatja
// a fájl kódja, adatai és kezdőérték nélküli változói a #pragma code(<fájl>_code), #pragma data(<fájl>_data) és
// #pragma bss(<fájl>_bss), illetve a #pragma code(code), #pragma data(data) és #pragma bss(bss) sor közé kerülnek; a névtelen
// szövegek a kódszakaszba; a függvények helyi változói a fő régió veremkeretébe kerülnének, ezért a nagyobbak a <fájl>_bss-be
#pragma section(death_code, 0)
#pragma section(death_data, 0)
#pragma section(death_bss, 0, , , bss)
#pragma section(victory_code, 0)
#pragma section(victory_data, 0)
#pragma section(victory_bss, 0, , , bss)

// a fájlok neve a régiójuk neve, PETSCII-ben nagybetűvel
#define DEATH_MODULE_FILE_NAME    "DEATH"
#define VICTORY_MODULE_FILE_NAME  "VICTORY"

// a fájl betöltése a játékállapot-blokk helyére (a victory a térképrétegek helyére), amelynek tartalma ezzel elvész: csak egy új
// játék írja újra (reset_game_state);
// ha nem sikerül (nincs a lemezen, rossz a betöltési címe, nem fér el, vagy az egység nem válaszol), a 0. sorban „insert the
// game disk and press space”, és szóközre újra
void load_screen_module(const char *file_name);

#endif

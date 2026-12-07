#ifndef SCREEN_MODULE_H
#define SCREEN_MODULE_H

// a képernyőmodul (10.10): fájlonként egy overlay, amely a játékállapot-blokk helyére töltődik (platform.c); a játékkal egy
// menetben fordul, ezért a játék függvényeit és változóit közvetlenül használja, a játékállapot-blokkot (game) viszont nem, mert
// a betöltés felülírja; kivétel a victory és a title: ezek csak a térképrétegek helyére töltődnek (a game.map_characters-től a
// blokk végéig), az előttük lévő részt használhatják: a victory az eladáshoz olvassa, a title az új játékhoz kitölti; a scores
// éppen ennek a résznek a helyére töltődik, így a title-lel együtt lehet a memóriában (a játék vége után és a címképernyőn)
// a fájl kódja, adatai és kezdőérték nélküli változói a #pragma code(<fájl>_code), #pragma data(<fájl>_data) és
// #pragma bss(<fájl>_bss), illetve a #pragma code(code), #pragma data(data) és #pragma bss(bss) sor közé kerülnek; a névtelen
// szövegek a kódszakaszba; a függvények helyi változói a fő régió veremkeretébe kerülnének, ezért a nagyobbak a <fájl>_bss-be
#pragma section(death_code, 0)
#pragma section(death_data, 0)
#pragma section(death_bss, 0, , , bss)
#pragma section(victory_code, 0)
#pragma section(victory_data, 0)
#pragma section(victory_bss, 0, , , bss)
#pragma section(title_code, 0)
#pragma section(title_data, 0)
#pragma section(title_bss, 0, , , bss)
#pragma section(scores_code, 0)
#pragma section(scores_data, 0)
#pragma section(scores_bss, 0, , , bss)

// az új játék előkészítése (prepare_new_game és amit csak az hív) a játékban a title fájlban van, a fejlesztői buildben és a
// tesztprogramokban a fő régióban, mert ott nincs címképernyő, a tesztek pedig a modul betöltése nélkül hívják; a kódja és az
// adatai a #pragma code(NEW_GAME_CODE), #pragma data(NEW_GAME_DATA) és a #pragma code(code), #pragma data(data) sor közé kerülnek
#ifdef DEVMODE
    #define NEW_GAME_CODE  code
    #define NEW_GAME_DATA  data
#else
    #define NEW_GAME_CODE  title_code
    #define NEW_GAME_DATA  title_data
#endif

// a fájlok neve a régiójuk neve, PETSCII-ben nagybetűvel
#define DEATH_MODULE_FILE_NAME    "DEATH"
#define VICTORY_MODULE_FILE_NAME  "VICTORY"
#define TITLE_MODULE_FILE_NAME    "TITLE"
#define SCORES_MODULE_FILE_NAME   "SCORES"

// a fájl betöltése a játékállapot-blokk helyére (a victory és a title a térképrétegek helyére, a scores eléjük), amelynek tartalma
// ezzel elvész:
// csak egy új játék írja újra (prepare_new_game);
// ha nem sikerül (nincs a lemezen, rossz a betöltési címe, nem fér el, vagy az egység nem válaszol), a 0. sorban „insert the
// game disk and press space”, és szóközre újra
void load_screen_module(const char *file_name);

#endif

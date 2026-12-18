#ifndef LOW_MEMORY_H
#define LOW_MEMORY_H

// a kiadásban a $03D2-$07FF RAM (a platform.c low_memory régiója): az önkibontó fájl a programmal együtt bontja ki ide, mindig
// látszik, ezért lemezműveletet hívó kód is lehet itt; a kezdőérték nélküli változói induláskor nem nullázódnak; a fejlesztői
// buildben és a tesztprogramokban a régió nincs (a fájlját külön kellene betölteni), ott a LOW_MEMORY_ makrók a fő régió szakaszai
// a függvények a #pragma code(LOW_MEMORY_CODE), #pragma data(LOW_MEMORY_DATA) és #pragma bss(LOW_MEMORY_BSS), illetve a
// #pragma code(code), #pragma data(data) és #pragma bss(bss) sor közé kerülnek; a névtelen szövegek a kódszakaszba
#ifdef DEVMODE
    #define LOW_MEMORY_CODE  code
    #define LOW_MEMORY_DATA  data
    #define LOW_MEMORY_BSS   bss
#else
    #pragma section(low_memory_code, 0)
    #pragma section(low_memory_data, 0)
    #pragma section(low_memory_bss, 0, , , bss)

    #define LOW_MEMORY_CODE  low_memory_code
    #define LOW_MEMORY_DATA  low_memory_data
    #define LOW_MEMORY_BSS   low_memory_bss
#endif

#endif

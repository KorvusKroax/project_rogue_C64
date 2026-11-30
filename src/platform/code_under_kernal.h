#ifndef CODE_UNDER_KERNAL_H
#define CODE_UNDER_KERNAL_H

// a KERNAL ROM alatti RAM kódszakasza: a platform.c under_kernal régiójában, a lemezen a szövegekkel egy fájlban; a függvények a
// #pragma code(code_under_kernal) és a #pragma code(code) sor közé kerülnek
// csak olyan kód lehet itt, amely lemezművelet közben nem fut, és lemezműveletet sem hív, közvetve sem: a megnyitástól a lezárásig
// a KERNAL be van lapozva (disk.c), és az ide mutató visszatérési cím a ROM-ba vezetne
#pragma section(code_under_kernal, 0)

#endif

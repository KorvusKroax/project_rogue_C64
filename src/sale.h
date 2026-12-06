#ifndef SALE_H
#define SALE_H

// a képernyőmodul victory fájlja (screen_module.h): csak a load_screen_module(VICTORY_MODULE_FILE_NAME) után hívható; a csomagot
// és az ismeretet a játékállapot-blokkból olvassa, amelyet a victory betöltése nem ír felül

// győzelemkor a csomag eladása (4.3): tárgyanként az érték az eladás előtti ismeret szerint, utána a tárgy azonosítódik (a típusa
// is), és az érték a game.gold-hoz adódik
void sell_pack_items(void);

// az eladás listája teljes képernyőn, lapozva (show_text_list_screen): a fejléc, tárgyanként a betű, az érték és a név, végül az
// eladás előtti arany; az utolsó oldalon nem vár, a 24. sor üres (a felirat a title betöltése után jön, 4.3); csak a
// sell_pack_items után hívható
void show_sale_list(void);

#endif

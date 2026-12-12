#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>
#include <stdbool.h>

#include "items.h"

// a buffer legalább max_length + 1 bájtos; a mező üresen indul, és max_length + 1 cellás, mert a kurzor a teli mezőben is a szöveg után áll
bool input_text(char *buffer, uint8_t max_length, uint8_t last_row);    // a kurzortól, legfeljebb a last_row sor végéig; RETURN: igaz, ESC: hamis és üres szöveg
bool ask_text(const char *prompt, char *buffer, uint8_t max_length);    // kérdés a sávba a mező helyével (message_prompt_with_input_space), utána input_text; utána a sáv üres
// mint az ask_text, de a mező helyén a value látszik (legfeljebb max_length karakter), a kurzor az első betűjén; az első leütés letörli,
// és ha RETURN-ig nem írtak be semmit, a buffer-be a value kerül; ESC-re hamis és üres szöveg; a buffer és a value külön terület
bool ask_text_with_value(const char *prompt, char *buffer, uint8_t max_length, const char *value);
// a mező bekérésének eredménye
#define FIELD_ACCEPTED  0                       // RETURN
#define FIELD_ESCAPED   1                       // ESC
#define FIELD_BACK      2                       // `-` az üres mezőben (input_option_text)

#ifdef HAS_OPTIONS_MENU
    // a beállítások menüjének mezője a kurzortól a sor végéig, a mező helyén a value-val, mint az ask_text_with_value-é; az üres
    // mezőben (első leütésként, vagy miután mindent kitöröltek) a `-` FIELD_BACK, a buffer üres; is_file_name mellett a
    // FILE_NAME_REFUSED_CHARACTERS jelei nem írhatók be; FIELD_
    uint8_t input_option_text(char *buffer, uint8_t max_length, const char *value, bool is_file_name);
#endif
uint8_t ask_key(const char *prompt);                                    // kérdés a sávba, egy leütés kódját adja, a válasz látszik; ESC-re törli a sávot
#ifdef HAS_HELP
    // a súgó és a jel magyarázatának kérdése a sávba: egy leütés kódját adja, utána a sáv üres; a nézőablak billentyűi nem válaszok,
    // ezekre a kérdés marad
    uint8_t ask_symbol(const char *prompt);
#endif
#ifdef HAS_SAVE_AND_RESTORE
    // a kérdés (message_prompt_format, a \1 helyén a first_text), amíg `y`, `n` (a nagybetű is jó) vagy ESC nem jön; más leütésre
    // „please answer Y or N”, és újra a kérdés; a válasz kisbetűvel vagy KEY_ESCAPE; utána a sáv üres
    uint8_t ask_yes_or_no(const char *question, const char *first_text);
    // „file name: ”, mint az ask_text, de a FILE_NAME_REFUSED_CHARACTERS jelei nem írhatók be; a buffer legalább SAVE_FILE_NAME_SIZE bájtos
    bool ask_file_name(char *buffer);
#endif

// a billentyű kiírható alakja: a vezérlőkód ^ + nagybetű (^A, ^[), a törlés ^?, a többi maga a karakter; a name legalább KEY_NAME_SIZE bájtos
#define KEY_NAME_SIZE  3                        // legfeljebb két karakter és a lezáró nulla
void write_key_name(char *name, uint8_t code);

// a tárgy bekérésének eredménye, ha nem egy tárgy: ESC jött, vagy a `*` listába nem került semmi
#define ITEM_CHOICE_ESCAPED              NO_ITEM
#define ITEM_CHOICE_NOTHING_APPROPRIATE  0xff

// a tárgyindex 1..MAX_ITEMS, így a 0xff nem tárgy
#if MAX_ITEMS >= 0xff
    #error "a tárgy bekérésének eredménye ütközik egy tárgyindexszel"
#endif

// a tárgy bekérése a csomagból (get_item): „which object do you want to <purpose>? (* for list): ”, a válasz a tárgy betűje; `*`-ra
// a csomag filter szerinti listája, és utána újra a kérdés, de ha a listába nem kerülne semmi, „you don't have anything appropriate”
// (ITEM_CHOICE_NOTHING_APPROPRIATE); hibás betűre „'<x>' is not a valid item”, és újra a kérdés; ESC-re ITEM_CHOICE_ESCAPED; a
// nézőablak billentyűi nem válaszok, ezekre a kérdés marad; a csomag nem üres
uint8_t ask_pack_item(const char *purpose, uint8_t filter);

#endif

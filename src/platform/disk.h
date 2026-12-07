#ifndef DISK_H
#define DISK_H

#include <stdbool.h>
#include <stdint.h>

// a lemezkezelés (10.7); egyszerre egy fájl lehet nyitva
// a KERNAL a megnyitástól a lezárásig be van lapozva, ezért a lezárás sikertelen megnyitás után is kell, és közben nem futhat
// a KERNAL alatti kód

#define MAX_FILE_NAME_LENGTH  16    // a lemezegység fájlneveié
#define FILE_NAME_REFUSED_CHARACTERS  ":,*?=@"  // a lemezegység parancsainak jelei, a fájlnévben nem lehetnek
#define FIRST_DISK_DEVICE  8        // a lemezegységek száma 8..11 (a device opció, 4.2.5)
#define LAST_DISK_DEVICE   11

void remember_game_device(void);    // induláskor, az első lemezművelet előtt (platform_init)
uint8_t get_game_device(void);      // az egység, amelyről a játék betöltődött; ha az nem lemezegység, a 8-as

// PRG fájl (a szövegek, a képernyőmodul): a betöltési címmel kezdve olvasható; hibacsatorna nincs, a hiányzó fájl és egység csak
// az olvasáskor derül ki; a név PETSCII
bool open_program_file_for_reading(const char *name, uint8_t device);
void close_program_file(void);

// SEQ fájl (a mentés, a ranglista, a beállítások): a név ASCII, legfeljebb MAX_FILE_NAME_LENGTH karakter, a
// FILE_NAME_REFUSED_CHARACTERS jelei nélkül; a megnyitás és a lezárás a hibacsatornát is kiolvassa; hamis, ha az egység hibát jelzett (a hiányzó fájlra a 62-t), vagy
// nincs bekapcsolva: ekkor a hiba szövege a get_disk_error_text; a megnyitás utáni első hiba megmarad, a lezárás azzal tér vissza
bool open_sequential_file_for_reading(const char *name, uint8_t device);
bool open_sequential_file_for_writing(const char *name, uint8_t device);
void write_file(const char *data, uint16_t size);
bool close_sequential_file(void);   // igaz, ha a megnyitás óta nem volt hiba

// mindkét fájlfajtához
uint16_t read_file(char *buffer, uint16_t size);    // legfeljebb size bájt; kevesebb, ha a fájl véget ért, vagy hiba volt
bool is_file_end_reached(void);                     // a legutóbbi read_file a fájl utolsó bájtjáig olvasott, hiba nélkül

bool delete_file(const char *name, uint8_t device); // a név, mint a SEQ fájlé; a hiányzó fájl nem hiba

// a legutóbbi hiba szövege (pl. „62, FILE NOT FOUND” vagy „device not present”), hiba nélkül üres; a következő megnyitásig vagy
// törlésig él
const char *get_disk_error_text(void);
bool is_file_not_found(void);       // a legutóbbi hiba a 62 (FILE NOT FOUND)

#endif

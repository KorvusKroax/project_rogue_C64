#ifndef DEV_H
#define DEV_H

#include <stdint.h>
#include <stdbool.h>

#ifdef DEVMODE
    void dev_fail(const char *message, const char *file, int line); // hamis feltételnél: üzenet + forrásbeli hely, majd a program megáll
    #define DEV_CHECK(cond, message) do { if (!(cond)) dev_fail(message, __FILE__, __LINE__); } while (0)

    void dev_run_start_screen(void);    // a seed kiírása, S-re kézi megadása; RETURN-re visszatér

    // fejlesztői parancs játék közben, F-billentyűre; igaz, ha időt vitt (egyik sem); a fejlesztői build kétféle (build.bat dev monsters,
    // build.bat dev items), mindkettőben: F1 új szint a bekért mélységen (üres mezőn ugyanazon), F3 az inven opció váltása; a
    // szörnyesben (DEV_MONSTER_TOOLS): F2 szörny a játékos mellé betű alapján, F4 a szint összes szörnyének üldözése, F5 teljes
    // térkép, F6 a szint összes szörnyének lassítása ki és be; a tárgyasban (DEV_ITEM_TOOLS): F7 tárgy a játékos mellé jel és
    // altípus alapján; a tesztprogramokban mindkét csoport benne van
    bool dev_execute_command(uint8_t code);

    // o, csak a beállításmenü nélküli buildben (HAS_OPTIONS_MENU nélkül, 10.9): a futás két opciója körbe: egyik sem →
    // follow_passages → jump_to_run_end → mindkettő → egyik sem; az új állapot az üzenetsorba („follow corridors: on, jump to end of
    // run: off”)
    void dev_toggle_run_options(void);

    // a csak decimális jegyekből álló szöveg értéke a *number-be; hamis, ha üres, más karakter is van benne, vagy max_value-nál nagyobb (ekkor a *number nem változik)
    bool convert_text_to_number(const char *text, uint32_t max_value, uint32_t *number);

    #ifdef DEV_MONSTER_TOOLS
        // a teljes térkép (F5): a MAP jele, a titkos folyosó-mező inverz folyosóként, a titkos ajtó inverz ajtóként, a szörnyek a betűjükkel, az ébren lévők inverzen
        bool is_full_map_shown(void);
        const uint8_t *build_full_map_row(uint8_t y);   // a teljes térkép y. sorának a nézőablakba eső része, a játékos jelével; a következő hívásig érvényes
    #endif

    #ifdef DEV_ITEM_TOOLS
        void update_item_count_peak(void);  // a tárgytábla foglaltságának csúcsértéke a program indulása óta: minden foglalás után (allocate_item)
        void report_name_pool_usage(void);  // a névkészlet foglaltsága az üzenetsorba („names: 5/32”): a `c` és a `q` után, ha tárgyat kapott
    #endif
#endif

#endif

#include "platform.h"

#include <stddef.h>
#include <c64/cia.h>
#include <c64/memmap.h>
#include <c64/vic.h>

#include "code_under_kernal.h"
#include "disk.h"
#include "key.h"
#include "low_memory.h"
#include "screen.h"
#include "screen_module.h"
#include "startup_code.h"
#include "../state.h"
#include "../texts.h"
#include "../title_picture.h"

// memóriatérkép
// $0334-$03D1  nem használt; a kiadásban a kibontás alatt az Exomizer táblája (build.bat)
// $03D2-$07FF  a kiadásban kód, állandó adatok, változók (low_memory.h); a fejlesztői buildben és a tesztprogramokban nem használt
//              – a low_memory régió, lásd a #pragma region sort
// $0880-       kód, állandó adatok, változók, verem
//              – a main régió, lásd a #pragma region sort
// -$BFFF       a játékállapot-blokk (GameState), a mérete szerinti címtől; a helyére töltődnek a képernyőmodul fájljai, és a
//              programfájlban itt van az indítókód; a kiadásban a kibontás alatt a $BC00-tól a képernyő, a felirattal (build.bat);
//              a címképernyő alatt a $A140-tól a képe (bitkép), a $BC00-tól a kép színmátrixa (title_picture.h)
//              – a game_state régió, az indítókód régiója (startup_code) és a modul régiói (death, victory, title), lásd a
//                #pragma region sorokat
// $C000-$C3FF  képernyőmemória (VIC 3. bank)
// $C400-$C7FF  pufferek; a fejlesztői buildben és a tesztprogramokban induláskor előbb a szövegek betöltésének puffere
//              – a buffers régió, lásd a #pragma region sort
// $C800-$CFFF  saját karakterkészlet
// $D000-$DFFF  I/O, alatta szövegek
//              – a texts régió, lásd a #pragma region sort
// $E000-$FFF9  KERNAL ROM, alatta a KERNAL alatti kód és a $D000-$DFFF alá nem fért szövegek
//              – az under_kernal régió, lásd a #pragma region sort
// $FFFA-$FFFF  KERNAL ROM, alatta NMI-, RESET- és IRQ vektorok

// a játékállapot-blokk a fő régió fölött, a $C000 alatt; a címe a méretéből adódik, így a fő régió annyival rövidebb, amennyivel
// a blokk nő
#define GAME_STATE_REGION_END  0xc000
#define GAME_STATE_ADDRESS     (GAME_STATE_REGION_END - sizeof(struct GameState))

// a low_memory régió (low_memory.h) a kiadásban az Exomizer táblája mögött kezdődik: a kibontás végig használja a táblát, és a
// tömörített adatot a kibontott rész elé, ennyivel lejjebb másolja (a build.bat ellenőrzi, hogy a táblába nem lóg bele); a
// programfájl BASIC-sora előtt ér véget (a $0800 a BASIC-program előtti nulla); a KERNAL képernyőjét ($0400-$07E7) a játék nem
// használja, és a KERNAL sem ír rá, mert a játék a képernyőre a KERNAL-on át nem ír; a fordító kimenetében külön fájl (az 5-ös
// overlay), a neve a régió neve; a build.bat a programmal együtt az önkibontó fájlba teszi
#ifndef DEVMODE
    #define DECRUNCH_TABLE_ADDRESS   0x0334         // az Exomizer alapértéke (i_table_addr)
    #define DECRUNCH_TABLE_SIZE      156
    #define DECRUNCH_SAFETY_OFFSET   2              // az Exomizer kiírása szerint („the safety offset is 2”)
    #define BASIC_PROGRAM_START      0x0801

    #define LOW_MEMORY_REGION_START  (DECRUNCH_TABLE_ADDRESS + DECRUNCH_TABLE_SIZE + DECRUNCH_SAFETY_OFFSET)
    #define LOW_MEMORY_REGION_END    (BASIC_PROGRAM_START - 1)

    #pragma region(low_memory, LOW_MEMORY_REGION_START, LOW_MEMORY_REGION_END, , 5, {low_memory_code, low_memory_data, low_memory_bss})
    #pragma overlay(low_memory, 5)
#endif

#pragma region(main, 0x0880, GAME_STATE_ADDRESS, , , {code, data, bss, heap, stack})
#pragma heapsize(0)

// kezdőérték nélküli (bss) szakasz (state.h): a lemezre nem kerül, és induláskor nem nullázódik (prepare_new_game)
#pragma region(game_state, GAME_STATE_ADDRESS, GAME_STATE_REGION_END, , , {game_state})

// az indítókód (startup_code.h) a játékállapot-blokk helyén: a programfájl ezzel ér véget, így a fő régió és a blokk közti rész is
// a fájlba kerül; amíg a fő régió nem telt be, a szabad része is (nullákként)
#pragma region(startup_code, GAME_STATE_ADDRESS, GAME_STATE_REGION_END, , , {startup_code})

// a képernyőmodul fájljai (screen_module.h) a játékállapot-blokk helyén, a lemezen külön fájlként (a 2-es overlaytól); a nevük a
// régió neve; a load_screen_module tölti be őket; a fordító hibát ad, ha egy fájl nem fér el a régiójában
#pragma region(death, GAME_STATE_ADDRESS, GAME_STATE_REGION_END, , 2, {death_code, death_data, death_bss})
#pragma overlay(death, 2)
// a victory csak a térképrétegek helyére, így az előttük lévő részt (a csomag, a tárgyak ismerete, az arany) még olvashatja
#pragma region(victory, GAME_STATE_ADDRESS + offsetof(struct GameState, map_characters), GAME_STATE_REGION_END, , 3, {victory_code, victory_data, victory_bss})
#pragma overlay(victory, 3)
// a title is csak a térképrétegek helyére, mert az előttük lévő részt az új játékhoz kitölti (prepare_new_game), és azokat csak az
// első szint generálása írja felül; a címképernyő képe (title_picture.h) a térképrétegek elejére is átér, ezért a title a kép mögött
// kezdődik, ha az a térképrétegek eleje után ér véget, és a kép színmátrixa előtt ér véget
#define MAP_LAYERS_ADDRESS  (GAME_STATE_ADDRESS + offsetof(struct GameState, map_characters))
#define TITLE_REGION_START  (MAP_LAYERS_ADDRESS > TITLE_PICTURE_END ? MAP_LAYERS_ADDRESS : TITLE_PICTURE_END)
#pragma region(title, TITLE_REGION_START, TITLE_PICTURE_MATRIX_ADDRESS, , 4, {title_code, title_data, title_bss})
#pragma overlay(title, 4)

// a címképernyő képe a játékállapot-blokkba kerül, nem a fő régióba (a 0. sora, amelyet a színmátrix takar, a fő régió végére esik)
static_assert(TITLE_PICTURE_START >= GAME_STATE_ADDRESS, "a címképernyő képe a fő régióba lóg");

// kezdőérték nélküli (bss) szakasz, amelynek elejét a fejlesztői buildben és a tesztprogramokban induláskor a szövegek betöltése is
// használja (TEXT_LOAD_BUFFER), és utána a szövegfájl utolsó darabja marad benne: csak olyan puffer kerülhet ide, amely a betöltés
// közben nem kell, és amelybe olvasás előtt mindig írás történik
#pragma section(buffers, 0, , , bss)
#pragma region(buffers, 0xc400, 0xc800, , , {buffers})

// a texts szakasz (texts.c) és a code_under_kernal szakasz (code_under_kernal.h) a fordító kimenetében egy külön fájl (az 1-es
// overlay), a neve az overlay neve; a kiadási buildben a build.bat a programmal együtt egy önkibontó fájlba teszi, amely a kibontáskor
// a helyére írja; a fejlesztői buildben és a tesztprogramokban külön fájl a lemezen, és induláskor a load_texts tölti be; a kód csak
// $E000-tól futhat, mert alatta $01 = $35 mellett az I/O látszik, ezért a texts régió csak a $D000-$DFFF, és ami szöveg oda nem fér,
// az az under_kernal régióba kerül, a kód elé, mögé vagy közé
#define UNDER_KERNAL_REGION_START  0xe000
#define UNDER_KERNAL_REGION_END    0xfffa
#pragma region(texts, 0xd000, UNDER_KERNAL_REGION_START, , 1, {texts})
#pragma region(under_kernal, UNDER_KERNAL_REGION_START, UNDER_KERNAL_REGION_END, , 1, {code_under_kernal, texts})
#pragma overlay(texts, 1)

#ifdef DEVMODE
    extern void texts_section_start, texts_section_end;

    #define TEXTS_FILE_NAME       "TEXTS"               // a régió neve, PETSCII-ben nagybetűvel
    #define TEXT_LOAD_BUFFER      ((char *)0xc400)      // a buffers régió eleje
    #define TEXT_LOAD_CHUNK_SIZE  256

    #if TEXT_LOAD_CHUNK_SIZE > 0x400
        #error "a szövegek betöltésének puffere nem fér el a $C400-$C7FF területen"
    #endif
#endif

// a main régió végén: a függvények rögzített helyű keretei, alattuk a dinamikus verem; a .map fájl STACK sora a megmaradt dinamikus
// verem, a keretek a sor vége (StackEnd) és a régió vége között vannak, 2026-11-28-án mérve a dev buildben 474, a játékban 360 bájt;
// a build.bat figyelmeztet, ha a dinamikus veremből kevesebb marad a legnagyobb igénynél; a fejlesztői buildben (és a
// tesztprogramokban) a keretek nagyobbak (a fejlesztői build egésze méretre fordul), 2026-12-03-án a sárkánytűz hívási láncával
// (szörnyek köre, láng, találat, halál, üzenet) 556 bájt; a játékban 2026-12-16-án a keretek 438 bájtot foglalnak, a dinamikus
// verem igénye legfeljebb 6 bájt (build.bat, STACK_NEED), így 480 bájtos veremmel 40 bájt használható
#ifdef DEVMODE
    #pragma stacksize(576)
#else
    #pragma stacksize(480)
#endif

#define IRQ_VECTOR            (*(void **)0x0314)
#define NMI_VECTOR            (*(void **)0x0318)
#define RAM_NMI_VECTOR        (*(void **)0xfffa)            // a KERNAL ROM alatt: kilapozott ROM mellett ezt használja a processzor
#define RAM_IRQ_VECTOR        (*(void **)0xfffe)            // a KERNAL ROM alatt: kilapozott ROM mellett ezt használja a processzor
#define JIFFY_CLOCK_ADDRESS   0x00a0                        // 3 bájt, a legnagyobb helyiértékkel kezdve
#define JIFFY_CLOCK           ((volatile uint8_t *)JIFFY_CLOCK_ADDRESS)
#define STOP_KEY_FLAG         (*(volatile uint8_t *)0x0091) // a KERNAL STOP-jelzője: az UDTIM írná, nélküle a kezdőértéke marad
#define STOP_KEY_RELEASED     0xff
#define VIC_RASTER_INTERRUPT  0x01

// a processzor $01 portja: a ROM-ok és az I/O be- és kilapozása; a __memmap jelzi a fordítónak, hogy az írása
// a memóriatérképet változtatja (mint az Oscar64 mmap_set-jében)
#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)

volatile uint8_t frame_count;

// ide mutat a $0314, amelyen át a KERNAL hívja, miután elmentette az A, X és Y regisztert (belapozott KERNAL, lemezművelet közben);
// kilapozott KERNAL mellett a raster_interrupt_entry_without_kernal ugrik ide; lépteti a képkocka-számlálót, lefuttatja a
// billentyűkezelést, nyugtázza a VIC-et, lépteti a jiffy órát, majd visszaállítja a regisztereket (mint a KERNAL $EA81-e)
__asm raster_interrupt_handler
{
    inc frame_count
    jsr key_irq
    lda #$ff
    sta $d019

    inc JIFFY_CLOCK_ADDRESS + 2
    bne jiffy_clock_stepped
    inc JIFFY_CLOCK_ADDRESS + 1
    bne jiffy_clock_stepped
    inc JIFFY_CLOCK_ADDRESS
jiffy_clock_stepped:

    pla
    tay
    pla
    tax
    pla
    rti
}

// ide mutat a RAM-beli $FFFE, amelyen át kilapozott KERNAL mellett a processzor közvetlenül hív: elmenti az A, X és Y regisztert,
// mint a KERNAL, és a közös kezelőben folytatja
__asm raster_interrupt_entry_without_kernal
{
    pha
    txa
    pha
    tya
    pha
    jmp raster_interrupt_handler
}

// ide mutat a $0318, kilapozott ROM mellett a RAM-beli $FFFA: a RESTORE (NMI) nem csinál semmit
__asm restore_key_handler
{
    rti
}

#pragma code(startup_code)

// a szövegek betöltése csak a fejlesztői buildben és a tesztprogramokban, a kiadásban a szövegek a programmal együtt bomlanak ki
#ifdef DEVMODE

// mint a memcpy, a ROM-ok és az I/O alá is; a php és a plp miatt tiltott megszakítás mellett hívva sem engedélyezi
static void copy_to_memory_under_roms(char *destination, const char *source, uint16_t count)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    for (uint16_t position = 0; position < count; position++) {
        destination[position] = source[position];
    }

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
}

// a fájl a betöltési címmel kezdődik, utána a texts és a code_under_kernal szakasz, a köztük lévő hézaggal együtt, a legkisebb
// címtől a legnagyobbig; a szövegek a kód elé, mögé vagy közé is kerülhetnek; a kódszakasz határait a fordító nem adja meg
// (README, Oscar64-hibák, 16.), ezért a fájl végéig olvas, legfeljebb a régió végéig; a LOAD a $D000-$DFFF alá nem írhat, mert ott
// az I/O látszik, ezért darabonként a pufferbe olvas, és onnan másol a helyére; igaz, ha a fájl jó címen kezdődött, a szövegeket
// mind tartalmazta, belefért a régióba, és hiba nélkül beolvasódott
static bool load_texts(void)
{
    char *texts_start = (char *)&texts_section_start;
    char *texts_end = (char *)&texts_section_end;
    bool is_loaded = false;

    if (open_program_file_for_reading(TEXTS_FILE_NAME, get_game_device())) {
        uint16_t load_address = 0;
        if (read_file((char *)&load_address, sizeof(load_address)) == sizeof(load_address)) {
            // szöveg nélkül a fájl a KERNAL alatti kóddal kezdődik; ha az sincs, a fordító betöltési cím nélküli, nullákkal kezdődő
            // fájlt ír a lemezre (README, Oscar64-hibák, 13.), és nincs mit betölteni
            // a fordító két külön szimbólum címét eleve különbözőnek veszi, az == ezért mindig hamis lenne; a különbségüket viszont
            // futáskor számolja
            uint16_t texts_size = texts_end - texts_start;
            bool is_start_valid = load_address == (uint16_t)texts_start;
            if (texts_size == 0) {
                is_loaded = load_address == 0;
                is_start_valid = load_address >= UNDER_KERNAL_REGION_START && load_address < UNDER_KERNAL_REGION_END;
            }
            if (is_start_valid) {
                char *destination = (char *)load_address;
                uint16_t remaining = (char *)UNDER_KERNAL_REGION_END - destination;
                while (remaining > 0) {
                    uint16_t chunk_size = remaining < TEXT_LOAD_CHUNK_SIZE ? remaining : TEXT_LOAD_CHUNK_SIZE;
                    uint16_t count = read_file(TEXT_LOAD_BUFFER, chunk_size);
                    copy_to_memory_under_roms(destination, TEXT_LOAD_BUFFER, count);
                    destination += count;
                    remaining -= count;
                    if (count < chunk_size) break;
                }
                is_loaded = destination >= texts_end && is_file_end_reached();
            }
        }
        close_program_file();
    }
    return is_loaded;
}

#endif

#pragma code(code)

void show_disk_status(uint8_t row, const char *text)
{
    set_screen_cursor(0, row);
    put_text(text);
    clear_to_row_end();
}

// a betöltések állapotjelzése; a következő képernyő váltja fel
static void show_loading_status(void)
{
    show_disk_status(DISK_STATUS_BOTTOM_ROW, "loading...");
}

// a hiányzó lemez jelzése a betöltés állapotjelzésének helyén; szóközre tér vissza
static void ask_for_game_disk(void)
{
    show_disk_status(DISK_STATUS_BOTTOM_ROW, "insert the game disk and press space");
    while (wait_for_key() != ' ') {}
}

// a fájl a betöltési címmel kezdődik, ez a régiója eleje, a játékállapot-blokkban; a fájl a blokk végéig tarthat; a régió a fő
// régióban van, ezért a KERNAL közvetlenül a helyére olvassa; igaz, ha a fájl a blokkon belül kezdődött, belefért, és hiba nélkül
// véget ért
static bool load_screen_module_file(const char *file_name)
{
    bool is_loaded = false;

    if (open_program_file_for_reading(file_name, get_game_device())) {
        uint16_t load_address = 0;
        if (read_file((char *)&load_address, sizeof(load_address)) == sizeof(load_address) &&
            load_address >= GAME_STATE_ADDRESS && load_address < GAME_STATE_REGION_END) {
            read_file((char *)load_address, GAME_STATE_REGION_END - load_address);
            is_loaded = is_file_end_reached();
        }
        close_program_file();
    }
    return is_loaded;
}

void load_screen_module(const char *file_name)
{
    show_loading_status();
    while (!load_screen_module_file(file_name)) {
        ask_for_game_disk();
        show_loading_status();
    }
}

#pragma code(startup_code)
#pragma data(startup_code)

void platform_init(void)
{
    __asm { sei }

    key_init();

    cia1.icr = 0x7f;                        // CIA1 időzítő-IRQ ki
    (void)(cia1.icr);                       // a függő CIA-IRQ törlése

    // a ROM-ra írás az alatta lévő RAM-ba kerül; a RAM-beli vektorok a KERNAL kilapozása előtt
    IRQ_VECTOR = raster_interrupt_handler;
    RAM_IRQ_VECTOR = raster_interrupt_entry_without_kernal;
    NMI_VECTOR = restore_key_handler;
    RAM_NMI_VECTOR = restore_key_handler;
    STOP_KEY_FLAG = STOP_KEY_RELEASED;      // a lemezrutinok ne lássanak benne STOP-ot
    MEMORY_CONFIGURATION = GAME_MEMORY_CONFIGURATION;

    vic.raster = RASTER_INTERRUPT_ROW;
    vic.ctrl1 &= 0x7f;                      // a sorszám 9. bitje 0
    vic.intr_enable = VIC_RASTER_INTERRUPT;
    vic.intr_ctrl = 0xff;                   // a függő VIC-IRQ törlése

    screen_init();

    __asm { cli }

    remember_game_device();

    // a beállításfájl és a title betöltése alatt is, a címképernyőig (a fejlesztői buildben az indítóképernyőig, a
    // tesztprogramokban a képernyő törléséig)
    show_loading_status();
#ifdef DEVMODE
    // ha a fájl nem olvasható be, vagy csak hiányosan (nincs a lemezen, az egység nem válaszol), szóközre újra
    while (!load_texts()) {
        ask_for_game_disk();
        show_loading_status();
    }
#endif
}

#pragma code(code)
#pragma data(data)

// a seed bájtjai az alsótól: a CIA1 A időzítőjének alsó és felső bájtja, a raszter-sor és a jiffy óra alsó bájtja, mindegyik
// XOR-olva a jiffy óra másik két bájtjával; a 0 nem lehet seed, helyette 1
uint32_t calculate_seed(void)
{
    uint8_t mix = JIFFY_CLOCK[0] ^ JIFFY_CLOCK[1];
    uint16_t timer = cia1.ta;
    uint8_t raster = vic.raster;
    uint8_t jiffy_low = JIFFY_CLOCK[2];

    uint32_t seed = ((uint32_t)(uint8_t)(jiffy_low ^ mix) << 24) | ((uint32_t)(uint8_t)(raster ^ mix) << 16) |
        (uint16_t)(timer ^ ((uint16_t)mix << 8 | mix));
    if (seed == 0) {
        seed = 1;
    }
    return seed;
}

// a jiffy óra a legnagyobb helyiértékkel kezdődik: $A1 a felső, $A2 az alsó bájt; ha olvasás közben átfordul, újra
uint16_t get_frame_count_16(void)
{
    uint8_t high;
    uint8_t low;

    do {
        high = JIFFY_CLOCK[1];
        low = JIFFY_CLOCK[2];
    } while (high != JIFFY_CLOCK[1]);

    return ((uint16_t)high << 8) | low;
}

void wait_for_next_frame(void)
{
    uint8_t start_frame = frame_count;
    while (frame_count == start_frame) {}
}

// a kibontás alatt félretett második tagok, a legutóbb félretett a végén; egy pár mélységenként legfeljebb egyet tesz félre
#pragma bss(buffers)
static uint8_t pending_pair_members[TEXT_PAIR_DEPTH_MAX];
#pragma bss(bss)

// a hívó lapozza ki a ROM-okat; a párkódokat (TEXT_PAIR_FIRST_CODE-tól) a text_pairs két tagjára bontja, a tagot is, ha az is pár;
// a max_length egy pár közepén is vághat
static char *copy_characters(char *destination, const char *text, uint8_t max_length)
{
    uint8_t pending_count = 0;
    uint8_t length = 0;
    while (length < max_length) {
        uint8_t character;
        if (pending_count) {
            character = pending_pair_members[--pending_count];
        } else {
            character = *text++;
            if (!character) break;
        }
        // az első tag felé bontva, a második félre
        while (character >= TEXT_PAIR_FIRST_CODE) {
            uint8_t pair_index = character - TEXT_PAIR_FIRST_CODE;
            pending_pair_members[pending_count++] = text_pairs[pair_index][1];
            character = text_pairs[pair_index][0];
        }
        destination[length++] = character;
    }

    destination[length] = 0;
    return destination + length;
}

// a php és a plp miatt tiltott megszakítás mellett hívva sem engedélyezi
char *copy_text(char *destination, const char *text, uint8_t max_length)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    char *end = copy_characters(destination, text, max_length);

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
    return end;
}

// a mutató kiolvasása és a szöveg másolása egy lapozásban
char *copy_text_from_table(char *destination, const char *const *table, uint8_t index, uint8_t max_length)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    // az elem címe egész számként, nem table[index]: így az Y regiszterbe a páros 2 * index kerül, a tábla címének alsó bájtja helyett,
    // amelyet $xxFF-nél az INY átfordítana (README, Oscar64-hibák, 18.)
    const char *const *entry = (const char *const *)((uint16_t)table + 2 * index);
    char *end = copy_characters(destination, *entry, max_length);

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
    return end;
}

const char *get_text_from_table(const char *const *table, uint8_t index)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    // az elem címe egész számként, nem table[index] (lásd copy_text_from_table)
    const char *const *entry = (const char *const *)((uint16_t)table + 2 * index);
    const char *text = *entry;

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
    return text;
}

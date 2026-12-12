#include "tests.h"

#include <stdbool.h>
#include <string.h>
#include <c64/cia.h>
#include <c64/memmap.h>
#include <c64/vic.h>

#include "../platform/disk.h"
#include "../platform/platform.h"
#include "../texts.h"

#define COPY_TEST_BUFFER_SIZE               16
#define PROCESSOR_STATUS_INTERRUPT_DISABLE  0x04    // az állapotregiszter I bitje

#define MEMORY_CONFIGURATION  (*(volatile __memmap uint8_t *)0x01)
#define KERNAL_NMI_VECTOR     (*(void **)0x0318)
#define RAM_NMI_VECTOR        ((void * volatile *)0xfffa)
#define RAM_IRQ_VECTOR        ((void * volatile *)0xfffe)

#define CIA_INTERRUPT_TIMER_A     0x01
#define CIA_INTERRUPT_ENABLE      0x80  // az icr írásakor a megadott forrásokat engedélyezi, enélkül tiltja
#define CIA_INTERRUPT_ALL         0x7f
#define CIA_TIMER_START_ONE_SHOT  0x19  // indítás, egyszeri lefutás, a kezdőérték betöltése
#define CIA_TIMER_RUNNING         0x01  // a cra bitje: a számláló fut

#define JIFFY_CLOCK            ((volatile uint8_t *)0x00a0)  // 3 bájt, a legnagyobb helyiértékkel kezdve
#define JIFFY_CLOCK_SIZE       3
#define SEED_TEST_JIFFY_HIGH   0x12
#define SEED_TEST_JIFFY_MIDDLE 0x34
#define SEED_TEST_JIFFY_LOW    0x56

#define NMI_TEST_TEXT_LENGTH   120      // a másolása kb. 2500 ciklus (karakterenként kb. 21)
#define NMI_TEST_TIMER_CYCLES  500      // ennyi ciklus után kér NMI-t a CIA2 időzítője: a másolás közben

#define PAGE_END_TABLE_SIZE    2                        // elem
#define PAGE_END_BUFFER_SIZE   (256 + PAGE_END_TABLE_SIZE * sizeof(const char *))  // a lap végére igazított tábla biztosan elfér

#define PAIR_TEST_TEXT         text_no_room_for_names   // a leghosszabb játékszöveg (68 betű)
#define PAIR_TEST_BUFFER_SIZE  80

#define MISSING_FILE_NAME      "NO SUCH FILE"           // PETSCII; ilyen fájl nincs a lemezen

#define DISK_TEST_FILE_NAME    "Disk Test"              // ASCII, kis- és nagybetűvel; a lemezen PETSCII-ben: disk_test_petscii_name
#define DISK_TEST_DATA_SIZE    300                      // egy blokknál (254 bájt) hosszabb
#define DIRECTORY_FILE_NAME    "$"                      // a könyvtár, PRG fájlként olvasva
#define ABSENT_DEVICE          9                        // a VICE alapbeállításában (-default) itt nincs lemezegység
#define OPEN_FILE_COUNT        (*(volatile uint8_t *)0x0098)    // a KERNAL nyitott fájljainak száma
#define STOP_KEY_FLAG          (*(volatile uint8_t *)0x0091)
#define STOP_KEY_RELEASED      0xff
#define HELD_REGISTER_A        0x5a                     // a raszter-IRQ alatt megtartandó értékek
#define HELD_REGISTER_Y        0xc3

// a KERNAL nélküli IRQ-belépés eleje: az A, X és Y mentése (PHA, TXA, PHA, TYA, PHA)
static const uint8_t register_saving_entry[] = { 0x48, 0x8a, 0x48, 0x98, 0x48 };

static volatile uint8_t processor_status;

static void read_processor_status(void)
{
    __asm {
        php
        pla
        sta processor_status
    }
}

// a buffer a várt szöveg, és az end a lezáró nullájára mutat
static bool is_copied(const char *buffer, const char *end, const char *expected)
{
    return strcmp(buffer, expected) == 0 && end == buffer + strlen(expected);
}

static volatile uint8_t page_end_index;            // a lap végén kezdődő tábla indexe

// a table másolata a buffer-ben, egy lap utolsó bájtjától ($xxFF): a 0. elem két bájtja két lapra esik
static const char *const *place_table_at_page_end(uint8_t *buffer, const char *const *table)
{
    uint8_t *start = buffer + (uint8_t)(0xff - (uint8_t)(uint16_t)buffer);
    memcpy(start, table, PAGE_END_TABLE_SIZE * sizeof(const char *));
    return (const char *const *)start;
}

int test_copy_text(uint16_t i)
{
    static const char text[] = "hello";
    static const char *const table[PAGE_END_TABLE_SIZE] = { "alpha", text };
    static uint8_t page_end_buffer[PAGE_END_BUFFER_SIZE];
    char buffer[COPY_TEST_BUFFER_SIZE];
    uint8_t memory_configuration = MEMORY_CONFIGURATION;

    // a megszakítás tiltása a hívás után ugyanaz, mint előtte
    __asm { sei }
    copy_text(buffer, text, sizeof(buffer) - 1);
    read_processor_status();
    bool is_disabled_kept = (processor_status & PROCESSOR_STATUS_INTERRUPT_DISABLE) != 0;
    __asm { cli }
    copy_text(buffer, text, sizeof(buffer) - 1);
    read_processor_status();
    bool is_enabled_kept = (processor_status & PROCESSOR_STATUS_INTERRUPT_DISABLE) == 0;

    // a max_length után a lezáró nulla, mögötte a buffer érintetlen
    memset(buffer, 'x', sizeof(buffer));
    bool is_shortened = is_copied(buffer, copy_text(buffer, text, 3), "hel") && buffer[4] == 'x';

    // a lap végén kezdődő táblából is a teljes mutató (a felső bájtja a következő lapról); az index volatile változóból, mert ha a
    // fordító minden hívásnál ismeri a tartományát, más kódot fordít, és a hiba nem jön elő
    const char *const *page_end_table = place_table_at_page_end(page_end_buffer, table);
    page_end_index = 0;
    bool is_page_end_table_read = ((uint16_t)page_end_table & 0xff) == 0xff;
    is_page_end_table_read = get_text_from_table(page_end_table, page_end_index) == table[0] && is_page_end_table_read;
    is_page_end_table_read = is_copied(buffer, copy_text_from_table(buffer, page_end_table, page_end_index, sizeof(buffer) - 1), "alpha") && is_page_end_table_read;
    page_end_index = 1;
    is_page_end_table_read = get_text_from_table(page_end_table, page_end_index) == text && is_page_end_table_read;

    return
        is_disabled_kept &&
        is_enabled_kept &&
        is_shortened &&
        is_page_end_table_read &&
        is_copied(buffer, copy_text(buffer, text, sizeof(buffer) - 1), "hello") &&
        is_copied(buffer, copy_text(buffer, text, 5), "hello") &&
        is_copied(buffer, copy_text(buffer, text, 0), "") &&
        is_copied(buffer, copy_text(buffer, "", sizeof(buffer) - 1), "") &&
        is_copied(buffer, copy_text_from_table(buffer, table, 0, sizeof(buffer) - 1), "alpha") &&
        is_copied(buffer, copy_text_from_table(buffer, table, 1, 2), "he") &&
        get_text_from_table(table, 1) == text &&
        // a játék szövegei és táblái is
        is_copied(buffer, copy_text(buffer, text_you, sizeof(buffer) - 1), "you") &&
        is_copied(buffer, copy_text_from_table(buffer, text_monster_names, 'Z' - 'A', sizeof(buffer) - 1), "zombie") &&
        is_copied(buffer, copy_text(buffer, get_text_from_table(text_monster_names, 'Y' - 'A'), sizeof(buffer) - 1), "yeti") &&
        // a $01 visszaáll
        MEMORY_CONFIGURATION == memory_configuration;
}

// van-e a szövegben olyan párkód (TEXT_PAIR_FIRST_CODE-tól), amelynek egyik tagja is pár; a ROM-ok alól is olvas, mint a copy_text
static bool has_nested_pair_code(const char *text)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    bool has_code = false;
    while (*text) {
        uint8_t character = *text;
        if (character >= TEXT_PAIR_FIRST_CODE) {
            const char *pair = text_pairs[character - TEXT_PAIR_FIRST_CODE];
            if ((uint8_t)pair[0] >= TEXT_PAIR_FIRST_CODE || (uint8_t)pair[1] >= TEXT_PAIR_FIRST_CODE) {
                has_code = true;
            }
        }
        text++;
    }

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
    return has_code;
}

// a párok helyét nem kell tudni: minden hosszal kimásolva a teljes másolat elejét kell kapni, így a vágás egy pár közepére is esik,
// az egymásba ágyazott párokéra is
int test_copy_text_pairs(uint16_t i)
{
    static char full_text[PAIR_TEST_BUFFER_SIZE];
    static char part_text[PAIR_TEST_BUFFER_SIZE];

    if (!has_nested_pair_code(PAIR_TEST_TEXT)) return false;

    // ha a szöveg nem fért el a pufferben, a teszt nem a teljes szöveget nézné
    uint8_t full_length = copy_text(full_text, PAIR_TEST_TEXT, PAIR_TEST_BUFFER_SIZE - 1) - full_text;
    if (full_length == 0 || full_length == PAIR_TEST_BUFFER_SIZE - 1) return false;
    for (uint8_t position = 0; position < full_length; position++) {
        if ((uint8_t)full_text[position] >= TEXT_PAIR_FIRST_CODE) return false;
    }

    for (uint8_t length = 0; length <= full_length; length++) {
        memset(part_text, 'x', sizeof(part_text));
        char *end = copy_text(part_text, PAIR_TEST_TEXT, length);
        if (end != part_text + length || *end != 0 || end[1] != 'x' || memcmp(part_text, full_text, length) != 0) return false;
    }
    return true;
}

// a CIA1 A időzítője megállítva és a jiffy óra rögzítve: a seed alsó két bájtja az időzítő, a felső a jiffy óra alsó bájtja, a
// harmadik a raszter-sor, a hívás előtti és utáni közötti, mind a jiffy óra másik két bájtjával XOR-olva
int test_seed(uint16_t i)
{
    uint8_t jiffy[JIFFY_CLOCK_SIZE];

    __asm { sei }                       // a raszter-IRQ ne léptesse a jiffy órát
    for (uint8_t index = 0; index < JIFFY_CLOCK_SIZE; index++) {
        jiffy[index] = JIFFY_CLOCK[index];
    }
    uint8_t timer_control = cia1.cra;
    cia1.cra = timer_control & ~CIA_TIMER_RUNNING;
    uint16_t timer = cia1.ta;
    JIFFY_CLOCK[0] = SEED_TEST_JIFFY_HIGH;
    JIFFY_CLOCK[1] = SEED_TEST_JIFFY_MIDDLE;
    JIFFY_CLOCK[2] = SEED_TEST_JIFFY_LOW;

    uint8_t raster_before = vic.raster;
    uint32_t seed = calculate_seed();
    uint8_t raster_after = vic.raster;

    cia1.cra = timer_control;
    for (uint8_t index = 0; index < JIFFY_CLOCK_SIZE; index++) {
        JIFFY_CLOCK[index] = jiffy[index];
    }
    __asm { cli }

    uint8_t mix = SEED_TEST_JIFFY_HIGH ^ SEED_TEST_JIFFY_MIDDLE;
    uint8_t raster = (uint8_t)(seed >> 16) ^ mix;
    bool is_timer_mixed = (uint16_t)seed == (timer ^ ((uint16_t)mix << 8 | mix));
    bool is_jiffy_mixed = (uint8_t)(seed >> 24) == (uint8_t)(SEED_TEST_JIFFY_LOW ^ mix);
    bool is_raster_mixed = (uint8_t)(raster - raster_before) <= (uint8_t)(raster_after - raster_before);
    return is_timer_mixed && is_jiffy_mixed && is_raster_mixed;
}

// a KERNAL ROM alatti RAM-ból, a KERNAL lapozásától függetlenül
static void *read_ram_vector(void * volatile *address)
{
    __asm {
        php
        sei
    }
    uint8_t memory_configuration = MEMORY_CONFIGURATION;
    MEMORY_CONFIGURATION = MMAP_RAM;

    void *vector = *address;

    MEMORY_CONFIGURATION = memory_configuration;
    __asm {
        plp
    }
    return vector;
}

static volatile uint8_t frame_before_interrupt;
static volatile uint8_t register_a_after_interrupt;
static volatile uint8_t register_x_after_interrupt;
static volatile uint8_t register_y_after_interrupt;

// az A, X és Y egy raszter-IRQ előtt és után; az X a megszakítás előtti frame_count, a várakozás csak összehasonlít vele
static void hold_registers_across_interrupt(void)
{
    __asm {
        ldx frame_count
        stx frame_before_interrupt
        lda #HELD_REGISTER_A
        ldy #HELD_REGISTER_Y
    wait_for_interrupt:
        cpx frame_count
        beq wait_for_interrupt
        sta register_a_after_interrupt
        stx register_x_after_interrupt
        sty register_y_after_interrupt
    }
}

// a megadott $01 mellett pontosan egy raszter-IRQ: a regiszterek megmaradnak, és a jiffy óra egyet lép
static bool is_interrupt_returning_registers(uint8_t memory_configuration)
{
    uint8_t game_memory_configuration = MEMORY_CONFIGURATION;

    wait_for_next_frame();          // a képkocka elején, így a mérés alatt csak egy IRQ jön
    MEMORY_CONFIGURATION = memory_configuration;
    uint16_t jiffy_before = get_frame_count_16();
    hold_registers_across_interrupt();
    uint16_t jiffy_after = get_frame_count_16();
    MEMORY_CONFIGURATION = game_memory_configuration;

    return
        register_a_after_interrupt == HELD_REGISTER_A &&
        register_x_after_interrupt == frame_before_interrupt &&
        register_y_after_interrupt == HELD_REGISTER_Y &&
        (uint16_t)(jiffy_after - jiffy_before) == 1;
}

// rossz IRQ-vektornál vagy elrontott veremnél a gép elszáll, és a tesztprogram nem ér véget; a RAM-beli vektor ellenőrzése ezt
// előzi meg: a regisztereket mentő belépésre mutat (a kód a fő régióban van, ott a $01-től függetlenül olvasható)
int test_raster_interrupt(uint16_t i)
{
    const uint8_t *entry = read_ram_vector(RAM_IRQ_VECTOR);
    if (memcmp(entry, register_saving_entry, sizeof(register_saving_entry)) != 0) return false;

    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;

    open_program_file_for_reading(MISSING_FILE_NAME, get_game_device());
    close_program_file();
    bool is_kernal_out_after_disk = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;

    return
        is_kernal_out &&
        is_kernal_out_after_disk &&
        STOP_KEY_FLAG == STOP_KEY_RELEASED &&
        is_interrupt_returning_registers(GAME_MEMORY_CONFIGURATION) &&  // a RAM-beli $FFFE-n át
        is_interrupt_returning_registers(MMAP_NO_BASIC);                // a KERNAL-on és a $0314-en át
}

// rossz vektornál a gép elszáll, és a tesztprogram nem ér véget
int test_nmi_during_copy(uint16_t i)
{
    static char text[NMI_TEST_TEXT_LENGTH + 1];
    static char buffer[NMI_TEST_TEXT_LENGTH + 1];

    if (read_ram_vector(RAM_NMI_VECTOR) != KERNAL_NMI_VECTOR) {
        return false;
    }

    memset(text, 'a', NMI_TEST_TEXT_LENGTH);
    text[NMI_TEST_TEXT_LENGTH] = 0;
    uint8_t timer_control = cia2.cra;

    __asm { sei }                       // a raszter-IRQ ne késleltesse a másolás kezdetét
    cia2.icr = CIA_INTERRUPT_ALL;
    (void)(cia2.icr);                   // a függő kérés törlése
    cia2.ta = NMI_TEST_TIMER_CYCLES;
    cia2.icr = CIA_INTERRUPT_ENABLE | CIA_INTERRUPT_TIMER_A;
    cia2.cra = CIA_TIMER_START_ONE_SHOT;
    copy_text(buffer, text, NMI_TEST_TEXT_LENGTH);
    uint8_t interrupts = cia2.icr;      // az olvasás törli a kérést, és az NMI-vonal felenged
    cia2.icr = CIA_INTERRUPT_ALL;
    cia2.cra = timer_control;
    __asm { cli }

    return (interrupts & CIA_INTERRUPT_TIMER_A) && strcmp(buffer, text) == 0;
}

// a DISK_TEST_FILE_NAME a lemezen: a nagybetű $C1-$DA, a kisbetű $41-$5A, utána a könyvtárban a záró idézőjel
static const char disk_test_petscii_name[] = { 0xc4, 'I', 'S', 'K', ' ', 0xd4, 'E', 'S', 'T', '"' };

static uint8_t calculate_disk_test_byte(uint16_t position)
{
    return position * 7 + 3;
}

static bool is_disk_error(const char *expected)
{
    return strcmp(get_disk_error_text(), expected) == 0;
}

// a könyvtár (a fájlnevek idézőjelek között) legfeljebb a buffer hosszáig
static bool is_name_in_directory(char *buffer, uint16_t size, uint8_t device)
{
    uint16_t count = 0;
    if (open_program_file_for_reading(DIRECTORY_FILE_NAME, device)) {
        count = read_file(buffer, size);
    }
    close_program_file();

    for (uint16_t position = 0; position + sizeof(disk_test_petscii_name) < count; position++) {
        if (buffer[position] == '"' && memcmp(buffer + position + 1, disk_test_petscii_name, sizeof(disk_test_petscii_name)) == 0) {
            return true;
        }
    }
    return false;
}

int test_disk_file(uint16_t i)
{
    static char data[DISK_TEST_DATA_SIZE];
    uint8_t device = get_game_device();

    // egy korábbi, félbeszakadt futásból maradt fájl ne zavarjon
    bool is_deleted_before = delete_file(DISK_TEST_FILE_NAME, device) && is_disk_error("");

    bool is_missing = !open_sequential_file_for_reading(DISK_TEST_FILE_NAME, device);
    is_missing = !close_sequential_file() && is_missing && is_file_not_found() && is_disk_error("62, FILE NOT FOUND");

    for (uint16_t position = 0; position < DISK_TEST_DATA_SIZE; position++) {
        data[position] = calculate_disk_test_byte(position);
    }
    bool is_written = open_sequential_file_for_writing(DISK_TEST_FILE_NAME, device);
    write_file(data, DISK_TEST_DATA_SIZE);
    is_written = close_sequential_file() && is_written && is_disk_error("");

    // a meglévő fájl nem íródik felül; hiba után a write_file nem ír
    bool is_existing_kept = !open_sequential_file_for_writing(DISK_TEST_FILE_NAME, device);
    write_file(data, 1);
    is_existing_kept = !close_sequential_file() && is_existing_kept && !is_file_not_found() && is_disk_error("63, FILE EXISTS");

    memset(data, 0, DISK_TEST_DATA_SIZE);
    bool is_read = open_sequential_file_for_reading(DISK_TEST_FILE_NAME, device);
    uint16_t count = read_file(data, DISK_TEST_DATA_SIZE);
    bool is_end_reached = is_file_end_reached();
    is_read = close_sequential_file() && is_read && count == DISK_TEST_DATA_SIZE && is_end_reached;
    for (uint16_t position = 0; position < DISK_TEST_DATA_SIZE; position++) {
        if ((uint8_t)data[position] != calculate_disk_test_byte(position)) {
            is_read = false;
        }
    }

    bool is_listed = is_name_in_directory(data, DISK_TEST_DATA_SIZE, device);

    bool is_deleted = delete_file(DISK_TEST_FILE_NAME, device);
    bool is_gone = !open_sequential_file_for_reading(DISK_TEST_FILE_NAME, device);
    is_gone = !close_sequential_file() && is_gone && is_file_not_found();

    return
        is_deleted_before &&
        is_missing &&
        is_written &&
        is_existing_kept &&
        is_read &&
        is_listed &&
        is_deleted &&
        is_gone &&
        MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
}

static bool write_disk_test_file(uint8_t device)
{
    static const char data[] = "x";
    bool is_written = open_sequential_file_for_writing(DISK_TEST_FILE_NAME, device);
    write_file(data, 1);
    return close_sequential_file() && is_written;
}

static bool is_disk_test_file_missing(uint8_t device)
{
    bool is_missing = !open_sequential_file_for_reading(DISK_TEST_FILE_NAME, device);
    return !close_sequential_file() && is_missing && is_file_not_found();
}

int test_disk_pending_delete(uint16_t i)
{
    uint8_t device = get_game_device();

    // a hiányzó fájl függő törlése sem hiba; közben a hibacsatorna nyitva, a KERNAL kilapozva
    start_deleting_file(DISK_TEST_FILE_NAME, device);
    bool is_pending = OPEN_FILE_COUNT == 1 && MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    bool is_missing_deleted = finish_deleting_file() && is_disk_error("") && OPEN_FILE_COUNT == 0;

    bool is_deleted = write_disk_test_file(device);
    start_deleting_file(DISK_TEST_FILE_NAME, device);
    is_deleted = finish_deleting_file() && is_deleted && is_disk_error("") && is_disk_test_file_missing(device);

    // a befejezetlen törlést a következő megnyitás előbb befejezi: a fájl már nincs, és a csatornák nem ütköznek
    bool is_completed_by_open = write_disk_test_file(device);
    start_deleting_file(DISK_TEST_FILE_NAME, device);
    is_completed_by_open = is_disk_test_file_missing(device) && is_completed_by_open && is_disk_error("62, FILE NOT FOUND") &&
        OPEN_FILE_COUNT == 0;

    return
        is_pending &&
        is_missing_deleted &&
        is_deleted &&
        is_completed_by_open &&
        MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
}

int test_disk_device_not_present(uint16_t i)
{
    static const char data[] = "x";
    uint8_t game_device = get_game_device();

    bool is_write_refused = !open_sequential_file_for_writing(DISK_TEST_FILE_NAME, ABSENT_DEVICE);
    write_file(data, 1);
    is_write_refused = !close_sequential_file() && is_write_refused && is_disk_error("device not present");

    bool is_read_refused = !open_sequential_file_for_reading(DISK_TEST_FILE_NAME, ABSENT_DEVICE);
    is_read_refused = !close_sequential_file() && is_read_refused && !is_file_not_found() && is_disk_error("device not present");

    bool is_delete_refused = !delete_file(DISK_TEST_FILE_NAME, ABSENT_DEVICE) && is_disk_error("device not present");

    // a függő törlés sem marad nyitva
    start_deleting_file(DISK_TEST_FILE_NAME, ABSENT_DEVICE);
    is_delete_refused = OPEN_FILE_COUNT == 0 && !finish_deleting_file() && is_delete_refused && is_disk_error("device not present");

    bool is_kernal_out = MEMORY_CONFIGURATION == GAME_MEMORY_CONFIGURATION;
    bool is_game_device_kept = get_game_device() == game_device;   // a KERNAL legutóbbi egysége közben a hiányzó lett
    uint8_t frame = frame_count;
    wait_for_next_frame();

    return
        is_write_refused &&
        is_read_refused &&
        is_delete_refused &&
        is_kernal_out &&
        is_game_device_kept &&
        frame_count != frame;
}

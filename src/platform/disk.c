#include "disk.h"

#include <assert.h>
#include <stddef.h>
#include <c64/kernalio.h>
#include <c64/memmap.h>

#include "platform.h"
#include "startup_code.h"
#include "../texts.h"

#define CURRENT_DEVICE             (*(volatile uint8_t *)0x00ba)    // a KERNAL legutóbb használt egysége: induláskor az, amelyről a játék betöltődött, utána minden megnyitás átírja
#define DATA_FILE_NUMBER           2                                // a KERNAL fájlszámai
#define COMMAND_FILE_NUMBER        15
#define PROGRAM_READ_CHANNEL       0                                // a 0. csatornán a PRG fájl a betöltési címével együtt olvasható
#define SEQUENTIAL_CHANNEL         2
#define COMMAND_CHANNEL            15                               // a hibacsatorna; a lezárása az egység minden fájlját lezárja
#define DISK_MEMORY_CONFIGURATION  MMAP_NO_BASIC                    // a $01 a megnyitástól a lezárásig: a KERNAL is bent

#define READ_SUFFIX                ",S,R"
#define WRITE_SUFFIX               ",S,W"
#define DELETE_COMMAND             "S0:"
#define FILE_NAME_AFFIX_LENGTH     (sizeof(READ_SUFFIX) - 1)        // a leghosszabb elő- vagy utótag

static_assert(sizeof(WRITE_SUFFIX) <= sizeof(READ_SUFFIX) && sizeof(DELETE_COMMAND) <= sizeof(READ_SUFFIX),
    "a fájlnév puffere a leghosszabb elő- vagy utótaghoz méretezett");

#define LAST_SUCCESS_STATUS        19                               // a hibacsatorna 00-19 kódja nem hiba
#define FILE_NOT_FOUND_STATUS      62
#define DEVICE_NOT_PRESENT_STATUS  0xff                             // nem az egység kódja: a KERNAL jelzése
#define STATUS_TEXT_SIZE           41                               // a hibacsatorna sora (kód,szöveg,sáv,szektor) és a lezáró nulla
#define STATUS_END_CHARACTER       13

static uint8_t game_device;     // remember_game_device tölti
static uint8_t disk_status;     // a megnyitás vagy a törlés óta az első hiba kódja; 0, ha nem volt hiba
static bool is_delete_pending;  // a törlés parancsa elment, a hibacsatorna nyitva: a meghajtó még dolgozhat rajta

// a buffers szakaszban ($C400-$C7FF, platform.c)
#pragma bss(buffers)
static char petscii_file_name[FILE_NAME_AFFIX_LENGTH + MAX_FILE_NAME_LENGTH + 1];
static char disk_error_text[STATUS_TEXT_SIZE];
#pragma bss(bss)

#pragma code(startup_code)

void remember_game_device(void)
{
    uint8_t device = CURRENT_DEVICE;
    game_device = device < FIRST_DISK_DEVICE ? FIRST_DISK_DEVICE : device;
}

#pragma code(code)

uint8_t get_game_device(void)
{
    return game_device;
}

bool open_program_file_for_reading(const char *name, uint8_t device)
{
    mmap_set(DISK_MEMORY_CONFIGURATION);
    krnio_setnam(name);
    return krnio_open(DATA_FILE_NUMBER, device, PROGRAM_READ_CHANNEL);
}

void close_program_file(void)
{
    krnio_close(DATA_FILE_NUMBER);
    mmap_set(GAME_MEMORY_CONFIGURATION);
}

// a petscii_file_name-be a prefix, a name PETSCII-ben (a kisbetű $41-$5A, a nagybetű $C1-$DA, a többi jel változatlan), és a suffix
static void prepare_file_name(const char *prefix, const char *name, const char *suffix)
{
    char *destination = petscii_file_name;
    while (*prefix) {
        *destination++ = *prefix++;
    }
    while (*name) {
        char character = *name++;
        if (character >= 'a' && character <= 'z') {
            character -= 'a' - 'A';
        } else if (character >= 'A' && character <= 'Z') {
            character += 0x80;
        }
        *destination++ = character;
    }
    while (*suffix) {
        *destination++ = *suffix++;
    }
    *destination = 0;
}

static void complete_pending_delete(void);

static void start_disk_operation(void)
{
    complete_pending_delete();
    disk_status = 0;
    disk_error_text[0] = 0;
    mmap_set(DISK_MEMORY_CONFIGURATION);
}

static void record_device_not_present(void)
{
    disk_status = DEVICE_NOT_PRESENT_STATUS;
    copy_text(disk_error_text, text_device_not_present, STATUS_TEXT_SIZE - 1);
}

// a hibacsatorna sora; hibánál a kód és a szöveg a disk_error_text-be, a sáv és a szektor nélkül; ha a művelet elején már volt
// hiba, az marad
static void read_disk_status(void)
{
    if (disk_status != 0) return;

    // a krnio_gets a csatorna előző sorának végéről nem olvasna tovább
    krnio_pstatus[COMMAND_FILE_NUMBER] = KRNIO_OK;
    if (krnio_gets(COMMAND_FILE_NUMBER, disk_error_text, STATUS_TEXT_SIZE) < 2) {
        record_device_not_present();
        return;
    }

    uint8_t status = (disk_error_text[0] - '0') * 10 + (disk_error_text[1] - '0');
    if (status <= LAST_SUCCESS_STATUS) {
        disk_error_text[0] = 0;
        return;
    }
    disk_status = status;

    uint8_t position = 0;
    uint8_t comma_count = 0;
    while (disk_error_text[position] != 0 && disk_error_text[position] != STATUS_END_CHARACTER) {
        if (disk_error_text[position] == ',') {
            comma_count++;
            if (comma_count == 2) break;
        }
        position++;
    }
    disk_error_text[position] = 0;
}

static bool open_sequential_file(const char *name, uint8_t device, const char *suffix)
{
    prepare_file_name("", name, suffix);
    start_disk_operation();

    // a hibacsatorna név nélkül: ekkor a KERNAL nem szól az egységnek, így ez nem hiúsulhat meg
    krnio_setnam(NULL);
    krnio_open(COMMAND_FILE_NUMBER, device, COMMAND_CHANNEL);

    // a KERNAL soros egységnél csak akkor nem nyit meg egy fájlt, ha az egység nem válaszol: a fájlszámok rögzítettek, és minden
    // megnyitást lezárás követ
    krnio_setnam(petscii_file_name);
    if (krnio_open(DATA_FILE_NUMBER, device, SEQUENTIAL_CHANNEL)) {
        read_disk_status();
    } else {
        record_device_not_present();
    }
    return disk_status == 0;
}

bool open_sequential_file_for_reading(const char *name, uint8_t device)
{
    return open_sequential_file(name, device, READ_SUFFIX);
}

bool open_sequential_file_for_writing(const char *name, uint8_t device)
{
    return open_sequential_file(name, device, WRITE_SUFFIX);
}

// hiba után nem ír; a kimenet kiválasztása, mint a megnyitás, csak akkor hiúsul meg, ha az egység nem válaszol
void write_file(const char *data, uint16_t size)
{
    if (disk_status != 0) return;

    if (krnio_write(DATA_FILE_NUMBER, data, size) < 0) {
        record_device_not_present();
    }
}

// a hibacsatorna csak az adatfájl után zárható le; az írás hibája (pl. a megtelt lemez) a lezárás után is kiolvasható
bool close_sequential_file(void)
{
    krnio_close(DATA_FILE_NUMBER);
    read_disk_status();
    krnio_close(COMMAND_FILE_NUMBER);
    mmap_set(GAME_MEMORY_CONFIGURATION);
    return disk_status == 0;
}

uint16_t read_file(char *buffer, uint16_t size)
{
    int count = krnio_read(DATA_FILE_NUMBER, buffer, size);
    return count < 0 ? 0 : count;
}

bool is_file_end_reached(void)
{
    return krnio_pstatus[DATA_FILE_NUMBER] == KRNIO_EOF;
}

// a parancs a hibacsatorna neve: a megnyitás csak elküldi, a meghajtó utána dolgozik rajta; a csatorna kiolvasása, de a lezárása
// is megvárja, ezért a csatorna nyitva marad, amíg a finish_deleting_file vagy a következő SEQ-művelet le nem zárja
void start_deleting_file(const char *name, uint8_t device)
{
    prepare_file_name(DELETE_COMMAND, name, "");
    start_disk_operation();

    krnio_setnam(petscii_file_name);
    if (krnio_open(COMMAND_FILE_NUMBER, device, COMMAND_CHANNEL)) {
        is_delete_pending = true;
    } else {
        record_device_not_present();
        krnio_close(COMMAND_FILE_NUMBER);
    }
    mmap_set(GAME_MEMORY_CONFIGURATION);
}

// a hiányzó fájl törlése sem hiba (01, FILES SCRATCHED)
static void complete_pending_delete(void)
{
    if (!is_delete_pending) return;

    is_delete_pending = false;
    mmap_set(DISK_MEMORY_CONFIGURATION);
    read_disk_status();
    krnio_close(COMMAND_FILE_NUMBER);
    mmap_set(GAME_MEMORY_CONFIGURATION);
}

bool finish_deleting_file(void)
{
    complete_pending_delete();
    return disk_status == 0;
}

bool delete_file(const char *name, uint8_t device)
{
    start_deleting_file(name, device);
    return finish_deleting_file();
}

const char *get_disk_error_text(void)
{
    return disk_error_text;
}

bool is_file_not_found(void)
{
    return disk_status == FILE_NOT_FOUND_STATUS;
}

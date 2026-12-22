#include "title_picture.h"

#include <c64/cia.h>
#include <c64/vic.h>

#include "platform/platform.h"

#pragma code(title_code)
#pragma data(title_data)
#pragma bss(title_bss)

#define COLOR_RAM           ((volatile uint8_t *)0xd800)
#define KERNAL_IRQ_VECTOR   (*(void **)0x0314)      // belapozott KERNAL mellett a KERNAL ezen át hív (platform.c)
#define RAM_IRQ_VECTOR      (*(void **)0xfffe)      // kilapozott KERNAL mellett a processzor ezen át hív (platform.c)

// a 25 soros képernyő raszter-sorai: a 0. karaktersor első képpontsora, és a karaktersorok alatti keret első sora
#define FIRST_DISPLAY_LINE  51
#define LOWER_BORDER_LINE   (FIRST_DISPLAY_LINE + SCREEN_HEIGHT * 8)

// a kép utolsó képpontsora: ebben vált a VIC a szöveges képernyőre; a sor üres (pack_title_picture.py), és a szöveges módban a
// színmemória ott fekete, így a váltás a sor közepén sem látszik; a következő sorban a VIC már a szöveges képernyő karaktereit olvassa
#define PICTURE_LAST_LINE   (FIRST_DISPLAY_LINE + TITLE_PICTURE_END_ROW * 8 - 1)
// a megszakítás egy sorral korábban jön, és a kezelő megvárja a PICTURE_LAST_LINE elejét, mert a belépés ideje változó
#define SPLIT_LINE          (PICTURE_LAST_LINE - 1)

#if LOWER_BORDER_LINE > 255
    #error "a keret sora a raszter-sor 8. bitje nélkül nem adható meg"
#endif

// a $DD00 alsó két bitje a VIC bankjának negáltja; a $D018 felső négy bitje a képernyő (a bitképmódban a színmátrix) 1 KB-os, a 3.
// bitje a bitkép 8 KB-os, az 1-3. bitje a karakterkészlet 2 KB-os helye a bankban
#define VIC_BANK_BITS(address)                     (3 - ((address) >> 14))
#define VIC_MEMORY_POINTERS(screen, glyphs)        ((((screen) & 0x3fff) >> 6) | (((glyphs) & 0x3fff) >> 10))
#define TEXT_BANK_BITS           VIC_BANK_BITS(SCREEN_ADDRESS)
#define TEXT_MEMORY_POINTERS     VIC_MEMORY_POINTERS(SCREEN_ADDRESS, CHARSET_ADDRESS)
#define PICTURE_BANK_BITS        VIC_BANK_BITS(TITLE_PICTURE_BITMAP_ADDRESS)
#define PICTURE_MEMORY_POINTERS  VIC_MEMORY_POINTERS(TITLE_PICTURE_MATRIX_ADDRESS, TITLE_PICTURE_BITMAP_ADDRESS)

#if SCREEN_ADDRESS >> 14 != CHARSET_ADDRESS >> 14
    #error "a szöveges képernyő és a karakterkészlet egy VIC-bankban legyen"
#endif

// a színmátrix bájtja: a felső négy bit a világító, az alsó a sötét pontok színe
#define PICTURE_COLORS           (TEXT_COLOR << 4 | BACKGROUND_COLOR)
#define HIDDEN_ROW_COLORS        (BACKGROUND_COLOR << 4 | BACKGROUND_COLOR)

// a megszakítás vektorai a kép előtt: a hide_title_picture visszaállítja őket, és a kép kezelője a keret sorában a $0314-ét hívja
// tovább; a jmp (cím) nem léphet át lapot, ezért páros címen
static void *saved_kernal_irq_vector;
#pragma align(saved_kernal_irq_vector, 2)
static void *saved_ram_irq_vector;

// a $0314 ide mutat (a regisztereket a KERNAL már elmentette); két sorban jön: a kép utolsó sora előtt a szöveges képernyőre vált, a
// keretben vissza a bitképre, és ott a játék kezelőjét hívja tovább (képkocka, billentyűzet, jiffy óra), amely nyugtáz és visszatér;
// a $D011 olvasásakor a 7. bit a raszter-sor 8. bitje, ezért visszaíráskor törölve
__asm title_picture_interrupt
{
    lda $d012
    cmp #LOWER_BORDER_LINE
    bcs switch_to_picture

wait_for_picture_last_line:
    lda $d012
    cmp #PICTURE_LAST_LINE
    bcc wait_for_picture_last_line

    // előbb a szöveges mód: a sor többi részén így a fekete színmemória látszik, akármit olvas a VIC
    lda $d011
    and #$ff - VIC_CTRL1_RST8 - VIC_CTRL1_BMM
    sta $d011
    lda $dd00
    and #$fc
    ora #TEXT_BANK_BITS
    sta $dd00
    lda #TEXT_MEMORY_POINTERS
    sta $d018

    lda #LOWER_BORDER_LINE
    sta $d012
    lda #$ff
    sta $d019
    pla
    tay
    pla
    tax
    pla
    rti

switch_to_picture:
    lda $dd00
    and #$fc
    ora #PICTURE_BANK_BITS
    sta $dd00
    lda #PICTURE_MEMORY_POINTERS
    sta $d018
    lda $d011
    and #$ff - VIC_CTRL1_RST8
    ora #VIC_CTRL1_BMM
    sta $d011

    lda #SPLIT_LINE
    sta $d012
    jmp (saved_kernal_irq_vector)
}

// a RAM-beli $FFFE ide mutat, ezen át kilapozott KERNAL mellett a processzor közvetlenül hív: elmenti az A, X és Y regisztert, mint a
// KERNAL, és a közös kezelőben folytatja
__asm title_picture_interrupt_without_kernal
{
    pha
    txa
    pha
    tya
    pha
    jmp title_picture_interrupt
}

static void unpack_title_picture(void)
{
    const uint8_t *source = title_picture_packed;
    uint8_t *target = (uint8_t *)TITLE_PICTURE_START;

    while (target != (uint8_t *)TITLE_PICTURE_END) {
        uint8_t code = *source++;
        uint8_t count;
        if (code < TITLE_PICTURE_ZERO_RUN_CODE) {
            count = code - TITLE_PICTURE_LITERAL_CODE + 1;
            do {
                *target++ = *source++;
            } while (--count);
        } else if (code < TITLE_PICTURE_COPY_CODE) {
            count = code - TITLE_PICTURE_ZERO_RUN_CODE + 1;
            do {
                *target++ = 0;
            } while (--count);
        } else {
            count = code - TITLE_PICTURE_COPY_CODE + TITLE_PICTURE_COPY_LENGTH_MIN;
            const uint8_t *copy_source = target - *source++ - 1;
            do {
                *target++ = *copy_source++;
            } while (--count);
        }
    }
}

// a kép utolsó sorának színmemóriája: ott a szöveges módra váltás a sor közepén történik
static void set_picture_last_row_color(uint8_t color)
{
    volatile uint8_t *row = COLOR_RAM + (TITLE_PICTURE_END_ROW - 1) * SCREEN_WIDTH;
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        row[x] = color;
    }
}

void show_title_picture(void)
{
    if (KERNAL_IRQ_VECTOR == title_picture_interrupt) return;

    // a kibontás alatt a szöveges képernyő látszik
    unpack_title_picture();
    volatile uint8_t *matrix = (volatile uint8_t *)TITLE_PICTURE_MATRIX_ADDRESS;
    for (uint16_t index = 0; index < TITLE_PICTURE_END_ROW * SCREEN_WIDTH; index++) {
        matrix[index] = index < TITLE_PICTURE_FIRST_ROW * SCREEN_WIDTH ? HIDDEN_ROW_COLORS : PICTURE_COLORS;
    }
    set_picture_last_row_color(BACKGROUND_COLOR);

    // a képkocka játékbeli megszakítása után, a keretben: a vektorok cseréje alatt nem jön megszakítás; a kép a keret sorától látszik
    wait_for_next_frame();
    __asm { sei }
    saved_kernal_irq_vector = KERNAL_IRQ_VECTOR;
    saved_ram_irq_vector = RAM_IRQ_VECTOR;
    KERNAL_IRQ_VECTOR = title_picture_interrupt;
    RAM_IRQ_VECTOR = title_picture_interrupt_without_kernal;
    vic.raster = LOWER_BORDER_LINE;
    __asm { cli }
}

void hide_title_picture(void)
{
    if (KERNAL_IRQ_VECTOR != title_picture_interrupt) return;

    // a képkocka játékbeli megszakítása után, a keretben: a váltás nem látszik, és a vektorok cseréje alatt nem jön megszakítás; a $D011
    // 7. bitje itt 1 is lehet (a raszter-sor 8. bitje), ezért visszaíráskor törölve
    wait_for_next_frame();
    __asm { sei }
    KERNAL_IRQ_VECTOR = saved_kernal_irq_vector;
    RAM_IRQ_VECTOR = saved_ram_irq_vector;
    vic.raster = RASTER_INTERRUPT_ROW;
    vic.ctrl1 &= ~(VIC_CTRL1_RST8 | VIC_CTRL1_BMM);
    cia2.pra = (cia2.pra & 0xfc) | TEXT_BANK_BITS;
    vic.memptr = TEXT_MEMORY_POINTERS;
    __asm { cli }
    set_picture_last_row_color(TEXT_COLOR);
}

#pragma code(code)
#pragma data(data)
#pragma bss(bss)

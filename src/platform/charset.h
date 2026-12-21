#ifndef CHARSET_H
#define CHARSET_H

#include <stdint.h>

#define GLYPH_FIRST  ' '                        // a megjeleníthető ASCII-jelek első és utolsó kódja
#define GLYPH_LAST   '~'

#define GLYPH_COUNT     128                     // a készlet alsó fele; a felső fele ugyanez inverzben
#define GLYPH_BYTES     8                       // jelenként 8 sor
#define INVERSE_OFFSET  GLYPH_COUNT             // a jel inverz változatának kódja ennyivel nagyobb

// a GLYPH_LAST utáni saját jel, amely a ROM-ban és az ASCII-ben nincs; nem írható be, mert a billentyűzeten a 127 a DEL (key.h)
#define GLYPH_ACUTE_A     127                   // á
#define TEXT_ACUTE_A      "\x7f"                // ugyanez a kód szövegben, szövegliterálok összefűzéséhez
#define GLYPH_IMAGE_LAST  GLYPH_ACUTE_A         // az utolsó jel, amelynek képe van; utána a készlet alsó feléből a többi üres

// a betöltők a GLYPH_FIRST..GLYPH_IMAGE_LAST jelek képét egy folytonos sorban várják
#if GLYPH_ACUTE_A != GLYPH_LAST + 1 || GLYPH_IMAGE_LAST >= GLYPH_COUNT
    #error "az á jele közvetlenül a GLYPH_LAST után, a készlet alsó felében legyen"
#endif

// a 0..127. jel képét a target címre írja (csak tiltott megszakítással hívható)
void charset_load(volatile uint8_t *target);

#endif

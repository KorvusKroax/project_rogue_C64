#include "rng.h"

#include "state.h"

// RN: seed = seed * RN_MULTIPLIER + RN_INCREMENT (mod 2^32), a véletlenszám a seed felső 16 bitje
#define RN_MULTIPLIER  11109                    // default: 11109 (0x2B65)
#define RN_INCREMENT   13849                    // default: 13849 (0x3619)

// a szorzás eltolással és összeadással megy, a szorzó egyes bitjei szerint, ezért a lépései ehhez a szorzóhoz vannak írva
#if RN_MULTIPLIER != 0x2B65
    #error "az RN szorzása a 0x2B65 bitjeire van írva: más szorzóhoz az RN lépéseit is át kell írni"
#endif

// seed * 0x2B65 = seed * 0x65 + (seed * 0x2B << 8): a 0x65-ben a 0., 2., 5. és 6., a 0x2B-ben a 0., 1., 3. és 5. bit áll;
// a 31. bit fölötti rész elveszik (mod 2^32)
uint16_t RN(void)
{
    uint32_t seed = game.seed;

    // seed * 0x65
    uint32_t shifted = seed;
    uint32_t product = seed;
    shifted <<= 2;
    product += shifted;
    shifted <<= 3;
    product += shifted;
    shifted <<= 1;
    product += shifted;

    // seed * 0x2B
    shifted = seed;
    uint32_t high_product = seed;
    shifted <<= 1;
    high_product += shifted;
    shifted <<= 2;
    high_product += shifted;
    shifted <<= 2;
    high_product += shifted;

    product += high_product << 8;
    product += RN_INCREMENT;
    game.seed = product;
    return (uint16_t)(product >> 16);
}

uint16_t rnd(uint16_t n)
{
    return n == 0 ? 0 : RN() % n;
}

uint16_t ROLL(uint16_t count, uint16_t sides)
{
    uint16_t sum = 0;
    for (uint16_t i = 0; i < count; i++) {
        sum += rnd(sides) + 1;
    }

    return sum;
}

uint16_t spread(uint16_t n)
{
    return n - n / 20 + rnd(n / 10);
}

uint16_t roll_xorshift(uint16_t *state, uint16_t n)
{
    uint16_t value = *state;
    value ^= value << 7;
    value ^= value >> 9;
    value ^= value << 8;
    *state = value;
    return value % n;
}


#include <fmod_settings.h>

#if defined(FMOD_VORBIS_OPTIMISATIONS)

#include "tremor_misc.h"
#include "tremor_bitwise_simd.h"
#include <fmod_simd_util.h>

static const fmod_simdu4 bytereverse_full = {0x0F0E0D0C, 0x0B0A0908, 0x07060504, 0x03020100 };

static const fmod_simdu4 bytereverse_half[2] = { { 0x07060504, 0x03020100, 0x10101010, 0x10101010 } , { 0x0F0E0D0C, 0x0B0A0908, 0x10101010, 0x10101010 }};

long fmod_tremor_buffer_look(fmod_tremor_buffer *b,int bits)
{
    long ret;
    unsigned long bitmask = (1<<bits)-1;
    unsigned long nobitsleftmask = (((signed)(b->bitsremaining - bits)) >> 31);
    ret = fmod_simd_getword3(b->head);
    ret&=bitmask;
    ret|=nobitsleftmask;
    return ret;
}

long fmod_tremor_buffer_look_atmost(fmod_tremor_buffer *b,int bits)
{
    long ret;
    unsigned long nobitsleftmask = (((signed)(b->bitsremaining - 1)) >> 31);
    unsigned long minbitsmask = (((signed)(b->bitsremaining - bits)) >> 31);
    bits = ((b->bitsremaining ^ bits) & minbitsmask) ^ bits;
    unsigned long bitmask = (1<<bits)-1;
    ret = fmod_simd_getword3(b->head);
    ret&=bitmask;
    ret|=nobitsleftmask;
    return ret;
}

void fmod_tremor_buffer_adv(fmod_tremor_buffer *b,int bits)
{
    b->head = fmod_simd_srlq(b->head, fmod_simd_from_word(bits));

    b->bitsremaining -= bits;

    if (b->bitsremaining < 64 && b->headend > 0)
    {
        fmod_simd zero = fmod_simd_zero();
        fmod_simd next = fmod_simd_load(b->next);
        int lineup = 64 - b->bitsremaining;        
        b->nextoffset ^= 1;
        next = fmod_simd_shuffle(next, zero, fmod_simd_from_uint4(bytereverse_half[b->nextoffset]));
        
        next = fmod_simd_srlq(next, fmod_simd_from_word(lineup));
        b->head = fmod_simd_or(b->head, next);
        b->next += b->nextoffset * 16;
        {
            int remainingbytesmask = ((signed)(b->headend - 8))>>31;
            int remainingbytes = ((b->headend ^ 8) & remainingbytesmask) ^ 8;
            b->bitsremaining += 8 * remainingbytes;
            b->headend -= remainingbytes;
        }

    }
}

int fmod_tremor_buffer_eop(fmod_tremor_buffer *b)
{
  return 0;
}

long fmod_tremor_buffer_read(fmod_tremor_buffer *b,int bits)
{
  long ret=fmod_tremor_buffer_look(b,bits);
  fmod_tremor_buffer_adv(b,bits);
  return(ret);
}


void fmod_tremor_buffer_init(fmod_tremor_buffer* b, const unsigned char* data, long length)
{
    fmod_simd head = fmod_simd_load(data);
    b->head = fmod_simd_shuffle(head, head, fmod_simd_from_uint4(bytereverse_full));

    b->next = data + 16;
    if (length > 8)
    {
        b->headend = length-8;
        b->bitsremaining = 128;
    }
    else
    {
        b->headend = 0;
        b->bitsremaining = length * 8;
    }
    b->nextoffset = 1;
}

#endif
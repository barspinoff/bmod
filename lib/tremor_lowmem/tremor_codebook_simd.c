/********************************************************************
*                                                                  *
* THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
*                                                                  *
* USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
* GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
* IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
*                                                                  *
* THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2002    *
* BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
*                                                                  *
********************************************************************

function: basic fmod_tremor_codebook pack/unpack/code/decode operations

********************************************************************/

#include <fmod_settings.h>

#if defined(FMOD_VORBIS_OPTIMISATIONS)

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tremor_ogg.h"
#include "tremor_codec.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"
#include "tremor_os.h"

#include <float.h>

#include "fmod_simd_util.h"

#ifdef PLATFORM_PS3_SPU
#define CountLeadingZeroes(in) si_to_uint(si_clz(si_from_uint((in))))
#endif

static const fmod_simdu4 bitreverse_shuffle = { 0x03020100, 0x80808080, 0x80808080, 0x80808080 };

static ogg_uint32_t bitreverse(ogg_uint32_t x)
{
  x= fmod_simd_to_word(fmod_simd_shuffle(fmod_simd_from_word(x), fmod_simd_from_word(x), fmod_simd_from_uint4(bitreverse_shuffle)));
  x=    ((x>> 4)&0x0f0f0f0f) | ((x<< 4)&0xf0f0f0f0);
  x=    ((x>> 2)&0x33333333) | ((x<< 2)&0xcccccccc);
  return((x>> 1)&0x55555555) | ((x<< 1)&0xaaaaaaaa);
}

static const fmod_simdu8 splat_hw0 = { SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD0 };

static ogg_int32_t decode_packed_entry_number(fmod_tremor_codebook *book, fmod_tremor_buffer *b)
{
    int  read=book->codelength_max;
    ogg_int32_t lo=0;
    ogg_uint32_t testword;
    ogg_uint32_t result;
    ogg_int32_t lok = fmod_tremor_buffer_look(b,book->firsttablen);

    if (lok >= 0) {
        ogg_int32_t entry = book->firsttable[lok];
        if(entry&0x8000)
        {
            lo=(entry)&0x7fff;
        }
        else
        {
            fmod_tremor_buffer_adv(b, book->codelengths[entry-1]);
            return(entry-1);
        }
    }
    else
    {
        lo=0;
    }

    lok = fmod_tremor_buffer_look_atmost(b, read);
    //if(lok<0)return -1;

    testword=bitreverse((ogg_uint32_t)lok);
    if (book->code_numbytes == 2)
    {
        fmod_simd endmask;
        fmod_simd entries = fmod_simd_from_word(book->used_entries);
        fmod_simd testqword = fmod_simd_shuffle(fmod_simd_from_word(testword), fmod_simd_from_word(testword), fmod_simd_from_uint8(splat_hw0));
        lo &= ~0x7;
        lo -= 8;
        do
        {
            lo += 8;
            fmod_simd codes = fmod_simd_loadoffset(book->codes, lo*2);
            fmod_simd gt = fmod_simd_compare_lgth(codes, testqword);
            result = fmod_simd_to_word(fmod_simd_gather_bitsfromhwords(gt));

            // this version requires checking of array bounds because we have codewords that are 0xFFFF and they never fail the 
            // 16 bit greater than check
            endmask = fmod_simd_compare_gtw(fmod_simd_from_word(lo), entries); 

        } while ((result | fmod_simd_to_word(endmask)) == 0);
        
        lo += CountLeadingZeroes(result) - 25;
        lo = fmod_simd_to_word(fmod_simd_sel(fmod_simd_from_word(lo), fmod_simd_from_word(book->used_entries-1), endmask));
    }
    else
    {
        fmod_simd testqword = fmod_simd_splatx(fmod_simd_from_word(testword));
        lo &= ~0x3;
        lo -= 4;
        do
        {
            lo += 4;
            fmod_simd codes = fmod_simd_loadoffset(book->codes, lo*4);
            fmod_simd gt = fmod_simd_compare_lgtw(codes, testqword);
            result = fmod_simd_to_word(fmod_simd_gather_bitsfromwords(gt));
        } while (result == 0);
        lo += CountLeadingZeroes(result)-29;        
    }

    //if(book->codelengths[lo]<=read)
    {
        fmod_tremor_buffer_adv(b, book->codelengths[lo]);
        return(lo);
    }

    //fmod_tremor_buffer_adv(b, read);

    //return(-1);
}

/* returns the [original, not compacted] entry number or -1 on eof *********/
long fmod_tremor_book_decode(fmod_tremor_codebook *book, fmod_tremor_buffer *b)
{
    ogg_int32_t packed_entry=decode_packed_entry_number(book,b);
    return book->index[packed_entry];
}

static const fmod_simdu4 offset1 = {0, 1, 2, 3};
static const fmod_simdu4 offset2 = {4, 5, 6, 7};

static fmod_simd decode_map_type1(ogg_uint32_t in, ogg_uint32_t bits, fmod_simd offset)
{
    fmod_simd out;
    fmod_simd mask;
    fmod_simd shift;

    shift = fmod_simd_splatx(fmod_simd_from_word(bits));
    shift = fmod_simd_mulw_low(shift, offset);
    mask = fmod_simd_createmaskw(bits);

    out = fmod_simd_splatx(fmod_simd_from_word(in));
    out = fmod_simd_srlw(out, shift);
    out = fmod_simd_and(out, mask);

    return out;
}


static int decode_map_1qword(fmod_tremor_codebook *s, fmod_tremor_buffer *b, fmod_simd *v)
{
    ogg_uint32_t entry = decode_packed_entry_number(s,b);    
    fmod_simd qi;
    fmod_simd qvals, delv, minv; 
    ogg_uint32_t t;

    if (s->value_numbytes == 1)
    {
        t = ((unsigned char*)s->values)[entry];
    }
    else
    {
        t = ((ogg_uint16_t*)s->values)[entry];
    }

    qi = decode_map_type1(t, s->q_bits, fmod_simd_from_uint4(offset1));


    // TODO
    //  abs after unsigned2float?
    qvals = fmod_simd_load(&s->qmin);
    minv = fmod_simd_splatx(qvals);
    delv = fmod_simd_splaty(qvals);
    *v = fmod_simd_maddf(fmod_simd_unsigned2float(qi, 0), delv, minv);

   
    return 0;
}

static int decode_map_2qword(fmod_tremor_codebook *s, fmod_tremor_buffer *b, fmod_simd *v0, fmod_simd *v1)
{
    ogg_uint32_t entry = decode_packed_entry_number(s,b);    
    fmod_simd qi0, qi1;
    fmod_simd qvals, delv, minv; 
    ogg_uint32_t t;

    if (s->value_numbytes == 1)
    {
        t = ((unsigned char*)s->values)[entry];
    }
    else
    {
        t = ((ogg_uint16_t*)s->values)[entry];
    }

    qi0 = decode_map_type1(t, s->q_bits, fmod_simd_from_uint4(offset1));
    qi1 = decode_map_type1(t, s->q_bits, fmod_simd_from_uint4(offset2));


    // TODO
    //  abs after unsigned2float?
    qvals = fmod_simd_load(&s->qmin);
    minv = fmod_simd_splatx(qvals);
    delv = fmod_simd_splaty(qvals);
    *v0 = fmod_simd_maddf(fmod_simd_unsigned2float(qi0, 0), delv, minv);
    *v1 = fmod_simd_maddf(fmod_simd_unsigned2float(qi1, 0), delv, minv);

   
    return 0;
}


/* returns 0 on OK or -1 on eof *************************************/


long fmod_tremor_book_decodevs_add(fmod_tremor_codebook *book,float *a, fmod_tremor_buffer *b,int n)
{
    // TODO reduce complexity of iteration & output addressing

    int i;
    if (book->dim == 1)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v, v0, v1, v2, v3;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            decode_map_1qword(book, b, &v2); 
            decode_map_1qword(book, b, &v3);

            v = fmod_simd_gatherx(v0, v1, v2, v3);

            *qa = fmod_simd_addf(*qa, v);
        }
    }
    else if (book->dim == 2)
    {
        int step=n/8;
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < step; i++, qa++)
        {
            fmod_simd v, v0, v1, v2, v3;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            decode_map_1qword(book, b, &v2); 
            decode_map_1qword(book, b, &v3);            
            
            v = fmod_simd_gatherx(v0, v1, v2, v3);
            qa[0] = fmod_simd_addf(qa[0], v);

            v = fmod_simd_gathery(v0, v1, v2, v3);
            qa[step] = fmod_simd_addf(qa[step], v);
        }
    }
    else if (book->dim == 4)
    {        
        int step=n/16;
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < step; i++, qa++)
        {
            fmod_simd v, v0, v1, v2, v3;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            decode_map_1qword(book, b, &v2); 
            decode_map_1qword(book, b, &v3);            
            
            v = fmod_simd_gatherx(v0, v1, v2, v3);
            qa[0] = fmod_simd_addf(qa[0], v);

            v = fmod_simd_gathery(v0, v1, v2, v3);
            qa[step] = fmod_simd_addf(qa[step], v);

            v = fmod_simd_gatherz(v0, v1, v2, v3);
            qa[step*2] = fmod_simd_addf(qa[step*2], v);

            v = fmod_simd_gatherw(v0, v1, v2, v3);
            qa[step*3] = fmod_simd_addf(qa[step*4], v);
        }
    }

    return 0;
}

long fmod_tremor_book_decodev_add(fmod_tremor_codebook *book,float *a,fmod_tremor_buffer *b,int n)
{
    int i;    
    if (book->dim == 1)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v, v0, v1, v2, v3;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            decode_map_1qword(book, b, &v2); 
            decode_map_1qword(book, b, &v3);

            v = fmod_simd_gatherx(v0, v1, v2, v3);

            *qa = fmod_simd_addf(*qa, v);
        }
    }
    else if (book->dim == 2)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v, v0, v1;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 

            v = fmod_simd_gatherxy(v0, v1);

            *qa = fmod_simd_addf(*qa, v);
        }
    }
    else if (book->dim == 4)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v;            
            decode_map_1qword(book, b, &v); 

            *qa = fmod_simd_addf(*qa, v);
        }
    }
    else if (book->dim == 8)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=8, qa+=2)
        {
            fmod_simd v0, v1;            
            decode_map_2qword(book, b, &v0, &v1); 

            qa[0] = fmod_simd_addf(qa[0], v0);
            qa[1] = fmod_simd_addf(qa[1], v1);
        }
    }

    return 0;
}


long fmod_tremor_book_decodev_set(fmod_tremor_codebook *book,float *a, fmod_tremor_buffer *b,int n)
{
    int i;    
    if (book->dim == 1)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v, v0, v1, v2, v3;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            decode_map_1qword(book, b, &v2); 
            decode_map_1qword(book, b, &v3);
            
            v = fmod_simd_gatherx(v0, v1, v2, v3);

            *qa = v;
        }
    }
    else if (book->dim == 2)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v, v0, v1;            
            decode_map_1qword(book, b, &v0); 
            decode_map_1qword(book, b, &v1); 
            
            v = fmod_simd_gatherxy(v0, v1);

            *qa = v;
        }
    }
    else if (book->dim == 4)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=4, qa++)
        {
            fmod_simd v;            
            decode_map_1qword(book, b, &v);             
            *qa = v;
        }
    }
    else if (book->dim == 8)
    {
        fmod_simd* qa = (fmod_simd*)a;
        for (i = 0; i < n; i+=8, qa+=2)
        {
            fmod_simd v0, v1;            
            decode_map_2qword(book, b, &v0, &v1); 

            qa[0] = v0;
            qa[1] = v1;
        }
    }

    return 0;
}

static int decode_map(fmod_tremor_codebook *s, fmod_tremor_buffer *b, float *v)
{
    ogg_uint32_t entry = decode_packed_entry_number(s,b);
    int i=0;
    ogg_uint32_t t=0;
    ogg_int32_t* q;
    if(fmod_tremor_buffer_eop(b))return(-1);

    q = (ogg_int32_t*) alloca(sizeof(ogg_int32_t) * s->dim);
        
    if(entry==-1)return(-1);
    
    if (s->value_numbytes == 1)
    {
        t = ((unsigned char*)s->values)[entry];
    }
    else
    {
        t = ((ogg_uint16_t*)s->values)[entry];
    }
    
    {
        int mask=(1<<s->q_bits)-1;
        for(i=0;i<s->dim;i++)
        {
            q[i]=t&mask;
            t>>=s->q_bits;
        }
    }
    

    for(i = 0; i < s->dim; i++)
    {
        v[i]= (float)abs(q[i]) * s->qdel + s->qmin;
    }
    
    return 0;
}

long fmod_tremor_book_decodevv_add(fmod_tremor_codebook *book,float **a, long offset,int ch,  fmod_tremor_buffer *b,int n)
{
    int i;
    if (ch == 1) // TODO: when would this case ever be used?
    {
        fmod_tremor_book_decodev_add(book, a[0], b, n);
    }
    else if (ch == 2)
    {
        fmod_simd* qa0 = (fmod_simd*)(a[0]+offset);
        fmod_simd* qa1 = (fmod_simd*)(a[1]+offset);
        if (book->dim == 1)
        {
            for (i = 0; i < n; i+=4, qa0++, qa1++)
            {
                fmod_simd v, v0, v1, v2, v3, v4, v5, v6, v7;            
                decode_map_1qword(book, b, &v0); 
                decode_map_1qword(book, b, &v1); 
                decode_map_1qword(book, b, &v2); 
                decode_map_1qword(book, b, &v3);
                decode_map_1qword(book, b, &v4); 
                decode_map_1qword(book, b, &v5); 
                decode_map_1qword(book, b, &v6); 
                decode_map_1qword(book, b, &v7);
            
                v = fmod_simd_gatherx(v0, v2, v4, v6);
                *qa0 = fmod_simd_addf(*qa0, v);
            
                v = fmod_simd_gatherx(v1, v3, v5, v7);
                *qa1 = fmod_simd_addf(*qa1, v);
            }
        }
        else if (book->dim == 2)
        {
            for (i = 0; i < n; i+=4, qa0++, qa1++)
            {
                fmod_simd v, v0, v1, v2, v3;            
                decode_map_1qword(book, b, &v0); 
                decode_map_1qword(book, b, &v1);             
                decode_map_1qword(book, b, &v2); 
                decode_map_1qword(book, b, &v3); 
            
                v = fmod_simd_gatherx(v0, v1, v2, v3);
                *qa0 = fmod_simd_addf(*qa0, v);

                v = fmod_simd_gathery(v0, v1, v2, v3);
                *qa1 = fmod_simd_addf(*qa1, v);
            }
        }
        else if (book->dim == 4)
        {
            for (i = 0; i < n; i+=4, qa0++, qa1++)
            {
                fmod_simd v, v0, v1;               
                decode_map_1qword(book, b, &v0); 
                decode_map_1qword(book, b, &v1);                  
            
                v = fmod_simd_gatherxz(v0, v1);
                *qa0 = fmod_simd_addf(*qa0, v);

                v = fmod_simd_gatheryw(v0, v1);
                *qa1 = fmod_simd_addf(*qa1, v);
            }
        }
        else if (book->dim == 8)
        {
            for (i = 0; i < n; i+=8, qa0+=2, qa1+=2)
            {
                fmod_simd v, v0, v1, v2, v3;               
                decode_map_2qword(book, b, &v0, &v1); 
                decode_map_2qword(book, b, &v2, &v3);                  
            
                v = fmod_simd_gatherxz(v0, v1);
                qa0[0] = fmod_simd_addf(qa0[0], v);
                v = fmod_simd_gatherxz(v2, v3);
                qa0[1] = fmod_simd_addf(qa0[1], v);
                
                v = fmod_simd_gatheryw(v0, v1);
                qa1[0] = fmod_simd_addf(qa1[0], v);
                v = fmod_simd_gatheryw(v2, v3);
                qa1[1] = fmod_simd_addf(qa1[1], v);
            }
        }
    }

    return 0;
}

#endif
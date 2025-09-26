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

 function: basic shared fmod_tremor_codebook operations

 ********************************************************************/

#ifndef _TREMOR_V_CODEBOOK_H_
#define _TREMOR_V_CODEBOOK_H_

#include "tremor_ogg.h"
#include "fmod_types.h"

typedef struct fmod_tremor_codebook 
{   
    float         FMOD_ALIGN16(qmin);         /* linear quantisation offset */
    float         qdel;         /* linear quantisation interval */
    
    void*         codes;           /* sorted list of huffman codes */
    char*         codelengths;     /* length of each codeword */
    ogg_uint16_t* firsttable;      /* helper table used to speed up searching the code list */
    void*         values;          /* packed vector values corresonding to each huffman code, null for a scalar fmod_tremor_codebook */
    short*        index;           /* index of each codeword returned when used in a scalar context, null for a vector fmod_tremor_codebook */

    short         entries;         /* fmod_tremor_codebook entries */
    short         used_entries;    /* populated fmod_tremor_codebook entries */

    char          dim;             /* fmod_tremor_codebook dimensions (elements per vector) */
                
    char          codelength_max; 
    char          maptype;  // 0, 1, 2: 0 is scalar, 1 is vector, 2 is also vector but not supported
    char          q_bits;   
    char          code_numbytes;
    char          value_numbytes;
    char          firsttablen;
} fmod_tremor_codebook;

extern void fmod_tremor_book_clear(fmod_tremor_codebook *b);
extern int  fmod_tremor_book_unpack(fmod_tremor_buffer *b,fmod_tremor_codebook *c);
extern int fmod_tremor_book_mem_needed(fmod_tremor_buffer *opb);

extern long fmod_tremor_book_decode(fmod_tremor_codebook *book, fmod_tremor_buffer *b);

extern long fmod_tremor_book_decodevs_add(fmod_tremor_codebook *book, float *a,
				     fmod_tremor_buffer *b,int n);
extern long fmod_tremor_book_decodev_set(fmod_tremor_codebook *book, float *a,
				    fmod_tremor_buffer *b,int n);
extern long fmod_tremor_book_decodev_add(fmod_tremor_codebook *book, float *a,
				    fmod_tremor_buffer *b,int n);
extern long fmod_tremor_book_decodevv_add(fmod_tremor_codebook *book, float **a,
				     long off,int ch,
				    fmod_tremor_buffer *b,int n);
#endif
